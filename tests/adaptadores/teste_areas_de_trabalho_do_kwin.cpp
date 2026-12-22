// As áreas de trabalho virtuais pelo KWin (mod: ReadVirtualDesktops, DesktopsJob e
// SwitchVirtualDesktop, 65575-65734, e o pedido de renomear, 65852) contra um VirtualDesktopManager
// simulado no barramento privado, que avisa só pelos sinais do XML do KWin (nunca PropertiesChanged). Nenhuma área de verdade é trocada, criada, fechada nem renomeada:
// o simulado só mexe na lista dele e anota as chamadas.
#include "apoio/teste.h"
#include "fake_kwin_desktops.h"
#include "fontes/kwin_desktops.h"

#include <QSignalSpy>

namespace {
bool espera(const std::function<bool()> &pronta)
{
    return QTest::qWaitFor(pronta, 3000);
}
} // namespace

class TesteAreasDeTrabalhoDoKwin : public QObject {
    Q_OBJECT
private slots:
    // Mod 65575: a lista na ordem do sistema, o nome de cada uma ("" sem nome próprio) e a atual.
    void listaAsAreasNaOrdemEAAtual()
    {
        FakeKwinDesktops kwin;
        KwinDesktops fonte(QDBusConnection::sessionBus());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QVERIFY2(espera([&] { return fonte.available(); }), qPrintable(kwin.unhandled.join(u'\n')));
        QVERIFY(espera([&] { return fonte.state().desktops.size() == 3; }));
        const DesktopsState estado = fonte.state();
        QCOMPARE(estado.desktops.at(0).name, QString());
        QCOMPARE(estado.desktops.at(1).name, QStringLiteral("Trabalho"));
        QCOMPARE(estado.currentId, kwin.idDe(0));
        QCOMPARE(estado.current(), 0);
        QVERIFY(kwin.unhandled.isEmpty());
    }

    // A ordem é a da posição que o KWin manda, não a da lista.
    void aOrdemEADaPosicao()
    {
        FakeKwinDesktops kwin;
        QList<KwinDesktopData> embaralhada{kwin.dado(2), kwin.dado(0), kwin.dado(1)};
        kwin.objects[kGerente][kInterfaceDoGerente][QStringLiteral("desktops")] = QVariant::fromValue(embaralhada);
        KwinDesktops fonte(QDBusConnection::sessionBus());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QVERIFY(espera([&] { return fonte.state().desktops.size() == 3; }));
        QCOMPARE(fonte.state().desktops.at(0).id, kwin.idDe(0));
        QCOMPARE(fonte.state().desktops.at(2).id, kwin.idDe(2));
    }

    // Mod 65734: trocar para uma pede ao KWin; a atual muda quando ele diz.
    void trocarPedeAoKwinEASegueOQueEleDiz()
    {
        FakeKwinDesktops kwin;
        KwinDesktops fonte(QDBusConnection::sessionBus());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QVERIFY(espera([&] { return fonte.state().desktops.size() == 3; }));
        QSignalSpy mudou(&fonte, &KwinDesktops::changed);
        fonte.switchTo(kwin.idDe(2));
        QVERIFY(espera([&] { return fonte.state().current() == 2; }));
        QVERIFY(!mudou.isEmpty());
        QVERIFY(kwin.calls.contains(QStringLiteral("/VirtualDesktopManager org.freedesktop.DBus.Properties.Set")));
        // Trocada pelo teclado, sem a ilha: a ilha segue (mod: o registro vigiado, 65686).
        kwin.trocaPara(kwin.idDe(1));
        QVERIFY(espera([&] { return fonte.state().current() == 1; }));
    }

    // Mod 65852: renomear é pedido ao KWin, e o nome volta pelo sinal dele.
    void renomearPedeAoKwinEONomeVoltaPeloSinal()
    {
        FakeKwinDesktops kwin;
        KwinDesktops fonte(QDBusConnection::sessionBus());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QVERIFY(espera([&] { return fonte.state().desktops.size() == 3; }));
        fonte.rename(kwin.idDe(0), QStringLiteral("Casa"));
        QVERIFY(espera([&] { return fonte.state().desktops.at(0).name == QStringLiteral("Casa"); }));
        QCOMPARE(kwin.areas.at(0).name, QStringLiteral("Casa"));
        // O nome vazio volta ao padrão (mod: a que não tem nome próprio, 65567).
        fonte.rename(kwin.idDe(0), QString());
        QVERIFY(espera([&] { return fonte.state().desktops.at(0).name.isEmpty(); }));
    }

    // Mod 66023-66028: criar e fechar (o KWin fecha a que se pede, sem ir até ela).
    void criarEFecharPedemAoKwin()
    {
        FakeKwinDesktops kwin;
        KwinDesktops fonte(QDBusConnection::sessionBus());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QVERIFY(espera([&] { return fonte.state().desktops.size() == 3; }));
        fonte.create();
        QVERIFY(espera([&] { return fonte.state().desktops.size() == 4; }));
        fonte.remove(kwin.idDe(1));
        QVERIFY(espera([&] { return fonte.state().desktops.size() == 3; }));
        QCOMPARE(fonte.state().currentId, kwin.idDe(0)); // a atual não mudou
        for (const DesktopInfo &area : fonte.state().desktops)
            QVERIFY(area.name != QStringLiteral("Trabalho"));
    }

    // Mod 66030: a visão de tarefas é a Visão geral do KWin, atalho global.
    void aVisaoDeTarefasEAVisaoGeral()
    {
        FakeKwinDesktops kwin;
        KwinDesktops fonte(QDBusConnection::sessionBus());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QVERIFY(espera([&] { return fonte.available(); }));
        fonte.showOverview();
        QVERIFY(espera([&] { return !kwin.atalhos.isEmpty(); }));
        QCOMPARE(kwin.atalhos, QStringList{QStringLiteral("/component/kwin Overview")});
    }

    // Mod 110948: só lê enquanto alguém quer; sem ninguém a lista esvazia, e ao querer de novo volta.
    void soLeEnquantoAlguemQuer()
    {
        FakeKwinDesktops kwin;
        KwinDesktops fonte(QDBusConnection::sessionBus());
        QVERIFY(espera([&] { return fonte.available(); })); // o KWin está lá, sem ler nada
        QTest::qWait(100);
        QVERIFY(fonte.state().desktops.isEmpty());
        QVERIFY(!kwin.calls.contains(QStringLiteral("/VirtualDesktopManager org.freedesktop.DBus.Properties.GetAll")));
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QVERIFY(espera([&] { return fonte.state().desktops.size() == 3; }));
        fonte.setWanted(&cliente, false);
        QVERIFY(fonte.state().desktops.isEmpty());
        QVERIFY(fonte.available());
        // Uma troca com ninguém querendo não é lida.
        kwin.calls.clear();
        kwin.trocaPara(kwin.idDe(1));
        QTest::qWait(100);
        QVERIFY(!kwin.calls.contains(QStringLiteral("/VirtualDesktopManager org.freedesktop.DBus.Properties.GetAll")));
    }

    // Decisão 0002: sem o KWin no barramento, a fonte diz que não está disponível, e a lista
    // vem quando ele aparece.
    void semOKwinNaoEstaDisponivel()
    {
        KwinDesktops fonte(QDBusConnection::sessionBus());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QTest::qWait(200);
        QVERIFY(!fonte.available());
        QVERIFY(fonte.state().desktops.isEmpty());
        FakeKwinDesktops kwin;
        QVERIFY(espera([&] { return fonte.available(); }));
        QVERIFY(espera([&] { return fonte.state().desktops.size() == 3; }));
    }
};

ILHA_DBUS_TEST_MAIN(TesteAreasDeTrabalhoDoKwin)
#include "teste_areas_de_trabalho_do_kwin.moc"
