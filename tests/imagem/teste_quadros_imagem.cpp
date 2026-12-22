// Quantos quadros a ilha prepara numa animação com o limite de quadros (tarefa 35). Roda no laço
// de desenho com fio próprio, o do Plasma: nele, enquanto há uma animação rodando, a janela
// prepara um quadro a cada quadro da tela, mesmo que nada mude.
#include "apoio/teste.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QElapsedTimer>
#include <QImage>
#include <QQuickItem>
#include <QQuickView>

#include <cmath>

class TesteQuadrosImagem : public QObject {
    Q_OBJECT

    struct Medida {
        int quadros = 0;
        double segundos = 0; // do clique ao último quadro
    };

    // Abre a pílula a partir da linha, ou a minimiza, e conta os quadros que a janela prepara.
    static Medida medir(int limite, bool abrir)
    {
        IslandModel modelo;
        modelo.setNow(QTime(14, 5));
        QQuickView view;
        loadIslandSurface(view, &modelo);
        view.show();
        (void)QTest::qWaitForWindowExposed(&view);
        QMetaObject::invokeMethod(view.rootObject(), "avancar", Q_ARG(QVariant, 5.0));
        if (abrir) {
            modelo.clickArrow();
            QMetaObject::invokeMethod(view.rootObject(), "avancar", Q_ARG(QVariant, 5.0));
        }
        modelo.setAnimations(true, 0, 125, limite);
        QTest::qWait(300);

        Medida medida;
        QElapsedTimer relogio;
        const auto contar = QObject::connect(&view, &QQuickWindow::afterAnimating, [&] {
            ++medida.quadros;
            medida.segundos = relogio.nsecsElapsed() / 1e9;
        });
        relogio.start();
        abrir ? modelo.clickLine() : modelo.clickArrow();
        QTest::qWait(2000);
        QObject::disconnect(contar);

        // Chegou ao fim: aberta, o meio da pílula pintado; minimizada, só a linha no alto.
        const QRect pilula = view.rootObject()->property("areaDaPilula").toRectF().toRect();
        const QImage imagem = view.grabWindow().convertToFormat(QImage::Format_ARGB32);
        if ((qAlpha(imagem.pixel(pilula.center())) == 255) != abrir)
            medida.quadros = -1;
        return medida;
    }

private slots:
    void initTestCase() { qputenv("QSG_RENDER_LOOP", "threaded"); }

    void a30QuadrosPorSegundoAbrirEMinimizarPreparamNoMaximo30PorSegundoNoMesmoTempo_data()
    {
        QTest::addColumn<bool>("abrir");
        QTest::newRow("abrir") << true;
        QTest::newRow("minimizar") << false;
    }
    void a30QuadrosPorSegundoAbrirEMinimizarPreparamNoMaximo30PorSegundoNoMesmoTempo()
    {
        QFETCH(bool, abrir);
        const Medida livre = medir(0, abrir);
        const Medida a30 = medir(3, abrir);
        const QByteArray medido = QStringLiteral("ritmo da tela: %1 quadros em %2 s; 30 por segundo: %3 em %4 s")
                                      .arg(livre.quadros).arg(livre.segundos).arg(a30.quadros).arg(a30.segundos)
                                      .toUtf8();
        QVERIFY2(livre.quadros > 0 && a30.quadros > 0, medido);
        QVERIFY2(a30.segundos > 0.2, medido);
        QVERIFY2(a30.quadros <= a30.segundos * 30 + 2, medido);
        QVERIFY2(std::fabs(a30.segundos - livre.segundos) < 0.15, medido);
    }
};

ILHA_TEST_MAIN(TesteQuadrosImagem)
#include "teste_quadros_imagem.moc"
