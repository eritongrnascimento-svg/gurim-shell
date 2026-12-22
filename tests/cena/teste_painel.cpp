// Os painéis na cena: qual abre, de onde, e quando fecha.
// Tempos do mod: kHoverOpenMs = 450 e kHoverCloseSeconds = 0,6 (linhas 28000 e 28003).
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "modelo/island_model.h"

#include <QSignalSpy>
#include <QTemporaryDir>

class TestePainel : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;

    QString arquivoNovo()
    {
        const QString arquivo = m_pasta.filePath(QStringLiteral("ilharc"));
        QFile::remove(arquivo);
        return arquivo;
    }

private slots:
    void semCliqueNaoHaPainel()
    {
        IslandModel modelo;
        QCOMPARE(modelo.openPanel(), QString());
    }

    void oCliqueNoRelogioAbreOCalendarioSobEle()
    {
        IslandModel modelo;
        QSignalSpy mudou(&modelo, &IslandModel::panelChanged);
        modelo.clickItem(QStringLiteral("clock"), 31.5);
        QCOMPARE(modelo.openPanel(), QStringLiteral("calendar"));
        QCOMPARE(modelo.panelAnchor(), 31.5);
        QCOMPARE(mudou.count(), 1);
    }

    void outroCliqueNoRelogioFechaOPainel()
    {
        IslandModel modelo;
        modelo.clickItem(QStringLiteral("clock"), 31.5);
        modelo.clickItem(QStringLiteral("clock"), 31.5);
        QCOMPARE(modelo.openPanel(), QString());
    }

    void umItemSemPainelNaoAbreNada()
    {
        IslandModel modelo;
        modelo.clickItem(QStringLiteral("arrow"), 80);
        QCOMPARE(modelo.openPanel(), QString());
    }

    // O clique fora e o Esc chegam ao modelo como um pedido para fechar.
    void fecharOPainel()
    {
        IslandModel modelo;
        modelo.clickItem(QStringLiteral("clock"), 31.5);
        modelo.closePanel();
        QCOMPARE(modelo.openPanel(), QString());
    }

    void comUmPainelAbertoAIlhaNaoViraLinha()
    {
        IslandModel modelo;
        modelo.setAutoHide(true);
        modelo.clickItem(QStringLiteral("clock"), 31.5);
        modelo.advanceTime(5);
        QVERIFY(!modelo.minimized());
        modelo.closePanel();
        modelo.advanceTime(0.8);
        QVERIFY(modelo.minimized());
    }

    void minimizarFechaOPainel()
    {
        IslandModel modelo;
        modelo.clickItem(QStringLiteral("clock"), 31.5);
        modelo.clickArrow();
        QVERIFY(modelo.minimized());
        QCOMPARE(modelo.openPanel(), QString());
    }

    void semAOpcaoOMouseParadoNoItemNaoAbreOPainel()
    {
        SettingsStore opcoes(arquivoNovo(), padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        modelo.hoverItem(QStringLiteral("clock"), 31.5);
        modelo.advanceTime(2);
        QCOMPARE(modelo.openPanel(), QString());
    }

    void comAOpcaoOMouseParadoNoItemAbreOPainel()
    {
        SettingsStore opcoes(arquivoNovo(), padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        opcoes.setValue(QStringLiteral("islandHoverOpen"), 1);

        modelo.setPointerOnPill(true);
        modelo.hoverItem(QStringLiteral("clock"), 31.5);
        modelo.advanceTime(0.4);
        QCOMPARE(modelo.openPanel(), QString());
        modelo.advanceTime(0.05);
        QCOMPARE(modelo.openPanel(), QStringLiteral("calendar"));
        QCOMPARE(modelo.panelAnchor(), 31.5);
        // Aberto pelo mouse, só o painel recebe cliques: o clique fora vai para a janela de baixo.
        QVERIFY(modelo.panelQuiet());
    }

    void oMouseQuePassaPeloItemNaoAbreOPainel()
    {
        IslandModel modelo;
        modelo.setHoverOpens(true);
        modelo.hoverItem(QStringLiteral("clock"), 31.5);
        modelo.advanceTime(0.3);
        modelo.hoverItem(QString(), 0);
        modelo.advanceTime(0.3);
        QCOMPARE(modelo.openPanel(), QString());
    }

    void oPainelAbertoPeloMouseFechaLogoDepoisQueEleSai()
    {
        IslandModel modelo;
        modelo.setHoverOpens(true);
        modelo.setPointerOnPill(true);
        modelo.hoverItem(QStringLiteral("clock"), 31.5);
        modelo.advanceTime(0.45);
        QCOMPARE(modelo.openPanel(), QStringLiteral("calendar"));

        // Da pílula para o painel: continua aberto.
        modelo.hoverItem(QString(), 0);
        modelo.setPointerOnPill(false);
        modelo.setProperty("pointerOnPanel", true);
        modelo.advanceTime(3);
        QCOMPARE(modelo.openPanel(), QStringLiteral("calendar"));

        modelo.setProperty("pointerOnPanel", false);
        modelo.advanceTime(0.5);
        QCOMPARE(modelo.openPanel(), QStringLiteral("calendar"));
        modelo.advanceTime(0.1);
        QCOMPARE(modelo.openPanel(), QString());
    }

    // Mod: depois de um clique nele, fica como um painel aberto por clique.
    void oPainelAbertoPeloMouseFicaDepoisDeUmCliqueNele()
    {
        IslandModel modelo;
        modelo.setHoverOpens(true);
        modelo.hoverItem(QStringLiteral("clock"), 31.5);
        modelo.advanceTime(0.45);
        modelo.pressPanel();
        QVERIFY(!modelo.panelQuiet());
        modelo.hoverItem(QString(), 0);
        modelo.advanceTime(3);
        QCOMPARE(modelo.openPanel(), QStringLiteral("calendar"));
    }

    // O mouse continua parado no relógio depois do clique que fechou o painel.
    void oPainelFechadoNaoReabreSozinhoComOMouseAindaNoItem()
    {
        IslandModel modelo;
        modelo.setHoverOpens(true);
        modelo.hoverItem(QStringLiteral("clock"), 31.5);
        modelo.clickItem(QStringLiteral("clock"), 31.5);
        modelo.clickItem(QStringLiteral("clock"), 31.5);
        modelo.advanceTime(1);
        QCOMPARE(modelo.openPanel(), QString());
        // Saindo e voltando, abre de novo.
        modelo.hoverItem(QString(), 0);
        modelo.hoverItem(QStringLiteral("clock"), 31.5);
        modelo.advanceTime(0.45);
        QCOMPARE(modelo.openPanel(), QStringLiteral("calendar"));
    }

    // Mod, AnchorPanel (117909): na Barra em pé o painel abre ao lado dela, para o meio da tela.
    void naBarraEmPeOsPaineisAbremParaOLado()
    {
        IslandModel modelo;
        modelo.setStyle(IslandModel::BarStyle);
        modelo.setBarSide(IslandModel::BarLeft);
        modelo.clickItem(QStringLiteral("clock"), 31.5);
        QCOMPARE(modelo.openPanel(), QStringLiteral("calendar"));
        QCOMPARE(modelo.panelSide(), int(SurfaceScene::Right));
        modelo.closePanel();
        modelo.setBarSide(IslandModel::BarRight);
        modelo.clickItem(QStringLiteral("clock"), 31.5);
        QCOMPARE(modelo.openPanel(), QStringLiteral("calendar"));
        QCOMPARE(modelo.panelSide(), int(SurfaceScene::Left));
        modelo.setBarSide(IslandModel::BarTop);
        QCOMPARE(modelo.panelSide(), int(SurfaceScene::Bottom));
    }

    // O painel que abre leva a engrenagem (mod: TogglePanel, 117986); o botão direito com o
    // painel aberto a mostra sem fechá-lo (ShowGearBubble, 111834-111845).
    void oPainelLevaAEngrenagemMasElaNaoFechaOPainel()
    {
        IslandModel modelo;
        modelo.showGear();
        modelo.clickItem(QStringLiteral("clock"), 31.5);
        QVERIFY(!modelo.gearVisible());
        modelo.showGear();
        QCOMPARE(modelo.openPanel(), QStringLiteral("calendar"));
        QVERIFY(modelo.gearVisible());
    }

    void oPainelAbertoPorCliqueNaoFechaQuandoOMouseSai()
    {
        IslandModel modelo;
        modelo.setHoverOpens(true);
        modelo.clickItem(QStringLiteral("clock"), 31.5);
        QVERIFY(!modelo.panelQuiet());
        modelo.advanceTime(3);
        QCOMPARE(modelo.openPanel(), QStringLiteral("calendar"));
    }
};

ILHA_TEST_MAIN(TestePainel)
#include "teste_painel.moc"
