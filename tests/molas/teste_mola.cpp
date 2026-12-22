// A mola testada por valores. Os números esperados vêm da solução exata do
// oscilador amortecido (ω = 8 ÷ segundos), não de rodar a fórmula de novo.
#include "apoio/teste.h"
#include "molas/spring.h"

#include <cmath>

class TesteMola : public QObject {
    Q_OBJECT

    static constexpr double kQuadro = 1.0 / 60;

private slots:
    void abrirUltrapassaOAlvoEm3vir8PorCentoAos0vir24Segundos()
    {
        // ζ = 0,72 e 0,42 s: pico de 1 + e^(−πζ/√(1−ζ²)) = 1,0384 em π/(ω√(1−ζ²)) = 0,2377 s.
        double valor = 0, velocidade = 0, pico = 0, quando = 0;
        for (int quadro = 1; quadro <= 60; ++quadro) {
            springTowards(valor, velocidade, 1, molas::kOpenSeconds, kQuadro, molas::kBounceDamping);
            if (valor > pico) {
                pico = valor;
                quando = quadro * kQuadro;
            }
        }
        QVERIFY2(std::fabs(pico - 1.0384) < 0.004, qPrintable(QString::number(pico, 'f', 5)));
        QVERIFY2(std::fabs(quando - 0.2377) < 0.02, qPrintable(QString::number(quando, 'f', 4)));
    }

    void fecharChegaA99vir7PorCentoNoTempoDadoSemUltrapassar()
    {
        // ζ = 1 e 0,26 s: valor(t) = 1 − (1 + ωt)·e^(−ωt); em t = 0,26 s, ωt = 8 e o valor é 0,99698.
        double valor = 0, velocidade = 0, maior = 0;
        for (int passo = 0; passo < 26; ++passo) {
            springTowards(valor, velocidade, 1, molas::kCloseSeconds, 0.01);
            maior = std::max(maior, valor);
        }
        QVERIFY2(std::fabs(valor - 0.99698) < 0.002, qPrintable(QString::number(valor, 'f', 5)));
        for (int passo = 0; passo < 100; ++passo) {
            springTowards(valor, velocidade, 1, molas::kCloseSeconds, 0.01);
            maior = std::max(maior, valor);
        }
        QVERIFY2(maior <= 1.0, qPrintable(QString::number(maior, 'f', 6)));
    }

    void assentaExatamenteNoAlvoEAvisaQueParou()
    {
        double valor = 5, velocidade = 0;
        // Em t = segundos ainda falta 0,3% do caminho: continua em movimento.
        QVERIFY(springTowards(valor, velocidade, 9, 0.26, 0.26));
        QVERIFY(valor != 9.0);
        // Assenta pouco depois. Quem decide é a velocidade, 4·ω²·t·e^(−ωt) < 0,01, em t ≈ 0,39 s
        // (a distância, 4 × (1 + ωt)·e^(−ωt) < 0,001, já vale em t ≈ 0,35 s).
        bool movendo = true;
        double tempo = 0.26;
        while (movendo && tempo < 1) {
            movendo = springTowards(valor, velocidade, 9, 0.26, kQuadro);
            tempo += kQuadro;
        }
        QVERIFY(!movendo);
        QCOMPARE(valor, 9.0);
        QCOMPARE(velocidade, 0.0);
        QVERIFY2(tempo > 0.38 && tempo < 0.44, qPrintable(QString::number(tempo, 'f', 3)));
    }

    void oResultadoNaoDependeDoTamanhoDoQuadro()
    {
        double a = 0, va = 0, b = 0, vb = 0;
        springTowards(a, va, 1, 0.42, 0.2, 0.72);
        for (int quadro = 0; quadro < 24; ++quadro)
            springTowards(b, vb, 1, 0.42, 0.2 / 24, 0.72);
        QVERIFY2(std::fabs(a - b) < 0.002, qPrintable(QStringLiteral("%1 x %2").arg(a).arg(b)));
    }

    // --- Níveis das animações ---

    void nasParciaisAbrirNaoQuicaEChegaComoAMolaCritica()
    {
        // Amortecimento no mínimo 1: o 0,72 de abrir vira 1. Em t = 0,42 s, ωt = 8: 0,99698.
        double valor = 0, velocidade = 0, maior = 0;
        for (int passo = 0; passo < 42; ++passo) {
            springTowards(valor, velocidade, 1, molas::kOpenSeconds, 0.01, molas::kBounceDamping,
                          molas::Partial);
            maior = std::max(maior, valor);
        }
        QVERIFY2(std::fabs(valor - 0.99698) < 0.002, qPrintable(QString::number(valor, 'f', 5)));
        QVERIFY2(maior <= 1.0, qPrintable(QString::number(maior, 'f', 6)));
    }

    void semAnimacoesSaltaParaOAlvoEAvisaUmaVez()
    {
        double valor = 5, velocidade = 3;
        QVERIFY(springTowards(valor, velocidade, 9, 0.42, 0.001, 0.72, molas::None));
        QCOMPARE(valor, 9.0);
        QCOMPARE(velocidade, 0.0);
        QVERIFY(!springTowards(valor, velocidade, 9, 0.42, 0.001, 0.72, molas::None));
    }

    void aMolaDoDesenhoSegueONivel()
    {
        Spring mola;
        mola.setProperty("level", int(molas::None));
        mola.setTarget(1);
        mola.advance(0.001);
        QCOMPARE(mola.value(), 1.0);
        QVERIFY(!mola.moving());
    }

    // --- Relógio de quadros ---

    void noRitmoDaTelaCadaQuadroAvancaOSeuTempo()
    {
        FrameClock relogio;
        QCOMPARE(relogio.tick(1.0 / 60), 1.0 / 60);
        QCOMPARE(relogio.tick(1.0 / 144), 1.0 / 144);
    }

    void umQuadroAtrasadoAvancaNoMaximo25Milesimos()
    {
        FrameClock relogio;
        QCOMPARE(relogio.tick(0.5), 0.025);
    }

    // Mod: até 1,5 quadro do limite, para 30 por segundo não andar mais devagar.
    void a30QuadrosPorSegundoUmQuadroAtrasadoAvancaAte50Milesimos()
    {
        FrameClock relogio;
        relogio.setProperty("limit", 30);
        QCOMPARE(relogio.tick(0.5), 0.05);
    }

    // A mola com hora marcada do mod (SpringOut, 8680-8688): ζ = 0,78 e ω = 5,2 ÷ ζ, de 0 a 1
    // enquanto t vai de 0 a 1. Pico de 1 + e^(−πζ/√(1−ζ²)) = 1,0199 em π/(ω√(1−ζ²)) = 0,753.
    void aMolaComHoraMarcadaPassaUmPoucoDoAlvoComoNoMod()
    {
        QCOMPARE(springOut(0), 0.0);
        QVERIFY2(std::fabs(springOut(0.25) - 0.5693) < 0.0005, qPrintable(QString::number(springOut(0.25), 'f', 5)));
        double pico = 0, quando = 0;
        for (int i = 0; i <= 1000; ++i) {
            if (springOut(i / 1000.0) > pico) {
                pico = springOut(i / 1000.0);
                quando = i / 1000.0;
            }
        }
        QVERIFY2(std::fabs(pico - 1.0199) < 0.0005, qPrintable(QString::number(pico, 'f', 5)));
        QVERIFY2(std::fabs(quando - 0.753) < 0.002, qPrintable(QString::number(quando, 'f', 4)));
    }

    // Nas parciais, amortecimento 1 (a mola crítica, 1 − e^(−ωt)(1 + ωt)): não passa do alvo.
    void aMolaComHoraMarcadaCriticaNaoPassaDoAlvo()
    {
        QVERIFY2(std::fabs(springOut(0.5, 1) - 0.7326) < 0.0005, qPrintable(QString::number(springOut(0.5, 1), 'f', 5)));
        for (int i = 0; i <= 1000; ++i)
            QVERIFY(springOut(i / 1000.0, 1) <= 1);
    }

    // Mod: EaseInOutCubic, 8690-8693.
    void aCurvaDeEsmaecerComecaEAcabaDevagar()
    {
        QCOMPARE(easeInOutCubic(0), 0.0);
        QCOMPARE(easeInOutCubic(0.25), 0.0625);
        QCOMPARE(easeInOutCubic(0.5), 0.5);
        QCOMPARE(easeInOutCubic(0.75), 0.9375);
        QCOMPARE(easeInOutCubic(1), 1.0);
    }
};

ILHA_TEST_MAIN(TesteMola)
#include "teste_mola.moc"
