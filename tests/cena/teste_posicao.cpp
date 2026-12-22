// A posição da ilha (aba Posição, mover a pílula arrastando, em pé nas laterais): onde a
// pílula fica na tela, como a superfície se ancora e para que lado o painel abre.
// As opções entram pelo armazenamento, como no aplicativo.
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "modelo/island_model.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

using Edge = SurfaceScene::Edge;

class TestePosicao : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;

    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        explicit Ilha(const QString &arquivo) : opcoes(arquivo, padroesDoMod())
        {
            bindOptions(opcoes, modelo);
        }
        void opcao(const char *chave, const QVariant &valor) { opcoes.setValue(QLatin1String(chave), valor); }
        // Um dos nove pontos da grade, como a aba Posição grava (milésimos).
        void lugar(int x, int y)
        {
            opcao("placeX", x);
            opcao("placeY", y);
        }
        int ancoras() const { return modelo.surfaces().value(0).anchors; }
        // A pílula de 100 × 30 em uma tela de 1920 × 1080.
        QPointF pilula() const { return modelo.pillOrigin(QSizeF(1920, 1080), QSizeF(100, 30)); }
    };
    QString arquivoNovo()
    {
        const QString arquivo = m_pasta.filePath(QStringLiteral("ilharc"));
        QFile::remove(arquivo);
        return arquivo;
    }

private slots:
    // Mod, LoadPlaces (44224): placeX 500 e placeY 0, o meio do topo, a 6 da borda.
    void porPadraoAPilulaFicaNoMeioDoTopoA6DaBorda()
    {
        Ilha ilha(arquivoNovo());
        QCOMPARE(ilha.ancoras(), int(Edge::Top));
        QCOMPARE(ilha.pilula(), QPointF(910, 6));
        QVERIFY(!ilha.modelo.atBottom());
        QCOMPARE(ilha.modelo.panelSide(), int(Edge::Bottom));
    }

    // Mod (106758-106771): a sala é a tela menos a distância dos dois lados e a pílula.
    void cadaPontoDaGradeLevaAPilulaAoSeuCantoOuBorda_data()
    {
        QTest::addColumn<int>("x");
        QTest::addColumn<int>("y");
        QTest::addColumn<int>("ancoras");
        QTest::addColumn<QPointF>("pilula");
        QTest::newRow("canto de cima, esquerda") << 0 << 0 << (Edge::Top | Edge::Left) << QPointF(6, 6);
        QTest::newRow("canto de cima, direita") << 1000 << 0 << (Edge::Top | Edge::Right) << QPointF(1814, 6);
        QTest::newRow("meio de baixo") << 500 << 1000 << int(Edge::Bottom) << QPointF(910, 1044);
        QTest::newRow("canto de baixo, direita") << 1000 << 1000 << (Edge::Bottom | Edge::Right) << QPointF(1814, 1044);
        QTest::newRow("meio da tela") << 500 << 500 << 0 << QPointF(910, 525);
    }
    void cadaPontoDaGradeLevaAPilulaAoSeuCantoOuBorda()
    {
        QFETCH(int, x);
        QFETCH(int, y);
        QFETCH(int, ancoras);
        QFETCH(QPointF, pilula);
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandVerticalSides", 0);
        ilha.lugar(x, y);
        QCOMPARE(ilha.ancoras(), ancoras);
        QCOMPARE(ilha.pilula(), pilula);
    }

    void aDistanciaDaBordaAfastaAPilulaDeTodasAsBordas()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandGap", 20);
        ilha.lugar(1000, 1000);
        QCOMPARE(ilha.pilula(), QPointF(1800, 1030));
        QCOMPARE(ilha.modelo.edgeGap(), 20);
    }

    // Mod, AtBottom (73870) e AnchorPanel (117946): na metade de baixo, para cima.
    void naMetadeDeBaixoOPainelAbreParaCima()
    {
        Ilha ilha(arquivoNovo());
        QSignalSpy mudou(&ilha.modelo, &IslandModel::placeChanged);
        ilha.lugar(0, 1000);
        QVERIFY(mudou.count() > 0);
        QVERIFY(ilha.modelo.atBottom());
        QCOMPARE(ilha.modelo.panelSide(), int(Edge::Top));
        // No meio da tela ainda abre para baixo.
        ilha.lugar(500, 500);
        QVERIFY(!ilha.modelo.atBottom());
        QCOMPARE(ilha.modelo.panelSide(), int(Edge::Bottom));
    }

    // Mod (105104, kVerticalPillWidth): numa lateral, fora dos cantos, a pílula fica em pé,
    // com 46 de largura, e o painel sai para o meio da tela.
    void nasLateraisAIlhaFicaEmPeE46DeLargura()
    {
        Ilha ilha(arquivoNovo());
        ilha.lugar(0, 500);
        QVERIFY(ilha.modelo.upright());
        QCOMPARE(ilha.modelo.uprightWidth(), 46);
        QCOMPARE(ilha.ancoras(), int(Edge::Left));
        QCOMPARE(ilha.modelo.panelSide(), int(Edge::Right));
        QVERIFY(!ilha.modelo.atBottom());
        ilha.lugar(1000, 1000); // no canto continua deitada
        QVERIFY(!ilha.modelo.upright());
        ilha.lugar(1000, 500);
        QCOMPARE(ilha.modelo.panelSide(), int(Edge::Left));
        // A largura segue a altura da pílula escolhida.
        ilha.opcao("islandPillHeight", 130);
        QCOMPARE(ilha.modelo.uprightWidth(), 60);
        // Desligada a opção, deitada também na lateral.
        ilha.opcao("islandVerticalSides", 0);
        QVERIFY(!ilha.modelo.upright());
        QCOMPARE(ilha.modelo.panelSide(), int(Edge::Bottom));
    }

    void emPeORelogioMostraSoAHora()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("clockSeconds", 1);
        ilha.modelo.setNow(QDateTime(QDate(2026, 3, 5), QTime(9, 41, 30)));
        QVERIFY(ilha.modelo.clockText().contains(QLatin1String("30")));
        ilha.lugar(1000, 500);
        QVERIFY(!ilha.modelo.clockText().contains(QLatin1String("30")));
    }

    // Mod, MinimizableAt (107684): longe das bordas não vira linha; voltando para lá, abre.
    void longeDasBordasAIlhaNaoViraLinha()
    {
        Ilha ilha(arquivoNovo());
        ilha.modelo.toggleMinimized();
        QVERIFY(ilha.modelo.minimized());
        ilha.lugar(500, 500);
        QVERIFY(!ilha.modelo.minimized());
        ilha.modelo.toggleMinimized();
        QVERIFY(!ilha.modelo.minimized());
        ilha.lugar(500, 1000); // embaixo vira linha
        ilha.modelo.toggleMinimized();
        QVERIFY(ilha.modelo.minimized());
    }

    // Mod, FinishDrag (101301): solta a até 64 px de um ponto da grade, encaixa nele; mais
    // longe, fica onde foi solta. O lugar escolhido é gravado.
    void arrastarMoveAPilulaEEncaixaNasBordasENosCantos()
    {
        Ilha ilha(arquivoNovo());
        const QSizeF tela(1920, 1080), pilula(100, 30);
        // Desligada, nada se move.
        ilha.modelo.dragPill(tela, pilula, QPointF(300, 300));
        QCOMPARE(ilha.pilula(), QPointF(910, 6));

        ilha.opcao("islandFreeDrag", 1);
        QVERIFY(ilha.modelo.canDrag());
        ilha.modelo.dragPill(tela, pilula, QPointF(300, 300));
        QCOMPARE(ilha.pilula(), QPointF(300, 300));
        // Enquanto arrasta, a superfície cobre a tela: o mouse chega em coordenadas da tela,
        // sem a superfície andar sob ele.
        QVERIFY(ilha.modelo.dragging());
        QCOMPARE(ilha.ancoras(), Edge::Top | Edge::Bottom | Edge::Left | Edge::Right);
        QCOMPARE(ilha.opcoes.value(QStringLiteral("placeX")).toInt(), 500); // ainda não gravou

        // Perto do canto de baixo, à direita (a 40 px dele): encaixa.
        ilha.modelo.dropPill(tela, pilula, QPointF(1814 - 24, 1044 - 32));
        QCOMPARE(ilha.pilula(), QPointF(1814, 1044));
        QVERIFY(!ilha.modelo.dragging());
        QCOMPARE(ilha.ancoras(), Edge::Bottom | Edge::Right);
        QCOMPARE(ilha.opcoes.value(QStringLiteral("placeX")).toInt(), 1000);
        QCOMPARE(ilha.opcoes.value(QStringLiteral("placeY")).toInt(), 1000);

        // Longe de tudo: fica ali, guardada em milésimos (400 / 1808 → 221).
        ilha.modelo.dropPill(tela, pilula, QPointF(406, 525));
        QCOMPARE(ilha.pilula(), QPointF(406, 525));
        QCOMPARE(ilha.opcoes.value(QStringLiteral("placeX")).toInt(), 221);
        QCOMPARE(ilha.opcoes.value(QStringLiteral("placeY")).toInt(), 500);
    }

    // Mod: com a Barra ou com entalhes a pílula não se arrasta e não sai do topo.
    void comBarraOuEntalhesAPosicaoNaoValeENaoSeArrasta()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandFreeDrag", 1);
        ilha.lugar(0, 1000);
        ilha.opcao("islandPillNotches", 1);
        QVERIFY(!ilha.modelo.canDrag());
        QVERIFY(!ilha.modelo.atBottom());
        QCOMPARE(ilha.modelo.panelSide(), int(Edge::Bottom));
        QCOMPARE(ilha.modelo.surfaces().value(0).anchors, int(Edge::Top));
        ilha.opcao("islandPillNotches", 0);
        ilha.opcao("islandBar", 1);
        QVERIFY(!ilha.modelo.canDrag());
        QVERIFY(!ilha.modelo.atBottom());
    }

    // Mod, SetAppBarPosition (102962): no estilo Fixo a faixa fica na borda da ilha.
    void noFixoAFaixaFicaNaBordaDaIlha()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandBar", 2);
        ilha.lugar(500, 1000);
        SurfaceScene faixa = ilha.modelo.surfaces().value(1);
        QCOMPARE(faixa.role, SurfaceScene::Reserve);
        QCOMPARE(faixa.exclusiveEdge, int(Edge::Bottom));
        QCOMPARE(faixa.anchors, Edge::Bottom | Edge::Left | Edge::Right);
        QCOMPARE(faixa.exclusiveZone, 42);
        ilha.lugar(1000, 500); // em pé: a pílula de 46 e a distância dos dois lados
        faixa = ilha.modelo.surfaces().value(1);
        QCOMPARE(faixa.exclusiveEdge, int(Edge::Right));
        QCOMPARE(faixa.anchors, Edge::Right | Edge::Top | Edge::Bottom);
        QCOMPARE(faixa.exclusiveZone, 58);
        QCOMPARE(faixa.size, QSize(58, 0));
        ilha.lugar(500, 500); // no meio não vira linha nem reserva
        QCOMPARE(ilha.modelo.surfaces().value(1).exclusiveZone, 0);
    }
    // --- Posição e ícones por app (mod: IslandPlace, 44032) ---

    // Um app em primeiro plano com lugar, distância das bordas, ícones e relógio próprios:
    // no canto de baixo, à esquerda, a 20 das bordas, sem o volume (grupo 3: a8), com os
    // segundos e sem o resto da data (c1).
    void umAppEmPrimeiroPlanoTemLugarIconesERelogioProprios()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("clockWeekday", 1);
        ilha.opcao("appPlaces", QStringLiteral("0\t1000\ta8\tc1\tg20\torg.mozilla.firefox\n"));
        ilha.modelo.setNow(QDateTime(QDate(2026, 3, 5), QTime(9, 41, 30)));
        const QString deTodos = ilha.modelo.clockText();
        QVERIFY(ilha.modelo.hasVolume());

        ilha.modelo.setForegroundApp(QStringLiteral("org.mozilla.Firefox"));
        QCOMPARE(ilha.pilula(), QPointF(20, 1030));
        QCOMPARE(ilha.ancoras(), Edge::Bottom | Edge::Left);
        QVERIFY(ilha.modelo.atBottom());
        QVERIFY(!ilha.modelo.hasVolume());
        QVERIFY(ilha.modelo.hasClock());
        QVERIFY(ilha.modelo.clockText().contains(QLatin1String("30")));
        QVERIFY(ilha.modelo.clockText() != deTodos); // sem o dia da semana

        // Outro app: o lugar, os ícones e o relógio de todos.
        ilha.modelo.setForegroundApp(QStringLiteral("org.kde.kate"));
        QCOMPARE(ilha.pilula(), QPointF(910, 6));
        QVERIFY(ilha.modelo.hasVolume());
        QCOMPARE(ilha.modelo.clockText(), deTodos);
    }

    // Mod, AppPlaceKeepsSpot (44092) e o motivo "Não com os entalhes": só no estilo Ilha sem
    // entalhes.
    void oLugarDoAppSoValeNoEstiloIlhaSemEntalhes()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("appPlaces", QStringLiteral("0\t1000\ta8\tfirefox\n"));
        ilha.modelo.setForegroundApp(QStringLiteral("firefox"));
        QVERIFY(ilha.modelo.atBottom());
        ilha.opcao("islandBar", 2);
        QVERIFY(!ilha.modelo.atBottom());
        QVERIFY(ilha.modelo.hasVolume());
        ilha.opcao("islandBar", 0);
        ilha.opcao("islandPillNotches", 1);
        QVERIFY(ilha.modelo.notch(1)->hasVolume()); // os ícones do app não valem com entalhes
        QCOMPARE(ilha.modelo.panelSide(), int(Edge::Bottom));
    }

    // Mod, RecheckPlaceApp (101281): com um painel da ilha aberto, ninguém na frente (o painel
    // pegou o teclado) não tira a ilha do lugar do app; ao fechar, vale o que está na frente.
    void comUmPainelAbertoAIlhaFicaNoLugarDoApp()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("appPlaces", QStringLiteral("0\t1000\tfirefox\n"));
        ilha.modelo.setNow(QDateTime(QDate(2026, 3, 5), QTime(9, 41, 30)));
        ilha.modelo.setForegroundApp(QStringLiteral("firefox"));
        ilha.modelo.clickItem(QStringLiteral("clock"), 20);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("calendar"));
        ilha.modelo.setForegroundApp(QString());
        QVERIFY(ilha.modelo.atBottom());
        ilha.modelo.closePanel();
        QVERIFY(!ilha.modelo.atBottom());
    }

    // Mod, FinishDrag: arrastada com o app na frente, a pílula muda o lugar dele, não o de todos.
    void arrastarComOAppNaFrenteGuardaOLugarDele()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandFreeDrag", 1);
        ilha.opcao("appPlaces", QStringLiteral("0\t1000\ta8\tc1\tfirefox\n"));
        ilha.modelo.setForegroundApp(QStringLiteral("firefox"));
        const QSizeF tela(1920, 1080), pilula(100, 30);
        ilha.modelo.dragPill(tela, pilula, QPointF(1800, 20));
        ilha.modelo.dropPill(tela, pilula, QPointF(1800, 20));
        // O texto sem o "k" parte do que havia (45): os grupos novos desligados para todos entram escondidos.
        const AppPlace gravado = parseAppPlaces(ilha.opcoes.value(QStringLiteral("appPlaces")).toString()).value(0);
        QCOMPARE(gravado.x, 1000);
        QCOMPARE(gravado.y, 0);
        QCOMPARE(gravado.number(QLatin1Char('c')), 1);
        QCOMPARE(gravado.known(), 62);
        QVERIFY(gravado.hides(3));
        QCOMPARE(ilha.opcoes.value(QStringLiteral("placeX")).toInt(), 500);
        QCOMPARE(ilha.pilula(), QPointF(1814, 6));
        ilha.modelo.setForegroundApp(QString());
        QCOMPARE(ilha.pilula(), QPointF(910, 6));
    }

    // Issue 117 (mod: GroupWanted 101322-101349, MediaPartWanted 74956): com os ícones escolhidos, o
    // app liga o botão da Central na pílula desligado para todos; a mídia e o tamanho são os dele.
    void oAppComIconesProprios_LigaOsBotoesDaCentralAMidiaEOTamanho()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("pillLock", 0);
        ilha.opcao("mediaButtons", 1);
        ilha.opcao("mediaTitle", 0);
        ilha.opcao("appPlaces", QStringLiteral("500\t0\ta0\tk62\tm2\ts130\tkate\n500\t0\th0\tdolphin\n"));
        QVERIFY(!ilha.modelo.controlCenter()->pillActionWanted(QStringLiteral("lock")));
        QCOMPARE(ilha.modelo.look()->scale(), 1.0);
        ilha.modelo.setForegroundApp(QStringLiteral("kate"));
        QVERIFY(ilha.modelo.controlCenter()->pillActionWanted(QStringLiteral("lock")));
        QVERIFY(!ilha.modelo.media()->options().buttons);
        QVERIFY(ilha.modelo.media()->options().title);
        QCOMPARE(ilha.modelo.look()->scale(), 1.3);
        // Só com "h" o app apenas esconde: nada se liga.
        ilha.modelo.setForegroundApp(QStringLiteral("dolphin"));
        QVERIFY(!ilha.modelo.controlCenter()->pillActionWanted(QStringLiteral("lock")));
        QCOMPARE(ilha.modelo.look()->scale(), 1.0);
    }

    // Mod, AppPlacesStyleOf (42805) e AppPlaceKeepsSpot (44092): a Barra e o Fixo têm a lista deles, com
    // ícones e ordem próprios; o tamanho e o lugar só valem no estilo Ilha.
    void aBarraEOFixoUsamAListaDeles()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("appPlaces", QStringLiteral("0\t1000\ta8\tfirefox\n"));
        ilha.opcao("appPlacesBar", QStringLiteral("500\t0\ta8\ts130\tfirefox\n"));
        ilha.modelo.setForegroundApp(QStringLiteral("firefox"));
        QVERIFY(!ilha.modelo.hasVolume()); // a lista do estilo Ilha
        ilha.opcao("islandBar", 1);
        QVERIFY(!ilha.modelo.hasVolume()); // a da Barra
        QCOMPARE(ilha.modelo.look()->scale(), 1.0); // sem o tamanho próprio
        QVERIFY(!ilha.modelo.atBottom());
        ilha.opcao("islandBar", 2);
        QVERIFY(ilha.modelo.hasVolume()); // o Fixo não tem lista
        ilha.opcao("appPlacesFixed", QStringLiteral("500\t0\ta8\tfirefox\n"));
        QVERIFY(!ilha.modelo.hasVolume());
        ilha.opcao("islandBar", 1);
        ilha.opcao("appPlacesBar", QString());
        QVERIFY(ilha.modelo.hasVolume());
    }

    // A ordem do app: a dele, no lugar da de todos, enquanto está na frente (mod: 44185).
    void aOrdemDoAppValeEnquantoEleEstaNaFrente()
    {
        Ilha ilha(arquivoNovo());
        const QVariantMap antes = ilha.modelo.orderStrip().value(0).toMap();
        ilha.opcao("appPlaces", QStringLiteral("500\t0\ta0\to6-5\tfirefox\n"));
        ilha.modelo.setForegroundApp(QStringLiteral("firefox"));
        const QStringList itens = ilha.modelo.orderStrip().value(0).toMap().value(QStringLiteral("items")).toStringList();
        QVERIFY(itens.indexOf(QStringLiteral("bell")) < itens.indexOf(QStringLiteral("clock")));
        Q_UNUSED(antes);
        ilha.modelo.setForegroundApp(QString());
        const QStringList todos = ilha.modelo.orderStrip().value(0).toMap().value(QStringLiteral("items")).toStringList();
        QVERIFY(todos.indexOf(QStringLiteral("clock")) < todos.indexOf(QStringLiteral("bell")));
    }
};

ILHA_TEST_MAIN(TestePosicao)
#include "teste_posicao.moc"
