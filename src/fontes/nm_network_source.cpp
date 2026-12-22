#include "nm_network_source.h"

#include <NetworkManagerQt/AccessPoint>
#include <NetworkManagerQt/Connection>
#include <NetworkManagerQt/ConnectionSettings>
#include <NetworkManagerQt/Manager>
#include <NetworkManagerQt/Settings>
#include <NetworkManagerQt/WiredDevice>
#include <NetworkManagerQt/WirelessDevice>
#include <NetworkManagerQt/WirelessSetting>

#include <QDBusPendingCallWatcher>

#include <algorithm>

namespace {

// A placa de Wi-Fi (a primeira) e a de cabo.
NetworkManager::WirelessDevice::Ptr wifiDevice()
{
    for (const NetworkManager::Device::Ptr &device : NetworkManager::networkInterfaces())
        if (device->type() == NetworkManager::Device::Wifi)
            return device.objectCast<NetworkManager::WirelessDevice>();
    return {};
}

NetworkManager::WiredDevice::Ptr wiredDevice()
{
    for (const NetworkManager::Device::Ptr &device : NetworkManager::networkInterfaces())
        if (device->type() == NetworkManager::Device::Ethernet)
            return device.objectCast<NetworkManager::WiredDevice>();
    return {};
}

// A conexão guardada de uma rede.
NetworkManager::Connection::Ptr savedConnection(const QString &ssid)
{
    for (const NetworkManager::Connection::Ptr &connection : NetworkManager::listConnections()) {
        const NetworkManager::ConnectionSettings::Ptr settings = connection->settings();
        if (settings->connectionType() != NetworkManager::ConnectionSettings::Wireless)
            continue;
        const auto wireless = settings->setting(NetworkManager::Setting::Wireless).staticCast<NetworkManager::WirelessSetting>();
        if (QString::fromUtf8(wireless->ssid()) == ssid)
            return connection;
    }
    return {};
}

bool isConnecting(NetworkManager::Device::State state)
{
    return state >= NetworkManager::Device::Preparing && state < NetworkManager::Device::Activated;
}

// Os motivos do NetworkManager agrupados nos que a Central explica.
NetworkFailure failureOf(NetworkManager::Device::StateChangeReason reason)
{
    switch (reason) {
    case NetworkManager::Device::NoSecretsReason:
    case NetworkManager::Device::AuthSupplicantDisconnectReason:
    case NetworkManager::Device::AuthSupplicantTimeoutReason:
        return NetworkFailure::WrongPassword;
    case NetworkManager::Device::SsidNotFound:
        return NetworkFailure::NotFound;
    case NetworkManager::Device::DhcpStartFailedReason:
    case NetworkManager::Device::DhcpErrorReason:
    case NetworkManager::Device::DhcpFailedReason:
    case NetworkManager::Device::ConfigUnavailableReason:
        return NetworkFailure::NoAddress;
    default:
        return NetworkFailure::Other;
    }
}

} // namespace

NmNetworkSource::NmNetworkSource(QObject *parent)
    : NetworkSource(parent)
{
    m_notify.setSingleShot(true);
    m_notify.setInterval(0);
    connect(&m_notify, &QTimer::timeout, this, &NetworkSource::changed);
    NetworkManager::Notifier *manager = NetworkManager::notifier();
    connect(manager, &NetworkManager::Notifier::wirelessEnabledChanged, this, &NmNetworkSource::notify);
    connect(manager, &NetworkManager::Notifier::wirelessHardwareEnabledChanged, this, &NmNetworkSource::notify);
    connect(manager, &NetworkManager::Notifier::serviceAppeared, this, &NmNetworkSource::watchDevices);
    connect(manager, &NetworkManager::Notifier::serviceDisappeared, this, &NmNetworkSource::notify);
    connect(manager, &NetworkManager::Notifier::deviceAdded, this, &NmNetworkSource::watchDevices);
    connect(manager, &NetworkManager::Notifier::deviceRemoved, this, &NmNetworkSource::notify);
    NetworkManager::SettingsNotifier *settings = NetworkManager::settingsNotifier();
    connect(settings, &NetworkManager::SettingsNotifier::connectionAdded, this, &NmNetworkSource::notify);
    connect(settings, &NetworkManager::SettingsNotifier::connectionRemoved, this, &NmNetworkSource::notify);
    watchDevices();
}

void NmNetworkSource::watchDevices()
{
    for (const NetworkManager::Device::Ptr &device : NetworkManager::networkInterfaces()) {
        // UniqueConnection: chamado de novo a cada placa nova.
        const auto unique = Qt::UniqueConnection;
        connect(device.data(), &NetworkManager::Device::stateChanged, this, &NmNetworkSource::deviceStateChanged, unique);
        if (const auto wired = device.objectCast<NetworkManager::WiredDevice>()) {
            connect(wired.data(), &NetworkManager::WiredDevice::carrierChanged, this, &NmNetworkSource::notify, unique);
            connect(wired.data(), &NetworkManager::WiredDevice::bitRateChanged, this, &NmNetworkSource::notify, unique);
        }
        if (const auto wifi = device.objectCast<NetworkManager::WirelessDevice>()) {
            connect(wifi.data(), &NetworkManager::WirelessDevice::networkAppeared, this, &NmNetworkSource::notify, unique);
            connect(wifi.data(), &NetworkManager::WirelessDevice::networkDisappeared, this, &NmNetworkSource::notify, unique);
            connect(wifi.data(), &NetworkManager::WirelessDevice::activeAccessPointChanged, this, &NmNetworkSource::notify, unique);
        }
    }
    notify();
}

void NmNetworkSource::deviceStateChanged(NetworkManager::Device::State state, NetworkManager::Device::State,
                                         NetworkManager::Device::StateChangeReason reason)
{
    if (state == NetworkManager::Device::Failed && !m_requested.isEmpty()) {
        m_failedNetwork = m_requested;
        m_failure = failureOf(reason);
        m_requested.clear();
        if (const NetworkManager::Connection::Ptr created = NetworkManager::findConnection(m_created))
            created->remove();
        m_created.clear();
    } else if (state == NetworkManager::Device::Activated) {
        m_requested.clear();
        m_created.clear();
    }
    notify();
}

NetworkState NmNetworkSource::state() const
{
    NetworkState state;
    if (const NetworkManager::WiredDevice::Ptr wired = wiredDevice()) {
        state.wiredAvailable = true;
        state.wiredConnected = wired->carrier() && wired->state() == NetworkManager::Device::Activated;
        // O NetworkManager dá Speed em Mb/s; a biblioteca o devolve multiplicado por 1000.
        state.wiredSpeed = wired->bitRate() / 1000;
    }
    const NetworkManager::WirelessDevice::Ptr wifi = wifiDevice();
    if (!wifi)
        return state;
    state.wifiAvailable = true;
    state.wifiEnabled = NetworkManager::isWirelessEnabled() && NetworkManager::isWirelessHardwareEnabled();
    const NetworkManager::AccessPoint::Ptr active = wifi->activeAccessPoint();
    const QString activeSsid = active ? active->ssid() : QString();
    const bool activated = wifi->state() == NetworkManager::Device::Activated;
    QStringList saved;
    for (const NetworkManager::Connection::Ptr &connection : NetworkManager::listConnections()) {
        const NetworkManager::ConnectionSettings::Ptr settings = connection->settings();
        if (settings->connectionType() == NetworkManager::ConnectionSettings::Wireless)
            saved << QString::fromUtf8(settings->setting(NetworkManager::Setting::Wireless)
                                           .staticCast<NetworkManager::WirelessSetting>()->ssid());
    }
    for (const NetworkManager::WirelessNetwork::Ptr &network : wifi->networks()) {
        const QString ssid = network->ssid();
        if (ssid.isEmpty())
            continue; // rede oculta
        const NetworkManager::AccessPoint::Ptr point = network->referenceAccessPoint();
        const bool secured = point
            && (point->capabilities().testFlag(NetworkManager::AccessPoint::Privacy) || point->wpaFlags() || point->rsnFlags());
        state.networks.append({ssid, network->signalStrength(), secured, saved.contains(ssid), activated && ssid == activeSsid});
    }
    std::sort(state.networks.begin(), state.networks.end(),
              [](const WifiNetwork &a, const WifiNetwork &b) { return a.strength > b.strength; });
    if (isConnecting(wifi->state()))
        state.connecting = !activeSsid.isEmpty() ? activeSsid : m_requested;
    state.failedNetwork = m_failedNetwork;
    state.failure = m_failure;
    return state;
}

void NmNetworkSource::setWifiEnabled(bool enabled)
{
    NetworkManager::setWirelessEnabled(enabled);
}

void NmNetworkSource::connectTo(const QString &ssid, const QString &password)
{
    const NetworkManager::WirelessDevice::Ptr wifi = wifiDevice();
    const NetworkManager::WirelessNetwork::Ptr network = wifi ? wifi->findNetwork(ssid) : nullptr;
    if (!network)
        return;
    m_requested = ssid;
    if (m_failedNetwork == ssid) {
        m_failedNetwork.clear();
        m_failure = NetworkFailure::None;
    }
    const QString point = network->referenceAccessPoint() ? network->referenceAccessPoint()->uni() : QString();
    if (const NetworkManager::Connection::Ptr saved = savedConnection(ssid); saved && password.isEmpty()) {
        NetworkManager::activateConnection(saved->path(), wifi->uni(), point);
    } else {
        // Uma conexão nova: só o SSID e, com senha, WPA pessoal; o NetworkManager completa o resto.
        NMVariantMapMap settings;
        settings[QStringLiteral("802-11-wireless")][QStringLiteral("ssid")] = ssid.toUtf8();
        if (!password.isEmpty()) {
            settings[QStringLiteral("802-11-wireless-security")][QStringLiteral("key-mgmt")] = QStringLiteral("wpa-psk");
            settings[QStringLiteral("802-11-wireless-security")][QStringLiteral("psk")] = password;
        }
        m_created.clear();
        auto *watcher = new QDBusPendingCallWatcher(NetworkManager::addAndActivateConnection(settings, wifi->uni(), point), this);
        connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, ssid] {
            const QDBusPendingReply<QDBusObjectPath, QDBusObjectPath> reply = *watcher;
            if (!reply.isError() && m_requested == ssid)
                m_created = reply.argumentAt<0>().path();
            watcher->deleteLater();
        });
    }
    notify();
}

void NmNetworkSource::disconnectFrom(const QString &ssid)
{
    const NetworkManager::WirelessDevice::Ptr wifi = wifiDevice();
    const NetworkManager::AccessPoint::Ptr active = wifi ? wifi->activeAccessPoint() : nullptr;
    if (active && active->ssid() == ssid)
        wifi->disconnectInterface();
}

void NmNetworkSource::forget(const QString &ssid)
{
    if (const NetworkManager::Connection::Ptr saved = savedConnection(ssid))
        saved->remove();
}
