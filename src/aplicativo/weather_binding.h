// Liga o clima de uma ilha à fonte do clima, que é uma só para todas: o pedido do modelo vai à
// fonte com a cidade guardada (weatherPlace), e a resposta volta a cada ilha; a cidade achada
// por uma busca fica guardada. Usado pelo aplicativo e pelos testes.
#pragma once

#include "armazenamento/settings_store.h"
#include "fontes/weather_source.h"
#include "modelo/island_model.h"

// "nome\tlatitude\tlongitude" (mod: SaveWeatherPlace, 55545, com "%.5f").
inline QString encodeWeatherPlace(const WeatherPlace &place)
{
    return place.name + QLatin1Char('\t') + QString::number(place.latitude, 'f', 5) + QLatin1Char('\t')
        + QString::number(place.longitude, 'f', 5);
}

inline WeatherPlace decodeWeatherPlace(const QString &text)
{
    const QStringList parts = text.split(QLatin1Char('\t'));
    if (parts.size() != 3)
        return {};
    return {parts[0], parts[1].toDouble(), parts[2].toDouble()};
}

// `store`: as configurações da ilha principal, onde fica a cidade. `language`: o código do
// idioma da ilha. `imperial`: o sistema de medidas do sistema.
inline void bindWeather(SettingsStore &store, WeatherSource &source, IslandModel &model, const QString &language,
                        bool imperial)
{
    WeatherModel *weather = model.weather();
    weather->setSystemImperial(imperial);
    QObject::connect(weather, &WeatherModel::fetchRequested, &source,
                     [&store, &source, language, imperial](const QString &search) {
                         const WeatherPlace place = decodeWeatherPlace(store.value(QStringLiteral("weatherPlace")).toString());
                         // Mod 102398: nada sem uma cidade.
                         if (search.isEmpty() && place.name.isEmpty())
                             return;
                         source.fetch(search, place, language, imperial);
                     });
    QObject::connect(&source, &WeatherSource::answered, weather, [&store, weather](const WeatherAnswer &answer) {
        if (answer.problem == 0 && !answer.search.isEmpty())
            store.setValue(QStringLiteral("weatherPlace"), encodeWeatherPlace(answer.place));
        weather->answer(answer);
    });
}
