// O resto da aba Esconder, desenhado fora da tela (issue 54): a seta de minimizar, a zona da
// largura da pílula, a pílula pequena de só o relógio e a região de entrada vazia enquanto os
// cliques passam.
#include "apoio/teste.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QImage>
#include <QQuickItem>
#include <QQuickView>

struct Ilha {
    IslandModel modelo;
    QQuickView view;

    explicit Ilha(int estilo = IslandModel::IslandStyle)
    {
        modelo.setNow(QTime(14, 5));
        modelo.setStyle(estilo);
        loadIslandSurface(view, &modelo, QSize(800, 300));
        view.show();
        (void)QTest::qWaitForWindowExposed(&view);
    }

    void assentar() { QMetaObject::invokeMethod(view.rootObject(), "avancar", Q_ARG(QVariant, 5.0)); }
    QImage imagem() { return view.grabWindow().convertToFormat(QImage::Format_ARGB32); }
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
    QRect area(const char *nome) { return view.rootObject()->property(nome).toRectF().toRect(); }
    QQuickItem *item(const char *nome) { return view.rootObject()->findChild<QQuickItem *>(QLatin1String(nome)); }
    // Escondida sozinha: esconder ligado e a espera passada.
    void escondeSozinha()
    {
        modelo.setAutoHide(true);
        modelo.advanceTime(0.8);
        assentar();
    }
};

class TesteEsconderImagem : public QObject {
    Q_OBJECT
private slots:
    void semASetaAPilulaEncolheEElaSome()
    {
        Ilha ilha;
        const int comSeta = ilha.area("areaDaPilula").width();
        ilha.modelo.setMinimizeButton(false);
        ilha.assentar();
        QTRY_VERIFY(!ilha.item("seta")->isVisible());
        // A vaga de 26 e o espaço de 6 antes dela (mod: linha 106219).
        QCOMPARE(ilha.area("areaDaPilula").width(), comSeta - 32);
    }

    void aZonaDaLarguraDaPilulaTemAoMenosOComprimentoDela()
    {
        Ilha ilha;
        ilha.modelo.setNow(QDateTime(QDate(2026, 3, 5), QTime(14, 5))); // com a data, mais larga
        ilha.assentar();
        const int pilula = ilha.area("areaDaPilula").width();
        QVERIFY2(pilula > 120, qPrintable(QString::number(pilula)));
        ilha.modelo.clickArrow();
        ilha.assentar();
        QCOMPARE(ilha.area("areaDaLinha").width(), 120);
        ilha.modelo.setZoneAsPill(true);
        QCOMPARE(ilha.area("areaDaLinha").width(), pilula);
        // A opção larga ganha da pílula.
        ilha.modelo.setActivationWidth(400);
        QCOMPARE(ilha.area("areaDaLinha").width(), 400);
    }

    void escondidaComSoORelogioAPilulaPequenaTemAAlturaDaPilulaEAHora()
    {
        Ilha ilha;
        const QRect pilula = ilha.area("areaDaPilula");
        ilha.modelo.setHideClock(true);
        ilha.escondeSozinha();
        QVERIFY(ilha.modelo.hiddenClock());
        QQuickItem *hora = ilha.item("horaEscondida");
        QVERIFY(hora->isVisible());
        QCOMPARE(hora->property("text").toString(), ilha.modelo.hiddenClockText());
        // Da altura da pílula, no lugar dela; larga como a hora e as pontas redondas, no meio.
        const QRect pequena = ilha.pintado();
        QCOMPARE(pequena.top(), pilula.top());
        QCOMPARE(pequena.height(), pilula.height());
        QVERIFY(qAbs(pequena.width() - (qCeil(hora->implicitWidth()) + pilula.height())) <= 1);
        QVERIFY(qAbs(pequena.center().x() - pilula.center().x()) <= 1);
        // O lugar dela, que o estado das janelas olha (mod: HiddenClockCovered, 103515).
        const QRect lugar = ilha.area("lugarDoRelogio");
        QVERIFY(qAbs(lugar.left() - pequena.left()) <= 1 && qAbs(lugar.width() - pequena.width()) <= 1);
        QVERIFY(lugar.top() == pequena.top() && lugar.height() == pequena.height());
        // Com a cor da pílula (preta), não o cinza da linha, e a hora branca dentro.
        const QImage image = ilha.imagem();
        QCOMPARE(image.pixel(pequena.left() + pequena.height() / 2, pequena.center().y()), qRgba(0, 0, 0, 255));
        bool branca = false;
        for (int x = pequena.left(); x <= pequena.right(); ++x)
            branca = branca || qRed(image.pixel(x, pequena.center().y())) > 200;
        QVERIFY(branca);
        // O mouse nela traz a ilha de volta: ela recebe o mouse inteira.
        QVERIFY(islandInputRegion(ilha.view).contains(pequena));
    }

    void coladaNaBordaElaFicaFinaComoAHoraJuntoABorda()
    {
        Ilha ilha;
        const int alturaDaPilula = ilha.area("areaDaPilula").height();
        ilha.modelo.setHideClock(true);
        ilha.modelo.setHideClockEdge(true);
        ilha.escondeSozinha();
        const qreal alturaDaHora = ilha.item("horaEscondida")->implicitHeight();
        const QRect pequena = ilha.pintado();
        QCOMPARE(pequena.top(), 0);
        QVERIFY2(qAbs(pequena.height() - qMin(alturaDaPilula, qCeil(alturaDaHora) + 6)) <= 1,
                 qPrintable(QString::number(pequena.height())));
        QVERIFY(islandInputRegion(ilha.view).contains(pequena));
    }

    void aBarraEscondidaFechaNaPilulaPequenaNoMeioDaTela()
    {
        Ilha ilha(IslandModel::BarStyle);
        ilha.modelo.setHideClock(true);
        ilha.modelo.toggleMinimized();
        ilha.assentar();
        const QRect pequena = ilha.pintado();
        QVERIFY2(pequena.width() < 200, qPrintable(QString::number(pequena.width())));
        QCOMPARE(pequena.top(), 0);
        QCOMPARE(pequena.height(), 28);
        QVERIFY(qAbs(pequena.center().x() - 400) <= 1);
        // Só ela recebe o mouse, não a barra inteira.
        const QRegion entrada = islandInputRegion(ilha.view);
        QVERIFY(entrada.contains(pequena));
        QVERIFY(!entrada.contains(QPoint(20, 14)));
    }

    void deixandoOsCliquesPassaremNadaRecebeOMouse()
    {
        Ilha ilha;
        ilha.modelo.setClickThroughKey(true);
        ilha.modelo.showGear();
        QVERIFY(!islandInputRegion(ilha.view).isEmpty());
        ilha.modelo.toggleClickThrough();
        QVERIFY(islandInputRegion(ilha.view).isEmpty());
        // Continua desenhada.
        QVERIFY(!ilha.pintado().isEmpty());
        ilha.modelo.toggleClickThrough();
        QVERIFY(islandInputRegion(ilha.view).contains(ilha.area("areaDaPilula")));
    }

    // Mod (SetClickThrough, 104574): a bolha de texto, sem x (no meio da ilha), e não um aviso.
    void aoLigarOuDesligarOsCliquesABolhaDeTextoDiz()
    {
        Ilha ilha;
        ilha.modelo.setClickThroughKey(true);
        QQuickItem *bolha = ilha.item("bolhaDeTexto");
        QVERIFY(!bolha->isVisible());
        ilha.modelo.toggleClickThrough();
        ilha.assentar();
        QVERIFY(bolha->isVisible());
        QCOMPARE(bolha->property("texto").toString(), QStringLiteral("Cliques passam pela pílula"));
        QVERIFY(!ilha.modelo.notifications()->bannerShown());
        ilha.modelo.toggleClickThrough();
        QCOMPARE(bolha->property("texto").toString(), QStringLiteral("A pílula volta a receber cliques"));
        // 1,6 s (110271), no relógio da ilha.
        ilha.modelo.advanceTime(1.7);
        QVERIFY(!ilha.modelo.textBubbleShown());
    }

    void semRegiaoAJanelaFicaTransparenteAoMouseEAMascaraVoltaDepois()
    {
        Ilha ilha;
        ilha.modelo.setClickThroughKey(true);
        const QRegion aberta = islandInputRegion(ilha.view);
        applyInputRegion(ilha.view, aberta);
        QCOMPARE(ilha.view.mask(), aberta);
        QVERIFY(!ilha.view.flags().testFlag(Qt::WindowTransparentForInput));
        // A máscara vazia valeria a superfície inteira: a janela fica transparente ao mouse.
        ilha.modelo.toggleClickThrough();
        applyInputRegion(ilha.view, islandInputRegion(ilha.view));
        QVERIFY(ilha.view.flags().testFlag(Qt::WindowTransparentForInput));
        QVERIFY(ilha.view.mask().isEmpty());
        ilha.modelo.toggleClickThrough();
        // A bolha de texto já saiu (1,6 s e 0,25 s esmaecendo), e a superfície voltou ao que era.
        ilha.modelo.advanceTime(1.7);
        ilha.modelo.advanceTime(0.3);
        ilha.assentar();
        applyInputRegion(ilha.view, islandInputRegion(ilha.view));
        QVERIFY(!ilha.view.flags().testFlag(Qt::WindowTransparentForInput));
        QCOMPARE(ilha.view.mask(), aberta);
    }
};

ILHA_TEST_MAIN(TesteEsconderImagem)
#include "teste_esconder_imagem.moc"
