// Serviço de notificações simulado, para o barramento privado dos testes.
// Imita o plasmashell: dono de org.freedesktop.Notifications, com ou sem a interface
// org.kde.NotificationManager que permite observar. Fica na sua própria conexão, então o que
// ele manda aos observadores atravessa o barramento como no Plasma (server_p.cpp, v6.8.3).
#pragma once

#include <QDBusAbstractAdaptor>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QStringList>

class FakeNotificationManager : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.NotificationManager")
public:
    explicit FakeNotificationManager(QObject *parent) : QDBusAbstractAdaptor(parent) {}
    QStringList watchers;  // os nomes únicos de quem se registrou
    QStringList invoked;   // "id ação" de cada InvokeAction
public slots:
    void RegisterWatcher(const QDBusMessage &message) { watchers << message.service(); }
    void UnRegisterWatcher(const QDBusMessage &message) { watchers.removeAll(message.service()); }
    void InvokeAction(uint id, const QString &action) { invoked << QString::number(id) + QLatin1Char(' ') + action; }
};

// A interface do serviço em si: anota quem pede para fechar uma notificação dele.
class FakeNotificationsServer : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.Notifications")
public:
    explicit FakeNotificationsServer(QObject *parent) : QDBusAbstractAdaptor(parent) {}
    QStringList closed;
public slots:
    void CloseNotification(uint id) { closed << QString::number(id); }
};

class FakeNotifications : public QObject {
    Q_OBJECT
public:
    enum Kind { Plasma, WithoutWatching };

    explicit FakeNotifications(Kind kind, const QString &name = QStringLiteral("falso-plasmashell"))
        : m_bus(QDBusConnection::connectToBus(QDBusConnection::SessionBus, name))
    {
        server = new FakeNotificationsServer(this);
        if (kind == Plasma)
            manager = new FakeNotificationManager(this);
        m_bus.registerObject(QStringLiteral("/org/freedesktop/Notifications"), this);
        // As opções do plasmashell (server_p.cpp:103-105): toma o nome de quem permite troca,
        // não entra na fila e ninguém toma dele.
        registered = m_bus.interface()
                         ->registerService(QStringLiteral("org.freedesktop.Notifications"),
                                           QDBusConnectionInterface::ReplaceExistingService,
                                           QDBusConnectionInterface::DontAllowReplacement)
                         .value()
            == QDBusConnectionInterface::ServiceRegistered;
        // O nome do plasmashell, na mesma conexão do serviço: a ilha só reinicia se o dono é ele.
        if (kind == Plasma)
            m_bus.interface()->registerService(QStringLiteral("org.kde.plasmashell"), QDBusConnectionInterface::DontQueueService,
                                               QDBusConnectionInterface::DontAllowReplacement);
    }

    ~FakeNotifications() override
    {
        m_bus.interface()->unregisterService(QStringLiteral("org.kde.plasmashell"));
        m_bus.unregisterService(QStringLiteral("org.freedesktop.Notifications"));
        m_bus.unregisterObject(QStringLiteral("/org/freedesktop/Notifications"));
        QDBusConnection::disconnectFromBus(m_bus.name());
    }

    QString uniqueName() const { return m_bus.baseService(); }

    // Uma notificação nova, mandada a cada observador como o Plasma manda.
    void notify(uint id, const QString &app, const QString &summary, const QString &body,
                const QStringList &actions = {}, const QVariantMap &hints = {}, uint replaces = 0,
                const QString &icon = {})
    {
        for (const QString &watcher : manager->watchers)
            send(watcher, QStringLiteral("Notify"),
                 {id, app, replaces, icon, summary, body, actions, hints, -1});
    }
    // O aplicativo retirou a notificação: o único fechamento que o Plasma repassa.
    void revoke(uint id)
    {
        for (const QString &watcher : manager->watchers)
            send(watcher, QStringLiteral("CloseNotification"), {id});
    }

    bool registered = false; // ficou com o nome
    FakeNotificationManager *manager = nullptr;
    FakeNotificationsServer *server = nullptr;

private:
    void send(const QString &watcher, const QString &member, const QVariantList &args)
    {
        QDBusMessage message = QDBusMessage::createMethodCall(watcher, QStringLiteral("/NotificationWatcher"),
                                                              QStringLiteral("org.kde.NotificationWatcher"), member);
        message.setArguments(args);
        m_bus.call(message, QDBus::NoBlock);
    }

    QDBusConnection m_bus;
};
