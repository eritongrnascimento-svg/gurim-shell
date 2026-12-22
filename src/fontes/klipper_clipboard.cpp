#include "klipper_clipboard.h"

#include "dbus_calls.h"

#include <QDBusServiceWatcher>

namespace {
const QString kService = QStringLiteral("org.kde.klipper");
const QString kPath = QStringLiteral("/klipper");
const QString kInterface = QStringLiteral("org.kde.klipper.klipper");
}

KlipperClipboard::KlipperClipboard(const QDBusConnection &bus, QObject *parent)
    : QObject(parent)
    , m_bus(bus)
{
    auto *watcher = new QDBusServiceWatcher(kService, m_bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [this](const QString &, const QString &, const QString &owner) { setAvailable(!owner.isEmpty()); });
    const QString dbus = QStringLiteral("org.freedesktop.DBus");
    DBusCalls::call(m_bus, dbus, QStringLiteral("/org/freedesktop/DBus"), dbus, QStringLiteral("NameHasOwner"), {kService}, this,
                    [this](const QDBusMessage &reply) { setAvailable(reply.arguments().value(0).toBool() || m_available); });
    m_bus.connect(kService, kPath, kInterface, QStringLiteral("clipboardHistoryUpdated"), this, SLOT(onHistoryUpdated()));
}

void KlipperClipboard::setAvailable(bool available)
{
    if (available == m_available)
        return;
    m_available = available;
    emit availableChanged();
}

void KlipperClipboard::setWanted(QObject *client, bool wanted)
{
    if (wanted && !m_clients.contains(client)) {
        m_clients.insert(client);
        connect(client, &QObject::destroyed, this, [this](QObject *gone) { setWanted(gone, false); });
    } else if (!wanted) {
        m_clients.remove(client);
    }
}

void KlipperClipboard::onHistoryUpdated()
{
    if (!watching())
        return;
    // Só o texto do item de cima, direto a quem ouve: nada é guardado aqui.
    DBusCalls::call(m_bus, kService, kPath, kInterface, QStringLiteral("getClipboardContents"), {}, this, [this](const QDBusMessage &reply) {
        if (reply.type() == QDBusMessage::ReplyMessage && watching())
            emit copied(reply.arguments().value(0).toString());
    });
}
