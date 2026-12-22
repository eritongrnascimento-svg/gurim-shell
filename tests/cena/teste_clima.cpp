// O clima no modelo, com a fonte do clima simulada (mod: 55476-55926, UpdateWeatherWatch
// 102323, OnWeather 102411 e WeatherPanel 56940): só pede com a opção ligada, a cada 30
// minutos, de novo depois de uma falha guardando o último clima, e mostra na pílula e no painel
// o que o mod mostra, em °C ou °F.
#include "aplicativo/options_binding.h"
#include "aplicativo/weather_binding.h"
#include "apoio/fake_weather_source.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"

#include <QTemporaryDir>
#include <QSignalSpy>

namespace {
const QDateTime kInicio(QDate(2026, 10, 6), QTime(14, 50));

// Uma previsão como a do Open-Meteo, buscada às 14:45 da cidade.
WeatherData previsao()
{
    WeatherData d;
    d.valid = true;
    d.city = QStringLiteral("Campinas, São Paulo");
    d.temperature = 19.4;
    d.feelsLike = 18.2;
    d.humidity = 64;
    d.code = 2;
    d.day = true;
    d.clouds = 47;
    d.pressure = 1016.3;
    d.wind = 11.2;
    d.uv = 7.4;
    d.rainChance = 12;
    d.sunrise = QStringLiteral("2026-10-06T05:48");
    d.sunset = QStringLiteral("2026-10-06T18:21");
    d.now = QStringLiteral("2026-10-06T14:45");
    for (int dia = 6; dia <= 12; ++dia) {
        const QString data = QStringLiteral("2026-10-%1").arg(dia, 2, 10, QLatin1Char('0'));
        d.days.append({data, dia == 7 ? 61 : 2, 20.0 + dia, 10.0 + dia});
        for (int h = 0; h < 24; ++h)
            d.hours.append({data + QStringLiteral("T%1:00").arg(h, 2, 10, QLatin1Char('0')), 10.0 + h,
                            h < 6 ? 0 : 3, h >= 6 && h < 18, 5.0 + h});
    }
    return d;
}
WeatherAnswer veio(const QString &busca = QString())
{
    WeatherAnswer r;
    r.search = busca;
    r.place = {QStringLiteral("Campinas, São Paulo"), -22.90556, -47.06083};
    r.data = previsao();
    return r;
}
WeatherAnswer falhou(int problema, const QString &busca = QString())
{
    WeatherAnswer r;
    r.problem = problema;
    r.search = busca;
    return r;
}
} // namespace

class TesteClima : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        FakeWeatherSource fonte;
        WeatherModel *clima = modelo.weather();
        explicit Ilha(const QString &arquivo, bool imperial = false) : opcoes(arquivo, padroesDoMod())
        {
            bindOptions(opcoes, modelo);
            bindWeather(opcoes, fonte, modelo, QStringLiteral("pt"), imperial);
            opcoes.setValue(QStringLiteral("islandNetwork"), 0);
            opcoes.setValue(QStringLiteral("islandVolume"), 0);
            opcoes.setValue(QStringLiteral("weatherPlace"), QStringLiteral("Campinas, São Paulo\t-22.90556\t-47.06083"));
            modelo.setNow(kInicio);
        }
        void liga() { opcoes.setValue(QStringLiteral("islandWeather"), 1); }
        void em(int segundos) { modelo.setNow(kInicio.addSecs(segundos)); }
    };
    QString arquivoNovo()
    {
        static int n = 0;
        return m_pasta.filePath(QStringLiteral("ilharc%1").arg(++n));
    }
    static QStringList nomes(const QVariantList &lista, const char *campo)
    {
        QStringList saida;
        for (const QVariant &v : lista)
            saida << v.toMap().value(QLatin1String(campo)).toString();
        return saida;
    }

private slots:
    // Decisão 0004: sem a opção, nada vai à rede, nem com o tempo passando.
    void semAOpcaoNadaEPedido()
    {
        Ilha ilha(arquivoNovo());
        ilha.em(3 * 3600);
        QVERIFY(ilha.fonte.fetches.isEmpty());
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock"}));
    }

    // Mod 105939: com a opção, o item vem logo (a nuvem até o clima vir) e o clima é pedido; o
    // céu e a temperatura chegam com a resposta (ShowWeather, 102354).
    void comAOpcaoOItemVemEOClimaEPedido()
    {
        Ilha ilha(arquivoNovo());
        ilha.liga();
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock", "weather"}));
        QVERIFY(ilha.clima->temperatureText().isEmpty());
        ilha.em(0);
        QCOMPARE(ilha.fonte.fetches, (QStringList{"lugar Campinas, São Paulo"}));
        ilha.fonte.answer(veio());
        QCOMPARE(ilha.clima->temperatureText(), QStringLiteral("19°"));
        QCOMPARE(ilha.clima->skyIcon(), QStringLiteral("weather-partly-day"));
        QCOMPARE(ilha.clima->skyEmoji(), QStringLiteral("⛅"));
    }

    // Mod 55533 e 102349: de novo a cada 30 minutos, e não antes.
    void atualizaACadaMeiaHora()
    {
        Ilha ilha(arquivoNovo());
        ilha.liga();
        ilha.em(0);
        ilha.fonte.answer(veio());
        ilha.em(29 * 60);
        QCOMPARE(ilha.fonte.fetches.size(), 1);
        ilha.em(30 * 60);
        QCOMPARE(ilha.fonte.fetches.size(), 2);
        ilha.em(30 * 60 + 1);
        QCOMPARE(ilha.fonte.fetches.size(), 2);
    }

    // Mod 102412-102422: sem resposta, o último clima fica e o pedido volta em 15 s, depois 30,
    // 60, 120 e 300 s; a resposta que vem zera a espera.
    void semRedeFicaOUltimoClimaETentaDeNovo()
    {
        Ilha ilha(arquivoNovo());
        ilha.liga();
        ilha.em(0);
        ilha.fonte.answer(veio());
        ilha.em(1800);
        ilha.fonte.answer(falhou(2));
        QCOMPARE(ilha.clima->temperatureText(), QStringLiteral("19°"));
        QCOMPARE(ilha.fonte.fetches.size(), 2);
        int t = 1800;
        for (int espera : {15, 30, 60, 120, 300, 300}) {
            ilha.em(t + espera - 1);
            QCOMPARE(ilha.fonte.fetches.size(), 2);
            ilha.em(t + espera);
            QCOMPARE(ilha.fonte.fetches.size(), 3);
            ilha.fonte.fetches.removeLast();
            t += espera;
            ilha.fonte.answer(falhou(2));
        }
        ilha.fonte.answer(veio());
        ilha.em(t + 15);
        QCOMPARE(ilha.fonte.fetches.size(), 2);
    }

    // Mod 73771-73776: abrir o painel mede de novo o clima de mais de 15 minutos.
    void oPainelPedeDeNovoOClimaVelho()
    {
        Ilha ilha(arquivoNovo());
        ilha.liga();
        ilha.em(0);
        ilha.fonte.answer(veio());
        ilha.em(10 * 60);
        ilha.modelo.clickItem(QStringLiteral("weather"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("weather"));
        QCOMPARE(ilha.fonte.fetches.size(), 1);
        ilha.modelo.closePanel();
        ilha.em(16 * 60);
        ilha.modelo.clickItem(QStringLiteral("weather"), 10);
        QCOMPARE(ilha.fonte.fetches.size(), 2);
    }

    // Mod 57144 e 55713: a cidade digitada é procurada e fica guardada; a não encontrada diz.
    void aCidadeDigitadaFicaGuardada()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcoes.setValue(QStringLiteral("weatherPlace"), QString());
        ilha.liga();
        ilha.em(0);
        QVERIFY(ilha.fonte.fetches.isEmpty()); // sem cidade, nada (mod 102398)
        ilha.modelo.clickItem(QStringLiteral("weather"), 10);
        QVERIFY(ilha.clima->choosing());
        ilha.clima->search(QStringLiteral("Xyzzyville"));
        QVERIFY(ilha.clima->searching());
        QCOMPARE(ilha.clima->status(), QStringLiteral("Procurando…"));
        ilha.fonte.answer(falhou(1, QStringLiteral("Xyzzyville")));
        QCOMPARE(ilha.clima->status(), QStringLiteral("Cidade não encontrada"));
        QVERIFY(ilha.clima->choosing());

        ilha.clima->search(QStringLiteral(" Campinas "));
        QCOMPARE(ilha.fonte.fetches, (QStringList{"busca Xyzzyville", "busca Campinas"}));
        ilha.fonte.answer(veio(QStringLiteral("Campinas")));
        QVERIFY(!ilha.clima->choosing());
        QVERIFY(ilha.clima->status().isEmpty());
        QCOMPARE(decodeWeatherPlace(ilha.opcoes.value(QStringLiteral("weatherPlace")).toString()).name,
                 QStringLiteral("Campinas, São Paulo"));
        QCOMPARE(ilha.clima->title(), QStringLiteral("Campinas, São Paulo  19°C"));
    }

    // Mod: UsesFahrenheit (55562) e Degrees (55921): o sistema de medidas, ou a unidade escolhida.
    void celsiusOuFahrenheit()
    {
        Ilha ilha(arquivoNovo());
        ilha.liga();
        ilha.em(0);
        ilha.fonte.answer(veio());
        ilha.opcoes.setValue(QStringLiteral("islandWeatherUnit"), 2);
        QCOMPARE(ilha.clima->temperatureText(), QStringLiteral("67°"));
        QCOMPARE(ilha.clima->title(), QStringLiteral("Campinas, São Paulo  67°F"));
        ilha.opcoes.setValue(QStringLiteral("islandWeatherUnit"), 1);
        QCOMPARE(ilha.clima->temperatureText(), QStringLiteral("19°"));

        Ilha americana(arquivoNovo(), true);
        americana.liga();
        americana.em(0);
        americana.fonte.answer(veio());
        QCOMPARE(americana.clima->temperatureText(), QStringLiteral("67°"));
        americana.opcoes.setValue(QStringLiteral("islandWeatherUnit"), 1);
        QCOMPARE(americana.clima->temperatureText(), QStringLiteral("19°"));
    }

    // Mod 57479-57543 e 57622-57697: os dias com o nome, as horas do dia escolhido (as de hoje a
    // partir de agora), e os detalhes em duas linhas ou em oito cartões (islandWeatherCards).
    void oPainelMostraOsDiasAsHorasEOsDetalhes()
    {
        Ilha ilha(arquivoNovo());
        ilha.liga();
        ilha.em(0);
        ilha.fonte.answer(veio());
        QCOMPARE(nomes(ilha.clima->days(), "name"),
                 (QStringList{"Hoje", "Amanhã", "Quinta", "Sexta", "Sábado", "Domingo", "Segunda"}));
        QCOMPARE(nomes(ilha.clima->days(), "high").first(), QStringLiteral("26°"));
        QCOMPARE(ilha.clima->sunrise(), QStringLiteral("05:48"));
        QCOMPARE(ilha.clima->sunset(), QStringLiteral("18:21"));
        const QVariantList horas = ilha.clima->hours();
        QCOMPARE(horas.size(), 10); // das 14h às 23h
        QCOMPARE(nomes(horas, "when").mid(0, 3), (QStringList{"Agora", "15:00", "16:00"}));
        QCOMPARE(nomes(horas, "text").first(), QStringLiteral("24°"));
        QCOMPARE(nomes(horas, "wind").first(), QStringLiteral("19 km/h"));

        ilha.clima->chooseDay(1);
        QCOMPARE(ilha.clima->hours().size(), 24);
        QCOMPARE(nomes(ilha.clima->hours(), "when").first(), QStringLiteral("00:00"));
        QCOMPARE(nomes(ilha.clima->hours(), "icon").first(), QStringLiteral("weather-clear-night"));

        QCOMPARE(ilha.clima->detailLines(),
                 (QStringList{"Sensação de 18°  •  Parcialmente nublado  •  Umidade 64%  •  Pressão 1016 hPa",
                              "Nuvens 47%  •  Chance de chuva 12%  •  Índice UV 7,4"}));
        QVERIFY(!ilha.clima->cards());
        ilha.opcoes.setValue(QStringLiteral("islandWeatherCards"), 1);
        QVERIFY(ilha.clima->cards());
        QCOMPARE(nomes(ilha.clima->details(), "name"),
                 (QStringList{"Sensação de", "Umidade", "Vento", "Índice UV", "Chance de chuva", "Pressão", "Nuvens", "Céu"}));
        QCOMPARE(nomes(ilha.clima->details(), "value"),
                 (QStringList{"18°", "64%", "11 km/h", "7,4", "12%", "1016 hPa", "47%", "Parcialmente nublado"}));
    }

    // Mod 55788-55814: depois da meia-noite da cidade, antes da próxima busca, o dia que acabou
    // sai e as horas são as do dia novo.
    void depoisDaMeiaNoiteODiaQueAcabouSai()
    {
        Ilha ilha(arquivoNovo());
        ilha.liga();
        ilha.em(0);
        ilha.fonte.answer(veio());
        ilha.opcoes.setValue(QStringLiteral("islandWeather"), 0); // sem buscar de novo
        ilha.em(9 * 3600 + 20 * 60); // 00:05 do dia 7 na cidade
        QCOMPARE(nomes(ilha.clima->days(), "name").first(), QStringLiteral("Hoje"));
        QCOMPARE(ilha.clima->days().size(), 6);
        QCOMPARE(nomes(ilha.clima->days(), "high").first(), QStringLiteral("27°"));
        QCOMPARE(ilha.clima->hours().size(), 24);
    }

    // PillGroup::Weather (15): entre os atalhos e as atualizações, à esquerda por padrão (mod:
    // DefaultNotchSide, 42742); o clique abre o painel do clima, que sai do item.
    void oItemFicaNoLugarDoModEAbreOPainel()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcoes.setValue(QStringLiteral("islandProfiles"), 1);
        ilha.opcoes.setValue(QStringLiteral("islandMicrophone"), 0);
        ilha.liga();
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock", "weather", "profiles"}));
        ilha.modelo.clickItem(QStringLiteral("weather"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("weather"));
        ilha.opcoes.setValue(QStringLiteral("islandWeather"), 0);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock", "profiles"}));
    }
    void horaDaCidadeMantemMinutosETrocaDePrevisaoSemTrabalhoRepetido()
    {
        WeatherModel clima;
        clima.setNow(kInicio);
        clima.answer(veio());
        QSignalSpy mudou(&clima, &WeatherModel::changed);
        // O relógio geral continua a 100 ms; nenhuma mudança visível antes do minuto.
        for (int passo = 1; passo < 600; ++passo)
            clima.setNow(kInicio.addMSecs(passo * 100));
        QCOMPARE(mudou.size(), 0);
        clima.setNow(kInicio.addSecs(60));
        QCOMPARE(mudou.size(), 1);
        // Recuar o relógio também invalida o minuto calculado.
        clima.setNow(kInicio);
        QCOMPARE(mudou.size(), 2);
        auto outra = veio();
        outra.data.now = QStringLiteral("2026-10-07T00:00");
        clima.answer(outra);
        QCOMPARE(clima.days().first().toMap().value(QStringLiteral("high")).toString(), QStringLiteral("27°"));
        const int aposResposta = mudou.size();
        clima.setNow(kInicio.addMSecs(100));
        QCOMPARE(mudou.size(), aposResposta);
    }

};

ILHA_TEST_MAIN(TesteClima)
#include "teste_clima.moc"
