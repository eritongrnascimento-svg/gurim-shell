#include "aplicativo/app_icon_watch.h"

#include <QDBusConnection>
#include <QGuiApplication>
#include <QQuickItem>
#include <QQuickWindow>
#include <QUrl>

AppIconWatch::AppIconWatch(QObject *parent)
    : QObject(parent)
{
    // Vários avisos seguidos valem por um, e o KIconLoader desta sessão esvazia o cache dele antes.
    m_soon.setSingleShot(true);
    m_soon.setInterval(400);
    connect(&m_soon, &QTimer::timeout, this, &AppIconWatch::reloadWindows);
    // O Qt Quick guarda por 30 s as imagens que ninguém mais usa: um painel aberto nesse intervalo
    // ainda pegaria a antiga.
    m_later.setSingleShot(true);
    m_later.setInterval(35000);
    connect(&m_later, &QTimer::timeout, this, &AppIconWatch::reloadWindows);
    QDBusConnection::sessionBus().connect(QString(), QStringLiteral("/KIconLoader"), QStringLiteral("org.kde.KIconLoader"),
                                          QStringLiteral("iconChanged"), this, SLOT(iconChanged()));
}

void AppIconWatch::iconChanged()
{
    m_soon.start();
    m_later.start();
}

void AppIconWatch::reloadWindows()
{
    const auto windows = QGuiApplication::allWindows();
    for (QWindow *window : windows) {
        if (auto *quick = qobject_cast<QQuickWindow *>(window))
            reload(quick->contentItem());
    }
}

int AppIconWatch::reload(QQuickItem *item)
{
    if (!item)
        return 0;
    int count = 0;
    if (item->inherits("QQuickImage") && item->property("source").toUrl().toString().startsWith(QLatin1String("image://app/"))) {
        // Mudar `cache` recarrega a imagem sem tocar no `source` (que é uma ligação do QML);
        // desligado, ela vem do provedor e não da memória do Qt Quick.
        if (!item->property("cache").toBool())
            item->setProperty("cache", true);
        item->setProperty("cache", false);
        ++count;
    }
    const auto children = item->childItems();
    for (QQuickItem *child : children)
        count += reload(child);
    return count;
}
