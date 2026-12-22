// O estado do Bluetooth, em valores simples: o que a fonte de Bluetooth informa e a Central
// de controle mostra.
#pragma once

#include <QList>
#include <QString>

// Um dispositivo pareado.
struct BluetoothDevice {
    QString address;
    QString name;
    QString icon;       // nome de ícone do tema que o BlueZ informa ("audio-headphones"...)
    bool audio = false; // fones ou caixas de som: um clique conecta
    bool connected = false;
    bool connecting = false;
    bool operator==(const BluetoothDevice &) const = default;
};

struct BluetoothState {
    bool available = false; // há um adaptador de Bluetooth
    bool powered = false;
    QList<BluetoothDevice> devices;
    bool operator==(const BluetoothState &) const = default;
};
