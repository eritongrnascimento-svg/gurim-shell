// A fonte de Bluetooth de verdade: o BlueZ, pela KF6BluezQt, no barramento do sistema.
// Liga e desliga pelo Powered do adaptador; nunca mexe no rfkill (/dev/rfkill), que fica fora
// do alcance dos testes. Testada contra um BlueZ simulado (tests/adaptadores).
#pragma once

#include "bluetooth_source.h"

#include <QSet>
#include <QTimer>

namespace BluezQt {
class Manager;
}

class BluezBluetoothSource : public BluetoothSource {
    Q_OBJECT
public:
    explicit BluezBluetoothSource(QObject *parent = nullptr);

    BluetoothState state() const override;
    void setPowered(bool powered) override;
    void connectDevice(const QString &address) override;
    void disconnectDevice(const QString &address) override;

private:
    BluezQt::Manager *m_manager;
    // Os dispositivos com um pedido de conectar ainda sem resposta.
    QSet<QString> m_connecting;
    // Várias mudanças do BlueZ de uma vez viram um só aviso.
    QTimer m_notify;
};
