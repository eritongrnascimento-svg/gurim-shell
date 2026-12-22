// A fonte de energia de verdade: a bateria pelo UPower (DisplayDevice) e os perfis pelo
// power-profiles-daemon (org.freedesktop.UPower.PowerProfiles, ou o nome antigo
// net.hadess.PowerProfiles), no barramento do sistema; interfaces públicas (nível A).
// Testada contra serviços simulados (tests/adaptadores/teste_energia_do_upower).
#pragma once

#include "system_sources.h"

#include <QDBusConnection>

class UPowerPowerSource : public PowerSource {
    Q_OBJECT
public:
    explicit UPowerPowerSource(QObject *parent = nullptr);
    PowerState state() const override { return m_state; }
    void setProfile(const QString &profile) override;

private Q_SLOTS:
    void reloadBattery();
    void reloadProfiles();

private:
    void update(const PowerState &state);
    QDBusConnection m_bus;
    PowerState m_state;
    bool m_legacyProfiles = false; // respondeu o nome antigo
};
