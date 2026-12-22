// Fonte do sistema: o Bluetooth. Os dispositivos pareados, conectar e desconectar, ligar e
// desligar o adaptador. Usada pela Central de controle.
#pragma once

#include "modelo/bluetooth_state.h"

#include <QObject>

class BluetoothSource : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;

    virtual BluetoothState state() const = 0;

    virtual void setPowered(bool powered) = 0;
    virtual void connectDevice(const QString &address) = 0;
    virtual void disconnectDevice(const QString &address) = 0;

signals:
    void changed();
};
