// Os serviços do botão de energia, simulados para o barramento privado dos testes: o login1
// (org.freedesktop.login1, /org/freedesktop/login1, interface org.freedesktop.login1.Manager, a de
// /usr/share/dbus-1/interfaces/org.freedesktop.login1.Manager.xml: `Suspend`, `Hibernate`, `Reboot` e
// `PowerOff` levam um `b` (interactive) e os `Can*` devolvem `s`), o org.freedesktop.ScreenSaver (`Lock`,
// de kf6_org.freedesktop.ScreenSaver.xml) e o org.kde.Shutdown (/Shutdown, `logout`, `logoutAndReboot` e `logoutAndShutdown`, o que o
// plasma-shutdown anuncia). Cada um só ANOTA o pedido em `pedidos`: nada é suspenso, hibernado,
// reiniciado, desligado, bloqueado nem encerrado. O login1, o bloqueio e o encerramento da sessão
// reais nunca são chamados: os simulados estão no barramento privado, sem serviços ativáveis.
#pragma once

#include "fake_dbus_service.h"

namespace {
QDBusConnection conexaoDeEnergia(const QString &nome)
{
    return QDBusConnection::connectToBus(QDBusConnection::SessionBus, nome);
}
const QString kInterfaceDoLogin = QStringLiteral("org.freedesktop.login1.Manager");
} // namespace

struct FakeLogin1 : FakeDbusService {
    // O que cada Can* responde: "yes", "no", "na" ou "challenge".
    QHash<QString, QString> pode{{QStringLiteral("CanSuspend"), QStringLiteral("yes")},
                                 {QStringLiteral("CanHibernate"), QStringLiteral("yes")},
                                 {QStringLiteral("CanReboot"), QStringLiteral("yes")},
                                 {QStringLiteral("CanPowerOff"), QStringLiteral("yes")}};
    // Os pedidos que agem, como "Reboot(interactive=true)".
    QStringList pedidos;

    FakeLogin1()
        : FakeDbusService(conexaoDeEnergia(QStringLiteral("login1")), QStringLiteral("org.freedesktop.login1"))
    {
        for (const QString &can : {QStringLiteral("CanSuspend"), QStringLiteral("CanHibernate"), QStringLiteral("CanReboot"),
                                   QStringLiteral("CanPowerOff")})
            methods[kInterfaceDoLogin + u'.' + can] = [this, can](const QDBusMessage &m) { return m.createReply(pode.value(can)); };
        for (const QString &age : {QStringLiteral("Suspend"), QStringLiteral("Hibernate"), QStringLiteral("Reboot"), QStringLiteral("PowerOff")})
            methods[kInterfaceDoLogin + u'.' + age] = [this, age](const QDBusMessage &m) {
                pedidos << QStringLiteral("%1(interactive=%2)").arg(age, m.arguments().value(0).toBool() ? QStringLiteral("true") : QStringLiteral("false"));
                return m.createReply();
            };
    }
};

struct FakeScreenSaver : FakeDbusService {
    QStringList pedidos;

    FakeScreenSaver()
        : FakeDbusService(conexaoDeEnergia(QStringLiteral("screensaver")), QStringLiteral("org.freedesktop.ScreenSaver"))
    {
        methods[QStringLiteral("org.freedesktop.ScreenSaver.Lock")] = [this](const QDBusMessage &m) {
            pedidos << QStringLiteral("Lock");
            return m.createReply();
        };
    }
};

struct FakeShutdown : FakeDbusService {
    QStringList pedidos;

    FakeShutdown()
        : FakeDbusService(conexaoDeEnergia(QStringLiteral("shutdown")), QStringLiteral("org.kde.Shutdown"))
    {
        methods[QStringLiteral("org.kde.Shutdown.logout")] = [this](const QDBusMessage &m) {
            pedidos << QStringLiteral("logout");
            return m.createReply();
        };
        for (const QString &age : {QStringLiteral("logoutAndReboot"), QStringLiteral("logoutAndShutdown")})
            methods[QStringLiteral("org.kde.Shutdown.") + age] = [this, age](const QDBusMessage &m) {
                pedidos << age;
                return m.createReply();
            };
    }
};
