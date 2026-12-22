// O movimento da dock (decisão 0008; .scratch/dock/issues/03; mod: 3549-3574, 6440-6456 e 6995-7110):
// a sequência de pulos, a onda de ampliação que segue o mouse, os vizinhos que abrem espaço, e o que
// os níveis de animação tiram.
#include "apoio/teste.h"
#include "molas/dock_motion.h"
#include "molas/spring.h"

#include <QSignalSpy>

class TesteMovimentoDaDock : public QObject {
    Q_OBJECT

    // Cinco ícones de 48 com 8 entre eles: os meios em 24, 80, 136, 192 e 248.
    static void monta(DockMotion &m, double ampliacao = 1.7)
    {
        m.setKeys({QStringLiteral("a"), QStringLiteral("b"), QStringLiteral("c"), QStringLiteral("d"), QStringLiteral("e")});
        m.setWidths({48, 48, 48, 48, 48});
        m.setProperty("gap", 8);
        m.setProperty("magnification", ampliacao);
        m.setProperty("range", 150);
    }
    static QList<double> numeros(const QVariantList &lista)
    {
        QList<double> n;
        for (const QVariant &v : lista)
            n << v.toDouble();
        return n;
    }
    static void assenta(DockMotion &m)
    {
        for (int i = 0; i < 200 && m.moving(); ++i)
            m.advance(1.0 / 60);
    }

private slots:
    void osPulosVemEmGruposDeTresCadaUmMaisBaixo()
    {
        bool acabou = true;
        QCOMPARE(dockBounceSequence(0, 1, &acabou), 0.0);
        QVERIFY(!acabou);
        // O meio de cada pulo: o mais alto, depois 18% menos a cada um.
        QCOMPARE(dockBounceSequence(0.21, 1, &acabou), 1.0);
        QVERIFY(qFuzzyCompare(dockBounceSequence(0.42 + 0.21, 1, &acabou), 0.82));
        QVERIFY(qFuzzyCompare(dockBounceSequence(0.84 + 0.21, 1, &acabou), 0.64));
        // A pausa depois do terceiro, e o fim do grupo.
        QCOMPARE(dockBounceSequence(1.30, 1, &acabou), 0.0);
        QVERIFY(!acabou);
        QCOMPARE(dockBounceSequence(1.52, 1, &acabou), 0.0);
        QVERIFY(acabou);
        // Com dois grupos, o segundo recomeça do mais alto.
        QVERIFY(qFuzzyCompare(dockBounceSequence(1.51 + 0.21, 2, &acabou), 1.0));
        QVERIFY(!acabou);
    }

    void aOndaEUmSinoQueAcabaNoAlcance()
    {
        QCOMPARE(dockMagnificationBell(0), 1.0);
        QVERIFY(qFuzzyCompare(dockMagnificationBell(0.5), 0.5));
        QVERIFY(qFuzzyCompare(dockMagnificationBell(-0.5), 0.5));
        QCOMPARE(dockMagnificationBell(1), 0.0);
        QCOMPARE(dockMagnificationBell(3), 0.0);
    }

    void emRepousoCadaIconeFicaNoSeuLugar()
    {
        DockMotion m;
        monta(m);
        QCOMPARE(m.restWidth(), 5 * 48.0 + 4 * 8);
        QCOMPARE(numeros(m.scales()), QList<double>({1, 1, 1, 1, 1}));
        QCOMPARE(numeros(m.centers()), QList<double>({24, 80, 136, 192, 248}));
        QCOMPARE(m.grow(), 0.0);
        QVERIFY(!m.moving());
    }

    void sobOMouseOIconeCresceEOsVizinhosAbremEspaco()
    {
        DockMotion m;
        monta(m);
        QSignalSpy movendo(&m, &DockMotion::movingChanged);
        m.setProperty("mouseX", 136.0); // o meio do terceiro
        m.setProperty("hovering", true);
        QVERIFY(m.moving());
        QCOMPARE(movendo.size(), 1);
        m.advance(1.0 / 60);
        const double umQuadro = numeros(m.scales()).at(2);
        QVERIFY2(umQuadro > 1.1 && umQuadro < 1.3, qPrintable(QString::number(umQuadro))); // segue aos poucos
        assenta(m);
        QVERIFY(!m.moving());
        const QList<double> e = numeros(m.scales());
        QCOMPARE(e.at(2), 1.7);
        // A 56 px do mouse, com 150 de alcance: o sino dá 0,69 do máximo.
        QVERIFY(qFuzzyCompare(e.at(1), 1 + 0.7 * dockMagnificationBell(56.0 / 150)));
        QCOMPARE(e.at(1), e.at(3));
        QCOMPARE(e.at(0), e.at(4));
        QVERIFY(e.at(0) > 1 && e.at(0) < e.at(1));
        // A fileira alarga igual para os dois lados: o do meio fica onde estava, os outros se afastam.
        const QList<double> c = numeros(m.centers());
        QVERIFY(qFuzzyCompare(c.at(2), 136.0));
        QVERIFY(qFuzzyCompare(136 - c.at(1), c.at(3) - 136));
        QVERIFY(136 - c.at(1) > 56);
        double soma = 0;
        for (double escala : e)
            soma += 48 * (escala - 1);
        QVERIFY(qFuzzyCompare(m.grow(), soma));
        // Vizinhos não se cobrem: a distância entre os meios é a metade de cada um mais o espaço.
        QVERIFY(qFuzzyCompare(c.at(3) - c.at(2), 48 * e.at(2) / 2 + 8 + 48 * e.at(3) / 2));

        // O mouse sai: tudo volta.
        m.setProperty("hovering", false);
        QVERIFY(m.moving());
        assenta(m);
        QCOMPARE(numeros(m.scales()), QList<double>({1, 1, 1, 1, 1}));
        QCOMPARE(numeros(m.centers()), QList<double>({24, 80, 136, 192, 248}));
    }

    void em100PorCentoNadaCresce()
    {
        DockMotion m;
        monta(m, 1.0);
        m.setProperty("mouseX", 136.0);
        m.setProperty("hovering", true);
        QVERIFY(!m.moving());
        m.advance(0.1);
        QCOMPARE(numeros(m.scales()), QList<double>({1, 1, 1, 1, 1}));
    }

    void aLinhaSeparadoraNaoCresce()
    {
        DockMotion m;
        m.setKeys({QStringLiteral("a"), QString(), QStringLiteral("b")});
        m.setWidths({48, 8, 48});
        m.setProperty("gap", 8);
        m.setProperty("magnification", 1.7);
        m.setProperty("mouseX", 68.0); // em cima da linha
        m.setProperty("hovering", true);
        assenta(m);
        const QList<double> e = numeros(m.scales());
        QCOMPARE(e.at(1), 1.0);
        QVERIFY(e.at(0) > 1.5 && e.at(2) > 1.5);
    }

    void semAnimacoesAAmpliacaoSaltaENadaPula()
    {
        DockMotion m;
        monta(m);
        m.setProperty("level", int(molas::None));
        m.setProperty("mouseX", 136.0);
        m.setProperty("hovering", true);
        m.advance(1.0 / 60);
        QCOMPARE(numeros(m.scales()).at(2), 1.7);
        QVERIFY(!m.moving());
        m.bounce(QStringLiteral("a"), 1);
        QVERIFY(!m.moving());
    }

    void oPuloSobeEDesceEAcabaSozinho()
    {
        DockMotion m;
        monta(m);
        m.bounce(QStringLiteral("b"), 1);
        QVERIFY(m.moving());
        m.advance(0.21);
        QCOMPARE(numeros(m.lifts()), QList<double>({0, 1, 0, 0, 0}));
        m.advance(0.21);
        QVERIFY(numeros(m.lifts()).at(1) < 0.01);
        m.advance(1.2);
        QCOMPARE(numeros(m.lifts()).at(1), 0.0);
        QVERIFY(!m.moving());
        // Um app que não está na dock não pula.
        m.bounce(QStringLiteral("nenhum"), 1);
        QVERIFY(!m.moving());
    }

    void noNivelParcialNaoHaPulo()
    {
        DockMotion m;
        monta(m);
        m.setProperty("level", int(molas::Partial));
        m.bounce(QStringLiteral("b"), 1);
        QVERIFY(!m.moving());
        // Um pulo em curso para quando o nível muda.
        m.setProperty("level", int(molas::All));
        m.bounce(QStringLiteral("b"), 1);
        m.advance(0.1);
        m.setProperty("level", int(molas::Partial));
        m.advance(0.1);
        QCOMPARE(numeros(m.lifts()).at(1), 0.0);
        QVERIFY(!m.moving());
    }

    void oAppQuePulavaAEsperaTerminaOGrupoEmCursoQuandoAbre()
    {
        DockMotion m;
        monta(m);
        m.bounce(QStringLiteral("b"), molas::kDockLaunchWaitGroups);
        m.advance(2.0); // no segundo grupo
        m.settle(QStringLiteral("b"));
        m.advance(0.5);
        QVERIFY(m.moving());
        m.advance(0.6); // o segundo grupo acabou aos 3,02 s
        QVERIFY(!m.moving());
        // Sem o aviso, ele para sozinho ao fim dos grupos da espera.
        m.bounce(QStringLiteral("b"), molas::kDockLaunchWaitGroups);
        m.advance(molas::kDockLaunchWaitGroups * molas::kDockBounceGroupSeconds + 0.1);
        QVERIFY(!m.moving());
    }

    void oIconeQueEspiaSobePulaUmGrupoEDesce()
    {
        DockMotion m;
        monta(m);
        m.peek(QStringLiteral("b"));
        QVERIFY(m.moving());
        m.advance(0.14);
        const double subindo = numeros(m.peeks()).at(1);
        QVERIFY2(subindo > 0.3 && subindo < 0.7, qPrintable(QString::number(subindo)));
        QCOMPARE(numeros(m.lifts()).at(1), 0.0);
        m.advance(0.14 + 0.21); // já fora, no meio do primeiro pulo
        QCOMPARE(numeros(m.peeks()), QList<double>({0, 1, 0, 0, 0}));
        QVERIFY(numeros(m.lifts()).at(1) > 0.95);
        m.advance(1.3 + 0.12); // os pulos acabaram: descendo
        const double descendo = numeros(m.peeks()).at(1);
        QVERIFY2(descendo > 0.2 && descendo < 0.8, qPrintable(QString::number(descendo)));
        m.advance(0.3);
        QCOMPARE(numeros(m.peeks()).at(1), 0.0);
        QVERIFY(!m.moving());
        // No nível "parcial" ele espia sem pular.
        m.setProperty("level", int(molas::Partial));
        m.peek(QStringLiteral("b"));
        m.advance(0.3);
        m.advance(0.2);
        QCOMPARE(numeros(m.peeks()).at(1), 1.0);
        QCOMPARE(numeros(m.lifts()).at(1), 0.0);
    }

    void oQueFicaNaDockSegueDeOndeEstavaEOQueSaiEsquece()
    {
        DockMotion m;
        monta(m);
        m.bounce(QStringLiteral("b"), 1);
        m.advance(0.21);
        m.setKeys({QStringLiteral("x"), QStringLiteral("b")});
        m.setWidths({48, 48});
        QCOMPARE(numeros(m.lifts()), QList<double>({0, 1}));
        m.setKeys({QStringLiteral("x")});
        m.setWidths({48});
        m.setKeys({QStringLiteral("x"), QStringLiteral("b")});
        m.setWidths({48, 48});
        QCOMPARE(numeros(m.lifts()), QList<double>({0, 0}));
    }
};

ILHA_TEST_MAIN(TesteMovimentoDaDock)
#include "teste_movimento_da_dock.moc"
