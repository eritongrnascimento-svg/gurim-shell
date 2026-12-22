// Ponto de entrada dos testes de adaptador do barramento do sistema.
#pragma once

#include "teste.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>

// Teste de adaptador do barramento do sistema (NetworkManager, BlueZ): além do barramento
// privado, troca o barramento do sistema por ele antes de qualquer uso do D-Bus, e confere
// com um nome-sentinela que o "sistema" é mesmo o barramento privado. Sem isso, as
// bibliotecas falariam com o Wi-Fi e o Bluetooth de verdade.
template<typename TestClass>
int ilhaRunSystemBusTest(int argc, char **argv)
{
    const QByteArray privado = qgetenv("DBUS_SESSION_BUS_ADDRESS");
    if (!qEnvironmentVariableIsSet("ILHA_BARRAMENTO_PRIVADO") || privado.isEmpty()) {
        std::fputs("Este teste só roda em um barramento D-Bus privado. "
                   "Use o comando único de testes do README.\n", stderr);
        return 1;
    }
    qputenv("DBUS_SYSTEM_BUS_ADDRESS", privado);
    qputenv("QT_QPA_PLATFORM", "offscreen");
    qputenv("QT_QUICK_BACKEND", "software");
    qputenv("QT_SCALE_FACTOR", "1");
    qputenv("LC_ALL", "pt_BR.UTF-8");
    QGuiApplication app(argc, argv);
    const QString sentinela = QStringLiteral("org.kde.ilha.TesteSentinela");
    QDBusConnection::sessionBus().registerService(sentinela);
    if (!QDBusConnection::systemBus().interface()
        || !QDBusConnection::systemBus().interface()->isServiceRegistered(sentinela).value()) {
        std::fputs("O barramento do sistema não é o privado; o teste não roda.\n", stderr);
        return 1;
    }
    QDBusConnection::sessionBus().unregisterService(sentinela);
    TestClass test;
    return QTest::qExec(&test, argc, argv);
}

#define ILHA_SYSTEM_DBUS_TEST_MAIN(TestClass) \
    int main(int argc, char **argv) { return ilhaRunSystemBusTest<TestClass>(argc, argv); }
