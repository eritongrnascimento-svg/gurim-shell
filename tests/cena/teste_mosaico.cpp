// O mosaico do KWin no lugar do komorebi (issue 86), no modelo, com a fonte simulada: o layout e as
// áreas de trabalho de cada monitor na pílula (mod: PillGroup::KomorebiLayout, 105986), o menu que
// troca o layout (KomorebiPanel, 65320), a seção dos botões (ControlId::Komorebi, 88637) e as cinco
// opções, que deixam de ser esmaecidas (catálogo). Nenhum KWin é tocado.
#include "aplicativo/options_binding.h"
#include "aplicativo/window_state_binding.h"
#include "apoio/fake_window_state.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "catalogo/options_catalog.h"
#include "modelo/island_model.h"

#include <QSignalSpy>
#include <QTemporaryDir>

namespace {
const QRect kMonitor1(0, 0, 1920, 1080);
const QRect kMonitor2(1920, 0, 1280, 720);

TilingMonitor monitor(const QRect &geometria, const QString &nome, const QString &layout, const QString &atual = QStringLiteral("a"))
{
    TilingMonitor m;
    m.screen = nome;
    m.geometry = geometria;
    m.layout = layout;
    m.current = atual;
    m.desktops = {{QStringLiteral("a"), QStringLiteral("Principal"), true},
                  {QStringLiteral("b"), QString(), false},
                  {QStringLiteral("c"), QStringLiteral("Três"), true}};
    return m;
}
}

class TesteMosaico : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;

    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        explicit Ilha(const QString &arquivo) : opcoes(arquivo, padroesDoMod())
        {
            bindOptions(opcoes, modelo);
            opcoes.setValue(QStringLiteral("islandNetwork"), 0);
            opcoes.setValue(QStringLiteral("islandVolume"), 0);
        }
    };
    QString arquivoNovo()
    {
        static int n = 0;
        return m_pasta.filePath(QStringLiteral("ilharc%1").arg(++n));
    }
    QVariantMap linha(const QVariantList &linhas, const char *id)
    {
        for (const QVariant &l : linhas)
            if (l.toMap().value(QStringLiteral("id")).toString() == QLatin1String(id))
                return l.toMap();
        return {};
    }

private slots:
    // Mod 101408: o item só vem com a opção e o monitor no relato do KWin.
    void oLayoutEntraComAOpcaoENoMonitorQueOKWinRelata()
    {
        Ilha ilha(arquivoNovo());
        FakeWindowState janelas;
        WindowStateBinding ligacao(janelas, ilha.modelo);
        ligacao.setIslandPlace(kMonitor1, QRect(860, 6, 200, 30));
        ilha.opcoes.setValue(QStringLiteral("islandKomorebiLayout"), 1);
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock"})); // o KWin ainda não disse

        janelas.setTilingMonitors({monitor(kMonitor1, QStringLiteral("DP-1"), QStringLiteral("Grid"))});
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock", "tiling"}));
        QCOMPARE(ilha.modelo.tiling()->layoutName(), QStringLiteral("Grade"));
        QCOMPARE(ilha.modelo.tiling()->layoutIcon(), int(TilingModel::Grid));
        QCOMPARE(ilha.modelo.tiling()->tip(), QStringLiteral("KWin · Grade"));

        // Sem a opção, o item sai; o monitor de outro lugar não é o desta ilha.
        ilha.opcoes.setValue(QStringLiteral("islandKomorebiLayout"), 0);
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock"}));
        ilha.opcoes.setValue(QStringLiteral("islandKomorebiLayout"), 1);
        janelas.setTilingMonitors({monitor(kMonitor2, QStringLiteral("HDMI-1"), QStringLiteral("Grid"))});
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock"}));
        // O KWin sem o mosaico (o script respondeu sem `mosaic`): nada.
        janelas.setTilingMonitors({monitor(kMonitor1, QStringLiteral("DP-1"), QStringLiteral("Grid"))}, false);
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock"}));
        // O script que para (o KWin sai) leva o item.
        janelas.setTilingMonitors({monitor(kMonitor1, QStringLiteral("DP-1"), QStringLiteral("Grid"))});
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock", "tiling"}));
        janelas.lose();
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock"}));
    }

    // Cada ilha mostra o layout do seu monitor (mod: KomorebiMonitorOf, 65007).
    void cadaIlhaMostraOMosaicoDoSeuMonitor()
    {
        Ilha primeira(arquivoNovo()), segunda(arquivoNovo());
        FakeWindowState janelas;
        WindowStateBinding ligacao1(janelas, primeira.modelo), ligacao2(janelas, segunda.modelo);
        ligacao1.setIslandPlace(kMonitor1, QRect(860, 6, 200, 30));
        ligacao2.setIslandPlace(kMonitor2, QRect(540, 6, 200, 30));
        for (Ilha *ilha : {&primeira, &segunda})
            ilha->opcoes.setValue(QStringLiteral("islandKomorebiLayout"), 1);
        janelas.setTilingMonitors({monitor(kMonitor1, QStringLiteral("DP-1"), QStringLiteral("Grid")),
                                   monitor(kMonitor2, QStringLiteral("HDMI-1"), QStringLiteral("Rows"))});
        QCOMPARE(primeira.modelo.tiling()->layoutName(), QStringLiteral("Grade"));
        QCOMPARE(segunda.modelo.tiling()->layoutName(), QStringLiteral("Linhas"));
        // O que a segunda pede vai ao monitor dela.
        segunda.modelo.tiling()->chooseRow(int(TilingModel::Columns));
        QCOMPARE(janelas.requests, (QStringList{"layout HDMI-1 Columns"}));
    }

    // Mod 64770: o monocle antes do mosaico desligado, e esse antes do layout; um layout que o
    // mod não conhece é "Personalizado" (64785), e sem ícone (64812).
    void oNomeEOIconeSeguemAOrdemDoMod_data()
    {
        QTest::addColumn<QString>("layout");
        QTest::addColumn<bool>("monocle");
        QTest::addColumn<QString>("nome");
        QTest::addColumn<int>("icone");
        QTest::newRow("colunas") << "Columns" << false << "Colunas" << int(TilingModel::Columns);
        QTest::newRow("linhas") << "Rows" << false << "Linhas" << int(TilingModel::Rows);
        QTest::newRow("grade") << "Grid" << false << "Grade" << int(TilingModel::Grid);
        QTest::newRow("bsp") << "BSP" << false << "BSP" << int(TilingModel::Bsp);
        QTest::newRow("pilha vertical") << "VerticalStack" << false << "Pilha vertical" << int(TilingModel::VerticalStack);
        QTest::newRow("pilha horizontal") << "HorizontalStack" << false << "Pilha horizontal" << int(TilingModel::HorizontalStack);
        QTest::newRow("ultrawide") << "UltrawideVerticalStack" << false << "Pilha vertical ultrawide" << int(TilingModel::Ultrawide);
        QTest::newRow("principal à direita") << "RightMainVerticalStack" << false << "Pilha vertical, principal à direita"
                                             << int(TilingModel::RightMain);
        QTest::newRow("personalizado") << "Custom" << false << "Personalizado" << -1;
        QTest::newRow("desligado") << "" << false << "Flutuante" << int(TilingModel::Floating);
        QTest::newRow("monocle") << "Grid" << true << "Monocle" << int(TilingModel::RowMonocle);
        QTest::newRow("monocle sem mosaico") << "" << true << "Monocle" << int(TilingModel::RowMonocle);
    }
    void oNomeEOIconeSeguemAOrdemDoMod()
    {
        QFETCH(QString, layout);
        QFETCH(bool, monocle);
        QFETCH(QString, nome);
        QFETCH(int, icone);
        Ilha ilha(arquivoNovo());
        FakeWindowState janelas;
        WindowStateBinding ligacao(janelas, ilha.modelo);
        ligacao.setIslandPlace(kMonitor1, QRect(860, 6, 200, 30));
        ilha.opcoes.setValue(QStringLiteral("islandKomorebiLayout"), 1);
        TilingMonitor m = monitor(kMonitor1, QStringLiteral("DP-1"), layout);
        m.monocle = monocle;
        janelas.setTilingMonitors({m});
        QCOMPARE(ilha.modelo.tiling()->layoutName(), nome);
        QCOMPARE(ilha.modelo.tiling()->layoutIcon(), icone);
    }

    // Mod 42 e 43 (PillGroup): o botão do mosaico, o layout e depois o app em foco, na ordem usual.
    void oLayoutVemDepoisDoBotaoEAntesDoAppEmFoco()
    {
        Ilha ilha(arquivoNovo());
        FakeWindowState janelas;
        WindowStateBinding ligacao(janelas, ilha.modelo);
        ligacao.setIslandPlace(kMonitor1, QRect(860, 6, 200, 30));
        for (const char *chave : {"islandKomorebiLayout", "pillKomorebi", "islandFocusedApp"})
            ilha.opcoes.setValue(QString::fromLatin1(chave), 1);
        janelas.setTilingMonitors({monitor(kMonitor1, QStringLiteral("DP-1"), QStringLiteral("Grid"))});
        ForegroundApp app;
        app.appId = QStringLiteral("org.exemplo.Navegador");
        app.geometry = QRect(100, 100, 800, 600);
        janelas.setForeground(app);
        const QStringList itens = ilha.modelo.items();
        QVERIFY(itens.indexOf(QStringLiteral("action:komorebi")) >= 0);
        QVERIFY(itens.indexOf(QStringLiteral("action:komorebi")) < itens.indexOf(QStringLiteral("tiling")));
        QVERIFY(itens.indexOf(QStringLiteral("tiling")) < itens.indexOf(QStringLiteral("focusedApp")));
    }

    // Mod 106005-106024: uma bolinha por área de trabalho, com mais de uma; a mostrada sempre, as
    // com janelas, e as vazias só se a opção (ligada de início, 121100) não as esconde.
    void asAreasDeTrabalhoViramBolinhasESemJanelasSaemComAOpcao()
    {
        Ilha ilha(arquivoNovo());
        FakeWindowState janelas;
        WindowStateBinding ligacao(janelas, ilha.modelo);
        ligacao.setIslandPlace(kMonitor1, QRect(860, 6, 200, 30));
        ilha.opcoes.setValue(QStringLiteral("islandKomorebiLayout"), 1);
        janelas.setTilingMonitors({monitor(kMonitor1, QStringLiteral("DP-1"), QStringLiteral("Grid"), QStringLiteral("a"))});
        // A opção vale 1 sem nada guardado: a área vazia (b) fica de fora.
        QCOMPARE(ilha.modelo.tiling()->dots().size(), 2);
        QVariantMap primeira = ilha.modelo.tiling()->dots().at(0).toMap();
        QCOMPARE(primeira.value("id").toString(), QStringLiteral("a"));
        QVERIFY(primeira.value("here").toBool());
        QVERIFY(primeira.value("windows").toBool());
        QCOMPARE(primeira.value("text").toString(), QStringLiteral("KWin · Principal"));
        QVariantMap terceira = ilha.modelo.tiling()->dots().at(1).toMap();
        QCOMPARE(terceira.value("id").toString(), QStringLiteral("c"));
        QCOMPARE(terceira.value("index").toInt(), 2);
        QVERIFY(!terceira.value("here").toBool());

        ilha.opcoes.setValue(QStringLiteral("islandKomorebiHideEmpty"), 0);
        QCOMPARE(ilha.modelo.tiling()->dots().size(), 3);
        // A área sem nome: "Área de trabalho 2" (mod: KomorebiWorkspaceName, 64975).
        QCOMPARE(ilha.modelo.tiling()->dots().at(1).toMap().value("text").toString(), QStringLiteral("KWin · Área de trabalho 2"));
        // A mostrada fica mesmo vazia.
        ilha.opcoes.setValue(QStringLiteral("islandKomorebiHideEmpty"), 1);
        janelas.setTilingMonitors({monitor(kMonitor1, QStringLiteral("DP-1"), QStringLiteral("Grid"), QStringLiteral("b"))});
        QCOMPARE(ilha.modelo.tiling()->dots().size(), 3);
        // Com uma área só, nenhuma bolinha (mod: size() > 1, 106005).
        TilingMonitor uma = monitor(kMonitor1, QStringLiteral("DP-1"), QStringLiteral("Grid"));
        uma.desktops.resize(1);
        janelas.setTilingMonitors({uma});
        QVERIFY(ilha.modelo.tiling()->dots().isEmpty());
    }

    // Mod 118613: o clique na bolinha leva à área, menos à mostrada (que não faz nada).
    void ABolinhaLevaAAreaDeTrabalho()
    {
        Ilha ilha(arquivoNovo());
        FakeWindowState janelas;
        WindowStateBinding ligacao(janelas, ilha.modelo);
        ligacao.setIslandPlace(kMonitor1, QRect(860, 6, 200, 30));
        ilha.opcoes.setValue(QStringLiteral("islandKomorebiLayout"), 1);
        janelas.setTilingMonitors({monitor(kMonitor1, QStringLiteral("DP-1"), QStringLiteral("Grid"), QStringLiteral("a"))});
        QSignalSpy pedidos(ilha.modelo.tiling(), &TilingModel::desktopRequested);
        ilha.modelo.clickItem(QStringLiteral("tilingDot:2"), 10);
        QCOMPARE(pedidos.size(), 1);
        QCOMPARE(pedidos.at(0).at(0).toString(), QStringLiteral("c"));
        ilha.modelo.clickItem(QStringLiteral("tilingDot:0"), 10); // a mostrada
        ilha.modelo.clickItem(QStringLiteral("tilingDot:9"), 10); // uma que não existe
        QCOMPARE(pedidos.size(), 1);
        QCOMPARE(ilha.modelo.openPanel(), QString());
    }

    // Mod 118609 e 118078: o clique abre o menu do layout, outro o fecha, e o mouse parado também
    // o abre; sem o item à vista, nenhum.
    void oCliqueNoLayoutAbreOMenuEOutroOFecha()
    {
        Ilha ilha(arquivoNovo());
        FakeWindowState janelas;
        WindowStateBinding ligacao(janelas, ilha.modelo);
        ligacao.setIslandPlace(kMonitor1, QRect(860, 6, 200, 30));
        ilha.modelo.clickItem(QStringLiteral("tiling"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        ilha.opcoes.setValue(QStringLiteral("islandKomorebiLayout"), 1);
        janelas.setTilingMonitors({monitor(kMonitor1, QStringLiteral("DP-1"), QStringLiteral("Grid"))});
        ilha.modelo.clickItem(QStringLiteral("tiling"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("tiling"));
        ilha.modelo.clickItem(QStringLiteral("tiling"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        // O mouse parado no item o abre (HoverPanel).
        ilha.modelo.setHoverOpens(true);
        ilha.modelo.hoverItem(QStringLiteral("tiling"), 10);
        ilha.modelo.advanceTime(0.5);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("tiling"));
        // O item que some (o KWin sai) fecha o menu.
        janelas.lose();
        QCOMPARE(ilha.modelo.openPanel(), QString());
    }

    // Mod 65414-65432 e 65494-65512: os layouts, o mosaico, o monocle e a pausa, com a marca no que
    // vale; o que o KWin não tem (a rolagem e a pausa) fica no lugar, esmaecido, com o porquê.
    void oMenuTemAsLinhasDoModEEsmaeceOQueOKWinNaoTem()
    {
        Ilha ilha(arquivoNovo());
        FakeWindowState janelas;
        WindowStateBinding ligacao(janelas, ilha.modelo);
        ligacao.setIslandPlace(kMonitor1, QRect(860, 6, 200, 30));
        ilha.opcoes.setValue(QStringLiteral("islandKomorebiLayout"), 1);
        TilingMonitor m = monitor(kMonitor1, QStringLiteral("DP-1"), QStringLiteral("BSP"));
        m.monocle = true;
        janelas.setTilingMonitors({m});
        const QVariantList linhas = ilha.modelo.tiling()->rows();
        QCOMPARE(linhas.size(), 12);
        QStringList ids;
        for (const QVariant &l : linhas)
            ids << l.toMap().value("id").toString();
        QCOMPARE(ids, (QStringList{"Columns", "Rows", "Grid", "BSP", "VerticalStack", "HorizontalStack", "UltrawideVerticalStack",
                                   "RightMainVerticalStack", "Scrolling", "tiling", "monocle", "pause"}));
        QVERIFY(linha(linhas, "BSP").value("checked").toBool());
        QVERIFY(!linha(linhas, "Grid").value("checked").toBool());
        QVERIFY(linha(linhas, "tiling").value("checked").toBool());
        QVERIFY(linha(linhas, "monocle").value("checked").toBool());
        QVERIFY(linha(linhas, "tiling").value("separator").toBool());
        QCOMPARE(linha(linhas, "tiling").value("name").toString(), QStringLiteral("Tiling (organizar as janelas)"));
        QCOMPARE(linha(linhas, "monocle").value("name").toString(), QStringLiteral("Monocle (a janela em foco ocupa a tela)"));
        for (const char *esmaecida : {"Scrolling", "pause"}) {
            QVERIFY2(!linha(linhas, esmaecida).value("enabled").toBool(), esmaecida);
            QVERIFY2(linha(linhas, esmaecida).value("reason").toString().contains(QStringLiteral("KWin")), esmaecida);
        }
        QCOMPARE(linha(linhas, "Scrolling").value("name").toString(), QStringLiteral("Rolagem"));
        QCOMPARE(linha(linhas, "pause").value("name").toString(), QStringLiteral("Pausado (todos os monitores)"));
        // As outras servem.
        for (const char *serve : {"Columns", "RightMainVerticalStack", "tiling", "monocle"})
            QVERIFY2(linha(linhas, serve).value("enabled").toBool(), serve);
    }

    // Mod 65388-65401 e 64932-64958: a linha escolhida pede o layout, liga ou desliga o mosaico, ou
    // toma o monitor, e fecha o menu; a esmaecida não faz nada, nem fecha.
    void aLinhaEscolhidaPedeOQueOModPede()
    {
        Ilha ilha(arquivoNovo());
        FakeWindowState janelas;
        WindowStateBinding ligacao(janelas, ilha.modelo);
        ligacao.setIslandPlace(kMonitor1, QRect(860, 6, 200, 30));
        ilha.opcoes.setValue(QStringLiteral("islandKomorebiLayout"), 1);
        janelas.setTilingMonitors({monitor(kMonitor1, QStringLiteral("DP-1"), QStringLiteral("Grid"))});
        ilha.modelo.clickItem(QStringLiteral("tiling"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("tiling"));
        ilha.modelo.tiling()->chooseRow(int(TilingModel::VerticalStack));
        QCOMPARE(janelas.requests, (QStringList{"layout DP-1 VerticalStack"}));
        QCOMPARE(ilha.modelo.openPanel(), QString());

        ilha.modelo.clickItem(QStringLiteral("tiling"), 10);
        ilha.modelo.tiling()->chooseRow(int(TilingModel::RowTiling)); // ligado: desliga
        ilha.modelo.clickItem(QStringLiteral("tiling"), 10);
        ilha.modelo.tiling()->chooseRow(int(TilingModel::RowMonocle));
        QCOMPARE(janelas.requests, (QStringList{"layout DP-1 VerticalStack", "tiling DP-1 0", "monocle DP-1"}));

        // Desligado, a mesma linha liga.
        janelas.setTilingMonitors({monitor(kMonitor1, QStringLiteral("DP-1"), QString())});
        ilha.modelo.tiling()->chooseRow(int(TilingModel::RowTiling));
        QCOMPARE(janelas.requests.last(), QStringLiteral("tiling DP-1 1"));

        // A rolagem e a pausa não têm equivalente: nada vai ao KWin, e o menu fica.
        const int antes = janelas.requests.size();
        ilha.modelo.clickItem(QStringLiteral("tiling"), 10);
        ilha.modelo.tiling()->chooseRow(int(TilingModel::Scrolling));
        ilha.modelo.tiling()->chooseRow(int(TilingModel::RowPause));
        ilha.modelo.tiling()->chooseRow(99);
        QCOMPARE(janelas.requests.size(), antes);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("tiling"));
    }

    // Mod 40753-40765 e 76002-76042: iniciar, parar e recarregar, só os que servem, com o que os
    // botões levam junto (whkd e masir, aqui o Meta+T e o foco que segue o mouse).
    void osBotoesDaSecaoIniciamPararERecarregam()
    {
        Ilha ilha(arquivoNovo());
        FakeWindowState janelas;
        WindowStateBinding ligacao(janelas, ilha.modelo);
        ligacao.setIslandPlace(kMonitor1, QRect(860, 6, 200, 30));
        TilingModel *mosaico = ilha.modelo.tiling();
        // Sem o KWin: nada serve, e a seção diz isso (mod: "komorebi isn't installed", 88658).
        QCOMPARE(mosaico->buttons(), (QVariantList{false, false, false}));
        QCOMPARE(mosaico->status(), QStringLiteral("O mosaico do KWin não está disponível"));
        mosaico->runButton(TilingModel::Start);
        QVERIFY(janelas.requests.isEmpty());

        // Parado: só iniciar.
        janelas.setTilingMonitors({monitor(kMonitor1, QStringLiteral("DP-1"), QString())});
        QVERIFY(!mosaico->running());
        QCOMPARE(mosaico->buttons(), (QVariantList{true, false, false}));
        QCOMPARE(mosaico->status(), QStringLiteral("Mosaico do KWin  ·  Parado"));
        mosaico->runButton(TilingModel::Stop); // não serve
        mosaico->runButton(TilingModel::Reload);
        QVERIFY(janelas.requests.isEmpty());
        mosaico->runButton(TilingModel::Start);
        QCOMPARE(janelas.requests, (QStringList{"all 1"}));
        // Executando até o estado dizer que ligou (mod: m_komorebiBusy, 76013).
        QCOMPARE(mosaico->busy(), int(TilingModel::Start));
        QCOMPARE(mosaico->buttons(), (QVariantList{false, false, false}));
        QVERIFY(mosaico->status().contains(QStringLiteral("Executando")));
        janelas.setTilingMonitors({monitor(kMonitor1, QStringLiteral("DP-1"), QStringLiteral("Columns"))});
        QCOMPARE(mosaico->busy(), -1);
        QVERIFY(mosaico->running());
        QCOMPARE(mosaico->buttons(), (QVariantList{false, true, true}));
        QCOMPARE(mosaico->status(), QStringLiteral("Mosaico do KWin"));

        // Parar.
        janelas.requests.clear();
        mosaico->runButton(TilingModel::Stop);
        QCOMPARE(janelas.requests, (QStringList{"all 0"}));
        janelas.setTilingMonitors({monitor(kMonitor1, QStringLiteral("DP-1"), QString())});
        QCOMPARE(mosaico->busy(), -1);

        // Qualquer monitor com o mosaico ligado conta como ligado (mod: 76031), mesmo não sendo o desta ilha.
        janelas.setTilingMonitors({monitor(kMonitor1, QStringLiteral("DP-1"), QString()), monitor(kMonitor2, QStringLiteral("HDMI-1"), QStringLiteral("Rows"))});
        QVERIFY(mosaico->running());
    }

    void recarregarParaEIniciaDeNovoEEspera()
    {
        Ilha ilha(arquivoNovo());
        FakeWindowState janelas;
        WindowStateBinding ligacao(janelas, ilha.modelo);
        ligacao.setIslandPlace(kMonitor1, QRect(860, 6, 200, 30));
        janelas.setTilingMonitors({monitor(kMonitor1, QStringLiteral("DP-1"), QStringLiteral("Grid"))});
        TilingModel *mosaico = ilha.modelo.tiling();
        mosaico->runButton(TilingModel::Reload);
        QCOMPARE(janelas.requests, (QStringList{"all 0", "all 1"}));
        QCOMPARE(mosaico->busy(), int(TilingModel::Reload));
        // Ligado de novo logo: ainda não vale (mod: 76038, mais de 3 s depois).
        janelas.setTilingMonitors({monitor(kMonitor1, QStringLiteral("DP-1"), QStringLiteral("Grid"))});
        QCOMPARE(mosaico->busy(), int(TilingModel::Reload));
        QTRY_COMPARE_WITH_TIMEOUT(mosaico->busy(), -1, 6000);
    }

    // O que os botões levam junto: o whkd, o editor de blocos do KWin (Meta+T), e o masir, o foco
    // que segue o mouse do KWin, que também sai ao parar.
    void oWhkdEOMasirViramOMetaTEOFocoQueSegueOMouse()
    {
        Ilha ilha(arquivoNovo());
        FakeWindowState janelas;
        WindowStateBinding ligacao(janelas, ilha.modelo);
        ligacao.setIslandPlace(kMonitor1, QRect(860, 6, 200, 30));
        janelas.setTilingMonitors({monitor(kMonitor1, QStringLiteral("DP-1"), QString())});
        TilingModel *mosaico = ilha.modelo.tiling();
        ilha.opcoes.setValue(QStringLiteral("komorebiWhkd"), 1);
        ilha.opcoes.setValue(QStringLiteral("komorebiMasir"), 1);
        mosaico->runButton(TilingModel::Start);
        QCOMPARE(janelas.requests, (QStringList{"all 1", "focus 1", "editor"}));
        janelas.setTilingMonitors({monitor(kMonitor1, QStringLiteral("DP-1"), QStringLiteral("Columns"))});
        janelas.requests.clear();
        mosaico->runButton(TilingModel::Stop);
        QCOMPARE(janelas.requests, (QStringList{"all 0", "focus 0"}));
        janelas.setTilingMonitors({monitor(kMonitor1, QStringLiteral("DP-1"), QString())});
        // Sem as opções, só o mosaico.
        ilha.opcoes.setValue(QStringLiteral("komorebiWhkd"), 0);
        ilha.opcoes.setValue(QStringLiteral("komorebiMasir"), 0);
        janelas.requests.clear();
        mosaico->runButton(TilingModel::Start);
        QCOMPARE(janelas.requests, (QStringList{"all 1"}));
    }

    // A política de foco de antes volta sempre (issue 114): ao desligar a opção, ao parar o mosaico por
    // qualquer via e na primeira vez que o estado chega (a Ilha reiniciou com ela ainda mudada).
    void aPoliticaDeFocoDeAntesVoltaAoDesligarAOpcaoAoPararEAoReiniciar()
    {
        Ilha ilha(arquivoNovo());
        TilingModel *mosaico = ilha.modelo.tiling();
        QSignalSpy pedidos(mosaico, &TilingModel::focusFollowsMouseRequested);
        const auto ultimo = [&pedidos] { return pedidos.isEmpty() ? QVariant() : pedidos.last().at(0); };
        const TilingMonitor parado = monitor(kMonitor1, QStringLiteral("DP-1"), QString());
        const TilingMonitor ligado = monitor(kMonitor1, QStringLiteral("DP-1"), QStringLiteral("Columns"));
        // A primeira vez que o estado chega, parado: o que a Ilha deixou ligado volta.
        mosaico->setState(true, &parado, false);
        QCOMPARE(pedidos.size(), 1);
        QCOMPARE(ultimo(), QVariant(false));
        // Em marcha com a opção ligada: nada se pede.
        mosaico->setOptions(false, false, false, true);
        mosaico->setState(true, &ligado, true);
        QCOMPARE(pedidos.size(), 1);
        // O mosaico para por fora (o Meta+T, outro monitor): a de antes volta.
        mosaico->setState(true, &parado, false);
        QCOMPARE(pedidos.size(), 2);
        QCOMPARE(ultimo(), QVariant(false));
        // Parado de novo, sem ter estado em marcha: nada de novo.
        mosaico->setState(true, &parado, false);
        QCOMPARE(pedidos.size(), 2);
        // Em marcha e a opção desligada nas Configurações: volta na hora.
        mosaico->setState(true, &ligado, true);
        mosaico->setOptions(false, false, false, false);
        QCOMPARE(pedidos.size(), 3);
        QCOMPARE(ultimo(), QVariant(false));
    }

    // Mod 111503: o botão na pílula abre a seção sozinha, e o clique de novo a fecha; o botão da
    // Central do layout abre o menu (41161).
    void oBotaoDoMosaicoAbreASecaoSozinhaEOBotaoDoLayoutAbreOMenu()
    {
        Ilha ilha(arquivoNovo());
        FakeWindowState janelas;
        WindowStateBinding ligacao(janelas, ilha.modelo);
        ligacao.setIslandPlace(kMonitor1, QRect(860, 6, 200, 30));
        ilha.opcoes.setValue(QStringLiteral("pillKomorebi"), 1);
        QVERIFY(ilha.modelo.items().contains(QStringLiteral("action:komorebi")));
        ilha.modelo.clickItem(QStringLiteral("action:komorebi"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("mosaicControl"));
        ilha.modelo.clickItem(QStringLiteral("action:komorebi"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QString());

        // Os botões da Central: a seção do mosaico e o do layout.
        QCOMPARE(ilha.modelo.controlCenter()->reasonOf(QStringLiteral("komorebi")), int(ControlCenterModel::Usable));
        QCOMPARE(ilha.modelo.controlCenter()->reasonOf(QStringLiteral("komorebiLayout")), int(ControlCenterModel::Usable));
        ilha.modelo.controlCenter()->launch(QStringLiteral("komorebiLayout"));
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("tiling"));
    }

    // Catálogo: as cinco opções saem de "ainda não disponível" e dizem KWin, não komorebi (issue 86).
    void asCincoOpcoesSaemDeAindaNaoDisponivelEDizemKWin()
    {
        SettingsStore opcoes(arquivoNovo(), padroesDoMod());
        OptionsCatalog catalogo(&opcoes);
        const char *ids[] = {"pref:ActionKomorebi", "pref:KomorebiWhkd", "pref:KomorebiMasir", "pref:KomorebiLayout",
                             "pref:KomorebiHideEmpty"};
        for (const QString &idioma : {QStringLiteral("pt"), QStringLiteral("en")}) {
            catalogo.setLanguage(idioma);
            for (const char *id : ids) {
                QVariantMap achada;
                for (const QVariant &aba : catalogo.tabs())
                    for (const QVariant &l : catalogo.rows(aba.toMap().value(QStringLiteral("id")).toString(), QString()))
                        if (l.toMap().value(QStringLiteral("id")).toString() == QLatin1String(id))
                            achada = l.toMap();
                QVERIFY2(!achada.isEmpty(), id);
                const QString textos = achada.value(QStringLiteral("name")).toString() + QLatin1Char('|')
                    + achada.value(QStringLiteral("description")).toString();
                QVERIFY2(textos.contains(QStringLiteral("KWin")), qPrintable(idioma + " " + id + ": " + textos));
                QVERIFY2(!textos.contains(QStringLiteral("komorebi")), qPrintable(idioma + " " + id + ": " + textos));
                const QVariantMap estado = catalogo.state(QString::fromLatin1(id));
                QVERIFY2(estado.value(QStringLiteral("available")).toBool(), id);
            }
        }
    }

    // O layout precisa do que o KWin oferece (mod: 85324): sem o mosaico, esmaece com o motivo, e
    // "esconder as sem janelas" precisa do layout ligado (85327).
    void oLayoutEsmaeceSemOMosaicoDoKWinEAEscondeDependeDele()
    {
        Ilha ilha(arquivoNovo());
        OptionsCatalog catalogo(&ilha.opcoes);
        FakeWindowState janelas;
        WindowStateBinding ligacao(janelas, ilha.modelo);
        ligacao.setIslandPlace(kMonitor1, QRect(860, 6, 200, 30));
        bindWindowStateOptions(ilha.modelo, catalogo);
        auto estado = [&catalogo](const char *id) { return catalogo.state(QString::fromLatin1(id)); };
        catalogo.setLanguage(QStringLiteral("pt"));
        QVERIFY(estado("pref:KomorebiLayout").value("dimmed").toBool());
        QCOMPARE(estado("pref:KomorebiLayout").value("reason").toString(), QStringLiteral("O mosaico do KWin não está disponível"));
        catalogo.setLanguage(QStringLiteral("en"));
        QCOMPARE(estado("pref:KomorebiLayout").value("reason").toString(), QStringLiteral("KWin's tiling isn't available"));
        catalogo.setLanguage(QStringLiteral("pt"));
        // Os outros botões do mod não dependem disso.
        QVERIFY(!estado("pref:ActionKomorebi").value("dimmed").toBool());

        janelas.setTilingMonitors({monitor(kMonitor1, QStringLiteral("DP-1"), QStringLiteral("Grid"))});
        QVERIFY(!estado("pref:KomorebiLayout").value("dimmed").toBool());
        // Esconder as vazias: com o layout desligado, esmaece e diz de qual.
        QVERIFY(estado("pref:KomorebiHideEmpty").value("dimmed").toBool());
        QVERIFY(estado("pref:KomorebiHideEmpty").value("reason").toString().contains(QStringLiteral("KWin: o layout na pílula")));
        ilha.opcoes.setValue(QStringLiteral("islandKomorebiLayout"), 1);
        QVERIFY(!estado("pref:KomorebiHideEmpty").value("dimmed").toBool());
        // O KWin que sai esmaece de novo.
        janelas.lose();
        QVERIFY(estado("pref:KomorebiLayout").value("dimmed").toBool());
    }
};

ILHA_TEST_MAIN(TesteMosaico)
#include "teste_mosaico.moc"
