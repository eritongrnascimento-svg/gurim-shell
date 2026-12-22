// A interface de scripts do KWin simulada (org.kde.KWin, /Scripting), para o barramento
// privado dos testes: só anota o que foi pedido. Nenhum script é carregado em KWin algum.
#pragma once

#include <QDBusConnection>
#include <QObject>
#include <QStringList>

class FakeKWinScripting : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.kwin.Scripting")
public:
    explicit FakeKWinScripting(const QDBusConnection &bus) : m_bus(bus)
    {
        m_bus.registerObject(QStringLiteral("/Scripting"), this, QDBusConnection::ExportScriptableSlots);
        m_bus.registerService(QStringLiteral("org.kde.KWin"));
    }
    ~FakeKWinScripting() override
    {
        m_bus.unregisterService(QStringLiteral("org.kde.KWin"));
        m_bus.unregisterObject(QStringLiteral("/Scripting"));
    }

    QStringList calls;
    // Quantos pedidos de carregar recusar (-1), como o KWin que ainda desfaz a cópia antiga.
    int refusals = 0;

public slots:
    Q_SCRIPTABLE bool unloadScript(const QString &name)
    {
        calls << QStringLiteral("unloadScript ") + name;
        emit called();
        return true;
    }
    Q_SCRIPTABLE int loadScript(const QString &file, const QString &name)
    {
        calls << QStringLiteral("loadScript %1 %2").arg(file, name);
        emit called();
        if (refusals > 0) {
            --refusals;
            return -1;
        }
        return 0;
    }
    Q_SCRIPTABLE void start()
    {
        calls << QStringLiteral("start");
        emit called();
    }

signals:
    void called();

private:
    QDBusConnection m_bus;
};
