// Fonte do clima (mod: WeatherThreadProc, 55654): procura uma cidade digitada e traz a
// previsão de um lugar. Uma só para todas as ilhas (mod: a ilha principal mede e conta às
// outras, 102331); só é chamada com a opção do clima ligada.
#pragma once

#include "modelo/weather_state.h"

#include <QObject>

class WeatherSource : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;

    // Procura `search` (se não vazio) e traz a previsão do lugar achado; sem busca, a de
    // `place`. `language`: o código do idioma da ilha, para achar a cidade pelo nome nele.
    // `imperial`: o vento em mph. Um pedido de cada vez: outro sem busca enquanto um está em
    // curso é deixado de lado; uma busca espera e vai em seguida (mod: 102379-102385).
    virtual void fetch(const QString &search, const WeatherPlace &place, const QString &language, bool imperial) = 0;

signals:
    void answered(const WeatherAnswer &answer);
};
