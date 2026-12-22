// Um GeoClue2 simulado (org.freedesktop.GeoClue2), para o barramento privado dos testes: o Manager com
// `InUse` e um cliente por app (`/org/freedesktop/GeoClue2/Client/N`, com `Active` e `DesktopId`), que a
// introspecção do caminho dos clientes lista como filhos, como o GDBus faz. Só responde a leituras: a
// posição de ninguém existe, e o GeoClue2 do usuário nunca é chamado.
#pragma once

#include "fake_dbus_service.h"

namespace {
const QString kGeoManager = QStringLiteral("/org/freedesktop/GeoClue2/Manager");
const QString kGeoManagerInterface = QStringLiteral("org.freedesktop.GeoClue2.Manager");
const QString kGeoClientes = QStringLiteral("/org/freedesktop/GeoClue2/Client");
const QString kGeoClienteInterface = QStringLiteral("org.freedesktop.GeoClue2.Client");

QDBusConnection conexaoDoGeoclue(const QString &nome)
{
    return QDBusConnection::connectToBus(QDBusConnection::SessionBus, nome);
}
} // namespace

struct FakeGeoClue : FakeDbusService {
    FakeGeoClue()
        : FakeDbusService(conexaoDoGeoclue(QStringLiteral("geoclue")), QStringLiteral("org.freedesktop.GeoClue2"))
    {
        objects[kGeoManager][kGeoManagerInterface] = {{QStringLiteral("InUse"), false}, {QStringLiteral("AvailableAccuracyLevel"), uint(8)}};
        methods[QStringLiteral("org.freedesktop.DBus.Introspectable.Introspect")] = [this](const QDBusMessage &m) {
            QString xml = QStringLiteral("<node>");
            const QString prefixo = m.path() + QLatin1Char('/');
            for (auto it = objects.begin(); it != objects.end(); ++it)
                if (it.key().startsWith(prefixo) && !it.key().mid(prefixo.size()).contains(u'/'))
                    xml += QStringLiteral("<node name=\"%1\"/>").arg(it.key().mid(prefixo.size()));
            return m.createReply(xml + QStringLiteral("</node>"));
        };
    }

    // Um app com um cliente do GeoClue2 (ativo ou só criado).
    void cliente(int numero, const QString &desktopId, bool ativo)
    {
        objects[kGeoClientes + QLatin1Char('/') + QString::number(numero)][kGeoClienteInterface] = {
            {QStringLiteral("DesktopId"), desktopId}, {QStringLiteral("Active"), ativo}, {QStringLiteral("RequestedAccuracyLevel"), uint(6)}};
    }
    void ativa(int numero, bool ativo) { setProperty(kGeoClientes + QLatin1Char('/') + QString::number(numero), kGeoClienteInterface, QStringLiteral("Active"), ativo); }
    void emUso(bool usando) { setProperty(kGeoManager, kGeoManagerInterface, QStringLiteral("InUse"), usando); }
};
