// A aparência diante das opções e das fontes do sistema: chave de armazenamento,
// modelo, e o que a cena passa ao desenho. Valores esperados: tabela "Valores
// visuais" da especificação e o código do mod (linhas citadas em look_model.cpp).
#include <cmath>
#include "aplicativo/look_sources_binding.h"
#include "aplicativo/options_binding.h"
#include "apoio/fake_look_sources.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "modelo/island_model.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

static QColor rgb(double r, double g, double b) { return QColor::fromRgbF(r, g, b); }

// Mesma cor a menos do arredondamento de 8 bits.
static bool perto(const QColor &a, const QColor &b)
{
    return qAbs(a.red() - b.red()) <= 1 && qAbs(a.green() - b.green()) <= 1
        && qAbs(a.blue() - b.blue()) <= 1 && qAbs(a.alpha() - b.alpha()) <= 1;
}

#define COMPARA_COR(a, b) QVERIFY2(perto(a, b), qPrintable((a).name(QColor::HexArgb) + " x " + (b).name(QColor::HexArgb)))

class TesteAparencia : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    QString m_arquivo;

    void grava(const QByteArray &conteudo)
    {
        QFile arquivo(m_arquivo);
        QVERIFY(arquivo.open(QIODevice::WriteOnly));
        arquivo.write(conteudo);
    }

private slots:
    void init()
    {
        m_arquivo = m_pasta.filePath(QStringLiteral("ilharc"));
        QFile::remove(m_arquivo);
    }

    // --- Conjuntos de cores ---

    void semArquivoAIlhaEPretaComTextoBranco()
    {
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        QCOMPARE(opcoes.value(QStringLiteral("islandTheme")), QVariant(0));
        COMPARA_COR(modelo.look()->background(), rgb(0, 0, 0));
        COMPARA_COR(modelo.look()->text(), rgb(1, 1, 1));
        COMPARA_COR(modelo.look()->icon(), rgb(1, 1, 1));
    }

    void cadaConjuntoDeCoresUsaOsValoresDaEspecificacao_data()
    {
        QTest::addColumn<int>("tema");
        QTest::addColumn<bool>("escuro");
        QTest::addColumn<QColor>("fundo");
        QTest::addColumn<QColor>("texto");
        QTest::addColumn<QColor>("icones");
        const QColor branco = rgb(1, 1, 1), preto = rgb(0, 0, 0);
        const QColor claro = rgb(0.96, 0.96, 0.97), escuroDoClaro = rgb(0.02, 0.02, 0.03);
        QTest::newRow("preto") << 0 << true << preto << branco << branco;
        QTest::newRow("grafite") << 1 << true << rgb(0.17, 0.17, 0.19) << branco << branco;
        QTest::newRow("claro") << 2 << true << claro << escuroDoClaro << escuroDoClaro;
        // Destaque #3DAEE9 × 0,55 = (33,55, 95,7, 128,15).
        QTest::newRow("destaque") << 3 << true << QColor(0x1C, 0x51, 0x6C) << branco << branco;
        // 4 é o Vidro (3224-3231): a névoa cinza de 0,19 / 0,19 / 0,21, com alfa 0,94 (conferido em teste_vidro).
        QTest::newRow("vidro") << 4 << true << QColor::fromRgbF(0.19, 0.19, 0.21, 0.94) << branco << branco;
        QTest::newRow("automatico no escuro") << 5 << true << preto << branco << branco;
        QTest::newRow("automatico no claro") << 5 << false << claro << escuroDoClaro << escuroDoClaro;
        QTest::newRow("invertido no escuro") << 6 << true << claro << escuroDoClaro << escuroDoClaro;
        QTest::newRow("invertido no claro") << 6 << false << preto << branco << branco;
        QTest::newRow("cores proprias") << 7 << true << QColor(0x1C, 0x1C, 0x1E) << branco
                                        << QColor(0x64, 0xD2, 0xFF);
        QTest::newRow("fora da faixa") << 99 << true << QColor(0x1C, 0x1C, 0x1E) << branco
                                       << QColor(0x64, 0xD2, 0xFF);
    }

    void cadaConjuntoDeCoresUsaOsValoresDaEspecificacao()
    {
        QFETCH(int, tema);
        QFETCH(bool, escuro);
        grava("islandTheme=" + QByteArray::number(tema) + "\n");
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        IslandModel modelo;
        FakeSystemColors sistema(QColor(0x3D, 0xAE, 0xE9), escuro);
        FakeWindowColor janela;
        bindLookSources(sistema, janela, modelo);
        bindOptions(opcoes, modelo);
        QFETCH(QColor, fundo);
        QFETCH(QColor, texto);
        QFETCH(QColor, icones);
        COMPARA_COR(modelo.look()->background(), fundo);
        COMPARA_COR(modelo.look()->text(), texto);
        COMPARA_COR(modelo.look()->icon(), icones);
        QVERIFY(!modelo.look()->changing()); // ao iniciar as cores já estão lá
    }

    void asCoresPropriasVemDoArquivo()
    {
        // 0xRRGGBB em decimal, como o mod grava; o que passa de 24 bits é descartado.
        grava("islandTheme=7\nislandColorBackground=" + QByteArray::number(0xFF102030) + "\n"
              "islandColorText=" + QByteArray::number(0xFFEE00) + "\n"
              "islandColorIcons=" + QByteArray::number(0x00FF80) + "\n");
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        QCOMPARE(modelo.look()->background(), QColor(0x10, 0x20, 0x30));
        QCOMPARE(modelo.look()->text(), QColor(0xFF, 0xEE, 0x00));
        QCOMPARE(modelo.look()->icon(), QColor(0x00, 0xFF, 0x80));
    }

    void asCoresPropriasDificeisDeLerSaoAvisadas()
    {
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        // Padrão: branco e azul claro sobre #1C1C1E leem bem.
        QVERIFY(!modelo.look()->customTextHardToRead());
        QVERIFY(!modelo.look()->customIconsHardToRead());
        // #606060 sobre #1C1C1E: contraste 2,7. Pouco para texto (mínimo 3), basta para ícone (2).
        opcoes.setValue(QStringLiteral("islandColorText"), 0x606060);
        opcoes.setValue(QStringLiteral("islandColorIcons"), 0x606060);
        QVERIFY(modelo.look()->customTextHardToRead());
        QVERIFY(!modelo.look()->customIconsHardToRead());
        // #333333: contraste 1,35.
        opcoes.setValue(QStringLiteral("islandColorIcons"), 0x333333);
        QVERIFY(modelo.look()->customIconsHardToRead());
    }

    // --- Cores do sistema ---

    void oDestaqueAcompanhaACorDeDestaqueDoPlasma()
    {
        grava("islandTheme=3\n");
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        IslandModel modelo;
        FakeSystemColors sistema(QColor(0x3D, 0xAE, 0xE9), true);
        FakeWindowColor janela;
        bindLookSources(sistema, janela, modelo);
        bindOptions(opcoes, modelo);
        sistema.set(QColor(200, 100, 0), true);
        QVERIFY(modelo.look()->changing());
        modelo.look()->advance(0.45);
        COMPARA_COR(modelo.look()->background(), QColor(110, 55, 0));
    }

    void semCorDeDestaqueOFundoFicaPreto()
    {
        grava("islandTheme=3\n");
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        COMPARA_COR(modelo.look()->background(), rgb(0, 0, 0));
    }

    void oAutomaticoAcompanhaOModoClaroOuEscuro()
    {
        grava("islandTheme=5\n");
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        IslandModel modelo;
        FakeSystemColors sistema(QColor(0x3D, 0xAE, 0xE9), true);
        FakeWindowColor janela;
        bindLookSources(sistema, janela, modelo);
        bindOptions(opcoes, modelo);
        COMPARA_COR(modelo.look()->background(), rgb(0, 0, 0));
        sistema.set(QColor(0x3D, 0xAE, 0xE9), false);
        modelo.look()->advance(0.45);
        COMPARA_COR(modelo.look()->background(), rgb(0.96, 0.96, 0.97));
        COMPARA_COR(modelo.look()->text(), rgb(0.02, 0.02, 0.03));
    }

    // O "Vidro da Ilha" tinha uma tinta escura fixa: no tema claro a barra continuava escura.
    void oVidroDoGurimAcompanhaOClaroEOEscuro()
    {
        for (const bool seguirJanela : {false, true}) {
            LookModel look;
            LookOptions opcoes;
            opcoes.gurim = true;
            opcoes.glassStyle = 1;
            opcoes.followWindow = seguirJanela;
            look.setOptions(opcoes);
            look.setWindowColor(QColor(0x3D, 0xAE, 0xE9));
            look.setSystemColors(QColor(0x3D, 0xAE, 0xE9), true);
            look.advance(1);
            QVERIFY(look.islandTint().lightnessF() < 0.1);
            QVERIFY(look.panelTint().lightnessF() < 0.1);
            QVERIFY(look.text().lightnessF() > 0.8);
            look.setSystemColors(QColor(0x3D, 0xAE, 0xE9), false);
            look.advance(0.2); // a troca leva menos que isso
            QVERIFY(!look.changing());
            QVERIFY(look.islandTint().lightnessF() > 0.9);
            QVERIFY(look.panelTint().lightnessF() > 0.9);
            QVERIFY(look.background().lightnessF() > 0.8);
            QVERIFY(look.text().lightnessF() < 0.2);
            QVERIFY(look.icon().lightnessF() < 0.45);
            look.setSystemColors(QColor(0x3D, 0xAE, 0xE9), true);
            look.advance(0.2);
            QVERIFY(look.islandTint().lightnessF() < 0.1);
        }
    }

    static double relativa(const QColor &c)
    {
        auto parte = [](double v) { return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
        return 0.2126 * parte(c.redF()) + 0.7152 * parte(c.greenF()) + 0.0722 * parte(c.blueF());
    }
    static double contraste(const QColor &a, const QColor &b)
    {
        const double x = relativa(a), y = relativa(b);
        return (std::max(x, y) + 0.05) / (std::min(x, y) + 0.05);
    }
    static QColor sobreFundo(const QColor &cima, const QColor &baixo, double alfa)
    {
        auto m = [alfa](double a, double b) { return a * alfa + b * (1 - alfa); };
        return QColor::fromRgbF(m(cima.redF(), baixo.redF()), m(cima.greenF(), baixo.greenF()), m(cima.blueF(), baixo.blueF()));
    }

    // Gurim OS: em qualquer estilo, tema, opacidade e cor, os textos dos painéis se leem com qualquer coisa
    // atrás do vidro: 7 no texto comum, 4,5 no secundário (0,75), no destaque, nos avisos e nos botões.
    void osTextosDosPaineisSeLeemEmTodosOsEstilos()
    {
        const QColor cores[] = {QColor(0x3D, 0xAE, 0xE9), QColor(90, 70, 185), QColor(255, 230, 40), QColor(20, 20, 24),
                                QColor(250, 250, 250), QColor(128, 128, 128), QColor(200, 30, 30)};
        const QColor avisos[] = {QColor(0xFF, 0x9F, 0x0A), QColor(0xFF, 0x45, 0x3A), QColor(0x30, 0xD1, 0x58)};
        int casos = 0;
        double menor = 99, menorSecundario = 99, menorIlha = 99;
        for (int mascara = 0; mascara < 64; ++mascara)
            for (const int estilo : {0, 1})
                for (const int tema : {0, 1, 2, 3, 4, 5, 6})
                    for (const int opacidade : {30, 70, 100})
                        for (const QColor &cor : cores) {
                            LookModel look;
                            LookOptions o;
                            const bool escuro = mascara & 1;
                            o.gurim = mascara & 2;
                            o.liquidGlass = mascara & 4;
                            o.glassTranslucent = o.glassLight = mascara & 8;
                            o.followWindow = mascara & 16;
                            o.accentText = mascara & 32;
                            o.glassStyle = estilo;
                            o.theme = tema;
                            o.opacity = opacidade;
                            look.setGlassEnvironment(true, false);
                            look.setOptions(o);
                            look.setSystemColors(cor, escuro);
                            look.setWindowColor(cor);
                            look.advance(1);
                            const QColor fundo = look.panelFill(), texto = look.solidText();
                            for (const QColor &atras : {QColor(Qt::white), QColor(Qt::black), QColor(128, 128, 128)}) {
                                const QColor visto = sobreFundo(fundo, atras, fundo.alphaF());
                                const double c = contraste(texto, visto);
                                const double s = contraste(sobreFundo(texto, visto, 0.75), visto);
                                const QByteArray caso = QStringLiteral("mascara %1 estilo %2 tema %3 opacidade %4 cor %5 fundo %6 texto %7 atras %8: %9 e %10")
                                    .arg(mascara).arg(estilo).arg(tema).arg(opacidade).arg(cor.name(), fundo.name(QColor::HexArgb), texto.name(), atras.name())
                                    .arg(c).arg(s).toUtf8();
                                menor = std::min(menor, c);
                                menorSecundario = std::min(menorSecundario, s);
                                QVERIFY2(c >= 6.8, caso);
                                QVERIFY2(s >= 4.2, caso);
                                QVERIFY2(contraste(look.accentReadable(), visto) >= 4.4, caso);
                                for (const QColor &aviso : avisos)
                                    QVERIFY2(contraste(look.legible(aviso), visto) >= 4.4, caso);
                                // A pílula e a barra, que têm menos fundo.
                                const QColor ilha = o.liquidGlass ? look.islandTint() : look.background();
                                const double i = contraste(texto, sobreFundo(ilha, atras, ilha.alphaF()));
                                menorIlha = std::min(menorIlha, i);
                                QVERIFY2(i >= 4.4, caso);
                            }
                            QVERIFY(contraste(look.accentInk(), look.accentColor()) >= 4.4);
                            ++casos;
                        }
        qInfo("casos %d; menor contraste: texto %.2f, secundario %.2f, pilula %.2f", casos, menor, menorSecundario, menorIlha);
    }

    void aIlhaSegueACorDoAplicativoEmPrimeiroPlano()
    {
        grava("islandTheme=1\nislandWindowColor=1\n");
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        IslandModel modelo;
        FakeSystemColors sistema(QColor(0x3D, 0xAE, 0xE9), true);
        FakeWindowColor janela;
        bindLookSources(sistema, janela, modelo);
        bindOptions(opcoes, modelo);
        QVERIFY(modelo.look()->windowColorAvailable());
        COMPARA_COR(modelo.look()->background(), rgb(0.17, 0.17, 0.19)); // sem janela: o conjunto

        // Cor clara #FF8000: fundo × 0,55, texto branco, ícones em um tom claro dela.
        janela.set(QColor(0xFF, 0x80, 0x00));
        QVERIFY(modelo.look()->changing());
        modelo.look()->advance(0.45);
        COMPARA_COR(modelo.look()->background(), QColor(0x77, 0x3C, 0)); // Gurim OS: escurece até o branco se ler (8)
        COMPARA_COR(modelo.look()->text(), rgb(1, 1, 1));
        COMPARA_COR(modelo.look()->icon(), QColor(255, 185, 115));

        // Cor escura #101040: ícones brancos.
        janela.set(QColor(0x10, 0x10, 0x40));
        modelo.look()->advance(0.45);
        COMPARA_COR(modelo.look()->background(), QColor(9, 9, 35));
        COMPARA_COR(modelo.look()->icon(), rgb(1, 1, 1));

        // Com a opção desligada, volta o conjunto escolhido.
        opcoes.setValue(QStringLiteral("islandWindowColor"), 0);
        modelo.look()->advance(0.45);
        COMPARA_COR(modelo.look()->background(), rgb(0.17, 0.17, 0.19));
    }

    void semFonteDeJanelasSeguirOAplicativoFicaIndisponivel()
    {
        grava("islandTheme=1\nislandWindowColor=1\n");
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        IslandModel modelo;
        FakeSystemColors sistema(QColor(0x3D, 0xAE, 0xE9), true);
        NoWindowColor janela;
        bindLookSources(sistema, janela, modelo);
        bindOptions(opcoes, modelo);
        QVERIFY(!modelo.look()->windowColorAvailable());
        COMPARA_COR(modelo.look()->background(), rgb(0.17, 0.17, 0.19));
    }

    // --- A troca de cores: 0,18 s (0,45 no mod), curva cúbica de entrada e saída ---

    void aTrocaDeCoresLeva018SegundoComACurvaDoMod()
    {
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        opcoes.setValue(QStringLiteral("islandTheme"), 1); // preto → grafite (43, 43, 48)
        QVERIFY(modelo.look()->changing());
        COMPARA_COR(modelo.look()->background(), rgb(0, 0, 0));
        // Um quarto do tempo: 4 × 0,25³ = 0,0625 do caminho.
        modelo.look()->advance(0.045);
        COMPARA_COR(modelo.look()->background(), QColor(3, 3, 3));
        // Metade: metade do caminho.
        modelo.look()->advance(0.045);
        COMPARA_COR(modelo.look()->background(), QColor(22, 22, 24));
        // Três quartos: 1 − 0,5³ ÷ 2 = 0,9375.
        modelo.look()->advance(0.045);
        COMPARA_COR(modelo.look()->background(), QColor(41, 41, 45));
        QVERIFY(modelo.look()->changing());
        modelo.look()->advance(0.045);
        COMPARA_COR(modelo.look()->background(), QColor(43, 43, 48));
        QVERIFY(!modelo.look()->changing());
    }

    // A troca de cores é uma decoração (mod: AnimationSeconds(kThemeChangeSeconds, true)):
    // nas animações parciais e sem animações, as cores trocam na hora.
    void nasAnimacoesParciaisESemElasAsCoresTrocamNaHora_data()
    {
        QTest::addColumn<int>("animacoes");
        // animationsIsland = 1 + ligado + nível × 2 + velocidade × 32.
        QTest::newRow("parciais") << 1 + 1 + 1 * 2 + 125 * 32;
        QTest::newRow("nenhuma") << 1 + 1 + 2 * 2 + 125 * 32;
        QTest::newRow("desligadas") << 1 + 0 + 0 * 2 + 125 * 32;
    }

    void nasAnimacoesParciaisESemElasAsCoresTrocamNaHora()
    {
        QFETCH(int, animacoes);
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        opcoes.setValue(QStringLiteral("animationsIsland"), animacoes);
        opcoes.setValue(QStringLiteral("islandTheme"), 1); // preto → grafite (43, 43, 48)
        QVERIFY(!modelo.look()->changing());
        COMPARA_COR(modelo.look()->background(), QColor(43, 43, 48));
    }

    void outraTrocaNoMeioParteDaCorAMostra()
    {
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        opcoes.setValue(QStringLiteral("islandTheme"), 1);
        modelo.look()->advance(0.09); // (22, 22, 24)
        opcoes.setValue(QStringLiteral("islandTheme"), 2); // → claro (245, 245, 247)
        COMPARA_COR(modelo.look()->background(), QColor(22, 22, 24));
        modelo.look()->advance(0.09); // metade do caminho a partir dali
        COMPARA_COR(modelo.look()->background(), QColor(133, 133, 136));
        modelo.look()->advance(0.09);
        COMPARA_COR(modelo.look()->background(), rgb(0.96, 0.96, 0.97));
    }

    // --- Medidas ---

    void asMedidasPadraoSaoAsDaEspecificacao()
    {
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        const LookModel *a = modelo.look();
        QCOMPARE(a->pillHeight(), 30);
        QCOMPARE(a->pillPadding(), 12);
        QCOMPARE(a->cornerShare(), 1.0);
        QCOMPARE(a->topGap(), 6);
        QCOMPARE(a->itemSpacing(), 6);
        QCOMPARE(a->iconSlot(), 26);
        QCOMPARE(a->iconSize(), 15.0);
        QCOMPARE(a->textSize(), 13.0);
        QCOMPARE(a->background().alpha(), 255);
        // Borda: a cor do texto a 10%.
        COMPARA_COR(a->edge(), QColor(255, 255, 255, 26));
        // Realce sob o mouse: a cor do texto a 16%.
        COMPARA_COR(a->highlight(), QColor(255, 255, 255, 41));
    }

    void osControlesDeslizantesMudamAsMedidas()
    {
        grava("islandSize=150\nislandPillHeight=130\nislandPillEnds=50\nislandPillCorners=40\n"
              "islandIconSize=70\nislandTextSize=120\nislandOpacity=50\nislandEdge=50\n");
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        const LookModel *a = modelo.look();
        QCOMPARE(a->pillHeight(), 59);   // 30 × 1,3 × 1,5 = 58,5
        QCOMPARE(a->pillPadding(), 9);   // 12 × 1,5 × 0,5
        QCOMPARE(a->cornerShare(), 0.4);
        QCOMPARE(a->topGap(), 9);        // 6 × 1,5
        QCOMPARE(a->itemSpacing(), 9);
        QCOMPARE(a->iconSlot(), 27);     // 26 × 1,5 × 0,7 = 27,3
        QCOMPARE(a->iconSize(), 15.75);  // 15 × 1,5 × 0,7
        QCOMPARE(a->textSize(), 23.4);   // 13 × 1,5 × 1,2
        // A opacidade é só do fundo; textos e ícones ficam como estão.
        QVERIFY(a->background().alpha() >= 127 && a->background().alpha() < 160); // Gurim OS: 50% ou o mínimo para ler
        QCOMPARE(a->solidBackground().alpha(), 255);
        QCOMPARE(a->text().alpha(), 255);
        QVERIFY(qAbs(a->edge().alpha() - 13) <= 1); // 10% × 50%
    }

    void valoresForaDaFaixaFicamNoLimite_data()
    {
        QTest::addColumn<QByteArray>("arquivo");
        QTest::addColumn<QByteArray>("medida");
        QTest::addColumn<double>("esperado");
        QTest::newRow("opacidade abaixo de 30") << QByteArray("islandOpacity=5") << QByteArray("opacidade") << 0.54; // Gurim OS: o mínimo para o texto se ler
        QTest::newRow("opacidade acima de 100") << QByteArray("islandOpacity=300") << QByteArray("opacidade") << 1.0;
        QTest::newRow("tamanho abaixo de 70") << QByteArray("islandSize=10") << QByteArray("scale") << 0.7;
        QTest::newRow("tamanho acima de 150") << QByteArray("islandSize=500") << QByteArray("scale") << 1.5;
        QTest::newRow("icones abaixo de 70") << QByteArray("islandIconSize=1") << QByteArray("iconSize") << 10.5;
        QTest::newRow("icones acima de 150") << QByteArray("islandIconSize=900") << QByteArray("iconSize") << 22.5;
        QTest::newRow("textos abaixo de 70") << QByteArray("islandTextSize=0") << QByteArray("textSize") << 9.1;
        QTest::newRow("textos acima de 150") << QByteArray("islandTextSize=151") << QByteArray("textSize") << 19.5;
        QTest::newRow("altura abaixo de 70") << QByteArray("islandPillHeight=10") << QByteArray("pillHeight") << 21.0;
        QTest::newRow("altura acima de 130") << QByteArray("islandPillHeight=200") << QByteArray("pillHeight") << 39.0;
        QTest::newRow("cantos abaixo de 0") << QByteArray("islandPillCorners=-5") << QByteArray("cornerShare") << 0.0;
        QTest::newRow("cantos acima de 100") << QByteArray("islandPillCorners=250") << QByteArray("cornerShare") << 1.0;
        QTest::newRow("pontas abaixo de 50") << QByteArray("islandPillEnds=0") << QByteArray("pillPadding") << 6.0;
        QTest::newRow("pontas acima de 200") << QByteArray("islandPillEnds=999") << QByteArray("pillPadding") << 24.0;
        QTest::newRow("borda abaixo de 0") << QByteArray("islandEdge=-1") << QByteArray("borda") << 0.0;
        QTest::newRow("borda acima de 100") << QByteArray("islandEdge=300") << QByteArray("borda") << 0.1;
    }

    void valoresForaDaFaixaFicamNoLimite()
    {
        QFETCH(QByteArray, arquivo);
        QFETCH(QByteArray, medida);
        QFETCH(double, esperado);
        grava(arquivo + "\n");
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        const double valor = medida == "opacidade" ? modelo.look()->background().alphaF()
                           : medida == "borda" ? modelo.look()->edge().alphaF()
                           : modelo.look()->property(medida.constData()).toDouble();
        QVERIFY2(qAbs(valor - esperado) < 0.003, qPrintable(QString::number(valor)));
    }

    // --- Fontes, realce e dicas ---

    void aFonteDaIlhaEADoRelogioVemDasOpcoes()
    {
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        // Vazia: a Inter embutida, que é do desenho.
        QCOMPARE(modelo.look()->textFont(), QString());
        QCOMPARE(modelo.look()->clockFont(), QString());
        opcoes.setValue(QStringLiteral("islandTextFont"), QStringLiteral("Noto Serif"));
        QCOMPARE(modelo.look()->textFont(), QStringLiteral("Noto Serif"));
        // Sem fonte própria, o relógio usa a da ilha.
        QCOMPARE(modelo.look()->clockFont(), QStringLiteral("Noto Serif"));
        opcoes.setValue(QStringLiteral("islandClockFont"), QStringLiteral("Hack"));
        QCOMPARE(modelo.look()->clockFont(), QStringLiteral("Hack"));
        QCOMPARE(modelo.look()->textFont(), QStringLiteral("Noto Serif"));
    }

    void oRealceEAsDicasTemCadaUmSuaChave()
    {
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        QVERIFY(modelo.look()->hoverHighlight());
        QVERIFY(modelo.look()->tips());
        opcoes.setValue(QStringLiteral("islandHoverHighlight"), 0);
        QVERIFY(!modelo.look()->hoverHighlight());
        QVERIFY(modelo.look()->tips());
        opcoes.setValue(QStringLiteral("islandTips"), 0);
        QVERIFY(!modelo.look()->tips());
    }

    // O tamanho dos painéis (mod: PanelScale, 73952; faixa de 100 a 150, 121057) e os
    // painéis na largura da ilha (islandPanelsFollow, 121115), da aba Aparência.
    void oTamanhoDosPaineisEALarguraDaIlhaVemDasOpcoes()
    {
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        QCOMPARE(modelo.look()->panelScale(), 1.0);
        QVERIFY(!modelo.look()->panelsFollow());
        opcoes.setValue(QStringLiteral("islandPanelSize"), 130);
        opcoes.setValue(QStringLiteral("islandPanelsFollow"), 1);
        QCOMPARE(modelo.look()->panelScale(), 1.3);
        QVERIFY(modelo.look()->panelsFollow());
        // O tamanho da ilha não muda o dos painéis ("the panels keep the screen's", 105086).
        opcoes.setValue(QStringLiteral("islandSize"), 150);
        QCOMPARE(modelo.look()->panelScale(), 1.3);
    }

    void oTamanhoDosPaineisForaDaFaixaFicaNela()
    {
        grava("islandPanelSize=180\n");
        SettingsStore opcoes(m_arquivo, padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        QCOMPARE(modelo.look()->panelScale(), 1.5);
        LookOptions baixo;
        baixo.panelSize = 40;
        modelo.look()->setOptions(baixo);
        QCOMPARE(modelo.look()->panelScale(), 1.0);
    }
};

ILHA_TEST_MAIN(TesteAparencia)
#include "teste_aparencia.moc"
