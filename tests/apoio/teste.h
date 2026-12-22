// Pontos de entrada dos testes. Protegem a sessão de quem roda um teste à mão:
// nunca abrem janela no compositor real nem sobem serviços no barramento da sessão.
#pragma once

#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QTemporaryDir>
#include <QTest>
#include <cstdio>

template<typename TestClass, typename App = QGuiApplication>
int ilhaRunTest(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    qputenv("QT_QUICK_BACKEND", "software");
    qputenv("QT_SCALE_FACTOR", "1");
    qputenv("LC_ALL", "pt_BR.UTF-8"); // o idioma do sistema não muda o resultado
    App app(argc, argv);
    TestClass test;
    return QTest::qExec(&test, argc, argv);
}

// Teste do que usa o KIO, que grava por conta própria (o cache das miniaturas, os soquetes dos
// workers) e mostra diálogos de widgets: um QApplication (`App`) fora da tela, num barramento
// privado, com a pasta pessoal, as pastas XDG e a de execução numa pasta temporária.
template<typename TestClass, typename App>
int ilhaRunKioTest(int argc, char **argv)
{
    if (!qEnvironmentVariableIsSet("ILHA_BARRAMENTO_PRIVADO")) {
        std::fputs("Este teste só roda em um barramento D-Bus privado. "
                   "Use o comando único de testes do README.\n", stderr);
        return 1;
    }
    QTemporaryDir casa;
    qputenv("HOME", casa.path().toUtf8());
    for (const char *xdg : {"XDG_CACHE_HOME", "XDG_CONFIG_HOME", "XDG_DATA_HOME", "XDG_RUNTIME_DIR"}) {
        const QString pasta = casa.filePath(QString::fromLatin1(xdg));
        QDir().mkpath(pasta);
        QFile::setPermissions(pasta, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
        qputenv(xdg, pasta.toUtf8());
    }
    return ilhaRunTest<TestClass, App>(argc, argv);
}

// Teste fora da tela.
#define ILHA_TEST_MAIN(TestClass) \
    int main(int argc, char **argv) { return ilhaRunTest<TestClass>(argc, argv); }

// Teste de adaptador: sobe serviços simulados com nomes reais, então recusa rodar
// fora do barramento privado que o CTest cria (ilha_add_dbus_test).
#define ILHA_DBUS_TEST_MAIN(TestClass) \
    int main(int argc, char **argv) \
    { \
        if (!qEnvironmentVariableIsSet("ILHA_BARRAMENTO_PRIVADO")) { \
            std::fputs("Este teste só roda em um barramento D-Bus privado. " \
                       "Use o comando único de testes do README.\n", stderr); \
            return 1; \
        } \
        return ilhaRunTest<TestClass>(argc, argv); \
    }
