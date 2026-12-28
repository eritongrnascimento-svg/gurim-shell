// O vidro (decisão 0006, issue 128) no modelo e nas Configurações: as opções, quando o vidro aparece
// (o efeito Desfoque do KWin carregado e fora da economia de energia; mod: LiquidGlassOn, 29251), a
// tinta, as dependências entre as opções (46011-46133) e a cor Vidro, que é outra coisa (3224-3231).
// O efeito vem de uma fonte falsa: nenhum efeito do KWin é lido nem tocado.
#include "aplicativo/glass_binding.h"
#include "aplicativo/options_binding.h"
#include "apoio/fake_system_sources.h"
#include "apoio/fake_window_blur.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "catalogo/options_catalog.h"
#include "modelo/island_model.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

static bool perto(const QColor &a, const QColor &b)
{
    return qAbs(a.red() - b.red()) <= 1 && qAbs(a.green() - b.green()) <= 1 && qAbs(a.blue() - b.blue()) <= 1
        && qAbs(a.alpha() - b.alpha()) <= 1;
}
#define COMPARA_COR(a, b) QVERIFY2(perto(a, b), qPrintable((a).name(QColor::HexArgb) + " x " + (b).name(QColor::HexArgb)))

class TesteVidro : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;

    struct Ilha {
        SettingsStore opcoes;
        FakeBlurEffect efeito;
        FakePowerSource energia;
        IslandModel modelo;
        OptionsCatalog catalogo;
        Ilha(const QString &arquivo, bool efeitoCarregado = true)
            : opcoes(arquivo, padroesDoMod()), efeito(efeitoCarregado), catalogo(&opcoes)
        {
            bindOptions(opcoes, modelo);
            bindGlass(efeito, energia, modelo);
            bindGlassOptions(efeito, energia, catalogo);
        }
        void opcao(const char *chave, int valor) { opcoes.setValue(QLatin1String(chave), valor); }
        bool esmaecida(const char *id) { return catalogo.state(QLatin1String(id)).value(QStringLiteral("dimmed")).toBool(); }
        LookModel *look() { return modelo.look(); }
    };
    QString arquivoNovo()
    {
        const QString arquivo = m_pasta.filePath(QStringLiteral("ilharc"));
        QFile::remove(arquivo);
        return arquivo;
    }

private slots:
    // Mod: os padrões de 120782, 120805, 120860, 120874 e 121075.
    void asCincoOpcoesVoltamComOPadraoDoMod()
    {
        Ilha ilha(arquivoNovo());
        for (const char *chave : {"islandLiquidGlass", "islandGlassTranslucent", "islandGlassLight", "islandFrosted", "islandGlassBlur"})
            QCOMPARE(ilha.opcoes.value(QLatin1String(chave)), QVariant(0));
        QVERIFY(!ilha.look()->glassOn());
        QVERIFY(!ilha.look()->frostedOn());
    }

    void oVidroSoApareceComOEfeitoDesfoqueCarregado()
    {
        Ilha ilha(arquivoNovo(), false);
        ilha.opcao("islandLiquidGlass", 1);
        QVERIFY(!ilha.look()->glassOn()); // sem o efeito: a cor escolhida (29253)
        ilha.efeito.set(true);
        QVERIFY(ilha.look()->glassOn());
        ilha.efeito.set(false);
        QVERIFY(!ilha.look()->glassOn());
    }

    // Mod: g_energySaver (29043 e 29252); aqui o perfil de economia de energia.
    void naEconomiaDeEnergiaOVidroCedeACorLisa()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandLiquidGlass", 1);
        QVERIFY(ilha.look()->glassOn());
        PowerState economia = ilha.energia.state();
        economia.profile = QStringLiteral("power-saver");
        ilha.energia.set(economia);
        QVERIFY(!ilha.look()->glassOn());
        economia.profile = QStringLiteral("balanced");
        ilha.energia.set(economia);
        QVERIFY(ilha.look()->glassOn());
    }

    // Mod: GlassLightOn (29260), só sobre o vidro.
    void aLuzSoValeSobreOVidro()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandGlassLight", 1);
        QVERIFY(!ilha.look()->glassLightOn());
        ilha.opcao("islandLiquidGlass", 1);
        QVERIFY(ilha.look()->glassLightOn());
        ilha.efeito.set(false);
        QVERIFY(!ilha.look()->glassLightOn());
    }

    // Mod: kLiquidTint 0,5 e kLiquidPanelTint 0,62; com a luz 0,38 e 0,46 (29047-29052); o translúcido
    // 0,5 vezes (29055, GlassTint 29077); tudo vezes a opacidade escolhida (Bg, 2765).
    void aTintaSobreODesfoqueSegueOsNumerosDoMod_data()
    {
        QTest::addColumn<bool>("luz");
        QTest::addColumn<bool>("translucido");
        QTest::addColumn<int>("opacidade");
        QTest::addColumn<double>("ilha");
        QTest::addColumn<double>("painel");
        QTest::newRow("comum") << false << false << 100 << 0.5 << 0.62;
        QTest::newRow("luz") << true << false << 100 << 0.38 << 0.46;
        QTest::newRow("translucido") << false << true << 100 << 0.25 << 0.31;
        QTest::newRow("luz translucida") << true << true << 100 << 0.19 << 0.23;
        QTest::newRow("com opacidade de 50") << false << false << 50 << 0.25 << 0.31;
    }
    void aTintaSobreODesfoqueSegueOsNumerosDoMod()
    {
        QFETCH(bool, luz);
        QFETCH(bool, translucido);
        QFETCH(int, opacidade);
        QFETCH(double, ilha);
        QFETCH(double, painel);
        Ilha i(arquivoNovo());
        i.opcao("islandLiquidGlass", 1);
        i.opcao("islandGlassLight", luz);
        i.opcao("islandGlassTranslucent", translucido);
        i.opcao("islandOpacity", opacidade);
        // Gurim OS: os números do mod são o mínimo; a tinta engrossa até o texto se ler sobre qualquer fundo.
        COMPARA_COR(i.look()->islandTint(), QColor::fromRgbF(0, 0, 0, std::max<double>(ilha, i.look()->islandTint().alphaF())));
        COMPARA_COR(i.look()->panelTint(), QColor::fromRgbF(0, 0, 0, std::max<double>(painel, i.look()->panelTint().alphaF())));
        QVERIFY(i.look()->islandTint().alphaF() >= ilha - 0.01);
        QVERIFY(i.look()->panelTint().alphaF() >= painel - 0.01);
    }

    // Mod: kFrostedFill 0,45 (58704) e, com a Barra transparente, 0,2 disso (58707, 110422-110425).
    void oVidroFoscoTingeACorDoFundoA45PorCento()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandFrosted", 1);
        QVERIFY(ilha.look()->frostedOn());
        COMPARA_COR(ilha.look()->frostedFill(), QColor::fromRgbF(0, 0, 0, ilha.look()->frostedFill().alphaF()));
        QVERIFY(ilha.look()->frostedFill().alphaF() >= 0.45); // Gurim OS: engrossa até o texto se ler
        COMPARA_COR(ilha.look()->frostedClearFill(), QColor::fromRgbF(0, 0, 0, 0.09));
        ilha.opcao("islandLiquidGlass", 1); // o vidro já desfoca: o fosco sai (110391)
        QVERIFY(!ilha.look()->frostedOn());
        ilha.opcao("islandLiquidGlass", 0);
        ilha.efeito.set(false);
        QVERIFY(!ilha.look()->frostedOn());
    }

    // A cor Vidro (tema 4): a névoa cinza de 0,19 / 0,19 / 0,21 e alfa 0,94, sem desfoque (3224-3231).
    void aCorVidroEUmaNevoaCinzaSemDesfoque()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandTheme", 4);
        ilha.look()->advance(1); // a troca de cores leva 0,45 s
        COMPARA_COR(ilha.look()->background(), QColor::fromRgbF(0.19, 0.19, 0.21, 0.94));
        COMPARA_COR(ilha.look()->text(), QColor::fromRgbF(1, 1, 1));
        QVERIFY(!ilha.look()->glassOn());
        ilha.opcao("islandOpacity", 50); // Bg: alfa do tema vezes a opacidade escolhida (2765)
        ilha.look()->advance(1);
        // Gurim OS: 47% não bastam para o branco se ler; a opacidade para no mínimo legível.
        const double alfa = ilha.look()->background().alphaF();
        QVERIFY(alfa >= 0.47 && alfa < 0.8);
        COMPARA_COR(ilha.look()->background(), QColor::fromRgbF(0.19, 0.19, 0.21, alfa));
    }

    // Mod: BarClearOption (110353): a barra transparente não vale com o vidro.
    void aBarraTransparenteNaoValeComOVidro()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandBar", 1);
        ilha.opcao("islandBarClear", 1);
        QVERIFY(ilha.modelo.barTransparent());
        ilha.opcao("islandLiquidGlass", 1);
        QVERIFY(!ilha.modelo.barTransparent());
        ilha.opcao("islandLiquidGlass", 0);
        QVERIFY(ilha.modelo.barTransparent());
    }

    // Mod: 46026-46027 e 46049-46050 (o translúcido e a luz precisam do vidro), 46066 e 46130-46133 (a
    // barra transparente), 46013 e 46103-46106 (o vidro fosco), 85295 (a força do desfoque).
    void asDependenciasEntreAsOpcoesSaoAsDoMod()
    {
        Ilha ilha(arquivoNovo());
        for (const char *id : {"pref:GlassTranslucent", "pref:GlassLight"})
            QVERIFY2(ilha.esmaecida(id), id);
        ilha.opcao("islandLiquidGlass", 1);
        for (const char *id : {"pref:GlassTranslucent", "pref:GlassLight"})
            QVERIFY2(!ilha.esmaecida(id), id);

        // A barra transparente: só na Barra, e não com o vidro.
        QVERIFY(ilha.esmaecida("pref:BarClear"));
        ilha.opcao("islandBar", 1);
        QVERIFY(ilha.esmaecida("pref:BarClear")); // o vidro está ligado
        QVERIFY(ilha.catalogo.state(QStringLiteral("pref:BarClear")).value(QStringLiteral("reason")).toString().contains(QStringLiteral("Liquid Glass")));
        ilha.opcao("islandLiquidGlass", 0);
        QVERIFY(!ilha.esmaecida("pref:BarClear"));
        ilha.opcao("islandBarClear", 1);
        QVERIFY(!ilha.esmaecida("pref:BarClearDesktop"));
        ilha.opcao("islandLiquidGlass", 1);
        QVERIFY(ilha.esmaecida("pref:BarClearDesktop"));
        ilha.opcao("islandLiquidGlass", 0);

        // O vidro fosco: só na barra ou no Fixo sem entalhes e sem esconder como linha, sem o vidro e
        // com o efeito Desfoque.
        QVERIFY(!ilha.esmaecida("pref:Frosted"));
        ilha.opcao("islandBar", 0);
        QVERIFY(ilha.esmaecida("pref:Frosted")); // o estilo Ilha não tem faixa
        ilha.opcao("islandBar", 2);
        QVERIFY(!ilha.esmaecida("pref:Frosted"));
        ilha.opcao("islandAutoHide", 1);
        QVERIFY(ilha.esmaecida("pref:Frosted")); // a faixa some quando a ilha esconde
        ilha.opcao("islandAutoHide", 0);
        ilha.opcao("islandLiquidGlass", 1);
        QVERIFY(ilha.esmaecida("pref:Frosted"));
        ilha.opcao("islandLiquidGlass", 0);
        QVERIFY(!ilha.esmaecida("pref:Frosted"));
    }

    // Mod: FrostedNeedsOnlyTransparency (85135) e o clique que abre a página dos efeitos (89914).
    void semOEfeitoOVidroFoscoEsmaeceEOCliqueAbreAPaginaDosEfeitos()
    {
        Ilha ilha(arquivoNovo(), false);
        ilha.opcao("islandBar", 1);
        QVERIFY(ilha.esmaecida("pref:Frosted"));
        const QVariantMap precisa = ilha.catalogo.needs(QStringLiteral("pref:Frosted"));
        QCOMPARE(precisa.value(QStringLiteral("page")).toString(), QStringLiteral("kcm_kwin_effects"));
        QVERIFY(!precisa.value(QStringLiteral("canChange")).toBool());
        QSignalSpy abriu(&ilha.catalogo, &OptionsCatalog::settingsPageRequested);
        ilha.catalogo.openSettingsPage(precisa.value(QStringLiteral("page")).toString());
        QCOMPARE(abriu.count(), 1);
        // Com o efeito carregado, nada disso.
        ilha.efeito.set(true);
        QVERIFY(!ilha.esmaecida("pref:Frosted"));
        // Com outro motivo (o vidro ligado) o clique não abre página.
        ilha.opcao("islandLiquidGlass", 1);
        QVERIFY(ilha.catalogo.needs(QStringLiteral("pref:Frosted")).value(QStringLiteral("page")).toString().isEmpty());
    }

    // Decisão 0006: a força do desfoque é uma configuração global do KWin, não da janela: a opção
    // aparece esmaecida com o motivo, e o valor continua guardado.
    void aForcaDoDesfoqueEsmaeceComOMotivoEContinuaGuardada()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandLiquidGlass", 1);
        const QVariantMap estado = ilha.catalogo.state(QStringLiteral("slider:16"));
        QVERIFY(estado.value(QStringLiteral("dimmed")).toBool());
        QVERIFY2(estado.value(QStringLiteral("reason")).toString().contains(QStringLiteral("KWin")),
                 qPrintable(estado.value(QStringLiteral("reason")).toString()));
        ilha.opcao("islandGlassBlur", 60);
        QCOMPARE(ilha.opcoes.value(QStringLiteral("islandGlassBlur")), QVariant(60));
    }

    // Mod: 79231-79243: o vidro ligado que não aparece diz por quê no nome da linha.
    void oNomeDaLinhaDoVidroDizPorQueEleNaoAparece()
    {
        Ilha ilha(arquivoNovo(), false);
        auto nome = [&ilha] {
            for (const QVariant &linha : ilha.catalogo.rows(QStringLiteral("Look"), QString()))
                if (linha.toMap().value(QStringLiteral("id")).toString() == QLatin1String("pref:LiquidGlass"))
                    return linha.toMap().value(QStringLiteral("name")).toString();
            return QString();
        };
        const QString simples = nome();
        QVERIFY(!simples.isEmpty());
        ilha.opcao("islandLiquidGlass", 1);
        QVERIFY2(nome().contains(QStringLiteral("Desfoque")), qPrintable(nome())); // o efeito desligado
        ilha.efeito.set(true);
        QCOMPARE(nome(), simples);
        PowerState economia = ilha.energia.state();
        economia.profile = QStringLiteral("power-saver");
        ilha.energia.set(economia);
        QVERIFY2(nome().contains(QStringLiteral("economia")), qPrintable(nome()));
    }

    // Mod: 80488-80496: a chave de cada opção vai aos perfis e ao backup, com o nome do mod.
    void asChavesDoVidroVaoAosPerfisEAoBackup()
    {
        const QStringList chaves{QStringLiteral("islandLiquidGlass"), QStringLiteral("islandGlassTranslucent"),
                                 QStringLiteral("islandGlassLight"), QStringLiteral("islandFrosted"),
                                 QStringLiteral("islandGlassBlur")};
        // Um perfil guarda as cinco, e Redefinir as devolve ao padrão (o backup é o de todas as chaves).
        const QStringList perfil = profileKeys(), padrao = resetKeys();
        for (const QString &chave : chaves) {
            QVERIFY2(perfil.contains(chave), qPrintable(chave));
            QVERIFY2(padrao.contains(chave), qPrintable(chave));
        }
    }
};

ILHA_TEST_MAIN(TesteVidro)
#include "teste_vidro.moc"
