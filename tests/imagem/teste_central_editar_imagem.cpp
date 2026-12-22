// O modo "Editar" da Central desenhado fora da tela, contra as fontes simuladas: o "-", as
// fichas para adicionar, o arraste que reordena, "Concluído"; os botões da Central na pílula,
// com a página do Wi-Fi sozinha; e os itens da pílula como botões da Central (mod:
// ControlPanel, 78646, 89348 e 89826-89881).
#include "aplicativo/network_binding.h"
#include "aplicativo/options_binding.h"
#include "aplicativo/system_binding.h"
#include "apoio/fake_network_source.h"
#include "apoio/fake_sound_source.h"
#include "aplicativo/sound_binding.h"
#include "apoio/fake_system_sources.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QQuickItem>
#include <QQuickView>
#include <QTemporaryDir>

struct Cena {
    QTemporaryDir pasta;
    SettingsStore opcoes{pasta.filePath(QStringLiteral("ilharc")), padroesDoMod()};
    FakeNetworkSource rede;
    FakeBluetoothSource bluetooth;
    FakeSwitchSource luz;
    FakeSwitchSource naoIncomodar;
    FakeLauncher atalhos;
    IslandModel modelo;
    QQuickView ilha;
    QQuickView painel;

    static constexpr int kLargura = 700, kAltura = 900;

    explicit Cena(const QString &controles = QStringLiteral("network,bluetooth,dnd,nightLight"))
    {
        bindOptions(opcoes, modelo);
        opcoes.setValue(QStringLiteral("controls"), controles);
        bindNetworkSource(rede, modelo);
        bindBluetoothSource(bluetooth, modelo);
        bindNightLightSource(luz, modelo);
        bindDoNotDisturbSource(naoIncomodar, modelo);
        bindLauncher(atalhos, modelo);
        modelo.setLocale(QLocale(QLocale::Portuguese, QLocale::Brazil));
        modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 1, 50)));
        loadIslandSurface(ilha, &modelo, QSize(kLargura, kAltura));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(kLargura, kAltura);
        loadPanelSurface(painel, &modelo, ilha.rootObject());
    }

    static QQuickItem *procura(QQuickItem *em, const QString &nome)
    {
        if (em->objectName() == nome && em->isVisible())
            return em;
        for (QQuickItem *filho : em->childItems())
            if (QQuickItem *achado = procura(filho, nome))
                return achado;
        return nullptr;
    }
    QQuickItem *naIlha(const QString &nome) const { return procura(ilha.contentItem(), nome); }
    QQuickItem *noPainel(const QString &nome) const { return procura(painel.contentItem(), nome); }
    QQuickItem *em(const QString &dentro, const QString &nome) const { return procura(noPainel(dentro), nome); }
    static QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }

    void anda() { QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, 5)); }
    void abrePor(QQuickItem *item)
    {
        (void)ilha.grabWindow();
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio(item));
        (void)QTest::qWaitForWindowExposed(&painel);
        anda();
        (void)painel.grabWindow();
    }
    void abre() { abrePor(naIlha(QStringLiteral("centralDeControle"))); }
    void clica(QQuickItem *i)
    {
        (void)painel.grabWindow();
        QTest::mouseClick(&painel, Qt::LeftButton, {}, meio(i));
        anda();
        (void)painel.grabWindow();
    }
    void clica(const QString &nome) { clica(noPainel(nome)); }
    // Aperta no meio de um controle, anda até o meio de outro aos poucos e solta.
    void arrasta(const QString &de, const QString &ate)
    {
        (void)painel.grabWindow();
        const QPoint inicio = meio(noPainel(de));
        const QPoint fim = meio(noPainel(ate));
        QTest::mousePress(&painel, Qt::LeftButton, {}, inicio);
        for (int passo = 1; passo <= 10; ++passo) {
            QTest::mouseMove(&painel, inicio + (fim - inicio) * passo / 10);
            (void)painel.grabWindow();
        }
        QTest::mouseRelease(&painel, Qt::LeftButton, {}, fim);
        anda();
        (void)painel.grabWindow();
    }
    QString guardado() const { return opcoes.value(QStringLiteral("controls")).toString(); }
    void salva(const char *nome)
    {
        if (qEnvironmentVariableIsSet("ILHA_SALVAR_IMAGEM"))
            painel.grabWindow().save(qEnvironmentVariable("ILHA_SALVAR_IMAGEM") + QLatin1Char('.') + QLatin1String(nome)
                                     + QStringLiteral(".png"));
    }
};

class TesteCentralEditarImagem : public QObject {
    Q_OBJECT
private slots:
    // "Editar" põe um "-" em cada controle e lista os que faltam; o "-" tira, a ficha
    // adiciona no fim, e "Concluído" volta à Central de sempre.
    void editarTiraEAdiciona()
    {
        Cena cena;
        cena.abre();
        QVERIFY(!cena.em(QStringLiteral("controle:dnd"), QStringLiteral("remover")));
        QVERIFY(!cena.noPainel(QStringLiteral("adicionar:airplane")));
        cena.clica(QStringLiteral("editar"));
        cena.salva("central-editar");
        QVERIFY(cena.em(QStringLiteral("controle:dnd"), QStringLiteral("remover")));
        QVERIFY(!cena.noPainel(QStringLiteral("engrenagem")));
        QVERIFY(!cena.noPainel(QStringLiteral("adicionar:dnd")));
        cena.clica(cena.em(QStringLiteral("controle:dnd"), QStringLiteral("remover")));
        QCOMPARE(cena.guardado(), QStringLiteral("network,bluetooth,nightLight"));
        QVERIFY(!cena.noPainel(QStringLiteral("controle:dnd")));
        QVERIFY(cena.noPainel(QStringLiteral("adicionar:dnd")));
        cena.clica(QStringLiteral("adicionar:lock"));
        QCOMPARE(cena.guardado(), QStringLiteral("network,bluetooth,nightLight,lock"));
        QVERIFY(cena.noPainel(QStringLiteral("quadrado:lock")));
        cena.clica(QStringLiteral("concluido"));
        QVERIFY(!cena.em(QStringLiteral("controle:lock"), QStringLiteral("remover")));
        QVERIFY(!cena.noPainel(QStringLiteral("adicionar:dnd")));
        QVERIFY(cena.noPainel(QStringLiteral("editar")));
        QVERIFY(cena.noPainel(QStringLiteral("engrenagem")));
    }

    // Editando, os controles não respondem: o clique no ícone não liga nada.
    void editandoOsControlesNaoRespondem()
    {
        Cena cena;
        cena.abre();
        cena.clica(QStringLiteral("editar"));
        cena.clica(cena.em(QStringLiteral("blocoNaoIncomodar"), QStringLiteral("icone")));
        QCOMPARE(cena.naoIncomodar.writes, QStringList());
        QCOMPARE(cena.guardado(), QStringLiteral("network,bluetooth,dnd,nightLight"));
    }

    // Arrastado sobre outro, toma o lugar dele, e a ordem fica gravada.
    void arrastarReordena()
    {
        Cena cena;
        cena.abre();
        cena.clica(QStringLiteral("editar"));
        cena.arrasta(QStringLiteral("controle:nightLight"), QStringLiteral("controle:network"));
        QCOMPARE(cena.guardado(), QStringLiteral("nightLight,network,bluetooth,dnd"));
        // Solto, volta ao seu lugar na fileira.
        QQuickItem *luz = cena.noPainel(QStringLiteral("controle:nightLight"));
        QQuickItem *rede = cena.noPainel(QStringLiteral("controle:network"));
        QVERIFY(Cena::meio(luz).x() < Cena::meio(rede).x());
        QCOMPARE(Cena::meio(luz).y(), Cena::meio(rede).y());
    }

    // Uma seção sem fonte (sem bateria) some da Central, mas editando aparece pelo nome e sai.
    void editandoASecaoSemFonteAparecePeloNome()
    {
        Cena cena(QStringLiteral("network,battery"));
        cena.abre();
        QVERIFY(!cena.noPainel(QStringLiteral("controle:battery")));
        cena.clica(QStringLiteral("editar"));
        QVERIFY(cena.em(QStringLiteral("controle:battery"), QStringLiteral("secaoSemFonte")));
        cena.clica(cena.em(QStringLiteral("controle:battery"), QStringLiteral("remover")));
        QCOMPARE(cena.guardado(), QStringLiteral("network"));
    }

    // Fechada e aberta de novo, a Central não está mais no modo "Editar".
    void abrirDeNovoSaiDoModoEditar()
    {
        Cena cena;
        cena.abre();
        cena.clica(QStringLiteral("editar"));
        cena.modelo.closePanel();
        cena.anda();
        cena.abre();
        QVERIFY(cena.noPainel(QStringLiteral("editar")));
        QVERIFY(!cena.em(QStringLiteral("controle:dnd"), QStringLiteral("remover")));
    }

    // O botão do Wi-Fi na pílula abre a página do Wi-Fi sozinha; a seta volta para a Central.
    void oBotaoDoWifiNaPilulaAbreASuaPagina()
    {
        Cena cena;
        cena.opcoes.setValue(QStringLiteral("pillNetwork"), 1);
        cena.opcoes.setValue(QStringLiteral("pillLock"), 1);
        (void)cena.ilha.grabWindow();
        QQuickItem *botao = cena.naIlha(QStringLiteral("acao:network"));
        QVERIFY(botao);
        QVERIFY(cena.naIlha(QStringLiteral("acao:lock")));
        cena.abrePor(botao);
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("wifi"));
        QVERIFY(cena.noPainel(QStringLiteral("paginaDeWifi")));
        cena.clica(cena.em(QStringLiteral("paginaDeWifi"), QStringLiteral("volta")));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("control"));
        cena.anda();
        (void)cena.painel.grabWindow();
        QVERIFY(cena.noPainel(QStringLiteral("paginaInicial")));
        // O cadeado na pílula bloqueia, sem abrir painel.
        cena.modelo.closePanel();
        cena.abrePor(cena.naIlha(QStringLiteral("acao:lock")));
        QCOMPARE(cena.atalhos.launched, QStringList{QStringLiteral("lock")});
        QCOMPARE(cena.modelo.openPanel(), QString());
    }

    // O calendário como botão da Central abre o calendário.
    void oBotaoDoCalendarioAbreOCalendario()
    {
        Cena cena(QStringLiteral("calendar,notifications"));
        cena.abre();
        QVERIFY(cena.noPainel(QStringLiteral("quadrado:notifications")));
        cena.clica(QStringLiteral("quadrado:calendar"));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("calendar"));
    }

    // Os dez quadrados novos aparecem na Central, cada um com o seu nome, e abrem o painel certo.
    void osQuadradosNovosAbremOPainelCerto()
    {
        Cena cena(QStringLiteral("onScreenKeyboard,microphone,weather,profiles,nextEvent,timer,trayIcons,stopwatch,pomodoro,alarms"));
        cena.abre();
        for (const char *chave : {"onScreenKeyboard", "microphone", "weather", "profiles", "nextEvent", "timer", "trayIcons",
                                  "stopwatch", "pomodoro", "alarms"})
            QVERIFY2(cena.noPainel(QLatin1String("quadrado:") + QLatin1String(chave)), chave);
        QCOMPARE(cena.noPainel(QStringLiteral("quadrado:weather"))->property("titulo").toString(), QStringLiteral("Clima"));
        QCOMPARE(cena.noPainel(QStringLiteral("quadrado:alarms"))->property("icone").toString(), QStringLiteral("clock"));
        cena.clica(QStringLiteral("quadrado:onScreenKeyboard"));
        QCOMPARE(cena.atalhos.launched, QStringList{QStringLiteral("onScreenKeyboard")});
        cena.clica(QStringLiteral("quadrado:alarms"));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("timer"));
        QCOMPARE(cena.modelo.timer()->tab(), 3);
        cena.abre();
        cena.clica(QStringLiteral("quadrado:weather"));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("weather"));
    }

    // O microfone: sem um, esmaecido com o motivo; com um, aceso, e o clique silencia (o ícone troca).
    void oQuadradoDoMicrofoneSegueOEstadoDaEntrada()
    {
        Cena cena(QStringLiteral("microphone"));
        cena.abre();
        QQuickItem *quadrado = cena.noPainel(QStringLiteral("quadrado:microphone"));
        QVERIFY(quadrado);
        QCOMPARE(quadrado->property("esmaecido").toBool(), true);
        QCOMPARE(quadrado->property("motivo").toString(), QStringLiteral("Nenhum microfone"));
        FakeSoundSource som;
        bindSoundSource(som, cena.modelo);
        cena.anda();
        QCOMPARE(quadrado->property("esmaecido").toBool(), false);
        QCOMPARE(quadrado->property("ativo").toBool(), true);
        QCOMPARE(quadrado->property("icone").toString(), QStringLiteral("microphone"));
        cena.clica(QStringLiteral("quadrado:microphone"));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("control"));
        quadrado = cena.noPainel(QStringLiteral("quadrado:microphone"));
        QCOMPARE(quadrado->property("ativo").toBool(), false);
        QCOMPARE(quadrado->property("icone").toString(), QStringLiteral("microphone-off"));
    }
};

ILHA_TEST_MAIN(TesteCentralEditarImagem)
#include "teste_central_editar_imagem.moc"
