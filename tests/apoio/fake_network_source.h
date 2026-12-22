// Substitutos das fontes de rede e de Bluetooth: guardam o estado, anotam cada escrita e só
// mudam o estado quando o teste manda. Nenhum teste fala com o NetworkManager nem com o
// BlueZ de verdade por eles.
#pragma once

#include "fontes/bluetooth_source.h"
#include "fontes/network_source.h"

#include <QStringList>

class FakeNetworkSource : public NetworkSource {
public:
    FakeNetworkSource()
    {
        m_state.wifiAvailable = true;
        m_state.wifiEnabled = true;
        m_state.networks = {{QStringLiteral("Casa"), 90, true, true, true},
                            {QStringLiteral("Vizinho"), 60, true, false, false},
                            {QStringLiteral("Café aberto"), 30, false, false, false},
                            {QStringLiteral("Trabalho"), 10, true, true, false}};
        m_state.wiredAvailable = true;
    }

    NetworkState state() const override { return m_state; }
    // Cada escrita pedida, na ordem: "wi-fi 0", "conectar Vizinho segredo", "esquecer Casa"...
    QStringList writes;

    // O sistema mudou por fora da ilha.
    void set(const NetworkState &state)
    {
        m_state = state;
        emit changed();
    }

    void setWifiEnabled(bool enabled) override { writes << QStringLiteral("wi-fi %1").arg(enabled); }
    void connectTo(const QString &ssid, const QString &password) override
    {
        writes << QStringLiteral("conectar %1 %2").arg(ssid, password).trimmed();
    }
    void disconnectFrom(const QString &ssid) override { writes << QStringLiteral("desconectar %1").arg(ssid); }
    void forget(const QString &ssid) override { writes << QStringLiteral("esquecer %1").arg(ssid); }

private:
    NetworkState m_state;
};

class FakeBluetoothSource : public BluetoothSource {
public:
    FakeBluetoothSource()
    {
        m_state.available = true;
        m_state.powered = true;
        m_state.devices = {{QStringLiteral("AA:01"), QStringLiteral("Fones"), QStringLiteral("audio-headphones"), true, true},
                           {QStringLiteral("AA:02"), QStringLiteral("Caixa da sala"), QStringLiteral("audio-speakers"), true, false},
                           {QStringLiteral("AA:03"), QStringLiteral("Teclado"), QStringLiteral("input-keyboard"), false, false}};
    }

    BluetoothState state() const override { return m_state; }
    QStringList writes;

    void set(const BluetoothState &state)
    {
        m_state = state;
        emit changed();
    }

    void setPowered(bool powered) override { writes << QStringLiteral("bluetooth %1").arg(powered); }
    void connectDevice(const QString &address) override { writes << QStringLiteral("conectar %1").arg(address); }
    void disconnectDevice(const QString &address) override { writes << QStringLiteral("desconectar %1").arg(address); }

private:
    BluetoothState m_state;
};
