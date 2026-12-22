// O que está tocando desenhado fora da tela, contra as fontes de mídia e de som simuladas:
// o item na pílula e suas partes, os botões e a roda nele, e o painel com a capa, os
// controles, os volumes, o mixer recolhido e as fichas.
// Medidas do mod: capa de 18 e 8 até o título, 4 depois dele (MediaTitleSlotWidth, 48390);
// título de 150 no máximo (kMediaTitleLimitDefault, 42981).
#include "aplicativo/media_binding.h"
#include "aplicativo/sound_binding.h"
#include "apoio/fake_media_source.h"
#include "apoio/fake_sound_source.h"
#include "apoio/teste.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QImage>
#include <QQuickItem>
#include <QQuickView>
#include <QTemporaryDir>
#include <QWheelEvent>

struct Cena {
    FakeSoundSource som;
    FakeMediaSource midia;
    IslandModel modelo;
    QQuickView ilha;
    QQuickView painel;

    static constexpr int kLargura = 800, kAltura = 700;

    explicit Cena(const MediaOptions &opcoes = MediaOptions())
    {
        bindSoundSource(som, modelo);
        bindMediaSource(midia, modelo);
        modelo.media()->setOptions(opcoes);
        modelo.setLocale(QLocale(QLocale::Portuguese, QLocale::Brazil));
        modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 1, 50)));
        loadIslandSurface(ilha, &modelo, QSize(kLargura, kAltura));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(kLargura, kAltura);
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
    QQuickItem *item(const QString &nome) const { return procura(ilha.rootObject(), nome); }
    QQuickItem *noPainel(const QString &nome) const { return procura(painel.rootObject(), nome); }
    static QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
    int larguraDaPilula() const { return ilha.rootObject()->property("pilulaAberta").toRectF().toRect().width(); }

    // As linhas e colunas só se arrumam ao desenhar, e a janela segue a largura da
    // superfície no laço de eventos: desenha antes de medir ou clicar.
    void desenha()
    {
        QCoreApplication::processEvents();
        (void)ilha.grabWindow();
        if (painel.isVisible())
            (void)painel.grabWindow();
    }

    void roda(QQuickItem *sobre, int delta)
    {
        desenha();
        const QPoint onde = meio(sobre);
        QWheelEvent evento(onde, ilha.mapToGlobal(onde), QPoint(), QPoint(0, delta), Qt::NoButton, {},
                           Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(&ilha, &evento);
    }
    void clicaNaIlha(const QString &nome)
    {
        desenha();
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio(item(nome)));
    }
    void clicaNoPainel(const QString &nome)
    {
        desenha();
        QTest::mouseClick(&painel, Qt::LeftButton, {}, meio(noPainel(nome)));
    }
    void abre()
    {
        clicaNaIlha(QStringLiteral("midia"));
        (void)QTest::qWaitForWindowExposed(&painel);
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, 5));
        desenha();
    }
};

class TesteMidiaImagem : public QObject {
    Q_OBJECT

    static MediaPlayer tocador(const QString &id, MediaPlayer::Status status = MediaPlayer::Playing)
    {
        return FakeMediaSource::player(id, status);
    }

private slots:
    // Na ordem usual do mod (PillGroup): volume, relógio, o que está tocando.
    void oItemFicaNaPilulaDepoisDoRelogio()
    {
        Cena cena;
        QVERIFY(!cena.item(QStringLiteral("midia"))->isVisible());
        const int semItem = cena.larguraDaPilula();
        cena.midia.set({tocador(QStringLiteral("um"))});
        QVERIFY(cena.item(QStringLiteral("midia"))->isVisible());
        cena.desenha();
        QVERIFY(Cena::meio(cena.item(QStringLiteral("midia"))).x() > Cena::meio(cena.item(QStringLiteral("hora"))).x());
        QVERIFY(Cena::meio(cena.item(QStringLiteral("hora"))).x() > Cena::meio(cena.item(QStringLiteral("volume"))).x());
        // Só a nota: uma vaga de ícone (26) e o espaço entre itens (6) a mais.
        QCOMPARE(cena.larguraDaPilula(), semItem + 26 + 6);
        QVERIFY(!cena.item(QStringLiteral("botoesDeMidia"))->isVisible());
    }

    void aCapaEOTituloTemALarguraEscolhida()
    {
        MediaOptions opcoes;
        opcoes.title = true;
        Cena cena(opcoes);
        MediaPlayer longo = tocador(QStringLiteral("um"));
        longo.title = QStringLiteral("Um título muito comprido que passa da largura escolhida para ele");
        cena.midia.set({longo});
        QCOMPARE(cena.item(QStringLiteral("tituloNaPilula"))->width(), 150.0);
        QCOMPARE(cena.item(QStringLiteral("midia"))->width(), 18.0 + 8 + 150 + 4);
        opcoes.titleLimit = 200;
        cena.modelo.media()->setOptions(opcoes);
        QCOMPARE(cena.item(QStringLiteral("midia"))->width(), 18.0 + 8 + 200 + 4);
        // Rola só com a opção, e enquanto toca.
        QVERIFY(!cena.item(QStringLiteral("tituloNaPilula"))->property("rola").toBool());
        opcoes.marquee = true;
        cena.modelo.media()->setOptions(opcoes);
        QVERIFY(cena.item(QStringLiteral("tituloNaPilula"))->property("rola").toBool());
        // Um título curto ocupa só o que precisa.
        cena.midia.set({tocador(QStringLiteral("um"))});
        QVERIFY(cena.item(QStringLiteral("tituloNaPilula"))->width() < 150);
        QVERIFY(!cena.item(QStringLiteral("tituloNaPilula"))->property("rola").toBool());
        // Só a capa.
        opcoes.coverOnly = true;
        cena.modelo.media()->setOptions(opcoes);
        QCOMPARE(cena.item(QStringLiteral("midia"))->width(), 18.0);
        QVERIFY(cena.item(QStringLiteral("capaNaPilula"))->isVisible());
    }

    void osBotoesNaPilulaControlamOReprodutor()
    {
        MediaOptions opcoes;
        opcoes.buttons = true;
        Cena cena(opcoes);
        cena.midia.set({tocador(QStringLiteral("um"))});
        cena.desenha();
        QCOMPARE(cena.item(QStringLiteral("botoesDeMidia"))->width(), 3 * 26.0);
        cena.clicaNaIlha(QStringLiteral("botaoDeMidia-tocar"));
        cena.clicaNaIlha(QStringLiteral("botaoDeMidia-proxima"));
        cena.clicaNaIlha(QStringLiteral("botaoDeMidia-anterior"));
        QCOMPARE(cena.midia.writes, (QStringList{QStringLiteral("tocar/pausar um"), QStringLiteral("próxima um"),
                                                 QStringLiteral("anterior um")}));
        // Os botões não abrem o painel.
        QCOMPARE(cena.modelo.openPanel(), QString());
        opcoes.playOnly = true;
        cena.modelo.media()->setOptions(opcoes);
        cena.desenha();
        QCOMPARE(cena.item(QStringLiteral("botoesDeMidia"))->width(), 26.0);
        QVERIFY(!cena.item(QStringLiteral("botaoDeMidia-proxima")));
    }

    // Botões maiores (islandMediaButtonsSize), mas nunca mais altos que a pílula: com a pílula
    // de 30, o ícone de 15 cresce até 24, 1,6 vez (mod: MediaButtonsFit, 48384).
    void osBotoesDaPilulaCrescemAteCaberem()
    {
        MediaOptions opcoes;
        opcoes.buttons = true;
        opcoes.buttonsSize = 150;
        Cena cena(opcoes);
        cena.midia.set({tocador(QStringLiteral("um"))});
        cena.desenha();
        QCOMPARE(cena.item(QStringLiteral("botoesDeMidia"))->width(), 3 * 39.0);
        opcoes.buttonsSize = 200;
        cena.modelo.media()->setOptions(opcoes);
        cena.desenha();
        QCOMPARE(cena.item(QStringLiteral("botoesDeMidia"))->width(), 3 * 42.0);
        cena.clicaNaIlha(QStringLiteral("botaoDeMidia-proxima"));
        QCOMPARE(cena.midia.writes, QStringList{QStringLiteral("próxima um")});
    }

    // Um título curto leva o artista ao lado (mod: kMediaTitleShortWidth, 90).
    void oTituloCurtoLevaOArtista()
    {
        MediaOptions opcoes;
        opcoes.title = true;
        Cena cena(opcoes);
        MediaPlayer curto = tocador(QStringLiteral("um"));
        curto.title = QStringLiteral("Wave");
        cena.midia.set({curto});
        QCOMPARE(cena.item(QStringLiteral("tituloNaPilula"))->property("text").toString(),
                 QStringLiteral("Wave · Tom Jobim"));
        cena.midia.set({tocador(QStringLiteral("um"))});
        QCOMPARE(cena.item(QStringLiteral("tituloNaPilula"))->property("text").toString(),
                 QStringLiteral("Garota de Ipanema"));
    }

    // Outra música: o título de antes sobe e sai enquanto o novo chega, com as animações
    // todas; com as parciais, a troca é na hora (decoração).
    void aTrocaDeMusicaAnimaOTitulo()
    {
        MediaOptions opcoes;
        opcoes.title = true;
        Cena cena(opcoes);
        cena.midia.set({tocador(QStringLiteral("um"))});
        MediaPlayer outra = tocador(QStringLiteral("um"));
        outra.title = QStringLiteral("Chega de Saudade");
        cena.midia.set({outra});
        QQuickItem *antes = cena.item(QStringLiteral("tituloAntes"));
        QVERIFY(antes->isVisible());
        QCOMPARE(antes->property("text").toString(), QStringLiteral("Garota de Ipanema"));
        QVERIFY(cena.item(QStringLiteral("tituloNaPilula"))->y() > 0);
        QMetaObject::invokeMethod(cena.ilha.rootObject(), "avancar", Q_ARG(QVariant, 2));
        QVERIFY(!antes->isVisible());
        QCOMPARE(cena.item(QStringLiteral("tituloNaPilula"))->y(), 0.0);

        cena.modelo.setAnimations(true, 1, 100, 0);
        cena.midia.set({tocador(QStringLiteral("um"))});
        QVERIFY(!antes->isVisible());
        QCOMPARE(cena.item(QStringLiteral("tituloNaPilula"))->y(), 0.0);
    }

    // islandMusicLine: minimizada enquanto toca, a linha vira uma pílula fina de 18 encostada
    // na borda, com a capa de 12 e as barras do visualizador a 3/4 ao lado, sete de 2 com 1 entre
    // elas (mod: MusicLineRect, 27964; VizLook, 27924); o mouse nela traz a ilha de volta.
    // Parada há mais de 3 s, volta a ser a linha.
    void aLinhaMinimizadaMostraACapaEnquantoToca()
    {
        MediaOptions opcoes;
        opcoes.musicLine = true;
        Cena cena(opcoes);
        cena.midia.set({tocador(QStringLiteral("um"))});
        cena.modelo.clickArrow();
        QVERIFY(cena.modelo.minimized());
        QMetaObject::invokeMethod(cena.ilha.rootObject(), "avancar", Q_ARG(QVariant, 5));
        cena.desenha();
        QQuickItem *pilula = cena.item(QStringLiteral("pilula"));
        const QRectF fina = pilula->mapRectToScene(QRectF(0, 0, pilula->width(), pilula->height()));
        QCOMPARE(fina.bottom(), 18.0);
        QCOMPARE(fina.width(), 12.0 + 6 + 20 + 20);
        QQuickItem *barras = cena.item(QStringLiteral("barrasNaLinha"));
        QVERIFY(barras && barras->isVisible());
        QCOMPARE(barras->width(), 20.0);
        QQuickItem *capa = cena.item(QStringLiteral("capaNaLinha"));
        QVERIFY(capa && capa->isVisible() && capa->opacity() > 0.9);
        QCOMPARE(capa->width(), 12.0);
        // Tinta escura (o fundo da pílula), não o cinza da linha, sob a capa.
        const QImage imagem = cena.ilha.grabWindow();
        const QColor fundo = imagem.pixelColor(QPointF(fina.right() - 4, 9).toPoint());
        QVERIFY2(fundo.alpha() > 200 && fundo.lightness() < 40, qPrintable(fundo.name(QColor::HexArgb)));
        // Até o pé dela, o clique traz a ilha de volta, como na linha.
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, QPointF(fina.center().x(), 15).toPoint());
        QVERIFY(!cena.modelo.minimized());
        // E cresce dela até a pílula, sem virar a linha cinza no caminho.
        QMetaObject::invokeMethod(cena.ilha.rootObject(), "avancar", Q_ARG(QVariant, 0.02));
        QVERIFY(capa->isVisible() && capa->opacity() > 0);
        QVERIFY(pilula->width() >= 12.0 + 6 + 20);

        // Em pausa há mais de 3 s: a linha de sempre.
        cena.modelo.clickArrow();
        QTest::mouseMove(&cena.ilha, QPoint(1, cena.ilha.height() - 1));
        cena.midia.set({tocador(QStringLiteral("um"), MediaPlayer::Paused)});
        cena.modelo.advanceTime(3.5);
        QMetaObject::invokeMethod(cena.ilha.rootObject(), "avancar", Q_ARG(QVariant, 5));
        cena.desenha();
        const QRectF linha = pilula->mapRectToScene(QRectF(0, 0, pilula->width(), pilula->height()));
        QCOMPARE(linha.size(), QSizeF(72, 5));
        QVERIFY(!capa->isVisible() || capa->opacity() == 0);
    }

    // A pílula pequena de só o relógio, tocando: a capa e as barras antes da hora, e a pílula larga
    // o que elas ocupam a mais (mod: DrawHiddenPillContents, 103315-103326, e HiddenClockRect,
    // 103489-103495). Sem música, é só a hora.
    void aPilulaPequenaDoRelogioTemACapaEAsBarrasAntesDaHora()
    {
        MediaOptions opcoes;
        opcoes.musicLine = true;
        Cena cena(opcoes);
        cena.modelo.setHideClock(true);
        cena.modelo.setAutoHide(true);
        cena.modelo.advanceTime(0.8);
        QMetaObject::invokeMethod(cena.ilha.rootObject(), "avancar", Q_ARG(QVariant, 5));
        QQuickItem *pilula = cena.item(QStringLiteral("pilula"));
        QQuickItem *hora = cena.item(QStringLiteral("horaEscondida"));
        QVERIFY(cena.modelo.hiddenClock());
        QQuickItem *capa = cena.item(QStringLiteral("capaNaLinha"));
        QVERIFY(!capa->isVisible());
        const qreal semMusica = pilula->width();

        cena.midia.set({tocador(QStringLiteral("um"))});
        QMetaObject::invokeMethod(cena.ilha.rootObject(), "avancar", Q_ARG(QVariant, 5));
        QQuickItem *barras = cena.item(QStringLiteral("barrasNaLinha"));
        QVERIFY(capa->isVisible() && barras->isVisible());
        // Capa de 12, 6 até as barras (20 de largura), 8 até a hora: 46 a mais.
        QVERIFY(qAbs(pilula->width() - (semMusica + 12 + 6 + 20 + 8)) <= 1);
        QCOMPARE(barras->x(), capa->x() + 12 + 6);
        QVERIFY(qAbs(hora->x() - (barras->x() + 20 + 8)) <= 1);
        const QRectF pequena = pilula->mapRectToScene(QRectF(0, 0, pilula->width(), pilula->height()));
        QVERIFY(capa->x() >= pequena.left() && hora->x() + hora->implicitWidth() <= pequena.right() + 1);
        QVERIFY(qAbs(capa->y() + capa->height() / 2 - pequena.center().y()) <= 1);
    }

    // Com a ilha embaixo, a pílula fina encosta na borda de baixo.
    void aLinhaComACapaEncostaNaBordaDeBaixo()
    {
        MediaOptions opcoes;
        opcoes.musicLine = true;
        Cena cena(opcoes);
        cena.modelo.setPlace(500, 1000);
        cena.midia.set({tocador(QStringLiteral("um"))});
        cena.modelo.clickArrow();
        QMetaObject::invokeMethod(cena.ilha.rootObject(), "avancar", Q_ARG(QVariant, 5));
        cena.desenha();
        QQuickItem *pilula = cena.item(QStringLiteral("pilula"));
        const QRectF fina = pilula->mapRectToScene(QRectF(0, 0, pilula->width(), pilula->height()));
        QCOMPARE(fina.top(), cena.ilha.height() - 18.0);
        QQuickItem *capa = cena.item(QStringLiteral("capaNaLinha"));
        const QRectF ondeACapa = capa->mapRectToScene(QRectF(0, 0, capa->width(), capa->height()));
        QCOMPARE(ondeACapa.top(), cena.ilha.height() - 18.0 + 3);
    }

    // A roda sobre o item muda o volume; com a opção, troca de música.
    void aRodaNoItemMudaOVolumeOuTrocaDeMusica()
    {
        MediaOptions opcoes;
        Cena cena(opcoes);
        cena.midia.set({tocador(QStringLiteral("um"))});
        cena.roda(cena.item(QStringLiteral("midia")), 120);
        QCOMPARE(cena.modelo.sound()->percentText(), QStringLiteral("52%"));
        QCOMPARE(cena.midia.writes, QStringList());
        opcoes.wheel = true;
        cena.modelo.media()->setOptions(opcoes);
        cena.roda(cena.item(QStringLiteral("midia")), -120);
        QCOMPARE(cena.midia.writes, QStringList{QStringLiteral("próxima um")});
        QCOMPARE(cena.modelo.sound()->percentText(), QStringLiteral("52%"));
    }

    static void acha(QQuickItem *em, const QString &nome, QList<QQuickItem *> &achados)
    {
        if (em->objectName() == nome)
            achados << em;
        for (QQuickItem *filho : em->childItems())
            acha(filho, nome, achados);
    }
    static QList<QQuickItem *> todos(QQuickItem *raiz, const QString &nome)
    {
        QList<QQuickItem *> achados;
        acha(raiz, nome, achados);
        return achados;
    }

    // Mod 94819, 94923 e 96479-96509: trocando de música, o tocador de antes esmaece e sai 8 para o lado
    // enquanto o novo entra do outro (0,42 s); depois fica só o novo, no lugar. Abrir não mistura.
    void aTrocaDeMusicaMisturaOTocadorDeAntesComOde()
    {
        Cena cena;
        cena.midia.set({tocador(QStringLiteral("um"))});
        cena.abre();
        const auto avanca = [&](double segundos) {
            QMetaObject::invokeMethod(cena.painel.rootObject(), "avancar", Q_ARG(QVariant, segundos));
        };
        QCOMPARE(todos(cena.painel.rootObject(), QStringLiteral("musica")).size(), 1); // abrir não mistura
        QQuickItem *agora = todos(cena.painel.rootObject(), QStringLiteral("musica"))[0];
        QQuickItem *camadaDeAgora = agora->parentItem();
        const qreal x0 = camadaDeAgora->x();
        MediaPlayer outra = tocador(QStringLiteral("um"));
        outra.title = QStringLiteral("Chega de Saudade");
        cena.midia.set({outra});
        QList<QQuickItem *> musicas = todos(cena.painel.rootObject(), QStringLiteral("musica"));
        QCOMPARE(musicas.size(), 2);
        QCOMPARE(musicas[0], agora); // a de agora vem primeiro (os testes a acham)
        QCOMPARE(agora->property("text").toString(), QStringLiteral("Chega de Saudade"));
        QQuickItem *antes = musicas[1];
        QQuickItem *camadaDeAntes = antes->parentItem();
        QCOMPARE(antes->property("text").toString(), QStringLiteral("Garota de Ipanema"));
        // No começo o de antes está no lugar dele, inteiro, e o novo, 8 para o lado e apagado.
        QCOMPARE(camadaDeAntes->opacity(), 1.0);
        QCOMPARE(camadaDeAntes->x(), x0);
        QCOMPARE(camadaDeAgora->opacity(), 0.0);
        QCOMPARE(camadaDeAgora->x(), x0 + 8);
        avanca(0.1);
        QVERIFY(camadaDeAntes->opacity() > 0 && camadaDeAntes->opacity() < 1);
        QVERIFY(camadaDeAgora->opacity() > 0 && camadaDeAgora->opacity() < 1);
        QVERIFY(camadaDeAntes->x() < x0);
        QVERIFY(camadaDeAgora->x() > x0 && camadaDeAgora->x() < x0 + 8);
        // O de antes não recebe o mouse.
        QVERIFY(!camadaDeAntes->isEnabled());
        // E as duas camadas, com a opacidade do grupo, desenham.
        QVERIFY(!cena.painel.grabWindow().isNull());
        avanca(5);
        QCOMPARE(todos(cena.painel.rootObject(), QStringLiteral("musica")).size(), 1);
        QCOMPARE(camadaDeAgora->opacity(), 1.0);
        QCOMPARE(camadaDeAgora->x(), x0);
    }

    // Sem as animações todas a música nova entra de uma vez (94813 e 94923).
    void semAsAnimacoesTodasOTocadorNovoEntraDeUmaVez_data()
    {
        QTest::addColumn<int>("nivel");
        QTest::newRow("parciais") << 1;
        QTest::newRow("nenhuma") << 2;
    }

    void semAsAnimacoesTodasOTocadorNovoEntraDeUmaVez()
    {
        QFETCH(int, nivel);
        Cena cena;
        cena.modelo.setAnimations(true, nivel, 100, 0);
        cena.midia.set({tocador(QStringLiteral("um"))});
        cena.abre();
        MediaPlayer outra = tocador(QStringLiteral("um"));
        outra.title = QStringLiteral("Chega de Saudade");
        cena.midia.set({outra});
        QCOMPARE(todos(cena.painel.rootObject(), QStringLiteral("musica")).size(), 1);
        QQuickItem *musica = todos(cena.painel.rootObject(), QStringLiteral("musica"))[0];
        QCOMPARE(musica->property("text").toString(), QStringLiteral("Chega de Saudade"));
        QCOMPARE(musica->parentItem()->opacity(), 1.0);
    }

    void oPainelMostraOQueTocaEControlaOReprodutor()
    {
        Cena cena;
        MediaPlayer um = tocador(QStringLiteral("um"));
        um.artist = QStringLiteral("Antônio Carlos Jobim e Vinicius de Moraes, com a orquestra inteira");
        cena.midia.set({um});
        cena.abre();
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("media"));
        QQuickItem *musica = cena.noPainel(QStringLiteral("musica"));
        QVERIFY(musica);
        QCOMPARE(musica->property("text").toString(), QStringLiteral("Garota de Ipanema"));
        QVERIFY(!musica->property("rola").toBool());
        // O artista longo rola.
        QVERIFY(cena.noPainel(QStringLiteral("artista"))->property("rola").toBool());
        QCOMPARE(cena.noPainel(QStringLiteral("decorrido"))->property("text").toString(), QStringLiteral("0:30"));
        QCOMPARE(cena.noPainel(QStringLiteral("restante"))->property("text").toString(), QStringLiteral("-2:50"));
        // A capa traz o aplicativo para a frente; os controles pedem ao reprodutor.
        cena.clicaNoPainel(QStringLiteral("capa"));
        cena.clicaNoPainel(QStringLiteral("controle-tocar"));
        cena.clicaNoPainel(QStringLiteral("controle-proxima"));
        QCOMPARE(cena.midia.writes, (QStringList{QStringLiteral("para a frente um"), QStringLiteral("tocar/pausar um"),
                                                 QStringLiteral("próxima um")}));
        // A linha do tempo: o meio dela é o meio da música.
        cena.desenha();
        QQuickItem *linha = cena.noPainel(QStringLiteral("linhaDoTempo"));
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(linha));
        const QString ponto = cena.midia.writes.last();
        QVERIFY2(ponto.startsWith(QStringLiteral("ponto um ")), qPrintable(ponto));
        QVERIFY2(qAbs(ponto.section(QLatin1Char(' '), 2).toDouble() - 100) < 2, qPrintable(ponto));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("media"));
    }

    void oPainelTemOVolumeDoAplicativoEODoDispositivo()
    {
        Cena cena;
        cena.midia.set({tocador(QStringLiteral("um"))});
        cena.abre();
        QVERIFY(cena.noPainel(QStringLiteral("volumeDoDispositivo"))->isVisible());
        QVERIFY(!cena.noPainel(QStringLiteral("volumeDoAplicativo"))->isVisible());
        SoundState estado = cena.som.state();
        estado.streams = {SoundStream{8, QStringLiteral("Tocador um"), {}, QStringLiteral("um"), 0, 0.4}};
        cena.som.set(estado);
        QVERIFY(cena.noPainel(QStringLiteral("volumeDoAplicativo"))->isVisible());
        // O clique no fim do controle do aplicativo: o volume dele, não o do dispositivo.
        cena.desenha();
        QQuickItem *controle = cena.noPainel(QStringLiteral("volumeDoAplicativoControle"));
        const QPoint fim = controle->mapToScene(QPointF(controle->width() - 1, controle->height() / 2)).toPoint();
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, fim);
        QVERIFY2(cena.som.writes.value(0).startsWith(QStringLiteral("volume de 8 ")), qPrintable(cena.som.writes.join(',')));
        QCOMPARE(cena.modelo.sound()->volume(), 0.5);
    }

    // O mixer lista todos os aplicativos com som e começa recolhido a cada abertura.
    void oMixerComecaRecolhidoEListaTodosOsAplicativos()
    {
        Cena cena;
        cena.som.addStream(7, QStringLiteral("Navegador"), 0.8);
        cena.som.addStream(9, QStringLiteral("Jogo sem controle de mídia"), 0.3);
        cena.midia.set({tocador(QStringLiteral("um"))});
        cena.abre();
        QVERIFY(!cena.noPainel(QStringLiteral("mixer"))->isVisible());
        const qreal recolhido = cena.noPainel(QStringLiteral("abreOMixer"))->parentItem()->height();
        cena.clicaNoPainel(QStringLiteral("abreOMixer"));
        QVERIFY(cena.noPainel(QStringLiteral("mixer"))->isVisible());
        QVERIFY(cena.noPainel(QStringLiteral("aplicativoNoMixer0")));
        QVERIFY(cena.noPainel(QStringLiteral("aplicativoNoMixer1")));
        cena.desenha();
        QVERIFY(cena.noPainel(QStringLiteral("abreOMixer"))->parentItem()->height() > recolhido);
        // O ícone silencia o aplicativo.
        cena.desenha();
        QQuickItem *linha = cena.noPainel(QStringLiteral("volumeNoMixer1"));
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, linha->mapToScene(QPointF(18, 18)).toPoint());
        QCOMPARE(cena.som.writes, QStringList{QStringLiteral("mudo de 9 1")});

        cena.modelo.closePanel();
        cena.abre();
        QVERIFY(!cena.noPainel(QStringLiteral("mixer"))->isVisible());
    }

    void asFichasEscolhemOAplicativo()
    {
        Cena cena;
        MediaPlayer dois = tocador(QStringLiteral("dois"));
        dois.status = MediaPlayer::Paused;
        dois.title = QStringLiteral("Chega de Saudade");
        cena.midia.set({tocador(QStringLiteral("um"))});
        cena.abre();
        QVERIFY(!cena.noPainel(QStringLiteral("fichas"))->isVisible());
        cena.midia.set({tocador(QStringLiteral("um")), dois});
        QVERIFY(cena.noPainel(QStringLiteral("fichas"))->isVisible());
        QCOMPARE(cena.noPainel(QStringLiteral("ficha0"))->property("escolhida").toBool(), true);
        cena.clicaNoPainel(QStringLiteral("ficha2"));
        QCOMPARE(cena.modelo.media()->chosen(), QStringLiteral("dois"));
        QCOMPARE(cena.noPainel(QStringLiteral("musica"))->property("text").toString(), QStringLiteral("Chega de Saudade"));
        cena.clicaNoPainel(QStringLiteral("ficha0"));
        QCOMPARE(cena.modelo.media()->chosen(), QString());
    }

    // Enquanto toca, a linha do tempo anda a cada décimo de segundo: um clique que dura
    // mais que isso ainda vale, na ficha e no botão da pílula.
    void oCliqueValeMesmoComOTempoAndando()
    {
        MediaOptions opcoes;
        opcoes.buttons = true;
        Cena cena(opcoes);
        MediaPlayer dois = tocador(QStringLiteral("dois"));
        dois.status = MediaPlayer::Paused;
        cena.midia.set({tocador(QStringLiteral("um")), dois});
        cena.desenha();
        const QPoint botao = Cena::meio(cena.item(QStringLiteral("botaoDeMidia-proxima")));
        QTest::mousePress(&cena.ilha, Qt::LeftButton, {}, botao);
        cena.modelo.advanceTime(0.1);
        cena.desenha();
        QTest::mouseRelease(&cena.ilha, Qt::LeftButton, {}, botao);
        QCOMPARE(cena.midia.writes, QStringList{QStringLiteral("próxima um")});

        cena.abre();
        const QPoint ficha = Cena::meio(cena.noPainel(QStringLiteral("ficha2")));
        QTest::mousePress(&cena.painel, Qt::LeftButton, {}, ficha);
        cena.modelo.advanceTime(0.1);
        cena.desenha();
        QTest::mouseRelease(&cena.painel, Qt::LeftButton, {}, ficha);
        QCOMPARE(cena.modelo.media()->chosen(), QStringLiteral("dois"));
    }

    // As cinco aparências do painel: a capa onde o mod a põe (MediaPlayerLayout, 48549, a
    // partir do espaço interno de 16 do painel), e os controles e a capa respondem em todas.
    void asAparenciasDoPainel_data()
    {
        QTest::addColumn<int>("aparencia");
        QTest::addColumn<QRect>("capa");
        QTest::newRow("usual") << 0 << QRect(0, 0, 96, 96);
        QTest::newRow("Pixel") << 1 << QRect(-6, 0, 380, 184);
        QTest::newRow("One UI") << 2 << QRect(14, 20, 56, 56);
        QTest::newRow("Windows 11") << 3 << QRect(272, 14, 88, 88);
        QTest::newRow("só a capa") << 4 << QRect(56, 0, 256, 256);
    }
    void asAparenciasDoPainel()
    {
        QFETCH(int, aparencia);
        QFETCH(QRect, capa);
        MediaOptions opcoes;
        opcoes.style = aparencia;
        Cena cena(opcoes);
        cena.midia.set({tocador(QStringLiteral("um"))});
        cena.abre();
        QQuickItem *tocador = cena.noPainel(QStringLiteral("tocador"));
        QQuickItem *item = cena.noPainel(QStringLiteral("capa"));
        QCOMPARE(item->mapRectToItem(tocador, QRectF(0, 0, item->width(), item->height())).toRect(), capa);
        // As partes não passam umas por cima das outras onde não devem: a música fora da capa,
        // menos no Pixel e no "só a capa", em que a capa é o fundo.
        QQuickItem *musica = cena.noPainel(QStringLiteral("musica"));
        const QRectF ondeAMusica = musica->mapRectToItem(tocador, QRectF(0, 0, musica->width(), musica->height()));
        QCOMPARE(QRectF(capa).intersects(ondeAMusica), aparencia == 1 || aparencia == 4);
        cena.clicaNoPainel(QStringLiteral("controle-tocar"));
        cena.clicaNoPainel(QStringLiteral("controle-proxima"));
        cena.clicaNoPainel(QStringLiteral("controle-anterior"));
        cena.desenha();
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {},
                          item->mapToScene(QPointF(item->width() / 2, 4)).toPoint());
        QCOMPARE(cena.midia.writes, (QStringList{QStringLiteral("tocar/pausar um"), QStringLiteral("próxima um"),
                                                 QStringLiteral("anterior um"), QStringLiteral("para a frente um")}));
        // O tocador inteiro cabe no painel.
        QVERIFY(tocador->height() > capa.bottom());
    }

    // O tamanho maior: o painel inteiro cresce, e os toques continuam caindo nos controles.
    void oPainelCresceComOTamanho()
    {
        MediaOptions opcoes;
        opcoes.panelSize = 150;
        Cena cena(opcoes);
        cena.midia.set({tocador(QStringLiteral("um"))});
        cena.abre();
        QQuickItem *capa = cena.noPainel(QStringLiteral("capa"));
        QCOMPARE(capa->mapRectToScene(QRectF(0, 0, capa->width(), capa->height())).size().toSize(), QSize(144, 144));
        // O painel inteiro, espaço interno junto: 400 × 1,5.
        QQuickItem *painel = cena.painel.rootObject()->findChild<QQuickItem *>(QStringLiteral("painel"));
        QCOMPARE(painel->property("alvo").toRectF().width(), 600.0);
        cena.clicaNoPainel(QStringLiteral("controle-proxima"));
        QCOMPARE(cena.midia.writes, QStringList{QStringLiteral("próxima um")});
    }

    // O tamanho do painel de mídia soma-se ao dos painéis (islandPanelSize), sem passar do
    // que a tela deixa: altura ÷ 300 (mod: MediaPanelScale, 48371).
    void oTamanhoDaMidiaSomaSeAoDosPaineis_data()
    {
        QTest::addColumn<int>("paineis");
        QTest::addColumn<int>("midia");
        QTest::addColumn<int>("capa");
        QTest::newRow("só os painéis") << 120 << 100 << 115; // 96 × 1,2
        QTest::newRow("os dois") << 120 << 150 << 173;       // 96 × 1,8
        QTest::newRow("até a tela") << 150 << 200 << 224;    // 96 × 700 ÷ 300
    }
    void oTamanhoDaMidiaSomaSeAoDosPaineis()
    {
        QFETCH(int, paineis);
        QFETCH(int, midia);
        QFETCH(int, capa);
        MediaOptions opcoes;
        opcoes.panelSize = midia;
        Cena cena(opcoes);
        LookOptions aparencia;
        aparencia.panelSize = paineis;
        cena.modelo.look()->setOptions(aparencia);
        cena.midia.set({tocador(QStringLiteral("um"))});
        cena.abre();
        QQuickItem *c = cena.noPainel(QStringLiteral("capa"));
        QCOMPARE(qRound(c->mapRectToScene(QRectF(0, 0, c->width(), c->height())).width()), capa);
        cena.clicaNoPainel(QStringLiteral("controle-proxima"));
        QCOMPARE(cena.midia.writes, QStringList{QStringLiteral("próxima um")});
    }

    // As cores do Pixel saem da capa: com uma capa vermelha, o cartão e o tocar puxam para
    // o vermelho; sem capa, para o destaque.
    void oPixelTomaAsCoresDaCapa()
    {
        QTemporaryDir pasta;
        QImage vermelha(32, 32, QImage::Format_RGB32);
        vermelha.fill(QColor(220, 30, 30));
        const QString arquivo = pasta.filePath(QStringLiteral("capa.png"));
        QVERIFY(vermelha.save(arquivo));
        MediaOptions opcoes;
        opcoes.style = 1;
        Cena cena(opcoes);
        MediaPlayer um = tocador(QStringLiteral("um"));
        um.artUrl = QUrl::fromLocalFile(arquivo).toString();
        cena.midia.set({um});
        cena.abre();
        QTRY_VERIFY(cena.noPainel(QStringLiteral("capa"))->property("color").value<QColor>() != QColor());
        QQuickItem *tocar = cena.noPainel(QStringLiteral("controle-tocar"));
        QTRY_VERIFY2(tocar->property("color").value<QColor>().red() > tocar->property("color").value<QColor>().green() + 20,
                     qPrintable(tocar->property("color").value<QColor>().name()));
        // A capa vermelha sob a sombra (a imagem carrega à parte: espera por ela).
        const QQuickItem *capa = cena.noPainel(QStringLiteral("capa"));
        const QPoint ponto = capa->mapToScene(QPointF(capa->width() / 2, 40)).toPoint();
        QColor meio;
        QTRY_VERIFY2((meio = cena.painel.grabWindow().pixelColor(ponto), meio.red() > 120), qPrintable(meio.name()));
        QVERIFY2(meio.red() > meio.green() + 40 && meio.red() > meio.blue() + 40, qPrintable(meio.name()));
    }

    // A linha ondulada do Pixel anda enquanto toca, com as animações todas; parada, com as
    // parciais (as decorações vão na hora) e reta em pausa.
    void aLinhaDoPixelOndulaEnquantoToca()
    {
        MediaOptions opcoes;
        opcoes.style = 1;
        Cena cena(opcoes);
        cena.midia.set({tocador(QStringLiteral("um"))});
        cena.abre();
        QQuickItem *onda = cena.noPainel(QStringLiteral("onda"));
        QVERIFY(onda && onda->isVisible() && onda->width() > 0);
        auto retrato = [&] {
            // Sem a pílula em pé que marca onde está.
            const QRectF r = onda->mapRectToScene(QRectF(0, 0, onda->width() - 6, onda->height()));
            return cena.painel.grabWindow().copy(r.toRect());
        };
        auto avanca = [&](double segundos) {
            QMetaObject::invokeMethod(cena.painel.rootObject(), "avancar", Q_ARG(QVariant, segundos));
        };
        avanca(1); // a onda cresce
        const QImage antes = retrato();
        avanca(0.4);
        QVERIFY(retrato() != antes);
        // Fora do meio da linha há tinta: a onda tem altura.
        auto alturaDaTinta = [](const QImage &imagem) {
            int topo = imagem.height(), base = -1;
            const QRgb fundo = imagem.pixel(0, 0);
            for (int y = 0; y < imagem.height(); ++y)
                for (int x = 0; x < imagem.width(); ++x)
                    if (imagem.pixel(x, y) != fundo) {
                        topo = std::min(topo, y);
                        base = std::max(base, y);
                    }
            return base - topo + 1;
        };
        QVERIFY2(alturaDaTinta(retrato()) >= 4, qPrintable(QString::number(alturaDaTinta(retrato()))));

        cena.modelo.setAnimations(true, 1, 100, 0);
        const QImage parada = retrato();
        avanca(0.4);
        QCOMPARE(retrato(), parada);

        cena.midia.set({tocador(QStringLiteral("um"), MediaPlayer::Paused)});
        avanca(0.1);
        QVERIFY2(alturaDaTinta(retrato()) <= 3, qPrintable(QString::number(alturaDaTinta(retrato()))));
    }

    // A dica do item, na ponta oposta à seta, cabe centrada nele.
    void aDicaDoItemCabeCentradaNele()
    {
        MediaOptions opcoes;
        opcoes.title = true;
        Cena cena(opcoes);
        MediaPlayer um = tocador(QStringLiteral("um"));
        um.title = QStringLiteral("Um título comprido o bastante para afastar o item do meio");
        cena.midia.set({um});
        cena.desenha();
        QQuickItem *item = cena.item(QStringLiteral("midia"));
        QTest::mouseMove(&cena.ilha, QPoint(1, 1));
        QTest::mouseMove(&cena.ilha, item->mapToScene(QPointF(4, item->height() / 2)).toPoint());
        QQuickItem *dica = cena.item(QStringLiteral("dica"));
        QTRY_VERIFY(dica->isVisible());
        QCOMPARE(dica->property("text").toString(), QStringLiteral("O que está tocando"));
        cena.desenha();
        const qreal centro = dica->mapToScene(QPointF(dica->width() / 2, 0)).x();
        QVERIFY2(qAbs(centro - Cena::meio(item).x()) <= 1,
                 qPrintable(QStringLiteral("dica em %1, item em %2").arg(centro).arg(Cena::meio(item).x())));
    }
};

ILHA_TEST_MAIN(TesteMidiaImagem)
#include "teste_midia_imagem.moc"
