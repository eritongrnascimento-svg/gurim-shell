// A fonte do estado das janelas em barramento privado: a interface de scripts do KWin é
// simulada, e quem faz o papel do script é outro cliente do barramento, que chama Informar.
#include "apoio/teste.h"
#include "fake_kwin_scripting.h"
#include "fontes/kwin_window_state.h"

#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QSignalSpy>

namespace {
const QString kScript = QStringLiteral("/prefixo/share/kwin/scripts/ilha-janelas/contents/code/main.js");
const char kRelato[] = R"({"v":1,
  "windows":[{"x":0,"y":0,"w":1920,"h":1080,"max":true,"full":false},
             {"x":100,"y":200,"w":640,"h":480,"max":false,"full":true}],
  "screens":[{"name":"DP-1","x":0,"y":0,"w":1920,"h":1080,"ax":0,"ay":44,"aw":1920,"ah":1036}],
  "mouse":"DP-1",
  "active":{"app":"org.kde.dolphin","title":"Documentos","x":100,"y":200,"w":640,"h":480,"max":false,"full":true}})";
}

class TesteJanelasDoKWin : public QObject {
    Q_OBJECT

    // O cliente que faz o papel do script: outra conexão com o mesmo barramento.
    QDBusConnection m_script = QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("script"));

    void informar(const QString &json)
    {
        QDBusMessage chamada = QDBusMessage::createMethodCall(KWinWindowState::kService, KWinWindowState::kPath,
                                                              KWinWindowState::kInterface, QStringLiteral("Informar"));
        chamada.setArguments({json});
        // Como o callDBus do KWin: sem esperar resposta.
        QVERIFY(m_script.send(chamada));
    }

    // Como o callDBus do KWin com callback: pergunta Pedir e espera a resposta.
    QDBusPendingCall pedir()
    {
        return m_script.asyncCall(QDBusMessage::createMethodCall(KWinWindowState::kService, KWinWindowState::kPath,
                                                                 KWinWindowState::kInterface, QStringLiteral("Pedir")));
    }

private slots:
    // O canal de pedidos (decisão 0005): a pergunta do script espera até haver um pedido.
    void umPedidoVaiNaPerguntaQueEstaEsperando()
    {
        KWinWindowState fonte(QDBusConnection::sessionBus(), QString());
        QDBusPendingCall pergunta = pedir();
        QDBusPendingCallWatcher espera(pergunta);
        QSignalSpy respondeu(&espera, &QDBusPendingCallWatcher::finished);
        QTest::qWait(200);
        QVERIFY(respondeu.isEmpty()); // sem pedido, ninguém responde
        fonte.activate(QStringLiteral("{janela-1}"));
        QVERIFY(respondeu.wait(5000));
        const QDBusPendingReply<QString> resposta = pergunta;
        QCOMPARE(resposta.value(), QStringLiteral(R"([{"id":"{janela-1}","op":"activate"}])"));
    }

    void umPedidoSemPerguntaEsperandoVaiNaProximaPergunta()
    {
        KWinWindowState fonte(QDBusConnection::sessionBus(), QString());
        fonte.activate(QStringLiteral("a"));
        fonte.activate(QStringLiteral("b"));
        QDBusPendingCall pergunta = pedir();
        QDBusPendingCallWatcher primeira(pergunta);
        QSignalSpy chegou(&primeira, &QDBusPendingCallWatcher::finished);
        QVERIFY(chegou.wait(5000));
        const QDBusPendingReply<QString> resposta = pergunta;
        QCOMPARE(resposta.value(), QStringLiteral(R"([{"id":"a","op":"activate"},{"id":"b","op":"activate"}])"));
        // Entregues, não vão de novo.
        QDBusPendingCall outra = pedir();
        QDBusPendingCallWatcher espera(outra);
        QSignalSpy respondeu(&espera, &QDBusPendingCallWatcher::finished);
        QTest::qWait(200);
        QVERIFY(respondeu.isEmpty());
        fonte.activate(QStringLiteral("c"));
        QVERIFY(respondeu.wait(5000));
    }

    void aoIniciarPedeAoKWinQueTroqueACopiaAntigaDoScriptPelaInstalada()
    {
        FakeKWinScripting kwin(QDBusConnection::sessionBus());
        KWinWindowState fonte(QDBusConnection::sessionBus(), kScript);
        QTRY_COMPARE(kwin.calls, (QStringList{QStringLiteral("unloadScript ilha-janelas-em-uso"),
                                              QStringLiteral("loadScript %1 ilha-janelas-em-uso").arg(kScript),
                                              QStringLiteral("start")}));
    }

    void seOKWinRecusaCarregarTentaDeNovoESoDepoisPoeOScriptParaRodar()
    {
        FakeKWinScripting kwin(QDBusConnection::sessionBus());
        kwin.refusals = 2;
        KWinWindowState fonte(QDBusConnection::sessionBus(), kScript);
        const QString carregar = QStringLiteral("loadScript %1 ilha-janelas-em-uso").arg(kScript);
        QTRY_COMPARE_WITH_TIMEOUT(kwin.calls, (QStringList{QStringLiteral("unloadScript ilha-janelas-em-uso"), carregar,
                                                           carregar, carregar, QStringLiteral("start")}), 5000);
    }

    void seOKWinRecusaSempreDesisteDepoisDeAlgumasTentativasSemRodarNada()
    {
        FakeKWinScripting kwin(QDBusConnection::sessionBus());
        kwin.refusals = 100;
        QTest::ignoreMessage(QtWarningMsg, "Ilha: o KWin não carregou o script das janelas (recusado).");
        KWinWindowState fonte(QDBusConnection::sessionBus(), kScript);
        QTRY_COMPARE_WITH_TIMEOUT(kwin.calls.size(), 6, 5000); // descarregar e cinco tentativas
        QTest::qWait(500);
        QCOMPARE(kwin.calls.size(), 6);
        QVERIFY(!kwin.calls.contains(QStringLiteral("start")));
        QVERIFY(!fonte.available());
    }

    void ficaIndisponivelAteOScriptInformarEDepoisTrazJanelasTelasEAJanelaAtiva()
    {
        FakeKWinScripting kwin(QDBusConnection::sessionBus());
        KWinWindowState fonte(QDBusConnection::sessionBus(), kScript);
        QVERIFY(!fonte.available());
        QSignalSpy mudou(&fonte, &WindowStateSource::changed);

        informar(QString::fromUtf8(kRelato));
        QVERIFY(mudou.wait(5000));
        QVERIFY(fonte.available());

        QCOMPARE(fonte.windows().size(), 2);
        QCOMPARE(fonte.windows().at(0).geometry, QRect(0, 0, 1920, 1080));
        QVERIFY(fonte.windows().at(0).maximized);
        QVERIFY(!fonte.windows().at(0).fullScreen);
        QVERIFY(fonte.windows().at(1).fullScreen);

        QCOMPARE(fonte.screens().size(), 1);
        QCOMPARE(fonte.screens().at(0).geometry, QRect(0, 0, 1920, 1080));
        QCOMPARE(fonte.screens().at(0).usable, QRect(0, 44, 1920, 1036));
        QCOMPARE(fonte.screens().at(0).name, QStringLiteral("DP-1"));
        QCOMPARE(fonte.mouseScreen(), QStringLiteral("DP-1"));

        QCOMPARE(fonte.foreground().appId, QStringLiteral("org.kde.dolphin"));
        QCOMPARE(fonte.foreground().title, QStringLiteral("Documentos"));
        QCOMPARE(fonte.foreground().geometry, QRect(100, 200, 640, 480));
        QVERIFY(fonte.foreground().fullScreen);
        QVERIFY(!fonte.foreground().maximized);
    }

    void semJanelaAtivaOAplicativoEmPrimeiroPlanoFicaVazio()
    {
        KWinWindowState fonte(QDBusConnection::sessionBus(), kScript);
        QSignalSpy mudou(&fonte, &WindowStateSource::changed);
        informar(QStringLiteral(R"({"v":1,"windows":[],"screens":[],"active":null})"));
        QVERIFY(mudou.wait(5000));
        QVERIFY(fonte.available());
        QVERIFY(fonte.foreground().appId.isEmpty());
    }

    // O app em foco na pílula (issue 57): a área de trabalho e um menu do Plasma vêm marcados;
    // um relato sem as marcas é de uma janela comum.
    void aJanelaAtivaDizSeEJanelaComumOuAAreaDeTrabalho()
    {
        KWinWindowState fonte(QDBusConnection::sessionBus(), kScript);
        QSignalSpy mudou(&fonte, &WindowStateSource::changed);
        informar(QString::fromUtf8(kRelato));
        QVERIFY(mudou.wait(5000));
        QVERIFY(fonte.foreground().normal);
        QVERIFY(!fonte.foreground().desktop);
        informar(QStringLiteral(R"({"v":1,"windows":[],"screens":[],
            "active":{"app":"org.kde.plasmashell","title":"","x":0,"y":0,"w":1920,"h":1080,"normal":false,"desk":true}})"));
        QVERIFY(mudou.wait(5000));
        QVERIFY(!fonte.foreground().normal);
        QVERIFY(fonte.foreground().desktop);
    }

    // Roteiro 18, passos 10 e 13: uma cópia renomeada (ilha-239e2c1) entrava como o app da
    // frente. O que vale é o processo, não o nome.
    void aJanelaDaPropriaIlhaNaoTiraOAppDaFrente()
    {
        KWinWindowState fonte(QDBusConnection::sessionBus(), kScript);
        QSignalSpy mudou(&fonte, &WindowStateSource::changed);
        informar(QString::fromUtf8(kRelato));
        QVERIFY(mudou.wait(5000));

        const QString pid = QString::number(QCoreApplication::applicationPid());
        informar(QStringLiteral(R"({"v":1,"windows":[],"screens":[],
            "active":{"app":"ilha-239e2c1","title":"","pid":%1,"x":0,"y":0,"w":1920,"h":1080}})").arg(pid));
        QVERIFY(mudou.wait(5000));
        QCOMPARE(fonte.foreground().appId, QStringLiteral("org.kde.dolphin"));
        QCOMPARE(fonte.foreground().geometry, QRect(100, 200, 640, 480));
    }

    void comAPropriaIlhaNaFrenteDesdeOInicioNenhumAppEstaNaFrente()
    {
        KWinWindowState fonte(QDBusConnection::sessionBus(), kScript);
        QSignalSpy mudou(&fonte, &WindowStateSource::changed);
        informar(QStringLiteral(R"({"v":1,"windows":[],"screens":[],"active":{"app":"ilha-x","pid":%1}})")
                     .arg(QCoreApplication::applicationPid()));
        QVERIFY(mudou.wait(5000));
        QVERIFY(fonte.foreground().appId.isEmpty());
    }

    void asJanelasDaPropriaIlhaNaoContam()
    {
        KWinWindowState fonte(QDBusConnection::sessionBus(), kScript);
        QSignalSpy mudou(&fonte, &WindowStateSource::changed);
        informar(QStringLiteral(R"({"v":1,"screens":[],"active":null,"windows":[
            {"x":0,"y":0,"w":800,"h":600,"pid":%1},{"x":5,"y":5,"w":50,"h":50,"pid":1}]})")
                     .arg(QCoreApplication::applicationPid()));
        QVERIFY(mudou.wait(5000));
        QCOMPARE(fonte.windows().size(), 1);
        QCOMPARE(fonte.windows().at(0).geometry, QRect(5, 5, 50, 50));
    }

    // A dock (decisão 0008): os apps abertos, os painéis do Plasma e os pedidos de minimizar e fechar.
    void trazOsAppsAbertosSemAsJanelasDaIlhaEOsPaineisDoPlasma()
    {
        KWinWindowState fonte(QDBusConnection::sessionBus(), kScript);
        QSignalSpy mudou(&fonte, &WindowStateSource::changed);
        informar(QStringLiteral(R"({"v":1,"screens":[],"active":null,"windows":[],
            "apps":[{"id":"{a}","app":"org.kde.dolphin","cls":"dolphin","title":"Pasta","min":true,"att":true,"here":false,"pid":1},
                    {"id":"{b}","app":"","cls":"xterm","title":"sh","pid":2},
                    {"id":"{c}","app":"ilha","cls":"ilha","title":"Configurações","pid":%1}],
            "panels":[{"x":0,"y":1036,"w":1920,"h":44}]})")
                     .arg(QCoreApplication::applicationPid()));
        QVERIFY(mudou.wait(5000));
        const QList<AppWindow> apps = fonte.appWindows();
        QCOMPARE(apps.size(), 2);
        QCOMPARE(apps.at(0), (AppWindow{QStringLiteral("{a}"), QStringLiteral("org.kde.dolphin"), QStringLiteral("dolphin"),
                                        QStringLiteral("Pasta"), true, true, false}));
        // O que o relato não diz: à mostra, sem pedir atenção, na área de trabalho atual.
        QCOMPARE(apps.at(1), (AppWindow{QStringLiteral("{b}"), QString(), QStringLiteral("xterm"), QStringLiteral("sh"), false, false, true}));
        QCOMPARE(fonte.plasmaPanels(), QList<QRect>{QRect(0, 1036, 1920, 44)});
    }

    void minimizarEFecharVaoComoPedidosAoScript()
    {
        KWinWindowState fonte(QDBusConnection::sessionBus(), QString());
        fonte.minimize(QStringLiteral("{a}"));
        fonte.close(QStringLiteral("{b}"));
        QDBusPendingCall pergunta = pedir();
        QDBusPendingCallWatcher espera(pergunta);
        QSignalSpy chegou(&espera, &QDBusPendingCallWatcher::finished);
        QVERIFY(chegou.wait(5000));
        const QDBusPendingReply<QString> resposta = pergunta;
        QCOMPARE(resposta.value(), QStringLiteral(R"([{"id":"{a}","op":"minimize"},{"id":"{b}","op":"close"}])"));
    }

    void relatoQueNaoSeEntendeEIgnorado_data()
    {
        QTest::addColumn<QString>("relato");
        QTest::newRow("não é JSON") << QStringLiteral("janelas!");
        QTest::newRow("outra versão") << QStringLiteral(R"({"v":2,"windows":[],"screens":[]})");
        QTest::newRow("sem as janelas") << QStringLiteral(R"({"v":1,"screens":[]})");
        QTest::newRow("janelas não é lista") << QStringLiteral(R"({"v":1,"windows":7,"screens":[]})");
        QTest::newRow("lista solta") << QStringLiteral("[1,2,3]");
    }
    void relatoQueNaoSeEntendeEIgnorado()
    {
        QFETCH(QString, relato);
        KWinWindowState fonte(QDBusConnection::sessionBus(), kScript);
        QSignalSpy mudou(&fonte, &WindowStateSource::changed);
        informar(relato);
        // O relato bom, mandado depois, chega depois: o ruim já passou sem efeito.
        informar(QStringLiteral(R"({"v":1,"windows":[],"screens":[],"active":null})"));
        QVERIFY(mudou.wait(5000));
        QCOMPARE(mudou.count(), 1);
    }

    void seOKWinSaiAFonteFicaIndisponivelEQuandoEleVoltaOScriptECarregadoDeNovo()
    {
        auto kwin = std::make_unique<FakeKWinScripting>(QDBusConnection::sessionBus());
        KWinWindowState fonte(QDBusConnection::sessionBus(), kScript);
        QSignalSpy mudou(&fonte, &WindowStateSource::changed);
        informar(QString::fromUtf8(kRelato));
        QVERIFY(mudou.wait(5000));

        kwin.reset();
        QVERIFY(mudou.wait(5000));
        QVERIFY(!fonte.available());
        QVERIFY(fonte.windows().isEmpty());

        FakeKWinScripting outro(QDBusConnection::sessionBus());
        QTRY_COMPARE(outro.calls.size(), 3);
        QCOMPARE(outro.calls.at(1), QStringLiteral("loadScript %1 ilha-janelas-em-uso").arg(kScript));
    }

    void aoEncerrarDescarregaOScript()
    {
        FakeKWinScripting kwin(QDBusConnection::sessionBus());
        {
            KWinWindowState fonte(QDBusConnection::sessionBus(), kScript);
            QTRY_COMPARE(kwin.calls.size(), 3);
        }
        QTRY_COMPARE(kwin.calls.size(), 4);
        QCOMPARE(kwin.calls.last(), QStringLiteral("unloadScript ilha-janelas-em-uso"));
    }

    void semOKWinNoBarramentoAFonteSoFicaIndisponivel()
    {
        KWinWindowState fonte(QDBusConnection::sessionBus(), kScript);
        QTest::qWait(100);
        QVERIFY(!fonte.available());
    }

    void semOArquivoDoScriptNadaEPedidoAoKWin()
    {
        FakeKWinScripting kwin(QDBusConnection::sessionBus());
        {
            KWinWindowState fonte(QDBusConnection::sessionBus(), QString());
            QTest::qWait(100);
        }
        QTest::qWait(100);
        QVERIFY(kwin.calls.isEmpty());
    }
};

ILHA_DBUS_TEST_MAIN(TesteJanelasDoKWin)
#include "teste_janelas_do_kwin.moc"
