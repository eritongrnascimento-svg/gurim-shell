// O clima pelo serviço gratuito Open-Meteo (open-meteo.com, sem chave), o mesmo do mod: a
// cidade pela busca dele (geocoding-api.open-meteo.com) e a previsão (api.open-meteo.com).
// Só vai à rede quando pedido (fetch), o que só acontece com a opção do clima ligada.
#pragma once

#include "weather_source.h"

class QNetworkAccessManager;
class QNetworkReply;

class OpenMeteoWeather : public WeatherSource {
    Q_OBJECT
public:
    explicit OpenMeteoWeather(QNetworkAccessManager *network, QObject *parent = nullptr);

    void fetch(const QString &search, const WeatherPlace &place, const QString &language, bool imperial) override;

private:
    struct Request {
        QString search;
        WeatherPlace place;
        QString language;
        bool imperial = false;
    };
    QNetworkReply *get(const QUrl &url);
    void start(const Request &request);
    void forecast(const Request &request, const WeatherPlace &place);
    void finish(const WeatherAnswer &answer);

    QNetworkAccessManager *m_network;
    bool m_busy = false;
    bool m_pending = false;
    Request m_next;
};
