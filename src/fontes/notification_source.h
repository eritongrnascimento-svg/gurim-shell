// Fonte do sistema: as notificações (decisões 0003 e 0007). Duas: a observação das do Plasma,
// enquanto ele é o dono do serviço (PlasmaNotificationSource), e, com a opção "A ilha cuida das
// notificações e dos sons" ligada (o padrão), a própria ilha como o serviço (IslandNotificationServer).
// Usada pelos aplicativos com notificações na pílula, pelo sino, pelos avisos e pela lista.
#pragma once

#include "modelo/notification_state.h"

#include <QObject>

class NotificationSource : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;

    // Dá para observar: o serviço é do Plasma e aceitou a Ilha como observadora.
    virtual bool available() const = 0;
    // Executa a ação padrão da notificação no aplicativo que a enviou.
    virtual void invokeDefault(uint id) = 0;
    // Só quem é o serviço de notificações: manda a resposta escrita no aviso ao aplicativo, e
    // avisa que a pessoa limpou a notificação.
    virtual void reply(uint id, const QString &text) { Q_UNUSED(id) Q_UNUSED(text) }
    virtual void dismiss(uint id) { Q_UNUSED(id) }

signals:
    void availableChanged();
    // Uma notificação nova, ou uma que substitui a de mesmo `id`.
    void notified(const Notification &notification);
    // O aplicativo retirou a notificação.
    void closed(uint id);
};
