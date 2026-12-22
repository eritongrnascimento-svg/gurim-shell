#include "status_notices.h"

#include "desktops_model.h"
#include "notifications_model.h"

#include <utility>

void StatusNotices::show(bool kind, const QString &glyph, const QString &color, const QString &title,
                         const QString &text, double seconds)
{
    if (m_options.all && kind)
        m_notifications->notice(glyph, color, title, text, seconds < 0 ? NotificationsModel::kBannerSeconds : seconds);
}

// O carregador ligado, e a bateria abaixo de 20% e de 10% (uma vez cada até carregar de novo).
// Só num computador com bateria.
void StatusNotices::setPower(const PowerState &power)
{
    if (!power.battery)
        return;
    const bool first = m_chargingSeen < 0;
    const QString level = QString::number(qRound(power.percent)) + QLatin1Char('%');
    if (int(power.charging) != m_chargingSeen) {
        m_chargingSeen = power.charging;
        if (power.charging) {
            m_lowBatteryTold = 101;
            if (!first)
                show(m_options.charger, QStringLiteral("battery-charging"), QStringLiteral("#34C759"), tr("Carregando"),
                     level);
        }
    }
    if (power.charging)
        return;
    for (int threshold : {10, 20}) {
        if (power.percent <= threshold && m_lowBatteryTold > threshold) {
            m_lowBatteryTold = threshold;
            if (!first)
                show(m_options.lowBattery, QStringLiteral("battery-0"), QStringLiteral("#FF3B30"), tr("Bateria fraca"),
                     level);
            break;
        }
    }
}

// Um dispositivo de áudio que conectou: o nome dele, uma vez.
void StatusNotices::setBluetooth(const BluetoothState &bluetooth)
{
    // Sem resposta do BlueZ ainda (ou ele reiniciou): a próxima leitura só anota.
    if (!bluetooth.available) {
        m_bluetoothKnown = false;
        return;
    }
    QStringList connected, told;
    for (const BluetoothDevice &device : bluetooth.devices) {
        if (!device.audio || !device.connected)
            continue;
        connected << device.address;
        if (!m_bluetoothKnown || m_audioConnected.contains(device.address) || device.name.isEmpty()
            || told.contains(device.name))
            continue;
        told << device.name;
        show(m_options.bluetooth, QStringLiteral("headphones"), QStringLiteral("#0A84FF"), device.name, tr("Conectado"));
    }
    m_bluetoothKnown = true;
    m_audioConnected = connected;
}

void StatusNotices::setDoNotDisturb(const SwitchState &state)
{
    if (!state.available || m_quietSeen == int(state.on))
        return;
    const bool first = m_quietSeen < 0;
    m_quietSeen = state.on;
    if (!first)
        show(m_options.doNotDisturb, QStringLiteral("moon"), QStringLiteral("#5E5CE6"), tr("Não incomodar"),
             state.on ? tr("Ativado") : tr("Desativado"));
}

void StatusNotices::setCapsLock(bool on)
{
    if (m_capsSeen == int(on))
        return;
    const bool first = m_capsSeen < 0;
    m_capsSeen = on;
    // Não é um aviso: no mod é a bolha de texto (ShowCapsLock, 110233-110247); a ilha a mostra.
    if (!first && m_options.capsLock)
        emit capsLockShown(on);
}

// O aviso da área trocada: "Área de trabalho 2" sobre o nome dela, ou "2 / 4" (mod: NoteDesktopSwitch,
// 114632-114643; o ícone 0xE7F4 e a cor 0x64D2FF, e 1,5 s, kDesktopNoticeMs, 65629).
void StatusNotices::setDesktops(const DesktopsState &state)
{
    const QString before = std::exchange(m_desktopSeen, state.currentId);
    const int current = state.current();
    if (before.isEmpty() || m_desktopSeen.isEmpty() || before == m_desktopSeen || current < 0)
        return;
    show(m_options.desktop, QStringLiteral("desktop"), QStringLiteral("#64D2FF"), DesktopsModel::noticeTitle(current),
         DesktopsModel::noticeText(state, current), DesktopsModel::kNoticeSeconds);
}
