#include "open_meteo_weather.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QUrlQuery>

namespace {

// O corpo de uma resposta 200 como objeto JSON; vazio em qualquer outro caso.
QJsonObject json(QNetworkReply *reply)
{
    if (reply->error() != QNetworkReply::NoError
        || reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 200)
        return {};
    // Uma previsão de 7 dias tem poucas dezenas de KB.
    return QJsonDocument::fromJson(reply->read(4 * 1024 * 1024)).object();
}

QString coordinate(double value)
{
    return QString::number(value, 'f', 4); // mod: "%.4f" (55717)
}

// Mod: 55736-55775.
WeatherData parse(const QJsonObject &forecast, const QString &city, bool imperial)
{
    WeatherData data;
    const QJsonObject now = forecast.value(QLatin1String("current")).toObject();
    auto number = [](const QJsonObject &o, const char *key, double fallback = 0) {
        return o.value(QLatin1String(key)).toDouble(fallback);
    };
    data.valid = true;
    data.imperial = imperial;
    data.city = city;
    data.temperature = number(now, "temperature_2m");
    data.feelsLike = number(now, "apparent_temperature");
    data.humidity = int(number(now, "relative_humidity_2m"));
    data.code = int(number(now, "weather_code"));
    data.day = number(now, "is_day", 1) != 0;
    data.clouds = int(number(now, "cloud_cover"));
    data.pressure = number(now, "pressure_msl");
    data.wind = number(now, "wind_speed_10m");
    data.now = now.value(QLatin1String("time")).toString();
    const QJsonObject hourly = forecast.value(QLatin1String("hourly")).toObject();
    auto at = [](const QJsonObject &o, const char *key, qsizetype i) {
        return o.value(QLatin1String(key)).toArray().at(i);
    };
    const qsizetype hours = hourly.value(QLatin1String("time")).toArray().size();
    for (qsizetype i = 0; i < hours; ++i) {
        WeatherHour hour;
        hour.time = at(hourly, "time", i).toString();
        hour.temperature = at(hourly, "temperature_2m", i).toDouble();
        hour.code = at(hourly, "weather_code", i).toInt();
        hour.day = at(hourly, "is_day", i).toDouble(1) != 0;
        hour.wind = at(hourly, "wind_speed_10m", i).toDouble();
        data.hours.append(hour);
    }
    const QJsonObject daily = forecast.value(QLatin1String("daily")).toObject();
    const qsizetype days = daily.value(QLatin1String("time")).toArray().size();
    for (qsizetype i = 0; i < days; ++i) {
        WeatherDay day;
        day.date = at(daily, "time", i).toString();
        day.code = at(daily, "weather_code", i).toInt();
        day.high = at(daily, "temperature_2m_max", i).toDouble();
        day.low = at(daily, "temperature_2m_min", i).toDouble();
        data.days.append(day);
    }
    if (days > 0) {
        data.sunrise = at(daily, "sunrise", 0).toString();
        data.sunset = at(daily, "sunset", 0).toString();
        data.uv = at(daily, "uv_index_max", 0).toDouble(-1);
        data.rainChance = int(at(daily, "precipitation_probability_max", 0).toDouble(-1));
    }
    return data;
}

} // namespace

OpenMeteoWeather::OpenMeteoWeather(QNetworkAccessManager *network, QObject *parent)
    : WeatherSource(parent), m_network(network)
{
}

QNetworkReply *OpenMeteoWeather::get(const QUrl &url)
{
    QNetworkRequest request(url);
    // Um pedido simples: nada sobre o usuário ou a máquina vai junto (como os ícones).
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("ilha"));
    request.setTransferTimeout(15000);
    return m_network->get(request);
}

void OpenMeteoWeather::fetch(const QString &search, const WeatherPlace &place, const QString &language, bool imperial)
{
    const Request request{search, place, language, imperial};
    if (!m_busy) {
        start(request);
    } else if (!search.isEmpty()) {
        // Mod 102381: a cidade digitada enquanto outro pedido está em curso vai em seguida.
        m_next = request;
        m_pending = true;
    }
}

void OpenMeteoWeather::start(const Request &request)
{
    m_busy = true;
    if (request.search.isEmpty()) {
        forecast(request, request.place);
        return;
    }
    // Mod 55686-55713: no idioma da ilha, a primeira cidade achada, com o estado no nome.
    QUrl url(QStringLiteral("https://geocoding-api.open-meteo.com/v1/search"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("count"), QStringLiteral("1"));
    query.addQueryItem(QStringLiteral("format"), QStringLiteral("json"));
    query.addQueryItem(QStringLiteral("language"), request.language);
    query.addQueryItem(QStringLiteral("name"), request.search);
    url.setQuery(query);
    QNetworkReply *reply = get(url);
    connect(reply, &QNetworkReply::finished, this, [this, reply, request] {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError
            || reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 200) {
            finish({2, request.search, {}, {}});
            return;
        }
        const QJsonObject city = json(reply).value(QLatin1String("results")).toArray().first().toObject();
        if (city.isEmpty()) {
            finish({1, request.search, {}, {}});
            return;
        }
        WeatherPlace place;
        place.name = city.value(QLatin1String("name")).toString();
        const QString state = city.value(QLatin1String("admin1")).toString();
        if (!state.isEmpty() && state != place.name)
            place.name += QStringLiteral(", ") + state;
        place.latitude = city.value(QLatin1String("latitude")).toDouble();
        place.longitude = city.value(QLatin1String("longitude")).toDouble();
        forecast(request, place);
    });
}

// Mod 55715-55735.
void OpenMeteoWeather::forecast(const Request &request, const WeatherPlace &place)
{
    QUrl url(QStringLiteral("https://api.open-meteo.com/v1/forecast"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("latitude"), coordinate(place.latitude));
    query.addQueryItem(QStringLiteral("longitude"), coordinate(place.longitude));
    query.addQueryItem(QStringLiteral("current"),
                       QStringLiteral("temperature_2m,apparent_temperature,relative_humidity_2m,weather_code,"
                                      "cloud_cover,pressure_msl,wind_speed_10m,is_day"));
    query.addQueryItem(QStringLiteral("hourly"), QStringLiteral("temperature_2m,weather_code,wind_speed_10m,is_day"));
    query.addQueryItem(QStringLiteral("daily"),
                       QStringLiteral("weather_code,temperature_2m_max,temperature_2m_min,sunrise,sunset,"
                                      "uv_index_max,precipitation_probability_max"));
    query.addQueryItem(QStringLiteral("timezone"), QStringLiteral("auto"));
    query.addQueryItem(QStringLiteral("forecast_days"), QStringLiteral("7"));
    if (request.imperial)
        query.addQueryItem(QStringLiteral("wind_speed_unit"), QStringLiteral("mph"));
    url.setQuery(query);
    QNetworkReply *reply = get(url);
    connect(reply, &QNetworkReply::finished, this, [this, reply, request, place] {
        reply->deleteLater();
        const QJsonObject forecast = json(reply);
        if (!forecast.value(QLatin1String("current")).isObject()) {
            finish({2, request.search, place, {}});
            return;
        }
        finish({0, request.search, place, parse(forecast, place.name, request.imperial)});
    });
}

void OpenMeteoWeather::finish(const WeatherAnswer &answer)
{
    m_busy = false;
    emit answered(answer);
    if (m_pending && !m_busy) {
        m_pending = false;
        start(m_next);
    }
}
