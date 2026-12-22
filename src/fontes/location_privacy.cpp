#include "location_privacy.h"

#include "dbus_calls.h"

#include <KDesktopFile>

#include <QDBusServiceWatcher>
#include <QSharedPointer>
#include <QStandardPaths>
#include <QXmlStreamReader>

namespace {
const QString kService = QStringLiteral("org.freedesktop.GeoClue2");
const QString kManager = QStringLiteral("/org/freedesktop/GeoClue2/Manager");
const QString kManagerInterface = QStringLiteral("org.freedesktop.GeoClue2.Manager");
const QString kClients = QStringLiteral("/org/freedesktop/GeoClue2/Client");
const QString kClientInterface = QStringLiteral("org.freedesktop.GeoClue2.Client");
const QString kDBus = QStringLiteral("org.freedesktop.DBus");
}

LocationPrivacy::LocationPrivacy(const QDBusConnection &bus, QObject *parent) : PrivacySource(parent), m_bus(bus)
{
    // O serviço que chega ou sai, e o que muda no Manager (`InUse`) ou num cliente (`Active`).
    auto *watcher = new QDBusServiceWatcher(kService, m_bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, &LocationPrivacy::refresh);
    m_bus.connect(kService, QString(), DBusCalls::kProperties, QStringLiteral("PropertiesChanged"), this, SLOT(refresh()));
    // Se está instalado já se sabe antes de alguém querer (a opção esmaece com o motivo).
    refresh();
}

QString LocationPrivacy::nameOf(const QString &desktopId)
{
    if (desktopId.isEmpty())
        return {};
    const QString file = QStandardPaths::locate(QStandardPaths::ApplicationsLocation, desktopId + QStringLiteral(".desktop"));
    if (!file.isEmpty())
        if (const QString name = KDesktopFile(file).readName(); !name.isEmpty())
            return name;
    return desktopId;
}

void LocationPrivacy::start()
{
    refresh();
}

void LocationPrivacy::stop()
{
    ++m_serial;
}

void LocationPrivacy::finish(const QStringList &apps)
{
    publish(watching() ? apps : QStringList(), QString());
}

void LocationPrivacy::refresh()
{
    const int serial = ++m_serial;
    DBusCalls::call(m_bus, kDBus, QStringLiteral("/org/freedesktop/DBus"), kDBus, QStringLiteral("NameHasOwner"), {kService}, this,
                    [this, serial](const QDBusMessage &owned) {
                        if (serial != m_serial)
                            return;
                        if (owned.arguments().value(0).toBool()) {
                            DBusCalls::getAll(m_bus, kService, kManager, kManagerInterface, this, [this, serial](bool ok, const QVariantMap &props) {
                                if (serial != m_serial)
                                    return;
                                if (!ok)
                                    publish({}, tr("O GeoClue2 não respondeu"));
                                else if (!props.value(QStringLiteral("InUse")).toBool())
                                    finish({});
                                else if (watching())
                                    readClients();
                                else
                                    finish({});
                            });
                            return;
                        }
                        // Parado: o serviço só roda enquanto alguém usa; instalado, ele é ativado pelo barramento.
                        DBusCalls::call(m_bus, kDBus, QStringLiteral("/org/freedesktop/DBus"), kDBus, QStringLiteral("ListActivatableNames"), {},
                                        this, [this, serial](const QDBusMessage &names) {
                                            if (serial != m_serial)
                                                return;
                                            if (names.arguments().value(0).toStringList().contains(kService))
                                                finish({});
                                            else
                                                publish({}, tr("O GeoClue2 não está instalado"));
                                        });
                    });
}

// Quem usa: os clientes do GeoClue2 ativos. O serviço não lista os clientes, mas o caminho deles tem um
// filho por cliente (a introspecção do GDBus os mostra).
void LocationPrivacy::readClients()
{
    const int serial = m_serial;
    DBusCalls::call(m_bus, kService, kClients, QStringLiteral("org.freedesktop.DBus.Introspectable"), QStringLiteral("Introspect"), {}, this,
                    [this, serial](const QDBusMessage &reply) {
                        if (serial != m_serial)
                            return;
                        QStringList children;
                        QXmlStreamReader xml(reply.arguments().value(0).toString());
                        while (!xml.atEnd())
                            if (xml.readNext() == QXmlStreamReader::StartElement && xml.name() == QLatin1String("node")
                                && !xml.attributes().value(QLatin1String("name")).isEmpty())
                                children << xml.attributes().value(QLatin1String("name")).toString();
                        if (children.isEmpty()) {
                            // Em uso por quem não dá para saber qual.
                            finish({tr("um aplicativo")});
                            return;
                        }
                        auto names = QSharedPointer<QStringList>::create();
                        auto left = QSharedPointer<int>::create(int(children.size()));
                        for (const QString &child : children)
                            DBusCalls::getAll(m_bus, kService, kClients + QLatin1Char('/') + child, kClientInterface, this,
                                              [this, serial, names, left](bool ok, const QVariantMap &props) {
                                                  if (serial != m_serial)
                                                      return;
                                                  if (ok && props.value(QStringLiteral("Active")).toBool())
                                                      *names << nameOf(props.value(QStringLiteral("DesktopId")).toString());
                                                  if (--*left == 0) {
                                                      const QStringList known = distinct(*names);
                                                      finish(known.isEmpty() ? QStringList{tr("um aplicativo")} : known);
                                                  }
                                              });
                    });
}
