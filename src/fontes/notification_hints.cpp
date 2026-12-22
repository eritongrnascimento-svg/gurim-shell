#include "notification_hints.h"

#include <QBuffer>
#include <QDBusArgument>
#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QTextDocumentFragment>
#include <QUrl>

QString pictureData(QImage image)
{
    // A pílula e a lista mostram a foto pequena: guardar mais que isso não serve.
    if (image.width() > 96 || image.height() > 96)
        image = image.scaled(96, 96, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    QByteArray png;
    QBuffer buffer(&png);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "PNG");
    return QStringLiteral("data:image/png;base64,") + QString::fromLatin1(png.toBase64());
}

namespace {

// Um app em Flatpak (o Chrome, e com ele o WhatsApp Web) grava a foto no /tmp dele e manda esse
// caminho; o /tmp do sandbox fica fora do /tmp do sistema, em $XDG_RUNTIME_DIR/.flatpak/<app>/tmp.
// Quando o caminho não existe aqui, procura lá.
QString hostPath(const QString &path)
{
    if (path.isEmpty() || QFileInfo(path).isFile() || !path.startsWith(QLatin1String("/tmp/")))
        return path;
    const QString runtime = qEnvironmentVariable("XDG_RUNTIME_DIR");
    if (runtime.isEmpty())
        return path;
    const QString rest = path.mid(4); // "/..." depois de /tmp
    if (rest.contains(QLatin1String("/../")))
        return path;
    const QDir flatpak(runtime + QStringLiteral("/.flatpak"));
    for (const QString &app : flatpak.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QString candidate = flatpak.filePath(app) + QStringLiteral("/tmp") + rest;
        if (QFileInfo(candidate).isFile())
            return candidate;
    }
    return path;
}

// A foto de image-data (iiibiiay): largura, altura, bytes por linha, alfa, bits por canal,
// canais e os bytes. Vem de qualquer aplicativo, então só entra se os números baterem.
QString pictureFrom(const QDBusArgument &argument)
{
    int width = 0, height = 0, stride = 0, bits = 0, channels = 0;
    bool alpha = false;
    QByteArray bytes;
    argument.beginStructure();
    argument >> width >> height >> stride >> alpha >> bits >> channels >> bytes;
    argument.endStructure();
    constexpr int kLargest = 2048;
    if (width <= 0 || height <= 0 || width > kLargest || height > kLargest || bits != 8
        || (channels != 3 && channels != 4) || stride < width * channels
        || bytes.size() < qint64(stride) * (height - 1) + width * channels)
        return {};
    const QImage::Format format = channels == 3 ? QImage::Format_RGB888
        : alpha ? QImage::Format_RGBA8888 : QImage::Format_RGBX8888;
    return pictureData(QImage(reinterpret_cast<const uchar *>(bytes.constData()), width, height, stride, format));
}

// A foto de quem enviou: image-data (ou os nomes antigos), senão image-path quando é um
// arquivo. Um nome de ícone não é foto.
QString pictureFrom(const QVariantMap &hints)
{
    for (const char *key : {"image-data", "image_data", "icon_data"}) {
        const QVariant value = hints.value(QLatin1String(key));
        if (value.canConvert<QDBusArgument>())
            return pictureFrom(value.value<QDBusArgument>());
    }
    for (const char *key : {"image-path", "image_path"}) {
        const QString hint = hints.value(QLatin1String(key)).toString();
        const QUrl url = hint.startsWith(QLatin1String("file://")) ? QUrl(hint)
            : hint.startsWith(QLatin1Char('/')) ? QUrl::fromLocalFile(hint) : QUrl();
        if (!url.isLocalFile())
            continue;

        // Alguns apps (notadamente notificações do navegador) apontam para uma miniatura
        // temporária em /tmp e a apagam assim que Notify retorna. O QML carrega a foto em
        // segundo plano, então guardar só o URL fazia o aviso chegar sem imagem. Tiramos uma
        // cópia pequena agora, enquanto o arquivo ainda existe.
        const QString path = hostPath(url.toLocalFile());
        const QFileInfo info(path);
        if (!info.isFile() || info.size() <= 0 || info.size() > 16 * 1024 * 1024)
            continue;
        QImageReader reader(path);
        reader.setAutoTransform(true);
        const QSize native = reader.size();
        if (!native.isValid() || native.width() <= 0 || native.height() <= 0
            || native.width() > 4096 || native.height() > 4096)
            continue;
        // só reduz: uma foto menor que 96 px fica como veio
        if (native.width() > 96 || native.height() > 96)
            reader.setScaledSize(native.scaled(QSize(96, 96), Qt::KeepAspectRatio));
        const QImage image = reader.read();
        if (!image.isNull())
            return pictureData(image);
    }
    return {};
}

// O corpo pode ter a marcação simples da especificação (b, i, u, a, img).
QString plainText(const QString &body)
{
    if (!body.contains(QLatin1Char('<')) && !body.contains(QLatin1Char('&')))
        return body;
    return QTextDocumentFragment::fromHtml(body).toPlainText();
}

} // namespace

Notification notificationFromDBus(uint id, const QString &appName, const QString &appIcon, const QString &summary, const QString &body,
                                  const QStringList &actions, const QVariantMap &hints)
{
    Notification n;
    n.id = id;
    n.appName = appName;
    n.appIcon = appIcon.startsWith(QLatin1String("file://")) ? QUrl(appIcon).toLocalFile() : appIcon;
    if (n.appIcon.startsWith(QLatin1Char('/')))
        n.appIcon = hostPath(n.appIcon);
    // Um nome de ícone em image-path (o `notify-send -i` manda assim, com o app_icon vazio) é o
    // ícone do aplicativo, não uma foto.
    for (const char *key : {"image-path", "image_path"}) {
        const QString name = hints.value(QLatin1String(key)).toString();
        if (n.appIcon.isEmpty() && !name.contains(QLatin1Char('/')) && !name.contains(QLatin1Char(':')))
            n.appIcon = name;
    }
    n.desktopEntry = hints.value(QStringLiteral("desktop-entry")).toString();
    n.summary = summary;
    n.body = plainText(body);
    n.image = pictureFrom(hints);
    n.imageCircle = hints.value(QStringLiteral("hint-crop")).toString() == QLatin1String("circle");
    // Uma foto na internet fica à parte: só baixada com a opção (WebPictures), nunca pelo
    // desenho.
    for (const char *key : {"image-path", "image_path"}) {
        const QString path = hints.value(QLatin1String(key)).toString();
        if (path.startsWith(QLatin1String("https://"), Qt::CaseInsensitive))
            n.webPicture = path;
    }
    // O arquivo de que ela fala (KNotification::setUrls), como a captura que o Spectacle salvou.
    for (const QString &url : hints.value(QStringLiteral("x-kde-urls")).toStringList()) {
        if (QUrl(url).isLocalFile()) {
            n.file = url;
            break;
        }
    }
    // Crítica (urgência 2) ou uma chamada chegando: passa pelo "Não incomodar", como no Plasma.
    const bool call = hints.value(QStringLiteral("category")).toString() == QLatin1String("call.incoming");
    n.urgent = hints.value(QStringLiteral("urgency")).toInt() == 2 || call;
    n.loop = call;
    // As ações vêm aos pares: a chave e o texto.
    for (qsizetype i = 0; i + 1 < actions.size(); i += 2) {
        n.hasDefault = n.hasDefault || actions.at(i) == QLatin1String("default");
        n.canReply = n.canReply || actions.at(i) == QLatin1String("inline-reply");
    }
    n.replyPlaceholder = hints.value(QStringLiteral("x-kde-reply-placeholder-text")).toString();
    // O som pedido; os aplicativos do KDE (x-kde-eventId) tocam o seu pelo KNotification.
    const QString file = hints.value(QStringLiteral("sound-file")).toString();
    const QString name = hints.value(QStringLiteral("sound-name")).toString();
    if (hints.value(QStringLiteral("suppress-sound")).toBool())
        n.sound = QStringLiteral("silent");
    else if (!file.isEmpty())
        n.sound = file;
    else if (!name.isEmpty())
        n.sound = name;
    else if (hints.contains(QStringLiteral("x-kde-eventId")))
        n.sound = QStringLiteral("silent");
    return n;
}
