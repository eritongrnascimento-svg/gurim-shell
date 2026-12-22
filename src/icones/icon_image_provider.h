// Leva o módulo Ícones ao Qt Quick: as imagens em "image://icones/<ícone>?c=<cor>&r=<revisão>"
// (o endereço que IconResolver::source dá) e o próprio módulo como `icones` nos componentes.
#pragma once

#include "icones/icon_resolver.h"

#include <QPointer>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickImageProvider>
#include <QUrlQuery>

class IconImageProvider : public QQuickImageProvider {
public:
    explicit IconImageProvider(IconResolver *icons)
        : QQuickImageProvider(QQuickImageProvider::Image)
        , m_icons(icons)
    {
    }

    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override
    {
        const int side = qMax(requestedSize.width(), requestedSize.height()) > 0
            ? qMax(requestedSize.width(), requestedSize.height()) : 24;
        const QUrlQuery query(id.section(QLatin1Char('?'), 1));
        QColor color(QLatin1Char('#') + query.queryItemValue(QStringLiteral("c")));
        if (!color.isValid())
            color = Qt::white;
        const QString name = id.section(QLatin1Char('?'), 0, 0);
        // "s": um conjunto do clima (IconResolver::weatherSource).
        const int set = query.queryItemValue(QStringLiteral("s")).toInt();
        QImage image = !m_icons ? QImage()
            : set > 0           ? m_icons->weatherImage(name, set, side, color)
                                : m_icons->image(name, side, color);
        if (image.isNull()) { // ícone desconhecido: nada, em vez de um erro do Image
            image = QImage(side, side, QImage::Format_ARGB32_Premultiplied);
            image.fill(Qt::transparent);
        }
        if (size)
            *size = image.size();
        return image;
    }

private:
    QPointer<IconResolver> m_icons;
};

// Sem um módulo dado (testes de outras partes), um só com o pacote embutido.
inline void installIcons(QQmlEngine *engine, IconResolver *icons = nullptr)
{
    if (!icons)
        icons = new IconResolver(QString(), QUrl(), engine);
    engine->addImageProvider(QStringLiteral("icones"), new IconImageProvider(icons));
    engine->rootContext()->setContextProperty(QStringLiteral("icones"), icons);
}
