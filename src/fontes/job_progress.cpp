#include "job_progress.h"

#include <QCoreApplication>
#include <QDBusArgument>
#include <QDBusPendingCallWatcher>
#include <QDBusServiceWatcher>
#include <QDBusVirtualObject>
#include <QTimer>

namespace {
const QString kUnity = QStringLiteral("com.canonical.Unity.LauncherEntry");
const QString kV3 = QStringLiteral("org.kde.JobViewV3");
const QString kV2 = QStringLiteral("org.kde.JobViewV2");

// Só lê o que passa; nunca responde (um monitor que manda algo é desligado pelo barramento).
class JobMonitor : public QDBusVirtualObject {
public:
    std::function<void(const QDBusMessage &)> onCall;
    bool handleMessage(const QDBusMessage &message, const QDBusConnection &) override
    {
        if (message.type() == QDBusMessage::MethodCallMessage && onCall)
            onCall(message);
        return true;
    }
    QString introspect(const QString &) const override { return {}; }
};

QVariantMap mapOf(const QVariant &argument)
{
    return qdbus_cast<QVariantMap>(argument.value<QDBusArgument>());
}

// Mod: ProgressFromBrowsers (13008-13024): Edge, Chrome, Firefox, Brave, Opera e Vivaldi.
bool isBrowser(const QString &uri)
{
    for (const char *name : {"chrom", "firefox", "brave", "opera", "vivaldi", "edge", "librewolf"}) {
        if (uri.contains(QLatin1String(name), Qt::CaseInsensitive))
            return true;
    }
    return false;
}

// A origem de uma cópia é local (ou de uma pasta de rede); um download, de um endereço da web.
bool isDownload(const QString &source)
{
    for (const char *scheme : {"http:", "https:", "ftp:", "ftps:"}) {
        if (source.startsWith(QLatin1String(scheme), Qt::CaseInsensitive))
            return true;
    }
    return false;
}

int rank(int state)
{
    return state == ProgressState::Error ? 4 : state == ProgressState::Paused ? 3 : state == ProgressState::Normal ? 2 : state == ProgressState::Indeterminate ? 1 : 0;
}
}

JobProgress::JobProgress(const QDBusConnection &bus, QObject *parent)
    : QObject(parent)
    , m_bus(bus)
{
}

JobProgress::~JobProgress()
{
    stop();
}

void JobProgress::setWanted(QObject *client, bool wanted)
{
    const bool was = watching();
    if (wanted && !m_clients.contains(client)) {
        m_clients.insert(client);
        connect(client, &QObject::destroyed, this, [this](QObject *gone) { setWanted(gone, false); });
    } else if (!wanted) {
        m_clients.remove(client);
    }
    if (watching() && !was)
        start();
    else if (!watching() && was)
        stop();
}

void JobProgress::start()
{
    m_watcher = new QDBusServiceWatcher(this);
    m_watcher->setConnection(m_bus);
    m_watcher->setWatchMode(QDBusServiceWatcher::WatchForUnregistration);
    connect(m_watcher, &QDBusServiceWatcher::serviceUnregistered, this, &JobProgress::onServiceGone);
    m_bus.connect(QString(), QString(), kUnity, QStringLiteral("Update"), this, SLOT(onLauncherEntry(QString, QVariantMap, QDBusMessage)));

    // A conexão do monitor é só dele: BecomeMonitor a torna só de escuta, e a da ilha segue com os
    // nomes e as notificações.
    static int counter = 0;
    m_monitorName = QStringLiteral("ilha-trabalhos-%1").arg(++counter);
    QDBusConnection monitor = QDBusConnection::connectToBus(QDBusConnection::SessionBus, m_monitorName);
    if (!monitor.isConnected()) {
        QDBusConnection::disconnectFromBus(m_monitorName);
        m_monitorName.clear();
        setJobsAvailable(false, QCoreApplication::translate("JobProgress", "Não deu para conectar ao barramento para observar os trabalhos"));
        return;
    }
    auto *object = new JobMonitor;
    object->onCall = [this](const QDBusMessage &message) { onJobCall(message); };
    m_monitor = object;
    monitor.registerVirtualObject(QStringLiteral("/"), object, QDBusConnection::SubPath);
    QDBusMessage call = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.DBus"), QStringLiteral("/org/freedesktop/DBus"),
                                                       QStringLiteral("org.freedesktop.DBus.Monitoring"), QStringLiteral("BecomeMonitor"));
    call << QStringList{QStringLiteral("type='method_call',interface='%1'").arg(kV3), QStringLiteral("type='method_call',interface='%1'").arg(kV2)}
         << 0u;
    auto *pending = new QDBusPendingCallWatcher(monitor.asyncCall(call), this);
    connect(pending, &QDBusPendingCallWatcher::finished, this, [this, pending] {
        pending->deleteLater();
        if (pending->isError() && !m_monitorName.isEmpty()) {
            setJobsAvailable(false, QCoreApplication::translate("JobProgress", "O barramento não deixou observar os trabalhos do Plasma"));
            stop();
        } else {
            setJobsAvailable(true, QString());
        }
    });
}

void JobProgress::stop()
{
    m_bus.disconnect(QString(), QString(), kUnity, QStringLiteral("Update"), this, SLOT(onLauncherEntry(QString, QVariantMap, QDBusMessage)));
    if (!m_monitorName.isEmpty()) {
        {
            QDBusConnection monitor(m_monitorName);
            monitor.unregisterObject(QStringLiteral("/"), QDBusConnection::UnregisterTree);
        }
        QDBusConnection::disconnectFromBus(m_monitorName);
        m_monitorName.clear();
    }
    delete m_monitor;
    m_monitor = nullptr;
    delete m_watcher;
    m_watcher = nullptr;
    m_watched.clear();
    if (!m_entries.isEmpty()) {
        m_entries.clear();
        recompute();
    }
}

void JobProgress::setJobsAvailable(bool available, const QString &reason)
{
    if (available == m_jobsAvailable && reason == m_jobsReason)
        return;
    m_jobsAvailable = available;
    m_jobsReason = reason;
    emit availabilityChanged();
}

void JobProgress::watchOwner(const QString &owner)
{
    if (m_watcher && !owner.isEmpty() && !m_watched.contains(owner)) {
        m_watched.insert(owner);
        m_watcher->addWatchedService(owner);
    }
}

void JobProgress::onServiceGone(const QString &service)
{
    m_watched.remove(service);
    dropOwner(service);
}

void JobProgress::dropOwner(const QString &owner)
{
    bool any = false;
    for (auto it = m_entries.begin(); it != m_entries.end();) {
        if (it->owner == owner) {
            it = m_entries.erase(it);
            any = true;
        } else {
            ++it;
        }
    }
    if (any)
        recompute();
}

// O progresso no ícone do app (Unity LauncherEntry): `progress` de 0 a 1 e `progress-visible`; só o
// que mudou vem em cada sinal.
void JobProgress::onLauncherEntry(const QString &uri, const QVariantMap &properties, const QDBusMessage &message)
{
    const QString owner = message.service();
    const QString key = QStringLiteral("u|%1|%2").arg(owner, uri);
    if (!properties.contains(QLatin1String("progress")) && !properties.contains(QLatin1String("progress-visible")))
        return;
    Entry entry = m_entries.value(key);
    entry.owner = owner;
    entry.browser = isBrowser(uri);
    entry.copy = false;
    if (properties.contains(QLatin1String("progress"))) {
        entry.permille = qBound(0, qRound(properties.value(QStringLiteral("progress")).toDouble() * 1000), 1000);
        entry.hasPercent = true;
    }
    const bool visible = properties.contains(QLatin1String("progress-visible")) ? properties.value(QStringLiteral("progress-visible")).toBool()
                                                                                : entry.state != ProgressState::None;
    entry.state = visible ? ProgressState::Normal : ProgressState::None;
    if (!visible) {
        remove(key);
        return;
    }
    watchOwner(owner);
    m_entries.insert(key, entry);
    recompute();
}

void JobProgress::onJobCall(const QDBusMessage &message)
{
    const QString interface = message.interface();
    const QString member = message.member();
    const QString owner = message.service();
    const QString key = QStringLiteral("j|%1|%2").arg(owner, message.path());
    const QList<QVariant> args = message.arguments();
    if (interface == kV3) {
        if (member == QLatin1String("update") && args.size() == 1)
            applyJob(key, owner, mapOf(args.at(0)));
        else if (member == QLatin1String("terminate") && args.size() >= 1)
            endJob(key, args.at(0).toUInt() > 1); // 1: o usuário cancelou (KJob::KilledJobError)
    } else if (interface == kV2 && args.size() >= 1) {
        if (member == QLatin1String("setPercent"))
            applyJob(key, owner, {{QStringLiteral("percent"), args.at(0)}});
        else if (member == QLatin1String("setSuspended"))
            applyJob(key, owner, {{QStringLiteral("suspended"), args.at(0)}});
        else if (member == QLatin1String("setDescriptionField") && args.size() >= 3 && args.at(0).toUInt() == 0)
            applyJob(key, owner, {{QStringLiteral("descriptionValue1"), args.at(2)}});
        else if (member == QLatin1String("terminate"))
            endJob(key, !args.at(0).toString().isEmpty());
    }
}

// Cada chamada traz só o que mudou: o trabalho junta o que já veio. Os nomes dos arquivos que vêm
// junto nunca são guardados nem escritos em lugar nenhum.
void JobProgress::applyJob(const QString &key, const QString &owner, const QVariantMap &properties)
{
    Entry entry = m_entries.value(key);
    if (entry.error)
        return;
    entry.owner = owner;
    entry.copy = m_entries.contains(key) ? entry.copy : true;
    if (properties.contains(QLatin1String("percent"))) {
        entry.permille = qBound(0, int(properties.value(QStringLiteral("percent")).toUInt()) * 10, 1000);
        entry.hasPercent = true;
    }
    if (properties.contains(QLatin1String("suspended")))
        entry.suspended = properties.value(QStringLiteral("suspended")).toBool();
    if (properties.contains(QLatin1String("descriptionValue1")))
        entry.copy = !isDownload(properties.value(QStringLiteral("descriptionValue1")).toString());
    entry.state = entry.suspended ? ProgressState::Paused : entry.hasPercent ? ProgressState::Normal : ProgressState::Indeterminate;
    watchOwner(owner);
    m_entries.insert(key, entry);
    recompute();
}

void JobProgress::endJob(const QString &key, bool failed)
{
    if (!failed || !m_entries.contains(key)) {
        remove(key);
        return;
    }
    // Um erro fica vermelho um instante (no Windows o botão da barra de tarefas fica assim até o app
    // limpar); o Plasma não guarda estado.
    Entry &entry = m_entries[key];
    entry.error = true;
    entry.state = ProgressState::Error;
    recompute();
    QTimer::singleShot(m_errorHoldMs, this, [this, key] { remove(key); });
}

void JobProgress::remove(const QString &key)
{
    if (m_entries.remove(key))
        recompute();
}

// O que o mod diz à ilha (13060-13076, 13136-13137): o pior estado (erro, pausado, normal, sem valor)
// e, entre os do mesmo estado, o menor valor; só cópias, só navegadores.
void JobProgress::recompute()
{
    ProgressReading reading;
    int value = 1000;
    bool copy = true;
    bool browsers = true;
    for (const Entry &entry : std::as_const(m_entries)) {
        if (entry.state == ProgressState::None)
            continue;
        if (rank(entry.state) > rank(reading.state)) {
            reading.state = entry.state;
            value = entry.permille;
        } else if (rank(entry.state) == rank(reading.state)) {
            value = qMin(value, entry.permille);
        }
        copy = copy && entry.copy;
        browsers = browsers && entry.browser;
    }
    if (reading.state != ProgressState::None) {
        reading.permille = value;
        reading.copy = copy;
        reading.browsers = browsers;
    }
    if (reading == m_reading)
        return;
    m_reading = reading;
    emit changed();
}
