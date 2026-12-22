// O modo "Editar" da Central de controle: a Central que resulta da lista de controles
// (controls) depois de adicionar, remover e arrastar; os itens da pílula como botões da
// Central; e os botões da Central na pílula (pill*). Comportamento do mod (ControlPanel,
// 89826-89881 e 89348; Island::RunPillAction, 111471).
#include "aplicativo/network_binding.h"
#include "aplicativo/notifications_binding.h"
#include "apoio/fake_notification_source.h"
#include "aplicativo/options_binding.h"
#include "aplicativo/system_binding.h"
#include "aplicativo/media_binding.h"
#include "apoio/fake_media_source.h"
#include "apoio/fake_network_source.h"
#include "apoio/fake_sound_source.h"
#include "aplicativo/sound_binding.h"
#include "apoio/fake_system_sources.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/profiles.h"
#include "armazenamento/settings_store.h"
#include "catalogo/options_catalog.h"

#include <QSignalSpy>
#include <QTemporaryDir>

struct Cena {
    QTemporaryDir pasta;
    SettingsStore opcoes{pasta.filePath(QStringLiteral("ilharc")), padroesDoMod()};
    FakeSwitchSource luz;
    FakeSwitchSource naoIncomodar;
    FakeNetworkSource rede;
    FakeBluetoothSource bluetooth;
    FakeLauncher atalhos;
    IslandModel modelo;
    ControlCenterModel *central = modelo.controlCenter();
    Cena()
    {
        bindOptions(opcoes, modelo);
        bindNightLightSource(luz, modelo);
        bindDoNotDisturbSource(naoIncomodar, modelo);
        bindNetworkSource(rede, modelo);
        bindBluetoothSource(bluetooth, modelo);
        atalhos.missing = {QStringLiteral("calculator")};
        bindLauncher(atalhos, modelo);
    }
    QString guardado() const { return opcoes.value(QStringLiteral("controls")).toString(); }
};

// A Central em texto: "tipo:chave,chave" por fileira, com "!motivo" nos esmaecidos.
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

class TesteCentralEditar : public QObject {
    Q_OBJECT
private slots:
    // A escolha, a ordem e os botões na pílula fazem parte do perfil (mod: 98510).
    void aEscolhaFazParteDoPerfil()
    {
        const QStringList chaves = profileKeys();
        QVERIFY(chaves.contains(QStringLiteral("controls")));
        for (const QString &chave : ControlCenterModel::pillActionKeys())
            QVERIFY2(chaves.contains(QStringLiteral("pill") + chave.at(0).toUpper() + chave.mid(1)), qPrintable(chave));
    }

    // Escolhida na Central, a lista vai com o perfil em uso e volta com ele.
    void aListaEscolhidaVaiEVoltaComOPerfil()
    {
        Cena cena;
        Profiles perfis(&cena.opcoes, profileKeys(), resetKeys());
        cena.opcoes.setValue(QStringLiteral("controls"), QStringLiteral("network,dnd"));
        const int trabalho = perfis.add();
        cena.central->moveControl(QStringLiteral("dnd"), QStringLiteral("network"));
        cena.opcoes.setValue(QStringLiteral("pillLock"), 1);
        const int casa = perfis.add();
        cena.central->removeControl(QStringLiteral("dnd"));
        cena.opcoes.setValue(QStringLiteral("pillLock"), 0);
        QVERIFY(perfis.apply(trabalho));
        QCOMPARE(fileiras(cena.central), QStringLiteral("tile:dnd,network"));
        QVERIFY(cena.modelo.items().contains(QStringLiteral("action:lock")));
        QVERIFY(perfis.apply(casa));
        QCOMPARE(fileiras(cena.central), QStringLiteral("tile:network"));
        QVERIFY(!cena.modelo.items().contains(QStringLiteral("action:lock")));
    }

    // Adicionado vai para o fim; o "-" tira; a lista fica gravada e a Central a segue.
    void adicionarERemoverGravamALista()
    {
        Cena cena;
        cena.opcoes.setValue(QStringLiteral("controls"), QStringLiteral("network,lock"));
        cena.central->addControl(QStringLiteral("airplane"));
        QCOMPARE(cena.guardado(), QStringLiteral("network,lock,airplane"));
        QCOMPARE(fileiras(cena.central), QStringLiteral("tile:network button:lock tile:airplane"));
        cena.central->addControl(QStringLiteral("lock")); // já está: nada muda
        cena.central->addControl(QStringLiteral("naoExiste")); // a ilha não conhece
        QCOMPARE(cena.guardado(), QStringLiteral("network,lock,airplane"));
        cena.central->removeControl(QStringLiteral("lock"));
        QCOMPARE(cena.guardado(), QStringLiteral("network,airplane"));
        QCOMPARE(fileiras(cena.central), QStringLiteral("tile:network,airplane"));
    }

    // Sem nada, grava "none": vazio voltaria aos controles de saída (mod: SaveControls).
    void semNenhumGravaNone()
    {
        Cena cena;
        cena.opcoes.setValue(QStringLiteral("controls"), QStringLiteral("dnd"));
        cena.central->removeControl(QStringLiteral("dnd"));
        QCOMPARE(cena.guardado(), QStringLiteral("none"));
        QCOMPARE(fileiras(cena.central), QString());
    }

    // A primeira mudança, sem lista guardada, grava a lista de saída inteira.
    void aPrimeiraMudancaGravaOsDeSaida()
    {
        Cena cena;
        cena.central->removeControl(QStringLiteral("cast"));
        QCOMPARE(cena.guardado(), QStringLiteral("network,bluetooth,dnd,nightLight,project,captions,accessibility,"
                                                 "display,sound,battery,powermode"));
    }

    // Arrastado sobre outro, toma o lugar dele; os outros abrem espaço (mod: 89360-89372).
    void arrastarTomaOLugarDoOutro()
    {
        Cena cena;
        cena.opcoes.setValue(QStringLiteral("controls"), QStringLiteral("network,bluetooth,dnd,lock,display"));
        cena.central->moveControl(QStringLiteral("display"), QStringLiteral("bluetooth"));
        QCOMPARE(cena.guardado(), QStringLiteral("network,display,bluetooth,dnd,lock"));
        QCOMPARE(fileiras(cena.central), QStringLiteral("tile:network section:display tile:bluetooth,dnd button:lock"));
        cena.central->moveControl(QStringLiteral("network"), QStringLiteral("lock"));
        QCOMPARE(cena.guardado(), QStringLiteral("display,bluetooth,dnd,lock,network"));
        cena.central->moveControl(QStringLiteral("network"), QStringLiteral("naoExiste"));
        QCOMPARE(cena.guardado(), QStringLiteral("display,bluetooth,dnd,lock,network"));
    }

    // Os que podem ser adicionados: os que a ilha conhece e a lista não tem, na ordem do mod.
    void osQueFaltamPodemSerAdicionados()
    {
        Cena cena;
        cena.opcoes.setValue(QStringLiteral("controls"), QStringLiteral("network,bluetooth,dnd,nightLight,hotspot,airplane,"
                                                                        "project,cast,captions,accessibility,darkMode,"
                                                                        "screenshot,lock,emoji,clipboard,taskManager,"
                                                                        "touchKeyboard,windowsSettings,display,sound"));
        QCOMPARE(cena.central->addable(),
                 (QStringList{QStringLiteral("calculator"), QStringLiteral("explorer"), QStringLiteral("showDesktop"), QStringLiteral("onScreenKeyboard"), QStringLiteral("winXMenu"), QStringLiteral("microphone"), QStringLiteral("notes"), QStringLiteral("tasks"), QStringLiteral("shortcuts"), QStringLiteral("weather"), QStringLiteral("updates"), QStringLiteral("notifications"), QStringLiteral("calendar"), QStringLiteral("media"), QStringLiteral("power"), QStringLiteral("usage"), QStringLiteral("profiles"), QStringLiteral("keyboardLanguage"), QStringLiteral("privacy"), QStringLiteral("drives"), QStringLiteral("desktops"), QStringLiteral("folders"), QStringLiteral("wallpaper"), QStringLiteral("komorebiLayout"), QStringLiteral("worldClocks"), QStringLiteral("nextEvent"), QStringLiteral("recycleBin"), QStringLiteral("timer"), QStringLiteral("trayIcons"), QStringLiteral("stopwatch"), QStringLiteral("pomodoro"), QStringLiteral("alarms"), QStringLiteral("battery"), QStringLiteral("powermode"), QStringLiteral("komorebi")}));
    }

    // Os dez quadrados que faltavam (mod: kControls, 40448-40552) entram na ordem do mod, no
    // modo "Editar" e na Central.
    void osDezQuadradosFicamNaOrdemDoMod()
    {
        Cena cena;
        const QString todos = QStringLiteral("onScreenKeyboard,microphone,weather,profiles,nextEvent,timer,trayIcons,"
                                             "stopwatch,pomodoro,alarms");
        cena.opcoes.setValue(QStringLiteral("controls"), todos);
        QCOMPARE(fileiras(cena.central), QStringLiteral("button:onScreenKeyboard,microphone,weather,profiles "
                                                        "button:nextEvent,timer,trayIcons,stopwatch button:pomodoro,alarms"));
        // Adicionados do zero, um a um, ficam no fim, na ordem em que entram.
        cena.opcoes.setValue(QStringLiteral("controls"), QStringLiteral("none"));
        for (const QString &chave : todos.split(QLatin1Char(',')))
            cena.central->addControl(chave);
        QCOMPARE(cena.guardado(), todos);
        QCOMPARE(cena.central->addable().contains(QStringLiteral("alarms")), false);
    }

    // Cada quadrado abre o item ou a aba certa, mesmo com o item fora da pílula (mod:
    // OpenFromControlCenter, 73781-73806, OpenTimerTab, 73809, e 89751-89806).
    void osQuadradosNovosAbremOItemOuAAbaCerta()
    {
        Cena cena;
        cena.opcoes.setValue(QStringLiteral("controls"), QStringLiteral("weather,profiles,timer,stopwatch,pomodoro,alarms,"
                                                                        "trayIcons,nextEvent,microphone"));
        auto abre = [&](const char *chave) {
            cena.modelo.closePanel();
            cena.modelo.clickItem(QStringLiteral("controlCenter"), 70);
            cena.central->launch(QLatin1String(chave));
        };
        // O clima: o painel dele, também com o clima desligado (é nele que se escolhe a cidade).
        QVERIFY(!cena.modelo.weather()->wanted());
        QSignalSpy busca(cena.modelo.weather(), &WeatherModel::fetchRequested);
        cena.modelo.setItemMiddles({{"weather", 70.0}}); // só o clima está na pílula
        abre("weather");
        QCOMPARE(busca.size(), 1); // mod 73771: o clima velho (aqui nenhum) é medido de novo
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("weather"));
        QCOMPARE(cena.modelo.panelAnchor(), 70.0);
        abre("profiles");
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("profiles"));
        QCOMPARE(cena.modelo.panelAnchor(), IslandModel::kMiddleAnchor); // fora da pílula: do meio dela
        // O timer, o cronômetro, o Pomodoro e os alarmes: o painel do timer, cada um na sua aba.
        const QList<QPair<const char *, int>> abas{{"timer", 0}, {"stopwatch", 1}, {"pomodoro", 2}, {"alarms", 3}};
        for (const auto &[chave, aba] : abas) {
            abre(chave);
            QCOMPARE(cena.modelo.openPanel(), QStringLiteral("timer"));
            QCOMPARE(cena.modelo.timer()->tab(), aba);
        }
        // Com o painel aberto, só troca de aba (OpenTimerTab).
        cena.central->launch(QStringLiteral("timer"));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("timer"));
        QCOMPARE(cena.modelo.timer()->tab(), 0);
        // Os ícones dos outros apps: a lista, seja qual for o estilo da bandeja.
        abre("trayIcons");
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("trayList"));
        // Sem nada por vir, o calendário (mod 73794).
        abre("nextEvent");
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("calendar"));
        QCOMPARE(cena.atalhos.launched, QStringList());
    }

    // O teclado virtual é um atalho do lançador, e a ação dele na pílula deixa de ser "Ainda não".
    void oTecladoVirtualPedeAoLancador()
    {
        Cena cena;
        QCOMPARE(cena.central->reasonOf(QStringLiteral("onScreenKeyboard")), int(ControlCenterModel::Usable));
        cena.central->launch(QStringLiteral("onScreenKeyboard"));
        QCOMPARE(cena.atalhos.launched, QStringList{QStringLiteral("onScreenKeyboard")});
        cena.opcoes.setValue(QStringLiteral("pillOnScreenKeyboard"), 1);
        QVERIFY(cena.modelo.items().contains(QStringLiteral("action:onScreenKeyboard")));
        cena.modelo.clickItem(QStringLiteral("action:onScreenKeyboard"), 10);
        QCOMPARE(cena.atalhos.launched.size(), 2);
        // Sem o teclado no sistema, esmaece com o motivo, e não vai à pílula.
        Cena sem;
        sem.atalhos.missing = {QStringLiteral("onScreenKeyboard")};
        bindLauncher(sem.atalhos, sem.modelo);
        QCOMPARE(sem.central->reasonOf(QStringLiteral("onScreenKeyboard")), int(ControlCenterModel::NotInstalled));
    }

    // O microfone da Central silencia e liga a entrada, e a Central fica aberta (mod 88446).
    void oQuadradoDoMicrofoneAlternaOMudo()
    {
        Cena cena;
        FakeSoundSource som;
        bindSoundSource(som, cena.modelo);
        cena.modelo.clickItem(QStringLiteral("controlCenter"), 70);
        const int antes = som.writes.size();
        cena.central->launch(QStringLiteral("microphone"));
        QCOMPARE(som.writes.size(), antes + 1);
        QVERIFY(som.writes.last().contains(QStringLiteral("microfone")));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("control"));
    }

    // Os itens da pílula que abrem algo, como botões da Central: abrem o painel do item, no
    // lugar da Central, mesmo com o item fora da pílula (mod: OpenFromControlCenter, 73781).
    void osBotoesDosItensAbremOPainelDoItem()
    {
        Cena cena;
        cena.opcoes.setValue(QStringLiteral("controls"), QStringLiteral("notifications,calendar,media"));
        QCOMPARE(fileiras(cena.central), QStringLiteral("button:notifications,calendar,media"));
        cena.opcoes.setValue(QStringLiteral("islandBell"), 0);
        cena.modelo.setItemMiddles({{"bell", 70.0}});
        cena.modelo.clickItem(QStringLiteral("controlCenter"), 40);
        cena.central->launch(QStringLiteral("notifications"));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("notifications"));
        QCOMPARE(cena.modelo.panelAnchor(), 70.0);
        cena.central->launch(QStringLiteral("calendar"));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("calendar"));
        QCOMPARE(cena.atalhos.launched, QStringList());
    }

    // Os botões de anotações, de tarefas e de atalhos abrem os painéis deles no lugar da Central,
    // mesmo com os botões fora da pílula (mod: kControls 40498-40503, OpenListPanel 89761-89772).
    void osBotoesDeAnotacoesETarefasAbremOsPaineis()
    {
        Cena cena;
        cena.opcoes.setValue(QStringLiteral("controls"), QStringLiteral("notes,tasks,shortcuts"));
        QCOMPARE(fileiras(cena.central), QStringLiteral("button:notes,tasks,shortcuts"));
        cena.opcoes.setValue(QStringLiteral("islandNotes"), 0);
        cena.opcoes.setValue(QStringLiteral("islandTasks"), 0);
        cena.modelo.setItemMiddles({{"notes", 70.0}});
        cena.modelo.clickItem(QStringLiteral("controlCenter"), 40);
        cena.central->launch(QStringLiteral("notes"));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("notes"));
        QCOMPARE(cena.modelo.panelAnchor(), 70.0);
        cena.modelo.clickItem(QStringLiteral("controlCenter"), 70);
        cena.central->launch(QStringLiteral("tasks"));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("tasks"));
        cena.modelo.clickItem(QStringLiteral("controlCenter"), 70);
        cena.central->launch(QStringLiteral("shortcuts"));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("shortcuts"));
        QCOMPARE(cena.atalhos.launched, QStringList());
    }

    // A lista aberta pela Central com o sino desligado não fecha quando chega uma notificação.
    void aListaAbertaPelaCentralFicaQuandoChegaOutra()
    {
        Cena cena;
        FakeNotificationSource fonte;
        bindNotificationSource(fonte, cena.modelo);
        cena.opcoes.setValue(QStringLiteral("islandBell"), 0);
        cena.opcoes.setValue(QStringLiteral("islandApps"), 1);
        cena.modelo.clickItem(QStringLiteral("controlCenter"), 70);
        cena.central->launch(QStringLiteral("notifications"));
        fonte.send(FakeNotificationSource::notification(1, QStringLiteral("kmail")));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("notifications"));
    }

    // Sem nada tocando, o botão do que está tocando não abre nada; com algo tocando, abre
    // mesmo com o item fora da pílula.
    void oBotaoDaMidiaAbreComAlgoTocando()
    {
        Cena cena;
        FakeMediaSource midia;
        bindMediaSource(midia, cena.modelo);
        cena.opcoes.setValue(QStringLiteral("islandMedia"), 0);
        cena.modelo.clickItem(QStringLiteral("controlCenter"), 70);
        cena.central->launch(QStringLiteral("media"));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("control"));
        midia.set({FakeMediaSource::player(QStringLiteral("um"), MediaPlayer::Playing)});
        cena.central->launch(QStringLiteral("media"));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("media"));
    }

    // Cada botão da Central com a sua opção (pill*) fica na pílula, em seu próprio lugar na
    // ordem (mod: kPillActions, 42185); o clique liga e desliga, abre o atalho ou a página do
    // controle sozinha (mod: RunPillAction, 111471).
    void osBotoesDaCentralFicamNaPilula()
    {
        Cena cena;
        QVERIFY(!cena.modelo.items().contains(QStringLiteral("action:lock")));
        cena.opcoes.setValue(QStringLiteral("pillLock"), 1);
        cena.opcoes.setValue(QStringLiteral("pillNightLight"), 1);
        QStringList itens = cena.modelo.items();
        QVERIFY(itens.contains(QStringLiteral("action:lock")));
        QVERIFY(itens.indexOf(QStringLiteral("action:nightLight")) < itens.indexOf(QStringLiteral("action:lock")));
        // Em seu próprio lugar: levado para o começo, os outros ficam.
        cena.modelo.moveItem(QStringLiteral("action:lock"), -1, QString());
        itens = cena.modelo.items();
        QCOMPARE(itens.first(), QStringLiteral("action:lock"));
        QVERIFY(itens.contains(QStringLiteral("action:nightLight")));
        cena.opcoes.setValue(QStringLiteral("pillLock"), 0);
        QVERIFY(!cena.modelo.items().contains(QStringLiteral("action:lock")));
    }

    void oCliqueNaPilulaFazOQueOBotaoFaz()
    {
        Cena cena;
        cena.modelo.clickItem(QStringLiteral("action:nightLight"), 10);
        QCOMPARE(cena.luz.writes, QStringList{QStringLiteral("ligar")});
        cena.modelo.clickItem(QStringLiteral("action:lock"), 10);
        QCOMPARE(cena.atalhos.launched, QStringList{QStringLiteral("lock")});
        cena.modelo.clickItem(QStringLiteral("action:airplane"), 10);
        QVERIFY(cena.rede.writes.contains(QStringLiteral("wi-fi 0")));
        QCOMPARE(cena.modelo.openPanel(), QString());
    }

    // O Wi-Fi e o Bluetooth abrem a sua página sozinha; o segundo clique fecha; a seta volta
    // para a Central inteira no mesmo lugar. A opção desligada leva o painel junto.
    void oWifiEOBluetoothAbremASuaPagina()
    {
        Cena cena;
        cena.opcoes.setValue(QStringLiteral("pillNetwork"), 1);
        cena.opcoes.setValue(QStringLiteral("pillBluetooth"), 1);
        cena.modelo.clickItem(QStringLiteral("action:network"), 40);
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("wifi"));
        cena.modelo.clickItem(QStringLiteral("action:network"), 40);
        QCOMPARE(cena.modelo.openPanel(), QString());
        cena.modelo.clickItem(QStringLiteral("action:bluetooth"), 60);
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("bluetooth"));
        cena.modelo.showWholeControlCenter();
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("control"));
        QCOMPARE(cena.modelo.panelAnchor(), 60.0);
        cena.modelo.clickItem(QStringLiteral("action:network"), 40);
        cena.opcoes.setValue(QStringLiteral("pillNetwork"), 0);
        QCOMPARE(cena.modelo.openPanel(), QString());
    }

    // Sem um controle que funcione, o botão não vai à pílula e a opção esmaece com o motivo
    // (decisão 0002).
    void semOControleOBotaoNaoVaiAPilula()
    {
        Cena cena;
        OptionsCatalog catalogo(&cena.opcoes);
        bindControlOptions(cena.modelo, catalogo);
        for (const char *chave : {"pillHotspot", "pillCalculator", "pillOnScreenKeyboard"})
            cena.opcoes.setValue(QLatin1String(chave), 1);
        QVERIFY(!cena.modelo.items().contains(QStringLiteral("action:hotspot")));
        QVERIFY(!cena.modelo.items().contains(QStringLiteral("action:calculator")));
        auto motivo = [&catalogo](const char *id) {
            const QVariantMap estado = catalogo.state(QLatin1String(id));
            return estado.value(QStringLiteral("dimmed")).toBool() ? estado.value(QStringLiteral("reason")).toString() : QString();
        };
        QCOMPARE(motivo("pref:ActionHotspot"), QStringLiteral("Ainda não disponível"));
        QCOMPARE(motivo("pref:ActionCalculator"), QStringLiteral("Não instalado"));
        // Issue 126: o teclado virtual é um quadrado da Central e o lançador o tem: não é mais "Ainda não".
        QCOMPARE(motivo("pref:ActionOnScreenKeyboard"), QString());
        QCOMPARE(motivo("pref:ActionLock"), QString());
    }
};

ILHA_TEST_MAIN(TesteCentralEditar)
#include "teste_central_editar.moc"
