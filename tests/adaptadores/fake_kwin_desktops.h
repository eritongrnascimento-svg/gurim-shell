// O VirtualDesktopManager do KWin simulado (org.kde.KWin, /VirtualDesktopManager), para o barramento
// privado dos testes, e o kglobalaccel que atende a Visão geral: a lista (`desktops`, a(iss), a
// posição contando de 0), a atual (`current`) e os métodos createDesktop, removeDesktop e
// setDesktopName só mexem na lista dele e anotam a chamada. Como o KWin de verdade (o XML dele,
// /usr/share/dbus-1/interfaces/org.kde.KWin.VirtualDesktopManager.xml), avisa só pelos sinais da
// interface (currentChanged, countChanged, desktopCreated, desktopRemoved, desktopDataChanged), nunca
// por PropertiesChanged. Nenhuma área de trabalho de verdade é trocada, criada, fechada nem renomeada.
#pragma once

#include "fake_dbus_service.h"
#include "fontes/kwin_desktops.h"

namespace {
const QString kGerente = QStringLiteral("/VirtualDesktopManager");
const QString kInterfaceDoGerente = QStringLiteral("org.kde.KWin.VirtualDesktopManager");

QDBusConnection conexaoKwin(const QString &nome)
{
    return QDBusConnection::connectToBus(QDBusConnection::SessionBus, nome);
}
} // namespace

struct FakeKwinDesktops : FakeDbusService {
    // As áreas (id, nome) na ordem, e a atual.
    QList<DesktopInfo> areas;
    QString atual;
    int proximo = 1;
    // Cada atalho global pedido ao kglobalaccel.
    QStringList atalhos;

    explicit FakeKwinDesktops(const QStringList &nomes = {QString(), QStringLiteral("Trabalho"), QString()})
        : FakeDbusService(conexaoKwin(QStringLiteral("kwin")), QStringLiteral("org.kde.KWin"))
        , m_conexao(conexaoKwin(QStringLiteral("kwin")))
    {
        qDBusRegisterMetaType<KwinDesktopData>();
        qDBusRegisterMetaType<QList<KwinDesktopData>>();
        m_conexao.registerService(QStringLiteral("org.kde.kglobalaccel"));
        for (const QString &nome : nomes)
            areas.append({QStringLiteral("area-%1").arg(proximo++), nome});
        atual = areas.value(0).id;
        publicar();
        // Escrever `current` troca de área e avisa com currentChanged, como o KWin.
        methods[QStringLiteral("org.freedesktop.DBus.Properties.Set")] = [this](const QDBusMessage &m) {
            if (m.arguments().value(1).toString() == QLatin1String("current"))
                trocaPara(m.arguments().value(2).value<QDBusVariant>().variant().toString());
            return m.createReply();
        };
        methods[kInterfaceDoGerente + QStringLiteral(".createDesktop")] = [this](const QDBusMessage &m) {
            const DesktopInfo nova{QStringLiteral("area-%1").arg(proximo++), m.arguments().value(1).toString()};
            const int posicao = qBound(0, int(m.arguments().value(0).toUInt()), int(areas.size()));
            areas.insert(posicao, nova);
            publicar();
            emitSignal(kGerente, kInterfaceDoGerente, QStringLiteral("desktopCreated"), {nova.id, QVariant::fromValue(dado(posicao))});
            emitSignal(kGerente, kInterfaceDoGerente, QStringLiteral("countChanged"), {uint(areas.size())});
            return m.createReply();
        };
        methods[kInterfaceDoGerente + QStringLiteral(".removeDesktop")] = [this](const QDBusMessage &m) {
            const QString id = m.arguments().value(0).toString();
            for (int i = 0; i < areas.size(); ++i) {
                if (areas[i].id != id)
                    continue;
                areas.removeAt(i);
                if (property(kGerente, kInterfaceDoGerente, QStringLiteral("current")).toString() == id)
                    atual = areas.value(qMin(i, int(areas.size()) - 1)).id;
                else
                    atual = property(kGerente, kInterfaceDoGerente, QStringLiteral("current")).toString();
                publicar();
                emitSignal(kGerente, kInterfaceDoGerente, QStringLiteral("desktopRemoved"), {id});
                emitSignal(kGerente, kInterfaceDoGerente, QStringLiteral("countChanged"), {uint(areas.size())});
                emitSignal(kGerente, kInterfaceDoGerente, QStringLiteral("currentChanged"), {atual});
                return m.createReply();
            }
            return m.createErrorReply(QStringLiteral("org.kde.KWin.Error"), QStringLiteral("sem essa área"));
        };
        methods[kInterfaceDoGerente + QStringLiteral(".setDesktopName")] = [this](const QDBusMessage &m) {
            const QString id = m.arguments().value(0).toString();
            for (int i = 0; i < areas.size(); ++i) {
                if (areas[i].id != id)
                    continue;
                areas[i].name = m.arguments().value(1).toString();
                publicar();
                emitSignal(kGerente, kInterfaceDoGerente, QStringLiteral("desktopDataChanged"), {id, QVariant::fromValue(dado(i))});
                return m.createReply();
            }
            return m.createErrorReply(QStringLiteral("org.kde.KWin.Error"), QStringLiteral("sem essa área"));
        };
        methods[QStringLiteral("org.kde.kglobalaccel.Component.invokeShortcut")] = [this](const QDBusMessage &m) {
            atalhos << m.path() + QLatin1Char(' ') + m.arguments().value(0).toString();
            return m.createReply();
        };
    }
    ~FakeKwinDesktops() override
    {
        m_conexao.unregisterService(QStringLiteral("org.kde.kglobalaccel"));
    }

    KwinDesktopData dado(int i) const { return {i, areas[i].id, areas[i].name}; }

    // Põe a lista e a atual nas propriedades, sem avisar (quem avisa são os sinais de cada mudança).
    void publicar()
    {
        QList<KwinDesktopData> lista;
        for (int i = 0; i < areas.size(); ++i)
            lista.append(dado(i));
        auto &propriedades = objects[kGerente][kInterfaceDoGerente];
        propriedades[QStringLiteral("desktops")] = QVariant::fromValue(lista);
        propriedades[QStringLiteral("current")] = atual;
        propriedades[QStringLiteral("count")] = uint(areas.size());
    }
    // O usuário trocou de área pelo teclado, sem a ilha.
    void trocaPara(const QString &id)
    {
        atual = id;
        publicar();
        emitSignal(kGerente, kInterfaceDoGerente, QStringLiteral("currentChanged"), {id});
    }
    // A área que está na posição `i` na ordem atual.
    QString idDe(int i) const { return areas.value(i).id; }

private:
    QDBusConnection m_conexao;
};
