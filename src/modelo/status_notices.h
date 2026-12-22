// Os avisos de estado e o do Caps Lock: olham o estado do sistema e, quando ele muda, põem um
// aviso da ilha na fila (NotificationsModel::notice); o Caps Lock, que no mod é uma bolha de
// texto e não um aviso (ShowCapsLock, 110233), sai pelo sinal capsLockShown. A primeira leitura
// só anota o estado; o que muda com a chave desligada também fica anotado. Mod: CheckPowerNotices,
// NoteQuiet e CheckBluetoothOutputs (114477-114627).
#pragma once

#include "bluetooth_state.h"
#include "desktops_state.h"
#include "system_state.h"

#include <QObject>
#include <QStringList>

class NotificationsModel;

class StatusNotices : public QObject {
    Q_OBJECT
public:
    struct Options {
        bool all = false;        // islandStatusNotices
        bool charger = true;     // islandNoticeCharger
        bool lowBattery = true;  // islandNoticeLowBattery
        bool bluetooth = true;   // islandNoticeBluetooth
        bool doNotDisturb = true; // islandNoticeDnd
        bool desktop = false;    // islandNoticeDesktop (mod 120853: desligado de saída)
        bool capsLock = false;   // islandCapsLock: chave própria, fora de "Avisos de status"
    };

    explicit StatusNotices(NotificationsModel *notifications, QObject *parent = nullptr)
        : QObject(parent), m_notifications(notifications) {}

    void setOptions(const Options &options) { m_options = options; }
    void setPower(const PowerState &power);
    void setBluetooth(const BluetoothState &bluetooth);
    void setDoNotDisturb(const SwitchState &state);
    void setCapsLock(bool on);
    // Uma área de trabalho trocada (mod: Island::NoteDesktopSwitch, 114632): só a ilha principal
    // chama. A primeira leitura só anota; a área fechada antes da atual só muda o número dela, e o
    // ID não muda: sem aviso.
    void setDesktops(const DesktopsState &state);

signals:
    void capsLockShown(bool on);

private:
    void show(bool kind, const QString &glyph, const QString &color, const QString &title, const QString &text,
              double seconds = -1);

    NotificationsModel *m_notifications;
    Options m_options;
    int m_chargingSeen = -1;      // -1: ainda não lido
    int m_lowBatteryTold = 101;   // o menor limite avisado desde que carregou
    int m_quietSeen = -1;
    int m_capsSeen = -1;
    QString m_desktopSeen;        // o ID da área atual na última leitura
    bool m_bluetoothKnown = false;
    QStringList m_audioConnected; // os endereços dos de áudio conectados
};
