// Uma fonte do clima de mentira: anota os pedidos e responde quando o teste manda.
#pragma once

#include "fontes/weather_source.h"

#include <QStringList>

class FakeWeatherSource : public WeatherSource {
public:
    // Um pedido por linha: "busca Campinas" ou "lugar Lisboa".
    QStringList fetches;

    void fetch(const QString &search, const WeatherPlace &place, const QString &, bool) override
    {
        fetches << (search.isEmpty() ? QStringLiteral("lugar ") + place.name : QStringLiteral("busca ") + search);
    }
    void answer(const WeatherAnswer &answer) { emit answered(answer); }
};
