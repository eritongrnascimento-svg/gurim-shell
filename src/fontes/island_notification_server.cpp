#include "island_notification_server.h"
#include "notification_hints.h"
#include "plasmashell_restarter.h"

#include <QDBusAbstractAdaptor>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>

namespace {

const QString kService = QStringLiteral("org.freedesktop.Notifications");
const QString kPath = QStringLiteral("/org/freedesktop/Notifications");

// Os motivos de NotificationClosed na especificação.
constexpr uint kDismissed = 2;
constexpr uint kClosedByCall = 3;

} // namespace

// O objeto /org/freedesktop/Notifications: a especificação freedesktop (1.2), a resposta
// embutida e o "Não incomodar" do KDE, como o plasmashell os oferece (server_p.cpp).
class IslandNotificationsAdaptor : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.Notifications")
    Q_PROPERTY(bool Inhibited READ Inhibited)
public:
    IslandNotificationsAdaptor(QObject *host, IslandNotificationServer *server)
        : QDBusAbstractAdaptor(host), m_server(server)
    {
    }
    bool Inhibited() const { return m_server->inhibited(); }

public slots:
    QStringList GetCapabilities() const
    {
        return {QStringLiteral("body"), QStringLiteral("body-markup"), QStringLiteral("actions"),
                QStringLiteral("persistence"), QStringLiteral("inline-reply"), QStringLiteral("sound"),
                QStringLiteral("inhibitions")};
    }
    QString GetServerInformation(QString &vendor, QString &version, QString &specVersion) const
    {
        vendor = QStringLiteral("Ilha");
        version = QStringLiteral("1");
        specVersion = QStringLiteral("1.2");
        return QStringLiteral("Ilha");
    }
    uint Notify(const QString &appName, uint replacesId, const QString &appIcon, const QString &summary,
                const QString &body, const QStringList &actions, const QVariantMap &hints, int timeout)
    {
        Q_UNUSED(timeout) // a notificação fica na lista até ser lida ou limpa, como no mod
        return m_server->receive(notificationFromDBus(0, appName, appIcon, summary, body, actions, hints), replacesId);
    }
    void CloseNotification(uint id) { m_server->closeByApp(id); }
    uint Inhibit(const QString &desktopEntry, const QString &reason, const QVariantMap &hints, const QDBusMessage &message)
    {
        Q_UNUSED(desktopEntry) Q_UNUSED(reason) Q_UNUSED(hints)
        return m_server->inhibit(message.service());
    }
    void UnInhibit(uint cookie) { m_server->uninhibit(cookie); }

signals:
    void NotificationClosed(uint id, uint reason);
    void ActionInvoked(uint id, const QString &actionKey);
    void NotificationReplied(uint id, const QString &text);

private:
    IslandNotificationServer *m_server;
};

IslandNotificationServer::IslandNotificationServer(const QDBusConnection &bus, QObject *parent)
    : NotificationSource(parent)
    , m_bus(bus)
    , m_watcher(new QDBusServiceWatcher(kService, bus, QDBusServiceWatcher::WatchForOwnerChange, this))
    , m_inhibitors(new QDBusServiceWatcher(QString(), bus, QDBusServiceWatcher::WatchForUnregistration, this))
{
    connect(m_inhibitors, &QDBusServiceWatcher::serviceUnregistered, this, [this](const QString &gone) {
        m_inhibitors->removeWatchedService(gone);
        const bool was = inhibited();
        m_inhibitions.removeIf([&gone](const auto &entry) { return entry.value() == gone; });
        if (was && !inhibited())
            inhibitedChanged();
    });
    connect(m_watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [this](const QString &, const QString &, const QString &owner) {
                ++m_ownerQuery;
                setOwner(owner);
            });
    // Quem é o dono agora, para esmaecer a opção enquanto é o Plasma. Sem dono, a pergunta
    // falha e fica assim.
    QDBusMessage owner = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.DBus"), QStringLiteral("/org/freedesktop/DBus"),
                                                        QStringLiteral("org.freedesktop.DBus"), QStringLiteral("GetNameOwner"));
    owner << kService;
    const int query = ++m_ownerQuery;
    auto *asked = new QDBusPendingCallWatcher(m_bus.asyncCall(owner), this);
    connect(asked, &QDBusPendingCallWatcher::finished, this, [this, query](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusPendingReply<QString> name = *w;
        if (query == m_ownerQuery && !name.isError())
            setOwner(name.value());
    });
}

bool IslandNotificationServer::heldByOther() const
{
    return !m_owner.isEmpty() && m_owner != m_bus.baseService();
}

IslandNotificationServer::~IslandNotificationServer()
{
    release(); // sair não devolve nada: só desligar a opção reinicia o plasmashell
}

void IslandNotificationServer::setWanted(bool on)
{
    if (on == (m_object != nullptr))
        return;
    if (!on) {
        const bool wasOwning = m_owning;
        release();
        // O plasmashell não retoma o nome sozinho: só um reinício dele o pede de novo.
        if (wasOwning && m_restarter) {
            connect(m_restarter, &PlasmashellRestarter::trayChecked, this, [this](const QString &result) {
                m_trayMissing = result != QLatin1String("ja") && result != QLatin1String("posto");
                emit availableChanged();
            }, Qt::SingleShotConnection);
            m_restarter->giveBack();
        }
        return;
    }
    m_trayMissing = false;
    m_object = new QObject(this);
    m_adaptor = new IslandNotificationsAdaptor(m_object, this);
    m_bus.registerObject(kPath, m_object);
    m_tried = false;
    // Na fila e sem permitir troca: quem entra depois da ilha é recusado (pesquisa, situações 2 e 4).
    const auto reply = m_bus.interface()->registerService(kService, QDBusConnectionInterface::QueueService,
                                                          QDBusConnectionInterface::DontAllowReplacement);
    if (reply.isValid() && reply.value() == QDBusConnectionInterface::ServiceQueued)
        takeFromPlasmashell();
}

void IslandNotificationServer::release()
{
    if (!m_object)
        return;
    // Solta o nome, ou sai da fila. Fechada a conexão (uma falha), o barramento já o soltou.
    if (m_bus.isConnected())
        m_bus.interface()->unregisterService(kService);
    m_bus.unregisterObject(kPath);
    delete m_object;
    m_object = nullptr;
    m_adaptor = nullptr;
    setOwner(m_owner);
}

// Um reinício por ligada: o plasmashell morto deixa o nome para a ilha, na fila, e o novo é
// recusado. Se o dono é outro programa, reiniciar o plasmashell não adianta.
void IslandNotificationServer::takeFromPlasmashell()
{
    if (m_tried)
        return;
    m_tried = true;
    QDBusConnectionInterface *bus = m_bus.interface();
    const QString holder = bus->serviceOwner(kService).value();
    if (!m_restarter || holder.isEmpty() || holder != bus->serviceOwner(QStringLiteral("org.kde.plasmashell")).value()) {
        emit availableChanged(); // a opção mostra o motivo
        return;
    }
    m_restarting = true;
    connect(m_restarter, &PlasmashellRestarter::finished, this, [this] {
        m_restarting = false;
        emit availableChanged();
    }, Qt::SingleShotConnection);
    m_restarter->restart();
}

void IslandNotificationServer::setOwner(const QString &owner)
{
    const bool owning = m_object && !owner.isEmpty() && owner == m_bus.baseService();
    if (owner == m_owner && owning == m_owning)
        return;
    m_owner = owner;
    if (owning != m_owning) {
        m_owning = owning;
        // Outro dono recomeça os números; as da ilha não valem mais.
        m_live.clear();
        if (!m_inhibitions.isEmpty()) {
            m_inhibitions.clear();
            inhibitedChanged();
        }
    }
    emit availableChanged();
}

uint IslandNotificationServer::receive(const Notification &notification, uint replacesId)
{
    Notification n = notification;
    if (replacesId != 0 && m_live.contains(replacesId)) {
        n.id = replacesId;
    } else {
        if (++m_lastId == 0)
            ++m_lastId;
        n.id = m_lastId;
    }
    m_live.insert(n.id);
    emit notified(n);
    return n.id;
}

void IslandNotificationServer::closeByApp(uint id)
{
    if (!m_live.remove(id))
        return;
    emit closed(id);
    emit m_adaptor->NotificationClosed(id, kClosedByCall);
}

void IslandNotificationServer::dismiss(uint id)
{
    if (m_owning && m_live.remove(id))
        emit m_adaptor->NotificationClosed(id, kDismissed);
}

void IslandNotificationServer::invokeDefault(uint id)
{
    if (m_owning && m_live.contains(id))
        emit m_adaptor->ActionInvoked(id, QStringLiteral("default"));
}

void IslandNotificationServer::reply(uint id, const QString &text)
{
    if (m_owning && m_live.contains(id))
        emit m_adaptor->NotificationReplied(id, text);
}

uint IslandNotificationServer::inhibit(const QString &sender)
{
    if (++m_lastCookie == 0)
        ++m_lastCookie;
    const bool was = inhibited();
    m_inhibitions.insert(m_lastCookie, sender);
    m_inhibitors->addWatchedService(sender);
    if (!was)
        inhibitedChanged();
    return m_lastCookie;
}

void IslandNotificationServer::uninhibit(uint cookie)
{
    if (m_inhibitions.remove(cookie) && !inhibited())
        inhibitedChanged();
}

void IslandNotificationServer::inhibitedChanged()
{
    QDBusMessage changed = QDBusMessage::createSignal(kPath, QStringLiteral("org.freedesktop.DBus.Properties"),
                                                      QStringLiteral("PropertiesChanged"));
    changed << kService << QVariantMap{{QStringLiteral("Inhibited"), inhibited()}} << QStringList();
    m_bus.send(changed);
}

#include "island_notification_server.moc"
