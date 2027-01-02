#include "command_launcher.h"

#include "dbus_calls.h"

#include <QDir>
#include <QStandardPaths>

using namespace DBusCalls;

namespace {
// O programa e os argumentos de cada atalho (as chaves do mod em kControls).
// shortcut: o modo escuro troca entre os esquemas Breeze Escuro e Breeze Claro; um esquema
// próprio do usuário se perde. Trocar quando o Plasma tiver um claro/escuro automático
// público.
QStringList command(const QString &action)
{
    // Gurim OS: captura e monitor do Gurim; o programa do KDE só se o do Gurim não estiver instalado.
    static const QHash<QString, QList<QStringList>> preferidos{
        {QStringLiteral("screenshot"), {{QStringLiteral("gurim-captura"), QStringLiteral("-r")},
                                        {QStringLiteral("spectacle"), QStringLiteral("-r")}}},
        {QStringLiteral("taskManager"), {{QStringLiteral("gurim-monitor")}, {QStringLiteral("plasma-systemmonitor")}}},
    };
    const auto opcoes = preferidos.value(action);
    for (const QStringList &c : opcoes) {
        if (!QStandardPaths::findExecutable(c.first()).isEmpty())
            return c;
    }
    if (!opcoes.isEmpty())
        return opcoes.first();
    static const QHash<QString, QStringList> commands{
        {QStringLiteral("emoji"), {QStringLiteral("plasma-emojier")}},
        {QStringLiteral("calculator"), {QStringLiteral("kcalc")}},
        {QStringLiteral("explorer"), {QStringLiteral("xdg-open"), QDir::homePath()}},
        {QStringLiteral("windowsSettings"), {QStringLiteral("systemsettings")}},
        {QStringLiteral("account"), {QStringLiteral("systemsettings"), QStringLiteral("kcm_users")}},
        {QStringLiteral("accountLock"), {QStringLiteral("systemsettings"), QStringLiteral("kcm_screenlocker")}},
        {QStringLiteral("accountLook"), {QStringLiteral("systemsettings"), QStringLiteral("kcm_lookandfeel")}},
        {QStringLiteral("accountNotices"), {QStringLiteral("systemsettings"), QStringLiteral("kcm_notifications")}},
        {QStringLiteral("project"), {QStringLiteral("systemsettings"), QStringLiteral("kcm_kscreen")}},
        {QStringLiteral("accessibility"), {QStringLiteral("systemsettings"), QStringLiteral("kcm_access")}},
        {QStringLiteral("darkMode"), {QStringLiteral("plasma-apply-colorscheme"), QStringLiteral("BreezeDark")}},
        {QStringLiteral("lightMode"), {QStringLiteral("plasma-apply-colorscheme"), QStringLiteral("BreezeLight")}},
    };
    return commands.value(action);
}

const QString kKWin = QStringLiteral("org.kde.KWin");
} // namespace

CommandLauncher::CommandLauncher(const QDBusConnection &bus, ProcessLauncher &runner, QObject *parent)
    : ActionLauncher(parent)
    , m_bus(bus)
    , m_runner(runner)
{
}

bool CommandLauncher::canLaunch(const QString &action) const
{
    // shortcut: os atalhos por D-Bus contam como presentes; o KWin e o plasmashell podem
    // subir depois da ilha.
    if (action == QLatin1String("showDesktop") || action == QLatin1String("clipboard") || action == QLatin1String("lock")
        || action == QLatin1String("onScreenKeyboard"))
        return true;
    const QStringList c = command(action);
    return !c.isEmpty() && !QStandardPaths::findExecutable(c.first()).isEmpty();
}

void CommandLauncher::launch(const QString &action)
{
    if (action == QLatin1String("showDesktop")) {
        call(m_bus, kKWin, QStringLiteral("/KWin"), kProperties, QStringLiteral("Get"), {kKWin, QStringLiteral("showingDesktop")},
             this, [this](const QDBusMessage &reply) {
                 const bool showing = reply.arguments().value(0).value<QDBusVariant>().variant().toBool();
                 call(m_bus, kKWin, QStringLiteral("/KWin"), kKWin, QStringLiteral("showDesktop"), {!showing});
             });
        return;
    }
    if (action == QLatin1String("lock")) {
        // Não loginctl lock-session: a ilha roda como serviço do systemd, fora da sessão.
        call(m_bus, QStringLiteral("org.freedesktop.ScreenSaver"), QStringLiteral("/ScreenSaver"),
             QStringLiteral("org.freedesktop.ScreenSaver"), QStringLiteral("Lock"), {});
        return;
    }
    if (action == QLatin1String("clipboard")) {
        call(m_bus, QStringLiteral("org.kde.klipper"), QStringLiteral("/klipper"), QStringLiteral("org.kde.klipper.klipper"),
             QStringLiteral("showKlipperPopupMenu"), {});
        return;
    }
    if (action == QLatin1String("onScreenKeyboard")) {
        // Mod 41114-41115 (osk.exe): o teclado do KWin, mostrado mesmo sem um campo de texto à vista.
        call(m_bus, kKWin, QStringLiteral("/VirtualKeyboard"), QStringLiteral("org.kde.kwin.VirtualKeyboard"),
             QStringLiteral("forceActivate"), {});
        return;
    }
    if (!canLaunch(action))
        return;
    QStringList c = command(action);
    const QString program = c.takeFirst();
    m_runner.run(program, c);
}
