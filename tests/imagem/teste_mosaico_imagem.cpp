// O mosaico do KWin desenhado fora da tela (mod: KomorebiLayout na pílula, 105986 e 109468-109558; o
// menu, KomorebiPanel, 65320; a seção, 88637): as bolinhas das áreas de trabalho e o layout com o
// nome na pílula, o nome que sobe e sai com a mola, a dica, o clique que abre o menu, a bolinha que
// leva à área, e a seção dos botões. Só o pedido: quem monta os blocos é o script do KWin (testado
// com um `workspace` de mentira), e aqui nenhum KWin é tocado.
#include "aplicativo/options_binding.h"
#include "aplicativo/window_state_binding.h"
#include "apoio/fake_window_state.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>
#include <QTemporaryDir>

namespace {
const QRect kTela(0, 0, 1920, 1080);

TilingMonitor monitor(const QString &layout, const QString &atual = QStringLiteral("a"))
{
    TilingMonitor m;
    m.screen = QStringLiteral("DP-1");
    m.geometry = kTela;
    m.layout = layout;
    m.current = atual;
    m.desktops = {{QStringLiteral("a"), QStringLiteral("Principal"), true},
                  {QStringLiteral("b"), QString(), false},
                  {QStringLiteral("c"), QStringLiteral("Três"), true}};
    return m;
}
}

struct Cena {
    QTemporaryDir pasta;
    SettingsStore opcoes{pasta.filePath(QStringLiteral("ilharc")), padroesDoMod()};
    IslandModel modelo;
    FakeWindowState janelas;
    WindowStateBinding ligacao{janelas, modelo};
    QQuickView ilha;
    QQuickView painel;

    explicit Cena(const QStringList &ligadas = {QStringLiteral("islandKomorebiLayout")})
    {
        bindOptions(opcoes, modelo);
        ligacao.setIslandPlace(kTela, QRect(860, 6, 200, 30));
        opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        opcoes.setValue(QStringLiteral("islandVolume"), 0);
        for (const QString &chave : ligadas)
            opcoes.setValue(chave, 1);
        loadIslandSurface(ilha, &modelo, QSize(800, 600));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(1280, 800);
        loadPanelSurface(painel, &modelo, ilha.rootObject());
    }
    static QQuickItem *procura(QQuickItem *em, const QString &nome)
    {
        if (!em)
            return nullptr;
        if (em->objectName() == nome)
            return em;
        for (QQuickItem *filho : em->childItems())
            if (QQuickItem *achado = procura(filho, nome))
                return achado;
        return nullptr;
    }
    QQuickItem *naIlha(const QString &nome) const { return procura(ilha.rootObject(), nome); }
    QQuickItem *noPainel(const QString &nome) const { return procura(painel.rootObject(), nome); }
    static QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
    qreal x(const QString &nome) const { return naIlha(nome)->mapToScene(QPointF()).x(); }
    void avanca(double segundos)
    {
        modelo.advanceTime(segundos);
        QMetaObject::invokeMethod(ilha.rootObject(), "avancar", Q_ARG(QVariant, segundos));
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, segundos));
    }
    void abre(const QString &item)
    {
        modelo.clickItem(item, 400);
        (void)QTest::qWaitForWindowExposed(&painel);
        avanca(5);
    }
};

class TesteMosaicoImagem : public QObject {
    Q_OBJECT
private slots:
    // Mod 106001-106078: as bolinhas primeiro (a mostrada e as com janelas, sem as vazias), depois o
    // ícone e o nome do layout; a dica diz "KWin · layout" e a de cada bolinha, o nome da área.
    void asBolinhasEOLayoutVemNoLugarDoModComADica()
    {
        Cena cena;
        QVERIFY(!cena.naIlha(QStringLiteral("mosaicoDoKWin"))->isVisible());
        cena.janelas.setTilingMonitors({monitor(QStringLiteral("Grid"))});
        QQuickItem *grupo = cena.naIlha(QStringLiteral("mosaicoDoKWin"));
        QQuickItem *layout = cena.naIlha(QStringLiteral("layoutDoMosaico"));
        QTRY_VERIFY(grupo->isVisible() && layout->isVisible());
        QQuickItem *primeira = cena.naIlha(QStringLiteral("pontoDoMosaico:0"));
        QQuickItem *terceira = cena.naIlha(QStringLiteral("pontoDoMosaico:2"));
        QVERIFY(primeira && primeira->isVisible() && terceira && terceira->isVisible());
        QVERIFY(!cena.naIlha(QStringLiteral("pontoDoMosaico:1"))); // a vazia fica de fora
        QVERIFY(cena.x(QStringLiteral("pontoDoMosaico:0")) < cena.x(QStringLiteral("pontoDoMosaico:2")));
        QVERIFY(cena.x(QStringLiteral("pontoDoMosaico:2")) < cena.x(QStringLiteral("layoutDoMosaico")));
        QVERIFY(cena.x(QStringLiteral("layoutDoMosaico")) > cena.x(QStringLiteral("hora")));
        QCOMPARE(cena.naIlha(QStringLiteral("nomeDoLayout"))->property("texto").toString(), QStringLiteral("Grade"));
        QCOMPARE(layout->property("nome").toString(), QStringLiteral("KWin · Grade"));
        QCOMPARE(primeira->property("nome").toString(), QStringLiteral("KWin · Principal"));
        QVERIFY(primeira->property("acesa").toBool());
        QVERIFY(!terceira->property("acesa").toBool());
        QVERIFY(terceira->property("comJanelas").toBool());
        // O nome cabe até 140 de largura, com o ícone de 22 e a margem de 6.
        QVERIFY(layout->width() <= 22 + 140 + 6 + 1 && layout->width() > 22);

        // Com a opção das vazias desligada, a vazia também.
        cena.opcoes.setValue(QStringLiteral("islandKomorebiHideEmpty"), 0);
        QVERIFY(cena.naIlha(QStringLiteral("pontoDoMosaico:1")));
        // Sem a opção do layout, nada.
        cena.opcoes.setValue(QStringLiteral("islandKomorebiLayout"), 0);
        QTRY_VERIFY(!grupo->isVisible());
    }

    // Mod 118613: o clique na bolinha pede a área (a mostrada não pede nada); o clique no layout abre
    // o menu, e a linha escolhida pede o layout e fecha.
    void aBolinhaPedeAAreaEOLayoutAbreOMenuQueTroca()
    {
        Cena cena;
        cena.janelas.setTilingMonitors({monitor(QStringLiteral("Grid"))});
        QSignalSpy areas(cena.modelo.tiling(), &TilingModel::desktopRequested);
        QQuickItem *terceira = cena.naIlha(QStringLiteral("pontoDoMosaico:2"));
        QTRY_VERIFY(terceira->isVisible());
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, Cena::meio(cena.naIlha(QStringLiteral("pontoDoMosaico:0"))));
        QCOMPARE(areas.size(), 0);
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, Cena::meio(terceira));
        QCOMPARE(areas.size(), 1);
        QCOMPARE(areas.at(0).at(0).toString(), QStringLiteral("c"));
        QCOMPARE(cena.modelo.openPanel(), QString());

        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, Cena::meio(cena.naIlha(QStringLiteral("layoutDoMosaico"))));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("tiling"));
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        cena.avanca(5);
        QQuickItem *menu = cena.noPainel(QStringLiteral("menuDoMosaico"));
        QVERIFY(menu && menu->isVisible());
        QVERIFY(cena.noPainel(QStringLiteral("linhaDoMosaico:Columns")));
        QVERIFY(cena.noPainel(QStringLiteral("linhaDoMosaico:monocle")));
        // A rolagem e a pausa, esmaecidas, dizem por quê.
        QQuickItem *rolagem = cena.noPainel(QStringLiteral("linhaDoMosaico:Scrolling"));
        QVERIFY(rolagem);
        QVERIFY(rolagem->opacity() < 1);
        QVERIFY(cena.noPainel(QStringLiteral("motivoDaLinha")));
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(rolagem));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("tiling")); // não faz nada
        QVERIFY(cena.janelas.requests.isEmpty());
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(cena.noPainel(QStringLiteral("linhaDoMosaico:Rows"))));
        QCOMPARE(cena.janelas.requests, (QStringList{"layout DP-1 Rows"}));
        QCOMPARE(cena.modelo.openPanel(), QString());
    }

    // Mod 106040-106052 e 109523-109530: o nome novo sobe de baixo enquanto o de antes sobe e sai, e a
    // largura segue o nome com uma mola (112391); em pé, só o ícone.
    void oNomeNovoSobeEODeAntesSaiEALarguraSegueOMolaDoNome()
    {
        Cena cena;
        cena.janelas.setTilingMonitors({monitor(QStringLiteral("Rows"))});
        QQuickItem *layout = cena.naIlha(QStringLiteral("layoutDoMosaico"));
        QTRY_VERIFY(layout->isVisible());
        cena.avanca(5);
        const qreal antes = layout->width();
        QVERIFY(!cena.naIlha(QStringLiteral("nomeAntesDoLayout"))->isVisible());
        cena.janelas.setTilingMonitors({monitor(QStringLiteral("UltrawideVerticalStack"))});
        QQuickItem *saindo = cena.naIlha(QStringLiteral("nomeAntesDoLayout"));
        QQuickItem *entrando = cena.naIlha(QStringLiteral("nomeDoLayout"));
        QCOMPARE(saindo->property("texto").toString(), QStringLiteral("Linhas"));
        QCOMPARE(entrando->property("texto").toString(), QStringLiteral("Pilha vertical ultrawide"));
        QVERIFY(saindo->isVisible());
        // No começo o novo ainda está embaixo e apagado, e o de antes no lugar dele.
        QVERIFY(entrando->y() > 0);
        QVERIFY(saindo->opacity() > entrando->opacity());
        cena.avanca(0.1);
        QVERIFY(layout->width() > antes); // a largura começou a crescer, ainda não chegou
        const qreal meio = layout->width();
        cena.avanca(5);
        QVERIFY(layout->width() > meio);
        QVERIFY(!saindo->isVisible());
        QCOMPARE(entrando->y(), 0.0);
        QCOMPARE(entrando->opacity(), 1.0);
        // A pílula toda acompanha: o que vem depois do layout se mexe com ele.
        QCOMPARE(layout->property("nome").toString(), QStringLiteral("KWin · Pilha vertical ultrawide"));
    }

    // Sem animações o nome entra de uma vez.
    void semAnimacoesONomeEntraDeUmaVez()
    {
        Cena cena;
        cena.opcoes.setValue(QStringLiteral("animationsIsland"), 0 + 1 + 2 * 2); // parciais: as decorações na hora
        cena.janelas.setTilingMonitors({monitor(QStringLiteral("Rows"))});
        QQuickItem *layout = cena.naIlha(QStringLiteral("layoutDoMosaico"));
        QTRY_VERIFY(layout->isVisible());
        cena.janelas.setTilingMonitors({monitor(QStringLiteral("Grid"))});
        QVERIFY(!cena.naIlha(QStringLiteral("nomeAntesDoLayout"))->isVisible());
        QCOMPARE(cena.naIlha(QStringLiteral("nomeDoLayout"))->property("texto").toString(), QStringLiteral("Grade"));
    }

    // Mod 111503 e 88637-88682: o botão do mosaico na pílula abre a seção sozinha: três botões, só
    // iniciar com o mosaico parado, e o texto sob eles.
    void aSecaoDoMosaicoTemOsTresBotoesEODizOQueSePassa()
    {
        Cena cena({QStringLiteral("pillKomorebi")});
        QVERIFY(cena.modelo.items().contains(QStringLiteral("action:komorebi")));
        cena.abre(QStringLiteral("action:komorebi"));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("mosaicControl"));
        QQuickItem *secao = cena.noPainel(QStringLiteral("secaoDoMosaico"));
        QVERIFY(secao && secao->isVisible());
        QCOMPARE(cena.noPainel(QStringLiteral("textoDoMosaico"))->property("text").toString(),
                 QStringLiteral("O mosaico do KWin não está disponível"));
        // O KWin sem o mosaico: os botões não fazem nada.
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(cena.noPainel(QStringLiteral("botaoDoMosaico:play"))));
        QVERIFY(cena.janelas.requests.isEmpty());

        cena.janelas.setTilingMonitors({monitor(QString())});
        cena.avanca(1);
        QCOMPARE(cena.noPainel(QStringLiteral("textoDoMosaico"))->property("text").toString(), QStringLiteral("Mosaico do KWin  ·  Parado"));
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(cena.noPainel(QStringLiteral("botaoDoMosaico:stop"))));
        QVERIFY(cena.janelas.requests.isEmpty()); // parado, parar não serve
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(cena.noPainel(QStringLiteral("botaoDoMosaico:play"))));
        QCOMPARE(cena.janelas.requests, (QStringList{"all 1"}));
        QVERIFY(cena.noPainel(QStringLiteral("textoDoMosaico"))->property("text").toString().contains(QStringLiteral("Executando")));
        // O painel segue aberto (mod: o clique no botão não fecha a seção).
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("mosaicControl"));
    }

    // Mod 41161: o botão do layout na Central abre o menu dele.
    void oBotaoDoLayoutNaCentralAbreOMenu()
    {
        Cena cena;
        cena.janelas.setTilingMonitors({monitor(QStringLiteral("BSP"))});
        cena.modelo.controlCenter()->launch(QStringLiteral("komorebiLayout"));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("tiling"));
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        cena.avanca(5);
        QVERIFY(cena.noPainel(QStringLiteral("linhaDoMosaico:BSP")));
    }
};

ILHA_TEST_MAIN(TesteMosaicoImagem)
#include "teste_mosaico_imagem.moc"
