// As letras desenhadas fora da tela, com a fonte das letras simulada: a linha cantada agora na
// pílula (mod: PillGroup::Lyrics, 106079), no lugar do título com a opção (105565) ou só o ícone
// (106080); o clique abre o painel delas (LyricsPanel, 56572) com as linhas, a de agora acesa, e
// o clique numa linha leva a música até ela.
#include "aplicativo/lyrics_binding.h"
#include "aplicativo/options_binding.h"
#include "apoio/fake_lyrics_source.h"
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
MediaPlayer tocador(double posicao)
{
    MediaPlayer p;
    p.id = QStringLiteral("org.mpris.MediaPlayer2.tocador");
    p.identity = QStringLiteral("Tocador");
    p.desktopEntry = QStringLiteral("org.exemplo.Tocador");
    p.status = MediaPlayer::Playing;
    p.title = QStringLiteral("Canção de Teste");
    p.artist = QStringLiteral("Banda Exemplo");
    p.trackId = QStringLiteral("/faixa/1");
    p.position = posicao;
    p.duration = 200;
    p.canSeek = true;
    return p;
}
SongLyrics comTempos()
{
    SongLyrics l;
    l.key = QStringLiteral("Canção de Teste\nBanda Exemplo");
    l.found = true;
    l.synced = true;
    l.lines = {{12.3, QStringLiteral("Primeira linha")}, {15.8, QStringLiteral("Segunda linha")},
               {24.5, QStringLiteral("Terceira linha")}};
    return l;
}
} // namespace

struct Cena {
    QTemporaryDir pasta;
    SettingsStore opcoes{pasta.filePath(QStringLiteral("ilharc")), padroesDoMod()};
    IslandModel modelo;
    FakeLyricsSource fonte;
    QQuickView ilha;
    QQuickView painel;

    Cena()
    {
        bindOptions(opcoes, modelo);
        bindLyrics(opcoes, fonte, modelo);
        opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        opcoes.setValue(QStringLiteral("islandVolume"), 0);
        opcoes.setValue(QStringLiteral("islandLyrics"), 1);
        modelo.media()->setState({{tocador(13)}});
        fonte.answer(comTempos());
        loadIslandSurface(ilha, &modelo, QSize(900, 600));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(800, 600);
        loadPanelSurface(painel, &modelo, ilha.rootObject());
    }
    static QQuickItem *procura(QQuickItem *em, const QString &nome)
    {
        if (em->objectName() == nome)
            return em;
        for (QQuickItem *filho : em->childItems())
            if (QQuickItem *achado = procura(filho, nome))
                return achado;
        return nullptr;
    }
    QQuickItem *item(const char *nome) const { return procura(ilha.rootObject(), QLatin1String(nome)); }
    QQuickItem *noPainel(const char *nome) const { return procura(painel.rootObject(), QLatin1String(nome)); }
    static QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
};

class TesteLetrasImagem : public QObject {
    Q_OBJECT
private slots:
    void aPilulaMostraALinhaCantadaAgora()
    {
        Cena cena;
        QQuickItem *letra = cena.item("letraNaPilula");
        QVERIFY(letra && letra->isVisible());
        QCOMPARE(cena.item("letraNaPilulaTexto")->property("text").toString(), QStringLiteral("Primeira linha"));
        QVERIFY(letra->width() > 40);
        // A mais longa que a largura escolhida termina em "…" (kLyricsMaxWidths, 35357).
        cena.opcoes.setValue(QStringLiteral("islandLyricsWidth"), 1);
        cena.modelo.media()->setState({{tocador(100)}});
        QVERIFY(letra->width() <= 180);
    }

    void comAOpcaoALinhaFicaNoLugarDoTitulo()
    {
        Cena cena;
        cena.opcoes.setValue(QStringLiteral("mediaTitle"), 1);
        cena.opcoes.setValue(QStringLiteral("islandLyricsInTitle"), 1);
        QVERIFY(!cena.item("letraNaPilula")->isVisible());
        QCOMPARE(cena.item("tituloNaPilula")->property("text").toString(), QStringLiteral("Primeira linha"));
    }

    // Fora de "Segue a linha", a largura do título fica a da linha mais larga (mod: 105606-105618);
    // seguindo a linha, ela encolhe com a linha.
    void aLetraNoLugarDoTituloMantemALarguraDaLinhaMaisLarga()
    {
        Cena cena;
        SongLyrics l = comTempos();
        l.lines = {{12.3, QStringLiteral("Uma linha cantada bem comprida")}, {15.8, QStringLiteral("Oi")}};
        cena.fonte.answer(l);
        cena.opcoes.setValue(QStringLiteral("mediaTitle"), 1);
        cena.opcoes.setValue(QStringLiteral("islandLyricsInTitle"), 1);
        cena.opcoes.setValue(QStringLiteral("islandLyricsWidth"), 0);
        QQuickItem *titulo = cena.item("tituloNaPilula");
        QCOMPARE(titulo->property("text").toString(), QStringLiteral("Uma linha cantada bem comprida"));
        const qreal comprida = titulo->width();
        cena.modelo.media()->setState({{tocador(16)}});
        QCOMPARE(titulo->property("text").toString(), QStringLiteral("Oi"));
        QVERIFY(titulo->width() < comprida);
        // Mantida: volta à comprida e, na curta, fica tão larga quanto ela.
        cena.opcoes.setValue(QStringLiteral("islandLyricsWidth"), 3);
        cena.modelo.media()->setState({{tocador(13)}});
        const qreal mantida = titulo->width();
        QVERIFY(mantida >= comprida);
        cena.modelo.media()->setState({{tocador(16)}});
        QCOMPARE(titulo->property("text").toString(), QStringLiteral("Oi"));
        QCOMPARE(titulo->width(), mantida);
    }

    void comoIconeOCliqueAbreOPainelComAsLinhas()
    {
        Cena cena;
        cena.opcoes.setValue(QStringLiteral("islandLyricsIcon"), 1);
        QQuickItem *letra = cena.item("letraNaPilula");
        QVERIFY(letra->isVisible());
        QVERIFY(!cena.item("letraNaPilulaTexto")->parentItem()->isVisible());
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, Cena::meio(letra));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("lyrics"));
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        QMetaObject::invokeMethod(cena.painel.rootObject(), "avancar", Q_ARG(QVariant, 5));
        QCOMPARE(cena.noPainel("tituloDaLetra")->property("text").toString(), QStringLiteral("Canção de Teste"));
        QQuickItem *linhas = cena.noPainel("linhasDaLetra");
        QVERIFY(linhas && linhas->isVisible());
        QCOMPARE(linhas->property("count").toInt(), 3);
        QCOMPARE(linhas->property("currentIndex").toInt(), 0);
        // O clique na terceira linha leva a música até ela.
        QSignalSpy pulos(cena.modelo.media(), &MediaModel::positionRequested);
        QQuickItem *terceira = nullptr;
        QMetaObject::invokeMethod(linhas, "itemAtIndex", Q_RETURN_ARG(QQuickItem *, terceira), Q_ARG(int, 2));
        QVERIFY(terceira);
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(terceira));
        QCOMPARE(pulos.size(), 1);
        QVERIFY(qAbs(pulos.first().at(1).toDouble() - 24.55) < 0.01);
        QCOMPARE(linhas->property("currentIndex").toInt(), 2);
    }

    // A roda olha em volta (60 por dente) e a lista não segue a música por 3 s; passados eles, volta à
    // linha cantada (mod: OnWheel, 56755; kBackMs, 56789; FollowLine, 56793).
    void aRodaOlhaEmVoltaPor3SegundosEDepoisAListaVoltaALinhaCantada()
    {
        Cena cena;
        SongLyrics l = comTempos();
        l.lines.clear();
        for (int i = 0; i < 40; ++i)
            l.lines.append({12.3 + 5 * i, QStringLiteral("Linha número %1").arg(i)});
        cena.fonte.answer(l);
        cena.modelo.clickItem(QStringLiteral("lyrics"), 10);
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        QMetaObject::invokeMethod(cena.painel.rootObject(), "avancar", Q_ARG(QVariant, 5));
        QQuickItem *linhas = cena.noPainel("linhasDaLetra");
        QVERIFY(linhas && linhas->property("count").toInt() == 40);
        const qreal y0 = linhas->property("contentY").toReal();
        const QPoint onde = Cena::meio(linhas);
        QWheelEvent roda(onde, cena.painel.mapToGlobal(onde), QPoint(), QPoint(0, -120), Qt::NoButton, {},
                         Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(&cena.painel, &roda);
        QTRY_COMPARE(linhas->property("contentY").toReal(), y0 + 60);
        // A música anda para a linha 5, e a lista fica onde a roda a pôs.
        cena.modelo.media()->setState({{tocador(12.3 + 5 * 5 + 1)}});
        QTRY_COMPARE(linhas->property("currentIndex").toInt(), 5);
        QTest::qWait(500);
        QCOMPARE(linhas->property("contentY").toReal(), y0 + 60);
        // Passados os 3 s, a lista vai ao meio da linha cantada.
        QTRY_VERIFY_WITH_TIMEOUT(linhas->property("contentY").toReal() > y0 + 60 + 40, 6000);
    }

    // Numa tela baixa a lista encurta, ao menos 120 (mod: Layout, 56834-56839).
    void aListaDasLetrasEncurtaNumaTelaBaixa()
    {
        Cena alta;
        alta.modelo.clickItem(QStringLiteral("lyrics"), 10);
        (void)QTest::qWaitForWindowExposed(&alta.painel);
        QCOMPARE(alta.noPainel("linhasDaLetra")->height(), 330.0);
        Cena baixa;
        baixa.painel.resize(800, 300);
        baixa.modelo.clickItem(QStringLiteral("lyrics"), 10);
        (void)QTest::qWaitForWindowExposed(&baixa.painel);
        const qreal altura = baixa.noPainel("linhasDaLetra")->height();
        QVERIFY2(altura >= 120 && altura < 330, qPrintable(QString::number(altura)));
    }

    void semLetraOPainelDizPorQue()
    {
        Cena cena;
        SongLyrics nada;
        nada.key = comTempos().key;
        cena.fonte.answer(nada);
        cena.opcoes.setValue(QStringLiteral("islandLyricsIcon"), 0);
        cena.modelo.clickItem(QStringLiteral("lyrics"), 10);
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("lyrics"));
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        QQuickItem *porque = cena.noPainel("porqueSemLetra");
        QVERIFY(porque && porque->isVisible());
        QCOMPARE(porque->property("text").toString(), QStringLiteral("Nenhuma letra encontrada para esta música"));
    }
};

ILHA_TEST_MAIN(TesteLetrasImagem)
#include "teste_letras_imagem.moc"
