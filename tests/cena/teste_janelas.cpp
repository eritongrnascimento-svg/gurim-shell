// A ilha reage às janelas: vira linha só quando uma atrapalha, afasta-se em tela cheia,
// obedece ao atalho, e a linha apaga depois de um tempo. Janelas simuladas, opções pelo
// armazenamento.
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
// A pílula aberta: 200 × 30, no meio, a 6 px do topo.
const QRect kPilula(860, 6, 200, 30);
const WindowInfo kMaximizada{QRect(0, 0, 1920, 1080), true, false};
const WindowInfo kPequenaLonge{QRect(100, 400, 600, 400), false, false};
const WindowInfo kSobreAIlha{QRect(700, 0, 500, 300), false, false};
const WindowInfo kTelaCheia{QRect(0, 0, 1920, 1080), false, true};
const WindowInfo kMaximizadaEmOutroMonitor{QRect(1920, 0, 1920, 1080), true, false};
}

class TesteJanelas : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    std::unique_ptr<SettingsStore> m_opcoes;
    std::unique_ptr<IslandModel> m_modelo;
    std::unique_ptr<FakeWindowState> m_janelas;
    std::unique_ptr<WindowStateBinding> m_ligacao;

    void opcao(const char *chave, int valor) { m_opcoes->setValue(QLatin1String(chave), valor); }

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
    }

    // --- Vira linha só quando uma janela atrapalha --------------------------------

    void comJanelaMaximizadaAIlhaSoViraLinhaEnquantoHaUmaMaximizada()
    {
        opcao("islandAutoHide", 1);
        opcao("islandHideWhen", 1);
        m_janelas->set({kPequenaLonge});
        m_modelo->advanceTime(60);
        QVERIFY(!m_modelo->minimized());

        m_janelas->set({kPequenaLonge, kMaximizada});
        m_modelo->advanceTime(0.7);
        QVERIFY(!m_modelo->minimized());
        m_modelo->advanceTime(0.1);
        QVERIFY(m_modelo->minimized());

        // A janela saiu: a ilha volta sozinha.
        m_janelas->set({kPequenaLonge});
        m_modelo->advanceTime(0.1);
        QVERIFY(!m_modelo->minimized());
    }

    void janelaSobreAIlhaNaoContaComoMaximizada()
    {
        opcao("islandAutoHide", 1);
        opcao("islandHideWhen", 1);
        m_janelas->set({kSobreAIlha});
        m_modelo->advanceTime(60);
        QVERIFY(!m_modelo->minimized());
    }

    void comJanelaPorCimaAIlhaSoViraLinhaEnquantoUmaJanelaEstaSobreEla()
    {
        opcao("islandAutoHide", 1);
        opcao("islandHideWhen", 2);
        m_janelas->set({kPequenaLonge});
        m_modelo->advanceTime(60);
        QVERIFY(!m_modelo->minimized());

        m_janelas->set({kSobreAIlha});
        m_modelo->advanceTime(0.8);
        QVERIFY(m_modelo->minimized());

        m_janelas->set({});
        m_modelo->advanceTime(0.1);
        QVERIFY(!m_modelo->minimized());
    }

    void umaJanelaMaximizadaTambemEstaSobreAIlha()
    {
        opcao("islandAutoHide", 1);
        opcao("islandHideWhen", 2);
        m_janelas->set({kMaximizada});
        m_modelo->advanceTime(0.8);
        QVERIFY(m_modelo->minimized());
    }

    void janelaEmOutroMonitorNaoAtrapalha()
    {
        opcao("islandAutoHide", 1);
        opcao("islandHideWhen", 1);
        m_janelas->set({kMaximizadaEmOutroMonitor});
        m_modelo->advanceTime(60);
        QVERIFY(!m_modelo->minimized());
    }

    void umPainelNoTopoEmpurraOLugarDaIlhaParaBaixo()
    {
        opcao("islandAutoHide", 1);
        opcao("islandHideWhen", 2);
        m_janelas->setScreens({{kTela, QRect(0, 44, 1920, 1036)}});
        // Entre 50 e 80 de altura: só toca a pílula se ela estiver sob o painel de 44 px.
        m_janelas->set({{QRect(700, 60, 500, 15), false, false}});
        m_modelo->advanceTime(0.8);
        QVERIFY(m_modelo->minimized());
    }

    // A ilha embaixo fica sobre o painel de baixo: no estilo Ilha a superfície é medida na área
    // livre, e a pílula a 6 da borda de baixo dela.
    void naBordaDeBaixoUmPainelEmbaixoEmpurraOLugarDaIlhaParaCima()
    {
        opcao("islandAutoHide", 1);
        opcao("islandHideWhen", 2);
        opcao("placeY", 1000);
        m_janelas->setScreens({{kTela, QRect(0, 0, 1920, 1036)}});
        m_ligacao->setIslandPlace(kTela, QRect(860, 1000, 200, 30));
        // Entre 1005 e 1020: só toca a pílula se ela estiver acima do painel de 44 px.
        m_janelas->set({{QRect(700, 1005, 500, 15), false, false}});
        QCOMPARE(islandArea(*m_janelas, kTela, true), QRect(0, 0, 1920, 1036));
        m_modelo->advanceTime(0.8);
        QVERIFY(m_modelo->minimized());
    }

    // Fixo embaixo com o painel do Plasma embaixo (44 px): a área livre que o KWin informa já
    // desconta a faixa da ilha (42 px); a ilha é medida nela com a faixa de volta, e a pílula
    // fica na faixa, acima do painel (mod: ReservedInsets, TaskbarInsets).
    void noFixoAAreaEALivreDosPaineisComAFaixaDaIlha()
    {
        m_janelas->set({});
        m_janelas->setScreens({{kTela, QRect(0, 0, 1920, 1080 - 44 - 42)}});
        QCOMPARE(islandArea(*m_janelas, kTela, true, QMargins(0, 0, 0, 42)), QRect(0, 0, 1920, 1036));
        // A faixa que o KWin ainda não descontou não passa da borda da tela.
        m_janelas->setScreens({{kTela, QRect(0, 0, 1920, 1080)}});
        QCOMPARE(islandArea(*m_janelas, kTela, true, QMargins(0, 0, 0, 42)), kTela);
    }

    // Na Ilha em cima, o KWin desconta o painel do Plasma e a faixa da Shell. Repondo só a
    // faixa própria, a ilha fica abaixo do painel do Plasma e dentro da reserva dela mesma.
    void naIlhaEmCimaAAreaPreservaOPainelDoPlasma()
    {
        m_janelas->set({});
        m_janelas->setScreens({{kTela, QRect(0, 70, 1920, 966)}}); // Plasma 28 + Ilha 42 + painel inferior 44
        QCOMPARE(islandArea(*m_janelas, kTela, true, QMargins(0, 42, 0, 0)), QRect(0, 28, 1920, 1008));
    }

    // Por cima das zonas o compositor conta as margens da borda da tela: a área livre começa
    // mais para dentro, nos eixos em que a ilha se ancora; centrada, ela fica no meio da tela.
    void porCimaDasZonasAsMargensContamOsPaineis()
    {
        using Edge = SurfaceScene;
        const QRect livre(0, 30, 1920, 1006); // painel de 30 em cima, de 44 embaixo
        QCOMPARE(areaInsets(kTela, livre, Edge::Bottom), QMargins(0, 30, 0, 44));
        QCOMPARE(areaInsets(kTela, livre, Edge::Top | Edge::Left), QMargins(0, 30, 0, 44));
        QCOMPARE(areaInsets(kTela, livre, Edge::Right), QMargins());
        QCOMPARE(areaInsets(kTela, QRect(40, 0, 1880, 1080), Edge::Right), QMargins(40, 0, 0, 0));
    }

    // A Barra passa por cima das zonas: medida na tela inteira, mesmo com painel.
    void naBarraAPilulaEContadaDaTelaInteira()
    {
        opcao("islandAutoHide", 1);
        opcao("islandHideWhen", 2);
        m_janelas->setScreens({{kTela, QRect(0, 44, 1920, 1036)}});
        m_ligacao->setIslandPlace(kTela, kPilula, false);
        m_janelas->set({{QRect(700, 60, 500, 15), false, false}});
        QCOMPARE(islandArea(*m_janelas, kTela, false), kTela);
        m_modelo->advanceTime(0.8);
        QVERIFY(!m_modelo->minimized());
    }

    void semOScriptAAreaEATelaInteira()
    {
        QCOMPARE(islandArea(*m_janelas, kTela, true), kTela);
    }

    // O app em primeiro plano chega ao modelo: com lugar próprio, a ilha vai para ele.
    void oAppEmPrimeiroPlanoLevaAIlhaAoLugarDele()
    {
        m_opcoes->setValue(QStringLiteral("appPlaces"), QStringLiteral("0\t1000\tfirefox\n"));
        m_janelas->setForeground({QStringLiteral("firefox"), QStringLiteral("Firefox"), QRect(0, 0, 800, 600)});
        QVERIFY(m_modelo->atBottom());
        m_janelas->setForeground({});
        QVERIFY(!m_modelo->atBottom());
    }

    // Mod, GroupWanted (101336-101342): o app em foco esconde os grupos que escolheu ("h" ou "a") e, com os
    // ícones escolhidos ("a"), mostra os que não escondeu mesmo desligados para todos. As anotações (grupo 12)
    // valem pelo app em primeiro plano que chega do KWin, e voltam com ele fora.
    void oLugarProprioDoAppLigaEEscondeQualquerGrupo()
    {
        opcao("islandNotes", 1);
        opcao("islandTasks", 0);
        // Os ícones escolhidos sem as anotações (4096 = grupo 12), com as tarefas (grupo 13, desligado para todos).
        m_opcoes->setValue(QStringLiteral("appPlaces"), QStringLiteral("500\t0\ta4096\tfirefox\n500\t0\th0\tkate\n"));
        QVERIFY(m_modelo->items().contains(QStringLiteral("notes")));
        QVERIFY(!m_modelo->items().contains(QStringLiteral("tasks")));
        m_janelas->setForeground({QStringLiteral("firefox"), QStringLiteral("Firefox"), QRect(0, 0, 800, 600)});
        QVERIFY(!m_modelo->items().contains(QStringLiteral("notes")));
        QVERIFY(m_modelo->items().contains(QStringLiteral("tasks")));
        m_modelo->advanceTime(1);
        // "h": só esconde; o que está desligado para todos segue desligado.
        m_janelas->setForeground({QStringLiteral("kate"), QStringLiteral("Kate"), QRect(0, 0, 800, 600)});
        QVERIFY(m_modelo->items().contains(QStringLiteral("notes")));
        QVERIFY(!m_modelo->items().contains(QStringLiteral("tasks")));
        m_janelas->setForeground({});
        QVERIFY(m_modelo->items().contains(QStringLiteral("notes")));
        QVERIFY(!m_modelo->items().contains(QStringLiteral("tasks")));
    }

    void oMouseNaLinhaAbreAIlhaMesmoComAJanelaNoCaminhoEElaVoltaALinhaDepois()
    {
        opcao("islandAutoHide", 1);
        opcao("islandHideWhen", 1);
        m_janelas->set({kMaximizada});
        m_modelo->advanceTime(0.8);
        QVERIFY(m_modelo->minimized());

        m_modelo->setPointerOnLine(true);
        QVERIFY(!m_modelo->minimized());
        m_modelo->advanceTime(5);
        QVERIFY(!m_modelo->minimized());
        m_modelo->setPointerOnLine(false);
        m_modelo->advanceTime(0.8);
        QVERIFY(m_modelo->minimized());
    }

    void aIlhaMinimizadaPelaSetaNaoVoltaSozinhaQuandoAJanelaSai()
    {
        opcao("islandAutoHide", 1);
        opcao("islandHideWhen", 1);
        m_janelas->set({kMaximizada});
        m_modelo->clickArrow();
        QVERIFY(m_modelo->minimized());
        m_janelas->set({});
        m_modelo->advanceTime(5);
        QVERIFY(m_modelo->minimized());
    }

    void nosEstilosFixoEBarraARegraDasJanelasNaoVale()
    {
        opcao("islandAutoHide", 1);
        opcao("islandHideWhen", 1);
        opcao("islandBar", 2);
        m_janelas->set({});
        // Fixo: esconde com o mouse longe, como sem a regra.
        m_modelo->advanceTime(0.8);
        QVERIFY(m_modelo->minimized());
    }

    // --- O script do KWin não responde ---------------------------------------------

    void semOScriptAIlhaEscondeComOMouseLongeEDizOMotivo()
    {
        opcao("islandAutoHide", 1);
        opcao("islandHideWhen", 1);
        QVERIFY(!m_modelo->windowStateAvailable());
        m_modelo->advanceTime(0.8);
        QVERIFY(m_modelo->minimized());
    }

    void semOScriptAsOpcoesQueDependemDeleFicamEsmaecidasComOMotivo_data()
    {
        QTest::addColumn<QString>("id");
        QTest::newRow("quando esconder") << "choice:HideWhen";
        QTest::newRow("barra transparente só na área de trabalho") << "pref:BarClearDesktop";
        QTest::newRow("cores seguindo o app da frente") << "pref:WindowColor";
    }
    void semOScriptAsOpcoesQueDependemDeleFicamEsmaecidasComOMotivo()
    {
        QFETCH(QString, id);
        // Sem outra regra esmaecendo estas opções.
        opcao("islandAutoHide", 1);
        opcao("islandBar", id == QLatin1String("pref:BarClearDesktop") ? 1 : 0);
        opcao("islandBarClear", 1);
        OptionsCatalog catalogo(m_opcoes.get());
        bindWindowStateOptions(*m_modelo, catalogo);
        QVERIFY(catalogo.state(id).value(QStringLiteral("dimmed")).toBool());
        QCOMPARE(catalogo.state(id).value(QStringLiteral("reason")).toString(),
                 QStringLiteral("O script do KWin da Ilha não respondeu"));
        QVERIFY(!catalogo.needs(id).value(QStringLiteral("canChange")).toBool());

        m_janelas->set({});
        QVERIFY(!catalogo.state(id).value(QStringLiteral("dimmed")).toBool());
        m_janelas->lose();
        QVERIFY(catalogo.state(id).value(QStringLiteral("dimmed")).toBool());
    }

    void ficarSobreTelaCheiaNaoDependeDoScript()
    {
        OptionsCatalog catalogo(m_opcoes.get());
        bindWindowStateOptions(*m_modelo, catalogo);
        QVERIFY(!catalogo.state(QStringLiteral("pref:OverFullscreen")).value(QStringLiteral("dimmed")).toBool());
    }

    void quandoOScriptRespondeAsOpcoesDeixamDeFicarEsmaecidas()
    {
        QSignalSpy mudou(m_modelo.get(), &IslandModel::windowStateAvailableChanged);
        m_janelas->set({});
        QVERIFY(m_modelo->windowStateAvailable());
        QCOMPARE(mudou.count(), 1);
        m_janelas->lose();
        QVERIFY(!m_modelo->windowStateAvailable());
    }

    void seOScriptSomeAsJanelasDeixamDeContar()
    {
        m_janelas->set({kTelaCheia});
        QVERIFY(m_modelo->away());
        m_janelas->lose();
        QVERIFY(!m_modelo->away());
    }

    // --- Tela cheia -------------------------------------------------------------------

    void aIlhaSeAfastaEmTelaCheiaEVoltaDepois()
    {
        QSignalSpy mudou(m_modelo.get(), &IslandModel::awayChanged);
        QVERIFY(!m_modelo->away());
        m_janelas->set({kTelaCheia});
        QVERIFY(m_modelo->away());
        m_janelas->set({kPequenaLonge});
        QVERIFY(!m_modelo->away());
        QCOMPARE(mudou.count(), 2);
    }

    void aoSeAfastarAEngrenagemFecha()
    {
        m_modelo->showGear();
        m_janelas->set({kTelaCheia});
        QVERIFY(!m_modelo->gearVisible());
    }

    void telaCheiaEmOutroMonitorNaoAfastaAIlha()
    {
        m_janelas->set({{QRect(1920, 0, 1920, 1080), false, true}});
        QVERIFY(!m_modelo->away());
    }

    void comAOpcaoDeFicarSobreTelaCheiaAIlhaFicaEASuperficieSobeDeCamada()
    {
        QVERIFY(!m_modelo->surfaces().first().aboveFullscreen);
        opcao("islandOverFullscreen", 1);
        m_janelas->set({kTelaCheia});
        QVERIFY(!m_modelo->away());
        QVERIFY(m_modelo->surfaces().first().aboveFullscreen);
    }

    // --- Barra transparente só na área de trabalho ------------------------------------

    void aBarraTransparenteSoNaAreaDeTrabalhoGanhaFundoComJanelaMaximizada()
    {
        opcao("islandBar", 1);
        opcao("islandBarClear", 1);
        opcao("islandBarClearDesktop", 1);
        m_janelas->set({kPequenaLonge});
        QVERIFY(m_modelo->barTransparent());
        m_janelas->set({kMaximizada});
        QVERIFY(!m_modelo->barTransparent());
    }

    // --- O atalho -----------------------------------------------------------------------

    void oAtalhoMinimizaERestauraAIlha()
    {
        m_modelo->toggleMinimized();
        QVERIFY(m_modelo->minimized());
        m_modelo->advanceTime(60);
        QVERIFY(m_modelo->minimized());
        m_modelo->toggleMinimized();
        QVERIFY(!m_modelo->minimized());
    }

    void semAOpcaoDoAtalhoLigadaNenhumaTeclaERegistrada()
    {
        FakeShortcuts atalhos;
        bindShortcut(*m_opcoes, atalhos, *m_modelo);
        QVERIFY(atalhos.minimizeKeys.isEmpty());
    }

    void comAOpcaoLigadaOAtalhoPadraoEMetaJEEleMinimizaERestaura()
    {
        FakeShortcuts atalhos;
        bindShortcut(*m_opcoes, atalhos, *m_modelo);
        opcao("islandMinimizeKey", 1);
        QCOMPARE(atalhos.minimizeKeys, QKeySequence(Qt::META | Qt::Key_J));
        atalhos.press();
        QVERIFY(m_modelo->minimized());
        atalhos.press();
        QVERIFY(!m_modelo->minimized());
    }

    void asTeclasGravadasNasConfiguracoesTrocamOAtalho_data()
    {
        QTest::addColumn<int>("gravado");
        QTest::addColumn<QKeySequence>("teclas");
        // Modificadores no segundo byte: 1 Meta, 2 Ctrl, 4 Alt, 8 Shift.
        QTest::newRow("Ctrl+Alt+K") << ((2 | 4) << 8 | 'K') << QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_K);
        QTest::newRow("Meta+Shift+1") << ((1 | 8) << 8 | '1') << QKeySequence(Qt::META | Qt::SHIFT | Qt::Key_1);
        QTest::newRow("Shift+F5") << (8 << 8 | 0x74) << QKeySequence(Qt::SHIFT | Qt::Key_F5);
        QTest::newRow("F12 sozinha") << 0x7B << QKeySequence(Qt::Key_F12);
        QTest::newRow("tecla que a Ilha não conhece") << (1 << 8 | 0xFF) << QKeySequence();
        QTest::newRow("Enter") << (1 << 8 | 0x0D) << QKeySequence(Qt::META | Qt::Key_Return);
        QTest::newRow("Espaço") << (2 << 8 | 0x20) << QKeySequence(Qt::CTRL | Qt::Key_Space);
        QTest::newRow("nenhuma") << 0 << QKeySequence();
    }
    void asTeclasGravadasNasConfiguracoesTrocamOAtalho()
    {
        QFETCH(int, gravado);
        QFETCH(QKeySequence, teclas);
        FakeShortcuts atalhos;
        bindShortcut(*m_opcoes, atalhos, *m_modelo);
        opcao("islandMinimizeKey", 1);
        opcao("islandMinimizeShortcut", gravado);
        QCOMPARE(atalhos.minimizeKeys, teclas);
    }

    void desligarAOpcaoTiraOAtalhoEOutrasOpcoesNaoORegistramDeNovo()
    {
        FakeShortcuts atalhos;
        bindShortcut(*m_opcoes, atalhos, *m_modelo);
        opcao("islandMinimizeKey", 1);
        const int registros = atalhos.registrations;
        opcao("islandLineOpacity", 50);
        QCOMPARE(atalhos.registrations, registros);
        opcao("islandMinimizeKey", 0);
        QVERIFY(atalhos.minimizeKeys.isEmpty());
    }

    // --- Meta+N e Meta+A (islandWinN, islandWinA; mod: 104600, OpenFromShortcut 104736) ---

    void semAsOpcoesMetaNEMetaANaoSaoRegistrados()
    {
        FakeShortcuts atalhos;
        bindShortcut(*m_opcoes, atalhos, *m_modelo);
        QVERIFY(atalhos.notificationsKeys.isEmpty());
        QVERIFY(atalhos.controlKeys.isEmpty());
    }

    void metaNAbreEFechaAsNotificacoesDaIlha()
    {
        FakeShortcuts atalhos;
        bindShortcut(*m_opcoes, atalhos, *m_modelo);
        opcao("islandWinN", 1);
        QCOMPARE(atalhos.notificationsKeys, QKeySequence(Qt::META | Qt::Key_N));
        QVERIFY(atalhos.controlKeys.isEmpty());
        atalhos.pressPanel(false);
        QCOMPARE(m_modelo->openPanel(), QStringLiteral("notifications"));
        atalhos.pressPanel(false);
        QVERIFY(m_modelo->openPanel().isEmpty());
        opcao("islandWinN", 0);
        QVERIFY(atalhos.notificationsKeys.isEmpty());
    }

    // Uma página aberta sozinha (o Wi-Fi) vira a Central inteira; com ela aberta, fecha.
    void metaAAbreACentralInteira()
    {
        FakeShortcuts atalhos;
        bindShortcut(*m_opcoes, atalhos, *m_modelo);
        opcao("islandWinA", 1);
        QCOMPARE(atalhos.controlKeys, QKeySequence(Qt::META | Qt::Key_A));
        m_modelo->clickItem(QStringLiteral("action:network"), 10);
        QCOMPARE(m_modelo->openPanel(), QStringLiteral("wifi"));
        atalhos.pressPanel(true);
        QCOMPARE(m_modelo->openPanel(), QStringLiteral("control"));
        atalhos.pressPanel(true);
        QVERIFY(m_modelo->openPanel().isEmpty());
        atalhos.pressPanel(true);
        QCOMPARE(m_modelo->openPanel(), QStringLiteral("control"));
    }

    void oAtalhoTrazAIlhaMinimizadaDeVolta()
    {
        FakeShortcuts atalhos;
        bindShortcut(*m_opcoes, atalhos, *m_modelo);
        opcao("islandWinN", 1);
        m_modelo->toggleMinimized();
        atalhos.pressPanel(false);
        QVERIFY(!m_modelo->minimized());
        QCOMPARE(m_modelo->openPanel(), QStringLiteral("notifications"));
    }

    // Afastada (tela cheia), a ilha não abre nada.
    void emTelaCheiaOAtalhoNaoAbreNada()
    {
        FakeShortcuts atalhos;
        bindShortcut(*m_opcoes, atalhos, *m_modelo);
        opcao("islandWinA", 1);
        m_janelas->set({kTelaCheia});
        QVERIFY(m_modelo->away());
        atalhos.pressPanel(true);
        QVERIFY(m_modelo->openPanel().isEmpty());
    }

    // No Plasma, Meta+N ou Meta+A podem ser de outro programa. O KGlobalAccel aceitaria a
    // tecla para a ilha também (o falso faz o mesmo); a ilha deixa a sua ação sem tecla, e um
    // aviso diz de quem ela é.
    void umAtalhoDeOutroProgramaFicaComEleEGeraUmAviso()
    {
        FakeShortcuts atalhos;
        atalhos.taken.insert(QKeySequence(Qt::META | Qt::Key_A).toString(), QStringLiteral("KWin: Visão geral"));
        bindShortcut(*m_opcoes, atalhos, *m_modelo);
        QVERIFY(m_modelo->notifications()->banner().isEmpty()); // desligada, nada a dizer
        opcao("islandWinN", 1);
        QVERIFY(m_modelo->notifications()->banner().isEmpty()); // Meta+N livre
        QCOMPARE(atalhos.notificationsKeys, QKeySequence(Qt::META | Qt::Key_N));
        opcao("islandWinA", 1);
        QVERIFY(atalhos.controlKeys.isEmpty());
        const QVariantMap aviso = m_modelo->notifications()->banner();
        QCOMPARE(aviso.value(QStringLiteral("kind")).toString(), QStringLiteral("notice"));
        QVERIFY(aviso.value(QStringLiteral("summary")).toString().contains(QKeySequence(Qt::META | Qt::Key_A).toString(QKeySequence::NativeText)));
        QVERIFY(aviso.value(QStringLiteral("body")).toString().contains(QStringLiteral("KWin: Visão geral")));
    }

    // O Meta+A do Plasma é das atividades: dito uma vez, o aviso não volta a cada partida; volta
    // quando o usuário liga a opção de novo.
    void oAvisoDoAtalhoDeOutroProgramaNaoSeRepeteACadaPartida()
    {
        opcao("islandWinA", 1);
        const QString teclas = QKeySequence(Qt::META | Qt::Key_A).toString(QKeySequence::NativeText);
        const auto avisado = [&] { return m_modelo->notifications()->banner().value(QStringLiteral("summary")).toString().contains(teclas); };
        {
            FakeShortcuts atalhos;
            atalhos.taken.insert(QKeySequence(Qt::META | Qt::Key_A).toString(), QStringLiteral("plasmashell: Atividades"));
            bindShortcut(*m_opcoes, atalhos, *m_modelo);
            QVERIFY(avisado()); // a primeira partida avisa
            m_modelo->notifications()->closeBanner();
            m_modelo->advanceTime(5);
            QVERIFY(!avisado());
        }
        FakeShortcuts atalhos;
        atalhos.taken.insert(QKeySequence(Qt::META | Qt::Key_A).toString(), QStringLiteral("plasmashell: Atividades"));
        bindShortcut(*m_opcoes, atalhos, *m_modelo);
        QVERIFY(!avisado()); // a segunda, não
        QVERIFY(atalhos.controlKeys.isEmpty());
        opcao("islandWinA", 0);
        opcao("islandWinA", 1);
        QVERIFY(avisado()); // ligada de novo pelo usuário: avisa
    }

    // Vale também para o de minimizar e o de deixar os cliques passarem.
    void oAtalhoDeMinimizarDeOutroProgramaFicaComEle()
    {
        FakeShortcuts atalhos;
        atalhos.taken.insert(QKeySequence(Qt::META | Qt::Key_J).toString(), QStringLiteral("Koema: Abrir"));
        bindShortcut(*m_opcoes, atalhos, *m_modelo);
        opcao("islandMinimizeKey", 1);
        QVERIFY(atalhos.minimizeKeys.isEmpty());
        const QVariantMap aviso = m_modelo->notifications()->banner();
        QVERIFY(aviso.value(QStringLiteral("summary")).toString().contains(QKeySequence(Qt::META | Qt::Key_J).toString(QKeySequence::NativeText)));
        QVERIFY(aviso.value(QStringLiteral("body")).toString().contains(QStringLiteral("Koema: Abrir")));
        // Outras teclas, livres: ficam com a ilha.
        opcao("islandMinimizeShortcut", (2 | 4) << 8 | 'K');
        QCOMPARE(atalhos.minimizeKeys, QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_K));
    }

    void oAtalhoDosCliquesDeOutroProgramaFicaComEle()
    {
        FakeShortcuts atalhos;
        atalhos.taken.insert(QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_K).toString(), QStringLiteral("Outro: Ação"));
        bindShortcut(*m_opcoes, atalhos, *m_modelo);
        opcao("islandShortcut1", (2 | 4) << 8 | 'K');
        opcao("islandClickThroughKey", 1);
        QVERIFY(atalhos.clickThroughKeys.isEmpty());
        QVERIFY(m_modelo->notifications()->banner().value(QStringLiteral("body")).toString().contains(QStringLiteral("Outro: Ação")));
    }

    // Livre de novo, a tecla volta para a ilha quando a opção é ligada outra vez.
    void aTeclaQueFicouLivreVoltaParaAIlha()
    {
        FakeShortcuts atalhos;
        atalhos.taken.insert(QKeySequence(Qt::META | Qt::Key_A).toString(), QStringLiteral("KWin: Visão geral"));
        bindShortcut(*m_opcoes, atalhos, *m_modelo);
        opcao("islandWinA", 1);
        QVERIFY(atalhos.controlKeys.isEmpty());
        atalhos.taken.clear();
        opcao("islandWinA", 0);
        opcao("islandWinA", 1);
        QCOMPARE(atalhos.controlKeys, QKeySequence(Qt::META | Qt::Key_A));
    }

    void oAtalhoEscondeABarraPorInteiroEDevolveAFaixa()
    {
        opcao("islandBar", 1);
        QCOMPARE(m_modelo->surfaces().at(1).exclusiveZone, 28);
        m_modelo->toggleMinimized();
        QVERIFY(!m_modelo->minimized()); // a barra não vira linha
        QVERIFY(m_modelo->away());
        QCOMPARE(m_modelo->surfaces().at(1).exclusiveZone, 0);
        m_modelo->toggleMinimized();
        QVERIFY(!m_modelo->away());
        QCOMPARE(m_modelo->surfaces().at(1).exclusiveZone, 28);
    }

    void aBarraEscondidaVoltaAoTrocarDeEstilo()
    {
        opcao("islandBar", 1);
        m_modelo->toggleMinimized();
        opcao("islandBar", 0);
        QVERIFY(!m_modelo->away());
        opcao("islandBar", 1);
        QVERIFY(!m_modelo->away());
    }

    // --- A linha: apagar, opacidade e a área que a traz de volta ----------------------

    void aLinhaNuncaApagaPorPadrao()
    {
        m_modelo->toggleMinimized();
        m_modelo->advanceTime(3600);
        QCOMPARE(m_modelo->lineOpacity(), 1.0);
    }

    void aLinhaApagaDepoisDoTempoEscolhidoEVoltaComOMouse_data()
    {
        QTest::addColumn<int>("escolha");
        QTest::addColumn<double>("segundos");
        QTest::newRow("30 s") << 1 << 30.0;
        QTest::newRow("2 min") << 2 << 120.0;
        QTest::newRow("10 min") << 3 << 600.0;
    }
    void aLinhaApagaDepoisDoTempoEscolhidoEVoltaComOMouse()
    {
        QFETCH(int, escolha);
        QFETCH(double, segundos);
        opcao("islandLineFade", escolha);
        opcao("islandLineClick", 1); // o mouse não abre: só traz a linha de volta
        m_modelo->toggleMinimized();
        m_modelo->advanceTime(segundos - 1);
        QVERIFY(!m_modelo->lineFaded());
        QSignalSpy mudou(m_modelo.get(), &IslandModel::lineOpacityChanged);
        m_modelo->advanceTime(1);
        QVERIFY(m_modelo->lineFaded());
        QCOMPARE(m_modelo->lineOpacity(), 0.0);
        QCOMPARE(mudou.count(), 1);

        m_modelo->setPointerOnLine(true);
        QVERIFY(!m_modelo->lineFaded());
        QCOMPARE(m_modelo->lineOpacity(), 1.0);
        // A contagem recomeça quando o mouse sai.
        m_modelo->setPointerOnLine(false);
        m_modelo->advanceTime(segundos - 1);
        QVERIFY(!m_modelo->lineFaded());
    }

    void aIlhaAbertaNaoContaTempoParaApagarALinha()
    {
        opcao("islandLineFade", 1);
        m_modelo->advanceTime(100);
        m_modelo->toggleMinimized();
        QVERIFY(!m_modelo->lineFaded());
    }

    void aOpacidadeDaLinhaVemDaOpcao()
    {
        QCOMPARE(m_modelo->lineOpacity(), 1.0);
        opcao("islandLineOpacity", 40);
        QCOMPARE(m_modelo->lineOpacity(), 0.4);
    }

    void aLarguraDaAreaQueTrazDeVoltaVemDaOpcaoEntre120E600()
    {
        QCOMPARE(m_modelo->activationWidth(), 120);
        QSignalSpy mudou(m_modelo.get(), &IslandModel::activationWidthChanged);
        opcao("islandActivationWidth", 300);
        QCOMPARE(m_modelo->activationWidth(), 300);
        QCOMPARE(mudou.count(), 1);
        opcao("islandActivationWidth", 5000);
        QCOMPARE(m_modelo->activationWidth(), 600);
        opcao("islandActivationWidth", 3);
        QCOMPARE(m_modelo->activationWidth(), 120);
    }
};

ILHA_TEST_MAIN(TesteJanelas)
#include "teste_janelas.moc"
