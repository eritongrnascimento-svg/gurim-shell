#include "plasma_wallpaper.h"

#include "dbus_calls.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QImageReader>
#include <QUrl>

#include <algorithm>

namespace {
const QString kService = QStringLiteral("org.kde.plasmashell");

// Um texto como literal de JavaScript, com aspas e barras escapadas (o caminho vira código).
QString literal(const QString &text)
{
    const QString array = QString::fromUtf8(QJsonDocument(QJsonArray{text}).toJson(QJsonDocument::Compact));
    return array.mid(1, array.size() - 2);
}

// As áreas de trabalho da atividade atual na tela de `screen` (todas, se nenhuma está nela), em
// `ds`, já no grupo das opções do org.kde.image.
QString desktopsOn(const QRect &screen)
{
    return QStringLiteral("var all = desktopsForActivity(currentActivity());\n"
                          "var ds = all.filter(function (d) {\n"
                          "    var r = screenGeometry(d.screen);\n"
                          "    return r.x == %1 && r.y == %2 && r.width == %3 && r.height == %4;\n"
                          "});\n"
                          "if (ds.length == 0) ds = all;\n")
               .arg(screen.x())
               .arg(screen.y())
               .arg(screen.width())
               .arg(screen.height());
}
} // namespace

PlasmaWallpaper::PlasmaWallpaper(const QDBusConnection &bus, QObject *parent)
    : QObject(parent)
    , m_bus(bus)
{
    auto *watcher = new QDBusServiceWatcher(kService, m_bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [this](const QString &, const QString &, const QString &owner) { setAvailable(!owner.isEmpty()); });
    DBusCalls::call(m_bus, QStringLiteral("org.freedesktop.DBus"), QStringLiteral("/org/freedesktop/DBus"),
                    QStringLiteral("org.freedesktop.DBus"), QStringLiteral("NameHasOwner"), {kService}, this,
                    [this](const QDBusMessage &reply) { setAvailable(reply.arguments().value(0).toBool()); });
}

void PlasmaWallpaper::setAvailable(bool available)
{
    if (available == m_available)
        return;
    m_available = available;
    emit availableChanged();
}

void PlasmaWallpaper::evaluate(const QString &script, std::function<void(const QString &)> done)
{
    DBusCalls::call(m_bus, kService, QStringLiteral("/PlasmaShell"), QStringLiteral("org.kde.PlasmaShell"),
                    QStringLiteral("evaluateScript"), {script}, this, [done](const QDBusMessage &reply) {
                        done(reply.type() == QDBusMessage::ReplyMessage ? reply.arguments().value(0).toString() : QString());
                    });
}

void PlasmaWallpaper::readLook(const QRect &screen, std::function<void(const Look &)> done)
{
    // O que o print escreve volta na resposta: "modo\tcor\timagem", a cor como o KConfig a guarda
    // ("r,g,b") ou como foi escrita ("#rrggbb").
    evaluate(desktopsOn(screen)
                 + QStringLiteral("ds[0].currentConfigGroup = [\"Wallpaper\", \"org.kde.image\", \"General\"];\n"
                                  "print(ds[0].readConfig(\"FillMode\", \"2\") + \"\\t\" + ds[0].readConfig(\"Color\", \"\") + \"\\t\" + ds[0].readConfig(\"Image\", \"\"));\n"),
             [done](const QString &output) {
                 Look look;
                 const QStringList parts = output.trimmed().split(u'\t');
                 bool ok = false;
                 const int fillMode = parts.value(0).toInt(&ok);
                 if (ok)
                     look.fillMode = fillMode;
                 const QStringList rgb = parts.value(1).split(u',');
                 const QColor color = rgb.size() >= 3 ? QColor(rgb[0].toInt(), rgb[1].toInt(), rgb[2].toInt())
                                                      : QColor::fromString(parts.value(1));
                 if (color.isValid())
                     look.color = color;
                 const QUrl wallpaperUrl = QUrl::fromUserInput(parts.value(2));
                 const QString wallpaperPath = wallpaperUrl.isLocalFile() ? wallpaperUrl.toLocalFile() : parts.value(2);
                 if (!wallpaperPath.isEmpty()) {
                     QImageReader reader(wallpaperPath);
                     const QSize sourceSize = reader.size();
                     if (sourceSize.isValid()) {
                         const double factor = std::min(32.0 / sourceSize.width(), 32.0 / sourceSize.height());
                         reader.setScaledSize(QSize(std::max(1, int(sourceSize.width() * factor)),
                                                    std::max(1, int(sourceSize.height() * factor))));
                     }
                     const QImage sample = reader.read().convertToFormat(QImage::Format_RGB32);
                     if (!sample.isNull()) {
                         double luma = 0, top = 0, bottom = 0;
                         // As faixas: 15% de cima e 15% de baixo (ao menos uma linha cada).
                         const int band = std::max(1, int(sample.height() * 0.15 + 0.5));
                         for (int y = 0; y < sample.height(); ++y)
                             for (int x = 0; x < sample.width(); ++x) {
                                 const QRgb pixel = sample.pixel(x, y);
                                 const double l = 0.299 * qRed(pixel) + 0.587 * qGreen(pixel) + 0.114 * qBlue(pixel);
                                 luma += l;
                                 if (y < band)
                                     top += l;
                                 if (y >= sample.height() - band)
                                     bottom += l;
                             }
                         luma /= (255.0 * sample.width() * sample.height());
                         look.brightWallpaper = luma >= 0.48;
                         look.topLuma = top / (255.0 * sample.width() * band);
                         look.bottomLuma = bottom / (255.0 * sample.width() * band);
                     }
                 }
                 done(look);
             });
}

void PlasmaWallpaper::set(const QRect &screen, const QString &path, std::function<void()> done)
{
    evaluate(desktopsOn(screen)
                 + QStringLiteral("ds.forEach(function (d) {\n"
                                  "    d.wallpaperPlugin = \"org.kde.image\";\n"
                                  "    d.currentConfigGroup = [\"Wallpaper\", \"org.kde.image\", \"General\"];\n"
                                  "    d.writeConfig(\"Image\", %1);\n"
                                  "});\n")
                       .arg(literal(QUrl::fromLocalFile(path).toString())),
             [done](const QString &) { done(); });
}
