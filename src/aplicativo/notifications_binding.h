// Liga a fonte de notificações ao modelo da ilha: o que chega e o que o aplicativo retira vão
// ao modelo; a ação padrão pedida por um clique vai à fonte. Só um clique gera pedido.
// Usado pelo aplicativo e pelos testes.
#pragma once

#include "armazenamento/settings_store.h"
#include "catalogo/options_catalog.h"
#include "fontes/island_notification_server.h"
#include "fontes/notification_source.h"
#include "fontes/web_pictures.h"
#include "modelo/island_model.h"

#include <QCoreApplication>
#include <memory>

// Com `own` (a ilha como serviço de notificações), vale quem está cuidando agora: a ilha,
// enquanto é a dona do serviço, ou a observação do Plasma. A troca recomeça a lista, porque
// os números de um não valem no outro.
inline void bindNotificationSource(NotificationSource &watched, IslandModel &model, NotificationSource *own = nullptr)
{
    NotificationsModel *notifications = model.notifications();
    auto active = std::make_shared<NotificationSource *>(nullptr);
    auto apply = [&watched, own, notifications, active] {
        NotificationSource *now = own && own->available() ? own : watched.available() ? &watched : nullptr;
        if (now != *active && *active && now)
            notifications->setAvailable(false);
        *active = now;
        notifications->setAvailable(now != nullptr);
        notifications->setPlaysSounds(now && now == own);
    };
    for (NotificationSource *source : {&watched, own}) {
        if (!source)
            continue;
        QObject::connect(source, &NotificationSource::availableChanged, notifications, apply);
        QObject::connect(source, &NotificationSource::notified, notifications, [source, active, notifications](const Notification &n) {
            if (*active == source)
                notifications->add(n);
        });
        QObject::connect(source, &NotificationSource::closed, notifications, &NotificationsModel::remove);
    }
    apply();
    QObject::connect(notifications, &NotificationsModel::defaultActionRequested, notifications, [active](uint id) {
        if (*active)
            (*active)->invokeDefault(id);
    });
    QObject::connect(notifications, &NotificationsModel::replyRequested, notifications, [active](uint id, const QString &text) {
        if (*active)
            (*active)->reply(id, text);
    });
    QObject::connect(notifications, &NotificationsModel::dismissed, notifications, [active](uint id) {
        if (*active)
            (*active)->dismiss(id);
    });
}

// Sem a observação (outro serviço de notificações, ou um Plasma sem a interface), as opções
// que dependem dela ficam esmaecidas com o motivo (decisão 0002); a ilha segue sem o sino.
inline void bindNotificationOptions(IslandModel &model, OptionsCatalog &catalog)
{
    NotificationsModel *notifications = model.notifications();
    auto apply = [notifications, &catalog] {
        catalog.setSourceMissing({QStringLiteral("pref:Bell"), QStringLiteral("pref:NotificationApps"),
                                  QStringLiteral("pref:GroupApps"), QStringLiteral("pref:FoldApps")},
                                 notifications->available()
                                     ? QString()
                                     : QCoreApplication::translate("bindings", "Esta versão do Plasma não deixa observar as notificações"));
        catalog.setSourceMissing({QStringLiteral("pref:NoticeDnd")},
                                 notifications->doNotDisturbAvailable()
                                     ? QString()
                                     : QCoreApplication::translate("bindings", "Esta versão do Plasma não deixa ver o “Não incomodar”"));
    };
    QObject::connect(notifications, &NotificationsModel::changed, &catalog, apply);
    apply();
}

// "A ilha cuida das notificações e dos sons" (islandOwnsNotifications, decisão 0007): ligada, a
// ilha pede o serviço e, se o plasmashell é o dono, o reinicia para herdá-lo; desligada, solta o
// serviço, recoloca Notificações na bandeja se faltar (a nota manda recolocar à mão se não deu)
// e reinicia o plasmashell. Se, ligada, ela não ficou com o serviço, só observa e a opção
// diz por quê (uma nota, sem esmaecer: desligar e ligar de novo tenta outra vez).
inline void bindNotificationOwnership(SettingsStore &store, IslandNotificationServer &server, OptionsCatalog &catalog)
{
    auto apply = [&store, &server, &catalog] {
        server.setWanted(store.value(QStringLiteral("islandOwnsNotifications")).toInt() != 0);
        catalog.setSourceNote({QStringLiteral("pref:OwnNotifications")},
                              server.failedToTake()
                                  ? QCoreApplication::translate("bindings", "A ilha não conseguiu ficar com as notificações: outro programa "
                                                                "continua com o serviço. Desligue e ligue a opção para tentar de novo")
                              : server.trayMissing()
                                  ? QCoreApplication::translate("bindings", "As notificações voltaram ao Plasma, mas a ilha não conseguiu "
                                                                "recolocar o miniaplicativo Notificações na bandeja do sistema: recoloque-o à mão")
                                  : QString());
    };
    QObject::connect(&store, &SettingsStore::valueChanged, &server, [apply](const QString &key) {
        if (key == QLatin1String("islandOwnsNotifications"))
            apply();
    });
    QObject::connect(&server, &NotificationSource::availableChanged, &catalog, apply);
    apply();
}

// bannerWebPictures: com a opção, as fotos https de quem enviou são baixadas.
inline void bindWebPictures(SettingsStore &store, WebPictures &pictures)
{
    auto apply = [&store, &pictures] { pictures.setEnabled(store.value(QStringLiteral("bannerWebPictures")).toInt() != 0); };
    QObject::connect(&store, &SettingsStore::valueChanged, &pictures, apply);
    apply();
}
