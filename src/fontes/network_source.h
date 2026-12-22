// Fonte do sistema: as redes. O Wi-Fi (as redes ao alcance, conectar, esquecer, ligar e
// desligar) e o cabo de rede. Usada pela Central de controle.
#pragma once

#include "modelo/network_state.h"

#include <QObject>

class NetworkSource : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;

    virtual NetworkState state() const = 0;

    virtual void setWifiEnabled(bool enabled) = 0;
    // Senha vazia: uma rede aberta ou já guardada.
    virtual void connectTo(const QString &ssid, const QString &password) = 0;
    virtual void disconnectFrom(const QString &ssid) = 0;
    // Apaga a conexão guardada da rede.
    virtual void forget(const QString &ssid) = 0;

signals:
    void changed();
};
