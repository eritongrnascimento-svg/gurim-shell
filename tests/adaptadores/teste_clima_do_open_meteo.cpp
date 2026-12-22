// O clima pelo Open-Meteo (mod: WeatherThreadProc, 55654): a cidade pela busca do próprio
// serviço (55692) e a previsão (55721), lidas das respostas gravadas em dados/. Nenhum pedido
// sai da máquina: a rede de teste leva tudo ao servidor local.
#include "apoio/fake_http_server.h"
#include "apoio/rede_de_teste.h"
#include "apoio/teste.h"
#include "fontes/open_meteo_weather.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QUrlQuery>

namespace {
QByteArray gravada(const char *nome)
{
    QFile arquivo(QStringLiteral(DADOS "/") + QLatin1String(nome));
    if (!arquivo.open(QIODevice::ReadOnly))
        qFatal("falta a resposta gravada %s", nome);
    return arquivo.readAll();
}
const QString kBusca = QStringLiteral("/v1/search");
const QString kPrevisao = QStringLiteral("/v1/forecast");
} // namespace

class TesteClimaDoOpenMeteo : public QObject {
    Q_OBJECT

    struct Cena {
        FakeHttpServer servidor;
        RedeDeTeste rede;
        OpenMeteoWeather clima{&rede};
        QSignalSpy respostas{&clima, &WeatherSource::answered};
        Cena()
        {
            rede.servidor = QUrl(servidor.url());
            servidor.bodies.insert(kBusca, gravada("open-meteo-busca.json"));
            servidor.bodies.insert(kPrevisao, gravada("open-meteo-previsao.json"));
        }
        WeatherAnswer resposta()
        {
            if (respostas.isEmpty() && !respostas.wait(5000))
                qFatal("o clima não respondeu");
            return respostas.takeFirst().first().value<WeatherAnswer>();
        }
        QUrlQuery consulta(int i) const { return QUrlQuery(servidor.paths.value(i).section(QLatin1Char('?'), 1)); }
    };

private slots:
    // 55692 e 55706-55713: a cidade no idioma da ilha, o nome com o estado, e depois a previsão
    // nesse lugar com os campos que o mod lê (55722-55728).
    void aCidadeDigitadaEAchadaEAPrevisaoVemDela()
    {
        Cena cena;
        cena.clima.fetch(QStringLiteral("Campinas"), {}, QStringLiteral("pt"), false);
        const WeatherAnswer r = cena.resposta();
        QCOMPARE(r.problem, 0);
        QCOMPARE(r.search, QStringLiteral("Campinas"));
        QCOMPARE(r.place.name, QStringLiteral("Campinas, São Paulo"));
        QCOMPARE(r.place.latitude, -22.90556);
        QCOMPARE(r.place.longitude, -47.06083);

        QCOMPARE(cena.servidor.paths.size(), 2);
        QVERIFY(cena.servidor.paths[0].startsWith(kBusca));
        const QUrlQuery busca = cena.consulta(0);
        QCOMPARE(busca.queryItemValue(QStringLiteral("name")), QStringLiteral("Campinas"));
        QCOMPARE(busca.queryItemValue(QStringLiteral("language")), QStringLiteral("pt"));
        QCOMPARE(busca.queryItemValue(QStringLiteral("count")), QStringLiteral("1"));
        QVERIFY(cena.servidor.paths[1].startsWith(kPrevisao));
        const QUrlQuery previsao = cena.consulta(1);
        QCOMPARE(previsao.queryItemValue(QStringLiteral("latitude")), QStringLiteral("-22.9056"));
        QCOMPARE(previsao.queryItemValue(QStringLiteral("longitude")), QStringLiteral("-47.0608"));
        QCOMPARE(previsao.queryItemValue(QStringLiteral("forecast_days")), QStringLiteral("7"));
        QCOMPARE(previsao.queryItemValue(QStringLiteral("timezone")), QStringLiteral("auto"));
        QVERIFY(previsao.queryItemValue(QStringLiteral("current")).contains(QStringLiteral("apparent_temperature")));
        QVERIFY(previsao.queryItemValue(QStringLiteral("daily")).contains(QStringLiteral("precipitation_probability_max")));
        QVERIFY(!previsao.hasQueryItem(QStringLiteral("wind_speed_unit")));

        // 55736-55775: o agora, as horas e os dias.
        const WeatherData &d = r.data;
        QVERIFY(d.valid);
        QCOMPARE(d.city, QStringLiteral("Campinas, São Paulo"));
        QCOMPARE(d.temperature, 19.4);
        QCOMPARE(d.feelsLike, 18.2);
        QCOMPARE(d.humidity, 64);
        QCOMPARE(d.code, 2);
        QVERIFY(d.day);
        QCOMPARE(d.clouds, 47);
        QCOMPARE(d.pressure, 1016.3);
        QCOMPARE(d.wind, 11.2);
        QCOMPARE(d.now, QStringLiteral("2026-10-06T14:45"));
        QCOMPARE(d.hours.size(), 7 * 24);
        QCOMPARE(d.hours[3].time, QStringLiteral("2026-10-06T03:00"));
        QVERIFY(!d.hours[3].day);
        QCOMPARE(d.days.size(), 7);
        QCOMPARE(d.days[1].date, QStringLiteral("2026-10-07"));
        QCOMPARE(d.days[1].code, 61);
        QCOMPARE(d.days[1].high, 20.4);
        QCOMPARE(d.days[1].low, 15.0);
        QCOMPARE(d.sunrise, QStringLiteral("2026-10-06T05:48"));
        QCOMPARE(d.sunset, QStringLiteral("2026-10-06T18:21"));
        QCOMPARE(d.uv, 7.35);
        QCOMPARE(d.rainChance, 12);
        QVERIFY(!d.imperial);
    }

    // Sem busca, a previsão do lugar guardado; no sistema imperial, o vento em mph (55728).
    void semBuscaVemAPrevisaoDoLugarGuardado()
    {
        Cena cena;
        cena.clima.fetch({}, {QStringLiteral("Lisboa"), 38.71667, -9.13333}, QStringLiteral("pt"), true);
        const WeatherAnswer r = cena.resposta();
        QCOMPARE(r.problem, 0);
        QCOMPARE(r.data.city, QStringLiteral("Lisboa"));
        QVERIFY(r.data.imperial);
        QCOMPARE(cena.servidor.paths.size(), 1);
        QCOMPARE(cena.consulta(0).queryItemValue(QStringLiteral("latitude")), QStringLiteral("38.7167"));
        QCOMPARE(cena.consulta(0).queryItemValue(QStringLiteral("wind_speed_unit")), QStringLiteral("mph"));
    }

    // 55701-55704: a busca sem resultado é "cidade não encontrada", sem pedir a previsão.
    void cidadeQueNaoExiste()
    {
        Cena cena;
        cena.servidor.bodies.insert(kBusca, gravada("open-meteo-busca-vazia.json"));
        cena.clima.fetch(QStringLiteral("Xyzzyville"), {}, QStringLiteral("en"), false);
        QCOMPARE(cena.resposta().problem, 1);
        QCOMPARE(cena.servidor.paths.size(), 1);
    }

    // 55695-55699 e 55729-55734: um erro do serviço, ou uma resposta sem "current", é "o serviço
    // não respondeu".
    void oServicoQueNaoResponde()
    {
        Cena cena;
        cena.servidor.status = 500;
        cena.servidor.bodies.clear();
        cena.clima.fetch({}, {QStringLiteral("Lisboa"), 38.7, -9.1}, QStringLiteral("pt"), false);
        QCOMPARE(cena.resposta().problem, 2);

        Cena semAgora;
        semAgora.servidor.bodies.insert(kPrevisao, QByteArray("{\"hourly\":{}}"));
        semAgora.clima.fetch({}, {QStringLiteral("Lisboa"), 38.7, -9.1}, QStringLiteral("pt"), false);
        QCOMPARE(semAgora.resposta().problem, 2);
    }

    // 55772-55774: o UV e a chance de chuva que o serviço não dá (null) ficam -1.
    void uvEChuvaQueFaltam()
    {
        Cena cena;
        QJsonObject previsao = QJsonDocument::fromJson(gravada("open-meteo-previsao.json")).object();
        QJsonObject diario = previsao.value(QStringLiteral("daily")).toObject();
        diario.insert(QStringLiteral("uv_index_max"), QJsonArray{QJsonValue::Null});
        diario.insert(QStringLiteral("precipitation_probability_max"), QJsonArray{QJsonValue::Null});
        previsao.insert(QStringLiteral("daily"), diario);
        cena.servidor.bodies.insert(kPrevisao, QJsonDocument(previsao).toJson());
        cena.clima.fetch({}, {QStringLiteral("Lisboa"), 38.7, -9.1}, QStringLiteral("pt"), false);
        const WeatherAnswer r = cena.resposta();
        QCOMPARE(r.problem, 0);
        QCOMPARE(r.data.uv, -1.0);
        QCOMPARE(r.data.rainChance, -1);
    }

    // 102379-102385: outro pedido sem busca enquanto um está em curso fica de lado; uma busca
    // espera e vai em seguida.
    void umPedidoDeCadaVez()
    {
        Cena cena;
        const WeatherPlace lisboa{QStringLiteral("Lisboa"), 38.7, -9.1};
        cena.clima.fetch({}, lisboa, QStringLiteral("pt"), false);
        cena.clima.fetch({}, lisboa, QStringLiteral("pt"), false);
        cena.clima.fetch(QStringLiteral("Campinas"), {}, QStringLiteral("pt"), false);
        QCOMPARE(cena.resposta().data.city, QStringLiteral("Lisboa"));
        QCOMPARE(cena.resposta().data.city, QStringLiteral("Campinas, São Paulo"));
        QTest::qWait(200);
        QVERIFY(cena.respostas.isEmpty());
        QCOMPARE(cena.servidor.paths.size(), 3);
    }
};

ILHA_TEST_MAIN(TesteClimaDoOpenMeteo)
#include "teste_clima_do_open_meteo.moc"
