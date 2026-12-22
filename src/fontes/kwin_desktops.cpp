#include "kwin_desktops.h"

#include "dbus_calls.h"

#include <QDBusMetaType>
#include <QDBusServiceWatcher>
#include <QDBusVariant>

#include <algorithm>

namespace {
const QString kService = QStringLiteral("org.kde.KWin");
const QString kPath = QStringLiteral("/VirtualDesktopManager");
const QString kInterface = QStringLiteral("org.kde.KWin.VirtualDesktopManager");
}

KwinDesktops::KwinDesktops(const QDBusConnection &bus, QObject *parent)
    : QObject(parent)
    , m_bus(bus)
{
    qDBusRegisterMetaType<KwinDesktopData>();
    qDBusRegisterMetaType<QList<KwinDesktopData>>();
    // O que o mod vigia no registro (RegNotifyChangeKeyValue, 65686): aqui, o KWin que chega ou
    // sai e os sinais do XML dele (o KWin não manda PropertiesChanged neste objeto): a atual que
    // muda, e as áreas criadas, fechadas ou renomeadas. As propriedades também, por garantia.
    auto *watcher = new QDBusServiceWatcher(kService, m_bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, [this](const QString &, const QString &, const QString &owner) {
        setAvailable(!owner.isEmpty());
        refresh();
    });
    const QString dbus = QStringLiteral("org.freedesktop.DBus");
    DBusCalls::call(m_bus, dbus, QStringLiteral("/org/freedesktop/DBus"), dbus, QStringLiteral("NameHasOwner"), {kService}, this,
                    [this](const QDBusMessage &reply) { setAvailable(reply.arguments().value(0).toBool() || m_state.available); });
    m_bus.connect(kService, kPath, DBusCalls::kProperties, QStringLiteral("PropertiesChanged"), this, SLOT(refresh()));
    for (const char *signal : {"currentChanged", "countChanged", "desktopCreated", "desktopRemoved", "desktopDataChanged"})
        m_bus.connect(kService, kPath, kInterface, QString::fromLatin1(signal), this, SLOT(refresh()));
}

void KwinDesktops::setAvailable(bool available)
{
    if (available == m_state.available)
        return;
    m_state = {};
    m_state.available = available;
    emit changed();
    emit availableChanged();
}

void KwinDesktops::setWanted(QObject *client, bool wanted)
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
        // Ninguém quer: a lista esvazia (mod: 110961-110964), sem deixar de saber se o KWin está lá.
        DesktopsState empty;
        empty.available = m_state.available;
        if (empty != m_state) {
            m_state = empty;
            emit changed();
        }
    }
}

void KwinDesktops::refresh()
{
    if (!watching())
        return;
    if (m_loading) {
        m_again = true;
        return;
    }
    m_loading = true;
    DBusCalls::getAll(m_bus, kService, kPath, kInterface, this, [this](bool ok, const QVariantMap &properties) {
        m_loading = false;
        if (!watching())
            return;
        DesktopsState state;
        state.available = ok;
        if (ok) {
            state.currentId = properties.value(QStringLiteral("current")).toString();
            QList<KwinDesktopData> list = qdbus_cast<QList<KwinDesktopData>>(properties.value(QStringLiteral("desktops")));
            std::stable_sort(list.begin(), list.end(), [](const KwinDesktopData &a, const KwinDesktopData &b) { return a.position < b.position; });
            for (const KwinDesktopData &data : std::as_const(list))
                state.desktops.append({data.id, data.name});
        }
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
    });
}

void KwinDesktops::switchTo(const QString &id)
{
    // `current` se escreve pelo Properties.Set (o KWin a deixa trocar), e a leitura vem do sinal.
    DBusCalls::call(m_bus, kService, kPath, DBusCalls::kProperties, QStringLiteral("Set"),
                    {kInterface, QStringLiteral("current"), QVariant::fromValue(QDBusVariant(id))});
}

void KwinDesktops::create()
{
    // A posição conta de 0: depois da última é o tamanho da lista.
    DBusCalls::call(m_bus, kService, kPath, kInterface, QStringLiteral("createDesktop"),
                    {QVariant::fromValue<uint>(uint(m_state.desktops.size())), QString()});
}

void KwinDesktops::remove(const QString &id)
{
    DBusCalls::call(m_bus, kService, kPath, kInterface, QStringLiteral("removeDesktop"), {id});
}

void KwinDesktops::rename(const QString &id, const QString &name)
{
    DBusCalls::call(m_bus, kService, kPath, kInterface, QStringLiteral("setDesktopName"), {id, name});
}

void KwinDesktops::showOverview()
{
    // A Visão geral é um atalho global do KWin; quem o atende é o kglobalaccel (a mesma via que
    // a ilha já usa em plasma_sources.cpp).
    DBusCalls::call(m_bus, QStringLiteral("org.kde.kglobalaccel"), QStringLiteral("/component/kwin"),
                    QStringLiteral("org.kde.kglobalaccel.Component"), QStringLiteral("invokeShortcut"),
                    {QStringLiteral("Overview")});
}
