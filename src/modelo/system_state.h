// O estado dos controles do sistema da Central de controle, em valores simples: o que as
// fontes de brilho, de energia, da luz noturna e de "Não incomodar" informam.
#pragma once

#include <QList>
#include <QString>
#include <QStringList>

// Um controle do Plasma de ligar e desligar: a luz noturna, "Não incomodar".
struct SwitchState {
    // A interface do Plasma respondeu (ao iniciar, ou quando o serviço voltou).
    bool available = false;
    // A luz noturna só liga e desliga pela ilha quando está ativada nas Configurações do
    // sistema: o KWin só deixa suspendê-la.
    bool configured = true;
    bool on = false;
    bool operator==(const SwitchState &) const = default;
};

// Uma tela de brilho ajustável, como o PowerDevil a informa.
struct BrightnessDisplay {
    QString id; // o nome do objeto no D-Bus ("display0")
    QString label;
    int brightness = 0;
    int maximum = 0;
    bool internal = false; // IsInternal: a tela do notebook
    bool operator==(const BrightnessDisplay &) const = default;
};

struct BrightnessState {
    bool available = false; // o PowerDevil respondeu
    QList<BrightnessDisplay> displays;
    bool operator==(const BrightnessState &) const = default;
};

// A bateria e os perfis de energia.
struct PowerState {
    bool battery = false;
    double percent = 0;
    bool charging = false; // no carregador, mesmo cheia (mod: ACLineStatus == 1)
    // "power-saver", "balanced", "performance": os que o serviço oferece, e o em uso.
    QStringList profiles;
    QString profile;
    bool chargingNow = false; // carregando de fato, e não só na tomada (mod: BatteryFlag & 8, 113171)
    bool operator==(const PowerState &) const = default;
};
