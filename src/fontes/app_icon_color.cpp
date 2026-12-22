#include "app_icon_color.h"

#include <KDesktopFile>
#include <QDir>
#include <QIcon>
#include <QImage>
#include <QStandardPaths>

AppInfo appInfo(const QString &appId)
{
    AppInfo info{appId.section(QLatin1Char('.'), -1), appId};
    const QString desktopFile = QStandardPaths::locate(QStandardPaths::ApplicationsLocation,
                                                       appId + QLatin1String(".desktop"));
    if (!desktopFile.isEmpty()) {
        const KDesktopFile file(desktopFile);
        info.icon = file.readIcon();
        if (!file.readName().isEmpty())
            info.name = file.readName();
    }
    return info;
}

namespace {
QImage iconOf(const QString &appId)
{
    const QString icon = appInfo(appId).icon;
    if (QDir::isAbsolutePath(icon))
        return QImage(icon);
    return QIcon::fromTheme(icon).pixmap(32, 32).toImage();
}

// A média das cores do ícone, pesada pela saturação: branco, preto e cinza não contam.
// Inválida quando o ícone não tem cor (ou não existe).
QColor dominantColor(const QImage &icon)
{
    if (icon.isNull())
        return {};
    const QImage image = icon.scaled(32, 32).convertToFormat(QImage::Format_ARGB32);
    double red = 0, green = 0, blue = 0, weight = 0;
    int opaque = 0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QColor pixel = image.pixelColor(x, y);
            if (pixel.alpha() < 128)
                continue;
            ++opaque;
            const double w = pixel.hsvSaturationF() * pixel.valueF();
            red += pixel.redF() * w;
            green += pixel.greenF() * w;
            blue += pixel.blueF() * w;
            weight += w;
        }
    }
    if (!opaque || weight < 0.02 * opaque)
        return {};
    return QColor::fromRgbF(red / weight, green / weight, blue / weight);
}
}

AppIconColor::AppIconColor(WindowStateSource &windows, QObject *parent)
    : WindowColorSource(parent), m_windows(windows)
{
    connect(&windows, &WindowStateSource::changed, this, &AppIconColor::update);
    update();
}

void AppIconColor::update()
{
    const QString appId = m_windows.foreground().appId;
    if (appId == m_appId && m_windows.available() == m_available)
        return; // as janelas mudam muito mais que o aplicativo em primeiro plano
    m_appId = appId;
    m_available = m_windows.available();
    if (appId.isEmpty()) {
        m_color = QColor(); // "= {}" escolheria a atribuição de Qt::GlobalColor
    } else {
        if (!m_known.contains(appId))
            m_known.insert(appId, dominantColor(iconOf(appId)));
        m_color = m_known.value(appId);
    }
    emit changed();
}
