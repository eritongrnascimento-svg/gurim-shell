#include "bluez_bluetooth_source.h"

#include <BluezQt/Adapter>
#include <BluezQt/Device>
#include <BluezQt/InitManagerJob>
#include <BluezQt/Manager>
#include <BluezQt/PendingCall>

BluezBluetoothSource::BluezBluetoothSource(QObject *parent)
    : BluetoothSource(parent)
    , m_manager(new BluezQt::Manager(this))
{
    m_notify.setSingleShot(true);
    m_notify.setInterval(0);
    connect(&m_notify, &QTimer::timeout, this, &BluetoothSource::changed);
    const auto notify = [this] { m_notify.start(); };
    connect(m_manager, &BluezQt::Manager::adapterAdded, this, notify);
    connect(m_manager, &BluezQt::Manager::adapterRemoved, this, notify);
    connect(m_manager, &BluezQt::Manager::adapterChanged, this, notify);
    connect(m_manager, &BluezQt::Manager::deviceAdded, this, notify);
    connect(m_manager, &BluezQt::Manager::deviceRemoved, this, notify);
    connect(m_manager, &BluezQt::Manager::deviceChanged, this, notify);
    connect(m_manager, &BluezQt::Manager::usableAdapterChanged, this, notify);
    connect(m_manager, &BluezQt::Manager::operationalChanged, this, notify);
    BluezQt::InitManagerJob *job = m_manager->init();
    connect(job, &BluezQt::InitManagerJob::result, this, notify);
    job->start();
}

// O adaptador em uso (ligado), ou o primeiro.
static BluezQt::AdapterPtr adapterOf(const BluezQt::Manager *manager)
{
    if (!manager->isOperational())
        return nullptr;
    if (BluezQt::AdapterPtr usable = manager->usableAdapter())
        return usable;
    return manager->adapters().value(0);
}

BluetoothState BluezBluetoothSource::state() const
{
    BluetoothState state;
    const BluezQt::AdapterPtr adapter = adapterOf(m_manager);
    if (!adapter)
        return state;
    state.available = true;
    state.powered = adapter->isPowered();
    for (const BluezQt::DevicePtr &device : adapter->devices()) {
        if (!device->isPaired())
            continue;
        const BluezQt::Device::Type type = device->type();
        state.devices.append({device->address(), device->name(), device->icon(),
                              type == BluezQt::Device::Headset || type == BluezQt::Device::Headphones
                                  || type == BluezQt::Device::AudioVideo,
                              device->isConnected(),
                              !device->isConnected() && m_connecting.contains(device->address())});
    }
    return state;
}

void BluezBluetoothSource::setPowered(bool powered)
{
    if (const BluezQt::AdapterPtr adapter = adapterOf(m_manager))
        adapter->setPowered(powered);
}

void BluezBluetoothSource::connectDevice(const QString &address)
{
    const BluezQt::DevicePtr device = m_manager->deviceForAddress(address);
    if (!device)
        return;
    m_connecting.insert(address);
    m_notify.start();
    BluezQt::PendingCall *call = device->connectToDevice();
    connect(call, &BluezQt::PendingCall::finished, this, [this, address] {
        m_connecting.remove(address);
        m_notify.start();
    });
}

void BluezBluetoothSource::disconnectDevice(const QString &address)
{
    if (const BluezQt::DevicePtr device = m_manager->deviceForAddress(address))
        device->disconnectFromDevice();
}
