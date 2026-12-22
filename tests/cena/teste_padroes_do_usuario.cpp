// Os padrões da Ilha (issue 129): as configurações que o usuário montou na ilha dele são o
// padrão de toda instalação nova e do Redefinir, diferente do mod 3.1.1 de propósito. Fica com o
// padrão do mod só a cor e o vidro. Os outros testes partem dos padrões do mod (apoio/padroes_do_mod.h).
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/known_options.h"
#include "armazenamento/settings_store.h"
#include "catalogo/options_catalog.h"
#include "modelo/island_model.h"

#include <QFile>
#include <QTemporaryDir>

namespace {

// A lista da issue 129 (mais islandOwnsNotifications, da issue 132), com os escapes do KConfig já decodificados.
const QList<std::pair<const char *, QVariant>> &padroesDoUsuario()
{
    static const QList<std::pair<const char *, QVariant>> lista{
        {"islandLauncher", 1}, {"islandNetSpeed", 1}, {"islandNotes", 1}, {"islandShortcuts", 1},
        {"islandTasks", 1}, {"islandTimer", 1}, {"islandWeather", 1}, {"usageCpu", 1}, {"usageRam", 1},
        {"islandDesktops", 1}, {"islandRecycleBin", 1}, {"islandMicrophone", 1}, {"islandPower", 1},
        {"islandPrivacy", 1}, {"islandThemeButton", 1}, {"islandVisualizer", 1},
        {"islandMediaAlways", 1}, {"islandCountdown", 1}, {"pillClipboard", 1},
        {"islandOrder", QStringLiteral("`?601]94m=<b57cdefgh;>@ABCDGJKLMNOPQRSTUEVWXY\\ajkl3:28^_HZ[FiI")},
        {"islandNotchSides", QStringLiteral("02222101222211000022220200222222222222222200220002112222222221")},
        {"islandClockCenter", 1}, {"islandBar", 2}, {"islandNotches", 3}, {"islandPillNotches", 3},
        {"islandIconPack", 11}, {"bannerMinimized", 1}, {"bannerWebPictures", 1},
        {"islandBannerPlace", 2}, {"islandCapsLock", 1}, {"islandNoticeDesktop", 1},
        {"islandStatusNotices", 1}, {"islandWinA", 1}, {"islandWinN", 1}, {"islandChargeFill", 1},
        {"islandDownloadFill", 1}, {"calendarHolidays", 1}, {"islandCalendarBigDay", 1},
        {"islandWeatherCards", 1}, {"islandWeatherIcons", 3}, {"islandMediaStyle", 1},
        {"mediaButtons", 1}, {"mediaTitle", 1}, {"islandVisualizerSmooth", 1}, {"animationsIsland", 4010},
        {"islandOwnsNotifications", 1}, // issue 132: a Ilha assume as notificações do Plasma
        {"dockOn", 1}, // a dock vem ligada e tira o painel do Plasma (decisão 0009)
        {"lyricsApps", QStringLiteral("0|brave-browser\n")},
        {"vizApps", QStringLiteral("1|brave\n1|kded6\n1|systemsettings\n")}};
    return lista;
}

} // namespace

class TestePadroesDoUsuario : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;

    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        Ilha(const QString &arquivo, const QList<OptionSpec> &padroes) : opcoes(arquivo, padroes)
        {
            bindOptions(opcoes, modelo);
        }
        QList<QStringList> itens() const
        {
            QList<QStringList> todos{modelo.items()};
            for (int lugar = 0; lugar < 3; ++lugar)
                todos.append(modelo.notch(lugar)->items());
            return todos;
        }
    };
    QString arquivoNovo()
    {
        const QString arquivo = m_pasta.filePath(QStringLiteral("ilharc"));
        QFile::remove(arquivo);
        return arquivo;
    }

private slots:
    // Uma instalação sem ilharc traz tudo o que o usuário escolheu, valor a valor.
    void aInstalacaoNovaTrazOsPadroesDoUsuario()
    {
        const QString arquivo = arquivoNovo();
        SettingsStore opcoes(arquivo, knownOptions());
        for (const auto &[chave, valor] : padroesDoUsuario())
            QCOMPARE(opcoes.value(QLatin1String(chave)), valor);
        QVERIFY(!QFile::exists(arquivo));
    }

    // Os padrões do mod que a lista dos testes traz são mesmo outros: a lista não perdeu o sentido.
    void osPadroesDoModDosTestesSaoOutros()
    {
        SettingsStore doMod(arquivoNovo(), padroesDoMod());
        for (const auto &[chave, valor] : padroesDoUsuario())
            QVERIFY2(doMod.value(QLatin1String(chave)) != valor, chave);
    }

    // Ficam com o padrão do mod só a cor, o vidro e a cidade do clima (e o que não é opção).
    void aCorEOVidroFicamComOPadraoDoMod()
    {
        SettingsStore ilha(arquivoNovo(), knownOptions());
        SettingsStore doMod(arquivoNovo(), padroesDoMod());
        for (const char *chave : {"islandTheme", "islandLiquidGlass", "islandGlassLight",
                                  "islandGlassTranslucent", "islandFrosted", "weatherPlace", "setupDone",
                                  "whatsNewTold"})
            QCOMPARE(ilha.value(QLatin1String(chave)), doMod.value(QLatin1String(chave)));
        QCOMPARE(ilha.value(QStringLiteral("islandTheme")).toInt(), 0);
    }

    // A cena de uma instalação nova é a de quem escreveu os mesmos valores sobre os padrões do
    // mod: os itens ligados, na ordem e nos entalhes do usuário.
    void aCenaDaInstalacaoNovaMostraOsItensNaOrdemEOsEntalhesDoUsuario()
    {
        Ilha nova(arquivoNovo(), knownOptions());
        Ilha escrita(arquivoNovo(), padroesDoMod());
        for (const auto &[chave, valor] : padroesDoUsuario())
            escrita.opcoes.setValue(QLatin1String(chave), valor);
        QCOMPARE(nova.itens(), escrita.itens());
        QVERIFY(nova.modelo.notchCount() > 0);
        QStringList todos;
        for (const QStringList &lista : nova.itens())
            todos += lista;
        for (const char *item : {"launcher", "weather", "notes", "tasks", "timer", "shortcuts"})
            QVERIFY2(todos.contains(QLatin1String(item)), item);
        // E não é a ilha solta do mod.
        QVERIFY(nova.itens() != Ilha(arquivoNovo(), padroesDoMod()).itens());
    }

    // O Redefinir volta aos padrões do usuário: itens, ordem, entalhes, estilo, ícones e animações.
    void oRedefinirVoltaAosPadroesDoUsuario()
    {
        Ilha ilha(arquivoNovo(), knownOptions());
        const auto antes = ilha.itens();
        for (const auto &[chave, valor] : padroesDoUsuario())
            ilha.opcoes.setValue(QLatin1String(chave), valor.typeId() == QMetaType::QString ? QVariant(QString()) : QVariant(0));
        QVERIFY(ilha.itens() != antes);
        ilha.opcoes.reset(resetKeys());
        QCOMPARE(ilha.itens(), antes);
        for (const auto &[chave, valor] : padroesDoUsuario()) {
            // O que o Redefinir guarda (o clima e os apps vistos) não volta: é do usuário, como no mod.
            if (keptKeys().contains(QLatin1String(chave)))
                continue;
            QCOMPARE(ilha.opcoes.value(QLatin1String(chave)), valor);
        }
    }

    // O clima e as listas de apps do usuário não são apagados pelo Redefinir.
    void oRedefinirNaoApagaOClimaNemAsListasDeApps()
    {
        SettingsStore opcoes(arquivoNovo(), knownOptions());
        opcoes.setValue(QStringLiteral("weatherPlace"), QStringLiteral("Outro\t1\t2"));
        opcoes.reset(resetKeys());
        QCOMPARE(opcoes.value(QStringLiteral("weatherPlace")).toString(), QStringLiteral("Outro\t1\t2"));
    }

    // O catálogo diz o mesmo: o padrão de cada linha é o da Ilha, com o do mod na nota.
    void oCatalogoTrazOsPadroesDoUsuario()
    {
        const QList<OptionSpec> doCatalogo = OptionsCatalog::storageOptions();
        QHash<QString, QVariant> porChave;
        for (const OptionSpec &o : doCatalogo)
            porChave.insert(o.key, o.defaultValue);
        for (const auto &[chave, valor] : padroesDoUsuario())
            if (valor.typeId() != QMetaType::QString) // os textos não são chave no catálogo
                QCOMPARE(porChave.value(QLatin1String(chave)), valor);
    }
};

ILHA_TEST_MAIN(TestePadroesDoUsuario)
#include "teste_padroes_do_usuario.moc"
