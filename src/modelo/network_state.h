// O estado das redes, em valores simples: o que a fonte de rede informa e a Central de
// controle mostra.
#pragma once

#include <QList>
#include <QString>

struct WifiNetwork {
    QString ssid;
    int strength = 0;    // o sinal, de 0 a 100
    bool secured = false; // pede senha
    bool known = false;   // há uma conexão guardada para ela (dá para esquecer)
    bool connected = false;
    bool operator==(const WifiNetwork &) const = default;
};

// Por que a última tentativa de conectar falhou.
enum class NetworkFailure { None, WrongPassword, NotFound, NoAddress, Other };

struct NetworkState {
    bool wifiAvailable = false; // há um adaptador de Wi-Fi
    bool wifiEnabled = false;
    QList<WifiNetwork> networks; // as redes ao alcance, a mais forte primeiro
    QString connecting;          // a rede a que se está conectando, ou nada
    QString failedNetwork;       // a rede da última falha, e o motivo
    NetworkFailure failure = NetworkFailure::None;
    // O cabo de rede: há uma placa de rede com fio; o cabo está ligado; a velocidade em Mb/s.
    bool wiredAvailable = false;
    bool wiredConnected = false;
    int wiredSpeed = 0;
    bool operator==(const NetworkState &) const = default;
};
