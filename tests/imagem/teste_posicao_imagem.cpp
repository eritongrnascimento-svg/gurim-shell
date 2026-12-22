// A ilha desenhada fora da tela em outros lugares da tela (aba Posição): a pílula junto à
// borda certa da superfície, a linha nessa borda, a pílula em pé e o painel saindo para o
// lado que cabe na tela. A tela e a superfície dos painéis têm o mesmo tamanho, 800 × 600.
#include "apoio/teste.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QImage>
#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>

struct Cena {
    IslandModel modelo;
    QQuickView ilha;
    QQuickView painel;
    static constexpr QSize kTela{800, 600};

    explicit Cena(int x, int y)
    {
        modelo.setLocale(QLocale(QLocale::Portuguese, QLocale::Brazil));
        modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 1, 50)));
        modelo.setPlace(x, y);
        loadIslandSurface(ilha, &modelo, kTela);
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        painel.resize(kTela);
        loadPanelSurface(painel, &modelo, ilha.rootObject());
    }
    QQuickItem *raiz() const { return ilha.rootObject(); }
    QRect aberta() const { return raiz()->property("pilulaAberta").toRectF().toRect(); }
    QPoint origem() const { return raiz()->property("origem").toPointF().toPoint(); }
    // A pílula aberta na tela, como a superfície dos painéis a vê.
    QRect naTela() const { return painel.rootObject()->property("pilula").toRectF().toRect(); }
    QQuickItem *pilula() const { return raiz()->findChild<QQuickItem *>(QStringLiteral("pilula")); }
    QRectF desenhada() const
    {
        QQuickItem *p = pilula();
        return QRectF(p->x(), p->y(), p->width(), p->height());
    }
    void avancarIlha(double segundos)
    {
        QMetaObject::invokeMethod(raiz(), "avancar", Q_ARG(QVariant, segundos));
    }
    void abreOCalendario()
    {
        QQuickItem *hora = raiz()->findChild<QQuickItem *>(QStringLiteral("hora"));
        QTest::mouseClick(&ilha, Qt::LeftButton, {},
                          hora->mapToScene(QPointF(hora->width() / 2, hora->height() / 2)).toPoint());
        QCOMPARE(modelo.openPanel(), QStringLiteral("calendar"));
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, 5.0));
    }
    QRect painelAberto() const
    {
        QQuickItem *p = painel.rootObject()->findChild<QQuickItem *>(QStringLiteral("painel"));
        return p->property("alvo").toRectF().toRect();
    }
};

class TestePosicaoImagem : public QObject {
    Q_OBJECT

private slots:
    void naMetadeDeBaixoAPilulaFicaNoFundoEOPainelAbreParaCima()
    {
        Cena cena(500, 1000);
        // A 6 da borda de baixo da superfície, que encosta na borda de baixo da tela.
        QCOMPARE(cena.aberta().bottom() + 1, int(cena.raiz()->height()) - 6);
        QCOMPARE(cena.origem().y(), Cena::kTela.height() - int(cena.raiz()->height()));
        QCOMPARE(cena.naTela().bottom() + 1, Cena::kTela.height() - 6);
        cena.abreOCalendario();
        // O painel acima da pílula, a 8 dela.
        QCOMPARE(cena.painelAberto().bottom() + 1, cena.naTela().top() - 8);
        // Minimizada, a linha fica na borda de baixo.
        cena.modelo.closePanel();
        cena.modelo.toggleMinimized();
        cena.avancarIlha(5);
        QCOMPARE(cena.desenhada().bottom(), cena.raiz()->height());
        QCOMPARE(cena.desenhada().height(), 5.0);
    }

    void noCantoDeCimaADireitaAPilulaEncostaNaDistanciaDaBorda()
    {
        Cena cena(1000, 0);
        QCOMPARE(cena.naTela().right() + 1, Cena::kTela.width() - 6);
        QCOMPARE(cena.naTela().top(), 6);
        QCOMPARE(cena.origem().x() + int(cena.raiz()->width()), Cena::kTela.width());
    }

    void naLateralAPilulaFicaEmPeEOPainelAbreParaOMeio()
    {
        Cena cena(0, 500);
        QCOMPARE(cena.aberta().width(), 46);
        QVERIFY(cena.aberta().height() > 46);
        QCOMPARE(cena.naTela().left(), 6);
        // No meio da altura da tela.
        QVERIFY(qAbs(cena.naTela().center().y() - Cena::kTela.height() / 2) <= 1);
        cena.abreOCalendario();
        QCOMPARE(cena.painelAberto().left(), cena.naTela().right() + 1 + 8);
        // Minimizada, a linha fica em pé, junto à borda da esquerda.
        cena.modelo.closePanel();
        cena.modelo.toggleMinimized();
        QVERIFY(cena.modelo.minimized());
        cena.avancarIlha(5);
        QCOMPARE(cena.desenhada().left(), 0.0);
        QCOMPARE(cena.desenhada().width(), 5.0);
        QCOMPARE(cena.desenhada().height(), 72.0);
    }

    // Mod, AnchorPanel (117909): na Barra em pé o painel sai ao lado dela, para o meio da tela,
    // a 8 dela e na altura do item clicado.
    void naBarraEmPeOPainelSaiAoLadoNaAlturaDoItem()
    {
        for (int lado : {1, 2}) {
            Cena cena(500, 0);
            cena.modelo.setStyle(IslandModel::BarStyle);
            cena.modelo.setBarSide(lado);
            QTRY_COMPARE(cena.ilha.height(), 600);
            QCOMPARE(cena.naTela(), lado == 1 ? QRect(0, 0, 46, 600) : QRect(754, 0, 46, 600));
            cena.abreOCalendario();
            if (lado == 1)
                QCOMPARE(cena.painelAberto().left(), 46 + 8);
            else
                QCOMPARE(cena.painelAberto().right() + 1, 754 - 8);
            // Sai do meio da hora (embaixo, no automático), sem passar da tela.
            QQuickItem *hora = cena.raiz()->findChild<QQuickItem *>(QStringLiteral("hora"));
            const qreal meioDaHora = hora->mapToScene(QPointF(hora->width() / 2, hora->height() / 2)).y();
            QVERIFY(meioDaHora > 500);
            QQuickItem *painel = cena.painel.rootObject()->findChild<QQuickItem *>(QStringLiteral("painel"));
            const QRectF origem = painel->property("origem").toRectF();
            QVERIFY2(qAbs(origem.center().y() - meioDaHora) <= 1, qPrintable(QString::number(origem.center().y())));
            QCOMPARE(cena.painelAberto().bottom() + 1, 600);
        }
    }

    // As margens layer-shell: só a ilha solta as tem; a Barra encosta nas bordas em qualquer
    // lugar guardado.
    void asMargensLevamAIlhaSoltaAoSeuLugarEABarraNaoTem()
    {
        Cena canto(1000, 1000);
        QCOMPARE(islandMargins(canto.ilha, Cena::kTela).right(), 0);
        QCOMPARE(islandMargins(canto.ilha, Cena::kTela).bottom(), 0);
        Cena solta(250, 0);
        // A pílula a 6 + 0,25 da sala; a superfície, centrada nela, começa antes.
        const QMargins margens = islandMargins(solta.ilha, Cena::kTela);
        QCOMPARE(margens.left(), solta.origem().x());
        QCOMPARE(solta.naTela().left(), qRound(6 + 0.25 * (800 - 12 - solta.aberta().width())));
        for (int lado : {0, 1, 2}) {
            Cena barra(1000, 1000);
            barra.modelo.setStyle(IslandModel::BarStyle);
            barra.modelo.setBarSide(lado);
            QCOMPARE(islandMargins(barra.ilha, Cena::kTela), QMargins());
        }
    }

    // Aba Monitores (mod: m_monitorMove, 108225): na tela nova, a pílula entra pelo lado da tela
    // de onde veio e desliza até o seu lugar; enquanto isso a superfície cobre a tela.
    void aoChegarDeOutraTelaAPilulaDeslizaAteOSeuLugar()
    {
        Cena cena(500, 0);
        const QRect lugar = cena.aberta();
        const QPoint origem = cena.origem();
        const QPoint naTela = cena.naTela().topLeft();
        QMetaObject::invokeMethod(cena.raiz(), "chegaDe", Q_ARG(QVariant, QPointF(-300, 0)));
        QCOMPARE(QSize(cena.raiz()->width(), cena.raiz()->height()), Cena::kTela);
        QCOMPARE(cena.origem(), QPoint(0, 0));
        // (No meio de um eixo o compositor centra a superfície: até 1 px de diferença.)
        QVERIFY(qAbs(cena.naTela().left() - (naTela.x() - 300)) <= 1);
        QCOMPARE(cena.naTela().top(), naTela.y());
        cena.avancarIlha(0.2);
        QVERIFY(cena.naTela().left() > naTela.x() - 300);
        QVERIFY(cena.naTela().left() < naTela.x());
        cena.avancarIlha(3);
        QCOMPARE(cena.origem(), origem);
        QCOMPARE(cena.aberta(), lugar);
    }

    // Mod (119664): arrastada, a pílula segue o mouse; solta perto do meio de baixo, encaixa.
    void arrastarAPilulaAteEmbaixoEncaixaNoMeioDeBaixo()
    {
        Cena cena(500, 0);
        cena.modelo.setFreeDrag(true);
        QSignalSpy escolhido(&cena.modelo, &IslandModel::placeChosen);
        const QPoint de = cena.aberta().center();
        const QPoint deNaTela = cena.naTela().center();
        QTest::mousePress(&cena.ilha, Qt::LeftButton, {}, de);
        QTest::mouseMove(&cena.ilha, de + QPoint(0, 4));
        QVERIFY(!cena.modelo.dragging()); // ainda dentro do limiar de 6
        QTest::mouseMove(&cena.ilha, de + QPoint(0, 10));
        QVERIFY(cena.modelo.dragging());
        QCOMPARE(cena.naTela().center(), deNaTela + QPoint(0, 10));
        // Agora a superfície cobre a tela: o mouse chega em coordenadas dela.
        QCOMPARE(QSize(cena.raiz()->width(), cena.raiz()->height()), Cena::kTela);
        QTest::mouseMove(&cena.ilha, deNaTela + QPoint(0, 300));
        QCOMPARE(cena.naTela().center(), deNaTela + QPoint(0, 300));
        QTest::mouseRelease(&cena.ilha, Qt::LeftButton, {}, QPoint(deNaTela.x(), 570));
        QVERIFY(!cena.modelo.dragging());
        QCOMPARE(escolhido.count(), 1);
        QCOMPARE(escolhido.at(0).at(1).toInt(), 500);
        QCOMPARE(escolhido.at(0).at(2).toInt(), 1000);
        QVERIFY(cena.modelo.atBottom());
    }
};

ILHA_TEST_MAIN(TestePosicaoImagem)
#include "teste_posicao_imagem.moc"
