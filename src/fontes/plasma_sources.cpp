#include "plasma_sources.h"

#include "dbus_calls.h"

#include <QDBusServiceWatcher>

using namespace DBusCalls;

namespace {
const QString kKWin = QStringLiteral("org.kde.KWin");
const QString kNightLightPath = QStringLiteral("/org/kde/KWin/NightLight");
const QString kNightLight = QStringLiteral("org.kde.KWin.NightLight");

const QString kNotifications = QStringLiteral("org.freedesktop.Notifications");
const QString kNotificationsPath = QStringLiteral("/org/freedesktop/Notifications");

const QString kBrightness = QStringLiteral("org.kde.ScreenBrightness");
const QString kBrightnessPath = QStringLiteral("/org/kde/ScreenBrightness");
const QString kDisplay = QStringLiteral("org.kde.ScreenBrightness.Display");
} // namespace

KWinNightLight::KWinNightLight(const QDBusConnection &bus, QObject *parent)
    : SwitchSource(parent)
    , m_bus(bus)
{
    watch(m_bus, kKWin, kNightLightPath, this, SLOT(reload()));
    reload();
}

void KWinNightLight::reload()
{
    getAll(m_bus, kKWin, kNightLightPath, kNightLight, this, [this](bool ok, const QVariantMap &properties) {
        SwitchState state;
        state.available = ok && properties.value(QStringLiteral("available")).toBool();
        state.configured = properties.value(QStringLiteral("enabled")).toBool();
        state.on = state.configured && !properties.value(QStringLiteral("inhibited")).toBool();
        if (!ok)
            m_cookie = 0; // o KWin que volta não guarda a suspensão
        if (state == m_state)
            return;
        m_state = state;
        emit changed();
    });
}

void KWinNightLight::setOn(bool on)
{
    if (!m_state.available || !m_state.configured)
        return;
    if (!on && m_state.on && m_cookie == 0) {
        call(m_bus, kKWin, kNightLightPath, kNightLight, QStringLiteral("inhibit"), {}, this, [this](const QDBusMessage &reply) {
            if (reply.type() == QDBusMessage::ReplyMessage)
                m_cookie = reply.arguments().value(0).toUInt();
            reload();
        });
    } else if (on && m_cookie != 0) {
        // shortcut: só desfaz a suspensão da própria ilha; a de outro programa fica.
        call(m_bus, kKWin, kNightLightPath, kNightLight, QStringLiteral("uninhibit"), {QVariant::fromValue(m_cookie)});
        m_cookie = 0;
        reload();
    }
}

PlasmaDoNotDisturb::PlasmaDoNotDisturb(const QDBusConnection &bus, QObject *parent)
    : SwitchSource(parent)
    , m_bus(bus)
{
    watch(m_bus, kNotifications, kNotificationsPath, this, SLOT(reload()));
    reload();
}

void PlasmaDoNotDisturb::reload()
{
    getAll(m_bus, kNotifications, kNotificationsPath, kNotifications, this, [this](bool ok, const QVariantMap &properties) {
        SwitchState state;
        // Outro servidor de notificações não tem a propriedade: sem o controle.
        state.available = ok && properties.contains(QStringLiteral("Inhibited"));
        state.on = properties.value(QStringLiteral("Inhibited")).toBool();
        if (!ok)
            m_cookie = 0;
        if (state == m_state)
            return;
        m_state = state;
        emit changed();
    });
}

void PlasmaDoNotDisturb::setOn(bool on)
{
    if (!m_state.available)
        return;
    if (on && !m_state.on) {
        call(m_bus, kNotifications, kNotificationsPath, kNotifications, QStringLiteral("Inhibit"),
             {QStringLiteral("ilha"), tr("Não incomodar"), QVariantMap()}, this, [this](const QDBusMessage &reply) {
                 if (reply.type() == QDBusMessage::ReplyMessage)
                     m_cookie = reply.arguments().value(0).toUInt();
                 reload();
             });
    } else if (!on && m_state.on) {
        if (m_cookie != 0)
            call(m_bus, kNotifications, kNotificationsPath, kNotifications, QStringLiteral("UnInhibit"), {QVariant::fromValue(m_cookie)});
        else
            call(m_bus, QStringLiteral("org.kde.kglobalaccel"), QStringLiteral("/component/plasmashell"),
                 QStringLiteral("org.kde.kglobalaccel.Component"), QStringLiteral("invokeShortcut"),
                 {QStringLiteral("toggle do not disturb")});
        m_cookie = 0;
        reload();
    }
}

PowerDevilBrightness::PowerDevilBrightness(const QDBusConnection &bus, QObject *parent)
    : BrightnessSource(parent)
    , m_bus(bus)
{
    auto *watcher = new QDBusServiceWatcher(kBrightness, m_bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, &PowerDevilBrightness::reload);
    m_bus.connect(kBrightness, kBrightnessPath, kBrightness, QStringLiteral("DisplayAdded"), this, SLOT(reload()));
    m_bus.connect(kBrightness, kBrightnessPath, kBrightness, QStringLiteral("DisplayRemoved"), this, SLOT(reload()));
    m_bus.connect(kBrightness, kBrightnessPath, kBrightness, QStringLiteral("BrightnessChanged"), this,
                  SLOT(brightnessChanged(QString, int)));
    m_bus.connect(kBrightness, kBrightnessPath, kBrightness, QStringLiteral("BrightnessRangeChanged"), this,
                  SLOT(rangeChanged(QString, int, int)));
    reload();
}

void PowerDevilBrightness::reload()
{
    const int generation = ++m_generation;
    getAll(m_bus, kBrightness, kBrightnessPath, kBrightness, this, [this, generation](bool ok, const QVariantMap &properties) {
        if (generation != m_generation)
            return;
        const QStringList names = properties.value(QStringLiteral("DisplaysDBusNames")).toStringList();
        auto finish = [this](BrightnessState state) {
            if (state == m_state)
                return;
            m_state = state;
            emit changed();
        };
        if (!ok || names.isEmpty()) {
            finish(BrightnessState{ok, {}});
            return;
        }
        // Uma pergunta por tela; o estado muda quando todas responderam.
        auto displays = std::make_shared<QList<BrightnessDisplay>>(names.size());
        auto waiting = std::make_shared<int>(names.size());
        for (int i = 0; i < names.size(); ++i)
            getAll(m_bus, kBrightness, kBrightnessPath + QLatin1Char('/') + names[i], kDisplay, this,
                   [this, generation, displays, waiting, finish, i, name = names[i]](bool ok, const QVariantMap &display) {
                       if (generation != m_generation)
                           return;
                       if (ok)
                           (*displays)[i] = {name, display.value(QStringLiteral("Label")).toString(),
                                             display.value(QStringLiteral("Brightness")).toInt(),
                                             display.value(QStringLiteral("MaxBrightness")).toInt(),
                                             display.value(QStringLiteral("IsInternal")).toBool()};
                       if (--*waiting > 0)
                           return;
                       BrightnessState state{true, {}};
                       for (const BrightnessDisplay &d : std::as_const(*displays))
                           if (!d.id.isEmpty() && d.maximum > 0)
                               state.displays << d;
                       finish(state);
                   });
    });
}

void PowerDevilBrightness::brightnessChanged(const QString &display, int brightness)
{
    for (BrightnessDisplay &d : m_state.displays)
        if (d.id == display && d.brightness != brightness) {
            d.brightness = brightness;
            emit changed();
        }
}

void PowerDevilBrightness::rangeChanged(const QString &display, int maximum, int brightness)
{
    for (BrightnessDisplay &d : m_state.displays)
        if (d.id == display) {
            d.maximum = maximum;
            d.brightness = brightness;
            emit changed();
        }
}

void PowerDevilBrightness::setBrightness(const QString &display, int value)
{
    // flags 0: sem pedir que o PowerDevil esconda o aviso de brilho na tela.
    // shortcut: o valor da opção de esconder o aviso não está numa interface instalada; com
    // ele confirmado no código do PowerDevil, passar a opção.
    call(m_bus, kBrightness, kBrightnessPath + QLatin1Char('/') + display, kDisplay, QStringLiteral("SetBrightness"),
         {value, QVariant::fromValue(uint(0))});
}
