#include "control_center_model.h"

#include "pill_order.h"

#include <iterator>

#include <QVariantMap>

namespace {
struct Control {
    const char *key;
    char kind; // 't' bloco, 'b' quadrado, 's' seção
    int reason;
    bool shown; // na lista de saída
    // Um item da pílula como botão da Central: o que ele abre (mod: ControlItem, 41135).
    const char *item = nullptr;
};
// Os controles do mod que a ilha conhece, na ordem dele (kControls, 40448).
constexpr Control kControls[] = {
    {"network", 't', 0, true},
    {"bluetooth", 't', 0, true},
    {"dnd", 't', 0, true},
    {"nightLight", 't', 0, true},
    {"hotspot", 't', ControlCenterModel::NotYet, false},
    {"airplane", 't', 0, false},
    {"project", 'b', 0, true},
    {"cast", 'b', ControlCenterModel::NoEquivalent, true},
    {"captions", 'b', ControlCenterModel::NoEquivalent, true},
    {"accessibility", 'b', 0, true},
    {"darkMode", 'b', 0, false},
    {"screenshot", 'b', 0, false},
    {"lock", 'b', 0, false},
    {"emoji", 'b', 0, false},
    {"clipboard", 'b', 0, false},
    {"taskManager", 'b', 0, false},
    {"calculator", 'b', 0, false},
    {"explorer", 'b', 0, false},
    {"showDesktop", 'b', 0, false},
    {"onScreenKeyboard", 'b', 0, false}, // mod 40487: o teclado virtual do KWin, pelo lançador
    {"touchKeyboard", 'b', ControlCenterModel::NoEquivalent, false},
    {"windowsSettings", 'b', 0, false},
    {"winXMenu", 'b', ControlCenterModel::NoEquivalent, false},
    {"microphone", 'b', 0, false, "microphone"}, // mod 40496: silencia a entrada; a Central fica aberta
    {"notes", 'b', 0, false, "notes"},
    {"tasks", 'b', 0, false, "tasks"},
    {"shortcuts", 'b', 0, false, "shortcuts"}, // mod 40502
    {"weather", 'b', 0, false, "weather"}, // mod 40504: OpenWeather (73771)
    {"updates", 'b', 0, false, "updates"}, // mod 40506
    {"notifications", 'b', 0, false, "bell"},
    {"calendar", 'b', 0, false, "clock"},
    {"media", 'b', 0, false, "media"},
    {"power", 'b', 0, false, "power"}, // mod 40514
    {"usage", 'b', 0, false, "usage"}, // mod 40516
    {"profiles", 'b', 0, false, "profiles"}, // mod 40518
    {"keyboardLanguage", 'b', 0, false, "inputMethod"}, // mod 40520
    {"privacy", 'b', 0, false, "privacy"}, // mod 40522
    {"drives", 'b', 0, false, "drives"}, // mod 40524
    {"desktops", 'b', 0, false, "desktops"}, // mod 40526
    {"folders", 'b', 0, false, "folders"}, // mod 40528
    {"wallpaper", 'b', 0, false, "wallpaper"}, // mod 40530
    {"komorebiLayout", 'b', 0, false, "tiling"}, // mod 40532: o menu do layout do mosaico do KWin
    {"worldClocks", 'b', 0, false, "worldClocks"}, // mod 40534
    {"nextEvent", 'b', 0, false, "countdown"}, // mod 40536: sem nada por vir, o calendário (73794)
    {"recycleBin", 'b', 0, false, "recycle-bin"}, // mod 40538
    {"timer", 'b', 0, false, "timer"}, // mod 40540: OpenTimerTab (73809), a aba 0
    {"trayIcons", 'b', 0, false, "trayList"}, // mod 40542: a lista dos ícones (73783)
    {"stopwatch", 'b', 0, false, "stopwatch"}, // mod 40545: a aba 1
    {"pomodoro", 'b', 0, false, "pomodoro"}, // mod 40547: a aba 2
    {"alarms", 'b', 0, false, "alarms"}, // mod 40549: a aba 3
    {"display", 's', 0, true},
    {"sound", 's', 0, true},
    {"battery", 's', 0, true},
    {"powermode", 's', 0, true},
    {"komorebi", 's', 0, false}, // mod 40559: iniciar, parar e recarregar o mosaico do KWin
};

// Na ordem de PillOrder::kActions (mod: kPillActions, 42185).
constexpr const char *kPillActionKeys[] = {
    "network", "bluetooth", "nightLight", "hotspot", "airplane", "project", "cast", "captions",
    "accessibility", "screenshot", "lock", "emoji", "clipboard", "taskManager", "calculator",
    "explorer", "komorebi", "showDesktop", "onScreenKeyboard", "touchKeyboard", "windowsSettings",
    "winXMenu"};
static_assert(std::size(kPillActionKeys) == std::size(PillOrder::kActions));

const Control *control(const QString &key)
{
    for (const Control &c : kControls)
        if (key == QLatin1String(c.key))
            return &c;
    return nullptr;
}
} // namespace

ControlCenterModel::ControlCenterModel(QObject *parent)
    : QObject(parent)
{
    setControls(QString());
}

QStringList ControlCenterModel::buttonKeys()
{
    QStringList keys;
    for (const Control &c : kControls)
        if (c.kind == 'b' && c.reason == Usable && !c.item)
            keys << QLatin1String(c.key);
    return keys;
}

QStringList ControlCenterModel::pillActionKeys()
{
    QStringList keys;
    for (const char *key : kPillActionKeys)
        keys << QLatin1String(key);
    return keys;
}

QString ControlCenterModel::pillAction(int group)
{
    for (size_t i = 0; i < std::size(PillOrder::kActions); ++i)
        if (PillOrder::kActions[i] == group)
            return QLatin1String(kPillActionKeys[i]);
    return QString();
}

void ControlCenterModel::setPillActions(const QStringList &keys)
{
    if (keys == m_pillActions)
        return;
    m_pillActions = keys;
    emit changed();
}

int ControlCenterModel::reasonOf(const QString &key) const
{
    const Control *c = control(key);
    if (!c)
        return NotYet;
    if (c->kind == 'b' && c->reason == Usable && !c->item && !m_launchable.contains(key))
        return NotInstalled;
    return c->reason;
}

void ControlCenterModel::runPillAction(const QString &key)
{
    if (key == QLatin1String("nightLight"))
        toggleNightLight();
    else if (key == QLatin1String("airplane"))
        toggleAirplane();
    else
        launch(key);
}

void ControlCenterModel::setControls(const QString &text)
{
    QStringList controls;
    if (text.isEmpty()) {
        for (const Control &c : kControls)
            if (c.shown)
                controls << QLatin1String(c.key);
    } else {
        for (const QString &key : text.split(QLatin1Char(',')))
            if (control(key) && !controls.contains(key))
                controls << key;
    }
    if (controls == m_controls)
        return;
    m_controls = controls;
    emit changed();
}

void ControlCenterModel::setLaunchable(const QStringList &keys)
{
    if (keys == m_launchable)
        return;
    m_launchable = keys;
    emit changed();
}

void ControlCenterModel::setDarkMode(bool dark)
{
    if (dark == m_darkMode)
        return;
    m_darkMode = dark;
    emit changed();
}

QVariantList ControlCenterModel::controlRows() const
{
    QVariantList rows;
    QVariantList items;
    char kind = 0;
    auto endRow = [&] {
        if (!items.isEmpty())
            rows << QVariantMap{{QStringLiteral("kind"), kind == 't' ? QStringLiteral("tile")
                                                         : kind == 'b' ? QStringLiteral("button")
                                                                       : QStringLiteral("section")},
                                {QStringLiteral("items"), items}};
        items.clear();
    };
    for (const QString &key : m_controls) {
        const Control *c = control(key);
        if (c->kind != kind) {
            endRow();
            kind = c->kind;
        }
        items << QVariantMap{{QStringLiteral("key"), key}, {QStringLiteral("reason"), reasonOf(key)}};
        if (items.size() == (kind == 't' ? 2 : kind == 'b' ? 4 : 1))
            endRow();
    }
    endRow();
    return rows;
}

QStringList ControlCenterModel::addable() const
{
    QStringList keys;
    for (const Control &c : kControls)
        if (!m_controls.contains(QLatin1String(c.key)))
            keys << QLatin1String(c.key);
    return keys;
}

// shortcut: as chaves guardadas que a ilha não conhece somem na primeira mudança, como no
// mod; guardá-las quando a ilha tiver controles que o mod não tem.
void ControlCenterModel::chooseControls(const QStringList &controls)
{
    if (controls == m_controls)
        return;
    m_controls = controls;
    emit changed();
    emit controlsChosen(controls.isEmpty() ? QStringLiteral("none") : controls.join(QLatin1Char(',')));
}

void ControlCenterModel::addControl(const QString &key)
{
    if (control(key) && !m_controls.contains(key))
        chooseControls(m_controls + QStringList{key});
}

void ControlCenterModel::removeControl(const QString &key)
{
    QStringList controls = m_controls;
    controls.removeAll(key);
    chooseControls(controls);
}

void ControlCenterModel::moveControl(const QString &key, const QString &onto)
{
    const qsizetype from = m_controls.indexOf(key), to = m_controls.indexOf(onto);
    if (from < 0 || to < 0)
        return;
    QStringList controls = m_controls;
    controls.move(from, to);
    chooseControls(controls);
}

void ControlCenterModel::launch(const QString &key)
{
    if (const Control *c = control(key); c && c->item) {
        emit itemRequested(QLatin1String(c->item));
        return;
    }
    if (!m_launchable.contains(key))
        return;
    emit launchRequested(key == QLatin1String("darkMode") && m_darkMode ? QStringLiteral("lightMode") : key);
}

void ControlCenterModel::setNetwork(const NetworkState &state)
{
    if (state == m_network && m_hasSource)
        return;
    m_hasSource = true;
    m_network = state;
    emit changed();
}

void ControlCenterModel::setBluetooth(const BluetoothState &state)
{
    if (state == m_bluetooth && m_hasSource)
        return;
    m_hasSource = true;
    m_bluetooth = state;
    emit changed();
}

void ControlCenterModel::setItemWanted(bool on)
{
    if (on == m_itemWanted)
        return;
    m_itemWanted = on;
    emit changed();
}

QString ControlCenterModel::wifiName() const
{
    for (const WifiNetwork &network : m_network.networks)
        if (network.connected)
            return network.ssid;
    return {};
}

QVariantList ControlCenterModel::networks() const
{
    QVariantList list;
    for (const WifiNetwork &network : m_network.networks)
        list << QVariantMap{{QStringLiteral("ssid"), network.ssid},
                            // Os quatro desenhos do sinal do mod (kGlyphWifi[sinal / 25]).
                            {QStringLiteral("level"), qBound(0, network.strength / 25, 3)},
                            {QStringLiteral("secured"), network.secured},
                            {QStringLiteral("known"), network.known},
                            {QStringLiteral("connected"), network.connected},
                            {QStringLiteral("connecting"), network.ssid == m_network.connecting}};
    return list;
}

QString ControlCenterModel::wiredSpeedText() const
{
    const int speed = m_network.wiredSpeed;
    if (speed <= 0)
        return {};
    return speed >= 1000 ? QStringLiteral("%1 Gbps").arg(speed / 1000.0) : QStringLiteral("%1 Mbps").arg(speed);
}

QString ControlCenterModel::bluetoothName() const
{
    for (const BluetoothDevice &device : m_bluetooth.devices)
        if (device.connected)
            return device.name;
    return {};
}

QVariantList ControlCenterModel::devices() const
{
    QVariantList list;
    for (const BluetoothDevice &device : m_bluetooth.devices)
        list << QVariantMap{{QStringLiteral("address"), device.address},
                            {QStringLiteral("name"), device.name},
                            {QStringLiteral("icon"), device.icon},
                            {QStringLiteral("audio"), device.audio},
                            {QStringLiteral("connected"), device.connected},
                            {QStringLiteral("connecting"), device.connecting}};
    return list;
}

const WifiNetwork *ControlCenterModel::network(const QString &ssid) const
{
    if (!wifiEnabled())
        return nullptr;
    for (const WifiNetwork &network : m_network.networks)
        if (network.ssid == ssid)
            return &network;
    return nullptr;
}

void ControlCenterModel::toggleWifi()
{
    if (m_network.wifiAvailable)
        emit wifiEnabledRequested(!m_network.wifiEnabled);
}

bool ControlCenterModel::chooseNetwork(const QString &ssid)
{
    const WifiNetwork *chosen = network(ssid);
    if (!chosen || chosen->connected)
        return false;
    if (chosen->secured && !chosen->known)
        return true;
    emit connectRequested(ssid, QString());
    return false;
}

void ControlCenterModel::connectWithPassword(const QString &ssid, const QString &password)
{
    if (network(ssid))
        emit connectRequested(ssid, password);
}

void ControlCenterModel::disconnectNetwork(const QString &ssid)
{
    if (const WifiNetwork *chosen = network(ssid); chosen && chosen->connected)
        emit disconnectRequested(ssid);
}

// Mod 77020-77035: o primeiro clique em "Esquecer" pergunta "Esquecer mesmo?"; o segundo, na
// mesma rede, esquece. Outra rede passa a ser a perguntada.
void ControlCenterModel::forgetNetwork(const QString &ssid)
{
    const WifiNetwork *chosen = network(ssid);
    if (!chosen || !chosen->known)
        return;
    if (m_forgetAsked != ssid) {
        m_forgetAsked = ssid;
        emit changed();
        return;
    }
    cancelForget();
    emit forgetRequested(ssid);
}

// Mod 78021 e 89649: um clique em outro lugar, ou outra página, desfaz a pergunta.
void ControlCenterModel::cancelForget()
{
    if (m_forgetAsked.isEmpty())
        return;
    m_forgetAsked.clear();
    emit changed();
}

void ControlCenterModel::toggleBluetooth()
{
    if (m_bluetooth.available)
        emit poweredRequested(!m_bluetooth.powered);
}

void ControlCenterModel::toggleDevice(const QString &address)
{
    if (!bluetoothPowered())
        return;
    for (const BluetoothDevice &device : m_bluetooth.devices) {
        if (device.address != address || device.connecting)
            continue;
        if (device.connected)
            emit disconnectDeviceRequested(address);
        else
            emit connectDeviceRequested(address);
    }
}

void ControlCenterModel::setNightLight(const SwitchState &state)
{
    if (state == m_nightLight)
        return;
    m_nightLight = state;
    emit changed();
}

void ControlCenterModel::setDoNotDisturb(const SwitchState &state)
{
    if (state == m_doNotDisturb)
        return;
    m_doNotDisturb = state;
    emit changed();
}

void ControlCenterModel::toggleNightLight()
{
    if (nightLightConfigured())
        emit nightLightRequested(!nightLightOn());
}

void ControlCenterModel::toggleDoNotDisturb()
{
    if (doNotDisturbAvailable())
        emit doNotDisturbRequested(!doNotDisturbOn());
}

void ControlCenterModel::setBrightness(const BrightnessState &state)
{
    if (state == m_brightness && m_brightnessBound)
        return;
    m_brightnessBound = true;
    m_brightness = state;
    emit changed();
}

static int percentOf(const BrightnessDisplay &display)
{
    return display.maximum > 0 ? qRound(100.0 * display.brightness / display.maximum) : 0;
}

QVariantList ControlCenterModel::brightnessDisplays() const
{
    QVariantList list;
    if (m_brightness.available)
        for (const BrightnessDisplay &display : m_brightness.displays)
            list << QVariantMap{{QStringLiteral("label"), display.label}, {QStringLiteral("percent"), percentOf(display)}};
    return list;
}

void ControlCenterModel::setIslandScreen(const QString &name, const QString &model)
{
    m_screenName = name;
    m_screenModel = model;
}

// Mod: SetBrightness (104836) e ReadBrightnessSoon (104827) usam a tela do monitor da ilha
// (m_monitorHandle). O PowerDevil não dá a saída de cada tela: a do notebook (eDP, LVDS, DSI) é a
// que ele diz interna; as outras, a que traz o modelo do monitor no nome. Sem achar, a primeira.
// A interface pública do PowerDevil (org.kde.ScreenBrightness.Display) só traz Label, IsInternal, Brightness
// e MaxBrightness: não há a saída (conector) de cada tela, então a heurística fica.
// shortcut: o rótulo do PowerDevil é o do EDID e pode não ter o modelo do Qt; conferir no Plasma real.
int ControlCenterModel::brightnessIndex() const
{
    const bool laptop = m_screenName.startsWith(QLatin1String("eDP")) || m_screenName.startsWith(QLatin1String("LVDS"))
        || m_screenName.startsWith(QLatin1String("DSI"));
    for (int i = 0; i < m_brightness.displays.size(); ++i) {
        const BrightnessDisplay &display = m_brightness.displays.at(i);
        if (laptop ? display.internal : !display.internal && !m_screenModel.isEmpty() && display.label.contains(m_screenModel, Qt::CaseInsensitive))
            return i;
    }
    return 0;
}

int ControlCenterModel::brightnessPercent() const
{
    return brightnessAvailable() ? percentOf(m_brightness.displays.at(brightnessIndex())) : 0;
}

void ControlCenterModel::changeBrightness(int index, double ratio)
{
    if (!brightnessAvailable() || index < 0 || index >= m_brightness.displays.size())
        return;
    const BrightnessDisplay &display = m_brightness.displays.at(index);
    emit brightnessRequested(display.id, qRound(qBound(0.0, ratio, 1.0) * display.maximum));
}

void ControlCenterModel::wheelBrightness(int delta)
{
    if (!brightnessAvailable() || delta == 0)
        return;
    if ((m_brightnessWheel > 0) != (delta > 0))
        m_brightnessWheel = 0;
    m_brightnessWheel += delta;
    const int steps = m_brightnessWheel / 120;
    if (steps == 0)
        return;
    m_brightnessWheel -= steps * 120;
    // Mod: SetBrightness (104836) mostra o nível pedido da tela da ilha mesmo no limite (104845).
    emit brightnessBubble(brightnessBubbleText(qBound(0, brightnessPercent() + steps * 5, 100)));
    // Mod: SetBrightness (104840) muda só o monitor da ilha (104839: uma ilha em cada monitor muda cada um).
    const BrightnessDisplay &display = m_brightness.displays.at(brightnessIndex());
    const int wanted = qBound(0, display.brightness + steps * display.maximum * 5 / 100, display.maximum);
    if (wanted != display.brightness)
        emit brightnessRequested(display.id, wanted);
}

void ControlCenterModel::setPower(const PowerState &state)
{
    if (state == m_power)
        return;
    m_power = state;
    emit changed();
}

// Dez degraus, e o raio carregando; carregando a 90% é o desenho fora da fileira (mod:
// BatteryGlyphFor, 33415).
QString ControlCenterModel::batteryIcon() const
{
    const int tenth = qBound(0, (batteryPercent() + 5) / 10, 10);
    const bool charging = batteryCharging();
    if (tenth >= 10)
        return charging ? QStringLiteral("battery-charging") : QStringLiteral("battery");
    if (charging && tenth == 9)
        return QStringLiteral("battery-charging-full");
    return (charging ? QStringLiteral("battery-charging-%1") : QStringLiteral("battery-%1")).arg(tenth);
}

void ControlCenterModel::chooseProfile(const QString &profile)
{
    if (profile != m_power.profile && m_power.profiles.contains(profile))
        emit profileRequested(profile);
}

// shortcut: só o Wi-Fi e o Bluetooth; a rede móvel (WWAN) do miniaplicativo do Plasma fica de
// fora até a ilha ter uma fonte dela.
void ControlCenterModel::toggleAirplane()
{
    if (!airplaneAvailable())
        return;
    if (!airplaneOn()) {
        m_airplaneWifi = wifiEnabled();
        m_airplaneBluetooth = bluetoothPowered();
        if (m_airplaneWifi)
            emit wifiEnabledRequested(false);
        if (m_airplaneBluetooth)
            emit poweredRequested(false);
        return;
    }
    const bool all = !m_airplaneWifi && !m_airplaneBluetooth;
    if (wifiAvailable() && (all || m_airplaneWifi))
        emit wifiEnabledRequested(true);
    if (bluetoothAvailable() && (all || m_airplaneBluetooth))
        emit poweredRequested(true);
    m_airplaneWifi = m_airplaneBluetooth = false;
}

void ControlCenterModel::setPillItems(bool battery, bool batteryPercent, bool brightness)
{
    if (battery == m_batteryItem && batteryPercent == m_batteryPercent && brightness == m_brightnessItem)
        return;
    m_batteryItem = battery;
    m_batteryPercent = batteryPercent;
    m_brightnessItem = brightness;
    emit changed();
}
