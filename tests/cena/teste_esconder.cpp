// O resto da aba Esconder, visto na cena: a seta de minimizar, a zona da largura da pílula, só o
// relógio ao esconder e o atalho de deixar os cliques passarem (issue 54).
#include "aplicativo/options_binding.h"
#include "aplicativo/shortcut_binding.h"
#include "aplicativo/window_state_binding.h"
#include "apoio/fake_shortcuts.h"
#include "apoio/fake_window_state.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "modelo/island_model.h"

#include <QSignalSpy>
#include <QTemporaryDir>

namespace {
const QRect kTela(0, 0, 1920, 1080);
const QRect kPilula(860, 6, 200, 30);
const WindowInfo kSobreAIlha{QRect(700, 0, 500, 300), false, false};
const WindowInfo kPequenaLonge{QRect(100, 400, 600, 400), false, false};
// Ctrl+Alt+K, na codificação do mod: modificadores no segundo byte (2 Ctrl, 4 Alt).
constexpr int kCtrlAltK = (2 | 4) << 8 | 'K';
}

class TesteEsconder : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    std::unique_ptr<SettingsStore> m_opcoes;
    std::unique_ptr<IslandModel> m_modelo;
    std::unique_ptr<FakeWindowState> m_janelas;
    std::unique_ptr<WindowStateBinding> m_ligacao;
    std::unique_ptr<FakeShortcuts> m_atalhos;

    void opcao(const char *chave, int valor) { m_opcoes->setValue(QLatin1String(chave), valor); }
    IslandModel &ilha() { return *m_modelo; }
    // Some sozinha: esconder ligado e a espera de 8 décimos passada.
    void escondeSozinha()
    {
        opcao("islandAutoHide", 1);
        ilha().advanceTime(0.8);
        QVERIFY(ilha().minimized());
    }

    // Um timer de um minuto correndo, com o item dele (islandTimer).
    void comUmTimerCorrendo()
    {
        opcao("islandTimer", 1);
        ilha().timer()->setPreset(1);
        ilha().timer()->primary(TimerModel::Timer);
    }

private slots:
    void init()
    {
        static int n = 0;
        m_opcoes = std::make_unique<SettingsStore>(m_pasta.filePath(QString::number(n++)), padroesDoMod());
        m_modelo = std::make_unique<IslandModel>();
        bindOptions(*m_opcoes, *m_modelo);
        m_janelas = std::make_unique<FakeWindowState>();
        m_ligacao = std::make_unique<WindowStateBinding>(*m_janelas, *m_modelo);
        m_ligacao->setIslandPlace(kTela, kPilula);
        m_atalhos = std::make_unique<FakeShortcuts>();
        bindShortcut(*m_opcoes, *m_atalhos, *m_modelo);
    }

    // --- A seta de minimizar (islandMinimizeButton) ---------------------------------------

    void aSetaNoFimDaPilulaVemLigadaEDesligadaSome()
    {
        QCOMPARE(m_opcoes->value(QStringLiteral("islandMinimizeButton")), QVariant(1));
        QVERIFY(ilha().hasArrow());
        QSignalSpy mudou(&ilha(), &IslandPart::notchChanged);
        opcao("islandMinimizeButton", 0);
        QVERIFY(!ilha().hasArrow());
        QVERIFY(mudou.count() > 0);
        opcao("islandPillNotches", 3);
        for (const IslandPart *entalhe : ilha().notches())
            QVERIFY(!entalhe->hasArrow());
    }

    void semASetaElaNaoMantemAIlhaAberta()
    {
        opcao("islandAutoHide", 1);
        opcao("islandArrowPins", 1);
        QVERIFY(ilha().arrowKeepsOpen());
        ilha().clickArrow();
        QVERIFY(ilha().keptOpen());
        // Sem a seta para desfazer, nada a mantém aberta (mod: ArrowPinsOn).
        opcao("islandMinimizeButton", 0);
        QVERIFY(!ilha().arrowKeepsOpen());
        ilha().advanceTime(0.8);
        QVERIFY(ilha().minimized());
    }

    // --- A zona da borda da largura da pílula (islandZoneAsPill) --------------------------

    void aZonaDaLarguraDaPilulaEUmaOpcaoDesligada()
    {
        QVERIFY(!ilha().zoneAsPill());
        QSignalSpy mudou(&ilha(), &IslandModel::activationWidthChanged);
        opcao("islandZoneAsPill", 1);
        QVERIFY(ilha().zoneAsPill());
        QCOMPARE(mudou.count(), 1);
    }

    // --- Só o relógio ao esconder (islandHideClock) ---------------------------------------

    void escondidaSozinhaComAOpcaoALinhaViraAPilulaPequenaComAHora()
    {
        ilha().setNow(QDateTime(QDate(2026, 3, 5), QTime(9, 41, 30)));
        opcao("clockSeconds", 1);
        opcao("islandHideClock", 1);
        QVERIFY(!ilha().hiddenClock());
        QSignalSpy mudou(&ilha(), &IslandModel::hiddenClockChanged);
        escondeSozinha();
        QVERIFY(ilha().hiddenClock());
        QCOMPARE(mudou.count(), 1);
        // A hora sem segundos, como no mod (linha 103744).
        QVERIFY(ilha().hiddenClockText().contains(QLatin1String("41")));
        QVERIFY(!ilha().hiddenClockText().contains(QLatin1String("30")));
        // O mouse a traz de volta, como a linha.
        ilha().setPointerOnLine(true);
        QVERIFY(!ilha().minimized());
        QVERIFY(!ilha().hiddenClock());
    }

    void semAOpcaoOuMinimizadaPeloUsuarioFicaALinha()
    {
        escondeSozinha();
        QVERIFY(!ilha().hiddenClock());
        ilha().setPointerOnLine(true);
        ilha().setPointerOnLine(false);
        opcao("islandHideClock", 1);
        ilha().clickArrow(); // o minimizar do usuário mostra a linha
        QVERIFY(ilha().minimized());
        QVERIFY(!ilha().hiddenClock());
    }

    void comUmaJanelaEmbaixoFicaALinhaEElaVoltaQuandoAJanelaSai()
    {
        opcao("islandHideClock", 1);
        escondeSozinha();
        QVERIFY(ilha().hiddenClock());
        m_janelas->set({kSobreAIlha});
        QVERIFY(!ilha().hiddenClock());
        m_janelas->set({kPequenaLonge});
        QVERIFY(ilha().hiddenClock());
    }

    // Mod, HiddenClockCovered (103515): olha a janela sobre a pílula pequena, não sobre a aberta.
    void soUmaJanelaSobreAPilulaPequenaTiraAHora()
    {
        m_ligacao->setIslandPlace(kTela, kPilula, true, {}, QRect(900, 6, 120, 30));
        opcao("islandHideClock", 1);
        escondeSozinha();
        QVERIFY(ilha().hiddenClock());
        // Sobre a ponta da pílula aberta, longe da pequena: a hora fica.
        m_janelas->set({WindowInfo{QRect(860, 0, 20, 300), false, false}});
        QVERIFY(ilha().hiddenClock());
        // Sobre a pequena: a linha.
        m_janelas->set({WindowInfo{QRect(950, 0, 20, 300), false, false}});
        QVERIFY(!ilha().hiddenClock());
        m_janelas->set({kPequenaLonge});
        QVERIFY(ilha().hiddenClock());
    }

    void emPeFicaALinha()
    {
        opcao("islandHideClock", 1);
        opcao("placeX", 1000);
        opcao("placeY", 500);
        QVERIFY(ilha().upright());
        escondeSozinha();
        QVERIFY(!ilha().hiddenClock());
    }

    void aBarraEscondidaPeloAtalhoFicaComAPilulaPequenaEOMouseATrazDeVolta()
    {
        opcao("islandBar", 1);
        opcao("islandHideClock", 1);
        ilha().toggleMinimized();
        QVERIFY(ilha().hiddenClock());
        QVERIFY(!ilha().away()); // não some por inteiro
        QCOMPARE(ilha().surfaces().at(1).exclusiveZone, 0);
        ilha().setPointerOnLine(true);
        QVERIFY(!ilha().hiddenClock());
        QCOMPARE(ilha().surfaces().at(1).exclusiveZone, 28);
    }

    // Mod, HiddenTimeWanted (103223) e HiddenClockRect (103468): a Barra em pé escondida pelo
    // atalho também fica com a pílula pequena, larga como ela, no meio da lateral.
    void aBarraEmPeEscondidaPeloAtalhoFicaComAPilulaPequena()
    {
        opcao("islandBar", 1);
        opcao("islandBarSide", 2);
        opcao("islandHideClock", 1);
        ilha().toggleMinimized();
        QVERIFY(ilha().hiddenClock());
        QVERIFY(!ilha().away());
        QCOMPARE(ilha().surfaces().at(1).exclusiveZone, 0);
    }

    void aBarraEscondidaComUmaJanelaEmbaixoSomePorInteiro()
    {
        opcao("islandBar", 1);
        opcao("islandHideClock", 1);
        ilha().toggleMinimized();
        QSignalSpy afastou(&ilha(), &IslandModel::awayChanged);
        m_janelas->set({kSobreAIlha});
        QVERIFY(ilha().away());
        QCOMPARE(afastou.count(), 1);
    }

    void aBarraComAOpcaoDeAbrirComCliqueSoVoltaComOClique()
    {
        opcao("islandBar", 1);
        opcao("islandHideClock", 1);
        opcao("islandLineClick", 1);
        ilha().toggleMinimized();
        ilha().setPointerOnLine(true);
        QVERIFY(ilha().hiddenClock());
        ilha().clickLine();
        QVERIFY(!ilha().hiddenClock());
        QVERIFY(!ilha().away());
    }

    void coladaNaBordaEUmaOpcaoDesligada()
    {
        QVERIFY(!ilha().hideClockEdge());
        opcao("islandHideClockEdge", 1);
        QVERIFY(ilha().hideClockEdge());
    }

    // --- O atalho de deixar os cliques passarem (islandClickThroughKey, islandShortcut1) --

    void semAOpcaoOuSemTeclasNenhumAtalhoERegistrado()
    {
        QVERIFY(m_atalhos->clickThroughKeys.isEmpty());
        opcao("islandShortcut1", kCtrlAltK);
        QVERIFY(m_atalhos->clickThroughKeys.isEmpty());
        opcao("islandShortcut1", 0);
        opcao("islandClickThroughKey", 1);
        QVERIFY(m_atalhos->clickThroughKeys.isEmpty()); // sem teclas até gravarem algumas
    }

    void asTeclasDoAtalhoPrecisamDeMetaCtrlOuAlt_data()
    {
        QTest::addColumn<int>("gravado");
        QTest::addColumn<QKeySequence>("teclas");
        QTest::newRow("Ctrl+Alt+K") << kCtrlAltK << QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_K);
        QTest::newRow("Meta+Shift+1") << ((1 | 8) << 8 | '1') << QKeySequence(Qt::META | Qt::SHIFT | Qt::Key_1);
        QTest::newRow("só Shift") << (8 << 8 | 'K') << QKeySequence();
        QTest::newRow("sem modificador") << int('K') << QKeySequence();
    }
    void asTeclasDoAtalhoPrecisamDeMetaCtrlOuAlt()
    {
        QFETCH(int, gravado);
        QFETCH(QKeySequence, teclas);
        opcao("islandClickThroughKey", 1);
        opcao("islandShortcut1", gravado);
        QCOMPARE(m_atalhos->clickThroughKeys, teclas);
    }

    void oAtalhoDeixaOsCliquesPassaremEOsTrazDeVolta()
    {
        opcao("islandClickThroughKey", 1);
        opcao("islandShortcut1", kCtrlAltK);
        QSignalSpy mudou(&ilha(), &IslandModel::clickThroughChanged);
        m_atalhos->pressClickThrough();
        QVERIFY(ilha().clickThrough());
        m_atalhos->pressClickThrough();
        QVERIFY(!ilha().clickThrough());
        QCOMPARE(mudou.count(), 2);
    }

    void aoLigarOsPaineisFechamALinhaQueEscondeuSozinhaVoltaEElaNaoEscondeMais()
    {
        opcao("islandClickThroughKey", 1);
        ilha().clickItem(QStringLiteral("clock"), 31.5);
        QVERIFY(!ilha().openPanel().isEmpty());
        ilha().toggleClickThrough();
        QCOMPARE(ilha().openPanel(), QString());
        ilha().toggleClickThrough();
        escondeSozinha();
        ilha().toggleClickThrough();
        QVERIFY(!ilha().minimized());
        // Sem o mouse para trazer a linha de volta, fica à mostra (mod: linha 103176).
        ilha().advanceTime(60);
        QVERIFY(!ilha().minimized());
    }

    void aBarraEscondidaComSoORelogioVoltaAoLigar()
    {
        opcao("islandClickThroughKey", 1);
        opcao("islandBar", 1);
        opcao("islandHideClock", 1);
        ilha().toggleMinimized();
        QVERIFY(ilha().hiddenClock());
        ilha().toggleClickThrough();
        QVERIFY(!ilha().hiddenClock());
    }

    void desligarAOpcaoTiraOAtalhoEDevolveOsCliques()
    {
        opcao("islandClickThroughKey", 1);
        opcao("islandShortcut1", kCtrlAltK);
        m_atalhos->pressClickThrough();
        QVERIFY(ilha().clickThrough());
        opcao("islandClickThroughKey", 0);
        QVERIFY(!ilha().clickThrough());
        QVERIFY(m_atalhos->clickThroughKeys.isEmpty());
        // Sem a opção, o atalho não faz nada.
        ilha().toggleClickThrough();
        QVERIFY(!ilha().clickThrough());
    }

    // --- O timer na linha minimizada (islandTimerLine, issue 63) ---------------------------

    // Mod 103274: escondida sozinha com islandHideClock, a hora e o tempo do timer lado a lado.
    void escondidaSozinhaAHoraEOTimerLadoALado()
    {
        ilha().setNow(QDateTime(QDate(2026, 3, 5), QTime(9, 41, 30)));
        opcao("islandHideClock", 1);
        comUmTimerCorrendo();
        escondeSozinha();
        QVERIFY(ilha().timerLine());
        QCOMPARE(ilha().hiddenPillText(), ilha().hiddenClockText() + QStringLiteral("   1:00"));
    }

    // Mod 103232: minimizada de qualquer jeito, também com uma janela embaixo.
    void comUmaJanelaEmbaixoOTimerContinuaNaLinha()
    {
        comUmTimerCorrendo();
        ilha().toggleMinimized();
        m_janelas->set({kSobreAIlha});
        QVERIFY(ilha().timerLine());
        QVERIFY(ilha().hiddenClock());
        QCOMPARE(ilha().hiddenPillText(), QStringLiteral("1:00"));
    }

    // Mod 103242 e 103216: na Barra escondida com só o relógio, ao lado da hora; uma janela
    // embaixo leva a Barra embora, com o timer.
    void naBarraEscondidaOTimerFicaAoLadoDaHora()
    {
        opcao("islandBar", 1);
        comUmTimerCorrendo();
        ilha().toggleMinimized();
        QVERIFY(!ilha().timerLine()); // sem islandHideClock, a Barra some
        ilha().toggleMinimized();
        opcao("islandHideClock", 1);
        ilha().toggleMinimized();
        QVERIFY(ilha().timerLine());
        QVERIFY(ilha().hiddenPillText().endsWith(QStringLiteral("   1:00")));
        m_janelas->set({kSobreAIlha});
        QVERIFY(ilha().away());
        QVERIFY(!ilha().timerLine());
    }

    // Mod 103235: nem nos entalhes nem em pé.
    void nosEntalhesEEmPeFicaALinha()
    {
        comUmTimerCorrendo();
        opcao("islandPillNotches", 3);
        ilha().toggleMinimized();
        QVERIFY(!ilha().timerLine());
        ilha().toggleMinimized();
        opcao("islandPillNotches", 0);
        opcao("placeX", 1000);
        opcao("placeY", 500);
        QVERIFY(ilha().upright());
        ilha().toggleMinimized();
        QVERIFY(!ilha().timerLine());
    }
};

ILHA_TEST_MAIN(TesteEsconder)
#include "teste_esconder.moc"
