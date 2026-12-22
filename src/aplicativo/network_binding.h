// Liga as fontes de rede e de Bluetooth à Central de controle do modelo: o estado vai ao
// modelo ao iniciar e a cada mudança; os pedidos da Central vão às fontes. Só um gesto do
// usuário gera pedido: ligar e receber mudanças nunca escrevem nas fontes.
// Usado pelo aplicativo e pelos testes.
#pragma once

#include "fontes/bluetooth_source.h"
#include "fontes/network_source.h"
#include "modelo/island_model.h"

inline void bindNetworkSource(NetworkSource &source, IslandModel &model)
{
    ControlCenterModel *center = model.controlCenter();
    auto apply = [&source, center] { center->setNetwork(source.state()); };
    QObject::connect(&source, &NetworkSource::changed, center, apply);
    apply();
    QObject::connect(center, &ControlCenterModel::wifiEnabledRequested, &source, &NetworkSource::setWifiEnabled);
    QObject::connect(center, &ControlCenterModel::connectRequested, &source, &NetworkSource::connectTo);
    QObject::connect(center, &ControlCenterModel::disconnectRequested, &source, &NetworkSource::disconnectFrom);
    QObject::connect(center, &ControlCenterModel::forgetRequested, &source, &NetworkSource::forget);
}

inline void bindBluetoothSource(BluetoothSource &source, IslandModel &model)
{
    ControlCenterModel *center = model.controlCenter();
    auto apply = [&source, center] { center->setBluetooth(source.state()); };
    QObject::connect(&source, &BluetoothSource::changed, center, apply);
    apply();
    QObject::connect(center, &ControlCenterModel::poweredRequested, &source, &BluetoothSource::setPowered);
    QObject::connect(center, &ControlCenterModel::connectDeviceRequested, &source, &BluetoothSource::connectDevice);
    QObject::connect(center, &ControlCenterModel::disconnectDeviceRequested, &source, &BluetoothSource::disconnectDevice);
}
