// As fontes do sistema da Central de controle além das redes: a luz noturna e "Não
// incomodar" (um controle de ligar e desligar cada), o brilho das telas, a bateria com os
// perfis de energia, e o lançador dos atalhos. Cada uma tem um adaptador de verdade e um
// substituto nos testes.
#pragma once

#include "modelo/system_state.h"

#include <QObject>

class SwitchSource : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    virtual SwitchState state() const = 0;
    virtual void setOn(bool on) = 0;
signals:
    void changed();
};

class BrightnessSource : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    virtual BrightnessState state() const = 0;
    // `value` de 0 ao máximo da tela.
    virtual void setBrightness(const QString &display, int value) = 0;
signals:
    void changed();
};

class PowerSource : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    virtual PowerState state() const = 0;
    virtual void setProfile(const QString &profile) = 0;
signals:
    void changed();
};

// Os atalhos da Central: abrir um aplicativo, bloquear, mostrar a área de trabalho... Cada
// um por nome, a chave do controle no mod ("lock", "screenshot"...), e o modo escuro como
// "darkMode" ou "lightMode". O que não houver no sistema fica esmaecido.
class ActionLauncher : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    virtual bool canLaunch(const QString &action) const = 0;
    virtual void launch(const QString &action) = 0;
};
