// Desenha a pílula virando linha fora da tela e mede a imagem contra a linha
// "Linha" da tabela "Valores visuais" da especificação. O mouse é simulado.
#include "apoio/teste.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QImage>
#include <QQuickItem>
#include <QQuickView>

// Uma ilha desenhada, com as molas avançadas à mão (sem esperar o relógio de quadros).
struct Ilha {
    IslandModel modelo;
    QQuickView view;

    Ilha()
    {
        modelo.setNow(QTime(14, 5));
        loadIslandSurface(view, &modelo);
        view.show();
        (void)QTest::qWaitForWindowExposed(&view);
        QTest::mouseMove(&view, fora());
    }

    void avancar(double segundos)
    {
        QMetaObject::invokeMethod(view.rootObject(), "avancar", Q_ARG(QVariant, segundos));
    }
    void assentar() { avancar(5); }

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

    QRect area(const char *nome) { return view.rootObject()->property(nome).toRectF().toRect(); }
    QQuickItem *item(const char *nome)
    {
        return view.rootObject()->findChild<QQuickItem *>(QLatin1String(nome));
    }
    QPoint centro(const char *nome)
    {
        QQuickItem *i = item(nome);
        return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint();
    }
    QPoint naLinha() { return QPoint(view.width() / 2, 2); }
    QPoint fora() { return QPoint(1, view.height() - 1); }
};

class TesteLinhaImagem : public QObject {
    Q_OBJECT
private slots:
    void aSetaOcupaUmaVagaDe26NoFimDaPilulaA6DaHoraEA12DaPonta()
    {
        Ilha ilha;
        QQuickItem *hora = ilha.item("hora");
        QQuickItem *seta = ilha.item("seta");
        QVERIFY(hora && seta);
        const QRect pilula = ilha.area("areaDaPilula");
        const qreal fimDaHora = hora->mapToScene(QPointF(hora->width(), 0)).x();
        const qreal inicioDaSeta = seta->mapToScene(QPointF(0, 0)).x();
        QCOMPARE(seta->width(), 26.0);
        QCOMPARE(qRound(inicioDaSeta - fimDaHora), 6);
        QCOMPARE(qRound(pilula.right() + 1 - (inicioDaSeta + 26)), 12);
        // A seta tem tinta branca, no meio da vaga.
        const QImage image = ilha.imagem();
        int primeira = -1, ultima = -1;
        for (int x = int(inicioDaSeta); x < int(inicioDaSeta) + 26; ++x)
            for (int y = 6; y < 36; ++y)
                if (qRed(image.pixel(x, y)) > 128) {
                    if (primeira < 0)
                        primeira = x;
                    ultima = x;
                }
        QVERIFY(primeira >= 0);
        // Ícone de 15 em vaga de 26: no máximo de 5 a 21 dentro da vaga.
        QVERIFY2(primeira - inicioDaSeta >= 5 && ultima - inicioDaSeta <= 21,
                 qPrintable(QStringLiteral("%1 a %2").arg(primeira - inicioDaSeta).arg(ultima - inicioDaSeta)));
    }

    void aLinhaMede72Por5JuntoABordaDaTela()
    {
        Ilha ilha;
        ilha.modelo.clickArrow();
        ilha.assentar();
        const QRect linha = ilha.pintado();
        QCOMPARE(linha.size(), QSize(72, 5));
        QCOMPARE(linha.top(), 0);
        // No meio (a meio pixel, quando a pílula tem largura ímpar).
        QVERIFY(qAbs(linha.left() + linha.right() + 1 - ilha.view.width()) <= 1);
        // Cinza (0,55) a 74%, sem a hora nem a seta.
        const QImage image = ilha.imagem();
        const QRgb meio = image.pixel(ilha.view.width() / 2, 2);
        QVERIFY2(qAbs(qAlpha(meio) - 189) <= 2, qPrintable(QString::number(qAlpha(meio))));
        QVERIFY2(qAbs(qRed(meio) - 140) <= 3, qPrintable(QString::number(qRed(meio))));
        for (int x = linha.left(); x <= linha.right(); ++x)
            QVERIFY(qRed(image.pixel(x, 2)) < 160);
    }

    void sobOMouseALinhaCrescePara96DeLarguraE3AMaisDeAltura()
    {
        Ilha ilha;
        ilha.modelo.clickArrow();
        ilha.assentar();
        QTest::mouseMove(&ilha.view, ilha.naLinha());
        QVERIFY(ilha.modelo.lineGrown());
        QVERIFY(ilha.modelo.minimized());
        ilha.assentar();
        const QRect linha = ilha.pintado();
        QCOMPARE(linha.size(), QSize(96, 8));
        QCOMPARE(linha.top(), 0);
        QTest::mouseMove(&ilha.view, ilha.fora());
        QVERIFY(!ilha.modelo.lineGrown());
        ilha.assentar();
        QCOMPARE(ilha.pintado().size(), QSize(72, 5));
    }

    void oCliqueNaSetaMinimizaEOCliqueNaLinhaAbreDeNovo()
    {
        Ilha ilha;
        const QRect pilula = ilha.area("areaDaPilula");
        QTest::mouseClick(&ilha.view, Qt::LeftButton, {}, ilha.centro("seta"));
        QVERIFY(ilha.modelo.minimized());
        ilha.assentar();
        QCOMPARE(ilha.pintado().size(), QSize(72, 5));
        QTest::mouseClick(&ilha.view, Qt::LeftButton, {}, ilha.naLinha());
        QVERIFY(!ilha.modelo.minimized());
        ilha.assentar();
        QCOMPARE(ilha.pintado(), pilula);
    }

    void comAOpcaoDeEsconderOMouseNaLinhaAbreAIlhaEAoSairElaVoltaAEsconder()
    {
        Ilha ilha;
        ilha.modelo.setAutoHide(true);
        ilha.modelo.advanceTime(0.8);
        QVERIFY(ilha.modelo.minimized());
        ilha.assentar();
        QTest::mouseMove(&ilha.view, ilha.naLinha());
        QVERIFY(!ilha.modelo.minimized());
        ilha.assentar();
        // Da linha para dentro da pílula: continua aberta.
        QTest::mouseMove(&ilha.view, ilha.centro("hora"));
        ilha.modelo.advanceTime(5);
        QVERIFY(!ilha.modelo.minimized());
        QTest::mouseMove(&ilha.view, ilha.fora());
        ilha.modelo.advanceTime(0.8);
        QVERIFY(ilha.modelo.minimized());
    }

    void aSetaQueMantemAbertaNaoMinimizaEMudaDeDesenho()
    {
        Ilha ilha;
        const QImage minimizar = ilha.imagem();
        ilha.modelo.setAutoHide(true);
        ilha.modelo.setArrowKeepsOpen(true);
        const QImage manter = ilha.imagem();
        QVERIFY(manter != minimizar);
        QTest::mouseClick(&ilha.view, Qt::LeftButton, {}, ilha.centro("seta"));
        QVERIFY(!ilha.modelo.minimized());
        QVERIFY(ilha.modelo.keptOpen());
        const QImage mantida = ilha.imagem();
        QVERIFY(mantida != manter);
        QVERIFY(mantida != minimizar);
    }

    void aRegiaoDeEntradaEAPilulaAbertaOuAFaixaDaLinha()
    {
        Ilha ilha;
        const int meio = ilha.view.width() / 2;
        QRect pilula = ilha.area("areaDaPilula");
        QCOMPARE(pilula.top(), 6);
        QCOMPARE(pilula.height(), 30);
        QCOMPARE(pilula.left() + pilula.right() + 1, ilha.view.width());
        QVERIFY(ilha.area("areaDaLinha").isEmpty());

        ilha.modelo.clickArrow();
        QVERIFY(ilha.area("areaDaPilula").isEmpty());
        // A faixa que traz a ilha de volta: 120 de largura, da altura da linha sob o mouse.
        QCOMPARE(ilha.area("areaDaLinha"), QRect(meio - 60, 0, 120, 8));
        // O aplicativo refaz a máscara por estes sinais, ligados pelo nome.
        const QMetaObject *meta = ilha.view.rootObject()->metaObject();
        QVERIFY(meta->indexOfSignal("areaDaPilulaChanged()") >= 0);
        QVERIFY(meta->indexOfSignal("areaDaLinhaChanged()") >= 0);
    }

    void aFaixaSoFicaNaRegiaoDeEntradaEnquantoOMouseQueAbriuAIlhaNaoSaiDela()
    {
        Ilha ilha;
        const int meio = ilha.view.width() / 2;
        // Aberta, o mouse sobe do alto da pílula para a folga de 6 px: os cliques ali
        // continuam indo para a janela de baixo.
        QTest::mouseMove(&ilha.view, QPoint(meio, 7));
        QTest::mouseMove(&ilha.view, QPoint(meio, 3));
        QVERIFY(ilha.area("areaDaLinha").isEmpty());
        QTest::mouseMove(&ilha.view, ilha.fora());

        // Aberta pela linha, a faixa segue valendo com o mouse parado nela, e sai quando ele sai.
        ilha.modelo.clickArrow();
        QTest::mouseClick(&ilha.view, Qt::LeftButton, {}, ilha.naLinha());
        QVERIFY(!ilha.modelo.minimized());
        QVERIFY(!ilha.area("areaDaLinha").isEmpty());
        QTest::mouseMove(&ilha.view, ilha.centro("hora"));
        QVERIFY(ilha.area("areaDaLinha").isEmpty());
        QTest::mouseMove(&ilha.view, QPoint(meio, 3));
        QVERIFY(ilha.area("areaDaLinha").isEmpty());
    }

    void minimizadaPelaSetaComAOpcaoDeEsconderVoltaComOMouseEEscondeDeNovo()
    {
        Ilha ilha;
        ilha.modelo.setAutoHide(true);
        QTest::mouseMove(&ilha.view, ilha.centro("seta"));
        QTest::mouseClick(&ilha.view, Qt::LeftButton, {}, ilha.centro("seta"));
        QVERIFY(ilha.modelo.minimized());
        ilha.assentar();
        QTest::mouseMove(&ilha.view, ilha.naLinha());
        QVERIFY(!ilha.modelo.minimized());
        ilha.assentar();
        QTest::mouseMove(&ilha.view, ilha.fora());
        ilha.modelo.advanceTime(0.8);
        QVERIFY(ilha.modelo.minimized());
    }

    void aoAbrirAPilulaPassaUmPoucoDoTamanhoEVoltaSemSairDaSuperficie()
    {
        Ilha ilha;
        const QRect pilula = ilha.area("areaDaPilula");
        ilha.modelo.clickArrow();
        ilha.assentar();
        ilha.modelo.clickLine();
        QRect maior;
        for (int quadro = 0; quadro < 60; ++quadro) {
            ilha.avancar(1.0 / 60);
            maior |= ilha.pintado();
        }
        QVERIFY2(maior.width() > pilula.width() && maior.bottom() > pilula.bottom(),
                 qPrintable(QStringLiteral("%1x%2").arg(maior.width()).arg(maior.height())));
        QVERIFY(maior.left() > 0 && maior.right() < ilha.view.width() - 1);
        QVERIFY(maior.bottom() < ilha.view.height() - 1);
        ilha.assentar();
        QCOMPARE(ilha.pintado(), pilula);
    }

    // --- Esconder por janela (tarefa 11) ---

    void aFaixaQueTrazAIlhaDeVoltaTemALarguraDaOpcao()
    {
        Ilha ilha;
        ilha.modelo.clickArrow();
        ilha.assentar();
        QCOMPARE(ilha.area("areaDaLinha").width(), 120);
        ilha.modelo.setActivationWidth(300);
        QCOMPARE(ilha.area("areaDaLinha").width(), 300);
        QTRY_VERIFY(ilha.view.width() >= 300); // a superfície cresce para caber a faixa
    }

    void aLinhaTemAOpacidadeDaOpcao()
    {
        Ilha ilha;
        ilha.modelo.setLineOpacity(50);
        ilha.modelo.clickArrow();
        ilha.assentar();
        // 74% do cinza da linha, pela metade.
        QTRY_VERIFY2(qAbs(qAlpha(ilha.imagem().pixel(ilha.view.width() / 2, 2)) - 94) <= 3,
                     qPrintable(QString::number(qAlpha(ilha.imagem().pixel(ilha.view.width() / 2, 2)))));
        // Aberta, a pílula volta inteira.
        ilha.modelo.clickLine();
        ilha.assentar();
        QTRY_COMPARE(qAlpha(ilha.imagem().pixel(ilha.view.width() / 2, 8)), 255);
    }

    void aLinhaApagadaSomeEVoltaComOMouse()
    {
        Ilha ilha;
        ilha.modelo.setLineFade(1);
        ilha.modelo.setLineOpensOnClick(true);
        ilha.modelo.clickArrow();
        ilha.assentar();
        ilha.modelo.advanceTime(30);
        QVERIFY(ilha.modelo.lineFaded());
        QTRY_VERIFY_WITH_TIMEOUT(ilha.pintado().isEmpty(), 5000);
        // A faixa continua recebendo o mouse.
        QCOMPARE(ilha.area("areaDaLinha").width(), 120);
        QTest::mouseMove(&ilha.view, ilha.naLinha());
        ilha.assentar();
        QTRY_VERIFY(!ilha.pintado().isEmpty());
    }

    void afastadaAIlhaSomeENaoRecebeOMouse()
    {
        Ilha ilha;
        ilha.modelo.setFullscreen(true);
        QVERIFY(islandInputRegion(ilha.view).isEmpty());
        QTRY_VERIFY(ilha.pintado().isEmpty());
        ilha.modelo.setFullscreen(false);
        QVERIFY(!islandInputRegion(ilha.view).isEmpty());
        QTRY_COMPARE(qAlpha(ilha.imagem().pixel(ilha.view.width() / 2, 8)), 255);
    }

    // --- Animações (tarefa 08) ---

    void semAnimacoesAPilulaAbreInteiraNoPrimeiroQuadro()
    {
        Ilha ilha;
        const QRect pilula = ilha.area("areaDaPilula");
        ilha.modelo.clickArrow();
        ilha.assentar();
        ilha.modelo.setAnimations(true, 2, 125, 0);
        ilha.modelo.clickLine();
        ilha.avancar(1.0 / 60);
        QCOMPARE(ilha.pintado(), pilula);
        ilha.modelo.clickArrow();
        ilha.avancar(1.0 / 60);
        QCOMPARE(ilha.pintado().size(), QSize(72, 5));
    }

    void nasAnimacoesParciaisAPilulaAbreSemPassarDoTamanho()
    {
        Ilha ilha;
        const QRect pilula = ilha.area("areaDaPilula");
        ilha.modelo.clickArrow();
        ilha.assentar();
        ilha.modelo.setAnimations(true, 1, 125, 0);
        ilha.modelo.clickLine();
        QRect maior;
        for (int quadro = 0; quadro < 60; ++quadro) {
            ilha.avancar(1.0 / 60);
            maior |= ilha.pintado();
        }
        // (No alto ela vem da borda da tela, onde estava a linha.)
        QCOMPARE(maior.width(), pilula.width());
        QCOMPARE(maior.bottom(), pilula.bottom());
    }

    // A 200%, meio passo anda o mesmo que um passo inteiro a 100%.
    void aVelocidadeMultiplicaOPassoDeTempo()
    {
        auto aberta = [](int velocidade, double segundos) {
            Ilha ilha;
            ilha.modelo.clickArrow();
            ilha.assentar();
            ilha.modelo.setAnimations(true, 0, velocidade, 0);
            ilha.modelo.clickLine();
            ilha.avancar(segundos);
            return ilha.pintado();
        };
        const QRect dobro = aberta(200, 0.05);
        QCOMPARE(dobro, aberta(100, 0.1));
        QVERIFY(dobro != aberta(100, 0.05));
    }

    // O relógio de quadros de verdade, sem avançar à mão, com o limite de 30 por segundo.
    void comLimiteDeQuadrosOProprioRelogioAbreAPilula()
    {
        Ilha ilha;
        const QRect pilula = ilha.area("areaDaPilula");
        ilha.modelo.clickArrow();
        ilha.assentar();
        ilha.modelo.setAnimations(true, 0, 125, 3);
        ilha.modelo.clickLine();
        QTRY_COMPARE(ilha.pintado(), pilula);
    }

    void semAnimacoesALinhaApagaNaHora()
    {
        Ilha ilha;
        ilha.modelo.setAnimations(false, 0, 125, 0);
        ilha.modelo.setLineFade(1);
        ilha.modelo.clickArrow();
        ilha.assentar();
        ilha.modelo.advanceTime(30);
        QVERIFY(ilha.modelo.lineFaded());
        QCOMPARE(ilha.view.rootObject()->property("opacidadeDaLinha").toReal(), 0.0);
    }

    void semAnimacoesAfastadaSomeNaHora()
    {
        Ilha ilha;
        ilha.modelo.setAnimations(true, 2, 125, 0);
        ilha.modelo.setFullscreen(true);
        QCOMPARE(ilha.view.rootObject()->property("opacity").toReal(), 0.0);
    }
};

ILHA_TEST_MAIN(TesteLinhaImagem)
#include "teste_linha_imagem.moc"
