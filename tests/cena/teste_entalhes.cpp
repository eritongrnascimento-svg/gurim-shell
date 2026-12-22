// A cena dos entalhes: quantas superfícies existem e onde, a faixa do estilo Fixo, os itens
// de cada entalhe, o entalhe vazio e as linhas. As opções entram pelo armazenamento.
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "modelo/island_model.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

using Edge = SurfaceScene::Edge;

class TesteEntalhes : public QObject {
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
        IslandPart *entalhe(int lugar) { return modelo.notch(lugar); }

        // Os lugares das superfícies da ilha na cena, da esquerda para a direita (-1: sem entalhe).
        QList<int> lugares() const
        {
            QList<int> lista;
            for (const SurfaceScene &superficie : modelo.surfaces())
                if (superficie.role == SurfaceScene::Island)
                    lista.append(superficie.notch);
            return lista;
        }
        QList<SurfaceScene> faixas() const
        {
            QList<SurfaceScene> lista;
            for (const SurfaceScene &superficie : modelo.surfaces())
                if (superficie.role == SurfaceScene::Reserve)
                    lista.append(superficie);
            return lista;
        }
        int reservado() const { return faixas().value(0).exclusiveZone; }
    };
    QString arquivoNovo()
    {
        const QString arquivo = m_pasta.filePath(QStringLiteral("ilharc"));
        QFile::remove(arquivo);
        return arquivo;
    }

private slots:
    void semEntalhesACenaEADeAntes()
    {
        Ilha ilha(arquivoNovo());
        QCOMPARE(ilha.lugares(), QList<int>{-1});
        QCOMPARE(ilha.modelo.notchCount(), 0);
    }

    // Mod, NotchPlaces: um no meio, dois nos cantos, ou três.
    void cadaEscolhaPoeOsEntalhesNosSeusLugares_data()
    {
        QTest::addColumn<int>("escolha");
        QTest::addColumn<QList<int>>("lugares");
        QTest::newRow("meio") << 1 << QList<int>{1};
        QTest::newRow("cantos") << 2 << QList<int>{0, 2};
        QTest::newRow("três") << 3 << QList<int>{0, 1, 2};
    }
    void cadaEscolhaPoeOsEntalhesNosSeusLugares()
    {
        QFETCH(int, escolha);
        QFETCH(QList<int>, lugares);
        Ilha ilha(arquivoNovo());
        QSignalSpy mudou(&ilha.modelo, &IslandModel::sceneChanged);
        ilha.opcao("islandPillNotches", escolha);
        QCOMPARE(mudou.count(), 1);
        QCOMPARE(ilha.lugares(), lugares);
    }

    void cadaEntalheEUmaSuperficieColadaABordaDeCimaEOsDosLadosAoCanto()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandPillNotches", 3);
        const QList<SurfaceScene> cena = ilha.modelo.surfaces();
        QCOMPARE(cena.size(), 4); // três entalhes e a faixa exclusiva do topo
        QCOMPARE(cena[0].anchors, Edge::Top | Edge::Left);
        QCOMPARE(cena[1].anchors, int(Edge::Top));
        QCOMPARE(cena[3].role, SurfaceScene::Reserve);
        QCOMPARE(cena[3].exclusiveZone, 30);
        QCOMPARE(cena[2].anchors, Edge::Top | Edge::Right);
        // Os entalhes ficam dentro da faixa da reserva: ignoram as zonas (com 0 desceriam para baixo dela).
        for (const SurfaceScene &entalhe : cena.mid(0, 3)) {
            QCOMPARE(entalhe.role, SurfaceScene::Island);
            QCOMPARE(entalhe.exclusiveZone, -1);
            QVERIFY(entalhe.takesInput);
        }
        QVERIFY(!cena[3].takesInput);
    }

    void osEstilosIlhaEFixoGuardamCadaUmASuaEscolha()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandPillNotches", 1);
        ilha.opcao("islandNotches", 3);
        QCOMPARE(ilha.lugares(), QList<int>{1});
        ilha.opcao("islandBar", 2);
        QCOMPARE(ilha.lugares(), (QList<int>{0, 1, 2}));
        ilha.opcao("islandBar", 0);
        QCOMPARE(ilha.lugares(), QList<int>{1});
        // A Barra nunca tem entalhes.
        ilha.opcao("islandBar", 1);
        QCOMPARE(ilha.lugares(), QList<int>{-1});
        QCOMPARE(ilha.modelo.notchCount(), 0);
    }

    // Mod, SetAppBarPosition (linha 102950): com entalhes a faixa é a altura da pílula, sem a
    // distância da borda. As zonas de superfícies diferentes se somam, então só uma reserva.
    void comTresEntalhesNoFixoAFaixaTemAAlturaDeUmaSoIlha()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandBar", 2);
        ilha.opcao("islandNotches", 3);
        QCOMPARE(ilha.faixas().size(), 1);
        const SurfaceScene faixa = ilha.faixas().first();
        QCOMPARE(faixa.exclusiveZone, 30);
        QCOMPARE(faixa.size, QSize(0, 30));
        QCOMPARE(faixa.anchors, Edge::Top | Edge::Left | Edge::Right);
        QCOMPARE(faixa.exclusiveEdge, int(Edge::Top));
        QVERIFY(!faixa.takesInput);
        // Os entalhes ficam dentro da faixa e não reservam nada.
        QCOMPARE(ilha.lugares(), (QList<int>{0, 1, 2}));
        for (const SurfaceScene &superficie : ilha.modelo.surfaces())
            if (superficie.role == SurfaceScene::Island)
                QCOMPARE(superficie.exclusiveZone, -1);
    }

    void aFaixaSegueAAlturaDaPilulaComESemEntalhes()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandBar", 2);
        ilha.opcao("islandNotches", 3);
        QSignalSpy mudou(&ilha.modelo, &IslandModel::sceneChanged);
        ilha.opcao("islandPillHeight", 130);
        QVERIFY(mudou.count() >= 1);
        QCOMPARE(ilha.reservado(), 39);
        // Sem entalhes: a pílula mais a distância da borda dos dois lados.
        ilha.opcao("islandNotches", 0);
        QCOMPARE(ilha.reservado(), 39 + 12);
    }

    // Mod (linha 102955): a faixa vale enquanto algum entalhe não é linha.
    void aFaixaDosEntalhesValeEnquantoAlgumEstaAberto()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandBar", 2);
        ilha.opcao("islandNotches", 3);
        ilha.opcao("islandNotchEach", 1);
        ilha.entalhe(0)->clickArrow();
        ilha.entalhe(1)->clickArrow();
        QCOMPARE(ilha.reservado(), 30);
        QSignalSpy mudou(&ilha.modelo, &IslandModel::sceneChanged);
        ilha.entalhe(2)->clickArrow();
        QCOMPARE(mudou.count(), 1);
        QCOMPARE(ilha.reservado(), 0);
        ilha.entalhe(1)->clickLine();
        QCOMPARE(ilha.reservado(), 30);
        ilha.opcao("islandAutoHide", 1);
        QCOMPARE(ilha.reservado(), 0);
    }

    // Mod, DefaultNotchSide e NotchOfGroup: o relógio fica no meio; com dois entalhes, o que é
    // do meio vai para o da esquerda; com um, tudo fica nele.
    void oRelogioFicaNoEntalheDoMeioOuNoDaEsquerdaComDois()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandPillNotches", 3);
        QVERIFY(!ilha.entalhe(0)->hasClock());
        QVERIFY(ilha.entalhe(1)->hasClock());
        QVERIFY(!ilha.entalhe(2)->hasClock());
        QVERIFY(ilha.entalhe(0)->empty());
        QVERIFY(!ilha.entalhe(1)->empty());
        ilha.opcao("islandPillNotches", 2);
        QVERIFY(ilha.entalhe(0)->hasClock());
        QVERIFY(ilha.entalhe(2)->empty());
        ilha.opcao("islandPillNotches", 1);
        QVERIFY(ilha.entalhe(1)->hasClock());
    }

    // Mod, LoadNotchSides: um algarismo por grupo; o relógio é o sexto e o sino o sétimo.
    void cadaItemVaiParaOEntalheGuardado()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandPillNotches", 3);
        QSignalSpy mudou(ilha.entalhe(2), &IslandPart::notchChanged);
        ilha.opcao("islandNotchSides", QStringLiteral("0000021"));
        QVERIFY(mudou.count() >= 1);
        QVERIFY(ilha.entalhe(2)->hasClock());
        QVERIFY(ilha.entalhe(1)->empty());
        // Com dois entalhes o da direita continua sendo o da direita.
        ilha.opcao("islandPillNotches", 2);
        QVERIFY(ilha.entalhe(2)->hasClock());
        QVERIFY(ilha.entalhe(0)->empty());
        // Um algarismo inválido vale o padrão do grupo: o meio.
        ilha.opcao("islandPillNotches", 3);
        ilha.opcao("islandNotchSides", QStringLiteral("00000x1"));
        QVERIFY(ilha.entalhe(1)->hasClock());
    }

    // Mod, HasNotchArrow: os entalhes que escondem juntos têm uma só seta, no do sino; cada
    // um por si, uma em cada.
    void aSetaFicaNoEntalheDoSinoOuEmTodosQuandoCadaUmEscondeSozinho()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandPillNotches", 3);
        QVERIFY(!ilha.entalhe(0)->hasArrow());
        QVERIFY(ilha.entalhe(1)->hasArrow());
        QVERIFY(!ilha.entalhe(2)->hasArrow());
        ilha.opcao("islandNotchSides", QStringLiteral("0000012")); // o sino à direita
        QVERIFY(!ilha.entalhe(1)->hasArrow());
        QVERIFY(ilha.entalhe(2)->hasArrow());
        ilha.opcao("islandNotchEach", 1);
        for (int lugar = 0; lugar < 3; ++lugar)
            QVERIFY(ilha.entalhe(lugar)->hasArrow());
    }

    void oEntalheVazioDesapareceComAOpcaoEVoltaQuandoUmItemChega()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandBar", 2);
        ilha.opcao("islandNotches", 3);
        QCOMPARE(ilha.lugares(), (QList<int>{0, 1, 2})); // desligada: o vazio fica, pequeno
        QSignalSpy mudou(&ilha.modelo, &IslandModel::sceneChanged);
        ilha.opcao("islandNotchHideEmpty", 1);
        QCOMPARE(mudou.count(), 1);
        QCOMPARE(ilha.lugares(), QList<int>{1});
        // A faixa reservada continua igual.
        QCOMPARE(ilha.reservado(), 30);
        // O relógio vai para a direita: esse entalhe volta, e o do meio fica vazio e some.
        ilha.opcao("islandNotchSides", QStringLiteral("0000021"));
        QCOMPARE(ilha.lugares(), QList<int>{2});
        QVERIFY(ilha.entalhe(1)->gone());
        ilha.opcao("islandNotchHideEmpty", 0);
        QCOMPARE(ilha.lugares(), (QList<int>{0, 1, 2}));
    }

    // Mod, DefaultNotchSide: o volume (quarto grupo) fica à direita quando nada foi guardado.
    void oVolumeFicaNoEntalheDaDireitaOuNoGuardado()
    {
        Ilha ilha(arquivoNovo());
        ilha.modelo.sound()->setState(SoundState{true, 0.5});
        ilha.opcao("islandPillNotches", 3);
        QVERIFY(ilha.entalhe(2)->hasVolume());
        QVERIFY(!ilha.entalhe(1)->hasVolume());
        QVERIFY(!ilha.entalhe(2)->empty());
        QVERIFY(ilha.entalhe(0)->empty());
        ilha.opcao("islandPillNotches", 1);
        QVERIFY(ilha.entalhe(1)->hasVolume());
        ilha.opcao("islandPillNotches", 3);
        ilha.opcao("islandNotchSides", QStringLiteral("0000"));
        QVERIFY(ilha.entalhe(0)->hasVolume());
        QVERIFY(!ilha.entalhe(0)->empty());
        QVERIFY(ilha.entalhe(2)->empty());
    }

    // O volume é um item como o relógio: o entalhe que só tem ele some quando o volume sai
    // (sem servidor de som, ou a opção desligada) e volta quando ele chega.
    void oEntalheDoVolumeSomeSemOVolumeEVoltaComEle()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandPillNotches", 3);
        ilha.opcao("islandNotchHideEmpty", 1);
        QCOMPARE(ilha.lugares(), QList<int>{1});
        QSignalSpy mudou(&ilha.modelo, &IslandModel::sceneChanged);
        ilha.modelo.sound()->setState(SoundState{true, 0.5});
        QCOMPARE(mudou.count(), 1);
        QCOMPARE(ilha.lugares(), (QList<int>{1, 2}));
        // Mudar o volume não refaz a cena.
        ilha.modelo.sound()->setState(SoundState{true, 0.6});
        QCOMPARE(mudou.count(), 1);
        // O painel de som aberto fecha com o entalhe que some.
        ilha.modelo.clickItem(QStringLiteral("volume"), 20);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("sound"));
        ilha.opcao("islandVolume", 0);
        QCOMPARE(ilha.lugares(), QList<int>{1});
        QVERIFY(ilha.modelo.openPanel().isEmpty());
    }

    // O que está tocando (o oitavo grupo do mod) fica no meio quando nada foi guardado; o
    // entalhe que só tem ele não está vazio enquanto ele aparece, e o painel sai dele.
    void oQueEstaTocandoTemSeuEntalheESeuPainel()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandPillNotches", 3);
        QVERIFY(ilha.entalhe(1)->hasMedia());
        ilha.opcao("islandNotchSides", QStringLiteral("00020110"));
        QVERIFY(ilha.entalhe(0)->hasMedia());
        QVERIFY(!ilha.entalhe(1)->hasMedia());
        QVERIFY(ilha.entalhe(0)->empty());
        MediaPlayer tocando;
        tocando.id = QStringLiteral("um");
        tocando.status = MediaPlayer::Playing;
        ilha.modelo.media()->setState(MediaState{{tocando}});
        QVERIFY(!ilha.entalhe(0)->empty());
        ilha.modelo.clickItem(QStringLiteral("media"), 20);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("media"));
        QCOMPARE(ilha.modelo.panelPart(), ilha.entalhe(0));
    }

    // O painel sai de trás do entalhe do item clicado, e fica nele enquanto fecha.
    void oPainelDeSomSaiDoEntalheDoVolume()
    {
        Ilha ilha(arquivoNovo());
        ilha.modelo.sound()->setState(SoundState{true, 0.5});
        ilha.opcao("islandPillNotches", 3);
        QCOMPARE(ilha.modelo.panelPart(), ilha.entalhe(1));
        QSignalSpy mudou(&ilha.modelo, &IslandModel::sceneChanged);
        ilha.modelo.clickItem(QStringLiteral("volume"), 20);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("sound"));
        QCOMPARE(ilha.modelo.panelPart(), ilha.entalhe(2));
        QCOMPARE(mudou.count(), 1);
        ilha.modelo.closePanel();
        QCOMPARE(ilha.modelo.panelPart(), ilha.entalhe(2));
        ilha.modelo.clickItem(QStringLiteral("clock"), 20);
        QCOMPARE(ilha.modelo.panelPart(), ilha.entalhe(1));
    }

    // Mod, HasNotchArrow: com o entalhe do sino escondido, a seta vai para o primeiro com itens.
    void comOEntalheDoSinoEscondidoASetaVaiParaOPrimeiroComItens()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandPillNotches", 3);
        ilha.opcao("islandNotchSides", QStringLiteral("0000021")); // relógio à direita, sino no meio
        QVERIFY(ilha.entalhe(1)->hasArrow());
        QVERIFY(!ilha.entalhe(2)->hasArrow());
        ilha.opcao("islandNotchHideEmpty", 1);
        QVERIFY(ilha.entalhe(2)->hasArrow());
    }

    // Mod, NotchGoneWanted: a linha do entalhe do sino é o único caminho de volta dos que
    // escondem juntos, então ele não some enquanto é linha.
    void oEntalheDoSinoVazioNaoSomeEnquantoELinha()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandPillNotches", 3);
        ilha.opcao("islandNotchSides", QStringLiteral("0000021"));
        ilha.opcao("islandNotchHideEmpty", 1);
        QCOMPARE(ilha.lugares(), QList<int>{2});
        ilha.entalhe(2)->clickArrow();
        QCOMPARE(ilha.lugares(), (QList<int>{1, 2}));
        ilha.entalhe(1)->clickLine();
        QCOMPARE(ilha.lugares(), QList<int>{2});
        QVERIFY(!ilha.entalhe(2)->minimized());
    }

    // O botão direito mostra a engrenagem sob o entalhe; enquanto ela aparece ele não some.
    void oEntalheVazioComAEngrenagemAMostraNaoSome()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandPillNotches", 3);
        ilha.entalhe(0)->showGear();
        ilha.opcao("islandNotchHideEmpty", 1);
        QCOMPARE(ilha.lugares(), (QList<int>{0, 1}));
        ilha.entalhe(0)->hideGear();
        // Esmaecendo, ainda à mostra (mod: m_gearShownAt até kGearBubbleOut, 106859 e 112467).
        ilha.modelo.advanceTime(0.24);
        QCOMPARE(ilha.lugares(), (QList<int>{0, 1}));
        ilha.modelo.advanceTime(0.01);
        QCOMPARE(ilha.lugares(), QList<int>{1});
    }

    // Mod, SetMinimized (linha 112603): os entalhes viram linha e voltam juntos.
    void osEntalhesViramLinhaEVoltamJuntos()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandPillNotches", 3);
        QSignalSpy esquerda(ilha.entalhe(0), &IslandPart::minimizedChanged);
        ilha.entalhe(1)->clickArrow();
        QCOMPARE(esquerda.count(), 1);
        for (int lugar = 0; lugar < 3; ++lugar)
            QVERIFY(ilha.entalhe(lugar)->minimized());
        // A linha de qualquer um traz todos de volta.
        ilha.entalhe(2)->clickLine();
        for (int lugar = 0; lugar < 3; ++lugar)
            QVERIFY(!ilha.entalhe(lugar)->minimized());
    }

    void comAOpcaoCadaEntalheViraLinhaSozinho()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandPillNotches", 3);
        ilha.opcao("islandNotchEach", 1);
        ilha.entalhe(0)->clickArrow();
        QVERIFY(ilha.entalhe(0)->minimized());
        QVERIFY(!ilha.entalhe(1)->minimized());
        QVERIFY(!ilha.entalhe(2)->minimized());
        ilha.entalhe(0)->clickLine();
        QVERIFY(!ilha.entalhe(0)->minimized());
    }

    // Ao voltarem a esconder juntos, todos ficam como o entalhe do sino.
    void aoVoltarAEsconderJuntosTodosFicamComoOEntalheDoSino()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandPillNotches", 3);
        ilha.opcao("islandNotchEach", 1);
        ilha.entalhe(0)->clickArrow();
        ilha.opcao("islandNotchEach", 0);
        for (int lugar = 0; lugar < 3; ++lugar)
            QVERIFY(!ilha.entalhe(lugar)->minimized());
        ilha.opcao("islandNotchEach", 1);
        ilha.entalhe(1)->clickArrow();
        ilha.opcao("islandNotchEach", 0);
        for (int lugar = 0; lugar < 3; ++lugar)
            QVERIFY(ilha.entalhe(lugar)->minimized());
    }

    // O entalhe vazio do sino some quando a sua linha abre a ilha, e a superfície que sai da
    // tela pode não avisar a saída do mouse: ele não pode segurar os outros para sempre.
    void oEntalheQueSomeSobOMouseNaoSeguraOsOutros()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandPillNotches", 3);
        ilha.opcao("islandNotchSides", QStringLiteral("0000021")); // relógio à direita, sino no meio
        ilha.opcao("islandNotchHideEmpty", 1);
        ilha.opcao("islandAutoHide", 1);
        ilha.modelo.advanceTime(0.8);
        QCOMPARE(ilha.lugares(), (QList<int>{1, 2}));
        ilha.entalhe(1)->setPointerOnLine(true);
        QVERIFY(!ilha.entalhe(2)->minimized());
        QCOMPARE(ilha.lugares(), QList<int>{2});
        ilha.modelo.advanceTime(0.8);
        QVERIFY(ilha.entalhe(2)->minimized());
    }

    // Escondendo juntos, uma só espera olha todos: o mouse em um entalhe segura os outros.
    void oMouseEmUmEntalheMantemTodosAbertosQuandoEscondemJuntos()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandPillNotches", 3);
        ilha.opcao("islandAutoHide", 1);
        ilha.entalhe(2)->setPointerOnPill(true);
        ilha.modelo.advanceTime(5);
        for (int lugar = 0; lugar < 3; ++lugar)
            QVERIFY(!ilha.entalhe(lugar)->minimized());
        ilha.entalhe(2)->setPointerOnPill(false);
        ilha.modelo.advanceTime(0.7);
        QVERIFY(!ilha.entalhe(0)->minimized());
        ilha.modelo.advanceTime(0.1); // a espera padrão: 0,8 s
        for (int lugar = 0; lugar < 3; ++lugar)
            QVERIFY(ilha.entalhe(lugar)->minimized());
        // O mouse na linha de um deles abre todos.
        ilha.entalhe(0)->setPointerOnLine(true);
        for (int lugar = 0; lugar < 3; ++lugar)
            QVERIFY(!ilha.entalhe(lugar)->minimized());
    }

    void cadaUmPorSiOMouseSoSeguraOSeuEntalhe()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandPillNotches", 3);
        ilha.opcao("islandNotchEach", 1);
        ilha.opcao("islandAutoHide", 1);
        ilha.entalhe(2)->setPointerOnPill(true);
        ilha.modelo.advanceTime(0.8);
        QVERIFY(ilha.entalhe(0)->minimized());
        QVERIFY(ilha.entalhe(1)->minimized());
        QVERIFY(!ilha.entalhe(2)->minimized());
    }

    // A seta que mantém aberta: o alfinete de um vale para todos os que escondem juntos.
    void aSetaQueMantemAbertaSeguraTodosOsEntalhes()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandPillNotches", 3);
        ilha.opcao("islandAutoHide", 1);
        ilha.opcao("islandArrowPins", 1);
        ilha.entalhe(1)->clickArrow();
        QVERIFY(ilha.entalhe(1)->keptOpen());
        ilha.modelo.advanceTime(5);
        for (int lugar = 0; lugar < 3; ++lugar)
            QVERIFY(!ilha.entalhe(lugar)->minimized());
        ilha.entalhe(1)->clickArrow();
        QVERIFY(!ilha.entalhe(1)->keptOpen());
        ilha.modelo.advanceTime(0.8);
        QVERIFY(ilha.entalhe(0)->minimized());
    }

    // Mod, LineOpens (linha 73620) e islandNotchOpen: 0 todas, 1 esquerda, 2 meio, 3 direita.
    void soALinhaDoEntalheEscolhidoAbreAIlha()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandPillNotches", 3);
        for (int lugar = 0; lugar < 3; ++lugar)
            QVERIFY(ilha.entalhe(lugar)->lineOpens());
        QSignalSpy mudou(ilha.entalhe(0), &IslandPart::notchChanged);
        ilha.opcao("islandNotchOpen", 3);
        QVERIFY(mudou.count() >= 1);
        QVERIFY(!ilha.entalhe(0)->lineOpens());
        QVERIFY(!ilha.entalhe(1)->lineOpens());
        QVERIFY(ilha.entalhe(2)->lineOpens());

        ilha.opcao("islandAutoHide", 1);
        ilha.modelo.advanceTime(0.8);
        QVERIFY(ilha.entalhe(0)->minimized());
        // As outras linhas não abrem nem crescem, por mouse ou por clique.
        ilha.entalhe(0)->setPointerOnLine(true);
        QVERIFY(!ilha.entalhe(0)->lineGrown());
        ilha.entalhe(0)->clickLine();
        QVERIFY(ilha.entalhe(0)->minimized());
        ilha.entalhe(2)->setPointerOnLine(true);
        for (int lugar = 0; lugar < 3; ++lugar)
            QVERIFY(!ilha.entalhe(lugar)->minimized());
    }

    void seOEntalheEscolhidoNaoExisteTodasAsLinhasAbrem()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandPillNotches", 2);
        ilha.opcao("islandNotchOpen", 2); // o do meio, que não existe com dois
        QVERIFY(ilha.entalhe(0)->lineOpens());
        QVERIFY(ilha.entalhe(2)->lineOpens());
        ilha.opcao("islandNotchOpen", 1);
        QVERIFY(ilha.entalhe(0)->lineOpens());
        QVERIFY(!ilha.entalhe(2)->lineOpens());
    }

    // O painel sai do entalhe do relógio: aberto, segura os entalhes; o entalhe virando
    // linha o fecha, e o painel que abre leva a engrenagem desse entalhe.
    void oPainelDoRelogioSaiDoEntalheDele()
    {
        Ilha ilha(arquivoNovo());
        QCOMPARE(ilha.modelo.panelPart(), &ilha.modelo);
        ilha.opcao("islandPillNotches", 2);
        QCOMPARE(ilha.modelo.panelPart(), ilha.entalhe(0));
        ilha.opcao("islandAutoHide", 1);
        ilha.entalhe(0)->showGear();
        ilha.modelo.clickItem(QStringLiteral("clock"), 20);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("calendar"));
        QVERIFY(!ilha.entalhe(0)->gearVisible());
        ilha.modelo.advanceTime(5);
        QVERIFY(!ilha.entalhe(0)->minimized());
        QVERIFY(!ilha.entalhe(2)->minimized());
        // A engrenagem de outro entalhe não fecha o painel (mod: ShowGearBubble, 111834-111845).
        ilha.entalhe(2)->showGear();
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("calendar"));
        ilha.entalhe(2)->hideGear();
        ilha.opcao("islandArrowPins", 0);
        ilha.entalhe(0)->clickArrow();
        QVERIFY(ilha.entalhe(0)->minimized());
        QCOMPARE(ilha.modelo.openPanel(), QString());
    }

    // O atalho de teclado minimiza e restaura todos os entalhes, mesmo os que escondem sozinhos.
    void oAtalhoMinimizaERestauraTodosOsEntalhes()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandPillNotches", 3);
        ilha.opcao("islandNotchEach", 1);
        ilha.entalhe(0)->clickArrow();
        ilha.modelo.toggleMinimized();
        for (int lugar = 0; lugar < 3; ++lugar)
            QVERIFY(ilha.entalhe(lugar)->minimized());
        ilha.modelo.toggleMinimized();
        for (int lugar = 0; lugar < 3; ++lugar)
            QVERIFY(!ilha.entalhe(lugar)->minimized());
    }

    // A opacidade da linha e o apagar depois de um tempo valem para a linha de cada entalhe.
    void aLinhaDeCadaEntalheTemAOpacidadeEscolhidaEApagaSozinha()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandPillNotches", 3);
        ilha.opcao("islandNotchEach", 1);
        ilha.opcao("islandLineOpacity", 50);
        ilha.opcao("islandLineFade", 1); // 30 s
        ilha.entalhe(0)->clickArrow();
        QCOMPARE(ilha.entalhe(0)->lineOpacity(), 0.5);
        QSignalSpy apagou(ilha.entalhe(0), &IslandPart::lineOpacityChanged);
        ilha.modelo.advanceTime(30);
        QCOMPARE(apagou.count(), 1);
        QCOMPARE(ilha.entalhe(0)->lineOpacity(), 0.0);
        QVERIFY(!ilha.entalhe(1)->lineFaded());
        // O mouse traz a linha apagada de volta.
        ilha.entalhe(0)->setPointerOnLine(true);
        QCOMPARE(ilha.entalhe(0)->lineOpacity(), 0.5);
    }

    // Com um aplicativo em tela cheia a ilha se afasta: nada fica aberto sob os entalhes.
    void emTelaCheiaAEngrenagemDoEntalheSome()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandPillNotches", 3);
        ilha.entalhe(2)->showGear();
        ilha.modelo.setFullscreen(true);
        QVERIFY(ilha.modelo.away());
        QVERIFY(!ilha.entalhe(2)->gearVisible());
    }

    // Catálogo: "Quando esconder" não vale com os entalhes; eles escondem com o mouse longe.
    void comEntalhesAIlhaEscondeComOMouseLongeMesmoComARegraDaJanela()
    {
        Ilha ilha(arquivoNovo());
        ilha.modelo.setWindowStateAvailable(true);
        ilha.opcao("islandPillNotches", 3);
        ilha.opcao("islandAutoHide", 1);
        ilha.opcao("islandHideWhen", 1); // só com janela maximizada, que não há
        ilha.modelo.advanceTime(0.8);
        QVERIFY(ilha.entalhe(1)->minimized());
    }

    // Mod, NotchRadius e NotchShoulder, para a pílula de 30: um quarto da altura (7,5) vezes
    // a curva vezes 1,5 e, na curva ao lado, vezes o quadrado disso.
    void asCurvasSeguemAFormulaDoMod_data()
    {
        QTest::addColumn<int>("curva");
        QTest::addColumn<int>("raio");
        QTest::addColumn<int>("aoLado");
        QTest::newRow("0%") << 0 << 0 << 0;
        QTest::newRow("75% (padrão)") << 75 << 8 << 9;    // 8,4375 e 9,49
        QTest::newRow("100%") << 100 << 11 << 17;         // 11,25 e 16,875
        QTest::newRow("200%") << 200 << 23 << 68;         // 22,5 e 67,5
    }
    void asCurvasSeguemAFormulaDoMod()
    {
        QFETCH(int, curva);
        QFETCH(int, raio);
        QFETCH(int, aoLado);
        Ilha ilha(arquivoNovo());
        if (curva != 75)
            ilha.opcao("islandNotchCurve", curva);
        QCOMPARE(ilha.modelo.notchRadius(), raio);
        QCOMPARE(ilha.modelo.notchShoulder(), aoLado);
    }

    // O corpo mais longo de um entalhe (mod: NotchBodyMax, 106799): até quase tocar o vizinho, a 8 de
    // distância (kNotchTouchGap, 14804), com a curva de cada lado (9 a 75%).
    void oCorpoParaAntesDoVizinho()
    {
        Ilha ilha(arquivoNovo());
        QCOMPARE(ilha.modelo.notchShoulder(), 9);
        // Um só: a tela menos as curvas dos dois lados e a distância deles à borda.
        ilha.opcao("islandPillNotches", 1);
        QCOMPARE(ilha.modelo.notchBodyMax(1, 1000, 8), 1000.0 - 18 - 16);
        // Dois, nos cantos: o que o outro toma da sua parte (até metade) sobra.
        ilha.opcao("islandPillNotches", 2);
        ilha.modelo.setNotchWanted(2, 300);
        QCOMPARE(ilha.modelo.notchBodyMax(0, 1000, 8), 1000.0 - 18 - 8 - 300);
        ilha.modelo.setNotchWanted(2, 900);
        QCOMPARE(ilha.modelo.notchBodyMax(0, 1000, 8), (1000.0 - 18 - 8) / 2);
        // O que o vizinho quer vale por inteiro, também sem caber: não depende do que ele mostra.
        ilha.modelo.setNotchWanted(0, 5000);
        QCOMPARE(ilha.modelo.notchBodyMax(2, 1000, 8), (1000.0 - 18 - 8) / 2);
        // Três: o do meio fica entre o que os lados precisam (até um terço); os lados, no que sobra.
        ilha.opcao("islandPillNotches", 3);
        ilha.modelo.setNotchWanted(0, 200);
        ilha.modelo.setNotchWanted(1, 100);
        ilha.modelo.setNotchWanted(2, 700);
        const double todos = 1000.0 - 36 - 16;
        QCOMPARE(ilha.modelo.notchBodyMax(1, 1000, 8), todos - 2 * (todos / 3));
        QCOMPARE(ilha.modelo.notchBodyMax(0, 1000, 8), (1000.0 - 100) / 2 - 18 - 8);
        // Sem espaço nenhum, nada negativo.
        QCOMPARE(ilha.modelo.notchBodyMax(0, 10, 8), 0.0);
    }
};

ILHA_TEST_MAIN(TesteEntalhes)
#include "teste_entalhes.moc"
