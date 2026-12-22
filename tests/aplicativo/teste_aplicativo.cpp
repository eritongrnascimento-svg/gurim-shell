// O executável visto de fora. Sempre iniciado com a plataforma fora da tela:
// nunca abre janela no compositor de quem roda o teste.
#include "apoio/teste.h"

#include <QDBusConnection>
#include <QProcess>

class TesteAplicativo : public QObject {
    Q_OBJECT
private slots:
    void foraDoWaylandEncerraComMensagemClara()
    {
        QProcess ilha;
        auto ambiente = QProcessEnvironment::systemEnvironment();
        ambiente.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("offscreen"));
        ilha.setProcessEnvironment(ambiente);
        ilha.start(QStringLiteral(ILHA_EXECUTAVEL), QStringList());
        QVERIFY(ilha.waitForFinished(10000));

        QCOMPARE(ilha.exitStatus(), QProcess::NormalExit);
        // 2 é a saída que o início automático não reinicia (ilha.service).
        QCOMPARE(ilha.exitCode(), 2);
        const QString mensagem = QString::fromUtf8(ilha.readAllStandardError());
        QVERIFY2(mensagem.contains(QStringLiteral("A Ilha só funciona em uma sessão Wayland")),
                 qPrintable(mensagem));
        QVERIFY2(mensagem.contains(QStringLiteral("offscreen")), qPrintable(mensagem));
    }

    // Por último: o nome fica com o teste até o fim.
    void aSegundaCopiaEncerraSemMexerEmNada()
    {
        QVERIFY(QDBusConnection::sessionBus().registerService(QStringLiteral("io.github.ilha")));
        QProcess ilha;
        auto ambiente = QProcessEnvironment::systemEnvironment();
        ambiente.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("offscreen"));
        ilha.setProcessEnvironment(ambiente);
        ilha.start(QStringLiteral(ILHA_EXECUTAVEL), QStringList());
        QVERIFY(ilha.waitForFinished(10000));
        QCOMPARE(ilha.exitCode(), 2);
        const QString mensagem = QString::fromUtf8(ilha.readAllStandardError());
        QVERIFY2(mensagem.contains(QStringLiteral("já está rodando")), qPrintable(mensagem));
    }
};

ILHA_DBUS_TEST_MAIN(TesteAplicativo)
#include "teste_aplicativo.moc"
