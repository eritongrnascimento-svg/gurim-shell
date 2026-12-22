// O vidro desenhado fora da tela (decisão 0006, issue 128) e a região que o KWin desfoca: a forma
// exata da pílula, da Barra, do entalhe, dos painéis abertos e da faixa do estilo Fixa, também
// durante as animações e em mais de uma tela. O desfoque é um falso que anota a região pedida para
// cada janela (tests/apoio/fake_window_blur.h): nenhum efeito do KWin é tocado.
#include "aplicativo/network_binding.h"
#include "aplicativo/sound_binding.h"
#include "aplicativo/tray_binding.h"
#include "apoio/fake_network_source.h"
#include "apoio/fake_sound_source.h"
#include "apoio/fake_tray_source.h"
#include "apoio/fake_window_blur.h"
#include "apoio/teste.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QImage>
#include <QQuickItem>
#include <QQuickView>

namespace {
LookOptions vidro(bool luz = false, bool fosco = false)
{
    LookOptions options;
    options.liquidGlass = !fosco;
    options.frosted = fosco;
    options.glassLight = luz;
    return options;
}

// Quantos pixels discordam da região, com um pixel de folga (a borda de luz é traçada sobre o contorno,
// meio pixel para cada lado, e as bordas suavizadas têm meio-tom): pintados de verdade e a mais de um pixel
// da região, ou da região e a mais de um pixel de qualquer coisa pintada.
int discordam(const QImage &image, const QRegion &region, int pintado = 64)
{
    auto pertoDe = [&](int x, int y, auto &&vale) {
        for (int dy = -1; dy <= 1; ++dy)
            for (int dx = -1; dx <= 1; ++dx)
                if (vale(x + dx, y + dy))
                    return true;
        return false;
    };
    auto alfaEm = [&](int x, int y) { return image.valid(x, y) ? qAlpha(image.pixel(x, y)) : 0; };
    int errados = 0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const bool dentro = region.contains(QPoint(x, y));
            bool erro = false;
            if (alfaEm(x, y) >= pintado && !dentro)
                erro = !pertoDe(x, y, [&](int a, int b) { return region.contains(QPoint(a, b)); });
            else if (dentro)
                erro = !pertoDe(x, y, [&](int a, int b) { return alfaEm(a, b) > 0; });
            errados += erro;
        }
    }
    return errados;
}

// Pela árvore do desenho: as linhas de um Repeater não são filhas dele como objetos.
QQuickItem *procura(QQuickItem *em, const QString &nome)
{
    if (em->objectName() == nome && em->isVisible())
        return em;
    for (QQuickItem *filho : em->childItems())
        if (QQuickItem *achado = procura(filho, nome))
            return achado;
    return nullptr;
}
} // namespace

// Uma ilha na superfície dela, com o vidro ligado, o efeito carregado e um desfoque falso.
struct Cena {
    IslandModel modelo;
    FakeWindowBlur desfoque;
    QQuickView ilha;

    explicit Cena(const LookOptions &opcoes = vidro(), int estilo = IslandModel::IslandStyle, bool efeito = true)
    {
        modelo.setNow(QTime(14, 5));
        modelo.setStyle(estilo);
        modelo.look()->setOptions(opcoes);
        modelo.look()->setGlassEnvironment(efeito, false);
        loadIslandSurface(ilha, &modelo, QSize(800, 300), nullptr, nullptr, &desfoque);
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        assentar();
    }
    // As molas e as cores chegam ao fim; a superfície desenha um quadro, e a região vai ao desfoque.
    void assentar()
    {
        QMetaObject::invokeMethod(ilha.rootObject(), "avancar", Q_ARG(QVariant, 5.0));
        modelo.look()->advance(5);
        quadro();
    }
    void quadro()
    {
        ilha.requestUpdate();
        (void)ilha.grabWindow();
    }
    QRegion regiao() { return desfoque.regionOf(&ilha); }
    QImage imagem() { return ilha.grabWindow().convertToFormat(QImage::Format_ARGB32); }
    QRect pilula() { return ilha.rootObject()->property("pilulaAberta").toRectF().toRect(); }
};

class TesteVidroImagem : public QObject {
    Q_OBJECT
private slots:
    // A forma exata da pílula: o desfoque cobre a pílula e deixa de fora os cantos.
    void aRegiaoSegueAFormaDaPilula()
    {
        Cena cena;
        const QRect pilula = cena.pilula();
        const QRegion regiao = cena.regiao();
        QCOMPARE(regiao.boundingRect(), pilula);
        QVERIFY(regiao.contains(pilula.center()));
        QVERIFY(!regiao.contains(pilula.topLeft())); // o canto redondo
        QVERIFY(!regiao.contains(pilula.bottomRight()));
        QVERIFY(regiao.contains(QPoint(pilula.left() + pilula.height() / 2, pilula.center().y())));
        const int errados = discordam(cena.imagem(), regiao);
        QVERIFY2(errados == 0, qPrintable(QString::number(errados)));
    }

    void semOVidroOuSemOEfeitoNaoHaRegiao()
    {
        Cena sem(LookOptions{});
        QVERIFY(sem.regiao().isEmpty());
        Cena semEfeito(vidro(), IslandModel::IslandStyle, false);
        QVERIFY(semEfeito.regiao().isEmpty());
        // O efeito que chega depois traz a região; o que sai a leva embora.
        semEfeito.modelo.look()->setGlassEnvironment(true, false);
        semEfeito.quadro();
        QVERIFY(!semEfeito.regiao().isEmpty());
        semEfeito.modelo.look()->setGlassEnvironment(false, false);
        semEfeito.quadro();
        QVERIFY(semEfeito.regiao().isEmpty());
        // Na economia de energia, a cor lisa.
        semEfeito.modelo.look()->setGlassEnvironment(true, true);
        semEfeito.quadro();
        QVERIFY(semEfeito.regiao().isEmpty());
    }

    // A região vai de novo à janela quando ela é mostrada outra vez (uma superfície nova).
    void aRegiaoVoltaQuandoAJanelaEMostradaDeNovo()
    {
        Cena cena;
        const int antes = cena.desfoque.callsOf(&cena.ilha);
        cena.ilha.hide();
        cena.ilha.show();
        QVERIFY(cena.desfoque.callsOf(&cena.ilha) > antes);
        QCOMPARE(cena.regiao().boundingRect(), cena.pilula());
    }

    // Durante a animação a região é a da forma de cada quadro, e só vai ao desfoque quando muda.
    void aRegiaoAcompanhaAAnimacaoDaPilula()
    {
        Cena cena;
        QMetaObject::invokeMethod(cena.ilha.rootObject(), "avancar", Q_ARG(QVariant, 5.0));
        // A pílula fecha em linha: o vidro vai embora com ela.
        cena.modelo.toggleMinimized();
        QRect larguraAntes = cena.regiao().boundingRect();
        QList<int> larguras;
        for (int i = 0; i < 30; ++i) {
            QMetaObject::invokeMethod(cena.ilha.rootObject(), "avancar", Q_ARG(QVariant, 0.02));
            cena.quadro();
            larguras << cena.regiao().boundingRect().width();
        }
        QMetaObject::invokeMethod(cena.ilha.rootObject(), "avancar", Q_ARG(QVariant, 5.0));
        cena.quadro();
        QVERIFY(cena.regiao().isEmpty()); // a linha não tem vidro
        // Alguma região de passagem encolheu entre a pílula e a linha.
        QVERIFY(std::any_of(larguras.begin(), larguras.end(), [&](int l) { return l > 0 && l < larguraAntes.width(); }) || larguras.contains(0));
        // Reaberta, a região volta à da pílula.
        cena.modelo.toggleMinimized();
        cena.assentar();
        QCOMPARE(cena.regiao().boundingRect(), cena.pilula());
    }

    // A Barra: o vidro cobre a Barra inteira, sem cantos.
    void aRegiaoDaBarraECadaRetanguloDela()
    {
        Cena cena(vidro(), IslandModel::BarStyle);
        QTRY_COMPARE(cena.ilha.size(), QSize(800, 28));
        cena.assentar();
        QCOMPARE(cena.regiao(), QRegion(0, 0, 800, 28));
        QCOMPARE(discordam(cena.imagem(), cena.regiao()), 0);
    }

    // O vidro fosco: na Barra, a região é a da Barra (a tinta de 45%); a Barra transparente mostra o desfoque.
    void oVidroFoscoDaBarraPedeADesfocagemDaBarra()
    {
        Cena cena(vidro(false, true), IslandModel::BarStyle);
        QTRY_COMPARE(cena.ilha.size(), QSize(800, 28));
        cena.assentar();
        QCOMPARE(cena.regiao(), QRegion(0, 0, 800, 28));
        // Tinta de 45% do fundo preto (kFrostedFill, 58704): alfa 115.
        QVERIFY(qAbs(qAlpha(cena.imagem().pixel(300, 5)) - 115) <= 2);
        // A Barra transparente sobre o vidro fosco: só 20% disso (58707), e o desfoque continua.
        cena.modelo.setBarClear(true);
        cena.assentar();
        QCOMPARE(cena.regiao(), QRegion(0, 0, 800, 28));
        QVERIFY(qAbs(qAlpha(cena.imagem().pixel(300, 5)) - 23) <= 2);
        // Sem a Barra transparente nem o vidro fosco ligado, nada.
        cena.modelo.look()->setOptions(LookOptions{});
        cena.assentar();
        QVERIFY(cena.regiao().isEmpty());
    }

    // Um entalhe: o corpo e a curva de cada lado, como a forma de Entalhe.qml.
    void aRegiaoDoEntalheTemOsOmbros()
    {
        IslandModel modelo;
        FakeWindowBlur desfoque;
        modelo.setNow(QTime(14, 5));
        modelo.setPillNotches(1);
        modelo.setNotchCurve(100);
        modelo.look()->setOptions(vidro());
        modelo.look()->setGlassEnvironment(true, false);
        QQuickView view;
        loadIslandSurface(view, &modelo, QSize(800, 300), modelo.notch(1), nullptr, &desfoque);
        view.show();
        (void)QTest::qWaitForWindowExposed(&view);
        QMetaObject::invokeMethod(view.rootObject(), "avancar", Q_ARG(QVariant, 5.0));
        modelo.look()->advance(5);
        view.requestUpdate();
        const QImage imagem = view.grabWindow().convertToFormat(QImage::Format_ARGB32);
        const QRegion regiao = desfoque.regionOf(&view);
        const QRect corpo = view.rootObject()->property("pilulaAberta").toRectF().toRect();
        QVERIFY(regiao.boundingRect().width() > corpo.width()); // os ombros passam do corpo
        QCOMPARE(regiao.boundingRect().top(), corpo.top());
        QVERIFY(regiao.contains(corpo.center()));
        QVERIFY(!regiao.contains(QPoint(corpo.left() - 2, corpo.bottom()))); // fora do ombro, embaixo
        QVERIFY(regiao.contains(QPoint(corpo.left() - 1, corpo.top()))); // o ombro junto à borda de cima
        const int errados = discordam(imagem, regiao);
        // Os mesmos pixels, menos as pontas dos ombros: ali a curva roça a borda de cima, e meio pixel de
        // altura vale três de largura.
        QVERIFY2(errados <= 8, qPrintable(QString::number(errados)));
    }

    // Os painéis: a forma do painel aberto, a cada quadro do crescer, e o aviso.
    void aRegiaoDoPainelCresceComOPainel()
    {
        Cena cena;
        FakeWindowBlur desfoque;
        QQuickView painel;
        painel.resize(800, 300);
        loadPanelSurface(painel, &cena.modelo, cena.ilha.rootObject(), nullptr, &desfoque);
        QVERIFY(desfoque.regionOf(&painel).isEmpty());
        cena.modelo.clickItem(QStringLiteral("clock"), 400);
        (void)QTest::qWaitForWindowExposed(&painel);
        const QRect aberta = cena.ilha.rootObject()->property("pilulaAberta").toRectF().toRect();
        const QRect pilula((800 - aberta.width()) / 2, aberta.y(), aberta.width(), aberta.height()); // no meio da janela dos painéis
        QList<QRect> caixas;
        for (int i = 0; i < 25; ++i) {
            QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, 0.02));
            painel.requestUpdate();
            (void)painel.grabWindow();
            caixas << desfoque.regionOf(&painel).boundingRect();
            // A pílula (91 de largura neste cenário) nunca sob o desfoque do painel (issue 142).
            QVERIFY(!desfoque.regionOf(&painel).intersects(pilula));
        }
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, 5.0));
        painel.requestUpdate();
        const QImage imagem = painel.grabWindow().convertToFormat(QImage::Format_ARGB32);
        const QRegion aberto = desfoque.regionOf(&painel);
        // Crescendo: ao menos duas regiões diferentes antes de chegar à final.
        QVERIFY(QSet<QRect>(caixas.begin(), caixas.end()).size() >= 3);
        QVERIFY(!aberto.isEmpty());
        QVERIFY(aberto.boundingRect().height() > 100);
        const int errados = discordam(imagem, aberto);
        QVERIFY2(errados == 0, qPrintable(QString::number(errados)));
        // Fechado, o desfoque do painel vai embora.
        cena.modelo.closePanel();
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, 5.0));
        painel.requestUpdate();
        (void)painel.grabWindow();
        QTRY_VERIFY(desfoque.regionOf(&painel).isEmpty());
    }

    // A faixa do estilo Fixa com o vidro fosco: o desfoque cobre a faixa inteira.
    void aFaixaDoEstiloFixoPedeODesfoqueDaFaixaInteira()
    {
        Cena cena(vidro(false, true), IslandModel::FixedStyle);
        QVERIFY(cena.modelo.fixedStrip());
        FakeWindowBlur desfoque;
        QQuickView faixa;
        faixa.resize(800, 42);
        loadGlassStrip(faixa, &cena.modelo, cena.ilha.rootObject(), &desfoque);
        faixa.show();
        (void)QTest::qWaitForWindowExposed(&faixa);
        faixa.requestUpdate();
        (void)faixa.grabWindow();
        QCOMPARE(desfoque.regionOf(&faixa), QRegion(0, 0, 800, 42));
        // Com o vidro (e não o fosco), a faixa deixa o desfoque à pílula.
        cena.modelo.look()->setOptions(vidro());
        faixa.requestUpdate();
        (void)faixa.grabWindow();
        QVERIFY(desfoque.regionOf(&faixa).isEmpty());
        // Sem o efeito, nada.
        cena.modelo.look()->setOptions(vidro(false, true));
        cena.modelo.look()->setGlassEnvironment(false, false);
        faixa.requestUpdate();
        (void)faixa.grabWindow();
        QVERIFY(desfoque.regionOf(&faixa).isEmpty());
    }

    // Em todas as telas: cada janela leva a região dela, e uma não troca a da outra.
    void cadaTelaTemASuaRegiao()
    {
        FakeWindowBlur compartilhado;
        // Cada tela tem a sua ilha (o seu modelo), e uma delas está em outro estilo.
        IslandModel primeiroModelo, outroModelo;
        for (IslandModel *modelo : {&primeiroModelo, &outroModelo}) {
            modelo->setNow(QTime(14, 5));
            modelo->look()->setOptions(vidro());
            modelo->look()->setGlassEnvironment(true, false);
        }
        outroModelo.setStyle(IslandModel::BarStyle);
        QQuickView primeira, outra;
        loadIslandSurface(primeira, &primeiroModelo, QSize(800, 300), nullptr, nullptr, &compartilhado);
        loadIslandSurface(outra, &outroModelo, QSize(500, 200), nullptr, nullptr, &compartilhado);
        for (QQuickView *view : {&outra, &primeira}) {
            view->show();
            (void)QTest::qWaitForWindowExposed(view);
            QMetaObject::invokeMethod(view->rootObject(), "avancar", Q_ARG(QVariant, 5.0));
            view->requestUpdate();
            (void)view->grabWindow();
        }
        QVERIFY(!compartilhado.regionOf(&outra).isEmpty());
        QVERIFY(!compartilhado.regionOf(&primeira).isEmpty());
        QVERIFY(compartilhado.regionOf(&outra) != compartilhado.regionOf(&primeira));
        QCOMPARE(compartilhado.regionOf(&outra).boundingRect().height(), 28); // a Barra da outra tela
        QCOMPARE(compartilhado.regionOf(&outra).boundingRect(), outra.rootObject()->property("pilulaAberta").toRectF().toRect());
        QCOMPARE(compartilhado.regionOf(&primeira).boundingRect(), primeira.rootObject()->property("pilulaAberta").toRectF().toRect());
        // Uma tela sem o efeito não leva a região da outra.
        outroModelo.look()->setGlassEnvironment(false, false);
        outra.requestUpdate();
        (void)outra.grabWindow();
        QVERIFY(compartilhado.regionOf(&outra).isEmpty());
        QVERIFY(!compartilhado.regionOf(&primeira).isEmpty());
    }

    // Com "luz e sombra" a Central ganha os cantos de 22 (ControlRadius, 29266), o círculo branco do ligado
    // (83169) e a linha fina dos controles deslizantes (DrawThinSlider, 83527); sem a luz, o desenho comum.
    void aCentralComLuzTemCantosDe22AsLinhasFinasEOCirculoBranco()
    {
        for (const bool luz : {false, true}) {
            FakeNetworkSource rede;
            FakeSoundSource som;
            Cena cena(vidro(luz));
            bindNetworkSource(rede, cena.modelo);
            bindSoundSource(som, cena.modelo);
            FakeWindowBlur desfoque;
            QQuickView painel;
            painel.resize(800, 700);
            loadPanelSurface(painel, &cena.modelo, cena.ilha.rootObject(), nullptr, &desfoque);
            cena.modelo.openFromShortcut(true);
            (void)QTest::qWaitForWindowExposed(&painel);
            QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, 5.0));
            QQuickItem *icone = procura(painel.rootObject(), QStringLiteral("icone"));
            QVERIFY(icone);
            const QQuickItem *bloco = icone->parentItem();
            QCOMPARE(bloco->property("radius").toDouble(), luz ? 22.0 : 14.0);
            // O círculo é branco só com a luz e o controle ligado.
            QVERIFY(bloco->property("ativo").toBool()); // o Wi-Fi ligado do falso: sem isto, falso contra falso
            QCOMPARE(icone->property("branco").toBool(), luz && bloco->property("ativo").toBool() && !bloco->property("esmaecido").toBool());
            // A luz do cartão é o primeiro filho do bloco: acesa só com a luz.
            QQuickItem *luzDoCartao = nullptr;
            for (QQuickItem *filho : bloco->childItems())
                if (QString::fromLatin1(filho->metaObject()->className()).startsWith(QStringLiteral("LuzDoCartao")))
                    luzDoCartao = filho;
            QVERIFY(luzDoCartao);
            QCOMPARE(luzDoCartao->isVisible(), luz);
            // O volume: a linha fina com a luz (o trilho de h × 1,25 com ícone; a linha de ao menos 4), a barra grossa sem.
            QQuickItem *volume = procura(painel.rootObject(), QStringLiteral("volumeDaSaida"));
            QVERIFY(volume);
            QCOMPARE(volume->property("luz").toBool(), luz);
            QCOMPARE(volume->property("folga").toDouble(), luz ? volume->height() * 1.25 : volume->height() / 2);
            QVERIFY(volume->property("espessura").toDouble() >= 4);
        }
    }

    // O vidro desenhado: a tinta cobre a forma sem a borda de um traço, e a luz dá a sombra de fora.
    void oVidroPintaATintaEAsOpcoesDeLuzMudamOQueSai()
    {
        Cena comum;
        const QRect p = comum.pilula();
        QImage imagem = comum.imagem();
        // A borda de luz é um anel de 1 px: o miolo da pílula fica com a tinta (preta, sem lavagem branca), e a
        // borda de cima, mais clara que ele.
        const QRgb centro = imagem.pixel(p.left() + 6, p.center().y());
        QVERIFY2(qRed(centro) < 40, qPrintable(QString::number(qRed(centro))));
        QVERIFY(qRed(imagem.pixel(p.center().x(), p.top())) > qRed(centro) + 20);
        // Tinta de 50% de preto (kLiquidTint, 29047) no meio da pílula, sem item.
        const QRgb meio = imagem.pixel(p.left() + 6, p.center().y());
        QVERIFY2(qAlpha(meio) > 100 && qAlpha(meio) < 170, qPrintable(QString::number(qAlpha(meio))));
        // Sem a luz, nada pintado fora da pílula; com ela, a sombra sai da forma.
        QCOMPARE(qAlpha(imagem.pixel(p.center().x(), p.bottom() + 3)), 0);
        Cena luz(vidro(true));
        const QRect q = luz.pilula();
        QVERIFY(qAlpha(luz.imagem().pixel(q.center().x(), q.bottom() + 2)) > 0);
        // A sombra cabe na janela: a superfície deixa a folga dela.
        QVERIFY(luz.ilha.height() >= q.bottom() + 12);
        // A luz usa a tinta de 38% (29051).
        QVERIFY(qAlpha(luz.imagem().pixel(q.left() + 6, q.center().y())) < qAlpha(meio));
    }

    // Issue 123: com mais itens do que cabem, a pílula para antes da tela (as folgas dos lados são
    // as da sombra, 12) e a região do desfoque é a dela, no limite.
    void aPilulaQueRolaTemARegiaoEASombraCertas()
    {
        FakeTraySource bandeja;
        IslandModel modelo;
        bindTraySource(bandeja, modelo);
        QStringList ids;
        QList<TrayItem> itens;
        for (int i = 0; i < 14; ++i) {
            ids << QStringLiteral("x%1").arg(i);
            itens << FakeTraySource::item(ids.last(), TrayItem::Active, qRgb(0, 0, 255));
        }
        modelo.tray()->setArrangement(ids.join(QLatin1Char('\n')), QString());
        bandeja.set(itens);
        modelo.setNow(QTime(14, 5));
        modelo.look()->setOptions(vidro(true));
        modelo.look()->setGlassEnvironment(true, false);
        FakeWindowBlur desfoque;
        QQuickView ilha;
        loadIslandSurface(ilha, &modelo, QSize(400, 300), nullptr, nullptr, &desfoque);
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QMetaObject::invokeMethod(ilha.rootObject(), "avancar", Q_ARG(QVariant, 5.0));
        modelo.look()->advance(5);
        ilha.requestUpdate();
        (void)ilha.grabWindow();
        QVERIFY(ilha.rootObject()->findChild<QQuickItem *>(QStringLiteral("pilula"))->property("rolando").toBool());
        const QRect pilula = ilha.rootObject()->property("pilulaAberta").toRectF().toRect();
        // Da distância das bordas (6) e dos 24: o que sobra para a sombra, dos dois lados.
        QCOMPARE(pilula.width(), 400 - 2 * 6 - 24);
        QVERIFY(ilha.width() <= 400);
        QVERIFY(pilula.left() >= 12 && ilha.width() - pilula.right() - 1 >= 12);
        QCOMPARE(desfoque.regionOf(&ilha).boundingRect(), pilula);
    }
};

ILHA_TEST_MAIN(TesteVidroImagem)
#include "teste_vidro_imagem.moc"
