// As notificações do Plasma, observadas pela interface interna dele (nível C, decisão 0002):
// org.kde.NotificationManager.RegisterWatcher em org.freedesktop.Notifications, e o Plasma
// passa a chamar Notify e CloseNotification no objeto /NotificationWatcher da Ilha.
// Nunca pede o nome do serviço; o único pedido ao Plasma além de observar é InvokeAction.
#pragma once

#include "notification_source.h"

#include <QDBusConnection>

class QDBusServiceWatcher;

class PlasmaNotificationSource : public NotificationSource {
    Q_OBJECT
public:
    explicit PlasmaNotificationSource(const QDBusConnection &bus, QObject *parent = nullptr);
    ~PlasmaNotificationSource() override;

    bool available() const override { return !m_owner.isEmpty(); }
    void invokeDefault(uint id) override;

    // Chamados pelo objeto /NotificationWatcher, com o remetente; só o dono do serviço vale.
    void receive(const QString &sender, const Notification &notification);
    void receiveClose(const QString &sender, uint id);

private:
    // Pergunta ao dono do serviço se dá para observar e, dando, registra a Ilha.
    void probe();
    void setOwner(const QString &owner);

    QDBusConnection m_bus;
    QDBusServiceWatcher *m_serviceWatcher;
    QString m_owner; // o nome único do serviço que aceitou a Ilha; vazio indisponível
    int m_probe = 0; // a sondagem em curso: respostas de uma anterior são ignoradas
};
