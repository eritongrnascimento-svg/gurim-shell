#include "icones/icon_resolver.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QGlyphRun>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPainter>
#include <QSaveFile>
#include <QStandardPaths>
#include <QSvgRenderer>
#include <QTextLayout>

namespace {

const QLatin1String kEmbeddedRoot(":/ilha/icones/fluent/");
// Limites do mod: kIconEntriesMost e kIconFileMost (33663-33665).
constexpr int kFolderEntriesMost = 4096;
constexpr qint64 kFileMost = 4 * 1024 * 1024;

QString text(const QJsonObject &object, const char *field)
{
    return object.value(QLatin1String(field)).toString();
}

bool isSvg(const QString &file)
{
    return file.endsWith(QLatin1String(".svg"), Qt::CaseInsensitive);
}

// A imagem do arquivo, inteira e centrada em um quadrado; nula se não for imagem.
QImage render(const QString &file, int size)
{
    QImage out(size, size, QImage::Format_ARGB32_Premultiplied);
    out.fill(Qt::transparent);
    QPainter painter(&out);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    if (isSvg(file)) {
        QSvgRenderer svg(file);
        if (!svg.isValid())
            return {};
        svg.setAspectRatioMode(Qt::KeepAspectRatio);
        svg.render(&painter, QRectF(0, 0, size, size));
        return out;
    }
    if (QFileInfo(file).size() > kFileMost)
        return {};
    const QImage picture = QImageReader(file).read();
    if (picture.isNull())
        return {};
    const QSize fit = picture.size().scaled(size, size, Qt::KeepAspectRatio);
    painter.drawImage(QRect(QPoint((size - fit.width()) / 2, (size - fit.height()) / 2), fit), picture);
    return out;
}

QFont emojiFont(int size)
{
    QFont font(QStringLiteral("Noto Color Emoji"));
    font.setPixelSize(qMax(1, int(size * 0.8)));
    return font;
}

QImage renderEmoji(const QString &emoji, int size)
{
    QImage out(size, size, QImage::Format_ARGB32_Premultiplied);
    out.fill(Qt::transparent);
    QPainter painter(&out);
    painter.setFont(emojiFont(size));
    painter.setPen(Qt::black);
    painter.drawText(out.rect(), Qt::AlignCenter, emoji);
    return out;
}

// O que as fontes do sistema dão para um emoji. O mod desenha, fora das "cores próprias",
// o contorno da Segoe UI Emoji; a Noto Color Emoji só tem o desenho colorido, e "só a
// forma" de um ladrilho cheio (🎛, 📶, ▶️) é um quadrado que não mostra nada.
enum EmojiKind { NoGlyph, Tile, Shape };

EmojiKind emojiKind(const QString &emoji)
{
    constexpr int kSize = 48; // um tamanho só, para o veredito não mudar com o tamanho pedido
    QTextLayout layout(emoji, emojiFont(kSize));
    layout.beginLayout();
    layout.createLine();
    layout.endLayout();
    for (const QGlyphRun &run : layout.glyphRuns())
        if (run.glyphIndexes().contains(0)) // o glifo que falta (o quadrado vazio)
            return NoGlyph;
    const QImage image = renderEmoji(emoji, kSize);
    int ink = 0, x0 = kSize, y0 = kSize, x1 = -1, y1 = -1;
    for (int y = 0; y < kSize; ++y)
        for (int x = 0; x < kSize; ++x)
            if (qAlpha(image.pixel(x, y)) >= 128) {
                ++ink;
                x0 = qMin(x0, x), y0 = qMin(y0, y), x1 = qMax(x1, x), y1 = qMax(y1, y);
            }
    if (ink == 0)
        return NoGlyph;
    const int w = x1 - x0 + 1, h = y1 - y0 + 1;
    // Quase quadrado e quase sem falhas; a barra de ➖ e o telefone de 📱 têm forma.
    return qMin(w, h) >= 0.85 * qMax(w, h) && ink >= 0.95 * w * h ? Tile : Shape;
}

// Só a forma: tudo que tem tinta passa a ter a cor dada.
void tint(QImage &image, const QColor &color)
{
    QPainter painter(&image);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(image.rect(), color);
}

// Só um desenho que o Qt sabe ler, pequeno e sem código, é guardado.
bool isDrawing(const QByteArray &data)
{
    return !data.isEmpty() && data.size() <= kFileMost && !data.contains("<script")
        && QSvgRenderer(data).isValid();
}

} // namespace

QString IconResolver::defaultDataDir()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
}

IconResolver::IconResolver(const QString &dataDir, const QUrl &mirror, QObject *parent)
    : QObject(parent)
    , m_dataDir(dataDir)
    , m_mirror(mirror)
    , m_watcher(new QFileSystemWatcher(this))
{
    QFile file(QStringLiteral(":/ilha/icones.json"));
    if (!file.open(QIODevice::ReadOnly))
        qFatal("a tabela de ícones não está embutida");
    m_table = QJsonDocument::fromJson(file.readAll()).object();
    for (const char *list : {"icons", "settingsOnly"})
        for (const QJsonValue &value : m_table.value(QLatin1String(list)).toArray()) {
            const QJsonObject icon = value.toObject();
            m_byKey.insert(text(icon, "name").toLower(), icon);
            m_byKey.insert(text(icon, "code").toLower(), icon);
        }
    auto rescan = [this] {
        scanFolder();
        bump();
    };
    connect(m_watcher, &QFileSystemWatcher::directoryChanged, this, rescan);
    connect(m_watcher, &QFileSystemWatcher::fileChanged, this, rescan);
}

IconResolver::~IconResolver() = default;

QStringList IconResolver::groups() const
{
    return m_table.value(QLatin1String("groups")).toVariant().toStringList();
}

QJsonObject IconResolver::find(const QString &icon) const
{
    QString key = icon;
    if (key.startsWith(QLatin1String("kGlyph")))
        key = m_table.value(QLatin1String("glyphs")).toObject().value(key).toString();
    else if (key.startsWith(QLatin1String("0x"), Qt::CaseInsensitive))
        key.remove(0, 2);
    return m_byKey.value(key.toLower());
}

QJsonObject IconResolver::packInfo(int pack) const
{
    for (const QJsonValue &value : m_table.value(QLatin1String("packs")).toArray())
        if (value.toObject().value(QLatin1String("value")).toInt() == pack)
            return value.toObject();
    return {};
}

QString IconResolver::packDir(const QJsonObject &pack) const
{
    return m_dataDir + QLatin1String("/pacotes/") + text(pack, "folder");
}

bool IconResolver::downloaded(const QJsonObject &pack) const
{
    return !m_dataDir.isEmpty() && QFile::exists(packDir(pack) + QLatin1String("/.completo"));
}

// O emoji do ícone, se o pacote Emoji pode desenhá-lo; vazio se falta (mod: sem emoji, o
// ícone de base), também quando a fonte não o tem ou, só na forma, ele é um ladrilho.
QString IconResolver::packEmoji(const QJsonObject &icon) const
{
    const QString emoji = text(icon, "emoji");
    if (m_pack != Emoji || emoji.isEmpty())
        return {};
    if (!m_emojiKinds.contains(emoji))
        m_emojiKinds.insert(emoji, emojiKind(emoji));
    const int kind = m_emojiKinds.value(emoji);
    return kind == Shape || (kind == Tile && m_ownColors) ? emoji : QString();
}

// O arquivo do ícone no pacote escolhido; vazio se o pacote não o tem (ou é o embutido).
QString IconResolver::packFile(const QJsonObject &icon) const
{
    if (m_pack == Folder)
        return m_folderFiles.value(text(icon, "code"));
    const QJsonObject pack = packInfo(m_pack);
    if (text(pack, "kind") != QLatin1String("online") || m_dataDir.isEmpty())
        return {};
    const QString name = icon.value(QLatin1String("packs")).toObject().value(text(pack, "id")).toString();
    const QString file = packDir(pack) + QLatin1Char('/') + name + text(pack, "ending");
    return !name.isEmpty() && QFile::exists(file) ? file : QString();
}

QImage IconResolver::image(const QString &name, int size, const QColor &color) const
{
    const QJsonObject icon = find(name);
    if (icon.isEmpty() || size <= 0)
        return {};
    const QString code = text(icon, "code");
    const QColor shade = m_colors.value(code, color);
    // Imagens do usuário e emojis: só a forma, ou como são ("cores próprias").
    auto own = [this, &shade](QImage picture) {
        if (!m_ownColors)
            tint(picture, shade);
        return picture;
    };
    if (m_pictures.contains(code)) {
        const QImage picture = render(m_pictures.value(code), size);
        if (!picture.isNull())
            return own(picture);
    }
    if (const QString emoji = packEmoji(icon); !emoji.isEmpty())
        return own(renderEmoji(emoji, size));
    const QString file = packFile(icon);
    if (!file.isEmpty()) {
        QImage picture = render(file, size);
        if (!picture.isNull()) {
            if (m_pack == Folder)
                return own(picture);
            tint(picture, shade);
            return picture;
        }
    }
    QImage picture = render(kEmbeddedRoot + text(icon, "embedded")
                            + text(packInfo(Embedded), "ending"), size);
    if (!picture.isNull())
        tint(picture, shade);
    return picture;
}

QString IconResolver::source(const QString &icon, const QColor &color) const
{
    return QStringLiteral("image://icones/%1?c=%2&r=%3")
        .arg(icon, color.name(QColor::HexArgb).mid(1)).arg(m_revision);
}

QString IconResolver::weatherFile(const QString &name, int set) const
{
    const QJsonObject pack = packInfo(set);
    if (text(pack, "kind") != QLatin1String("weather") || m_dataDir.isEmpty())
        return {};
    const QString file = find(name).value(QLatin1String("packs")).toObject().value(text(pack, "id")).toString();
    const QString path = packDir(pack) + QLatin1Char('/') + file + text(pack, "ending");
    return !file.isEmpty() && QFile::exists(path) ? path : QString();
}

bool IconResolver::hasWeatherPicture(const QString &name, int set) const
{
    return !weatherFile(name, set).isEmpty();
}

QImage IconResolver::weatherImage(const QString &name, int set, int size, const QColor &color) const
{
    const QString file = weatherFile(name, set);
    if (file.isEmpty() || size <= 0)
        return {};
    QImage picture = render(file, size);
    if (!picture.isNull() && !packInfo(set).value(QLatin1String("colored")).toBool())
        tint(picture, color);
    return picture;
}

QString IconResolver::weatherSource(const QString &name, int set, const QColor &color) const
{
    return source(name, color) + QStringLiteral("&s=%1").arg(set);
}

void IconResolver::fetchWeatherSet(int set)
{
    const QJsonObject pack = packInfo(set);
    if (text(pack, "kind") == QLatin1String("weather") && !downloaded(pack))
        startDownload(pack);
}

QVariantMap IconResolver::icon(const QString &name) const
{
    const QJsonObject icon = find(name);
    if (icon.isEmpty())
        return {};
    const QString code = text(icon, "code");
    const QString picture = m_pictures.value(code);
    const bool fromPack = m_pack == Emoji ? !packEmoji(icon).isEmpty() : !packFile(icon).isEmpty();
    return {{QStringLiteral("name"), text(icon, "name")},
            {QStringLiteral("emoji"), text(icon, "emoji")},
            {QStringLiteral("picture"), picture},
            {QStringLiteral("color"), m_colors.contains(code) ? m_colors.value(code).name() : QString()},
            {QStringLiteral("origin"), !picture.isEmpty() && QFile::exists(picture) ? QStringLiteral("picture")
                                       : fromPack ? QStringLiteral("pack") : QStringLiteral("embedded")}};
}

QVariantList IconResolver::icons(const QString &group) const
{
    QVariantList list;
    for (const QJsonValue &value : m_table.value(QLatin1String("icons")).toArray())
        if (text(value.toObject(), "group") == group)
            list.append(icon(text(value.toObject(), "code")));
    return list;
}

QVariantList IconResolver::packs() const
{
    const int all = m_table.value(QLatin1String("icons")).toArray().size();
    QVariantList list;
    for (const QJsonValue &value : m_table.value(QLatin1String("packs")).toArray()) {
        const QJsonObject pack = value.toObject();
        const int id = pack.value(QLatin1String("value")).toInt();
        const QString kind = text(pack, "kind");
        if (kind == QLatin1String("weather"))
            continue; // só do clima: fora da aba Ícones (mod 33462)
        const QString has = QStringLiteral("%1/%2").arg(pack.value(QLatin1String("count")).toInt()).arg(all);
        QString name, detail;
        if (kind == QLatin1String("emoji")) {
            name = QStringLiteral("Emoji");
            detail = tr("Os emojis do sistema · %1").arg(has);
        } else if (kind == QLatin1String("folder")) {
            name = m_folder.isEmpty() ? tr("Sua pasta…") : QDir(m_folder).dirName();
            detail = QStringLiteral("PNG, SVG, ICO…");
        } else {
            name = kind == QLatin1String("embedded") ? tr("%1 (embutido)").arg(text(pack, "name"))
                                                     : tr("%1 (online)").arg(text(pack, "name"));
            detail = text(pack, "by") + QStringLiteral(" · ") + text(pack, "license") + QStringLiteral(" · ") + has;
        }
        const bool online = kind == QLatin1String("online") && !m_dataDir.isEmpty();
        const bool ready = online && downloaded(pack);
        const Download download = m_downloads.value(id);
        list.append(QVariantMap{
            {QStringLiteral("value"), id},
            {QStringLiteral("name"), name},
            {QStringLiteral("detail"), detail},
            {QStringLiteral("kind"), kind},
            {QStringLiteral("chosen"), id == m_pack},
            {QStringLiteral("downloaded"), ready},
            {QStringLiteral("removable"), online && !m_downloads.contains(id)
                                              && !QDir(packDir(pack)).isEmpty(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot)},
            {QStringLiteral("downloading"), m_downloads.contains(id)},
            {QStringLiteral("failed"), m_failed.contains(id)},
            {QStringLiteral("progress"), download.total > 0 ? qreal(download.done) / download.total
                                                           : ready ? 1.0 : 0.0}});
    }
    return list;
}

void IconResolver::setPack(int pack)
{
    if (pack == m_pack || packInfo(pack).isEmpty() || text(packInfo(pack), "kind") == QLatin1String("weather"))
        return;
    m_pack = pack;
    bump();
}

void IconResolver::setFolder(const QString &folder)
{
    if (folder == m_folder)
        return;
    m_folder = folder;
    scanFolder();
    bump();
}

void IconResolver::setOwnColors(bool own)
{
    if (own == m_ownColors)
        return;
    m_ownColors = own;
    bump();
}

// Como o mod guarda (EncodeIconFiles, 33583): as imagens, depois as cores.
QString IconResolver::overrides() const
{
    QString out;
    for (const QString &code : m_order)
        if (m_pictures.contains(code))
            out += code + QLatin1Char('|') + m_pictures.value(code) + QLatin1Char('\n');
    for (const QString &code : m_order)
        if (m_colors.contains(code))
            out += code + QLatin1String("|#") + m_colors.value(code).name().mid(1).toUpper() + QLatin1Char('\n');
    return out;
}

// Como o mod lê (DecodeIconFiles, 33540): o que não é um ícone conhecido com um caminho
// ou uma cor fica de fora.
void IconResolver::setOverrides(const QString &stored)
{
    if (stored == overrides())
        return;
    m_pictures.clear();
    m_colors.clear();
    m_order.clear();
    for (const QString &line : stored.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        const QJsonObject icon = line.size() > 5 && line.at(4) == QLatin1Char('|') ? find(line.left(4)) : QJsonObject();
        if (icon.isEmpty())
            continue;
        const QString code = text(icon, "code");
        const QString what = line.mid(5);
        const QColor color = what.size() == 7 && what.startsWith(QLatin1Char('#')) ? QColor::fromString(what) : QColor();
        if (color.isValid())
            m_colors.insert(code, color);
        else if (QDir::isAbsolutePath(what))
            m_pictures.insert(code, what);
        else
            continue;
        if (!m_order.contains(code))
            m_order.append(code);
    }
    bump();
}

void IconResolver::setPicture(const QString &name, const QUrl &file)
{
    const QString code = text(find(name), "code");
    if (code.isEmpty() || !file.isLocalFile())
        return;
    m_pictures.insert(code, file.toLocalFile());
    if (!m_order.contains(code))
        m_order.append(code);
    emit overridesChanged(overrides());
    bump();
}

void IconResolver::setColor(const QString &name, const QColor &color)
{
    const QString code = text(find(name), "code");
    if (code.isEmpty() || !color.isValid())
        return;
    m_colors.insert(code, QColor(color.rgb()));
    if (!m_order.contains(code))
        m_order.append(code);
    emit overridesChanged(overrides());
    bump();
}

void IconResolver::reset(const QString &name)
{
    const QString code = text(find(name), "code");
    if (!m_order.removeOne(code))
        return;
    m_pictures.remove(code);
    m_colors.remove(code);
    emit overridesChanged(overrides());
    bump();
}

void IconResolver::choosePack(int pack)
{
    const QJsonObject info = packInfo(pack);
    if (info.isEmpty())
        return;
    setPack(pack);
    emit packChosen(pack);
    fetchPack(pack);
}

void IconResolver::fetchPack(int pack)
{
    const QJsonObject info = packInfo(pack);
    if (text(info, "kind") == QLatin1String("online") && !downloaded(info))
        startDownload(info);
}

void IconResolver::removePack(int pack)
{
    const QJsonObject info = packInfo(pack);
    if (text(info, "kind") != QLatin1String("online") || m_dataDir.isEmpty() || m_downloads.contains(pack))
        return;
    QDir(packDir(info)).removeRecursively();
    m_failed.remove(pack);
    if (pack == m_pack)
        choosePack(Embedded);
    bump();
}

QUrl IconResolver::ownFolder() const
{
    const QString folder = m_dataDir + QLatin1String("/meus-icones");
    return !m_dataDir.isEmpty() && QDir().mkpath(folder) ? QUrl::fromLocalFile(folder) : QUrl();
}

void IconResolver::chooseFolder(const QUrl &folder)
{
    if (!folder.isLocalFile())
        return;
    setFolder(folder.toLocalFile());
    emit folderChosen(m_folder);
}

// Os arquivos da pasta que têm o nome (ou o código) de um ícone, em qualquer caixa
// (mod: IconGlyphFromName, 33617); a pasta e eles ficam vigiados.
void IconResolver::scanFolder()
{
    m_folderFiles.clear();
    if (!m_watcher->files().isEmpty())
        m_watcher->removePaths(m_watcher->files());
    if (!m_watcher->directories().isEmpty())
        m_watcher->removePaths(m_watcher->directories());
    const QDir dir(m_folder);
    if (m_folder.isEmpty() || !dir.exists())
        return;
    m_watcher->addPath(m_folder);
    const QList<QByteArray> formats = QImageReader::supportedImageFormats();
    const QFileInfoList files = dir.entryInfoList(QDir::Files | QDir::Readable, QDir::Name);
    for (const QFileInfo &file : files.mid(0, kFolderEntriesMost)) {
        const QString code = text(m_byKey.value(file.completeBaseName().toLower()), "code");
        if (code.isEmpty() || m_folderFiles.contains(code)
            || !(isSvg(file.fileName()) || formats.contains(file.suffix().toLower().toLatin1())))
            continue;
        m_folderFiles.insert(code, file.absoluteFilePath());
        m_watcher->addPath(file.absoluteFilePath());
    }
}

int IconResolver::saveIcons()
{
    if (m_folder.isEmpty() || !QDir(m_folder).exists())
        return -1;
    scanFolder();
    const QString ending = text(packInfo(Embedded), "ending");
    int saved = 0;
    bool failed = false;
    for (const QJsonValue &value : m_table.value(QLatin1String("icons")).toArray()) {
        const QJsonObject icon = value.toObject();
        if (m_folderFiles.contains(text(icon, "code")))
            continue;
        const QString target = m_folder + QLatin1Char('/') + text(icon, "name") + QLatin1String(".svg");
        if (QFile::copy(kEmbeddedRoot + text(icon, "embedded") + ending, target)) {
            // O que sai do executável vem só para leitura; o usuário vai querer trocar.
            QFile::setPermissions(target, QFile::permissions(target) | QFile::WriteOwner);
            ++saved;
        } else {
            failed = true;
        }
    }
    scanFolder();
    bump();
    return failed && saved == 0 ? -1 : saved;
}

void IconResolver::startDownload(const QJsonObject &pack)
{
    const int id = pack.value(QLatin1String("value")).toInt();
    if (m_dataDir.isEmpty() || m_downloads.contains(id))
        return;
    const QString dir = packDir(pack);
    const QString ending = text(pack, "ending");
    QSet<QString> missing;
    for (const QJsonValue &value : m_table.value(QLatin1String("icons")).toArray()) {
        const QString name = value.toObject().value(QLatin1String("packs")).toObject().value(text(pack, "id")).toString();
        if (!name.isEmpty() && !QFile::exists(dir + QLatin1Char('/') + name + ending))
            missing.insert(name + ending);
    }
    if (!QDir().mkpath(dir))
        return;
    auto finish = [this, id, dir] {
        const Download download = m_downloads.take(id);
        if (download.failed == 0) {
            QFile marker(dir + QLatin1String("/.completo"));
            if (marker.open(QIODevice::WriteOnly))
                m_failed.remove(id);
        } else {
            m_failed.insert(id);
        }
    };
    m_downloads.insert(id, {0, int(missing.size()), 0});
    if (missing.isEmpty()) {
        finish();
        bump();
        return;
    }
    m_failed.remove(id);
    if (!m_network)
        m_network = new QNetworkAccessManager(this);
    QUrl base(text(pack, "url"));
    if (!m_mirror.isEmpty()) {
        base.setScheme(m_mirror.scheme());
        base.setHost(m_mirror.host());
        base.setPort(m_mirror.port());
    }
    for (const QString &file : std::as_const(missing)) {
        // Um pedido simples por arquivo: nada sobre o usuário ou a máquina vai junto.
        QNetworkRequest request{QUrl(base.toString() + file)};
        request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("ilha"));
        request.setTransferTimeout(15000);
        QNetworkReply *reply = m_network->get(request);
        connect(reply, &QNetworkReply::finished, this, [this, reply, id, dir, file, finish] {
            reply->deleteLater();
            const QByteArray data = reply->read(kFileMost + 1);
            const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            // 404: esta versão do pacote não tem o arquivo; fica o ícone embutido, sem erro.
            const bool absent = status == 404;
            bool ok = absent || (reply->error() == QNetworkReply::NoError && status == 200 && isDrawing(data));
            if (ok && !absent) {
                QSaveFile out(dir + QLatin1Char('/') + file);
                ok = out.open(QIODevice::WriteOnly) && out.write(data) == data.size() && out.commit();
            }
            Download &download = m_downloads[id];
            ++download.done;
            if (!ok)
                ++download.failed;
            if (download.done < download.total) {
                emit packsChanged();
                return;
            }
            finish();
            bump();
        });
    }
    bump();
}

void IconResolver::bump()
{
    ++m_revision;
    emit changed();
    emit packsChanged();
}
