// A fonte de rede de verdade: o NetworkManager, pela KF6NetworkManagerQt, no barramento do
// sistema. Testada contra um NetworkManager simulado (tests/adaptadores).
#pragma once

#include "network_source.h"

#include <NetworkManagerQt/Device>

#include <QTimer>

class NmNetworkSource : public NetworkSource {
    Q_OBJECT
public:
    explicit NmNetworkSource(QObject *parent = nullptr);

    NetworkState state() const override;
    void setWifiEnabled(bool enabled) override;
    void connectTo(const QString &ssid, const QString &password) override;
    void disconnectFrom(const QString &ssid) override;
    void forget(const QString &ssid) override;

private:
    // Acompanha os sinais de cada placa e de cada rede (as que chegam depois também).
    void watchDevices();
    void notify() { m_notify.start(); }
    void deviceStateChanged(NetworkManager::Device::State state, NetworkManager::Device::State old,
                            NetworkManager::Device::StateChangeReason reason);
    // A rede pedida por último, e o resultado da tentativa.
    QString m_requested;
    QString m_failedNetwork;
    NetworkFailure m_failure = NetworkFailure::None;
    // A conexão criada para a rede pedida com senha: apagada se a tentativa falhar, para a
    // senha errada não ficar guardada (como fazem o nmcli e o miniaplicativo do Plasma).
    QString m_created;
    // Várias mudanças do NetworkManager de uma vez viram um só aviso.
    QTimer m_notify;
};
