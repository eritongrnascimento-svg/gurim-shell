#include "plasmashell_restarter.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QFile>
#include <QTimer>

namespace {
const QString kUnit = QStringLiteral("plasma-plasmashell.service");
// shortcut: tempo fixo para o plasmashell sair antes do kstart; trocar por esperar o nome
// org.kde.plasmashell sumir se o Plasma sem systemd mostrar corrida.
constexpr int kWaitForQuitMs = 2000;
} // namespace

void SystemPlasmashellRestarter::run(const QString &program, const QStringList &arguments, std::function<void(bool)> then)
{
    auto *process = new QProcess(this);
    connect(process, &QProcess::finished, this, [process, then](int code, QProcess::ExitStatus status) {
        process->deleteLater();
        then(status == QProcess::NormalExit && code == 0);
    });
    connect(process, &QProcess::errorOccurred, this, [process, then](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        process->deleteLater();
        then(false);
    });
    process->start(program, arguments);
}

void SystemPlasmashellRestarter::giveBack()
{
    QFile file(QStringLiteral(":/ilha/plasmashell/recolocar-notificacoes.js"));
    if (!file.open(QIODevice::ReadOnly)) {
        emit trayChecked(QStringLiteral("falhou"));
        restart();
        return;
    }
    QDBusMessage call = QDBusMessage::createMethodCall(QStringLiteral("org.kde.plasmashell"), QStringLiteral("/PlasmaShell"),
                                                       QStringLiteral("org.kde.PlasmaShell"), QStringLiteral("evaluateScript"));
    call << QString::fromUtf8(file.readAll());
    auto *pending = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(pending, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusPendingReply<QString> reply = *w;
        emit trayChecked(reply.isError() ? QStringLiteral("falhou") : reply.value().trimmed());
        restart();
    });
}

void SystemPlasmashellRestarter::restart()
{
    run(QStringLiteral("systemctl"), {QStringLiteral("--user"), QStringLiteral("is-active"), QStringLiteral("--quiet"), kUnit},
        [this](bool active) {
            if (active) {
                run(QStringLiteral("systemctl"), {QStringLiteral("--user"), QStringLiteral("restart"), kUnit},
                    [this](bool ok) { emit finished(ok); });
                return;
            }
            run(QStringLiteral("kquitapp6"), {QStringLiteral("plasmashell")}, [this](bool quit) {
                if (!quit) {
                    emit finished(false);
                    return;
                }
                QTimer::singleShot(kWaitForQuitMs, this, [this] {
                    emit finished(QProcess::startDetached(QStringLiteral("kstart"), {QStringLiteral("plasmashell")}));
                });
            });
        });
}
