#include "upower_power_source.h"

#include "dbus_calls.h"

#include <QDBusArgument>
#include <QDBusMetaType>
#include <QDBusVariant>

using namespace DBusCalls;

namespace {
const QString kUPower = QStringLiteral("org.freedesktop.UPower");
const QString kDisplayDevice = QStringLiteral("/org/freedesktop/UPower/devices/DisplayDevice");
const QString kDevice = QStringLiteral("org.freedesktop.UPower.Device");
const QString kProfiles = QStringLiteral("org.freedesktop.UPower.PowerProfiles");
const QString kProfilesPath = QStringLiteral("/org/freedesktop/UPower/PowerProfiles");
const QString kLegacy = QStringLiteral("net.hadess.PowerProfiles");
const QString kLegacyPath = QStringLiteral("/net/hadess/PowerProfiles");
// UPower Device.State no carregador: carregando, cheia, segurada pelo limite de carga.
bool pluggedIn(uint state)
{
    return state == 1 || state == 4 || state == 5;
}

// Profiles é aa{sv}: chega como QDBusArgument dentro do mapa de propriedades.
QStringList profileNames(const QVariant &value)
{
    QList<QVariantMap> profiles;
    if (value.canConvert<QDBusArgument>())
        value.value<QDBusArgument>() >> profiles;
    else
        profiles = qdbus_cast<QList<QVariantMap>>(value);
    QStringList names;
    for (const QVariantMap &profile : std::as_const(profiles))
        names << profile.value(QStringLiteral("Profile")).toString();
    return names;
}
} // namespace

UPowerPowerSource::UPowerPowerSource(QObject *parent)
    : PowerSource(parent)
    , m_bus(QDBusConnection::systemBus())
{
    qDBusRegisterMetaType<QList<QVariantMap>>();
    watch(m_bus, kUPower, kDisplayDevice, this, SLOT(reloadBattery()));
    watch(m_bus, kProfiles, kProfilesPath, this, SLOT(reloadProfiles()));
    watch(m_bus, kLegacy, kLegacyPath, this, SLOT(reloadProfiles()));
    reloadBattery();
    reloadProfiles();
}

void UPowerPowerSource::update(const PowerState &state)
{
    if (state == m_state)
        return;
    m_state = state;
    emit changed();
}

void UPowerPowerSource::reloadBattery()
{
    getAll(m_bus, kUPower, kDisplayDevice, kDevice, this, [this](bool, const QVariantMap &device) {
        PowerState state = m_state;
        state.battery = device.value(QStringLiteral("IsPresent")).toBool();
        state.percent = state.battery ? device.value(QStringLiteral("Percentage")).toDouble() : 0;
        state.charging = state.battery && pluggedIn(device.value(QStringLiteral("State")).toUInt());
        state.chargingNow = state.battery && device.value(QStringLiteral("State")).toUInt() == 1;
        update(state);
    });
}

void UPowerPowerSource::reloadProfiles()
{
    // O nome novo primeiro; sem ele, o antigo.
    auto apply = [this](bool legacy, const QVariantMap &properties) {
        m_legacyProfiles = legacy;
        PowerState state = m_state;
        state.profiles = profileNames(properties.value(QStringLiteral("Profiles")));
        state.profile = properties.value(QStringLiteral("ActiveProfile")).toString();
        update(state);
    };
    getAll(m_bus, kProfiles, kProfilesPath, kProfiles, this, [this, apply](bool ok, const QVariantMap &properties) {
        if (ok) {
            apply(false, properties);
            return;
        }
        getAll(m_bus, kLegacy, kLegacyPath, kLegacy, this,
               [apply](bool, const QVariantMap &legacy) { apply(true, legacy); });
    });
}

void UPowerPowerSource::setProfile(const QString &profile)
{
    if (!m_state.profiles.contains(profile))
        return;
    call(m_bus, m_legacyProfiles ? kLegacy : kProfiles, m_legacyProfiles ? kLegacyPath : kProfilesPath, kProperties,
         QStringLiteral("Set"),
         {m_legacyProfiles ? kLegacy : kProfiles, QStringLiteral("ActiveProfile"), QVariant::fromValue(QDBusVariant(profile))});
}
