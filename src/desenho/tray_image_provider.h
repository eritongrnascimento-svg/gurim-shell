// Leva os ícones da bandeja ao Qt Quick: "image://bandeja/<revisão>/<id>" (o endereço que
// TrayModel::items dá), na medida pedida.
#pragma once

#include "app_icon_provider.h"
#include "modelo/tray_model.h"

#include <QDir>
#include <QIcon>
#include <QPointer>
#include <QQmlEngine>
#include <QQuickImageProvider>
#include <QSettings>
#include <QStandardPaths>
#include <QUrl>

class TrayImageProvider : public QQuickImageProvider {
public:
    explicit TrayImageProvider(TrayModel *tray) : QQuickImageProvider(QQuickImageProvider::Image), m_tray(tray) {}

    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override
    {
        // Os ids têm '/': tudo depois da revisão é o id.
        const QString item = QUrl::fromPercentEncoding(id.mid(id.indexOf(QLatin1Char('/')) + 1).toUtf8());
        QImage image = m_tray ? m_tray->icon(item) : QImage();
        if (image.isNull()) { // ícone desconhecido: nada, em vez de um erro do Image
            image = QImage(1, 1, QImage::Format_ARGB32_Premultiplied);
            image.fill(Qt::transparent);
        } else if (requestedSize.isValid() && !requestedSize.isEmpty()) {
            image = image.scaled(requestedSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }
        if (size)
            *size = image.size();
        return image;
    }

private:
    QPointer<TrayModel> m_tray;
};

// `model`: o modelo da ilha (IslandModel), de onde vem a bandeja. Instala também os ícones
// dos aplicativos.
inline void installTrayIcons(QQmlEngine *engine, QObject *model)
{
    engine->addImageProvider(QStringLiteral("app"), new AppIconProvider);
    engine->addImageProvider(QStringLiteral("bandeja"),
                             new TrayImageProvider(model ? model->property("tray").value<TrayModel *>() : nullptr));
}
