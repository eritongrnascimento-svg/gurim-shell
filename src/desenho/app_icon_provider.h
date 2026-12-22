// Os ícones dos aplicativos ao Qt Quick: "image://app/<nome>", o provedor que todas as superfícies
// da ilha (a pílula, os painéis, as configurações) instalam.
#pragma once

#include <QDir>
#include <QIcon>
#include <QImage>
#include <QQuickImageProvider>
#include <QSettings>
#include <QStandardPaths>
#include <QUrl>

// Os ícones dos aplicativos (o app em foco, o mixer, os avisos, a mídia...):
// "image://app/<nome do tema, caminho ou .desktop>", pelo tema de ícones do sistema; o que o tema
// não conhece vale como o nome de um .desktop (o `desktop-entry` do aviso, o `DesktopEntry` do
// MPRIS) e leva o ícone dele; desconhecido, nada (um pixel transparente: quem desenha põe a inicial).
//
// shortcut: o ícone é pedido uma vez por tela desenhada, sem a nova tentativa com espera crescente
// do mod (AppIconRetryAt, 93621): trocar o tema de ícones só vale ao reabrir a ilha; refazer com um
// observador do tema se isso incomodar.
class AppIconProvider : public QQuickImageProvider {
public:
    AppIconProvider() : QQuickImageProvider(QQuickImageProvider::Image) {}

    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override
    {
        const QString icon = QUrl::fromPercentEncoding(id.toUtf8());
        const QSize wanted = requestedSize.isValid() && !requestedSize.isEmpty() ? requestedSize : QSize(32, 32);
        const auto themed = [&wanted](const QString &name) { return QIcon::fromTheme(name).pixmap(wanted).toImage(); };
        QImage image = QDir::isAbsolutePath(icon) ? QImage(icon) : themed(icon);
        // shortcut: o nome do .desktop só casa com o arquivo de mesmo nome (o `DesktopEntry` do MPRIS e o
        // `desktop-entry` do aviso o dão assim) e o nome do som, só em minúsculas; trocar por uma busca
        // no catálogo de apps se um app comum ficar sem ícone.
        if (image.isNull() && !icon.isEmpty() && !QDir::isAbsolutePath(icon)) {
            // O nome de um .desktop (também o que o som informa, "Firefox", minúsculo): o ícone dele.
            for (const QString &entry : {icon, icon.toLower()}) {
                const QString path = QStandardPaths::locate(QStandardPaths::ApplicationsLocation, entry + QLatin1String(".desktop"));
                const QString named = path.isEmpty() ? QString()
                    : QSettings(path, QSettings::IniFormat).value(QStringLiteral("Desktop Entry/Icon")).toString();
                if (!named.isEmpty())
                    image = QDir::isAbsolutePath(named) ? QImage(named) : themed(named);
                if (image.isNull() && entry == icon.toLower())
                    image = themed(entry);
                if (!image.isNull())
                    break;
            }
        }
        if (image.isNull()) {
            image = QImage(1, 1, QImage::Format_ARGB32_Premultiplied);
            image.fill(Qt::transparent);
        } else if (image.size() != wanted) {
            image = image.scaled(wanted, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }
        if (size)
            *size = image.size();
        return image;
    }
};

