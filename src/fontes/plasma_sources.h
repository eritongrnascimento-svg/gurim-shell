// As fontes de verdade dos controles do Plasma na Central, todas por D-Bus interno do Plasma
// (nível C, decisão 0002) no barramento da sessão: a luz noturna do KWin, "Não incomodar" do
// servidor de notificações e o brilho do PowerDevil. Cada uma pergunta sem bloquear ao
// iniciar e de novo quando o serviço volta (a ilha pode subir antes do Plasma); sem a
// interface, informa `available` falso e o controle fica esmaecido. Testadas contra
// serviços simulados num barramento privado (tests/adaptadores/teste_controles_do_plasma).
#pragma once

#include "system_sources.h"

#include <QDBusConnection>

// org.kde.KWin.NightLight em /org/kde/KWin/NightLight. O KWin só deixa suspender a luz
// noturna (inhibit/uninhibit, que vale enquanto a ilha está aberta): ligada é ativada nas
// Configurações do sistema e não suspensa.
class KWinNightLight : public SwitchSource {
    Q_OBJECT
public:
    explicit KWinNightLight(const QDBusConnection &bus, QObject *parent = nullptr);
    SwitchState state() const override { return m_state; }
    void setOn(bool on) override;

private Q_SLOTS:
    void reload();

private:
    QDBusConnection m_bus;
    SwitchState m_state;
    uint m_cookie = 0; // a suspensão pedida pela ilha
};

// "Não incomodar": a propriedade Inhibited e os métodos Inhibit/UnInhibit do servidor de
// notificações do Plasma. Ligado pela ilha, vale enquanto ela está aberta; ligado pelo
// Plasma, desliga pelo atalho global "toggle do not disturb" do plasmashell.
class PlasmaDoNotDisturb : public SwitchSource {
    Q_OBJECT
public:
    explicit PlasmaDoNotDisturb(const QDBusConnection &bus, QObject *parent = nullptr);
    SwitchState state() const override { return m_state; }
    void setOn(bool on) override;

private Q_SLOTS:
    void reload();

private:
    QDBusConnection m_bus;
    SwitchState m_state;
    uint m_cookie = 0;
};

// org.kde.ScreenBrightness: uma tela por objeto em /org/kde/ScreenBrightness/<nome>.
class PowerDevilBrightness : public BrightnessSource {
    Q_OBJECT
public:
    explicit PowerDevilBrightness(const QDBusConnection &bus, QObject *parent = nullptr);
    BrightnessState state() const override { return m_state; }
    void setBrightness(const QString &display, int value) override;

private Q_SLOTS:
    void reload();
    void brightnessChanged(const QString &display, int brightness);
    void rangeChanged(const QString &display, int maximum, int brightness);

private:
    QDBusConnection m_bus;
    BrightnessState m_state;
    int m_generation = 0; // descarta as respostas de uma leitura antiga
};
