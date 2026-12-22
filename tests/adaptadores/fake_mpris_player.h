// Reprodutor de mídia simulado, para o barramento privado dos testes: dono de
// org.mpris.MediaPlayer2.<nome>, com as interfaces org.mpris.MediaPlayer2 e .Player.
// Cada um tem a sua conexão, como um aplicativo de verdade: o caminho do objeto é fixo.
#pragma once

#include <QDBusAbstractAdaptor>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QStringList>
#include <QVariantMap>

// As propriedades das duas interfaces e os comandos recebidos.
struct FakeMprisValues {
    QVariantMap root;
    QVariantMap player;
    QStringList calls; // "PlayPause", "SetPosition /musica/1 90000000"...
};

class FakeMprisRoot : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2")
    Q_PROPERTY(QString Identity READ identity)
    Q_PROPERTY(QString DesktopEntry READ desktopEntry)
    Q_PROPERTY(bool CanRaise READ canRaise)
public:
    FakeMprisRoot(QObject *parent, FakeMprisValues *values) : QDBusAbstractAdaptor(parent), m(values) {}
    QString identity() const { return m->root.value(QStringLiteral("Identity")).toString(); }
    QString desktopEntry() const { return m->root.value(QStringLiteral("DesktopEntry")).toString(); }
    bool canRaise() const { return m->root.value(QStringLiteral("CanRaise")).toBool(); }
public slots:
    void Raise() { m->calls << QStringLiteral("Raise"); }
    void Quit() { m->calls << QStringLiteral("Quit"); }

private:
    FakeMprisValues *m;
};

class FakeMprisControls : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2.Player")
    Q_PROPERTY(QString PlaybackStatus READ status)
    Q_PROPERTY(QVariantMap Metadata READ metadata)
    Q_PROPERTY(qlonglong Position READ position)
    Q_PROPERTY(bool CanGoNext READ canGoNext)
    Q_PROPERTY(bool CanGoPrevious READ canGoPrevious)
    Q_PROPERTY(bool CanPlay READ canPlay)
    Q_PROPERTY(bool CanPause READ canPause)
    Q_PROPERTY(bool CanSeek READ canSeek)
    Q_PROPERTY(bool CanControl READ canControl)
public:
    FakeMprisControls(QObject *parent, FakeMprisValues *values) : QDBusAbstractAdaptor(parent), m(values) {}
    QVariant value(const char *name) const { return m->player.value(QLatin1String(name)); }
    QString status() const { return value("PlaybackStatus").toString(); }
    QVariantMap metadata() const { return value("Metadata").toMap(); }
    qlonglong position() const { return value("Position").toLongLong(); }
    bool canGoNext() const { return value("CanGoNext").toBool(); }
    bool canGoPrevious() const { return value("CanGoPrevious").toBool(); }
    bool canPlay() const { return value("CanPlay").toBool(); }
    bool canPause() const { return value("CanPause").toBool(); }
    bool canSeek() const { return value("CanSeek").toBool(); }
    bool canControl() const { return true; }
public slots:
    void PlayPause() { m->calls << QStringLiteral("PlayPause"); }
    void Play() { m->calls << QStringLiteral("Play"); }
    void Pause() { m->calls << QStringLiteral("Pause"); }
    void Stop() { m->calls << QStringLiteral("Stop"); }
    void Next() { m->calls << QStringLiteral("Next"); }
    void Previous() { m->calls << QStringLiteral("Previous"); }
    void Seek(qlonglong offset) { m->calls << QStringLiteral("Seek %1").arg(offset); }
    void SetPosition(const QDBusObjectPath &track, qlonglong position)
    {
        m->calls << QStringLiteral("SetPosition %1 %2").arg(track.path()).arg(position);
    }
signals:
    void Seeked(qlonglong position);

private:
    FakeMprisValues *m;
};

class FakeMprisPlayer : public QObject {
    Q_OBJECT
public:
    static inline const QString kPath = QStringLiteral("/org/mpris/MediaPlayer2");

    // Um reprodutor tocando "Garota de Ipanema", de Tom Jobim, com 3:20 e a capa em `art`.
    explicit FakeMprisPlayer(const QString &name, const QString &art = QString())
        : m_name(QStringLiteral("org.mpris.MediaPlayer2.") + name),
          m_bus(QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("falso-") + name))
    {
        values.root = {{QStringLiteral("Identity"), QStringLiteral("Tocador ") + name},
                       {QStringLiteral("DesktopEntry"), name},
                       {QStringLiteral("CanRaise"), true}};
        values.player = {{QStringLiteral("PlaybackStatus"), QStringLiteral("Playing")},
                         {QStringLiteral("Metadata"), metadata(QStringLiteral("/musica/1"),
                                                               QStringLiteral("Garota de Ipanema"),
                                                               QStringLiteral("Tom Jobim"), 200, art)},
                         {QStringLiteral("Position"), qlonglong(30'000'000)},
                         {QStringLiteral("CanGoNext"), true},
                         {QStringLiteral("CanGoPrevious"), true},
                         {QStringLiteral("CanPlay"), true},
                         {QStringLiteral("CanPause"), true},
                         {QStringLiteral("CanSeek"), true}};
        new FakeMprisRoot(this, &values);
        controls = new FakeMprisControls(this, &values);
        m_bus.registerObject(kPath, this);
        m_bus.registerService(m_name);
    }

    ~FakeMprisPlayer() override
    {
        m_bus.unregisterService(m_name);
        m_bus.unregisterObject(kPath);
        QDBusConnection::disconnectFromBus(m_bus.name());
    }

    static QVariantMap metadata(const QString &track, const QString &title, const QString &artist, int seconds,
                                const QString &art = QString())
    {
        QVariantMap map{{QStringLiteral("mpris:trackid"), QVariant::fromValue(QDBusObjectPath(track))},
                        {QStringLiteral("xesam:title"), title},
                        {QStringLiteral("xesam:artist"), QStringList{artist}},
                        {QStringLiteral("mpris:length"), qlonglong(seconds) * 1'000'000}};
        if (!art.isEmpty())
            map.insert(QStringLiteral("mpris:artUrl"), art);
        return map;
    }

    // Muda uma propriedade de org.mpris.MediaPlayer2.Player e avisa, como o MPRIS manda.
    void change(const QString &property, const QVariant &value)
    {
        values.player.insert(property, value);
        QDBusMessage signal = QDBusMessage::createSignal(kPath, QStringLiteral("org.freedesktop.DBus.Properties"),
                                                         QStringLiteral("PropertiesChanged"));
        signal << QStringLiteral("org.mpris.MediaPlayer2.Player") << QVariantMap{{property, value}} << QStringList();
        m_bus.send(signal);
    }
    // Pulou para outro ponto: Position não é avisada, Seeked sim.
    void seek(qlonglong microseconds)
    {
        values.player.insert(QStringLiteral("Position"), microseconds);
        emit controls->Seeked(microseconds);
    }

    FakeMprisValues values;
    FakeMprisControls *controls = nullptr;

private:
    QString m_name;
    QDBusConnection m_bus;
};
