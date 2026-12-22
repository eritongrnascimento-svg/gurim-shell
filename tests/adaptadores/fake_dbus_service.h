// Um serviço D-Bus simulado e genérico, para o barramento privado dos testes: objetos com
// interfaces e propriedades guardadas em mapas, as interfaces padrão (Properties,
// ObjectManager, Introspectable) respondidas sozinhas, e métodos próprios por função.
// Anota cada chamada; uma chamada sem resposta conhecida fica em `unhandled` e volta erro,
// para o teste ver o que a biblioteca pediu.
#pragma once

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusVariant>
#include <QDBusVirtualObject>
#include <QHash>
#include <QStringList>
#include <QVariantMap>
#include <functional>

using FakeInterfaces = QMap<QString, QVariantMap>;
using FakeManagedObjects = QMap<QDBusObjectPath, FakeInterfaces>;

class FakeDbusService : public QDBusVirtualObject {
    Q_OBJECT
public:
    // Responde a uma chamada (cria a resposta a partir da mensagem).
    using Method = std::function<QDBusMessage(const QDBusMessage &)>;

    FakeDbusService(const QDBusConnection &bus, const QString &service)
        : m_bus(bus)
        , m_service(service)
    {
        qDBusRegisterMetaType<FakeInterfaces>();
        qDBusRegisterMetaType<FakeManagedObjects>();
        m_bus.registerVirtualObject(QStringLiteral("/"), this, QDBusConnection::SubPath);
        m_bus.registerService(service);
    }
    ~FakeDbusService() override
    {
        m_bus.unregisterService(m_service);
        m_bus.unregisterObject(QStringLiteral("/"), QDBusConnection::UnregisterTree);
    }

    // Caminho → interface → propriedades.
    QMap<QString, FakeInterfaces> objects;
    // "interface.Membro" → resposta.
    QHash<QString, Method> methods;
    // Cada chamada recebida: "caminho interface.Membro".
    QStringList calls;
    QStringList unhandled;

    QVariant property(const QString &path, const QString &interface, const QString &name) const
    {
        return objects.value(path).value(interface).value(name);
    }

    // Muda propriedades e avisa (org.freedesktop.DBus.Properties.PropertiesChanged).
    void setProperties(const QString &path, const QString &interface, const QVariantMap &changed)
    {
        for (auto it = changed.begin(); it != changed.end(); ++it)
            objects[path][interface][it.key()] = it.value();
        QDBusMessage signal = QDBusMessage::createSignal(path, QStringLiteral("org.freedesktop.DBus.Properties"),
                                                         QStringLiteral("PropertiesChanged"));
        signal << interface << changed << QStringList();
        m_bus.send(signal);
    }
    void setProperty(const QString &path, const QString &interface, const QString &name, const QVariant &value)
    {
        setProperties(path, interface, {{name, value}});
    }
    // Um sinal qualquer de um objeto.
    void emitSignal(const QString &path, const QString &interface, const QString &name, const QVariantList &args)
    {
        QDBusMessage signal = QDBusMessage::createSignal(path, interface, name);
        signal.setArguments(args);
        m_bus.send(signal);
    }

    QString introspect(const QString &path) const override
    {
        Q_UNUSED(path)
        return {};
    }

    bool handleMessage(const QDBusMessage &message, const QDBusConnection &connection) override
    {
        const QString path = message.path();
        const QString interface = message.interface();
        const QString member = message.member();
        const QVariantList args = message.arguments();
        calls << path + QLatin1Char(' ') + interface + QLatin1Char('.') + member;
        QDBusMessage reply;
        if (const auto method = methods.constFind(interface + QLatin1Char('.') + member); method != methods.cend()) {
            reply = (*method)(message);
        } else if (interface == QLatin1String("org.freedesktop.DBus.Properties") && member == QLatin1String("GetAll")) {
            reply = message.createReply(QVariant::fromValue(objects.value(path).value(args.value(0).toString())));
        } else if (interface == QLatin1String("org.freedesktop.DBus.Properties") && member == QLatin1String("Get")
                   && objects.value(path).value(args.value(0).toString()).contains(args.value(1).toString())) {
            reply = message.createReply(QVariant::fromValue(QDBusVariant(property(path, args.value(0).toString(), args.value(1).toString()))));
        } else if (interface == QLatin1String("org.freedesktop.DBus.Properties") && member == QLatin1String("Set")) {
            setProperty(path, args.value(0).toString(), args.value(1).toString(), args.value(2).value<QDBusVariant>().variant());
            reply = message.createReply();
        } else if (interface == QLatin1String("org.freedesktop.DBus.ObjectManager") && member == QLatin1String("GetManagedObjects")) {
            FakeManagedObjects managed;
            const QString prefix = path == QLatin1String("/") ? path : path + QLatin1Char('/');
            for (auto it = objects.begin(); it != objects.end(); ++it)
                if (it.key().startsWith(prefix))
                    managed.insert(QDBusObjectPath(it.key()), it.value());
            reply = message.createReply(QVariant::fromValue(managed));
        } else if (interface == QLatin1String("org.freedesktop.DBus.Introspectable")) {
            reply = message.createReply(QStringLiteral("<node/>"));
        } else {
            unhandled << calls.last();
            reply = message.createErrorReply(QDBusError::UnknownMethod, calls.last());
        }
        connection.send(reply);
        return true;
    }

private:
    QDBusConnection m_bus;
    QString m_service;
};
