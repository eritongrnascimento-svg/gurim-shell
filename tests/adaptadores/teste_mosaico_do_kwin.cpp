// O mosaico do KWin (issue 86) na fonte do estado das janelas, em barramento privado: o que o
// script relata em `mosaic`, os pedidos dele pelo canal da decisão 0005, o atalho Meta+T pelo
// kglobalaccel e o foco que segue o mouse pelo kwinrc. Quem faz o papel do script é outro cliente
// do barramento; o KWin e o kglobalaccel são simulados e nenhum atalho da sessão é chamado.
#include "apoio/teste.h"
#include "fake_dbus_service.h"
#include "fontes/kwin_window_state.h"

#include <KConfig>
#include <KConfigGroup>

#include <QDBusMessage>
#include <QFile>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTemporaryDir>

namespace {
const char kRelato[] = R"({"v":1, "windows":[], "screens":[], "active":null,
  "mosaic":[{"name":"DP-1","x":0,"y":0,"w":1920,"h":1080,"desktop":"b",
             "desktops":[{"id":"a","name":"Principal","windows":true},{"id":"b","name":"","windows":false},
                         {"id":"c","name":"Três","windows":true}],
             "layout":"Grid","monocle":false},
            {"name":"HDMI-1","x":1920,"y":0,"w":1280,"h":720,"desktop":"b","desktops":[],"layout":"","monocle":true}]})";
}

class TesteMosaicoDoKWin : public QObject {
    Q_OBJECT

    QDBusConnection m_script = QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("script"));

    void informar(const QString &json)
    {
        QDBusMessage chamada = QDBusMessage::createMethodCall(KWinWindowState::kService, KWinWindowState::kPath,
                                                              KWinWindowState::kInterface, QStringLiteral("Informar"));
        chamada.setArguments({json});
        QVERIFY(m_script.send(chamada));
    }
    // O que a ilha pediu ao script: pergunta Pedir e lê os pedidos.
    QJsonArray pedidos(KWinWindowState &fonte)
    {
        Q_UNUSED(fonte)
        QDBusPendingCall pergunta = m_script.asyncCall(QDBusMessage::createMethodCall(
            KWinWindowState::kService, KWinWindowState::kPath, KWinWindowState::kInterface, QStringLiteral("Pedir")));
        QDBusPendingCallWatcher espera(pergunta);
        QSignalSpy chegou(&espera, &QDBusPendingCallWatcher::finished);
        if (!chegou.wait(5000))
            return {};
        const QDBusPendingReply<QString> resposta = pergunta;
        return QJsonDocument::fromJson(resposta.value().toUtf8()).array();
    }

private slots:
    void oRelatoDoMosaicoViraOEstadoDeCadaMonitor()
    {
        KWinWindowState fonte(QDBusConnection::sessionBus(), QString());
        QVERIFY(!fonte.tilingAvailable());
        QSignalSpy mudou(&fonte, &WindowStateSource::changed);
        informar(QString::fromUtf8(kRelato));
        QVERIFY(mudou.wait(5000));
        QVERIFY(fonte.tilingAvailable());
        const QList<TilingMonitor> monitores = fonte.tiling();
        QCOMPARE(monitores.size(), 2);
        const TilingMonitor &principal = monitores.at(0);
        QCOMPARE(principal.screen, QStringLiteral("DP-1"));
        QCOMPARE(principal.geometry, QRect(0, 0, 1920, 1080));
        QCOMPARE(principal.current, QStringLiteral("b"));
        QCOMPARE(principal.currentIndex(), 1);
        QCOMPARE(principal.layout, QStringLiteral("Grid"));
        QVERIFY(principal.tiling());
        QVERIFY(!principal.monocle);
        QCOMPARE(principal.desktops.size(), 3);
        QCOMPARE(principal.desktops.at(0).name, QStringLiteral("Principal"));
        QVERIFY(principal.desktops.at(0).windows);
        QVERIFY(!principal.desktops.at(1).windows);
        // O segundo monitor: sem blocos, com uma janela tomando-o.
        QVERIFY(!monitores.at(1).tiling());
        QVERIFY(monitores.at(1).monocle);
    }

    // Sem `mosaic` o KWin não oferece o mosaico (um Plasma sem a API dos blocos).
    void semMosaicNoRelatoOMosaicoNaoEstaDisponivel()
    {
        KWinWindowState fonte(QDBusConnection::sessionBus(), QString());
        QSignalSpy mudou(&fonte, &WindowStateSource::changed);
        informar(QStringLiteral(R"({"v":1,"windows":[],"screens":[],"active":null})"));
        QVERIFY(mudou.wait(5000));
        QVERIFY(fonte.available());
        QVERIFY(!fonte.tilingAvailable());
        QVERIFY(fonte.tiling().isEmpty());
    }

    // Como o mod (64667): o que vem de outro programa tem limite, e o texto vem curto.
    void oQueVemDeForaTemLimite()
    {
        QJsonArray monitores;
        for (int i = 0; i < 20; ++i) {
            QJsonArray areas;
            for (int j = 0; j < 30; ++j)
                areas.append(QJsonObject{{"id", QString::number(j)}, {"name", QString(100, QLatin1Char('x'))}, {"windows", true}});
            monitores.append(QJsonObject{{"name", QString(200, QLatin1Char('m'))}, {"x", 0}, {"y", 0}, {"w", 10}, {"h", 10},
                                         {"desktop", "0"}, {"desktops", areas}, {"layout", QString(200, QLatin1Char('l'))}});
        }
        KWinWindowState fonte(QDBusConnection::sessionBus(), QString());
        QSignalSpy mudou(&fonte, &WindowStateSource::changed);
        informar(QString::fromUtf8(QJsonDocument(QJsonObject{{"v", 1}, {"windows", QJsonArray()}, {"screens", QJsonArray()},
                                                              {"mosaic", monitores}}).toJson()));
        QVERIFY(mudou.wait(5000));
        QCOMPARE(fonte.tiling().size(), 16);
        QCOMPARE(fonte.tiling().first().desktops.size(), 20);
        QCOMPARE(fonte.tiling().first().desktops.first().name.size(), 32);
        QCOMPARE(fonte.tiling().first().screen.size(), 64);
        QCOMPARE(fonte.tiling().first().layout.size(), 64);
    }

    void osPedidosDoMosaicoVaoAoScriptNaOrdem()
    {
        KWinWindowState fonte(QDBusConnection::sessionBus(), QString());
        fonte.setTilingLayout(QStringLiteral("DP-1"), QStringLiteral("BSP"));
        fonte.setTiling(QStringLiteral("DP-1"), false);
        fonte.setTilingAll(true);
        fonte.toggleMonocle(QStringLiteral("HDMI-1"));
        const QJsonArray recebidos = pedidos(fonte);
        QCOMPARE(recebidos.size(), 4);
        QCOMPARE(recebidos.at(0).toObject(), (QJsonObject{{"op", "mosaicLayout"}, {"screen", "DP-1"}, {"layout", "BSP"}}));
        QCOMPARE(recebidos.at(1).toObject(), (QJsonObject{{"op", "mosaicTiling"}, {"screen", "DP-1"}, {"on", false}}));
        QCOMPARE(recebidos.at(2).toObject(), (QJsonObject{{"op", "mosaicAll"}, {"on", true}}));
        QCOMPARE(recebidos.at(3).toObject(), (QJsonObject{{"op", "monocle"}, {"screen", "HDMI-1"}}));
    }

    // O KWin que sai leva o mosaico com ele.
    void semOKWinOMosaicoSome()
    {
        KWinWindowState fonte(QDBusConnection::sessionBus(), QString());
        QSignalSpy mudou(&fonte, &WindowStateSource::changed);
        informar(QString::fromUtf8(kRelato));
        QVERIFY(mudou.wait(5000));
        QVERIFY(fonte.tilingAvailable());
        informar(QStringLiteral(R"({"v":1,"windows":[],"screens":[],"active":null})"));
        QTRY_VERIFY(!fonte.tilingAvailable());
    }

    // O Meta+T: o atalho público do KWin, chamado pelo kglobalaccel (nunca registrado aqui).
    void oAtalhoDoEditorDeBlocosVaiAoKglobalaccel()
    {
        QDBusConnection outra = QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("kglobalaccel"));
        FakeDbusService global(outra, QStringLiteral("org.kde.kglobalaccel"));
        global.methods[QStringLiteral("org.kde.kglobalaccel.Component.invokeShortcut")] = [](const QDBusMessage &m) {
            return m.createReply();
        };
        KWinWindowState fonte(QDBusConnection::sessionBus(), QString());
        fonte.openTileEditor();
        QTRY_COMPARE(global.calls, QStringList{QStringLiteral("/component/kwin org.kde.kglobalaccel.Component.invokeShortcut")});
        QTRY_VERIFY(global.unhandled.isEmpty());
    }

    // O foco que segue o mouse, no kwinrc (e só num arquivo de teste): liga como o masir inicia,
    // e desliga voltando ao que o usuário tinha.
    void oFocoQueSegueOMouseEscreveOKwinrcEPedeQueOKWinReleia()
    {
        QTemporaryDir pasta;
        QDBusConnection outra = QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("kwin"));
        FakeDbusService kwin(outra, QStringLiteral("org.kde.KWin"));
        kwin.methods[QStringLiteral("org.kde.KWin.reconfigure")] = [](const QDBusMessage &m) { return m.createReply(); };
        const QString arquivo = pasta.filePath(QStringLiteral("kwinrc"));
        {
            KConfig config(arquivo, KConfig::SimpleConfig);
            config.group(QStringLiteral("Windows")).writeEntry("FocusPolicy", 2);
        }
        KWinWindowState fonte(QDBusConnection::sessionBus(), QString());
        fonte.setKWinConfigFile(arquivo);
        fonte.setStateFile(pasta.filePath(QStringLiteral("estado")));
        auto politica = [&arquivo] {
            KConfig config(arquivo, KConfig::SimpleConfig);
            return config.group(QStringLiteral("Windows")).readEntry("FocusPolicy", -1);
        };
        fonte.setFocusFollowsMouse(true);
        QCOMPARE(politica(), 1);
        QTRY_COMPARE(kwin.calls, QStringList{QStringLiteral("/KWin org.kde.KWin.reconfigure")});
        // Ligar de novo não muda nada, e desligar volta ao de antes (2).
        fonte.setFocusFollowsMouse(true);
        fonte.setFocusFollowsMouse(false);
        QCOMPARE(politica(), 2);
        QTRY_COMPARE(kwin.calls.size(), 2);
        // Desligar sem ter ligado não mexe no do usuário.
        fonte.setFocusFollowsMouse(false);
        QCOMPARE(politica(), 2);
        QTest::qWait(100);
        QCOMPARE(kwin.calls.size(), 2);
    }

    void seOFocoJaSegueOMouseNadaMuda()
    {
        QTemporaryDir pasta;
        QDBusConnection outra = QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("kwin2"));
        FakeDbusService kwin(outra, QStringLiteral("org.kde.KWin"));
        kwin.methods[QStringLiteral("org.kde.KWin.reconfigure")] = [](const QDBusMessage &m) { return m.createReply(); };
        const QString arquivo = pasta.filePath(QStringLiteral("kwinrc"));
        {
            KConfig config(arquivo, KConfig::SimpleConfig);
            config.group(QStringLiteral("Windows")).writeEntry("FocusPolicy", 1);
        }
        KWinWindowState fonte(QDBusConnection::sessionBus(), QString());
        fonte.setKWinConfigFile(arquivo);
        fonte.setStateFile(pasta.filePath(QStringLiteral("estado")));
        fonte.setFocusFollowsMouse(true);
        fonte.setFocusFollowsMouse(false); // o que não foi a Ilha que pôs, não é dela para tirar
        QTest::qWait(100);
        QVERIFY(kwin.calls.isEmpty());
        KConfig config(arquivo, KConfig::SimpleConfig);
        QCOMPARE(config.group(QStringLiteral("Windows")).readEntry("FocusPolicy", -1), 1);
    }
    // A política de antes fica no estado da Ilha, não na memória: a Ilha que reinicia (ou cai) com o
    // foco ligado ainda a devolve, e a que sai a devolve também.
    void aPoliticaDeAntesSobreviveAUmReinicioDaIlha()
    {
        QTemporaryDir pasta;
        QDBusConnection outra = QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("kwin3"));
        FakeDbusService kwin(outra, QStringLiteral("org.kde.KWin"));
        kwin.methods[QStringLiteral("org.kde.KWin.reconfigure")] = [](const QDBusMessage &m) { return m.createReply(); };
        const QString arquivo = pasta.filePath(QStringLiteral("kwinrc"));
        const QString estado = pasta.filePath(QStringLiteral("estado"));
        {
            KConfig config(arquivo, KConfig::SimpleConfig);
            config.group(QStringLiteral("Windows")).writeEntry("FocusPolicy", 2);
        }
        auto politica = [&arquivo] {
            KConfig config(arquivo, KConfig::SimpleConfig);
            return config.group(QStringLiteral("Windows")).readEntry("FocusPolicy", -1);
        };
        {
            auto *fonte = new KWinWindowState(QDBusConnection::sessionBus(), QString());
            fonte->setKWinConfigFile(arquivo);
            fonte->setStateFile(estado);
            fonte->setFocusFollowsMouse(true);
            QCOMPARE(politica(), 1);
            // O kwinrc guarda só o que é do KWin: o de antes está no estado da Ilha.
            KConfig config(arquivo, KConfig::SimpleConfig);
            QVERIFY(!config.group(QStringLiteral("Windows")).hasKey("FocusPolicyBefore"));
            // Sair: o destrutor devolve a de antes.
            delete fonte;
            QCOMPARE(politica(), 2);
        }
        // Reiniciou no meio: o foco ficou ligado e o estado guarda o 2 (a Ilha caiu, sem destrutor).
        {
            KConfig config(arquivo, KConfig::SimpleConfig);
            config.group(QStringLiteral("Windows")).writeEntry("FocusPolicy", 1);
            KConfig guardado(estado, KConfig::SimpleConfig);
            guardado.group(QStringLiteral("Mosaico")).writeEntry("FocusPolicyBefore", 2);
        }
        KWinWindowState nova(QDBusConnection::sessionBus(), QString());
        nova.setKWinConfigFile(arquivo);
        nova.setStateFile(estado);
        // A opção já desligada: a Ilha nova devolve o valor guardado.
        nova.setFocusFollowsMouse(false);
        QCOMPARE(politica(), 2);
        QTRY_VERIFY(!kwin.calls.isEmpty());
        // E o estado esqueceu: desligar de novo não mexe no que a pessoa pôs depois.
        {
            KConfig config(arquivo, KConfig::SimpleConfig);
            config.group(QStringLiteral("Windows")).writeEntry("FocusPolicy", 1);
        }
        nova.setFocusFollowsMouse(false);
        QCOMPARE(politica(), 1);
    }

    void seAPessoaMudouAPoliticaNoMeioAIlhaSoEsqueceAGuardada()
    {
        QTemporaryDir pasta;
        const QString arquivo = pasta.filePath(QStringLiteral("kwinrc"));
        const QString estado = pasta.filePath(QStringLiteral("estado"));
        {
            KConfig config(arquivo, KConfig::SimpleConfig);
            config.group(QStringLiteral("Windows")).writeEntry("FocusPolicy", 3);
            KConfig guardado(estado, KConfig::SimpleConfig);
            guardado.group(QStringLiteral("Mosaico")).writeEntry("FocusPolicyBefore", 0);
        }
        KWinWindowState fonte(QDBusConnection::sessionBus(), QString());
        fonte.setKWinConfigFile(arquivo);
        fonte.setStateFile(estado);
        fonte.setFocusFollowsMouse(false);
        KConfig config(arquivo, KConfig::SimpleConfig);
        QCOMPARE(config.group(QStringLiteral("Windows")).readEntry("FocusPolicy", -1), 3);
        KConfig guardado(estado, KConfig::SimpleConfig);
        QVERIFY(!guardado.group(QStringLiteral("Mosaico")).hasKey("FocusPolicyBefore"));
    }

    // Sem arquivo de estado não há onde guardar a política de antes: nada é feito (os testes e as
    // fontes sem estado nunca tocam no kwinrc).
    void semArquivoDeEstadoNaoTocaNoKwinrc()
    {
        QTemporaryDir pasta;
        const QString arquivo = pasta.filePath(QStringLiteral("kwinrc"));
        KWinWindowState fonte(QDBusConnection::sessionBus(), QString());
        fonte.setKWinConfigFile(arquivo);
        fonte.setFocusFollowsMouse(true);
        QVERIFY(!QFile::exists(arquivo));
    }

    // O layout e o monocle que o script guarda: a Ilha os guarda e os reenvia ao script que recarrega
    // (o primeiro relato dele traz boot).
    void aIlhaGuardaOQueOScriptEsqueceEReenviaNoRecarregamento()
    {
        KWinWindowState fonte(QDBusConnection::sessionBus(), QString());
        QSignalSpy mudou(&fonte, &WindowStateSource::changed);
        const auto relato = [](bool boot, const QString &monitor) {
            return QStringLiteral(R"({"v":1,"windows":[],"screens":[],"active":null,%1"mosaic":[%2]})")
                .arg(boot ? QStringLiteral(R"("boot":true,)") : QString(), monitor);
        };
        informar(relato(true, QStringLiteral(R"({"name":"DP-1","x":0,"y":0,"w":10,"h":10,"desktops":[],"layout":""})")));
        QTRY_COMPARE(mudou.size(), 1);
        // Nada guardado ainda: o script novo não recebe restore.
        QVERIFY(fonte.tiling().size() == 1);
        informar(relato(false, QStringLiteral(R"({"name":"DP-1","x":0,"y":0,"w":10,"h":10,"desktops":[],"layout":"","saved":["H",1,1],"monoId":"{abc}"})")));
        QTRY_COMPARE(mudou.size(), 2);
        // O script recarregou: relato novo sem nada, com boot. A Ilha pede a restauração.
        informar(relato(true, QStringLiteral(R"({"name":"DP-1","x":0,"y":0,"w":10,"h":10,"desktops":[],"layout":""})")));
        QTRY_COMPARE(mudou.size(), 3);
        const QJsonArray recebidos = pedidos(fonte);
        QCOMPARE(recebidos.size(), 1);
        const QJsonObject pedido = recebidos.at(0).toObject();
        QCOMPARE(pedido.value(QLatin1String("op")).toString(), QStringLiteral("restore"));
        QCOMPARE(pedido.value(QLatin1String("saved")).toObject().value(QLatin1String("DP-1")).toArray(), (QJsonArray{"H", 1, 1}));
        QCOMPARE(pedido.value(QLatin1String("mono")).toObject().value(QLatin1String("DP-1")).toString(), QStringLiteral("{abc}"));
    }
};

ILHA_TEST_MAIN(TesteMosaicoDoKWin)
#include "teste_mosaico_do_kwin.moc"
