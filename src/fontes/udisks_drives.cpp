#include "udisks_drives.h"

#include "dbus_calls.h"

#include <QDBusArgument>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QTimer>

#include <algorithm>

namespace {
const QString kService = QStringLiteral("org.freedesktop.UDisks2");
const QString kRoot = QStringLiteral("/org/freedesktop/UDisks2");
const QString kManager = QStringLiteral("org.freedesktop.DBus.ObjectManager");
const QString kBlock = QStringLiteral("org.freedesktop.UDisks2.Block");
const QString kFilesystem = QStringLiteral("org.freedesktop.UDisks2.Filesystem");
const QString kDrive = QStringLiteral("org.freedesktop.UDisks2.Drive");
// O mod tenta ejetar 3 vezes (59847).
constexpr int kAttempts = 3;

using Managed = QMap<QDBusObjectPath, QMap<QString, QVariantMap>>;

// O primeiro ponto de montagem do volume, ou vazio se ele não está montado (MountPoints é aay).
QString mountPoint(const QVariantMap &filesystem)
{
    const QList<QByteArray> points = qdbus_cast<QList<QByteArray>>(filesystem.value(QStringLiteral("MountPoints")));
    return points.isEmpty() ? QString() : QString::fromUtf8(points.first());
}

QString baseName(const QString &path)
{
    return path.mid(path.lastIndexOf(u'/') + 1);
}
} // namespace

// Um ejetar em andamento: o que desmontar ainda, e a que dispositivo o desligar depois.
struct UdisksDrives::Job {
    QStringList mounted;
    QString drive;
    bool ejectable = false;
    bool canPowerOff = false;
    int attempts = 0;
    std::function<void(bool)> done;
};

UdisksDrives::UdisksDrives(const QDBusConnection &bus, QObject *parent)
    : QObject(parent)
    , m_bus(bus)
{
    qDBusRegisterMetaType<Managed>();
    qDBusRegisterMetaType<QList<QByteArray>>();
    auto *watcher = new QDBusServiceWatcher(kService, m_bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, [this](const QString &, const QString &, const QString &owner) {
        setAvailable(!owner.isEmpty());
        refresh();
    });
    // Rodando agora, ou que o barramento inicia sob demanda (o udisksd sai quando ninguém o usa).
    const QString bus_ = QStringLiteral("org.freedesktop.DBus");
    DBusCalls::call(m_bus, bus_, QStringLiteral("/org/freedesktop/DBus"), bus_, QStringLiteral("NameHasOwner"), {kService}, this,
                    [this](const QDBusMessage &reply) { setAvailable(reply.arguments().value(0).toBool() || m_available); });
    DBusCalls::call(m_bus, bus_, QStringLiteral("/org/freedesktop/DBus"), bus_, QStringLiteral("ListActivatableNames"), {}, this,
                    [this](const QDBusMessage &reply) {
                        setAvailable(reply.arguments().value(0).toStringList().contains(kService) || m_available);
                    });
    // Um volume que chega ou sai, ou que monta ou desmonta: listados de novo (mod: 110930).
    m_bus.connect(kService, kRoot, kManager, QStringLiteral("InterfacesAdded"), this, SLOT(refresh()));
    m_bus.connect(kService, kRoot, kManager, QStringLiteral("InterfacesRemoved"), this, SLOT(refresh()));
    m_bus.connect(kService, QString(), DBusCalls::kProperties, QStringLiteral("PropertiesChanged"), this, SLOT(refresh()));
}

void UdisksDrives::setAvailable(bool available)
{
    if (available == m_available)
        return;
    m_available = available;
    emit availableChanged();
}

void UdisksDrives::setWanted(QObject *client, bool wanted)
{
    const bool was = watching();
    if (wanted && !m_clients.contains(client)) {
        m_clients.insert(client);
        connect(client, &QObject::destroyed, this, [this](QObject *gone) { setWanted(gone, false); });
    } else if (!wanted) {
        m_clients.remove(client);
    }
    if (watching() && !was) {
        refresh();
    } else if (!watching() && was) {
        // Ninguém quer: a lista esvazia, e a próxima começa sem avisos (mod: 111634-111640).
        m_drives.clear();
        m_objects.clear();
        m_listedOnce = false;
        emit changed();
    }
}

void UdisksDrives::refresh()
{
    if (!watching())
        return;
    if (m_listing) {
        m_again = true;
        return;
    }
    m_listing = true;
    QDBusMessage call = QDBusMessage::createMethodCall(kService, kRoot, kManager, QStringLiteral("GetManagedObjects"));
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        const QDBusPendingReply<Managed> reply = *w;
        w->deleteLater();
        m_listing = false;
        m_objects.clear();
        if (!reply.isError()) {
            const Managed managed = reply.value();
            for (auto it = managed.cbegin(); it != managed.cend(); ++it)
                m_objects.insert(it.key().path(), it.value());
        }
        if (watching())
            rebuild();
        if (m_again) {
            m_again = false;
            refresh();
        }
    });
}

// Os volumes com sistema de arquivos de discos removíveis ou USB (mod: DRIVE_REMOVABLE, ou fixo no
// barramento USB, 59669; um disco externo USB é fixo para o Windows). Um volume sem mídia legível
// não existe aqui (59671).
void UdisksDrives::rebuild()
{
    QList<DriveInfo> drives;
    for (auto it = m_objects.cbegin(); it != m_objects.cend(); ++it) {
        const QMap<QString, QVariantMap> &interfaces = it.value();
        if (!interfaces.contains(kFilesystem) || !interfaces.contains(kBlock))
            continue;
        const QVariantMap &block = interfaces.value(kBlock);
        const QString drivePath = block.value(QStringLiteral("Drive")).value<QDBusObjectPath>().path();
        const QVariantMap drive = m_objects.value(drivePath).value(kDrive);
        if (block.value(QStringLiteral("HintIgnore")).toBool() || drive.isEmpty())
            continue;
        if (!drive.value(QStringLiteral("Removable")).toBool() && drive.value(QStringLiteral("ConnectionBus")).toString() != QLatin1String("usb"))
            continue;
        DriveInfo info;
        info.key = it.key();
        info.label = block.value(QStringLiteral("IdLabel")).toString();
        info.device = baseName(it.key());
        info.size = block.value(QStringLiteral("Size")).toULongLong();
        info.mounted = !mountPoint(interfaces.value(kFilesystem)).isEmpty();
        drives << info;
    }
    const QList<DriveInfo> before = m_drives;
    const bool first = !m_listedOnce;
    m_listedOnce = true;
    if (drives == before && !first)
        return;
    m_drives = drives;
    emit changed();
    // Chegou o que não estava na lista de antes; a primeira lista não avisa (mod: ListDrives(0), 111633).
    if (!first)
        for (const DriveInfo &drive : drives)
            if (std::none_of(before.cbegin(), before.cend(), [&drive](const DriveInfo &old) { return old.key == drive.key; }))
                emit arrived(drive);
}

void UdisksDrives::open(const QString &key, std::function<void(const QString &)> done)
{
    const QVariantMap filesystem = m_objects.value(key).value(kFilesystem);
    if (filesystem.isEmpty()) {
        done(QString());
        return;
    }
    if (const QString path = mountPoint(filesystem); !path.isEmpty()) {
        done(path);
        return;
    }
    // O Plasma não monta sozinho: monta (o polkit cuida da permissão) e abre onde ficou.
    DBusCalls::call(m_bus, kService, key, kFilesystem, QStringLiteral("Mount"), {QVariantMap()}, this,
                    [done](const QDBusMessage &reply) {
                        done(reply.type() == QDBusMessage::ReplyMessage ? reply.arguments().value(0).toString() : QString());
                    });
}

void UdisksDrives::eject(const QString &key, std::function<void(bool)> done)
{
    const QVariantMap block = m_objects.value(key).value(kBlock);
    const QString drivePath = block.value(QStringLiteral("Drive")).value<QDBusObjectPath>().path();
    const QVariantMap drive = m_objects.value(drivePath).value(kDrive);
    if (drive.isEmpty()) {
        done(false);
        return;
    }
    auto job = std::make_shared<Job>();
    job->drive = drivePath;
    job->ejectable = drive.value(QStringLiteral("Ejectable")).toBool();
    job->canPowerOff = drive.value(QStringLiteral("CanPowerOff")).toBool();
    job->done = std::move(done);
    // Todos os volumes do dispositivo (o mod ejeta o dispositivo, não a letra, 59820).
    for (auto it = m_objects.cbegin(); it != m_objects.cend(); ++it)
        if (it.value().value(kBlock).value(QStringLiteral("Drive")).value<QDBusObjectPath>().path() == drivePath
            && !mountPoint(it.value().value(kFilesystem)).isEmpty())
            job->mounted << it.key();
    unmountThenPowerOff(job);
}

// Desmonta o próximo volume; sem mais nenhum, desliga o dispositivo.
void UdisksDrives::unmountThenPowerOff(const std::shared_ptr<Job> &job)
{
    if (job->mounted.isEmpty()) {
        powerOff(job);
        return;
    }
    DBusCalls::call(m_bus, kService, job->mounted.first(), kFilesystem, QStringLiteral("Unmount"), {QVariantMap()}, this,
                    [this, job](const QDBusMessage &reply) {
                        if (reply.type() != QDBusMessage::ReplyMessage) {
                            retryOrFail(job);
                            return;
                        }
                        job->mounted.removeFirst();
                        unmountThenPowerOff(job);
                    });
}

// O disco com mídia removível sai da leitora (Eject); o dispositivo USB é desligado (PowerOff),
// o "remover com segurança" do Windows. Depois de ejetar, o dispositivo pode já ter sumido: o
// desligar que falha então não desfaz o ejetar.
void UdisksDrives::powerOff(const std::shared_ptr<Job> &job)
{
    auto turnOff = [this, job] {
        if (!job->canPowerOff) {
            job->done(true);
            return;
        }
        DBusCalls::call(m_bus, kService, job->drive, kDrive, QStringLiteral("PowerOff"), {QVariantMap()}, this,
                        [this, job](const QDBusMessage &reply) {
                            if (reply.type() == QDBusMessage::ReplyMessage || job->ejectable)
                                job->done(true);
                            else
                                retryOrFail(job);
                        });
    };
    if (!job->ejectable) {
        turnOff();
        return;
    }
    DBusCalls::call(m_bus, kService, job->drive, kDrive, QStringLiteral("Eject"), {QVariantMap()}, this,
                    [this, job, turnOff](const QDBusMessage &reply) {
                        if (reply.type() == QDBusMessage::ReplyMessage)
                            turnOff();
                        else
                            retryOrFail(job);
                    });
}

// O sistema pode negar por um instante enquanto solta o dispositivo (mod: 59846).
void UdisksDrives::retryOrFail(const std::shared_ptr<Job> &job)
{
    if (++job->attempts >= kAttempts) {
        job->done(false);
        return;
    }
    QTimer::singleShot(m_retryMs, this, [this, job] { unmountThenPowerOff(job); });
}
