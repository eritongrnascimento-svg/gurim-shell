// A engrenagem sob a ilha, desenhada fora da tela: botão direito na pílula a mostra,
// o clique nela pede as Configurações. Medidas do mod (kGearBubble*, linha 27724).
// O tempo de ficar e de receber cliques corre no relógio da ilha (advanceTime); o desenho, no
// relógio de quadros da superfície (avancar), os dois avançados à mão.
#include "apoio/teste.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QImage>
#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>

static bool isBlack(QRgb p) { return qAlpha(p) == 255 && qRed(p) < 8 && qGreen(p) < 8 && qBlue(p) < 8; }
// A borda de 10% do primeiro plano sobre o fundo (mod: 108849-108856) clareia o contorno.
static bool isDark(QRgb p) { return qAlpha(p) == 255 && qRed(p) < 60; }

class TesteEngrenagem : public QObject {
    Q_OBJECT

    IslandModel m_modelo;
    QQuickView m_view;

    QImage grab() { return m_view.grabWindow().convertToFormat(QImage::Format_ARGB32); }
    // Da pílula desenhada, não da janela: o tamanho da janela chega um passo depois.
    QPoint meioDaPilula() const { return m_view.rootObject()->property("areaDaPilula").toRectF().center().toPoint(); }
    QPoint pontaDaEngrenagem() const { return QPoint(m_view.width() / 2 - 18, 6 + 30 + 6 + 15); }
    void avancar(double segundos) { QMetaObject::invokeMethod(m_view.rootObject(), "avancar", Q_ARG(QVariant, segundos)); }
    // A bolha desenhada, que cresce e encolhe; a engrenagem em si recebe o clique inteira.
    QQuickItem *bolha() const { return m_view.rootObject()->findChild<QQuickItem *>(QStringLiteral("bolhaDaEngrenagem")); }
    bool recebeCliques() { return islandInputRegion(m_view).contains(pontaDaEngrenagem()); }
    // Some de vez: escondida e passado o esmaecer.
    void tira()
    {
        m_modelo.closePanel();
        m_modelo.hideGear();
        m_modelo.advanceTime(1);
    }

private slots:
    void initTestCase()
    {
        m_modelo.setNow(QTime(14, 5));
        loadIslandSurface(m_view, &m_modelo);
        QCOMPARE(m_view.status(), QQuickView::Ready);
        m_view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&m_view));
    }

    void semBotaoDireitoNaoHaEngrenagem()
    {
        QCOMPARE(grab().height(), 6 + 30 + 4); // 4 de folga para a pílula passar do tamanho ao abrir
        QVERIFY(!recebeCliques());
    }

    void oBotaoDireitoNaPilulaMostraAEngrenagemSobEla()
    {
        QTest::mouseClick(&m_view, Qt::RightButton, {}, meioDaPilula());
        QVERIFY(m_modelo.gearVisible());
        QTRY_COMPARE(m_view.height(), 6 + 30 + 42);
        avancar(1); // já entrou

        const QImage imagem = grab();
        if (qEnvironmentVariableIsSet("ILHA_SALVAR_IMAGEM"))
            imagem.save(qEnvironmentVariable("ILHA_SALVAR_IMAGEM"));
        const int meio = imagem.width() / 2;
        // 6 de folga entre a pílula e a bolha.
        for (int y = 36; y < 42; ++y)
            QVERIFY2(qAlpha(imagem.pixel(meio, y)) == 0, qPrintable(QString::number(y)));
        // Bolha preta de 46 × 30, centrada sob a pílula, pontas redondas.
        const int y = 42 + 15;
        int primeiro = -1, ultimo = -1;
        for (int x = 0; x < imagem.width(); ++x) {
            if (qAlpha(imagem.pixel(x, y)) > 128) { // a suavização deixa as bordas quase opacas
                primeiro = primeiro < 0 ? x : primeiro;
                ultimo = x;
            }
        }
        QCOMPARE(ultimo - primeiro + 1, 46);
        QVERIFY2(qAbs(primeiro + ultimo + 1 - imagem.width()) <= 1, "fora do centro");
        QVERIFY(isBlack(imagem.pixel(primeiro + 1, y)));
        QVERIFY(isBlack(imagem.pixel(ultimo - 1, y)));
        QVERIFY(isDark(imagem.pixel(meio, 42)));
        QVERIFY(isDark(imagem.pixel(meio, 71)));
        QVERIFY(isBlack(imagem.pixel(meio, 44)));
        QVERIFY(qAlpha(imagem.pixel(primeiro, 42)) == 0);
        QVERIFY(qAlpha(imagem.pixel(ultimo, 71)) == 0);
        // O ícone (traço fino, suavizado) é claro, no meio da bolha.
        int claros = 0;
        for (int dy = -8; dy <= 8; ++dy)
            for (int dx = -8; dx <= 8; ++dx)
                claros += qRed(imagem.pixel(meio + dx, y + dy)) > 90;
        QVERIFY2(claros > 30, qPrintable(QString::number(claros)));
    }

    void aEngrenagemRecebeCliques()
    {
        m_modelo.advanceTime(0.1); // mais da metade à mostra (ver soComMaisDaMetade…)
        // A região de entrada da superfície cobre a pílula e a bolha, não a folga.
        const QRegion entrada = islandInputRegion(m_view);
        QVERIFY(entrada.contains(meioDaPilula()));
        QVERIFY(entrada.contains(pontaDaEngrenagem()));
        QVERIFY(!entrada.contains(QPoint(m_view.width() / 2, 38)));
    }

    // Clicada, sai esmaecendo; na primeira metade da saída ainda recebe o clique (mod: HitTest,
    // 117750: GearAmount > 0,5). A 125%, a saída de 0,25 s leva 0,2 s; a metade, 0,1 s.
    void oCliqueNaEngrenagemPedeAsConfiguracoesEElaSome()
    {
        QSignalSpy pediu(&m_modelo, &IslandModel::settingsRequested);
        QTest::mouseClick(&m_view, Qt::LeftButton, {}, pontaDaEngrenagem());
        QCOMPARE(pediu.count(), 1);
        QVERIFY(!m_modelo.gearVisible());
        QVERIFY(recebeCliques());
        m_modelo.advanceTime(0.1);
        QVERIFY(!recebeCliques());
        m_modelo.advanceTime(0.15); // o lugar dela fica 0,25 s (112467)
        QTRY_COMPARE(m_view.height(), 6 + 30 + 4);
    }

    // No relógio da ilha, não no de parede: 4 s, contados de novo a cada clique (mod:
    // kGearBubbleStay, linha 27731, em ShowGearBubble, 111842).
    void aEngrenagemSomeSozinhaDepoisDe4Segundos()
    {
        QTest::mouseClick(&m_view, Qt::RightButton, {}, meioDaPilula());
        QVERIFY(m_modelo.gearVisible());
        m_modelo.advanceTime(3);
        QTest::mouseClick(&m_view, Qt::RightButton, {}, meioDaPilula());
        m_modelo.advanceTime(3.9);
        QVERIFY(m_modelo.gearVisible());
        m_modelo.advanceTime(0.1);
        QVERIFY(!m_modelo.gearVisible());
    }

    // Com o mouse nela, fica; ao sair, mais 1,5 s (mod: kGearBubbleLinger, linhas 27732 e 112463).
    void comOMouseNelaAEngrenagemFica()
    {
        tira();
        QTest::mouseClick(&m_view, Qt::RightButton, {}, meioDaPilula());
        QTRY_COMPARE(m_view.height(), 6 + 30 + 42);
        m_modelo.advanceTime(0.1); // o mouse conta com mais da metade à mostra (HitTest)
        QTest::mouseMove(&m_view, pontaDaEngrenagem());
        m_modelo.advanceTime(10);
        QVERIFY(m_modelo.gearVisible());
        QTest::mouseMove(&m_view, QPoint(m_view.width() / 2, 38)); // na folga, fora dela
        m_modelo.advanceTime(1.4);
        QVERIFY(m_modelo.gearVisible());
        m_modelo.advanceTime(0.1);
        QVERIFY(!m_modelo.gearVisible());

        // Clicada, ela some com o mouse em cima; mostrada de novo, o mouse nela ainda a segura.
        m_modelo.advanceTime(1);
        QTest::mouseClick(&m_view, Qt::RightButton, {}, meioDaPilula());
        QTRY_COMPARE(m_view.height(), 6 + 30 + 42);
        m_modelo.advanceTime(0.1);
        QTest::mouseClick(&m_view, Qt::LeftButton, {}, pontaDaEngrenagem());
        QVERIFY(!m_modelo.gearVisible());
        QTest::mouseClick(&m_view, Qt::RightButton, {}, meioDaPilula());
        QTRY_COMPARE(m_view.height(), 6 + 30 + 42);
        m_modelo.advanceTime(0.1);
        QTest::mouseMove(&m_view, pontaDaEngrenagem());
        m_modelo.advanceTime(10);
        QVERIFY(m_modelo.gearVisible());
    }

    // Com islandHoverOpen, o botão apertado para a abertura pelo mouse parado: a engrenagem
    // fica (mod: OnMouseButton, linha 117642). Só um item novo sob o mouse conta de novo
    // (119719-119721); o painel que abre a leva embora, como no mod (TogglePanel, 117986).
    void oBotaoDireitoNoItemNaoDeixaOMouseParadoAbrirOPainel()
    {
        tira();
        m_modelo.setHoverOpens(true);
        QTest::mouseMove(&m_view, meioDaPilula()); // o relógio
        m_modelo.advanceTime(0.3);
        QTest::mouseClick(&m_view, Qt::RightButton, {}, meioDaPilula());
        m_modelo.advanceTime(1);
        QVERIFY(m_modelo.gearVisible());
        QCOMPARE(m_modelo.openPanel(), QString());

        QTest::mouseMove(&m_view, QPoint(m_view.width() / 2, 38)); // fora da pílula
        QTest::mouseMove(&m_view, meioDaPilula());
        m_modelo.advanceTime(0.45);
        QCOMPARE(m_modelo.openPanel(), QStringLiteral("calendar"));
        QVERIFY(!m_modelo.gearVisible());
        m_modelo.setHoverOpens(false);
    }

    // Entra com uma mola de 0,4 s (mod: kGearBubbleIn, 27730; GearAmount, 111935-111937), saindo
    // da borda junto à pílula (108821-108832) e passando um pouco do tamanho. A 100%: aos 0,1 s
    // está a 0,569 (SpringOut de 0,25); aos 0,3 s, perto do pico de 1,02.
    void aEngrenagemEntraComUmaMola()
    {
        tira();
        m_modelo.setAnimations(true, 0, 100, 0);
        m_modelo.showGear(); // sem rodar o laço de eventos até medir: nenhum quadro de parede entra
        avancar(0.1);
        QVERIFY2(qAbs(bolha()->width() - 46 * 0.569) < 1.5, qPrintable(QString::number(bolha()->width())));
        QVERIFY2(qAbs(bolha()->height() - 30 * 0.569) < 1, qPrintable(QString::number(bolha()->height())));
        QCOMPARE(bolha()->y(), 0.0); // da borda de cima, junto à pílula
        QVERIFY2(qAbs(bolha()->x() + bolha()->width() / 2 - 23) < 0.01, "fora do centro");
        avancar(0.2);
        QVERIFY2(bolha()->width() > 46, qPrintable(QString::number(bolha()->width())));
        avancar(1);
        QCOMPARE(bolha()->width(), 46.0);
        QCOMPARE(bolha()->height(), 30.0);
        QTRY_COMPARE(m_view.height(), 6 + 30 + 42);
        m_modelo.setAnimations(true, 0, 125, 0);
    }

    // Nas parciais, a mola não passa do tamanho (amortecimento 1, como as molas da ilha).
    void nasParciaisAEngrenagemEntraSemPassarDoTamanho()
    {
        tira();
        m_modelo.setAnimations(true, 1, 100, 0);
        QTest::mouseClick(&m_view, Qt::RightButton, {}, meioDaPilula());
        QTRY_COMPARE(m_view.height(), 6 + 30 + 42);
        for (int i = 0; i < 40; ++i) {
            avancar(0.01);
            QVERIFY2(bolha()->width() <= 46, qPrintable(QString::number(bolha()->width())));
        }
        avancar(0.1);
        QCOMPARE(bolha()->width(), 46.0);
        m_modelo.setAnimations(true, 0, 125, 0);
    }

    // Recebe o clique e o mouse só com mais da metade à mostra, entrando ou saindo (mod: HitTest,
    // 117750). A 100%, a mola passa da metade logo antes de 0,1 s; a saída, aos 0,125 s.
    void soComMaisDaMetadeAMostraElaRecebeOClique()
    {
        tira();
        m_modelo.setAnimations(true, 0, 100, 0);
        QTest::mouseClick(&m_view, Qt::RightButton, {}, meioDaPilula());
        QTRY_COMPARE(m_view.height(), 6 + 30 + 42);
        QVERIFY(!recebeCliques());
        m_modelo.advanceTime(0.05);
        QVERIFY(!recebeCliques());
        m_modelo.advanceTime(0.05);
        QVERIFY(recebeCliques());

        m_modelo.hideGear();
        m_modelo.advanceTime(0.1);
        QVERIFY(recebeCliques());
        QSignalSpy pediu(&m_modelo, &IslandModel::settingsRequested);
        QTest::mouseClick(&m_view, Qt::LeftButton, {}, pontaDaEngrenagem());
        QCOMPARE(pediu.count(), 1);
        m_modelo.advanceTime(0.03);
        QVERIFY(!recebeCliques());
        m_modelo.setAnimations(true, 0, 125, 0);
    }

    // Some esmaecendo e encolhendo (mod: HideGearBubble, 111847-111851; GearAmount, 111938-111942;
    // 108828-108833): ainda desenhada por kGearBubbleOut, 0,25 s no relógio da ilha (27733,
    // 112467). Outro botão direito no meio da saída a traz de novo do começo (111838-111841).
    void aEngrenagemSomeEsmaecendo()
    {
        QQuickItem *engrenagem = m_view.rootObject()->findChild<QQuickItem *>(QStringLiteral("engrenagem"));
        tira();
        QTest::mouseClick(&m_view, Qt::RightButton, {}, meioDaPilula());
        QTRY_COMPARE(m_view.height(), 6 + 30 + 42);
        avancar(1);
        m_modelo.hideGear();
        QVERIFY(!m_modelo.gearVisible());
        QVERIFY(engrenagem->isVisible());
        // A 125%, aos 0,08 s a saída vai em 0,4: 1 − EaseInOutCubic(0,4) = 0,744.
        avancar(0.08);
        QVERIFY2(qAbs(bolha()->width() - 46 * 0.744) < 1.5, qPrintable(QString::number(bolha()->width())));
        m_modelo.advanceTime(0.24);
        QVERIFY(engrenagem->isVisible());
        QCOMPARE(m_view.height(), 6 + 30 + 42);

        m_modelo.showGear(); // o botão direito, sem rodar o laço de eventos até medir
        QVERIFY(m_modelo.gearVisible());
        QCOMPARE(bolha()->width(), 0.0);
        QVERIFY(!recebeCliques());
        m_modelo.advanceTime(4);
        QVERIFY(!m_modelo.gearVisible());
        m_modelo.advanceTime(0.24);
        QVERIFY(engrenagem->isVisible());
        m_modelo.advanceTime(0.01);
        QVERIFY(!engrenagem->isVisible());
        QTRY_COMPARE(m_view.height(), 6 + 30 + 4);
    }

    // Sem animações, aparece e apaga na hora (mod: AnimationSeconds, 2956-2962), mas o lugar
    // dela fica os mesmos 0,25 s, como no mod.
    void semAnimacoesAEngrenagemApareceEApagaNaHora()
    {
        QQuickItem *engrenagem = m_view.rootObject()->findChild<QQuickItem *>(QStringLiteral("engrenagem"));
        tira();
        m_modelo.setAnimations(false, 0, 100, 0);
        QTest::mouseClick(&m_view, Qt::RightButton, {}, meioDaPilula());
        QCOMPARE(bolha()->width(), 46.0);
        QVERIFY(recebeCliques());
        m_modelo.hideGear();
        QCOMPARE(bolha()->width(), 0.0);
        QVERIFY(!recebeCliques());
        m_modelo.advanceTime(0.25);
        QVERIFY(!engrenagem->isVisible());
        m_modelo.setAnimations(true, 0, 125, 0);
    }

    // Mod 106726-106732: a janela com a engrenagem tem (6 + 30) × 1,1 arredondado para cima e
    // mais 2 abaixo da pílula, para ela quicar sem ser cortada: 42, não os 36 dela.
    void aJanelaTemAFolgaDe10PorCentoParaOQuique()
    {
        tira();
        m_modelo.setAnimations(true, 0, 100, 0);
        QTest::mouseClick(&m_view, Qt::RightButton, {}, meioDaPilula());
        QTRY_COMPARE(m_view.height(), 6 + 30 + 42);
        // No pico da mola, a bolha passa de 30 e ainda cabe na janela.
        avancar(0.3);
        QVERIFY(bolha()->height() > 30);
        QVERIFY(m_view.height() >= 6 + 30 + 6 + bolha()->height());
        m_modelo.setAnimations(true, 0, 125, 0);
    }

    // Mod: GearBubbleRect (111922) põe a engrenagem minimizada sobre a linha, na borda da tela; ela
    // não segura a ilha (CheckAutoHide, 103188-103199); quem recebe o mouse e o clique é ela, não
    // a faixa que traz a ilha de volta (HitTest, 117750).
    void minimizadaSaiPorCimaDaLinhaERecebeOClique()
    {
        tira();
        QQuickItem *engrenagem = m_view.rootObject()->findChild<QQuickItem *>(QStringLiteral("engrenagem"));
        QTest::mouseClick(&m_view, Qt::RightButton, {}, meioDaPilula());
        m_modelo.advanceTime(0.1);
        avancar(1);
        m_modelo.setAutoHide(true);
        m_modelo.clickArrow();
        QVERIFY(m_modelo.minimized());
        QVERIFY(m_modelo.gearVisible());
        avancar(1);
        QTRY_VERIFY(engrenagem->isVisible());
        QCOMPARE(engrenagem->y(), 6.0); // onde a pílula estaria (m_pill.top), a 6 px da borda
        const QPoint naEngrenagem(m_view.width() / 2, 12);
        QVERIFY(islandInputRegion(m_view).contains(naEngrenagem));
        QTRY_COMPARE(m_view.height(), 6 + 33 + 2); // só o que sai por cima da linha (106738)
        // O mouse nela não traz a ilha de volta, como a linha o faria.
        QTest::mouseMove(&m_view, naEngrenagem);
        m_modelo.advanceTime(0.1);
        QVERIFY(m_modelo.minimized());
        QSignalSpy pediu(&m_modelo, &IslandModel::settingsRequested);
        QTest::mouseClick(&m_view, Qt::LeftButton, {}, naEngrenagem);
        QCOMPARE(pediu.count(), 1);
        QVERIFY(m_modelo.minimized());
        m_modelo.setAutoHide(false);
        m_modelo.clickLine();
        tira();
    }

    // Mod 117731-117732: na Barra o botão direito abre as Configurações direto, sem engrenagem.
    void naBarraOBotaoDireitoAbreAsConfiguracoes()
    {
        tira();
        IslandModel barra;
        barra.setStyle(1);
        QQuickView vista;
        loadIslandSurface(vista, &barra, QSize(800, 300));
        vista.show();
        QVERIFY(QTest::qWaitForWindowExposed(&vista));
        QSignalSpy pediu(&barra, &IslandModel::settingsRequested);
        QTest::mouseClick(&vista, Qt::RightButton, {}, QPoint(vista.width() / 4, 10));
        QCOMPARE(pediu.count(), 1);
        QVERIFY(!barra.gearVisible());
        m_modelo.setStyle(0);
    }

    // A bolha de texto é a mesma bolha do mod (ShowTextBubble, 110250, e GearAmount, 111930-111945):
    // entra pela mesma mola, no relógio da ilha, e sai pela mesma curva cúbica. A 100%: aos 0,1 s
    // está a 0,569 (SpringOut de 0,25); a saída de 0,25 s, no meio dela, a 0,5.
    void aBolhaDeTextoEntraEEsaiComACurvaDaEngrenagem()
    {
        tira();
        QQuickItem *bolhaDeTexto = m_view.rootObject()->findChild<QQuickItem *>(QStringLiteral("bolhaDeTexto"));
        m_modelo.setAnimations(true, 0, 100, 0);
        m_modelo.showTextBubble(QStringLiteral("Olá"));
        avancar(0.1);
        QVERIFY2(qAbs(bolhaDeTexto->property("quanto").toDouble() - 0.569) < 0.01,
                 qPrintable(QString::number(bolhaDeTexto->property("quanto").toDouble())));
        avancar(0.2);
        QVERIFY(bolhaDeTexto->property("quanto").toDouble() > 1);
        QVERIFY(bolhaDeTexto->property("quanto").toDouble() <= 1.1);
        avancar(1);
        QCOMPARE(bolhaDeTexto->property("quanto").toDouble(), 1.0);
        m_modelo.hideTextBubble(QStringLiteral("Olá"));
        avancar(0.125);
        QVERIFY2(qAbs(bolhaDeTexto->property("quanto").toDouble() - 0.5) < 0.01,
                 qPrintable(QString::number(bolhaDeTexto->property("quanto").toDouble())));
        m_modelo.advanceTime(0.25);
        QVERIFY(!bolhaDeTexto->isVisible());
        m_modelo.setAnimations(true, 0, 125, 0);
    }

    // Nas parciais, como as molas da ilha, sem passar do tamanho; sem animações, na hora.
    void aBolhaDeTextoSegueONivelDasAnimacoes()
    {
        tira();
        QQuickItem *bolhaDeTexto = m_view.rootObject()->findChild<QQuickItem *>(QStringLiteral("bolhaDeTexto"));
        m_modelo.setAnimations(true, 1, 100, 0);
        m_modelo.showTextBubble(QStringLiteral("Olá"));
        for (int i = 0; i < 40; ++i) {
            avancar(0.01);
            QVERIFY(bolhaDeTexto->property("quanto").toDouble() <= 1.0);
        }
        m_modelo.hideTextBubble(QStringLiteral("Olá"));
        m_modelo.advanceTime(0.3);
        m_modelo.setAnimations(false, 0, 100, 0);
        m_modelo.showTextBubble(QStringLiteral("Olá"));
        QCOMPARE(bolhaDeTexto->property("quanto").toDouble(), 1.0);
        m_modelo.hideTextBubble(QStringLiteral("Olá"));
        QCOMPARE(bolhaDeTexto->property("quanto").toDouble(), 0.0);
        m_modelo.advanceTime(0.3);
        m_modelo.setAnimations(true, 0, 125, 0);
    }

    // O mouse sobre a engrenagem a acende com o primeiro plano a 0,12 (mod: 108842-108846), só
    // com mais da metade à mostra (HitTest, 117750); fora dela, apaga.
    void sobOMouseAEngrenagemAcende()
    {
        tira();
        QQuickItem *brilho = m_view.rootObject()->findChild<QQuickItem *>(QStringLiteral("brilhoDaEngrenagem"));
        QTest::mouseClick(&m_view, Qt::RightButton, {}, meioDaPilula());
        QTRY_COMPARE(m_view.height(), 6 + 30 + 42);
        m_modelo.advanceTime(0.1);
        avancar(1);
        QVERIFY(!brilho->isVisible());
        QTest::mouseMove(&m_view, pontaDaEngrenagem());
        QTRY_VERIFY(brilho->isVisible());
        const QColor cor = brilho->property("color").value<QColor>();
        QVERIFY2(qAbs(cor.alphaF() - 0.12) < 0.01, qPrintable(QString::number(cor.alphaF())));
        QTest::mouseMove(&m_view, QPoint(m_view.width() / 2, 38));
        QTRY_VERIFY(!brilho->isVisible());
        tira();
    }

    // Engrenagem e bolha de texto são uma bolha só, com um só relógio (mod: m_gearShownAt, 110267;
    // ShowGearBubble, 111835): o texto entra no lugar da engrenagem sem entrar de novo e a espera
    // cai para 1,6 s; a engrenagem tira o texto e volta a 4 s.
    void aBolhaDeTextoEAEngrenagemSeRevezam()
    {
        tira();
        QQuickItem *engrenagem = m_view.rootObject()->findChild<QQuickItem *>(QStringLiteral("engrenagem"));
        QQuickItem *bolhaDeTexto = m_view.rootObject()->findChild<QQuickItem *>(QStringLiteral("bolhaDeTexto"));
        m_modelo.setAnimations(true, 0, 100, 0);
        m_modelo.showGear();
        avancar(1);
        m_modelo.advanceTime(1);
        QVERIFY(engrenagem->isVisible() && !bolhaDeTexto->isVisible());
        m_modelo.showTextBubble(QStringLiteral("Olá"));
        QVERIFY(!engrenagem->isVisible() && bolhaDeTexto->isVisible());
        QVERIFY(!m_modelo.property("gearClickable").toBool());
        QCOMPARE(bolhaDeTexto->property("quanto").toDouble(), 1.0); // não entrou de novo
        m_modelo.advanceTime(1.5);
        QVERIFY(m_modelo.textBubbleShown());
        m_modelo.advanceTime(0.1); // 1,6 s, não os 3 s que faltavam à engrenagem
        QVERIFY(!m_modelo.gearVisible());
        // De volta à engrenagem antes de acabar: o texto sai, e ficam 4 s.
        m_modelo.showTextBubble(QStringLiteral("Olá"));
        m_modelo.showGear();
        QVERIFY(engrenagem->isVisible() && !bolhaDeTexto->isVisible());
        QCOMPARE(m_modelo.textBubble(), QString());
        m_modelo.advanceTime(3.9);
        QVERIFY(m_modelo.gearVisible());
        // O mouse na engrenagem a segura; com o texto no lugar dela, não.
        m_modelo.setProperty("pointerOnGear", true);
        m_modelo.showTextBubble(QStringLiteral("Olá"));
        m_modelo.setProperty("pointerOnGear", true);
        m_modelo.advanceTime(1.7);
        QVERIFY(!m_modelo.gearVisible());
        m_modelo.setProperty("pointerOnGear", false);
        m_modelo.setAnimations(true, 0, 125, 0);
        tira();
    }

    // Na Barra a bolha de texto cresce do alto, de cima para baixo e do meio (RenderBarBubble,
    // 110332-110334), sob a barra (GearBubbleRect, 111910-111912); sem receber o mouse.
    void naBarraABolhaDeTextoCrescDoAlto()
    {
        tira();
        IslandModel barra;
        barra.setStyle(1);
        QQuickView vista;
        loadIslandSurface(vista, &barra, QSize(800, 300));
        vista.show();
        QVERIFY(QTest::qWaitForWindowExposed(&vista));
        QQuickItem *bolhaDeTexto = vista.rootObject()->findChild<QQuickItem *>(QStringLiteral("bolhaDeTexto"));
        barra.showTextBubble(QStringLiteral("Olá"));
        QMetaObject::invokeMethod(vista.rootObject(), "avancar", Q_ARG(QVariant, 1.0));
        QVERIFY(bolhaDeTexto->isVisible());
        QCOMPARE(bolhaDeTexto->property("origem").toInt(), int(QQuickItem::Top));
        const QRectF area = vista.rootObject()->property("areaDaBarra").toRectF();
        QVERIFY2(bolhaDeTexto->y() >= area.bottom(), qPrintable(QString::number(bolhaDeTexto->y())));
        QVERIFY(qAbs(bolhaDeTexto->x() + bolhaDeTexto->width() / 2 - vista.width() / 2.0) <= 1);
        QVERIFY(!islandInputRegion(vista).contains(bolhaDeTexto->position().toPoint() + QPoint(5, 5)));
        barra.advanceTime(3);
        QVERIFY(!barra.textBubbleShown());
    }
};

ILHA_TEST_MAIN(TesteEngrenagem)
#include "teste_engrenagem.moc"
