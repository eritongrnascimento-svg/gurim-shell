// A cena de cada estilo: quais superfícies existem, onde se ancoram, quanto reservam
// e que tamanho pedem. As opções entram pelo armazenamento, como no aplicativo.
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "modelo/island_model.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

using Edge = SurfaceScene::Edge;

class TesteEstilos : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;

    // Uma ilha ligada a um arquivo de opções novo, com a tela de 1920 × 1080.
    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        explicit Ilha(const QString &arquivo) : opcoes(arquivo, padroesDoMod())
        {
            bindOptions(opcoes, modelo);
        }
        void opcao(const char *chave, int valor) { opcoes.setValue(QLatin1String(chave), valor); }
    };
    QString arquivoNovo()
    {
        const QString arquivo = m_pasta.filePath(QStringLiteral("ilharc"));
        QFile::remove(arquivo);
        return arquivo;
    }

private slots:
    void noEstiloIlhaAIlhaEAFaixaDoTopoSaoSuperficiesSeparadas()
    {
        Ilha ilha(arquivoNovo());
        const QList<SurfaceScene> cena = ilha.modelo.surfaces();
        QCOMPARE(cena.size(), 2);
        QCOMPARE(cena[0].role, SurfaceScene::Island);
        QCOMPARE(cena[0].anchors, int(Edge::Top));
        QCOMPARE(cena[0].exclusiveZone, -1);
        QVERIFY(cena[0].takesInput);
        QCOMPARE(cena[1].role, SurfaceScene::Reserve);
        QCOMPARE(cena[1].anchors, Edge::Top | Edge::Left | Edge::Right);
        QCOMPARE(cena[1].exclusiveEdge, int(Edge::Top));
        QCOMPARE(cena[1].exclusiveZone, 42);
        QCOMPARE(cena[1].size, QSize(0, 42));
        QVERIFY(!cena[1].takesInput);
    }

    // Mod, SetAppBarPosition (linha 102962): a pílula de 30 mais a distância de 6 dos dois lados.
    void noFixoUmaSuperficieInvisivelESemEntradaReserva42DeLadoALado()
    {
        Ilha ilha(arquivoNovo());
        QSignalSpy mudou(&ilha.modelo, &IslandModel::sceneChanged);
        ilha.opcao("islandBar", 2);
        QCOMPARE(mudou.count(), 1);
        const QList<SurfaceScene> cena = ilha.modelo.surfaces();
        QCOMPARE(cena.size(), 2);
        // A pílula continua solta no topo, mas dentro da faixa: ignora as zonas reservadas.
        QCOMPARE(cena[0].role, SurfaceScene::Island);
        QCOMPARE(cena[0].anchors, int(Edge::Top));
        QCOMPARE(cena[0].exclusiveZone, -1);
        QVERIFY(cena[0].takesInput);
        // A faixa é de outra superfície, da largura da tela, com a borda declarada.
        QCOMPARE(cena[1].role, SurfaceScene::Reserve);
        QCOMPARE(cena[1].anchors, Edge::Top | Edge::Left | Edge::Right);
        QCOMPARE(cena[1].exclusiveZone, 42);
        QCOMPARE(cena[1].exclusiveEdge, int(Edge::Top));
        QCOMPARE(cena[1].size, QSize(0, 42));
        QVERIFY(!cena[1].takesInput);
    }

    void voltarAoEstiloIlhaDevolveAFaixa()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandBar", 2);
        QSignalSpy mudou(&ilha.modelo, &IslandModel::sceneChanged);
        ilha.opcao("islandBar", 0);
        QCOMPARE(mudou.count(), 1);
        const QList<SurfaceScene> cena = ilha.modelo.surfaces();
        QCOMPARE(cena.size(), 2);
        QCOMPARE(cena[0].exclusiveZone, -1);
        QCOMPARE(cena[1].role, SurfaceScene::Reserve);
        QCOMPARE(cena[1].exclusiveZone, 42);
    }

    // Mod (linha 102971): minimizada, ou escondendo sozinha, a ilha fixa não reserva nada.
    // A faixa continua na cena, com zona 0 (o aplicativo a esconde até voltar a reservar).
    void aIlhaFixaEmLinhaOuQueEscondeSozinhaNaoReserva()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandBar", 2);
        QSignalSpy mudou(&ilha.modelo, &IslandModel::sceneChanged);
        ilha.modelo.clickArrow();
        QVERIFY(ilha.modelo.minimized());
        QCOMPARE(mudou.count(), 1);
        QCOMPARE(ilha.modelo.surfaces().size(), 2);
        QCOMPARE(ilha.modelo.surfaces()[1].exclusiveZone, 0);
        ilha.modelo.clickLine();
        QCOMPARE(ilha.modelo.surfaces()[1].exclusiveZone, 42);
        ilha.opcao("islandAutoHide", 1);
        QCOMPARE(ilha.modelo.surfaces()[1].exclusiveZone, 0);
    }

    void aBarraNoTopoTem28DeAlturaEALarguraDaTela()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandBar", 1);
        const QList<SurfaceScene> cena = ilha.modelo.surfaces();
        QCOMPARE(cena.size(), 2);
        QCOMPARE(cena[0].role, SurfaceScene::Island);
        QCOMPARE(cena[0].anchors, Edge::Top | Edge::Left | Edge::Right);
        QCOMPARE(cena[0].exclusiveZone, -1);
        QCOMPARE(cena[0].size, QSize(0, 28));
        QCOMPARE(cena[1].role, SurfaceScene::Reserve);
        QCOMPARE(cena[1].anchors, Edge::Top | Edge::Left | Edge::Right);
        QCOMPARE(cena[1].exclusiveZone, 28);
        QCOMPARE(cena[1].exclusiveEdge, int(Edge::Top));
        QCOMPARE(cena[1].size, QSize(0, 28));
        QVERIFY(!cena[1].takesInput);
    }

    void aBarraNaLateralTem46DeLarguraEAAlturaDaTela_data()
    {
        QTest::addColumn<int>("lado");
        QTest::addColumn<int>("borda");
        QTest::newRow("esquerda") << 1 << int(Edge::Left);
        QTest::newRow("direita") << 2 << int(Edge::Right);
    }
    void aBarraNaLateralTem46DeLarguraEAAlturaDaTela()
    {
        QFETCH(int, lado);
        QFETCH(int, borda);
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandBar", 1);
        ilha.opcao("islandBarSide", lado);
        const QList<SurfaceScene> cena = ilha.modelo.surfaces();
        QCOMPARE(cena.size(), 2);
        QCOMPARE(cena[0].anchors, Edge::Top | Edge::Bottom | borda);
        QCOMPARE(cena[0].exclusiveZone, -1);
        QCOMPARE(cena[0].size, QSize(46, 0));
        QCOMPARE(cena[1].anchors, Edge::Top | Edge::Bottom | borda);
        QCOMPARE(cena[1].exclusiveZone, 46);
        QCOMPARE(cena[1].exclusiveEdge, borda);
        QCOMPARE(cena[1].size, QSize(46, 0));
    }

    void osQuatroEstilosReservamFaixaNoTopo_data()
    {
        QTest::addColumn<int>("estilo");
        QTest::addColumn<int>("faixa");
        QTest::newRow("ilha") << 0 << 42;
        QTest::newRow("barra") << 1 << 28;
        QTest::newRow("fixo") << 2 << 42;
        QTest::newRow("painel") << 3 << 28;
    }
    void osQuatroEstilosReservamFaixaNoTopo()
    {
        QFETCH(int, estilo);
        QFETCH(int, faixa);
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandBar", estilo);
        const auto cena = ilha.modelo.surfaces();
        const auto reserva = std::find_if(cena.cbegin(), cena.cend(), [](const SurfaceScene &s) {
            return s.role == SurfaceScene::Reserve;
        });
        QVERIFY(reserva != cena.cend());
        QCOMPARE(reserva->exclusiveEdge, int(Edge::Top));
        QCOMPARE(reserva->exclusiveZone, faixa);
    }

    // Gurim OS: os atalhos da área de trabalho ficam fora do que a Shell ocupa (gurimMargem*), em todos
    // os estilos, na mesma borda e com o mesmo tamanho da faixa reservada às janelas.
    void osAtalhosDoDesktopFicamForaDaFaixaEmTodosOsEstilos_data()
    {
        QTest::addColumn<int>("estilo");
        QTest::addColumn<int>("lado");
        QTest::addColumn<QMargins>("margens");
        QTest::newRow("ilha") << 0 << 0 << QMargins(0, 42, 0, 0);
        QTest::newRow("barra") << 1 << 0 << QMargins(0, 28, 0, 0);
        QTest::newRow("barra à esquerda") << 1 << 1 << QMargins(46, 0, 0, 0);
        QTest::newRow("barra à direita") << 1 << 2 << QMargins(0, 0, 46, 0);
        QTest::newRow("fixo") << 2 << 0 << QMargins(0, 42, 0, 0);
        QTest::newRow("painel") << 3 << 0 << QMargins(0, 28, 0, 0);
    }
    void osAtalhosDoDesktopFicamForaDaFaixaEmTodosOsEstilos()
    {
        QFETCH(int, estilo);
        QFETCH(int, lado);
        QFETCH(QMargins, margens);
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandBar", estilo);
        ilha.opcao("islandBarSide", lado);
        QCOMPARE(ilha.modelo.desktopReserve(), margens);
        const auto cena = ilha.modelo.surfaces();
        const auto reserva = std::find_if(cena.cbegin(), cena.cend(), [](const SurfaceScene &s) {
            return s.role == SurfaceScene::Reserve;
        });
        QVERIFY(reserva != cena.cend());
        const int borda = reserva->exclusiveEdge;
        const int naBorda = borda == int(Edge::Left) ? margens.left() : borda == int(Edge::Right) ? margens.right()
            : borda == int(Edge::Bottom) ? margens.bottom() : margens.top();
        QCOMPARE(naBorda, reserva->exclusiveZone);
    }

    void oLadoDaBarraNaoValeForaDoEstiloBarra()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandBarSide", 1);
        // No estilo Ilha: a pílula no topo e a faixa reservada, separada (Gurim OS).
        QCOMPARE(ilha.modelo.surfaces().size(), 2);
        QCOMPARE(ilha.modelo.surfaces()[0].anchors, int(Edge::Top));
        QCOMPARE(ilha.modelo.surfaces()[1].exclusiveEdge, int(Edge::Top));
        ilha.opcao("islandBar", 2);
        QCOMPARE(ilha.modelo.surfaces()[1].exclusiveEdge, int(Edge::Top));
    }

    // Mod, kBarInnerCornerRadii (linha 27796): a superfície da barra cresce o raio para dentro
    // da tela; a faixa reservada não.
    void osCantosDeDentroAumentamASuperficieDaBarraENaoAFaixa_data()
    {
        QTest::addColumn<int>("escolha");
        QTest::addColumn<int>("raio");
        QTest::newRow("nenhum") << 0 << 0;
        QTest::newRow("pequenos") << 1 << 8;
        QTest::newRow("medios") << 2 << 14;
        QTest::newRow("grandes") << 3 << 22;
    }
    void osCantosDeDentroAumentamASuperficieDaBarraENaoAFaixa()
    {
        QFETCH(int, escolha);
        QFETCH(int, raio);
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandBar", 1);
        ilha.opcao("islandBarInnerCorners", escolha);
        QCOMPARE(ilha.modelo.barInnerRadius(), raio);
        QCOMPARE(ilha.modelo.surfaces()[0].size, QSize(0, 28 + raio));
        QCOMPARE(ilha.modelo.surfaces()[1].size, QSize(0, 28));
        ilha.opcao("islandBarSide", 2);
        QCOMPARE(ilha.modelo.surfaces()[0].size, QSize(46 + raio, 0));
        QCOMPARE(ilha.modelo.surfaces()[1].exclusiveZone, 46);
    }

    // No mod só 1 e 2 mudam o estilo (linha 120745).
    void umEstiloDesconhecidoNoArquivoValeIlha()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandBar", 7);
        // Igual ao estilo Ilha: a pílula (que ignora as zonas) e a faixa reservada.
        QCOMPARE(ilha.modelo.surfaces().size(), 2);
        QCOMPARE(ilha.modelo.surfaces()[0].exclusiveZone, -1);
        QCOMPARE(ilha.modelo.surfaces()[1].role, SurfaceScene::Reserve);
    }

    // Mod (linha 103736): em pé a barra é estreita, e a hora vai sem os segundos.
    void naBarraEmPeAHoraNaoTemSegundos()
    {
        Ilha ilha(arquivoNovo());
        ilha.modelo.setNow(QTime(14, 5, 37));
        ilha.opcao("clockSeconds", 1);
        ilha.opcao("islandBar", 1);
        QCOMPARE(ilha.modelo.clockText(), QStringLiteral("14:05:37"));
        QSignalSpy mudou(&ilha.modelo, &IslandModel::clockTextChanged);
        ilha.opcao("islandBarSide", 1);
        QCOMPARE(ilha.modelo.clockText(), QStringLiteral("14:05"));
        QCOMPARE(mudou.count(), 1);
        ilha.opcao("islandBarSide", 0);
        QCOMPARE(ilha.modelo.clockText(), QStringLiteral("14:05:37"));
    }

    // Mod (103736-103754 e 110004): em pé a hora vai sem o AM e o PM, e sob ela o dia e o
    // mês, com o AM ou o PM antes; sem a hora (islandClock), fica só a data.
    void naBarraEmPeODiaEOMesFicamSobAHora()
    {
        Ilha ilha(arquivoNovo());
        ilha.modelo.setNow(QDateTime(QDate(2026, 3, 5), QTime(14, 5, 37)));
        ilha.opcao("islandMonthNumber", 1);
        ilha.opcao("islandDateOrder", 1);
        ilha.opcao("clockDate", 0); // a data sob a hora não depende dela
        ilha.opcao("islandBar", 1);
        QCOMPARE(ilha.modelo.uprightDate(), QString());
        ilha.opcao("islandBarSide", 1);
        QCOMPARE(ilha.modelo.clockText(), QStringLiteral("14:05"));
        QCOMPARE(ilha.modelo.uprightDate(), QStringLiteral("5/3"));
        ilha.opcao("islandClockFormat", 2);
        QCOMPARE(ilha.modelo.clockText(), QStringLiteral("2:05"));
        QVERIFY2(ilha.modelo.uprightDate().endsWith(QLatin1String(" 5/3"))
                     && ilha.modelo.uprightDate().size() > 4,
                 qPrintable(ilha.modelo.uprightDate()));
        // A pílula pequena da Barra em pé escondida também vai sem o AM e o PM (mod: 103746).
        QCOMPARE(ilha.modelo.hiddenClockText(), QStringLiteral("2:05"));
        ilha.opcao("islandClock", 0);
        QCOMPARE(ilha.modelo.clockText(), QString());
        QCOMPARE(ilha.modelo.uprightDate(), QStringLiteral("5/3"));
    }

    // Mod (106263 e 106524): com o relógio no meio, as duas opções põem os itens da Barra nos
    // cantos da tela; "do seu lado" também deixa o relógio onde a ordem o põe. Sem o relógio
    // no meio, nenhuma muda nada; o alinhamento automático o põe no meio da tela.
    void osCantosDaBarraPedemORelogioNoMeio()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandBar", 1);
        ilha.opcao("islandBarCorners", 1);
        ilha.opcao("islandBarFixedSides", 1);
        QCOMPARE(ilha.modelo.barClockPlace(), int(IslandModel::ClockWithItems));
        ilha.opcao("islandClockCenter", 1);
        QCOMPARE(ilha.modelo.barClockPlace(), int(IslandModel::ClockKeepsSides));
        ilha.opcao("islandBarFixedSides", 0);
        QCOMPARE(ilha.modelo.barClockPlace(), int(IslandModel::ClockItemsAtCorners));
        ilha.opcao("islandBarCorners", 0);
        QCOMPARE(ilha.modelo.barClockPlace(), int(IslandModel::ClockInTheMiddle));
        ilha.opcao("islandBarAlign", 1);
        QCOMPARE(ilha.modelo.barClockPlace(), int(IslandModel::ClockWithItems));
        ilha.opcao("islandBarFixedSides", 1); // os cantos valem com qualquer alinhamento
        QCOMPARE(ilha.modelo.barClockPlace(), int(IslandModel::ClockKeepsSides));
        ilha.opcao("islandBar", 0);
        QCOMPARE(ilha.modelo.barClockPlace(), int(IslandModel::ClockWithItems));
    }

    void aBarraNaoMinimiza()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandAutoHide", 1);
        ilha.modelo.advanceTime(5);
        QVERIFY(ilha.modelo.minimized());
        // Trocar para a Barra com a ilha em linha abre.
        ilha.opcao("islandBar", 1);
        QVERIFY(!ilha.modelo.minimized());
        ilha.modelo.advanceTime(5);
        QVERIFY(!ilha.modelo.minimized());
        ilha.modelo.clickArrow();
        QVERIFY(!ilha.modelo.minimized());
        // A faixa da Barra não depende de esconder sozinha.
        QCOMPARE(ilha.modelo.surfaces()[1].exclusiveZone, 28);
    }

    void osItensDaBarraFicamNoFimNoMeioOuNoComeco()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandBar", 1);
        // Automático: sem o relógio no meio (padrão do mod), os itens vão para o fim.
        QCOMPARE(ilha.modelo.barAlign(), int(IslandModel::AlignEnd));
        ilha.opcao("islandBarAlign", 1);
        QCOMPARE(ilha.modelo.barAlign(), int(IslandModel::AlignStart));
        ilha.opcao("islandBarAlign", 2);
        QCOMPARE(ilha.modelo.barAlign(), int(IslandModel::AlignCenter));
        ilha.opcao("islandBarAlign", 3);
        QCOMPARE(ilha.modelo.barAlign(), int(IslandModel::AlignEnd));
    }

    void aBarraTransparenteSoValeNoEstiloBarra()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandBarClear", 1);
        QVERIFY(!ilha.modelo.barTransparent());
        ilha.opcao("islandBar", 1);
        QVERIFY(ilha.modelo.barTransparent());
        ilha.opcao("islandBarClear", 0);
        QVERIFY(!ilha.modelo.barTransparent());
    }

    // Mod, BarClear (linha 110357): com uma janela maximizada no monitor a barra volta ao normal.
    void transparenteSoNaAreaDeTrabalhoVoltaAoNormalComJanelaMaximizada()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandBar", 1);
        ilha.opcao("islandBarClear", 1);
        ilha.modelo.setWindowMaximized(true);
        QVERIFY(ilha.modelo.barTransparent()); // sem a opção, a janela não muda nada
        ilha.opcao("islandBarClearDesktop", 1);
        QVERIFY(!ilha.modelo.barTransparent());
        QSignalSpy mudou(&ilha.modelo, &IslandModel::sceneChanged);
        ilha.modelo.setWindowMaximized(false);
        QVERIFY(ilha.modelo.barTransparent());
        QCOMPARE(mudou.count(), 1);
    }
};

ILHA_TEST_MAIN(TesteEstilos)
#include "teste_estilos.moc"
