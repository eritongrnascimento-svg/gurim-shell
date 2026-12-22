// A Central de controle na cena: o item na pílula, o Wi-Fi, o cabo e o Bluetooth, contra as
// fontes simuladas. Comportamento do mod (ControlPanel): o sinal em quatro degraus
// (kGlyphWifi, sinal / 25), a velocidade do cabo em Mbps ou Gbps (DrawWifi, 83713), a rede
// guardada ou aberta conecta direto e a protegida pede a senha (View::Password).
#include "aplicativo/network_binding.h"
#include "aplicativo/options_binding.h"
#include "apoio/fake_network_source.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "modelo/island_model.h"

#include <QTemporaryDir>

struct Cena {
    FakeNetworkSource rede;
    FakeBluetoothSource bluetooth;
    IslandModel modelo;
    ControlCenterModel *central = modelo.controlCenter();
    Cena()
    {
        bindNetworkSource(rede, modelo);
        bindBluetoothSource(bluetooth, modelo);
    }
};

class TesteCentral : public QObject {
    Q_OBJECT
private slots:
    void aCentralMostraOEstadoDasFontes()
    {
        Cena cena;
        QVERIFY(cena.central->wifiAvailable());
        QVERIFY(cena.central->wifiEnabled());
        QCOMPARE(cena.central->wifiName(), QStringLiteral("Casa"));
        QCOMPARE(cena.central->networks().size(), 4);
        QVERIFY(cena.central->bluetoothAvailable());
        QVERIFY(cena.central->bluetoothPowered());
        QCOMPARE(cena.central->bluetoothName(), QStringLiteral("Fones"));
        QCOMPARE(cena.central->devices().size(), 3);
    }

    // Ligar as fontes e receber mudanças delas nunca escreve nelas: só um gesto escreve.
    void semGestoNadaEEscritoNasFontes()
    {
        Cena cena;
        NetworkState rede = cena.rede.state();
        rede.wifiEnabled = false;
        rede.networks.clear();
        cena.rede.set(rede);
        BluetoothState bluetooth = cena.bluetooth.state();
        bluetooth.powered = false;
        cena.bluetooth.set(bluetooth);
        QVERIFY(!cena.central->wifiEnabled());
        QVERIFY(!cena.central->bluetoothPowered());
        QCOMPARE(cena.rede.writes, QStringList());
        QCOMPARE(cena.bluetooth.writes, QStringList());
    }

    void oSinalTemQuatroDegraus_data()
    {
        QTest::addColumn<int>("sinal");
        QTest::addColumn<int>("degrau");
        QTest::newRow("nenhum") << 0 << 0;
        QTest::newRow("fraco") << 24 << 0;
        QTest::newRow("um") << 25 << 1;
        QTest::newRow("dois") << 60 << 2;
        QTest::newRow("três") << 75 << 3;
        QTest::newRow("cheio") << 100 << 3;
    }
    void oSinalTemQuatroDegraus()
    {
        QFETCH(int, sinal);
        QFETCH(int, degrau);
        Cena cena;
        NetworkState rede = cena.rede.state();
        rede.networks = {{QStringLiteral("Uma"), sinal, true, false, false}};
        cena.rede.set(rede);
        QCOMPARE(cena.central->networks().at(0).toMap().value(QStringLiteral("level")).toInt(), degrau);
    }

    void oIconeDoWiFiLigaEDesliga()
    {
        Cena cena;
        cena.central->toggleWifi();
        QCOMPARE(cena.rede.writes, QStringList{QStringLiteral("wi-fi 0")});
        NetworkState rede = cena.rede.state();
        rede.wifiEnabled = false;
        cena.rede.set(rede);
        cena.central->toggleWifi();
        QCOMPARE(cena.rede.writes.last(), QStringLiteral("wi-fi 1"));
    }

    // A rede guardada ou aberta conecta com um clique; a protegida pede a senha antes.
    void escolherUmaRedeConectaOuPedeASenha()
    {
        Cena cena;
        QVERIFY(!cena.central->chooseNetwork(QStringLiteral("Trabalho")));
        QVERIFY(!cena.central->chooseNetwork(QStringLiteral("Café aberto")));
        QCOMPARE(cena.rede.writes, (QStringList{QStringLiteral("conectar Trabalho"), QStringLiteral("conectar Café aberto")}));
        QVERIFY(cena.central->chooseNetwork(QStringLiteral("Vizinho")));
        QCOMPARE(cena.rede.writes.size(), 2);
        cena.central->connectWithPassword(QStringLiteral("Vizinho"), QStringLiteral("segredo"));
        QCOMPARE(cena.rede.writes.last(), QStringLiteral("conectar Vizinho segredo"));
        // A rede em uso: nada a fazer.
        QVERIFY(!cena.central->chooseNetwork(QStringLiteral("Casa")));
        QCOMPARE(cena.rede.writes.size(), 3);
    }

    void desconectarEEsquecerUmaRede()
    {
        Cena cena;
        cena.central->disconnectNetwork(QStringLiteral("Casa"));
        cena.central->forgetNetwork(QStringLiteral("Trabalho"));
        cena.central->forgetNetwork(QStringLiteral("Trabalho"));
        // Sem conexão guardada não há o que esquecer, nem o que perguntar.
        cena.central->forgetNetwork(QStringLiteral("Vizinho"));
        cena.central->forgetNetwork(QStringLiteral("Vizinho"));
        QCOMPARE(cena.rede.writes, (QStringList{QStringLiteral("desconectar Casa"), QStringLiteral("esquecer Trabalho")}));
    }

    // Mod 77020-77035, 78021 e 89649: o primeiro pedido pergunta "Esquecer mesmo?" e só o
    // segundo, na mesma rede, esquece; outra rede, ou cancelar, volta a perguntar.
    void esquecerPerguntaAntes()
    {
        Cena cena;
        QCOMPARE(cena.central->forgetAsked(), QString());
        cena.central->forgetNetwork(QStringLiteral("Trabalho"));
        QCOMPARE(cena.central->forgetAsked(), QStringLiteral("Trabalho"));
        QCOMPARE(cena.rede.writes, QStringList());
        // Outra rede guardada toma a pergunta, sem esquecer a primeira.
        cena.central->forgetNetwork(QStringLiteral("Casa"));
        QCOMPARE(cena.central->forgetAsked(), QStringLiteral("Casa"));
        QCOMPARE(cena.rede.writes, QStringList());
        // Um clique em outro lugar (ou outra página) desfaz a pergunta.
        cena.central->cancelForget();
        QCOMPARE(cena.central->forgetAsked(), QString());
        cena.central->forgetNetwork(QStringLiteral("Casa"));
        QCOMPARE(cena.rede.writes, QStringList());
        cena.central->forgetNetwork(QStringLiteral("Casa"));
        QCOMPARE(cena.rede.writes, QStringList{QStringLiteral("esquecer Casa")});
        QCOMPARE(cena.central->forgetAsked(), QString());
        // Esquecida, o próximo "Esquecer" na mesma rede pergunta de novo.
        cena.central->forgetNetwork(QStringLiteral("Casa"));
        QCOMPARE(cena.rede.writes.size(), 1);
    }

    void oMotivoDaFalhaFicaComARede()
    {
        Cena cena;
        NetworkState rede = cena.rede.state();
        rede.failedNetwork = QStringLiteral("Vizinho");
        rede.failure = NetworkFailure::WrongPassword;
        cena.rede.set(rede);
        QCOMPARE(cena.central->failedNetwork(), QStringLiteral("Vizinho"));
        QCOMPARE(cena.central->failure(), int(NetworkFailure::WrongPassword));
    }

    void semAdaptadorDeWiFiNadaEEscrito()
    {
        Cena cena;
        NetworkState rede;
        rede.wiredAvailable = true;
        cena.rede.set(rede);
        QVERIFY(!cena.central->wifiAvailable());
        cena.central->toggleWifi();
        cena.central->chooseNetwork(QStringLiteral("Casa"));
        cena.central->connectWithPassword(QStringLiteral("Casa"), QStringLiteral("x"));
        QCOMPARE(cena.rede.writes, QStringList());
    }

    void oCaboMostraOEstadoEAVelocidade_data()
    {
        QTest::addColumn<int>("velocidade");
        QTest::addColumn<QString>("texto");
        QTest::newRow("cem") << 100 << "100 Mbps";
        QTest::newRow("giga") << 1000 << "1 Gbps";
        QTest::newRow("dois e meio") << 2500 << "2.5 Gbps";
        QTest::newRow("desconhecida") << 0 << "";
    }
    void oCaboMostraOEstadoEAVelocidade()
    {
        QFETCH(int, velocidade);
        QFETCH(QString, texto);
        Cena cena;
        QVERIFY(cena.central->wiredAvailable());
        QVERIFY(!cena.central->wiredConnected());
        NetworkState rede = cena.rede.state();
        rede.wiredConnected = true;
        rede.wiredSpeed = velocidade;
        cena.rede.set(rede);
        QVERIFY(cena.central->wiredConnected());
        QCOMPARE(cena.central->wiredSpeedText(), texto);
    }

    void oBluetoothLigaEDesliga()
    {
        Cena cena;
        cena.central->toggleBluetooth();
        QCOMPARE(cena.bluetooth.writes, QStringList{QStringLiteral("bluetooth 0")});
    }

    // Um clique conecta fones e caixas, e desconecta o que está conectado.
    void umCliqueConectaOuDesconectaODispositivo()
    {
        Cena cena;
        cena.central->toggleDevice(QStringLiteral("AA:02"));
        cena.central->toggleDevice(QStringLiteral("AA:01"));
        QCOMPARE(cena.bluetooth.writes, (QStringList{QStringLiteral("conectar AA:02"), QStringLiteral("desconectar AA:01")}));
        // Desligado, ou sem adaptador, nada é pedido.
        BluetoothState bluetooth = cena.bluetooth.state();
        bluetooth.powered = false;
        cena.bluetooth.set(bluetooth);
        cena.central->toggleDevice(QStringLiteral("AA:02"));
        cena.bluetooth.set(BluetoothState());
        cena.central->toggleBluetooth();
        QCOMPARE(cena.bluetooth.writes.size(), 2);
    }

    // islandNetwork (padrão: ligado): o ícone da Central na pílula; o clique abre a Central.
    void oIconeNaPilulaAbreACentral()
    {
        QTemporaryDir pasta;
        SettingsStore opcoes(pasta.filePath(QStringLiteral("ilharc")), padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        // Sem fonte nenhuma, não há o que mostrar.
        QVERIFY(!modelo.controlCenter()->itemShown());
        FakeNetworkSource rede;
        bindNetworkSource(rede, modelo);
        QVERIFY(modelo.controlCenter()->itemShown());
        modelo.clickItem(QStringLiteral("controlCenter"), 40);
        QCOMPARE(modelo.openPanel(), QStringLiteral("control"));
        opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        QVERIFY(!modelo.controlCenter()->itemShown());
    }

    // Com entalhes, o ícone da Central fica no da direita quando nada foi guardado (mod:
    // DefaultNotchSide, PillGroup::Network), e a Central abre sob ele.
    void comEntalhesOIconeFicaNoEntalheDaDireita()
    {
        QTemporaryDir pasta;
        SettingsStore opcoes(pasta.filePath(QStringLiteral("ilharc")), padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        FakeNetworkSource rede;
        bindNetworkSource(rede, modelo);
        opcoes.setValue(QStringLiteral("islandPillNotches"), 3);
        QVERIFY(modelo.notch(2)->hasControlCenter());
        QVERIFY(!modelo.notch(1)->hasControlCenter());
        QVERIFY(!modelo.notch(2)->empty());
        opcoes.setValue(QStringLiteral("islandNotchSides"), QStringLiteral("000"));
        QVERIFY(modelo.notch(0)->hasControlCenter());
        modelo.clickItem(QStringLiteral("controlCenter"), 20);
        QCOMPARE(modelo.panelPart(), modelo.notch(0));
    }

    // A página de som aberta sozinha pelo ícone de volume volta para a Central inteira, no
    // mesmo lugar.
    void aPaginaAbertaSozinhaVoltaParaACentralInteira()
    {
        Cena cena;
        cena.modelo.sound()->setState(SoundState{true, 0.5, false, {}, {}});
        cena.modelo.clickItem(QStringLiteral("volume"), 70);
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("sound"));
        cena.modelo.showWholeControlCenter();
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("control"));
        QCOMPARE(cena.modelo.panelAnchor(), 70.0);
    }
};

ILHA_TEST_MAIN(TesteCentral)
#include "teste_central.moc"
