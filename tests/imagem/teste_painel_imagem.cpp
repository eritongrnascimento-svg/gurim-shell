// O painel desenhado fora da tela: cresce de trás da pílula até ficar sob ela, com as medidas
// da tabela "Valores visuais" (raio 26, espaço interno 16, a 8 da pílula, borda interna de 1),
// e o calendário dentro dele (mod: CalendarPanel::Layout, linha 38042: 7 colunas de 36).
#include "apoio/teste.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QImage>
#include <QQmlComponent>
#include <QQuickItem>
#include <QQuickView>

static bool preto(QRgb p) { return qAlpha(p) == 255 && qRed(p) < 8 && qGreen(p) < 8 && qBlue(p) < 8; }
static bool vermelho(QRgb p) { return qRed(p) > 200 && qGreen(p) < 110 && qBlue(p) < 100; }

// Uma ilha e a superfície dos seus painéis, com as molas avançadas à mão.
struct Cena {
    IslandModel modelo;
    QQuickView ilha;
    QQuickView painel;

    static constexpr int kLargura = 600, kAltura = 520;
    // O painel do calendário sem "Eventos no calendário" (os eventos são de
    // teste_eventos_imagem): 16 + 7 × 36 + 16 de largura; 16 + 74 (hora e data) + 43,2
    // (título) + 28,8 (dias da semana) + 6 × 36 + 6 + 16 de altura; 8 abaixo da pílula.
    static constexpr QRect kPainel{(kLargura - 284) / 2, 6 + 30 + 8, 284, 400};

    explicit Cena(int estilo = IslandModel::IslandStyle, int altura = kAltura)
    {
        modelo.setLocale(QLocale(QLocale::Portuguese, QLocale::Brazil));
        modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 1, 50)));
        modelo.setStyle(estilo);
        modelo.calendar()->setShowEvents(false);
        loadIslandSurface(ilha, &modelo, QSize(kLargura, altura));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, foraDaPilula());
        painel.resize(kLargura, altura);
        loadPanelSurface(painel, &modelo, ilha.rootObject());
    }

    QRect pilula() const
    {
        const QRect aberta = ilha.rootObject()->property("pilulaAberta").toRectF().toRect();
        return QRect((kLargura - aberta.width()) / 2, aberta.y(), aberta.width(), aberta.height());
    }
    QPoint relogio() const
    {
        QQuickItem *hora = ilha.rootObject()->findChild<QQuickItem *>(QStringLiteral("hora"));
        return hora->mapToScene(QPointF(hora->width() / 2, hora->height() / 2)).toPoint();
    }
    QPoint foraDaPilula() const { return QPoint(1, ilha.height() - 1); }
    void clicaNoRelogio() { QTest::mouseClick(&ilha, Qt::LeftButton, {}, relogio()); }

    void avancar(double segundos)
    {
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, segundos));
    }
    void abre()
    {
        clicaNoRelogio();
        (void)QTest::qWaitForWindowExposed(&painel);
        avancar(5);
    }

    QImage imagem() { return painel.grabWindow().convertToFormat(QImage::Format_ARGB32); }
    static QRect pintado(const QImage &image)
    {
        QRect area;
        for (int y = 0; y < image.height(); ++y)
            for (int x = 0; x < image.width(); ++x)
                if (qAlpha(image.pixel(x, y)) > 128) // a suavização deixa as bordas quase opacas
                    area |= QRect(x, y, 1, 1);
        return area;
    }
    // O meio do dia na linha e na coluna dadas da grade do mês.
    static QPoint dia(int linha, int coluna)
    {
        return kPainel.topLeft() + QPoint(16 + coluna * 36 + 18, 16 + 74 + 72 + linha * 36 + 18);
    }
    static int claros(const QImage &image, const QRect &area)
    {
        int n = 0;
        for (int y = area.top(); y <= area.bottom(); ++y)
            for (int x = area.left(); x <= area.right(); ++x)
                n += qRed(image.pixel(x, y)) > 180 && qGreen(image.pixel(x, y)) > 180;
        return n;
    }
};

class TestePainelImagem : public QObject {
    Q_OBJECT
private slots:
    // O painel em si, com um conteúdo mais estreito que a pílula: fica sob o item clicado,
    // sem passar das pontas dela (mod: Panel::CenterWanted, linha 31447).
    void umPainelEstreitoFicaSobOItemSemPassarDasPontasDaPilula()
    {
        qmlRegisterType<Spring>("Ilha", 1, 0, "Mola");
        QQuickView view;
        QQmlComponent conteudo(view.engine());
        conteudo.setData("import QtQuick\nItem { implicitWidth: 68; implicitHeight: 40 }", QUrl());
        view.setResizeMode(QQuickView::SizeRootObjectToView);
        view.resize(600, 200);
        view.setInitialProperties({{QStringLiteral("origem"), QRectF(100, 6, 400, 30)},
                                   {QStringLiteral("conteudo"), QVariant::fromValue(&conteudo)}});
        view.setSource(QUrl(QStringLiteral("qrc:/ilha/Painel.qml")));
        QCOMPARE(view.status(), QQuickView::Ready);
        QQuickItem *painel = view.rootObject();
        const auto alvoCom = [painel](double ancora) {
            painel->setProperty("ancora", ancora);
            return painel->property("alvo").toRectF().toRect();
        };
        // 68 + 2 × 16 de largura, 40 + 2 × 16 de altura, a 8 da pílula.
        QCOMPARE(alvoCom(300), QRect(250, 44, 100, 72));
        QCOMPARE(alvoCom(231), QRect(181, 44, 100, 72));
        QCOMPARE(alvoCom(110), QRect(100, 44, 100, 72));
        QCOMPARE(alvoCom(495), QRect(400, 44, 100, 72));
        // E nunca para fora da tela, mesmo com a origem junto à borda.
        painel->setProperty("origem", QRectF(540, 0, 0, 28));
        QCOMPARE(alvoCom(540), QRect(490, 36, 100, 72));
        painel->setProperty("origem", QRectF(590, 0, 0, 28));
        QCOMPARE(alvoCom(590), QRect(500, 36, 100, 72));
    }

    // Na largura da ilha (islandPanelsFollow): pelo menos da largura da origem, com o
    // conteúdo no meio (mod: Panel::Open, 31197; CenterWanted, 31451; Render, 31606).
    void naLarguraDaIlhaOPainelTemPeloMenosALarguraDaPilula()
    {
        qmlRegisterType<Spring>("Ilha", 1, 0, "Mola");
        QQuickView view;
        QQmlComponent conteudo(view.engine());
        conteudo.setData("import QtQuick\nItem { implicitWidth: 68; implicitHeight: 40 }", QUrl());
        view.setResizeMode(QQuickView::SizeRootObjectToView);
        view.resize(600, 200);
        view.setInitialProperties({{QStringLiteral("origem"), QRectF(100, 6, 400, 30)},
                                   {QStringLiteral("ancora"), 231.0},
                                   {QStringLiteral("larguraMinima"), 400.0},
                                   {QStringLiteral("aberto"), true},
                                   {QStringLiteral("conteudo"), QVariant::fromValue(&conteudo)}});
        view.setSource(QUrl(QStringLiteral("qrc:/ilha/Painel.qml")));
        QCOMPARE(view.status(), QQuickView::Ready);
        QQuickItem *painel = view.rootObject();
        QCOMPARE(painel->property("alvo").toRectF().toRect(), QRect(100, 44, 400, 72));
        QMetaObject::invokeMethod(painel, "avancar", Q_ARG(QVariant, 5.0));
        QQuickItem *item = qvariant_cast<QQuickItem *>(painel->property("item"));
        QCOMPARE(item->mapToScene(QPointF(0, 0)).toPoint(), QPoint(100 + (400 - 68) / 2, 44 + 16));
        // Mais estreita que o conteúdo, a largura mínima não muda nada.
        painel->setProperty("larguraMinima", 50.0);
        QCOMPARE(painel->property("alvo").toRectF().toRect(), QRect(181, 44, 100, 72));
    }

    // O tamanho dos painéis (islandPanelSize) cresce o conteúdo, o espaço interno e o raio
    // juntos (mod: PanelScale, 73952; o raio, 31563).
    void oTamanhoDosPaineisCresceOPainelInteiro()
    {
        Cena cena(IslandModel::IslandStyle, 700);
        LookOptions aparencia;
        aparencia.panelSize = 130;
        cena.modelo.look()->setOptions(aparencia);
        cena.abre();
        const QImage imagem = cena.imagem();
        // (284 − 32) × 1,3 + 2 × 16 × 1,3 = 369,2 de largura; 368 × 1,3 + 41,6 = 520 de altura.
        const QRect p((Cena::kLargura - 369) / 2, 6 + 30 + 8, 369, 520);
        QCOMPARE(Cena::pintado(imagem), p);
        // Raio de 26 × 1,3: a 8 px do canto na diagonal ainda é fora (a 100% já seria o
        // painel), a 12 é o painel.
        QCOMPARE(qAlpha(imagem.pixel(p.topLeft() + QPoint(8, 8))), 0);
        QVERIFY(preto(imagem.pixel(p.topLeft() + QPoint(12, 12))));
        // Espaço interno de 16 × 1,3: nada desenhado junto à borda.
        QCOMPARE(Cena::claros(imagem, p.adjusted(1, 1, -1, -1)) - Cena::claros(imagem, p.adjusted(21, 21, -21, -21)),
                 0);
        // Os cliques caem no que está desenhado: a seta do mês seguinte, crescida.
        const QPoint proximo = p.topLeft() + (QPointF(p.width() - 20.8 - 18 * 1.3, 20.8 + (74 + 21) * 1.3)).toPoint();
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, proximo);
        QCOMPARE(cena.modelo.calendar()->title(), QStringLiteral("Novembro de 2026"));
    }

    // Os cantos dos painéis tão redondos quanto os da pílula (islandPillCorners; mod:
    // PanelCornerShare, 27712): sem cantos, o painel é reto.
    void osCantosDoPainelSeguemOsDaPilula()
    {
        Cena cena;
        LookOptions aparencia;
        aparencia.pillCorners = 0;
        cena.modelo.look()->setOptions(aparencia);
        cena.abre();
        const QImage imagem = cena.imagem();
        QCOMPARE(Cena::pintado(imagem), Cena::kPainel);
        QVERIFY(preto(imagem.pixel(Cena::kPainel.topLeft() + QPoint(1, 1))));
    }

    // Com "Painéis na largura da ilha", a superfície dá ao painel a largura da pílula; na
    // Barra, não (o painel cai do item, mod: Panel::Open só com fromPill, 31197).
    void naLarguraDaIlhaASuperficieDaAoPainelALarguraDaPilula()
    {
        Cena cena;
        LookOptions aparencia;
        aparencia.panelsFollow = true;
        cena.modelo.look()->setOptions(aparencia);
        QQuickItem *painel = cena.painel.rootObject()->findChild<QQuickItem *>(QStringLiteral("painel"));
        QCOMPARE(painel->property("larguraMinima").toInt(), cena.pilula().width());
        cena.modelo.setStyle(IslandModel::BarStyle);
        QCOMPARE(painel->property("larguraMinima").toInt(), 0);
    }

    // Na Barra (28 de altura, a tela de ponta a ponta, os itens no fim) o painel cai do
    // relógio: nasce sob ele, com raio 16, e não passa da borda da tela.
    void naBarraOPainelCaiDoRelogio()
    {
        Cena cena(IslandModel::BarStyle);
        cena.clicaNoRelogio();
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("calendar"));
        QVERIFY(QTest::qWaitForWindowExposed(&cena.painel));
        // Nasce atrás da barra, sem cobrir o que ela mostra (issue 140): o primeiro pedaço à mostra sai
        // da borda de baixo dela, sob o relógio.
        cena.avancar(0.04);
        QRect nascendo = Cena::pintado(cena.imagem());
        for (int i = 0; i < 20 && nascendo.isEmpty(); ++i) {
            cena.avancar(0.02);
            nascendo = Cena::pintado(cena.imagem());
        }
        QVERIFY2(!nascendo.isEmpty() && nascendo.top() == 28 && nascendo.left() < cena.relogio().x()
                     && nascendo.right() > cena.relogio().x(),
                 qPrintable(QStringLiteral("%1 %2 %3").arg(nascendo.left()).arg(nascendo.right()).arg(nascendo.top())));
        cena.avancar(5);
        const QImage imagem = cena.imagem();
        const QRect p(Cena::kLargura - 284, 28 + 8, 284, 400);
        QCOMPARE(Cena::pintado(imagem), p);
        // Raio de 16: a 3 px do canto na diagonal é fora, a 6 já é o painel.
        QCOMPARE(qAlpha(imagem.pixel(p.topLeft() + QPoint(3, 3))), 0);
        QVERIFY(preto(imagem.pixel(p.topLeft() + QPoint(6, 6))));
        // A barra continua com os cliques dela.
        QVERIFY(!panelInputRegion(cena.painel).contains(QPoint(20, 14)));
        QVERIFY(panelInputRegion(cena.painel).contains(QPoint(20, 100)));
    }

    // Sem animações o painel não espera para descer: abre e fecha inteiro no primeiro quadro.
    void semAnimacoesOPainelAbreEFechaNoPrimeiroQuadro()
    {
        Cena cena;
        cena.modelo.setAnimations(true, 2, 125, 0);
        cena.clicaNoRelogio();
        QVERIFY(QTest::qWaitForWindowExposed(&cena.painel));
        cena.avancar(1.0 / 60);
        QCOMPARE(Cena::pintado(cena.imagem()).intersected(Cena::kPainel), Cena::kPainel);
        cena.modelo.closePanel();
        cena.avancar(1.0 / 60);
        QVERIFY(!cena.painel.rootObject()->property("visivel").toBool());
    }

    // O relógio de quadros de verdade, sem avançar à mão, com o limite de 30 por segundo.
    void comLimiteDeQuadrosOProprioRelogioAbreOPainel()
    {
        Cena cena;
        cena.modelo.setAnimations(true, 0, 125, 3);
        cena.clicaNoRelogio();
        QVERIFY(QTest::qWaitForWindowExposed(&cena.painel));
        QTRY_COMPARE(Cena::pintado(cena.imagem()).intersected(Cena::kPainel), Cena::kPainel);
    }

    void semPainelAbertoNaoHaSuperficieNaTela()
    {
        Cena cena;
        QCOMPARE(cena.painel.status(), QQuickView::Ready);
        QVERIFY(!cena.painel.isVisible());
        QVERIFY(panelInputRegion(cena.painel).isEmpty());
    }

    void oCliqueNoRelogioAbreOCalendarioSobAPilula()
    {
        Cena cena;
        cena.clicaNoRelogio();
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("calendar"));
        // De onde: o meio do relógio, a partir da ponta esquerda da pílula.
        QCOMPARE(qRound(cena.modelo.panelAnchor()),
                 cena.relogio().x() - cena.ilha.rootObject()->property("pilulaAberta").toRectF().toRect().x());
        QTRY_VERIFY(cena.painel.isVisible());
        QVERIFY(QTest::qWaitForWindowExposed(&cena.painel));
        cena.avancar(5);

        const QImage imagem = cena.imagem();
        if (qEnvironmentVariableIsSet("ILHA_SALVAR_IMAGEM"))
            imagem.save(qEnvironmentVariable("ILHA_SALVAR_IMAGEM"));
        const QRect p = Cena::kPainel;
        QCOMPARE(Cena::pintado(imagem), p);
        // Raio de 26: a 6 px do canto na diagonal ainda é fora, a 10 já é o painel.
        for (const QPoint &canto : {p.topLeft(), p.topRight(), p.bottomLeft(), p.bottomRight()}) {
            const QPoint paraDentro(canto.x() == p.left() ? 1 : -1, canto.y() == p.top() ? 1 : -1);
            QCOMPARE(qAlpha(imagem.pixel(canto + paraDentro * 6)), 0);
            QVERIFY(preto(imagem.pixel(canto + paraDentro * 10)));
        }
        // Borda interna de 1 px, a cor do texto a 10% sobre o preto.
        const int meio = p.center().y();
        QVERIFY2(qAbs(qRed(imagem.pixel(p.left(), meio)) - 26) <= 4,
                 qPrintable(QString::number(qRed(imagem.pixel(p.left(), meio)))));
        QVERIFY(preto(imagem.pixel(p.left() + 1, meio)));
        QVERIFY(preto(imagem.pixel(p.right() - 1, meio)));
        // Espaço interno de 16: nada desenhado junto à borda.
        QCOMPARE(Cena::claros(imagem, p.adjusted(1, 1, -1, -1))
                     - Cena::claros(imagem, p.adjusted(16, 16, -16, -16)), 0);
    }

    // Com a engrenagem à mostra, o painel que abre a leva esmaecendo (mod: TogglePanel,
    // 117986) e sai da pílula do mesmo jeito.
    void comAEngrenagemAMostraOPainelSaiDaPilulaEElaEsmaece()
    {
        Cena cena;
        QTest::mouseClick(&cena.ilha, Qt::RightButton, {}, cena.relogio());
        QVERIFY(cena.modelo.gearVisible());
        cena.clicaNoRelogio();
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("calendar"));
        QVERIFY(cena.modelo.gearLeaving());
        QVERIFY(QTest::qWaitForWindowExposed(&cena.painel));
        // Nasce atrás da pílula: por cima dela, nada (a ilha é outra janela, por baixo).
        cena.avancar(0);
        QVERIFY(Cena::pintado(cena.imagem()).isEmpty());
    }

    // Com um painel aberto por clique, o botão direito mostra a engrenagem sem fechá-lo (mod:
    // ShowGearBubble, 111834-111845). O painel sai de trás da ilha (PanelPlace, 117947-117948;
    // Panel::Open, 31196): a engrenagem fica por cima dele, com os cliques dela.
    void comOPainelAbertoAEngrenagemFicaComOsCliquesDela()
    {
        Cena cena;
        cena.abre();
        QTest::mouseClick(&cena.ilha, Qt::RightButton, {}, cena.relogio());
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("calendar"));
        QVERIFY(cena.modelo.gearVisible());
        cena.modelo.advanceTime(0.1); // mais da metade à mostra
        // Na superfície da ilha e, centrada como a pílula, na dos painéis: 6 abaixo da pílula.
        const QPoint naIlha = cena.ilha.rootObject()->property("areaDaEngrenagem").toRectF().center().toPoint();
        QVERIFY(islandInputRegion(cena.ilha).contains(naIlha));
        const QPoint engrenagem(Cena::kLargura / 2, 6 + 30 + 6 + 15);
        QCOMPARE(naIlha.y(), engrenagem.y());
        QVERIFY(!panelInputRegion(cena.painel).contains(engrenagem));
        QVERIFY(panelInputRegion(cena.painel).contains(engrenagem + QPoint(30, 0))); // ao lado dela
        QVERIFY(panelInputRegion(cena.painel).contains(Cena::kPainel.center()));
    }

    void oPainelCresceDeTrasDaPilulaPrimeiroParaOsLados()
    {
        Cena cena;
        cena.clicaNoRelogio();
        QVERIFY(QTest::qWaitForWindowExposed(&cena.painel));
        // Antes do primeiro quadro, a forma é a da pílula, atrás dela: nada pintado.
        cena.avancar(0);
        QVERIFY(Cena::pintado(cena.imagem()).isEmpty());

        // Para os lados na hora; para baixo 0,05 s depois.
        cena.avancar(0.04);
        QRect forma = Cena::pintado(cena.imagem());
        QVERIFY(forma.width() > cena.pilula().width());
        QCOMPARE(forma.top(), 6);
        QCOMPARE(forma.height(), 30);
        // Só ao lado da pílula, nunca por cima dela (issue 142): abrindo e, no fim do teste, fechando.
        QVERIFY(Cena::pintado(cena.imagem().copy(cena.pilula())).isEmpty());

        cena.avancar(0.2);
        QVERIFY(Cena::pintado(cena.imagem().copy(cena.pilula())).isEmpty());
        forma = Cena::pintado(cena.imagem());
        const double lados = double(forma.width() - cena.pilula().width()) / (284 - cena.pilula().width());
        const double baixo = double(forma.bottom() - cena.pilula().bottom()) / (Cena::kPainel.bottom() - cena.pilula().bottom());
        QVERIFY2(lados > baixo && baixo > 0 && lados < 1,
                 qPrintable(QStringLiteral("%1 %2").arg(lados).arg(baixo)));
        QVERIFY(forma.top() > 6 && forma.top() < Cena::kPainel.top());

        // Sem passar do tamanho (amortecimento 1), até assentar.
        for (int i = 0; i < 40; ++i) {
            cena.avancar(0.05);
            forma = Cena::pintado(cena.imagem());
            QVERIFY(forma.width() <= 284 && forma.bottom() <= Cena::kPainel.bottom());
        }
        QCOMPARE(forma, Cena::kPainel);
        cena.modelo.closePanel();
        for (int i = 0; i < 40; ++i) {
            cena.avancar(0.02);
            QVERIFY(Cena::pintado(cena.imagem().copy(cena.pilula())).isEmpty());
        }
    }

    void oCalendarioMostraAHoraOMesEHojeDestacado()
    {
        Cena cena;
        cena.abre();
        const QImage imagem = cena.imagem();
        const QRect p = Cena::kPainel;
        // A hora grande no topo, no meio; a data por extenso sob ela.
        const QRect hora(p.left() + 16, p.top() + 16, 252, 46);
        QVERIFY(Cena::claros(imagem, hora) > 300);
        QCOMPARE(Cena::claros(imagem, hora.adjusted(0, 0, -200, 0)), 0);
        QCOMPARE(Cena::claros(imagem, hora.adjusted(200, 0, 0, 0)), 0);
        // Hoje, sábado 3 de outubro de 2026: primeira semana, última coluna, em um círculo
        // vermelho de raio 14,4. Os outros dias não têm círculo.
        const QPoint hoje = Cena::dia(0, 6);
        QVERIFY(vermelho(imagem.pixel(hoje + QPoint(-11, 0))));
        QVERIFY(vermelho(imagem.pixel(hoje + QPoint(0, 12))));
        QVERIFY(preto(imagem.pixel(hoje + QPoint(-16, 0))));
        QVERIFY(preto(imagem.pixel(Cena::dia(1, 6) + QPoint(-11, 0))));
        QVERIFY(preto(imagem.pixel(Cena::dia(0, 5) + QPoint(-11, 0))));
        // Os dias do mês são claros; os do mês vizinho, apagados.
        const auto diaClaro = [&](const QPoint &meio) {
            return Cena::claros(imagem, QRect(meio - QPoint(10, 10), QSize(20, 20))) > 0;
        };
        QVERIFY(diaClaro(Cena::dia(0, 4)));  // 1º de outubro
        QVERIFY(!diaClaro(Cena::dia(0, 3))); // 30 de setembro
        QVERIFY(diaClaro(Cena::dia(4, 6)));  // 31 de outubro
        QVERIFY(!diaClaro(Cena::dia(5, 0))); // 1º de novembro
    }

    void asSetasMudamOMesMostrado()
    {
        Cena cena;
        cena.abre();
        const QRect p = Cena::kPainel;
        // As setas ficam à direita do título: duas vagas de 36 × 43,2.
        const QPoint proximo(p.right() - 16 - 18, p.top() + 16 + 74 + 21);
        const QPoint anterior = proximo - QPoint(36, 0);
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, proximo);
        QCOMPARE(cena.modelo.calendar()->title(), QStringLiteral("Novembro de 2026"));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("calendar"));
        const QImage novembro = cena.imagem();
        QVERIFY(preto(novembro.pixel(Cena::dia(0, 6) + QPoint(-11, 0))));
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, anterior);
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, anterior);
        QCOMPARE(cena.modelo.calendar()->title(), QStringLiteral("Setembro de 2026"));
    }

    void comOPainelAbertoOCliqueForaFechaEAPilulaContinuaComOsSeusCliques()
    {
        Cena cena;
        cena.abre();
        // A superfície toma os cliques da tela toda, menos os da pílula.
        const QRegion entrada = panelInputRegion(cena.painel);
        QVERIFY(entrada.contains(QPoint(3, Cena::kAltura - 3)));
        QVERIFY(entrada.contains(Cena::kPainel.center()));
        QVERIFY(!entrada.contains(cena.pilula().center()));
        QVERIFY(!entrada.contains(cena.pilula().topLeft() + QPoint(2, 15)));

        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::kPainel.center());
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("calendar"));
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, QPoint(3, Cena::kAltura - 3));
        QCOMPARE(cena.modelo.openPanel(), QString());

        // Fecha voltando para trás da pílula; assentado, a superfície sai da tela.
        QVERIFY(cena.painel.isVisible());
        cena.avancar(0.1);
        const QRect forma = Cena::pintado(cena.imagem());
        QVERIFY(forma.height() < 400 && forma.height() > 30);
        cena.avancar(5);
        QTRY_VERIFY(!cena.painel.isVisible());
        QVERIFY(panelInputRegion(cena.painel).isEmpty());
    }

    void oEscFechaOPainel()
    {
        Cena cena;
        cena.abre();
        QTest::keyClick(&cena.painel, Qt::Key_Escape);
        QCOMPARE(cena.modelo.openPanel(), QString());
    }

    void outroCliqueNoRelogioFechaOPainel()
    {
        Cena cena;
        cena.abre();
        cena.clicaNoRelogio();
        QCOMPARE(cena.modelo.openPanel(), QString());
    }

    void oMouseParadoNoRelogioAbreOPainelSemTomarOsCliquesDeFora()
    {
        Cena cena;
        cena.modelo.setHoverOpens(true);
        QTest::mouseMove(&cena.ilha, cena.relogio());
        cena.modelo.advanceTime(0.45);
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("calendar"));
        cena.avancar(5);
        // Só o painel recebe cliques; o resto da tela continua com a janela de baixo.
        const QRegion entrada = panelInputRegion(cena.painel);
        QVERIFY(entrada.contains(Cena::kPainel.center()));
        QVERIFY(!entrada.contains(QPoint(3, Cena::kAltura - 3)));
        QVERIFY(!entrada.contains(cena.pilula().center()));

        // O mouse no painel o mantém aberto; um clique nele o deixa como aberto por clique.
        QTest::mouseMove(&cena.ilha, cena.foraDaPilula());
        QTest::mouseMove(&cena.painel, Cena::kPainel.center());
        cena.modelo.advanceTime(2);
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("calendar"));
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::kPainel.center());
        QVERIFY(!cena.modelo.panelQuiet());
        QVERIFY(panelInputRegion(cena.painel).contains(QPoint(3, Cena::kAltura - 3)));
    }

    void oMouseQueSaiDoRelogioAntesDaHoraNaoAbreOPainel()
    {
        Cena cena;
        cena.modelo.setHoverOpens(true);
        QTest::mouseMove(&cena.ilha, cena.relogio());
        cena.modelo.advanceTime(0.3);
        QTest::mouseMove(&cena.ilha, cena.foraDaPilula());
        cena.modelo.advanceTime(0.3);
        QCOMPARE(cena.modelo.openPanel(), QString());
    }
};

ILHA_TEST_MAIN(TestePainelImagem)
#include "teste_painel_imagem.moc"
