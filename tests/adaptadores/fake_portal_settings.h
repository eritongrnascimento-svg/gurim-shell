// Portal de configurações simulado (org.freedesktop.portal.Settings), para o
// barramento privado dos testes. Guarda a cor de destaque e o esquema de cores do
// espaço org.freedesktop.appearance e avisa as mudanças, como o portal do Plasma.
#pragma once

#include <QDBusAbstractAdaptor>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMetaType>
#include <QDBusVariant>
#include <QVariantMap>

struct PortalColor {
    double r, g, b;
};
Q_DECLARE_METATYPE(PortalColor)

inline QDBusArgument &operator<<(QDBusArgument &argument, const PortalColor &color)
{
    argument.beginStructure();
    argument << color.r << color.g << color.b;
    argument.endStructure();
    return argument;
}

inline const QDBusArgument &operator>>(const QDBusArgument &argument, PortalColor &color)
{
    argument.beginStructure();
    argument >> color.r >> color.g >> color.b;
    argument.endStructure();
    return argument;
}

using PortalNamespaces = QMap<QString, QVariantMap>;

class FakePortalSettingsAdaptor : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.portal.Settings")
public:
    explicit FakePortalSettingsAdaptor(QObject *parent) : QDBusAbstractAdaptor(parent) {}

    QVariantMap appearance;

public slots:
    PortalNamespaces ReadAll(const QStringList &namespaces)
    {
        Q_UNUSED(namespaces)
        return {{QStringLiteral("org.freedesktop.appearance"), appearance}};
    }

signals:
    void SettingChanged(const QString &group, const QString &key, const QDBusVariant &value);
};

class FakePortalSettings : public QObject {
    Q_OBJECT
public:
    FakePortalSettings(const QDBusConnection &bus, uint colorScheme, const PortalColor &accent)
        : m_bus(bus)
        , m_adaptor(new FakePortalSettingsAdaptor(this))
    {
        qDBusRegisterMetaType<PortalColor>();
        qDBusRegisterMetaType<PortalNamespaces>();
        m_adaptor->appearance = {{QStringLiteral("color-scheme"), colorScheme},
                                 {QStringLiteral("accent-color"), QVariant::fromValue(accent)}};
        m_bus.registerObject(QStringLiteral("/org/freedesktop/portal/desktop"), this);
        m_bus.registerService(QStringLiteral("org.freedesktop.portal.Desktop"));
    }

    ~FakePortalSettings() override
    {
        m_bus.unregisterService(QStringLiteral("org.freedesktop.portal.Desktop"));
        m_bus.unregisterObject(QStringLiteral("/org/freedesktop/portal/desktop"));
    }

    void set(const QString &key, const QVariant &value)
    {
        m_adaptor->appearance.insert(key, value);
        emit m_adaptor->SettingChanged(QStringLiteral("org.freedesktop.appearance"), key,
                                       QDBusVariant(value));
    }

private:
    QDBusConnection m_bus;
    FakePortalSettingsAdaptor *m_adaptor;
};
