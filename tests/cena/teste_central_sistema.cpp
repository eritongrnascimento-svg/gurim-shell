// A Central de controle com os controles do sistema, contra as fontes simuladas: a luz
// noturna, "Não incomodar", o brilho por tela, a bateria e os perfis de energia, o modo
// avião, os atalhos e a lista de controles. Comportamento do mod (ControlPanel).
#include "aplicativo/network_binding.h"
#include "aplicativo/look_sources_binding.h"
#include "aplicativo/system_binding.h"
#include "apoio/fake_look_sources.h"
#include "apoio/fake_network_source.h"
#include "apoio/fake_system_sources.h"
#include "apoio/teste.h"
#include "aplicativo/options_binding.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include <QSignalSpy>
#include "catalogo/options_catalog.h"

#include <QTemporaryDir>

struct Cena {
    FakeSwitchSource luz;
    FakeSwitchSource naoIncomodar;
    FakeBrightnessSource brilho;
    FakePowerSource energia;
    FakeNetworkSource rede;
    FakeBluetoothSource bluetooth;
    FakeLauncher atalhos;
    IslandModel modelo;
    ControlCenterModel *central = modelo.controlCenter();
    Cena()
    {
        bindNightLightSource(luz, modelo);
        bindDoNotDisturbSource(naoIncomodar, modelo);
        bindBrightnessSource(brilho, modelo);
        bindPowerSource(energia, modelo);
        bindNetworkSource(rede, modelo);
        bindBluetoothSource(bluetooth, modelo);
        atalhos.missing = {QStringLiteral("calculator")};
        bindLauncher(atalhos, modelo);
    }
    void desligaOsRadios()
    {
        NetworkState r = rede.state();
        r.wifiEnabled = false;
        rede.set(r);
        BluetoothState b = bluetooth.state();
        b.powered = false;
        bluetooth.set(b);
    }
};

class TesteCentralSistema : public QObject {
    Q_OBJECT
private slots:
    void aLuzNoturnaENaoIncomodarLigamEDesligam()
    {
        Cena cena;
        QVERIFY(cena.central->nightLightAvailable());
        QVERIFY(!cena.central->nightLightOn());
        cena.central->toggleNightLight();
        cena.central->toggleDoNotDisturb();
        QCOMPARE(cena.luz.writes, QStringList{QStringLiteral("ligar")});
        QCOMPARE(cena.naoIncomodar.writes, QStringList{QStringLiteral("ligar")});
        cena.luz.set({true, true, true});
        cena.naoIncomodar.set({true, true, true});
        QVERIFY(cena.central->nightLightOn());
        QVERIFY(cena.central->doNotDisturbOn());
        cena.central->toggleNightLight();
        cena.central->toggleDoNotDisturb();
        QCOMPARE(cena.luz.writes.last(), QStringLiteral("desligar"));
        QCOMPARE(cena.naoIncomodar.writes.last(), QStringLiteral("desligar"));
    }

    // Sem a interface do Plasma, ou com a luz noturna desativada nas Configurações do
    // sistema, o controle fica esmaecido e nada é pedido.
    void semAInterfaceNadaEPedido()
    {
        Cena cena;
        cena.luz.set({true, false, false});
        QVERIFY(cena.central->nightLightAvailable());
        QVERIFY(!cena.central->nightLightConfigured());
        cena.central->toggleNightLight();
        cena.luz.set(SwitchState());
        cena.naoIncomodar.set(SwitchState());
        QVERIFY(!cena.central->nightLightAvailable());
        QVERIFY(!cena.central->doNotDisturbAvailable());
        cena.central->toggleNightLight();
        cena.central->toggleDoNotDisturb();
        QCOMPARE(cena.luz.writes, QStringList());
        QCOMPARE(cena.naoIncomodar.writes, QStringList());
    }

    // Um controle deslizante por tela, com o nome dela e o brilho em porcentagem.
    void oBrilhoTemUmControlePorTela()
    {
        Cena cena;
        QVERIFY(cena.central->brightnessAvailable());
        const QVariantList telas = cena.central->brightnessDisplays();
        QCOMPARE(telas.size(), 2);
        QCOMPARE(telas.at(0).toMap().value(QStringLiteral("label")).toString(), QStringLiteral("Tela do notebook"));
        QCOMPARE(telas.at(0).toMap().value(QStringLiteral("percent")).toInt(), 60);
        QCOMPARE(telas.at(1).toMap().value(QStringLiteral("percent")).toInt(), 50);
        QCOMPARE(cena.central->brightnessPercent(), 60);
        cena.central->changeBrightness(1, 0.734);
        cena.central->changeBrightness(0, 2);
        QCOMPARE(cena.brilho.writes, (QStringList{QStringLiteral("display1 73"), QStringLiteral("display0 1000")}));
    }

    // Mod: SetBrightness (104836) diz o nível da tela do monitor da ilha, não o da primeira da lista.
    void aBolhaDoBrilhoEDaTelaDaIlha()
    {
        Cena cena;
        BrightnessState estado = cena.brilho.state();
        estado.displays[0].internal = true;
        estado.displays[1].label = QStringLiteral("DELL U2720Q");
        cena.brilho.set(estado);
        QSignalSpy bolha(cena.central, &ControlCenterModel::brightnessBubble);
        cena.central->setIslandScreen(QStringLiteral("DP-1"), QStringLiteral("U2720Q"));
        QCOMPARE(cena.central->brightnessPercent(), 50);
        cena.central->wheelBrightness(120);
        QCOMPARE(bolha.last().at(0).toString(), QStringLiteral("Brilho 55%"));
        cena.central->setIslandScreen(QStringLiteral("eDP-1"), QStringLiteral("Painel"));
        QCOMPARE(cena.central->brightnessPercent(), 60);
        // Sem achar a tela, a primeira.
        cena.central->setIslandScreen(QStringLiteral("DP-2"), QStringLiteral("Outro"));
        QCOMPARE(cena.central->brightnessPercent(), 60);
    }

    // A roda no item de brilho: 5% a cada dente, só na tela da ilha (mod: SetBrightness, 104840).
    void aRodaMudaOBrilho5PorCentoPorDente()
    {
        Cena cena;
        QSignalSpy bolha(cena.central, &ControlCenterModel::brightnessBubble);
        cena.central->wheelBrightness(120);
        QCOMPARE(cena.brilho.writes, (QStringList{QStringLiteral("display0 650")}));
        // O texto da bolha de texto: o nível pedido na tela da ilha (mod: 104845).
        QCOMPARE(bolha.count(), 1);
        QCOMPARE(bolha.last().at(0).toString(), QStringLiteral("Brilho 65%"));
        cena.brilho.writes.clear();
        // Meio dente não muda, nem diz nada; o outro meio completa.
        cena.central->wheelBrightness(-60);
        QCOMPARE(cena.brilho.writes, QStringList());
        QCOMPARE(bolha.count(), 1);
        cena.central->wheelBrightness(-60);
        QCOMPARE(bolha.last().at(0).toString(), QStringLiteral("Brilho 55%"));
        QCOMPARE(cena.brilho.writes, (QStringList{QStringLiteral("display0 550")}));
        // Numa ilha de outra tela (DP-1, a segunda), só essa muda.
        BrightnessState duas = cena.brilho.state();
        duas.displays[1].label = QStringLiteral("DELL U2720Q");
        cena.brilho.set(duas);
        cena.central->setIslandScreen(QStringLiteral("DP-1"), QStringLiteral("U2720Q"));
        cena.brilho.writes.clear();
        cena.central->wheelBrightness(120);
        QCOMPARE(cena.brilho.writes, (QStringList{QStringLiteral("display1 55")}));
        cena.central->setIslandScreen(QString(), QString());
        // No fim, nada passa do máximo.
        BrightnessState cheio = cena.brilho.state();
        cheio.displays[0].brightness = 1000;
        cheio.displays.removeLast();
        cena.brilho.set(cheio);
        cena.brilho.writes.clear();
        cena.central->wheelBrightness(240);
        QCOMPARE(cena.brilho.writes, QStringList());
    }

    // Sem o PowerDevil, ou sem tela de brilho ajustável, nada é pedido.
    void semOPowerDevilOBrilhoFicaIndisponivel()
    {
        Cena cena;
        cena.brilho.set(BrightnessState{true, {}});
        QVERIFY(!cena.central->brightnessAvailable());
        cena.brilho.set(BrightnessState());
        QVERIFY(!cena.central->brightnessAvailable());
        QVERIFY(cena.central->brightnessShown());
        cena.central->wheelBrightness(120);
        cena.central->changeBrightness(0, 0.5);
        QCOMPARE(cena.brilho.writes, QStringList());
    }

    void aBateriaMostraONivelEACarga()
    {
        Cena cena;
        QVERIFY(cena.central->batteryShown());
        QCOMPARE(cena.central->batteryPercent(), 76);
        QVERIFY(!cena.central->batteryCharging());
        cena.energia.set({false, 0, false, {}, {}});
        QVERIFY(!cena.central->batteryShown());
    }

    // O desenho da bateria em dez degraus, com o raio carregando (mod: BatteryGlyphFor).
    void oIconeDaBateriaTemDezDegraus_data()
    {
        QTest::addColumn<double>("nivel");
        QTest::addColumn<bool>("carregando");
        QTest::addColumn<QString>("icone");
        QTest::newRow("vazia") << 3.0 << false << "battery-0";
        QTest::newRow("76") << 76.4 << false << "battery-8";
        QTest::newRow("cheia") << 100.0 << false << "battery";
        QTest::newRow("carregando 40") << 40.0 << true << "battery-charging-4";
        QTest::newRow("carregando 90") << 91.0 << true << "battery-charging-full";
        QTest::newRow("carregada") << 97.0 << true << "battery-charging";
    }
    void oIconeDaBateriaTemDezDegraus()
    {
        QFETCH(double, nivel);
        QFETCH(bool, carregando);
        QFETCH(QString, icone);
        Cena cena;
        cena.energia.set({true, nivel, carregando, {}, {}});
        QCOMPARE(cena.central->batteryIcon(), icone);
    }

    // Os perfis do power-profiles-daemon, e o clique troca de perfil.
    void oPerfilDeEnergiaTroca()
    {
        Cena cena;
        QCOMPARE(cena.central->powerProfiles(),
                 (QStringList{QStringLiteral("power-saver"), QStringLiteral("balanced"), QStringLiteral("performance")}));
        QCOMPARE(cena.central->powerProfile(), QStringLiteral("balanced"));
        cena.central->chooseProfile(QStringLiteral("balanced"));
        cena.central->chooseProfile(QStringLiteral("nenhum"));
        cena.central->chooseProfile(QStringLiteral("power-saver"));
        QCOMPARE(cena.energia.writes, QStringList{QStringLiteral("power-saver")});
    }

    // O modo avião desliga o Wi-Fi e o Bluetooth, e ao sair religa os que estavam ligados.
    // Ligado é com os dois desligados (como no miniaplicativo de redes do Plasma).
    void oModoAviaoDesligaERestauraOsRadios()
    {
        Cena cena;
        QVERIFY(cena.central->airplaneAvailable());
        QVERIFY(!cena.central->airplaneOn());
        BluetoothState b = cena.bluetooth.state();
        b.powered = false;
        cena.bluetooth.set(b);
        cena.central->toggleAirplane();
        QCOMPARE(cena.rede.writes, QStringList{QStringLiteral("wi-fi 0")});
        QCOMPARE(cena.bluetooth.writes, QStringList());
        cena.desligaOsRadios();
        QVERIFY(cena.central->airplaneOn());
        cena.central->toggleAirplane();
        QCOMPARE(cena.rede.writes.last(), QStringLiteral("wi-fi 1"));
        QCOMPARE(cena.bluetooth.writes, QStringList());
    }

    // Já sem rádios ligados ao iniciar: sair do modo avião liga os dois.
    void sairDoModoAviaoSemLembrancaLigaTudo()
    {
        Cena cena;
        cena.desligaOsRadios();
        QVERIFY(cena.central->airplaneOn());
        cena.central->toggleAirplane();
        QCOMPARE(cena.rede.writes, QStringList{QStringLiteral("wi-fi 1")});
        QCOMPARE(cena.bluetooth.writes, QStringList{QStringLiteral("bluetooth 1")});
    }

    void semRadiosNaoHaModoAviao()
    {
        Cena cena;
        cena.rede.set(NetworkState());
        cena.bluetooth.set(BluetoothState());
        QVERIFY(!cena.central->airplaneAvailable());
        QVERIFY(!cena.central->airplaneOn());
        cena.central->toggleAirplane();
        QCOMPARE(cena.rede.writes, QStringList());
        QCOMPARE(cena.bluetooth.writes, QStringList());
    }

    // As fileiras da página inicial: os blocos dois a dois, os quadrados quatro a quatro e
    // cada seção sozinha, na ordem da lista; cada um com o motivo de estar esmaecido.
    static QString fileiras(const ControlCenterModel *central)
    {
        QStringList texto;
        for (const QVariant &fileira : central->controlRows()) {
            QStringList itens;
            for (const QVariant &item : fileira.toMap().value(QStringLiteral("items")).toList()) {
                const QVariantMap mapa = item.toMap();
                const int motivo = mapa.value(QStringLiteral("reason")).toInt();
                itens << mapa.value(QStringLiteral("key")).toString() + (motivo ? QStringLiteral("!%1").arg(motivo) : QString());
            }
            texto << fileira.toMap().value(QStringLiteral("kind")).toString() + QLatin1Char(':') + itens.join(QLatin1Char(','));
        }
        return texto.join(QLatin1Char(' '));
    }

    // Sem lista guardada, os controles mostrados de saída no mod (kControls, shownByDefault).
    void semListaOsControlesDoMod()
    {
        Cena cena;
        QCOMPARE(fileiras(cena.central),
                 QStringLiteral("tile:network,bluetooth tile:dnd,nightLight button:project,cast!1,captions!1,accessibility "
                                "section:display section:sound section:battery section:powermode"));
    }

    // A lista do mod (controls): chaves separadas por vírgula, cada uma uma vez; "none" é
    // nenhuma. As chaves que a ilha não conhece ficam de fora.
    void aListaGuardadaEscolheEOrdena()
    {
        Cena cena;
        cena.central->setControls(QStringLiteral("airplane,lock,screenshot,calculator,cast,emoji,clipboard,network,display,naoExiste,lock,hotspot"));
        QCOMPARE(fileiras(cena.central),
                 QStringLiteral("tile:airplane button:lock,screenshot,calculator!3,cast!1 button:emoji,clipboard "
                                "tile:network section:display tile:hotspot!2"));
        cena.central->setControls(QStringLiteral("none"));
        QCOMPARE(fileiras(cena.central), QString());
    }

    void osAtalhosPedemAoLancador()
    {
        Cena cena;
        for (const char *atalho : {"screenshot", "lock", "emoji", "clipboard", "taskManager", "explorer", "showDesktop",
                                   "windowsSettings", "project", "accessibility"})
            cena.central->launch(QLatin1String(atalho));
        // Sem equivalente, ou sem o programa: nada.
        cena.central->launch(QStringLiteral("cast"));
        cena.central->launch(QStringLiteral("calculator"));
        cena.central->launch(QStringLiteral("network"));
        QCOMPARE(cena.atalhos.launched,
                 (QStringList{QStringLiteral("screenshot"), QStringLiteral("lock"), QStringLiteral("emoji"),
                              QStringLiteral("clipboard"), QStringLiteral("taskManager"), QStringLiteral("explorer"),
                              QStringLiteral("showDesktop"), QStringLiteral("windowsSettings"), QStringLiteral("project"),
                              QStringLiteral("accessibility")}));
    }

    // O modo escuro do sistema chega à Central pelas cores do sistema.
    void oModoEscuroVemDasCoresDoSistema()
    {
        Cena cena;
        FakeSystemColors cores(Qt::blue, true);
        FakeWindowColor janela;
        bindLookSources(cores, janela, cena.modelo);
        QVERIFY(cena.central->darkMode());
        cores.set(Qt::blue, false);
        QVERIFY(!cena.central->darkMode());
    }

    // O modo escuro troca para o outro esquema de cores, e fica realçado no escuro.
    void oModoEscuroTrocaOEsquema()
    {
        Cena cena;
        cena.central->setDarkMode(true);
        QVERIFY(cena.central->darkMode());
        cena.central->launch(QStringLiteral("darkMode"));
        cena.central->setDarkMode(false);
        cena.central->launch(QStringLiteral("darkMode"));
        QCOMPARE(cena.atalhos.launched, (QStringList{QStringLiteral("lightMode"), QStringLiteral("darkMode")}));
    }

    // islandBattery (padrão: ligado) e islandBrightness (padrão: desligado): os ícones na
    // pílula, depois do volume (mod: PillGroup::Battery e Brightness). A bateria só com
    // uma bateria; o brilho só com uma tela de brilho ajustável.
    void osIconesDaBateriaEDoBrilhoNaPilula()
    {
        QTemporaryDir pasta;
        SettingsStore opcoes(pasta.filePath(QStringLiteral("ilharc")), padroesDoMod());
        Cena cena;
        bindOptions(opcoes, cena.modelo);
        QVERIFY(cena.modelo.items().contains(QStringLiteral("battery")));
        QVERIFY(!cena.modelo.items().contains(QStringLiteral("brightness")));
        QVERIFY(!cena.central->batteryPercentShown());
        opcoes.setValue(QStringLiteral("islandBrightness"), 1);
        opcoes.setValue(QStringLiteral("islandBatteryPercent"), 1);
        QVERIFY(cena.central->batteryPercentShown());
        const QStringList itens = cena.modelo.items();
        QVERIFY(itens.indexOf(QStringLiteral("volume")) < 0 || itens.indexOf(QStringLiteral("volume")) < itens.indexOf(QStringLiteral("battery")));
        QVERIFY(itens.indexOf(QStringLiteral("battery")) < itens.indexOf(QStringLiteral("clock")));
        QVERIFY(itens.contains(QStringLiteral("brightness")));
        cena.energia.set(PowerState());
        cena.brilho.set(BrightnessState());
        QVERIFY(!cena.modelo.items().contains(QStringLiteral("battery")));
        QVERIFY(!cena.modelo.items().contains(QStringLiteral("brightness")));
        opcoes.setValue(QStringLiteral("islandBattery"), 0);
        cena.energia.set(FakePowerSource().state());
        QVERIFY(!cena.modelo.items().contains(QStringLiteral("battery")));
    }

    // O ícone da bateria abre só a bateria e a energia; o do brilho, só o brilho; a seta
    // volta para a Central inteira no mesmo lugar (mod: SetOnly, 118417).
    void osIconesAbremSoASuaPagina()
    {
        QTemporaryDir pasta;
        SettingsStore opcoes(pasta.filePath(QStringLiteral("ilharc")), padroesDoMod());
        Cena cena;
        bindOptions(opcoes, cena.modelo);
        opcoes.setValue(QStringLiteral("islandBrightness"), 1);
        cena.modelo.clickItem(QStringLiteral("battery"), 80);
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("battery"));
        cena.modelo.showWholeControlCenter();
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("control"));
        QCOMPARE(cena.modelo.panelAnchor(), 80.0);
        cena.modelo.clickItem(QStringLiteral("brightness"), 90);
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("brightness"));
        cena.modelo.clickItem(QStringLiteral("brightness"), 90);
        QCOMPARE(cena.modelo.openPanel(), QString());
        // O item que sai fecha o seu painel.
        cena.modelo.clickItem(QStringLiteral("battery"), 80);
        cena.energia.set(PowerState());
        QCOMPARE(cena.modelo.openPanel(), QString());
    }

    // A lista de controles guardada (controls) vale na Central.
    void aListaDeControlesVemDasOpcoes()
    {
        QTemporaryDir pasta;
        SettingsStore opcoes(pasta.filePath(QStringLiteral("ilharc")), padroesDoMod());
        Cena cena;
        bindOptions(opcoes, cena.modelo);
        opcoes.setValue(QStringLiteral("controls"), QStringLiteral("airplane,lock"));
        QCOMPARE(fileiras(cena.central), QStringLiteral("tile:airplane button:lock"));
    }

    // Sem o brilho do PowerDevil, a opção do ícone do brilho fica esmaecida com o motivo.
    void semBrilhoAOpcaoDoBrilhoEsmaece()
    {
        Cena cena;
        QTemporaryDir pasta;
        SettingsStore opcoes(pasta.filePath(QStringLiteral("ilharc")), padroesDoMod());
        OptionsCatalog catalogo(&opcoes);
        bindControlOptions(cena.modelo, catalogo);
        const QString id = QStringLiteral("pref:Brightness");
        QVERIFY(!catalogo.state(id).value(QStringLiteral("dimmed")).toBool());
        cena.brilho.set({});
        QVERIFY(catalogo.state(id).value(QStringLiteral("dimmed")).toBool());
        QCOMPARE(catalogo.state(id).value(QStringLiteral("reason")).toString(), QStringLiteral("O Plasma não informa o brilho"));
        cena.brilho.set({true, {}});
        QCOMPARE(catalogo.state(id).value(QStringLiteral("reason")).toString(),
                 QStringLiteral("Nenhuma tela permite ajustar o brilho"));
    }
};

ILHA_TEST_MAIN(TesteCentralSistema)
#include "teste_central_sistema.moc"
