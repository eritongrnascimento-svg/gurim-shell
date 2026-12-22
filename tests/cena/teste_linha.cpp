// A troca entre pílula e linha, vista na cena: tempo de espera, mouse, clique e seta.
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "modelo/island_model.h"

#include <QSignalSpy>
#include <QTemporaryDir>

class TesteLinha : public QObject {
    Q_OBJECT
private slots:
    void aIlhaComecaComoPilulaEFicaAbertaSemAOpcaoDeEsconder()
    {
        IslandModel modelo;
        QVERIFY(!modelo.minimized());
        modelo.advanceTime(60);
        QVERIFY(!modelo.minimized());
    }

    void viraLinhaDepoisDe8DecimosDeSegundoSemOMouse()
    {
        IslandModel modelo;
        modelo.setAutoHide(true);
        QSignalSpy mudou(&modelo, &IslandModel::minimizedChanged);
        modelo.advanceTime(0.7);
        QVERIFY(!modelo.minimized());
        modelo.advanceTime(0.1);
        QVERIFY(modelo.minimized());
        QCOMPARE(mudou.count(), 1);
    }

    void oTempoDeEsperaVemDaOpcaoEmDecimosDeSegundo()
    {
        IslandModel modelo;
        modelo.setAutoHide(true);
        modelo.setHideDelay(20);
        modelo.advanceTime(1.9);
        QVERIFY(!modelo.minimized());
        modelo.advanceTime(0.1);
        QVERIFY(modelo.minimized());
    }

    void oMouseNaPilulaSeguraAIlhaAbertaEAEsperaRecomecaQuandoEleSai()
    {
        IslandModel modelo;
        modelo.setAutoHide(true);
        modelo.advanceTime(0.5);
        modelo.setPointerOnPill(true);
        modelo.advanceTime(5);
        QVERIFY(!modelo.minimized());
        modelo.setPointerOnPill(false);
        modelo.advanceTime(0.5);
        QVERIFY(!modelo.minimized());
        modelo.advanceTime(0.3);
        QVERIFY(modelo.minimized());
    }

    void aLinhaVoltaASerPilulaQuandoOMouseChegaNela()
    {
        IslandModel modelo;
        modelo.setAutoHide(true);
        modelo.advanceTime(0.8);
        QVERIFY(modelo.minimized());
        modelo.setPointerOnLine(true);
        QVERIFY(!modelo.minimized());
        // Aberta enquanto o mouse não sai de onde a linha estava.
        modelo.advanceTime(5);
        QVERIFY(!modelo.minimized());
        modelo.setPointerOnLine(false);
        modelo.advanceTime(0.8);
        QVERIFY(modelo.minimized());
    }

    void comAOpcaoDeAbrirPorCliqueALinhaSoCresceSobOMouseEAbreAoClicar()
    {
        IslandModel modelo;
        modelo.setAutoHide(true);
        modelo.setLineOpensOnClick(true);
        modelo.advanceTime(0.8);
        QVERIFY(!modelo.lineGrown());
        QSignalSpy cresceu(&modelo, &IslandModel::lineGrownChanged);
        modelo.setPointerOnLine(true);
        QVERIFY(modelo.minimized());
        QVERIFY(modelo.lineGrown());
        QCOMPARE(cresceu.count(), 1);
        modelo.clickLine();
        QVERIFY(!modelo.minimized());
        QVERIFY(!modelo.lineGrown());
        // Aberta por clique, volta a esconder quando o mouse sai.
        modelo.setPointerOnLine(false);
        modelo.advanceTime(0.8);
        QVERIFY(modelo.minimized());
        QVERIFY(!modelo.lineGrown());
    }

    void aSetaMinimizaEALinhaSemAOpcaoDeEsconderSoAbreAoClicar()
    {
        IslandModel modelo;
        QVERIFY(!modelo.arrowKeepsOpen());
        modelo.setPointerOnPill(true);
        modelo.clickArrow();
        QVERIFY(modelo.minimized());
        modelo.setPointerOnPill(false);
        modelo.setPointerOnLine(true);
        QVERIFY(modelo.minimized());
        QVERIFY(modelo.lineGrown());
        modelo.clickLine();
        QVERIFY(!modelo.minimized());
        // Sem a opção de esconder, fica aberta depois que o mouse sai.
        modelo.setPointerOnLine(false);
        modelo.advanceTime(60);
        QVERIFY(!modelo.minimized());
    }

    void aSetaMinimizaComAOpcaoDeEsconderEOMouseNaLinhaTrazDeVolta()
    {
        IslandModel modelo;
        modelo.setAutoHide(true);
        modelo.setPointerOnPill(true);
        modelo.clickArrow();
        QVERIFY(modelo.minimized());
        modelo.setPointerOnPill(false);
        modelo.setPointerOnLine(true);
        QVERIFY(!modelo.minimized());
    }

    void aSetaPodeManterAIlhaAbertaAteOutroClique()
    {
        IslandModel modelo;
        modelo.setAutoHide(true);
        modelo.setArrowKeepsOpen(true);
        QVERIFY(modelo.arrowKeepsOpen());
        QVERIFY(!modelo.keptOpen());
        QSignalSpy seta(&modelo, &IslandModel::arrowChanged);
        modelo.clickArrow();
        QVERIFY(!modelo.minimized());
        QVERIFY(modelo.keptOpen());
        QCOMPARE(seta.count(), 1);
        modelo.advanceTime(60);
        QVERIFY(!modelo.minimized());
        modelo.clickArrow();
        QVERIFY(!modelo.keptOpen());
        modelo.advanceTime(0.7);
        QVERIFY(!modelo.minimized());
        modelo.advanceTime(0.1);
        QVERIFY(modelo.minimized());
    }

    // Mod: CheckAutoHide (103188-103199) só conta aviso, arrasto, painel aberto e o mouse na janela;
    // a engrenagem não segura a ilha, e a linha a deixa por cima (GearBubbleRect, 111922).
    void aEngrenagemNaoContaParaAIlhaEstarEmUsoEContinuaNaLinha()
    {
        IslandModel modelo;
        modelo.showGear();
        modelo.clickArrow();
        QVERIFY(modelo.minimized());
        QVERIFY(modelo.gearVisible());
        modelo.clickLine();
        modelo.setAutoHide(true);
        modelo.showGear();
        modelo.advanceTime(0.7); // menos que os 0,8 s de espera
        QVERIFY(!modelo.minimized());
        modelo.advanceTime(0.1);
        QVERIFY(modelo.minimized());
        QVERIFY(modelo.gearVisible()); // ainda tem 3,2 s dos 4
        modelo.advanceTime(3.1);
        QVERIFY(modelo.gearVisible());
        modelo.advanceTime(0.1);
        QVERIFY(!modelo.gearVisible());
    }

    // O mouse sobre a engrenagem está na janela: a ilha fica.
    void oMouseNaEngrenagemSegura()
    {
        IslandModel modelo;
        modelo.setAutoHide(true);
        modelo.showGear();
        modelo.setProperty("pointerOnGear", true);
        modelo.advanceTime(3);
        QVERIFY(!modelo.minimized());
        modelo.setProperty("pointerOnGear", false);
        modelo.advanceTime(0.8);
        QVERIFY(modelo.minimized());
        QVERIFY(modelo.gearVisible());
    }

    void asOpcoesDaLinhaVemDoArmazenamentoComAsChavesEOsPadroesDoMod()
    {
        QTemporaryDir pasta;
        SettingsStore opcoes(pasta.filePath(QStringLiteral("ilharc")), padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        // Padrões: não esconde sozinha, espera de 8 décimos, abre com o mouse, a seta minimiza.
        QCOMPARE(opcoes.value(QStringLiteral("islandAutoHide")), QVariant(0));
        QCOMPARE(opcoes.value(QStringLiteral("islandAutoHideDelay")), QVariant(8));
        QCOMPARE(opcoes.value(QStringLiteral("islandLineClick")), QVariant(0));
        QCOMPARE(opcoes.value(QStringLiteral("islandArrowPins")), QVariant(0));
        modelo.advanceTime(60);
        QVERIFY(!modelo.minimized());

        opcoes.setValue(QStringLiteral("islandAutoHide"), 1);
        opcoes.setValue(QStringLiteral("islandAutoHideDelay"), 20);
        opcoes.setValue(QStringLiteral("islandLineClick"), 1);
        modelo.advanceTime(1.9);
        QVERIFY(!modelo.minimized());
        modelo.advanceTime(0.1);
        QVERIFY(modelo.minimized());
        modelo.setPointerOnLine(true);
        QVERIFY(modelo.minimized());
        modelo.clickLine();

        opcoes.setValue(QStringLiteral("islandArrowPins"), 1);
        QVERIFY(modelo.arrowKeepsOpen());
    }

    void semAOpcaoDeEsconderASetaNaoMantemAbertaSoMinimiza()
    {
        IslandModel modelo;
        modelo.setArrowKeepsOpen(true);
        QVERIFY(!modelo.arrowKeepsOpen());
        modelo.clickArrow();
        QVERIFY(modelo.minimized());
    }

    void desligarAOpcaoTrazDeVoltaAQueEscondeuSozinhaENaoAQueOUsuarioMinimizou()
    {
        IslandModel modelo;
        modelo.setAutoHide(true);
        modelo.advanceTime(5);
        QVERIFY(modelo.minimized());
        modelo.setAutoHide(false);
        QVERIFY(!modelo.minimized());

        modelo.toggleMinimized();
        QVERIFY(modelo.minimized());
        modelo.setAutoHide(true);
        modelo.setAutoHide(false);
        QVERIFY(modelo.minimized());
    }
};

ILHA_TEST_MAIN(TesteLinha)
#include "teste_linha.moc"
