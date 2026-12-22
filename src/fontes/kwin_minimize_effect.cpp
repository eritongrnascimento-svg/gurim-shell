#include "kwin_minimize_effect.h"

#include "dbus_calls.h"

#include <KConfig>
#include <KConfigGroup>

#include <QDBusServiceWatcher>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>

namespace {
const QString kService = QStringLiteral("org.kde.KWin");
const QString kPath = QStringLiteral("/Effects");
const QString kInterface = QStringLiteral("org.kde.kwin.Effects");
const QString kLamp = QStringLiteral("magiclamp");
const QString kSquash = QStringLiteral("squash"); // o efeito de minimizar de fábrica do Plasma
const QString kLampKey = QStringLiteral("magiclampEnabled");
const QString kSquashKey = QStringLiteral("squashEnabled");
}

KwinMinimizeEffect::Files KwinMinimizeEffect::systemFiles()
{
    return {QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/kwinrc"),
            QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/ilha/efeito-de-minimizar")};
}

KwinMinimizeEffect::KwinMinimizeEffect(const QDBusConnection &bus, Files files, int pollMs, QObject *parent)
    : QObject(parent)
    , m_bus(bus)
    , m_files(std::move(files))
{
    auto *watcher = new QDBusServiceWatcher(kService, m_bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, [this] { refresh(); });
    // shortcut: como no desfoque, o /Effects não avisa quando um efeito aparece ou some; pergunta de
    // novo a cada `pollMs`.
    m_poll.setInterval(pollMs);
    connect(&m_poll, &QTimer::timeout, this, &KwinMinimizeEffect::refresh);
    m_poll.start();
    refresh();
}

void KwinMinimizeEffect::refresh()
{
    DBusCalls::call(m_bus, kService, kPath, kInterface, QStringLiteral("isEffectSupported"), {kLamp}, this,
                    [this](const QDBusMessage &reply) {
                        const bool available = reply.type() == QDBusMessage::ReplyMessage && reply.arguments().value(0).toBool();
                        if (available != m_available) {
                            m_available = available;
                            emit changed();
                        }
                        apply(); // um pedido de ligar que esperava o KWin
                    });
}

bool KwinMinimizeEffect::applied() const
{
    return QFile::exists(m_files.backup);
}

void KwinMinimizeEffect::setMagicLamp(bool on)
{
    if (m_wanted == on)
        return;
    m_wanted = on;
    apply();
}

void KwinMinimizeEffect::isLoaded(const QString &effect, std::function<void(bool)> then)
{
    DBusCalls::call(m_bus, kService, kPath, kInterface, QStringLiteral("isEffectLoaded"), {effect}, this,
                    [then](const QDBusMessage &reply) {
                        then(reply.type() == QDBusMessage::ReplyMessage && reply.arguments().value(0).toBool());
                    });
}

void KwinMinimizeEffect::apply()
{
    if (!m_wanted || m_busy)
        return;
    const auto send = [this](const QString &method, const QString &effect) {
        DBusCalls::call(m_bus, kService, kPath, kInterface, method, {effect});
    };
    if (!*m_wanted) {
        giveBack(m_files, send);
        return;
    }
    // Um guardado que existe nunca é regravado: já está ligado (talvez de outra sessão).
    if (applied() || !m_available)
        return;
    m_busy = true;
    isLoaded(kLamp, [this, send](bool lamp) {
        isLoaded(kSquash, [this, send, lamp](bool squash) {
            m_busy = false;
            if (m_wanted != true || applied())
                return apply();
            KConfig config(m_files.kwinrc, KConfig::SimpleConfig);
            KConfigGroup plugins = config.group(QStringLiteral("Plugins"));
            // O que estava, primeiro: as duas chaves como estavam (ou ausentes) e o que estava carregado.
            QDir().mkpath(QFileInfo(m_files.backup).path());
            {
                QSettings before(m_files.backup, QSettings::IniFormat);
                for (const QString &key : {kLampKey, kSquashKey}) {
                    before.setValue(key + QStringLiteral("Set"), plugins.hasKey(key));
                    before.setValue(key, plugins.readEntry(key, QString()));
                }
                before.setValue(QStringLiteral("lampLoaded"), lamp);
                before.setValue(QStringLiteral("squashLoaded"), squash);
                before.sync();
                if (before.status() != QSettings::NoError) {
                    QFile::remove(m_files.backup);
                    return; // sem o guardado, nada é trocado
                }
            }
            plugins.writeEntry(kLampKey, true);
            plugins.writeEntry(kSquashKey, false);
            config.sync();
            // Os dois efeitos disputam a mesma animação: sai um, entra o outro.
            send(QStringLiteral("unloadEffect"), kSquash);
            send(QStringLiteral("loadEffect"), kLamp);
        });
    });
}

bool KwinMinimizeEffect::giveBack(const Files &files, const std::function<void(const QString &, const QString &)> &send)
{
    if (!QFile::exists(files.backup))
        return true;
    bool lampLoaded = false, squashLoaded = false;
    {
        const QSettings before(files.backup, QSettings::IniFormat);
        lampLoaded = before.value(QStringLiteral("lampLoaded")).toBool();
        squashLoaded = before.value(QStringLiteral("squashLoaded")).toBool();
        KConfig config(files.kwinrc, KConfig::SimpleConfig);
        KConfigGroup plugins = config.group(QStringLiteral("Plugins"));
        // Só o que ainda está como a Ilha deixou: o que o usuário mudou depois fica com ele.
        const auto restore = [&](const QString &key, bool ours) {
            if (!plugins.hasKey(key) || plugins.readEntry(key, !ours) != ours)
                return false;
            if (before.value(key + QStringLiteral("Set")).toBool())
                plugins.writeEntry(key, before.value(key).toString());
            else
                plugins.deleteEntry(key);
            return true;
        };
        const bool lampOurs = restore(kLampKey, true), squashOurs = restore(kSquashKey, false);
        config.sync();
        if (lampOurs && !lampLoaded)
            send(QStringLiteral("unloadEffect"), kLamp);
        if (squashOurs && squashLoaded)
            send(QStringLiteral("loadEffect"), kSquash);
    }
    return QFile::remove(files.backup);
}

bool KwinMinimizeEffect::giveBackNow(const QDBusConnection &bus, const Files &files)
{
    return giveBack(files, [bus](const QString &method, const QString &effect) {
        QDBusMessage message = QDBusMessage::createMethodCall(kService, kPath, kInterface, method);
        message.setArguments({effect});
        bus.call(message, QDBus::Block, 3000);
    });
}
