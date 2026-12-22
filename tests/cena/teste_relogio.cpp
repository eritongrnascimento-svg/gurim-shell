// O relógio na pílula diante das suas opções. Os textos esperados vêm dos comentários do mod
// (UpdateClock, linha 103608: "sáb 3 out 2026  20:01:50").
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "modelo/island_model.h"

#include <QTemporaryDir>

class TesteRelogio : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    const QDateTime m_sabado{QDate(2026, 10, 3), QTime(20, 1, 50)};

    // A ilha com as opções dadas gravadas, no idioma dado (2: português, 1: inglês).
    QString relogio(const QList<QPair<QString, int>> &valores, int idioma = 2)
    {
        const QString arquivo = m_pasta.filePath(QStringLiteral("ilharc"));
        QFile::remove(arquivo);
        SettingsStore opcoes(arquivo, padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        modelo.setNow(m_sabado);
        opcoes.setValue(QStringLiteral("islandLanguage"), idioma);
        for (const auto &[chave, valor] : valores)
            opcoes.setValue(chave, valor);
        return modelo.clockText();
    }

    // A data sem a hora, no idioma dado e com as opções dadas.
    static QString data(QLocale::Language idioma, int ordem, bool ano, bool mesEmNumero = false)
    {
        ClockOptions o;
        o.time = false;
        o.year = ano;
        o.dateOrder = ordem;
        o.monthNumber = mesEmNumero;
        return clockText(QDate(2026, 10, 3), QTime(20, 1, 50), o, QLocale(idioma));
    }

private slots:
    // Chinês, japonês e coreano vão do ano ao dia, com 年月日, o dia da semana depois (mod,
    // 103626-103707); em número, ou numa ordem escolhida pela pessoa, valem as regras comuns.
    void emChinesJaponesECoreanoOAnoVemPrimeiroComAnoMesDia()
    {
        QCOMPARE(data(QLocale::Japanese, 0, true), QStringLiteral("2026年10月3日 土"));
        QCOMPARE(data(QLocale::Japanese, 0, false), QStringLiteral("10月3日 土"));
        QCOMPARE(data(QLocale::Chinese, 3, true), QStringLiteral("2026年10月3日 周六"));
        QCOMPARE(data(QLocale::Korean, 0, true), QStringLiteral("2026년 10월 3일 토"));
        QCOMPARE(data(QLocale::Korean, 0, false), QStringLiteral("10월 3일 토"));
        // Em número: "2026/10/3", o ano primeiro, sem as marcas.
        QCOMPARE(data(QLocale::Japanese, 0, true, true), QStringLiteral("2026/10/3 土"));
        // A ordem escolhida (D M A) vale no lugar da do idioma; as marcas não se aplicam.
        QCOMPARE(data(QLocale::Japanese, 1, false), QStringLiteral("土 3 10月"));
    }

    void comOsPadroesMostraDiaDaSemanaDiaMesEHora()
    {
        QCOMPARE(relogio({}), QStringLiteral("sáb 3 out  20:01"));
    }

    void comTudoLigado()
    {
        QCOMPARE(relogio({{"clockSeconds", 1}, {"clockYear", 1}}),
                 QStringLiteral("sáb 3 out 2026  20:01:50"));
    }

    void cadaParteDaDataEOpcional()
    {
        QCOMPARE(relogio({{"clockWeekday", 0}}), QStringLiteral("3 out  20:01"));
        QCOMPARE(relogio({{"clockDate", 0}}), QStringLiteral("sáb  20:01"));
        QCOMPARE(relogio({{"clockWeekday", 0}, {"clockDate", 0}}), QStringLiteral("20:01"));
        QCOMPARE(relogio({{"clockWeekday", 0}, {"clockDate", 0}, {"clockYear", 1}}),
                 QStringLiteral("2026  20:01"));
    }

    void em12HorasMostraAMouPM()
    {
        QCOMPARE(relogio({{"islandClockFormat", 2}, {"clockDate", 0}, {"clockWeekday", 0}}),
                 QStringLiteral("8:01 PM"));
        QCOMPARE(relogio({{"islandClockFormat", 2}, {"clockDate", 0}, {"clockWeekday", 0},
                          {"clockSeconds", 1}}),
                 QStringLiteral("8:01:50 PM"));
    }

    // "Windows" no mod: o formato da região. Em português do Brasil, 24 horas; em inglês
    // dos Estados Unidos, 12.
    void oFormatoAutomaticoSegueOIdioma()
    {
        QCOMPARE(relogio({{"clockDate", 0}, {"clockWeekday", 0}}, 2), QStringLiteral("20:01"));
        QCOMPARE(relogio({{"clockDate", 0}, {"clockWeekday", 0}}, 1), QStringLiteral("8:01 PM"));
        QCOMPARE(relogio({{"islandClockFormat", 1}, {"clockDate", 0}, {"clockWeekday", 0}}, 1),
                 QStringLiteral("20:01"));
    }

    void aOrdemDaData()
    {
        QCOMPARE(relogio({{"islandDateOrder", 1}, {"clockYear", 1}}),
                 QStringLiteral("sáb 3 out 2026  20:01"));
        QCOMPARE(relogio({{"islandDateOrder", 2}, {"clockYear", 1}}),
                 QStringLiteral("sáb out 3 2026  20:01"));
        QCOMPARE(relogio({{"islandDateOrder", 3}, {"clockYear", 1}}),
                 QStringLiteral("2026 out 3 sáb  20:01"));
    }

    // Mod: "In numbers: 9/10, 10/9, 2026/10/9".
    void oMesEmNumero()
    {
        QCOMPARE(relogio({{"islandMonthNumber", 1}}), QStringLiteral("sáb 3/10  20:01"));
        QCOMPARE(relogio({{"islandMonthNumber", 1}, {"clockYear", 1}}),
                 QStringLiteral("sáb 3/10/2026  20:01"));
        QCOMPARE(relogio({{"islandMonthNumber", 1}, {"islandDateOrder", 2}}),
                 QStringLiteral("sáb 10/3  20:01"));
        QCOMPARE(relogio({{"islandMonthNumber", 1}, {"islandDateOrder", 3}, {"clockYear", 1}}),
                 QStringLiteral("2026/10/3 sáb  20:01"));
    }

    void comAHoraDesligadaMostraSoAData()
    {
        QCOMPARE(relogio({{"islandClock", 0}}), QStringLiteral("sáb 3 out"));
    }

    void asDatasSeguemOIdiomaEscolhido()
    {
        QCOMPARE(relogio({{"islandClockFormat", 1}}, 1), QStringLiteral("Sat Oct 3  20:01"));
    }

    void semDataConhecidaMostraSoAHora()
    {
        IslandModel modelo;
        modelo.setNow(QTime(14, 5, 37));
        QCOMPARE(modelo.clockText(), QStringLiteral("14:05"));
    }
};

ILHA_TEST_MAIN(TesteRelogio)
#include "teste_relogio.moc"
