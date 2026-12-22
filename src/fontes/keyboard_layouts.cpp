#include "keyboard_layouts.h"

#include "dbus_calls.h"

#include <QDBusMetaType>
#include <QDBusServiceWatcher>

namespace {
const QString kService = QStringLiteral("org.kde.keyboard");
const QString kPath = QStringLiteral("/Layouts");
const QString kInterface = QStringLiteral("org.kde.KeyboardLayouts");
}

KeyboardLayouts::KeyboardLayouts(const QDBusConnection &bus, const QString &evdevPath, QObject *parent)
    : QObject(parent)
    , m_bus(bus)
    , m_languages(evdevPath)
{
    qDBusRegisterMetaType<KeyboardLayoutInfo>();
    qDBusRegisterMetaType<QList<KeyboardLayoutInfo>>();
    // O que o mod vigia com eventos do Windows (110489-110504): aqui, o serviço que chega ou sai e
    // os dois sinais dele (o serviço não manda PropertiesChanged): o layout que muda e a lista que
    // muda (um layout posto ou tirado nas Configurações do Sistema).
    auto *watcher = new QDBusServiceWatcher(kService, m_bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, [this](const QString &, const QString &, const QString &owner) {
        setAvailable(!owner.isEmpty());
        refresh();
    });
    const QString dbus = QStringLiteral("org.freedesktop.DBus");
    DBusCalls::call(m_bus, dbus, QStringLiteral("/org/freedesktop/DBus"), dbus, QStringLiteral("NameHasOwner"), {kService}, this,
                    [this](const QDBusMessage &reply) { setAvailable(reply.arguments().value(0).toBool() || m_state.available); });
    for (const char *signal : {"layoutChanged", "layoutListChanged"})
        m_bus.connect(kService, kPath, kInterface, QString::fromLatin1(signal), this, SLOT(refresh()));
}

void KeyboardLayouts::setAvailable(bool available)
{
    if (available == m_state.available)
        return;
    m_state = {};
    m_state.available = available;
    emit changed();
    emit availableChanged();
}

void KeyboardLayouts::setWanted(QObject *client, bool wanted)
{
    const bool was = watching();
    if (wanted && !m_clients.contains(client)) {
        m_clients.insert(client);
        connect(client, &QObject::destroyed, this, [this](QObject *gone) { setWanted(gone, false); });
    } else if (!wanted) {
        m_clients.remove(client);
    }
    if (watching() && !was) {
        refresh();
    } else if (!watching() && was) {
        // Ninguém quer: a lista esvazia (mod: 110484-110486), sem deixar de saber se o serviço está lá.
        KeyboardState empty;
        empty.available = m_state.available;
        if (empty != m_state) {
            m_state = empty;
            emit changed();
        }
    }
}

void KeyboardLayouts::refresh()
{
    if (!watching())
        return;
    if (m_loading) {
        m_again = true;
        return;
    }
    m_loading = true;
    // A lista e, depois, qual é o atual: duas perguntas em fila, e só a resposta das duas muda o estado.
    DBusCalls::call(m_bus, kService, kPath, kInterface, QStringLiteral("getLayoutsList"), {}, this, [this](const QDBusMessage &list) {
        if (list.type() != QDBusMessage::ReplyMessage) {
            finish({});
            return;
        }
        auto layouts = qdbus_cast<QList<KeyboardLayoutInfo>>(list.arguments().value(0).value<QDBusArgument>());
        for (KeyboardLayoutInfo &layout : layouts) {
            const LayoutLanguage found = m_languages.of(layout.shortName);
            layout.language = found.language;
            layout.locale = found.locale;
        }
        DBusCalls::call(m_bus, kService, kPath, kInterface, QStringLiteral("getLayout"), {}, this, [this, layouts](const QDBusMessage &current) {
            if (current.type() != QDBusMessage::ReplyMessage) {
                finish({});
                return;
            }
            KeyboardState state;
            state.available = true;
            state.layouts = layouts;
            const int index = current.arguments().value(0).toInt();
            state.current = index >= 0 && index < layouts.size() ? index : -1;
            finish(state);
        });
    });
}

void KeyboardLayouts::finish(const KeyboardState &state)
{
    m_loading = false;
    if (!watching())
        return;
    const bool availability = state.available != m_state.available;
    if (state != m_state) {
        m_state = state;
        emit changed();
    }
    if (availability)
        emit availableChanged();
    if (m_again) {
        m_again = false;
        refresh();
    }
}

void KeyboardLayouts::setLayout(int index)
{
    if (index < 0 || index >= m_state.layouts.size())
        return;
    // O estado novo vem do sinal `layoutChanged`.
    DBusCalls::call(m_bus, kService, kPath, kInterface, QStringLiteral("setLayout"), {QVariant::fromValue<uint>(uint(index))});
}
