// O idioma dos textos: a escolha, o do sistema e as traduções embutidas. Este teste embute
// uma tradução para o alemão (ilha_de.ts, só com um texto), como faria quem traz um dos outros
// seis idiomas do mod: o código não muda e o idioma aparece.
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "catalogo/options_catalog.h"
#include "idioma/languages.h"

#include <QCoreApplication>
#include <QFile>
#include <QLibraryInfo>
#include <QTemporaryDir>

class TesteIdioma : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;

    // O texto de cada valor de uma escolha e se ele está esmaecido, no catálogo.
    static QVariantMap opcao(OptionsCatalog &catalogo, const QString &id, int valor)
    {
        for (const QVariant &linha : catalogo.rows(QStringLiteral("General"), QString()))
            if (linha.toMap().value(QStringLiteral("id")) == id)
                for (const QVariant &o : linha.toMap().value(QStringLiteral("options")).toList())
                    if (o.toMap().value(QStringLiteral("value")).toInt() == valor)
                        return o.toMap();
        return {};
    }

private slots:
    void cadaEscolhaTemOCodigoDoMod()
    {
        QCOMPARE(Languages::code(1), QStringLiteral("en"));
        QCOMPARE(Languages::code(2), QStringLiteral("pt"));
        QCOMPARE(Languages::code(4), QStringLiteral("de"));
        QCOMPARE(Languages::code(8), QStringLiteral("vi"));
        QCOMPARE(Languages::code(0), QString());
    }

    void osIdiomasComTextosSaoOPortuguesEAsTraducoesEmbutidas()
    {
        const QStringList idiomas = Languages::available();
        QVERIFY(idiomas.contains(QStringLiteral("pt")));
        QVERIFY(idiomas.contains(QStringLiteral("en")));
        QVERIFY(idiomas.contains(QStringLiteral("de"))); // só a tradução deste teste
        QVERIFY(!idiomas.contains(QStringLiteral("ja")));
    }

    void oAutomaticoUsaOPrimeiroIdiomaDoSistemaQueTemTextos()
    {
        QCOMPARE(Languages::resolve(0, {QStringLiteral("pt-BR"), QStringLiteral("en-US")}), QStringLiteral("pt"));
        QCOMPARE(Languages::resolve(0, {QStringLiteral("pt-PT")}), QStringLiteral("pt"));
        QCOMPARE(Languages::resolve(0, {QStringLiteral("fr-FR"), QStringLiteral("de-DE")}), QStringLiteral("de"));
        // Sem nenhum, inglês (mod: IslandTextLanguage, 26036-26058); chinês, só o simplificado.
        QCOMPARE(Languages::resolve(0, {QStringLiteral("fr-FR")}), QStringLiteral("en"));
        QCOMPARE(Languages::resolve(0, {}), QStringLiteral("en"));
    }

    void oEscolhidoValeSobreOSistema()
    {
        QCOMPARE(Languages::resolve(1, {QStringLiteral("pt-BR")}), QStringLiteral("en"));
        QCOMPARE(Languages::resolve(2, {QStringLiteral("en-US")}), QStringLiteral("pt"));
        QCOMPARE(Languages::resolve(4, {QStringLiteral("pt-BR")}), QStringLiteral("de"));
    }

    void umEscolhidoSemTextosValeComoOAutomatico()
    {
        // Um backup de quem usava japonês no mod.
        QCOMPARE(Languages::resolve(7, {QStringLiteral("pt-BR")}), QStringLiteral("pt"));
        QCOMPARE(Languages::resolve(7, {QStringLiteral("fr-FR")}), QStringLiteral("en"));
    }

    void asDatasSeguemOIdiomaEscolhidoOuOFormatoDoSistema()
    {
        const QLocale sistema(QLocale::French, QLocale::Canada);
        QCOMPARE(Languages::dateLocale(1, sistema), QLocale(QLocale::English, QLocale::UnitedStates));
        QCOMPARE(Languages::dateLocale(2, sistema), QLocale(QLocale::Portuguese, QLocale::Brazil));
        QCOMPARE(Languages::dateLocale(4, sistema), QLocale(QLocale::German, QLocale::Germany));
        // No Automático, e num escolhido sem textos, o formato do sistema (mod: DateLocale, 26065).
        QCOMPARE(Languages::dateLocale(0, sistema), sistema);
        QCOMPARE(Languages::dateLocale(7, sistema), sistema);
    }

    void instalarUmIdiomaTraduzOsTextosEOPortuguesOsDevolve()
    {
        QVERIFY(Languages::install(QStringLiteral("de")));
        QCOMPARE(QCoreApplication::translate("TesteIdioma", "Bom dia"), QStringLiteral("Guten Tag"));
        QVERIFY(Languages::install(QStringLiteral("pt")));
        QCOMPARE(QCoreApplication::translate("TesteIdioma", "Bom dia"), QStringLiteral("Bom dia"));
        QVERIFY(!Languages::install(QStringLiteral("ja")));
    }

    // O seletor de cor do Qt ("Cancel", "Color") fala o idioma da ilha, não o do sistema.
    void osTextosDoQtVemNoIdiomaDaIlha()
    {
        if (!QFile::exists(QLibraryInfo::path(QLibraryInfo::TranslationsPath) + QStringLiteral("/qt_pt_BR.qm")))
            QSKIP("sem as traduções do Qt (qt6-translations)");
        QVERIFY(Languages::install(QStringLiteral("pt")));
        QCOMPARE(QCoreApplication::translate("QPlatformTheme", "Cancel"), QStringLiteral("Cancelar"));
        QCOMPARE(QCoreApplication::translate("ColorDialog", "Color"), QStringLiteral("Cor"));
        QVERIFY(Languages::install(QStringLiteral("en")));
        QCOMPARE(QCoreApplication::translate("QPlatformTheme", "Cancel"), QStringLiteral("Cancel"));
        QVERIFY(Languages::install(QStringLiteral("pt")));
    }

    void umIdiomaSemTextosNoCatalogoCaiNoIngles()
    {
        SettingsStore opcoes(m_pasta.filePath(QStringLiteral("ilharc")), padroesDoMod());
        OptionsCatalog catalogo(&opcoes);
        catalogo.setLanguage(QStringLiteral("de"));
        QCOMPARE(catalogo.tabs().first().toMap().value(QStringLiteral("title")), QStringLiteral("General"));
    }

    void oIdiomaComTraducaoPodeSerEscolhidoEOsOutrosFicamEsmaecidos()
    {
        SettingsStore opcoes(m_pasta.filePath(QStringLiteral("ilharc")), padroesDoMod());
        OptionsCatalog catalogo(&opcoes);
        const QString idioma = QStringLiteral("choice:Language");
        QCOMPARE(opcao(catalogo, idioma, 1).value(QStringLiteral("disabled")), false); // English
        QCOMPARE(opcao(catalogo, idioma, 2).value(QStringLiteral("disabled")), false); // Português
        QCOMPARE(opcao(catalogo, idioma, 4).value(QStringLiteral("disabled")), false); // Deutsch
        QCOMPARE(opcao(catalogo, idioma, 7).value(QStringLiteral("disabled")), true);  // 日本語
    }
};

ILHA_TEST_MAIN(TesteIdioma)
#include "teste_idioma.moc"
