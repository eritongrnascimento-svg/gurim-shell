#include "mpris_media_source.h"

#include <QDBusArgument>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>

#include <algorithm>
#include <cmath>

namespace {
const QString kPrefix = QStringLiteral("org.mpris.MediaPlayer2.");
const QString kPath = QStringLiteral("/org/mpris/MediaPlayer2");
const QString kRoot = QStringLiteral("org.mpris.MediaPlayer2");
const QString kPlayer = QStringLiteral("org.mpris.MediaPlayer2.Player");
const QString kProperties = QStringLiteral("org.freedesktop.DBus.Properties");
const QString kBus = QStringLiteral("org.freedesktop.DBus");

// Um a{sv} dentro de uma variante chega como QDBusArgument.
QVariantMap toMap(const QVariant &value)
{
    if (value.canConvert<QDBusArgument>())
        return qdbus_cast<QVariantMap>(value.value<QDBusArgument>());
    return value.toMap();
}

QStringList toStrings(const QVariant &value)
{
    if (value.canConvert<QDBusArgument>())
        return qdbus_cast<QStringList>(value.value<QDBusArgument>());
    return value.toStringList();
}

constexpr double kMicro = 1e6;
// Mais que um ano não é música nem vídeo: é uma transmissão ao vivo (o Chromium manda INT64_MAX).
constexpr double kLongest = 365.0 * 24 * 3600;

// mpris:length em segundos; 0 (sem linha do tempo) se inválida, negativa ou enorme.
double toDuration(const QVariant &length)
{
    const double seconds = length.toDouble() / kMicro;
    return std::isfinite(seconds) && seconds > 0 && seconds < kLongest ? seconds : 0;
}
} // namespace

// Um reprodutor: os seus valores e os sinais dele.
class MprisPlayerWatch : public QObject {
    Q_OBJECT
public:
    MprisPlayerWatch(MprisMediaSource *source, const QString &name) : QObject(source), m_source(source)
    {
        player.id = name;
        QDBusConnection &bus = source->m_bus;
        bus.connect(name, kPath, kProperties, QStringLiteral("PropertiesChanged"), this,
                    SLOT(propertiesChanged(QString, QVariantMap, QStringList)));
        bus.connect(name, kPath, kPlayer, QStringLiteral("Seeked"), this, SLOT(seeked(qlonglong)));
        for (const QString &interface : {kRoot, kPlayer}) {
            QDBusMessage getAll = QDBusMessage::createMethodCall(name, kPath, kProperties, QStringLiteral("GetAll"));
            getAll << interface;
            whenAnswered(bus.asyncCall(getAll), [this, interface](const QDBusMessage &reply) {
                apply(interface, toMap(reply.arguments().value(0)));
            });
        }
        QDBusMessage pid = QDBusMessage::createMethodCall(kBus, QStringLiteral("/org/freedesktop/DBus"), kBus,
                                                          QStringLiteral("GetConnectionUnixProcessID"));
        pid << name;
        whenAnswered(bus.asyncCall(pid), [this](const QDBusMessage &reply) {
            player.pid = reply.arguments().value(0).toLongLong();
            emit m_source->changed();
        });
    }
    ~MprisPlayerWatch() override
    {
        QDBusConnection &bus = m_source->m_bus;
        bus.disconnect(player.id, kPath, kProperties, QStringLiteral("PropertiesChanged"), this,
                       SLOT(propertiesChanged(QString, QVariantMap, QStringList)));
        bus.disconnect(player.id, kPath, kPlayer, QStringLiteral("Seeked"), this, SLOT(seeked(qlonglong)));
    }

    MediaPlayer player;
    qint64 kdePid = 0; // kde:pid: o navegador que o plasma-browser-integration representa

private slots:
    void propertiesChanged(const QString &interface, const QVariantMap &changed, const QStringList &)
    {
        apply(interface, changed);
        // Position não é avisada: lida de novo quando a música ou o estado mudam.
        if (interface == kPlayer
            && (changed.contains(QStringLiteral("Metadata")) || changed.contains(QStringLiteral("PlaybackStatus"))))
            readPosition();
    }
    void seeked(qlonglong position)
    {
        player.position = position / kMicro;
        ++player.positionSerial;
        emit m_source->changed();
    }

private:
    template <typename Answer> void whenAnswered(const QDBusPendingCall &call, Answer answer)
    {
        auto *watcher = new QDBusPendingCallWatcher(call, this);
        connect(watcher, &QDBusPendingCallWatcher::finished, this, [watcher, answer] {
            watcher->deleteLater();
            if (!watcher->isError())
                answer(watcher->reply());
        });
    }

    void readPosition()
    {
        QDBusMessage get = QDBusMessage::createMethodCall(player.id, kPath, kProperties, QStringLiteral("Get"));
        get << kPlayer << QStringLiteral("Position");
        whenAnswered(m_source->m_bus.asyncCall(get), [this](const QDBusMessage &reply) {
            apply(kPlayer, {{QStringLiteral("Position"), reply.arguments().value(0).value<QDBusVariant>().variant()}});
        });
    }

    void apply(const QString &interface, const QVariantMap &values)
    {
        auto has = [&values](const char *key) { return values.contains(QLatin1String(key)); };
        auto flag = [&values](const char *key) { return values.value(QLatin1String(key)).toBool(); };
        if (interface == kRoot) {
            if (has("Identity"))
                player.identity = values.value(QStringLiteral("Identity")).toString();
            if (has("DesktopEntry"))
                player.desktopEntry = values.value(QStringLiteral("DesktopEntry")).toString();
            if (has("CanRaise"))
                player.canRaise = flag("CanRaise");
        } else if (interface == kPlayer) {
            if (has("PlaybackStatus")) {
                const QString status = values.value(QStringLiteral("PlaybackStatus")).toString();
                player.status = status == QLatin1String("Playing") ? MediaPlayer::Playing
                              : status == QLatin1String("Paused")  ? MediaPlayer::Paused
                                                                   : MediaPlayer::Stopped;
            }
            if (has("Metadata")) {
                const QVariantMap metadata = toMap(values.value(QStringLiteral("Metadata")));
                player.title = metadata.value(QStringLiteral("xesam:title")).toString();
                player.artist = toStrings(metadata.value(QStringLiteral("xesam:artist"))).join(QStringLiteral(", "));
                player.artUrl = metadata.value(QStringLiteral("mpris:artUrl")).toString();
                const QVariant track = metadata.value(QStringLiteral("mpris:trackid"));
                player.trackId = track.canConvert<QDBusObjectPath>() ? track.value<QDBusObjectPath>().path()
                                                                     : track.toString();
                player.duration = toDuration(metadata.value(QStringLiteral("mpris:length")));
                kdePid = metadata.value(QStringLiteral("kde:pid")).toLongLong();
            }
            if (has("Position")) {
                player.position = values.value(QStringLiteral("Position")).toLongLong() / kMicro;
                ++player.positionSerial;
            }
            if (has("CanGoNext"))
                player.canNext = flag("CanGoNext");
            if (has("CanGoPrevious"))
                player.canPrevious = flag("CanGoPrevious");
            if (has("CanPlay"))
                m_canPlay = flag("CanPlay");
            if (has("CanPause"))
                m_canPause = flag("CanPause");
            player.canPlayPause = m_canPlay || m_canPause;
            if (has("CanSeek"))
                player.canSeek = flag("CanSeek");
        }
        emit m_source->changed();
    }

    MprisMediaSource *m_source;
    bool m_canPlay = false;
    bool m_canPause = false;
};

MprisMediaSource::MprisMediaSource(const QDBusConnection &bus, QObject *parent)
    : MediaSource(parent), m_bus(bus)
{
    m_bus.connect(kBus, QStringLiteral("/org/freedesktop/DBus"), kBus, QStringLiteral("NameOwnerChanged"), this,
                  SLOT(nameOwnerChanged(QString, QString, QString)));
    const QDBusMessage list = QDBusMessage::createMethodCall(kBus, QStringLiteral("/org/freedesktop/DBus"), kBus,
                                                             QStringLiteral("ListNames"));
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(list), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        watcher->deleteLater();
        const QDBusPendingReply<QStringList> reply = *watcher;
        if (reply.isError())
            return;
        for (const QString &name : reply.value())
            if (name.startsWith(kPrefix))
                add(name);
    });
}

MprisMediaSource::~MprisMediaSource() = default;

MediaState MprisMediaSource::state() const
{
    // Um conteúdo, uma ficha: como o Mpris2FilterProxyModel do Plasma (libkmpris), esconde o
    // reprodutor cujo dono do nome tem o pid que outro reprodutor manda em kde:pid. Quem manda é o
    // plasma-browser-integration (kde:pid = getppid(), o navegador), e o escondido é o MPRIS nativo
    // do navegador (org.mpris.MediaPlayer2.brave.instance<pid>). O Plasma não exclui o próprio
    // reprodutor; aqui sim ("outro"), o que na prática dá no mesmo (o pai do host nunca é o host).
    MediaState state;
    for (const QString &name : m_order) {
        const MediaPlayer &player = m_players.value(name)->player;
        const bool covered = player.pid > 0
                          && std::any_of(m_players.cbegin(), m_players.cend(), [&](const MprisPlayerWatch *other) {
                                 return other->player.id != name && other->kdePid == player.pid;
                             });
        if (!covered)
            state.players.append(player);
    }
    return state;
}

void MprisMediaSource::nameOwnerChanged(const QString &name, const QString &, const QString &newOwner)
{
    if (!name.startsWith(kPrefix))
        return;
    remove(name);
    if (!newOwner.isEmpty())
        add(name);
}

void MprisMediaSource::add(const QString &name)
{
    if (m_players.contains(name))
        return;
    m_order.append(name);
    m_players.insert(name, new MprisPlayerWatch(this, name));
    emit changed();
}

void MprisMediaSource::remove(const QString &name)
{
    if (MprisPlayerWatch *watch = m_players.take(name)) {
        m_order.removeOne(name);
        delete watch;
        emit changed();
    }
}

void MprisMediaSource::call(const QString &player, const QString &interface, const QString &method,
                            const QVariantList &arguments)
{
    if (!m_players.contains(player))
        return;
    QDBusMessage message = QDBusMessage::createMethodCall(player, kPath, interface, method);
    message.setArguments(arguments);
    m_bus.asyncCall(message);
}

void MprisMediaSource::playPause(const QString &player)
{
    call(player, kPlayer, QStringLiteral("PlayPause"));
}

void MprisMediaSource::previous(const QString &player)
{
    call(player, kPlayer, QStringLiteral("Previous"));
}

void MprisMediaSource::next(const QString &player)
{
    call(player, kPlayer, QStringLiteral("Next"));
}

void MprisMediaSource::setPosition(const QString &player, double seconds)
{
    const MprisPlayerWatch *watch = m_players.value(player);
    if (!watch)
        return;
    const qlonglong target = qRound64(seconds * kMicro);
    // Sem a música (mpris:trackid), só dá para pular a partir de onde está.
    if (watch->player.trackId.isEmpty())
        call(player, kPlayer, QStringLiteral("Seek"), {target - qRound64(watch->player.position * kMicro)});
    else
        call(player, kPlayer, QStringLiteral("SetPosition"),
             {QVariant::fromValue(QDBusObjectPath(watch->player.trackId)), target});
}

void MprisMediaSource::raise(const QString &player)
{
    call(player, kRoot, QStringLiteral("Raise"));
}

#include "mpris_media_source.moc"
