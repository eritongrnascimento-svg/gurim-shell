#include "session_power.h"

#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>

namespace {
const QString kLogin = QStringLiteral("org.freedesktop.login1");
const QString kLoginPath = QStringLiteral("/org/freedesktop/login1");
const QString kLoginManager = QStringLiteral("org.freedesktop.login1.Manager");
const QString kScreenSaver = QStringLiteral("org.freedesktop.ScreenSaver");
const QString kShutdown = QStringLiteral("org.kde.Shutdown");

// O que o login1 pergunta e pede de cada ação dele (a ordem de SessionPower::Action).
struct Login {
    const char *can;
    const char *run;
};
// Reiniciar e Desligar só perguntam ao login1 (CanReboot, CanPowerOff); quem age é o org.kde.Shutdown.
constexpr Login kLogins[] = {{"CanSuspend", "Suspend"}, {"CanHibernate", "Hibernate"}, {"CanReboot", nullptr}, {"CanPowerOff", nullptr}};
} // namespace

SessionPower::SessionPower(const QDBusConnection &system, const QDBusConnection &session, QObject *parent)
    : QObject(parent)
    , m_system(system)
    , m_session(session)
{
    // O login1 e os dois serviços da sessão que chegam ou saem: pergunta de novo.
    auto *loginWatcher = new QDBusServiceWatcher(kLogin, m_system, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(loginWatcher, &QDBusServiceWatcher::serviceOwnerChanged, this, &SessionPower::refresh);
    auto *sessionWatcher = new QDBusServiceWatcher(this);
    sessionWatcher->setConnection(m_session);
    sessionWatcher->setWatchMode(QDBusServiceWatcher::WatchForOwnerChange);
    sessionWatcher->setWatchedServices({kScreenSaver, kShutdown});
    connect(sessionWatcher, &QDBusServiceWatcher::serviceOwnerChanged, this, &SessionPower::refresh);
    refresh();
}

void SessionPower::setAllowed(Action action, bool allowed)
{
    // Reiniciar e Desligar precisam também do serviço que encerra a sessão (o login1 sozinho não os faz).
    if (action == Restart || action == ShutDown) {
        m_loginAllows[action] = allowed;
        allowed = allowed && serviceThere(kShutdown);
    }
    if (m_allowed[action] == allowed)
        return;
    m_allowed[action] = allowed;
    emit allowedChanged();
}

// O serviço está no barramento ou o barramento sabe ativá-lo (os dois são serviços do Plasma que
// sobem sob demanda).
bool SessionPower::serviceThere(const QString &name) const
{
    QDBusConnectionInterface *bus = m_session.interface();
    if (!bus)
        return false;
    const QDBusReply<bool> registered = bus->isServiceRegistered(name);
    if (registered.isValid() && registered.value())
        return true;
    const QDBusReply<QStringList> activatable = bus->activatableServiceNames();
    return activatable.isValid() && activatable.value().contains(name);
}

void SessionPower::refresh()
{
    for (int action = Sleep; action <= ShutDown; ++action) {
        QDBusMessage call = QDBusMessage::createMethodCall(kLogin, kLoginPath, kLoginManager, QLatin1String(kLogins[action].can));
        auto *watcher = new QDBusPendingCallWatcher(m_system.asyncCall(call), this);
        connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, action](QDBusPendingCallWatcher *w) {
            const QDBusPendingReply<QString> reply = *w;
            w->deleteLater();
            // "yes" e "challenge" (o polkit pede a senha) deixam fazer; "no" e "na" não; sem login1, nada.
            const QString answer = reply.isError() ? QString() : reply.value();
            setAllowed(Action(action), answer == QLatin1String("yes") || answer == QLatin1String("challenge"));
        });
    }
    setAllowed(Lock, serviceThere(kScreenSaver));
    setAllowed(SignOut, serviceThere(kShutdown));
    // O serviço pode ter chegado ou saído: refaz a conta com o que o login1 já disse.
    for (Action action : {Restart, ShutDown})
        setAllowed(action, m_loginAllows[action]);
}

void SessionPower::run(Action action)
{
    if (action < 0 || action >= Count || !m_allowed[action])
        return;
    QDBusMessage call;
    switch (action) {
    case Sleep:
    case Hibernate:
        // interactive: o polkit pode perguntar a senha quando o usuário não tem a permissão direta.
        call = QDBusMessage::createMethodCall(kLogin, kLoginPath, kLoginManager, QLatin1String(kLogins[action].run));
        call << true;
        m_system.asyncCall(call);
        break;
    case Restart:
    case ShutDown:
        // Encerra a sessão do Plasma e só então reinicia ou desliga: os apps podem segurar (mod: ExitWindowsEx
        // sem EWX_FORCE, 49258-49274, e o aviso "Apps com trabalho não salvo podem impedir.", 49486). Nunca o
        // Reboot/PowerOff do login1, que os fecha sem perguntar.
        m_session.asyncCall(QDBusMessage::createMethodCall(kShutdown, QStringLiteral("/Shutdown"), kShutdown,
                                                           QLatin1String(action == Restart ? "logoutAndReboot" : "logoutAndShutdown")));
        break;
    case Lock:
        m_session.asyncCall(QDBusMessage::createMethodCall(kScreenSaver, QStringLiteral("/org/freedesktop/ScreenSaver"), kScreenSaver,
                                                           QStringLiteral("Lock")));
        break;
    case SignOut:
        m_session.asyncCall(QDBusMessage::createMethodCall(kShutdown, QStringLiteral("/Shutdown"), kShutdown, QStringLiteral("logout")));
        break;
    case Count:
        break;
    }
}
