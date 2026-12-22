// A Central de controle na ilha: o que o ícone na pílula e as páginas de Wi-Fi e de
// Bluetooth mostram, e o que cada gesto pede (mod: ControlPanel, Island::OnClick na
// IslandItem::Network). Não fala com o sistema: recebe o estado e emite pedidos; quem os
// liga às fontes é aplicativo/network_binding.h.
#pragma once

#include "bluetooth_state.h"
#include "network_state.h"
#include "system_state.h"

#include <QObject>
#include <QVariantList>

class ControlCenterModel : public QObject {
    Q_OBJECT
    // O ícone na pílula: com a opção (islandNetwork) e alguma fonte ligada.
    Q_PROPERTY(bool itemShown READ itemShown NOTIFY changed)
    Q_PROPERTY(bool wifiAvailable READ wifiAvailable NOTIFY changed)
    Q_PROPERTY(bool wifiEnabled READ wifiEnabled NOTIFY changed)
    // A rede em uso, ou nada.
    Q_PROPERTY(QString wifiName READ wifiName NOTIFY changed)
    // Lista de mapas: {ssid, level (0 a 3), secured, known, connected, connecting}.
    Q_PROPERTY(QVariantList networks READ networks NOTIFY changed)
    Q_PROPERTY(QString connecting READ connecting NOTIFY changed)
    Q_PROPERTY(QString failedNetwork READ failedNetwork NOTIFY changed)
    // NetworkFailure: 0 nenhuma, 1 senha errada, 2 rede não encontrada, 3 sem endereço, 4 outra.
    Q_PROPERTY(int failure READ failure NOTIFY changed)
    Q_PROPERTY(bool wiredAvailable READ wiredAvailable NOTIFY changed)
    Q_PROPERTY(bool wiredConnected READ wiredConnected NOTIFY changed)
    Q_PROPERTY(QString wiredSpeedText READ wiredSpeedText NOTIFY changed)
    Q_PROPERTY(bool bluetoothAvailable READ bluetoothAvailable NOTIFY changed)
    Q_PROPERTY(bool bluetoothPowered READ bluetoothPowered NOTIFY changed)
    // O primeiro dispositivo conectado, ou nada.
    Q_PROPERTY(QString bluetoothName READ bluetoothName NOTIFY changed)
    // Lista de mapas: {address, name, icon, audio, connected, connecting}.
    Q_PROPERTY(QVariantList devices READ devices NOTIFY changed)
    // A luz noturna e "Não incomodar": a interface do Plasma respondeu, e ligados.
    Q_PROPERTY(bool nightLightAvailable READ nightLightAvailable NOTIFY changed)
    Q_PROPERTY(bool nightLightConfigured READ nightLightConfigured NOTIFY changed)
    Q_PROPERTY(bool nightLightOn READ nightLightOn NOTIFY changed)
    Q_PROPERTY(bool doNotDisturbAvailable READ doNotDisturbAvailable NOTIFY changed)
    Q_PROPERTY(bool doNotDisturbOn READ doNotDisturbOn NOTIFY changed)
    // O brilho: há uma fonte (a seção aparece), o PowerDevil respondeu com alguma tela, e
    // uma lista de mapas {label, percent} por tela. O da primeira tela vai à pílula.
    Q_PROPERTY(bool brightnessShown READ brightnessShown NOTIFY changed)
    Q_PROPERTY(bool brightnessAvailable READ brightnessAvailable NOTIFY changed)
    Q_PROPERTY(bool brightnessResponds READ brightnessResponds NOTIFY changed)
    Q_PROPERTY(QVariantList brightnessDisplays READ brightnessDisplays NOTIFY changed)
    Q_PROPERTY(int brightnessPercent READ brightnessPercent NOTIFY changed)
    // A bateria (só quando há uma) e os perfis de energia ("power-saver", "balanced",
    // "performance"; vazio sem o power-profiles-daemon).
    Q_PROPERTY(bool batteryShown READ batteryShown NOTIFY changed)
    Q_PROPERTY(int batteryPercent READ batteryPercent NOTIFY changed)
    Q_PROPERTY(bool batteryCharging READ batteryCharging NOTIFY changed)
    Q_PROPERTY(QString batteryIcon READ batteryIcon NOTIFY changed)
    Q_PROPERTY(QStringList powerProfiles READ powerProfiles NOTIFY changed)
    Q_PROPERTY(QString powerProfile READ powerProfile NOTIFY changed)
    // O modo avião: há Wi-Fi ou Bluetooth, e todos estão desligados.
    Q_PROPERTY(bool airplaneAvailable READ airplaneAvailable NOTIFY changed)
    Q_PROPERTY(bool airplaneOn READ airplaneOn NOTIFY changed)
    // O sistema em modo escuro: o quadrado do modo escuro fica realçado.
    Q_PROPERTY(bool darkMode READ darkMode NOTIFY changed)
    // A rede com o "Esquecer mesmo?" à espera do segundo clique; vazia, nenhuma.
    Q_PROPERTY(QString forgetAsked READ forgetAsked NOTIFY changed)
    // A página inicial em fileiras, na ordem da lista de controles: {kind ("tile", "button"
    // ou "section"), items: [{key, reason}]}. Blocos dois por fileira, quadrados quatro, cada
    // seção sozinha (mod: ControlPanel::Layout, 78462). `reason` (ControlReason): por que o
    // controle está esmaecido.
    Q_PROPERTY(QVariantList controlRows READ controlRows NOTIFY changed)
    // No modo "Editar": os controles que a lista não tem, para adicionar, na ordem do mod.
    Q_PROPERTY(QStringList addable READ addable NOTIFY changed)
    // Os botões que podem ir para a pílula, para a prévia da ordem.
    Q_PROPERTY(QStringList pillActionKeys READ pillActionKeys CONSTANT)
    // Os ícones da bateria e do brilho na pílula, e a porcentagem ao lado da bateria.
    Q_PROPERTY(bool batteryItemShown READ batteryItemShown NOTIFY changed)
    Q_PROPERTY(bool batteryPercentShown READ batteryPercentShown NOTIFY changed)
    Q_PROPERTY(bool brightnessItemShown READ brightnessItemShown NOTIFY changed)
public:
    enum ControlReason { Usable = 0, NoEquivalent = 1, NotYet = 2, NotInstalled = 3 };
    Q_ENUM(ControlReason)

    explicit ControlCenterModel(QObject *parent = nullptr);

    void setNetwork(const NetworkState &state);
    void setBluetooth(const BluetoothState &state);
    void setItemWanted(bool on); // islandNetwork
    // islandBattery, islandBatteryPercent e islandBrightness.
    void setPillItems(bool battery, bool batteryPercent, bool brightness);
    void setNightLight(const SwitchState &state);
    void setDoNotDisturb(const SwitchState &state);
    void setBrightness(const BrightnessState &state);
    void setPower(const PowerState &state);
    void setDarkMode(bool dark);
    // A lista de controles como o mod a guarda (controls): chaves separadas por vírgula;
    // vazia, os de saída; "none", nenhum.
    void setControls(const QString &text);
    // Os atalhos que o sistema tem (o lançador sabe), dentre buttonKeys.
    void setLaunchable(const QStringList &keys);
    // As chaves dos quadrados que pedem ao lançador.
    static QStringList buttonKeys();
    // Os botões da Central que podem ir para a pílula, na ordem de PillOrder::kActions (mod:
    // kPillActions, 42185), e o botão de um grupo da pílula ("" se o grupo não é um deles).
    static QStringList pillActionKeys();
    static QString pillAction(int group);
    // Os botões com a opção ligada (pillNetwork, pillLock...).
    void setPillActions(const QStringList &keys);
    bool pillActionWanted(const QString &key) const { return m_pillActions.contains(key); }
    // Na pílula: com a opção e um controle que funcione.
    bool pillActionShown(const QString &key) const { return pillActionWanted(key) && reasonOf(key) == Usable; }
    // Por que o controle não funciona (ControlReason); um que a ilha não tem, NotYet.
    int reasonOf(const QString &key) const;

    bool itemShown() const { return m_itemWanted && m_hasSource; }
    bool itemWanted() const { return m_itemWanted; } // islandNetwork
    bool wifiAvailable() const { return m_network.wifiAvailable; }
    bool wifiEnabled() const { return m_network.wifiAvailable && m_network.wifiEnabled; }
    QString wifiName() const;
    QVariantList networks() const;
    QString connecting() const { return m_network.connecting; }
    QString failedNetwork() const { return m_network.failedNetwork; }
    int failure() const { return int(m_network.failure); }
    bool wiredAvailable() const { return m_network.wiredAvailable; }
    bool wiredConnected() const { return m_network.wiredAvailable && m_network.wiredConnected; }
    // "100 Mbps", "2.5 Gbps"; vazio sem a velocidade.
    QString wiredSpeedText() const;
    bool bluetoothAvailable() const { return m_bluetooth.available; }
    bool bluetoothPowered() const { return m_bluetooth.available && m_bluetooth.powered; }
    QString bluetoothName() const;
    QVariantList devices() const;
    bool nightLightAvailable() const { return m_nightLight.available; }
    bool nightLightConfigured() const { return m_nightLight.available && m_nightLight.configured; }
    bool nightLightOn() const { return nightLightConfigured() && m_nightLight.on; }
    bool doNotDisturbAvailable() const { return m_doNotDisturb.available; }
    bool doNotDisturbOn() const { return m_doNotDisturb.available && m_doNotDisturb.on; }
    bool brightnessShown() const { return m_brightnessBound; }
    bool brightnessAvailable() const { return m_brightness.available && !m_brightness.displays.isEmpty(); }
    bool brightnessResponds() const { return m_brightness.available; }
    QVariantList brightnessDisplays() const;
    int brightnessPercent() const;
    // O monitor da ilha (nome da saída e modelo), para saber qual das telas do PowerDevil é a dela.
    void setIslandScreen(const QString &name, const QString &model);
    bool batteryShown() const { return m_power.battery; }
    int batteryPercent() const { return qRound(m_power.percent); }
    bool batteryCharging() const { return m_power.battery && m_power.charging; }
    QString batteryIcon() const;
    QStringList powerProfiles() const { return m_power.profiles; }
    QString powerProfile() const { return m_power.profile; }
    bool airplaneAvailable() const { return wifiAvailable() || bluetoothAvailable(); }
    bool airplaneOn() const { return airplaneAvailable() && !wifiEnabled() && !bluetoothPowered(); }
    bool darkMode() const { return m_darkMode; }
    QVariantList controlRows() const;
    QStringList addable() const;
    bool batteryItemWanted() const { return m_batteryItem; }
    bool brightnessItemWanted() const { return m_brightnessItem; }
    bool batteryItemShown() const { return m_batteryItem && batteryShown(); }
    bool batteryPercentShown() const { return m_batteryPercent && batteryItemShown(); }
    bool brightnessItemShown() const { return m_brightnessItem && brightnessAvailable(); }

    Q_INVOKABLE void toggleWifi();
    // Verdadeiro quando a rede pede a senha antes (protegida e sem conexão guardada); senão
    // pede a conexão direto.
    Q_INVOKABLE bool chooseNetwork(const QString &ssid);
    Q_INVOKABLE void connectWithPassword(const QString &ssid, const QString &password);
    Q_INVOKABLE void disconnectNetwork(const QString &ssid);
    // O primeiro pedido pergunta (forgetAsked), o segundo na mesma rede esquece.
    Q_INVOKABLE void forgetNetwork(const QString &ssid);
    Q_INVOKABLE void cancelForget();
    QString forgetAsked() const { return m_forgetAsked; }
    Q_INVOKABLE void toggleBluetooth();
    Q_INVOKABLE void toggleDevice(const QString &address);
    Q_INVOKABLE void toggleNightLight();
    Q_INVOKABLE void toggleDoNotDisturb();
    // `ratio` de 0 a 1, na tela `index` da lista.
    Q_INVOKABLE void changeBrightness(int index, double ratio);
    // A roda no item de brilho, em oitavos de grau como o Qt dá (120 por dente).
    Q_INVOKABLE void wheelBrightness(int delta);
    // O texto da bolha de texto do brilho ("Brilho 55%"); a superfície mede o de 100% para reservar a largura.
    Q_INVOKABLE QString brightnessBubbleText(int percent) const { return tr("Brilho %1%").arg(percent); }
    Q_INVOKABLE void chooseProfile(const QString &profile);
    Q_INVOKABLE void toggleAirplane();
    // Um quadrado de atalho: o pedido ao lançador, quando o sistema tem o atalho; o de um item
    // da pílula, o painel do item.
    Q_INVOKABLE void launch(const QString &key);
    // O clique num botão da Central na pílula: liga e desliga (luz noturna, modo avião) ou
    // abre o atalho (mod: RunPillAction, 111471). O Wi-Fi e o Bluetooth abrem a sua página
    // (IslandModel::panelOf).
    void runPillAction(const QString &key);
    // O modo "Editar" (mod: ControlPanel, 89836-89881 e 89360): o adicionado vai para o fim;
    // o arrastado sobre outro toma o lugar dele. Cada mudança é gravada (controlsChosen).
    Q_INVOKABLE void addControl(const QString &key);
    Q_INVOKABLE void removeControl(const QString &key);
    Q_INVOKABLE void moveControl(const QString &key, const QString &onto);

signals:
    void changed();
    // A roda no item de brilho: o texto da bolha de texto sob o item, "Brilho 55%" (mod:
    // ShowTextBubble, 104845), no relógio da ilha.
    void brightnessBubble(const QString &text);
    // A lista escolhida no modo "Editar", no texto do mod: "none" quando vazia.
    void controlsChosen(const QString &text);
    // Os pedidos às fontes de rede e de Bluetooth.
    void wifiEnabledRequested(bool enabled);
    void connectRequested(const QString &ssid, const QString &password);
    void disconnectRequested(const QString &ssid);
    void forgetRequested(const QString &ssid);
    void poweredRequested(bool powered);
    void connectDeviceRequested(const QString &address);
    void disconnectDeviceRequested(const QString &address);
    void nightLightRequested(bool on);
    void doNotDisturbRequested(bool on);
    void brightnessRequested(const QString &display, int value);
    void profileRequested(const QString &profile);
    void launchRequested(const QString &action);
    // Um item da pílula como botão da Central: abrir o que o item abre ("bell", "clock",
    // "media", "notes", "tasks" ou "shortcuts").
    void itemRequested(const QString &item);

private:
    const WifiNetwork *network(const QString &ssid) const;
    void chooseControls(const QStringList &controls);
    NetworkState m_network;
    BluetoothState m_bluetooth;
    SwitchState m_nightLight;
    SwitchState m_doNotDisturb;
    BrightnessState m_brightness;
    bool m_brightnessBound = false;
    PowerState m_power;
    // Os rádios que o modo avião desligou, para religar ao sair; vazios, sai ligando todos.
    bool m_airplaneWifi = false;
    bool m_airplaneBluetooth = false;
    bool m_darkMode = false;
    QStringList m_controls;
    QStringList m_launchable;
    QStringList m_pillActions;
    bool m_batteryItem = true;     // padrões do mod
    bool m_batteryPercent = false;
    bool m_brightnessItem = false;
    QString m_screenName;
    QString m_screenModel;
    int brightnessIndex() const;
    int m_brightnessWheel = 0; // o que sobrou da roda, menos de um dente
    bool m_itemWanted = true;
    QString m_forgetAsked; // a rede com o "Esquecer mesmo?" à espera
    bool m_hasSource = false; // recebeu o estado de uma fonte de rede ou de Bluetooth
};
