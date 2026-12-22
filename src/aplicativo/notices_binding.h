// Liga às notificações e aos avisos de estado as fontes que eles olham: "Não incomodar"
// (o sino vira lua, os avisos param, o botão do meio no sino o troca), a energia, o Bluetooth
// e o Caps Lock. Ligar e receber mudanças só leem as fontes; só um gesto pede a troca do
// "Não incomodar". Usado pelo aplicativo e pelos testes.
#pragma once

#include "fontes/bluetooth_source.h"
#include "fontes/caps_lock_source.h"
#include "fontes/system_sources.h"
#include "modelo/island_model.h"

inline void bindNoticeSources(SwitchSource &doNotDisturb, PowerSource &power, BluetoothSource &bluetooth,
                              CapsLockSource &capsLock, IslandModel &model)
{
    NotificationsModel *notifications = model.notifications();
    StatusNotices *notices = model.statusNotices();
    auto quiet = [&doNotDisturb, notifications, notices] {
        const SwitchState state = doNotDisturb.state();
        notifications->setDoNotDisturb(state.available, state.on);
        notices->setDoNotDisturb(state);
    };
    QObject::connect(&doNotDisturb, &SwitchSource::changed, notifications, quiet);
    quiet();
    QObject::connect(notifications, &NotificationsModel::doNotDisturbRequested, &doNotDisturb, &SwitchSource::setOn);
    auto energy = [&power, notices] { notices->setPower(power.state()); };
    QObject::connect(&power, &PowerSource::changed, notices, energy);
    energy();
    auto devices = [&bluetooth, notices] { notices->setBluetooth(bluetooth.state()); };
    QObject::connect(&bluetooth, &BluetoothSource::changed, notices, devices);
    devices();
    auto caps = [&capsLock, notices] { notices->setCapsLock(capsLock.on()); };
    QObject::connect(&capsLock, &CapsLockSource::changed, notices, caps);
    caps();
}
