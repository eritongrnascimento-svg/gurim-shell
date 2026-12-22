#include "plasma_notification_source.h"
#include "notification_hints.h"

#include <QDBusAbstractAdaptor>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>

namespace {

const QString kService = QStringLiteral("org.freedesktop.Notifications");
const QString kPath = QStringLiteral("/org/freedesktop/Notifications");
const QString kManager = QStringLiteral("org.kde.NotificationManager");
const QString kWatcherPath = QStringLiteral("/NotificationWatcher");

// Uma chamada ao dono do serviço. Nenhuma pode iniciá-lo: sem dono, o nome ativa o plasma_waitforname
// (docs/pesquisa/devolucao-das-notificacoes.md).
QDBusMessage call(const QString &to, const QString &interface, const QString &member, const QVariantList &args = {})
{
    QDBusMessage message = QDBusMessage::createMethodCall(to, kPath, interface, member);
    message.setArguments(args);
    message.setAutoStartService(false);
    return message;
}

// O objeto /NotificationWatcher que o Plasma chama (org.kde.NotificationWatcher).
class Watcher : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.NotificationWatcher")
public:
    Watcher(QObject *host, PlasmaNotificationSource *source) : QDBusAbstractAdaptor(host), m_source(source) {}

public slots:
    void Notify(uint id, const QString &appName, uint replacesId, const QString &appIcon, const QString &summary,
                const QString &body, const QStringList &actions, const QVariantMap &hints, int timeout,
                const QDBusMessage &message)
    {
        Q_UNUSED(replacesId) // o Plasma já dá o mesmo `id` à que substitui
        Q_UNUSED(timeout)
        Notification n = notificationFromDBus(id, appName, appIcon, summary, body, actions, hints);
        n.canReply = false; // observando, a resposta não chega ao aplicativo
        m_source->receive(message.service(), n);
    }
    void CloseNotification(uint id, const QDBusMessage &message) { m_source->receiveClose(message.service(), id); }

private:
    PlasmaNotificationSource *m_source;
};

} // namespace

PlasmaNotificationSource::PlasmaNotificationSource(const QDBusConnection &bus, QObject *parent)
    : NotificationSource(parent)
    , m_bus(bus)
    , m_serviceWatcher(new QDBusServiceWatcher(kService, bus, QDBusServiceWatcher::WatchForOwnerChange, this))
{
    auto *host = new QObject(this);
    new Watcher(host, this);
    m_bus.registerObject(kWatcherPath, host);
    // O plasmashell reiniciado é um dono novo: ele precisa saber da Ilha de novo.
    connect(m_serviceWatcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [this](const QString &, const QString &, const QString &owner) {
                ++m_probe;
                setOwner(QString());
                if (!owner.isEmpty())
                    probe();
            });
    probe();
}

PlasmaNotificationSource::~PlasmaNotificationSource()
{
    if (available())
        m_bus.send(call(m_owner, kManager, QStringLiteral("UnRegisterWatcher")));
    m_bus.unregisterObject(kWatcherPath);
}

void PlasmaNotificationSource::probe()
{
    // Quem é o dono agora; depois, tudo vai ao nome único dele, que é quem chama o observador.
    const int probe = ++m_probe;
    QDBusMessage owner = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.DBus"), QStringLiteral("/org/freedesktop/DBus"),
                                                        QStringLiteral("org.freedesktop.DBus"), QStringLiteral("GetNameOwner"));
    owner << kService;
    auto *asked = new QDBusPendingCallWatcher(m_bus.asyncCall(owner), this);
    connect(asked, &QDBusPendingCallWatcher::finished, this, [this, probe](QDBusPendingCallWatcher *a) {
        a->deleteLater();
        const QDBusPendingReply<QString> name = *a;
        if (probe != m_probe || name.isError())
            return;
        const QString owner = name.value();
        auto *introspect = new QDBusPendingCallWatcher(
            m_bus.asyncCall(call(owner, QStringLiteral("org.freedesktop.DBus.Introspectable"), QStringLiteral("Introspect"))), this);
        connect(introspect, &QDBusPendingCallWatcher::finished, this, [this, probe, owner](QDBusPendingCallWatcher *w) {
            w->deleteLater();
            const QDBusPendingReply<QString> reply = *w;
            if (probe != m_probe || reply.isError()
                || !reply.value().contains(QLatin1String("<interface name=\"org.kde.NotificationManager\">")))
                return;
            auto *registered = new QDBusPendingCallWatcher(m_bus.asyncCall(call(owner, kManager, QStringLiteral("RegisterWatcher"))), this);
            connect(registered, &QDBusPendingCallWatcher::finished, this, [this, probe, owner](QDBusPendingCallWatcher *r) {
                r->deleteLater();
                if (probe == m_probe && !r->isError())
                    setOwner(owner);
            });
        });
    });
}

void PlasmaNotificationSource::setOwner(const QString &owner)
{
    if (owner == m_owner)
        return;
    m_owner = owner;
    emit availableChanged();
}

void PlasmaNotificationSource::invokeDefault(uint id)
{
    if (available())
        m_bus.send(call(m_owner, kManager, QStringLiteral("InvokeAction"), {id, QStringLiteral("default")}));
}

void PlasmaNotificationSource::receive(const QString &sender, const Notification &notification)
{
    if (available() && sender == m_owner)
        emit notified(notification);
}

void PlasmaNotificationSource::receiveClose(const QString &sender, uint id)
{
    if (available() && sender == m_owner)
        emit closed(id);
}

#include "plasma_notification_source.moc"
