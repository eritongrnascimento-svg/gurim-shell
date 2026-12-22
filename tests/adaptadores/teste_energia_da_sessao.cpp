// O que o botão de energia pede ao sistema (mod: RunPowerAction, 49216-49278) contra o login1, o
// org.freedesktop.ScreenSaver e o org.kde.Shutdown simulados no barramento privado, que faz as vezes do
// barramento do sistema e da sessão (ver ilhaRunSystemBusTest): cada ação chama o serviço certo, com
// `interactive` verdadeiro no login1; o que o sistema não faz (os Can* do login1, os serviços
// ausentes) não é permitido nem pedido. Os simulados só anotam: nada é suspenso, hibernado,
// reiniciado, desligado, bloqueado nem encerrado, e os serviços de verdade nunca são chamados.
#include "apoio/teste_do_sistema.h"
#include "fake_energia.h"
#include "fontes/session_power.h"

namespace {
bool espera(const std::function<bool()> &pronta)
{
    return QTest::qWaitFor(pronta, 3000);
}
SessionPower::Action todas[] = {SessionPower::Sleep, SessionPower::Hibernate, SessionPower::Restart,
                                SessionPower::ShutDown, SessionPower::Lock, SessionPower::SignOut};
} // namespace

class TesteEnergiaDaSessao : public QObject {
    Q_OBJECT
private slots:
    // Os Can* do login1 (mod: IsHibernateAllowed, 49172, e HasClassicSleep, 49185): "yes" e "challenge"
    // deixam fazer, "no" e "na" não; e o bloqueio e o sair, com os serviços no barramento.
    void permiteSoOQueOSistemaFaz()
    {
        FakeLogin1 login;
        login.pode[QStringLiteral("CanHibernate")] = QStringLiteral("na");
        login.pode[QStringLiteral("CanReboot")] = QStringLiteral("challenge");
        login.pode[QStringLiteral("CanPowerOff")] = QStringLiteral("no");
        FakeScreenSaver bloqueio;
        FakeShutdown sair;
        SessionPower fonte(QDBusConnection::systemBus(), QDBusConnection::sessionBus());
        QVERIFY(espera([&] { return !fonte.allowed(SessionPower::Hibernate) && !fonte.allowed(SessionPower::ShutDown); }));
        QVERIFY(fonte.allowed(SessionPower::Sleep));
        QVERIFY(fonte.allowed(SessionPower::Restart));
        QVERIFY(fonte.allowed(SessionPower::Lock));
        QVERIFY(fonte.allowed(SessionPower::SignOut));
        QVERIFY2(login.unhandled.isEmpty(), qPrintable(login.unhandled.join(u'\n')));
        // Perguntar não age.
        QVERIFY(login.pedidos.isEmpty() && bloqueio.pedidos.isEmpty() && sair.pedidos.isEmpty());
    }

    // Sem o login1 e sem os serviços do Plasma, nada é permitido (decisão 0002: esmaecido, sem derrubar).
    void semOsServicosNadaEPermitido()
    {
        SessionPower fonte(QDBusConnection::systemBus(), QDBusConnection::sessionBus());
        QVERIFY(espera([&] {
            for (const auto acao : todas)
                if (fonte.allowed(acao))
                    return false;
            return true;
        }));
    }

    // Cada ação chama o serviço certo, e o login1 com interactive verdadeiro (o polkit pode perguntar).
    void cadaAcaoChamaOServicoCerto()
    {
        FakeLogin1 login;
        FakeScreenSaver bloqueio;
        FakeShutdown sair;
        SessionPower fonte(QDBusConnection::systemBus(), QDBusConnection::sessionBus());
        QVERIFY(espera([&] { return login.calls.count() >= 4; }));
        for (const auto acao : todas)
            fonte.run(acao);
        QVERIFY(espera([&] { return login.pedidos.size() == 2 && bloqueio.pedidos.size() == 1 && sair.pedidos.size() == 3; }));
        QTest::qWait(100);
        // Reiniciar e Desligar vão ao org.kde.Shutdown (mod: Run, 49481); o Reboot/PowerOff do login1 nunca é chamado.
        QCOMPARE(login.pedidos, (QStringList{QStringLiteral("Suspend(interactive=true)"), QStringLiteral("Hibernate(interactive=true)")}));
        QCOMPARE(bloqueio.pedidos, QStringList{QStringLiteral("Lock")});
        QCOMPARE(sair.pedidos, (QStringList{QStringLiteral("logoutAndReboot"), QStringLiteral("logoutAndShutdown"), QStringLiteral("logout")}));
        QVERIFY(login.unhandled.isEmpty() && bloqueio.unhandled.isEmpty() && sair.unhandled.isEmpty());
    }

    // O que o sistema não faz não é pedido, nem com `run`.
    void oQueOSistemaNaoFazNaoEPedido()
    {
        FakeLogin1 login;
        login.pode[QStringLiteral("CanHibernate")] = QStringLiteral("na");
        login.pode[QStringLiteral("CanPowerOff")] = QStringLiteral("no");
        FakeScreenSaver bloqueio;
        FakeShutdown sair;
        SessionPower fonte(QDBusConnection::systemBus(), QDBusConnection::sessionBus());
        QVERIFY(espera([&] { return !fonte.allowed(SessionPower::Hibernate) && !fonte.allowed(SessionPower::ShutDown); }));
        fonte.run(SessionPower::Hibernate);
        fonte.run(SessionPower::ShutDown);
        fonte.run(SessionPower::Restart); // esta sim
        QVERIFY(espera([&] { return sair.pedidos.size() == 1; }));
        QTest::qWait(100);
        QCOMPARE(sair.pedidos, QStringList{QStringLiteral("logoutAndReboot")});
        QVERIFY(login.pedidos.isEmpty());
    }

    // Sem o org.kde.Shutdown, Reiniciar e Desligar esmaecem mesmo com o login1 dizendo que sim, e nada é pedido.
    void semOServicoDeSessaoReiniciarEDesligarEsmaecem()
    {
        FakeLogin1 login;
        SessionPower fonte(QDBusConnection::systemBus(), QDBusConnection::sessionBus());
        QVERIFY(espera([&] { return login.calls.count() >= 4; }));
        QVERIFY(fonte.allowed(SessionPower::Sleep));
        QVERIFY(!fonte.allowed(SessionPower::Restart) && !fonte.allowed(SessionPower::ShutDown));
        fonte.run(SessionPower::Restart);
        fonte.run(SessionPower::ShutDown);
        QTest::qWait(100);
        QVERIFY(login.pedidos.isEmpty());
    }

    // O menu aberto pergunta de novo (mod: OnOpen, 49314), e um serviço que chega é visto.
    void perguntaDeNovoEVeOsServicosQueChegam()
    {
        FakeLogin1 login;
        SessionPower fonte(QDBusConnection::systemBus(), QDBusConnection::sessionBus());
        QVERIFY(espera([&] { return login.calls.count() >= 4; }));
        QVERIFY(fonte.allowed(SessionPower::Hibernate));
        QVERIFY(!fonte.allowed(SessionPower::Lock));
        login.pode[QStringLiteral("CanHibernate")] = QStringLiteral("no");
        fonte.refresh();
        QVERIFY(espera([&] { return !fonte.allowed(SessionPower::Hibernate); }));
        FakeScreenSaver bloqueio;
        QVERIFY(espera([&] { return fonte.allowed(SessionPower::Lock); }));
    }
};

ILHA_SYSTEM_DBUS_TEST_MAIN(TesteEnergiaDaSessao)
#include "teste_energia_da_sessao.moc"
