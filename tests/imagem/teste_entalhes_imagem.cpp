// Desenha um entalhe fora da tela e mede a forma contra a do mod (NotchGeometry): o corpo
// colado à borda de cima, cantos redondos embaixo e, de cada lado livre, uma curva côncava
// até a borda. Para a pílula de 30, o raio de baixo e a curva ao lado são 8 e 9 a 75%,
// 11 e 17 a 100%, e 15 (o limite da pílula) e 68 a 200%.
#include "apoio/teste.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QImage>
#include <QQuickItem>
#include <QQuickView>

struct Entalhe {
    IslandModel modelo;
    QQuickView view;

    // `escolha`: 1 no meio, 2 nos cantos, 3 três. `lugar`: 0 esquerda, 1 meio, 2 direita.
    Entalhe(int escolha, int lugar, int curva = 75)
    {
        modelo.setNow(QTime(14, 5));
        modelo.setPillNotches(escolha);
        modelo.setNotchCurve(curva);
        loadIslandSurface(view, &modelo, QSize(800, 300), modelo.notch(lugar));
        view.show();
        (void)QTest::qWaitForWindowExposed(&view);
    }

    void assentar() { QMetaObject::invokeMethod(view.rootObject(), "avancar", Q_ARG(QVariant, 5.0)); }
    QImage imagem() { return view.grabWindow().convertToFormat(QImage::Format_ARGB32); }

    // O retângulo que envolve tudo o que foi pintado.
    QRect pintado()
    {
        const QImage image = imagem();
        QRect area;
        for (int y = 0; y < image.height(); ++y)
            for (int x = 0; x < image.width(); ++x)
                if (qAlpha(image.pixel(x, y)) > 0)
                    area |= QRect(x, y, 1, 1);
        return area;
    }
    // O corpo do entalhe aberto, em coordenadas da superfície.
    QRect corpo() { return view.rootObject()->property("pilulaAberta").toRectF().toRect(); }
    QQuickItem *item(const char *nome)
    {
        return view.rootObject()->findChild<QQuickItem *>(QLatin1String(nome));
    }
};

// Pontos a partir do canto de cima à esquerda do corpo.
#define CHEIO(x, y) QVERIFY2(qAlpha(image.pixel(corpo.left() + (x), (y))) == 255, #x ", " #y)
#define VAZIO(x, y) QVERIFY2(qAlpha(image.pixel(corpo.left() + (x), (y))) == 0, #x ", " #y)

class TesteEntalhesImagem : public QObject {
    Q_OBJECT
private slots:
    void oEntalheDoMeioFicaColadoABordaDeCimaComAAlturaDaPilula()
    {
        Entalhe entalhe(1, 1);
        const QRect corpo = entalhe.corpo();
        QCOMPARE(corpo.top(), 0);
        QCOMPARE(corpo.height(), 30);
        // No meio da superfície, com os mesmos itens da pílula: a hora e a seta.
        QCOMPARE(corpo.center().x(), entalhe.view.width() / 2);
        QVERIFY(entalhe.item("hora")->isVisible());
        QVERIFY(entalhe.item("seta")->isVisible());
        // Reto em cima: os dois cantos de cima do corpo estão cheios.
        const QImage image = entalhe.imagem();
        // A hora aparece por cima da forma, em tinta clara.
        QQuickItem *hora = entalhe.item("hora");
        const QRect naHora = hora->mapRectToScene(QRectF(0, 0, hora->width(), hora->height())).toRect();
        bool tintaClara = false;
        for (int y = naHora.top(); y <= naHora.bottom(); ++y)
            for (int x = naHora.left(); x <= naHora.right(); ++x)
                tintaClara |= qRed(image.pixel(x, y)) > 200;
        QVERIFY(tintaClara);
        CHEIO(0, 0);
        CHEIO(corpo.width() - 1, 0);
        // Só o corpo recebe cliques; as curvas ao lado deixam o clique passar.
        QCOMPARE(islandInputRegion(entalhe.view), QRegion(corpo));
    }

    void aFormaA75PorCentoTemRaio8ECurvaAoLadoDe9()
    {
        Entalhe entalhe(1, 1, 75);
        const QRect corpo = entalhe.corpo();
        QCOMPARE(entalhe.pintado(), corpo.adjusted(-9, 0, 9, 0));
        const QImage image = entalhe.imagem();
        // A curva côncava: cheia junto ao canto do corpo com a borda, vazia longe dele.
        CHEIO(-2, 1);
        VAZIO(-7, 6);
        VAZIO(-1, 15); // abaixo da curva, o lado do corpo é reto
        CHEIO(0, 15);
        // O canto de baixo, convexo, de raio 8.
        VAZIO(1, 28);
        CHEIO(2, 26);
        CHEIO(8, 29);
        // O outro lado é o espelho.
        const int w = corpo.width() - 1;
        CHEIO(w + 2, 1);
        VAZIO(w + 7, 6);
        VAZIO(w - 1, 28);
        CHEIO(w - 2, 26);
    }

    // Mod (108690): em um entalhe a opção "cantos" não vale; o raio é o da curva.
    void aOpcaoCantosNaoMudaOEntalhe()
    {
        Entalhe entalhe(1, 1, 75);
        LookOptions aparencia;
        aparencia.pillCorners = 0;
        entalhe.modelo.look()->setOptions(aparencia);
        const QRect corpo = entalhe.corpo();
        const QImage image = entalhe.imagem();
        VAZIO(1, 28);
        CHEIO(2, 26);
    }

    void aFormaA100PorCentoTemRaio11ECurvaAoLadoDe17()
    {
        Entalhe entalhe(1, 1, 100);
        const QRect corpo = entalhe.corpo();
        QCOMPARE(entalhe.pintado(), corpo.adjusted(-17, 0, 17, 0));
        const QImage image = entalhe.imagem();
        CHEIO(-4, 1);
        CHEIO(-10, 0);
        VAZIO(-12, 8);
        VAZIO(-1, 18);
        VAZIO(2, 27);
        CHEIO(3, 25);
        CHEIO(11, 29);
    }

    // O raio de baixo para na metade da altura da pílula (15); a curva ao lado, com 68 de
    // largura, desce só até onde o canto de baixo começa.
    void aFormaA200PorCentoTemRaio15ECurvaAoLadoDe68()
    {
        Entalhe entalhe(1, 1, 200);
        const QRect corpo = entalhe.corpo();
        QVERIFY(corpo.width() >= 60);
        QCOMPARE(entalhe.pintado(), corpo.adjusted(-68, 0, 68, 0));
        const QImage image = entalhe.imagem();
        CHEIO(-30, 1);
        VAZIO(-30, 8);
        VAZIO(-1, 20);
        VAZIO(2, 25);
        CHEIO(5, 25);
        CHEIO(15, 29);
    }

    // No mod, um arco sem tamanho vira uma reta: a 0% o entalhe é um retângulo.
    void aZeroPorCentoOEntalheEUmRetangulo()
    {
        Entalhe entalhe(1, 1, 0);
        const QRect corpo = entalhe.corpo();
        QCOMPARE(entalhe.pintado(), corpo);
        const QImage image = entalhe.imagem();
        CHEIO(0, 0);
        CHEIO(0, 29);
        CHEIO(corpo.width() - 1, 29);
    }

    // No canto da tela não há curva para fora: ela desce pela lateral da tela, sob o corpo.
    void oEntalheDaEsquerdaEncostaNoCantoEACurvaDesceALateral()
    {
        Entalhe entalhe(2, 0, 75);
        const QRect corpo = entalhe.corpo();
        QCOMPARE(corpo.topLeft(), QPoint(0, 0));
        QVERIFY(entalhe.item("hora")->isVisible()); // com dois, o relógio fica no da esquerda
        QCOMPARE(entalhe.pintado(), QRect(0, 0, corpo.width() + 9, 30 + 9));
        const QImage image = entalhe.imagem();
        CHEIO(0, 0);
        CHEIO(0, 29); // sem canto redondo junto à lateral
        CHEIO(0, 31);
        VAZIO(5, 35);
        const int w = corpo.width() - 1;
        CHEIO(w + 2, 1); // do lado livre, a curva e o canto de sempre
        VAZIO(w + 7, 6);
        VAZIO(w - 1, 28);
        QCOMPARE(islandInputRegion(entalhe.view), QRegion(corpo));
    }

    void oEntalheDaDireitaEOEspelhoDoDaEsquerda()
    {
        Entalhe entalhe(2, 2, 75);
        const QRect corpo = entalhe.corpo();
        const int largura = entalhe.view.width();
        QCOMPARE(corpo.right(), largura - 1);
        QCOMPARE(entalhe.pintado(), QRect(largura - corpo.width() - 9, 0, corpo.width() + 9, 30 + 9));
        const QImage image = entalhe.imagem();
        const int w = corpo.width() - 1;
        CHEIO(w, 29);
        CHEIO(w, 31);
        VAZIO(w - 5, 35);
        CHEIO(-2, 1);
        VAZIO(1, 28);
    }

    // Mod, kNotchMinWidth: sem itens o entalhe tem 56 de largura.
    void oEntalheVazioTem56DeLarguraENenhumItem()
    {
        Entalhe entalhe(3, 0, 75);
        const QRect corpo = entalhe.corpo();
        QCOMPARE(corpo, QRect(0, 0, 56, 30));
        QVERIFY(!entalhe.item("hora")->isVisible());
        QVERIFY(!entalhe.item("seta")->isVisible()); // a seta dos que escondem juntos é do meio
        QCOMPARE(entalhe.pintado(), QRect(0, 0, 56 + 9, 30 + 9));
        // Preto e a borda, sem tinta clara de item.
        const QImage image = entalhe.imagem();
        for (int x = 12; x < 44; ++x)
            QVERIFY2(qRed(image.pixel(x, 15)) < 40, qPrintable(QString::number(x)));
        QCOMPARE(islandInputRegion(entalhe.view), QRegion(0, 0, 56, 30));
    }

    // Cada um por si, o entalhe vazio tem a sua seta e continua com 56: 26 da seta e 12 de
    // cada ponta dão 50.
    void oEntalheSoComASetaTambemTem56()
    {
        Entalhe entalhe(3, 2, 75);
        entalhe.modelo.setNotchEach(true);
        QTRY_VERIFY(entalhe.item("seta")->isVisible());
        QCOMPARE(entalhe.corpo().width(), 56);
    }

    void quandoORelogioChegaOEntalheCresce()
    {
        Entalhe entalhe(3, 0, 75);
        QCOMPARE(entalhe.corpo().width(), 56);
        entalhe.modelo.setNotchSides(QStringLiteral("0000001")); // o relógio à esquerda
        QTRY_VERIFY(entalhe.item("hora")->isVisible());
        QVERIFY(entalhe.corpo().width() > 56);
        QCOMPARE(entalhe.corpo().left(), 0);
    }

    // Com três entalhes, o volume aparece só no da direita, e a dica dele cabe nesse entalhe.
    void oVolumeSoApareceNoSeuEntalhe_data()
    {
        QTest::addColumn<int>("lugar");
        QTest::newRow("esquerda") << 0;
        QTest::newRow("meio") << 1;
        QTest::newRow("direita") << 2;
    }
    void oVolumeSoApareceNoSeuEntalhe()
    {
        QFETCH(int, lugar);
        Entalhe entalhe(3, lugar, 75);
        entalhe.modelo.sound()->setState(SoundState{true, 0.5});
        QCOMPARE(entalhe.item("volume")->isVisible(), lugar == 2);
        if (lugar != 2)
            return;
        QQuickItem *medida = entalhe.item("medidaDaDica");
        QCOMPARE(medida->property("text").toString(), QStringLiteral("Volume"));
        QVERIFY(entalhe.view.rootObject()->width() >= medida->width());
    }

    // A linha do entalhe fica colada à borda de cima, sem as curvas (mod: 108744).
    void emLinhaOEntalheEUmTracoColadoABordaSemCurvas()
    {
        Entalhe entalhe(1, 1, 100);
        entalhe.modelo.notch(1)->clickArrow();
        entalhe.assentar();
        const QRect linha = entalhe.pintado();
        QCOMPARE(linha.size(), QSize(72, 5));
        QCOMPARE(linha.top(), 0);
        QVERIFY(qAbs(linha.center().x() - entalhe.corpo().center().x()) <= 1);
    }

    // Mod (108752): a linha que não abre a ilha não aparece, e o clique passa por ela.
    void aLinhaQueNaoAbreAIlhaNaoApareceNemRecebeCliques()
    {
        Entalhe entalhe(3, 0, 75);
        entalhe.modelo.setNotchOpen(2); // só a do meio abre
        entalhe.modelo.notch(1)->clickArrow();
        entalhe.assentar();
        QVERIFY(entalhe.modelo.notch(0)->minimized());
        QVERIFY(entalhe.pintado().isEmpty());
        QVERIFY(islandInputRegion(entalhe.view).isEmpty());
    }

    // O painel cobre a tela e sai de trás do entalhe do relógio, que no canto encosta na
    // lateral da tela.
    void oPainelSaiDeTrasDoEntalheDoRelogio_data()
    {
        QTest::addColumn<QString>("lados");
        QTest::addColumn<int>("lugar");
        QTest::newRow("esquerda") << QString() << 0;
        QTest::newRow("direita") << QStringLiteral("0000022") << 2;
    }
    void oPainelSaiDeTrasDoEntalheDoRelogio()
    {
        QFETCH(QString, lados);
        QFETCH(int, lugar);
        Entalhe entalhe(2, lugar);
        entalhe.modelo.setNotchSides(lados);
        QTRY_VERIFY(entalhe.item("hora")->isVisible());
        QQuickView painel;
        painel.resize(800, 300);
        loadPanelSurface(painel, &entalhe.modelo, entalhe.view.rootObject());
        const int largura = entalhe.corpo().width();
        QCOMPARE(painel.rootObject()->property("pilula").toRectF().toRect(),
                 QRect(lugar == 0 ? 0 : 800 - largura, 0, largura, 30));
    }

    // A engrenagem aparece sob o entalhe em que o botão direito foi clicado.
    void aEngrenagemApareceSobOSeuEntalhe()
    {
        Entalhe meio(3, 1);
        QQuickItem *engrenagem = meio.item("engrenagem");
        QVERIFY(engrenagem);
        meio.modelo.notch(0)->showGear();
        QVERIFY(!engrenagem->isVisible());
        meio.modelo.notch(1)->showGear();
        QVERIFY(engrenagem->isVisible());
        QVERIFY(engrenagem->y() >= 30 + 6);
    }
};

ILHA_TEST_MAIN(TesteEntalhesImagem)
#include "teste_entalhes_imagem.moc"
