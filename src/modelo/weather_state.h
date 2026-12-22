// O clima em valores simples: o que a fonte do clima traz do Open-Meteo e o modelo mostra
// (mod: WeatherHour, WeatherDay, WeatherData e WeatherPlace, 55484-55528).
#pragma once

#include <QList>
#include <QMetaType>
#include <QString>

struct WeatherHour {
    QString time; // a hora local da cidade, "2026-10-06T14:00"
    double temperature = 0; // °C
    int code = 0; // o código WMO do céu
    bool day = true;
    double wind = 0;
};

struct WeatherDay {
    QString date; // "2026-10-06"
    int code = 0;
    double high = 0;
    double low = 0;
};

struct WeatherData {
    bool valid = false;
    // O vento em mph (pedido assim quando o sistema usa o sistema imperial); as temperaturas
    // vêm sempre em °C.
    bool imperial = false;
    QString city;
    double temperature = 0;
    double feelsLike = 0;
    int humidity = 0;
    int code = 0;
    bool day = true;
    int clouds = 0;
    double pressure = 0;
    double wind = 0;
    int rainChance = -1; // -1: o serviço não disse
    double uv = -1;
    QString sunrise; // "2026-10-06T05:48"
    QString sunset;
    QList<WeatherHour> hours;
    QList<WeatherDay> days;
    QString now; // a hora da cidade na busca, "2026-10-06T00:45"
};

// A cidade escolhida: o nome mostrado e onde ela fica.
struct WeatherPlace {
    QString name;
    double latitude = 0;
    double longitude = 0;
};

// O resultado de um pedido. problem: 0 veio, 1 cidade não encontrada, 2 o serviço não
// respondeu (mod: WM_APP_WEATHER, 55529).
struct WeatherAnswer {
    int problem = 0;
    QString search; // a cidade digitada que foi procurada, ou vazio
    WeatherPlace place;
    WeatherData data;
};
Q_DECLARE_METATYPE(WeatherAnswer)
