// O arquivo que a ilha toca para cada notificação: o pedido, um som do tema do KDE ou, sem
// ele, do freedesktop. Em pastas temporárias; nada toca.
#include "apoio/teste.h"
#include "fontes/notification_sound.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>

class TesteSonsDasNotificacoes : public QObject {
    Q_OBJECT

    QTemporaryDir m_dados;

    QString cria(const QString &caminho)
    {
        const QString arquivo = m_dados.filePath(caminho);
        QDir().mkpath(QFileInfo(arquivo).path());
        QFile f(arquivo);
        f.open(QIODevice::WriteOnly);
        return arquivo;
    }

private slots:
    void initTestCase()
    {
        // Só as pastas do teste: nem a de dados real nem /usr/share.
        qputenv("XDG_DATA_HOME", m_dados.filePath(QStringLiteral("casa")).toUtf8());
        qputenv("XDG_DATA_DIRS", m_dados.path().toUtf8());
    }

    void oSomDoTemaEDepoisODoFreedesktop()
    {
        const QString oceano = cria(QStringLiteral("sounds/ocean/stereo/message-new-instant.oga"));
        const QString email = cria(QStringLiteral("sounds/freedesktop/stereo/message-new-email.oga"));
        const QString sino = cria(QStringLiteral("sounds/freedesktop/stereo/bell.wav"));
        QCOMPARE(notificationSoundFile(QString(), QStringLiteral("ocean")), oceano); // o de sempre
        QCOMPARE(notificationSoundFile(QStringLiteral("message-new-email"), QStringLiteral("ocean")), email);
        QCOMPARE(notificationSoundFile(QStringLiteral("bell"), QStringLiteral("ocean")), sino);
        QCOMPARE(notificationSoundFile(QStringLiteral("nao-existe"), QStringLiteral("ocean")), QString());
        QCOMPARE(notificationSoundFile(QStringLiteral("silent"), QStringLiteral("ocean")), QString());
        // Um nome não sai da pasta do tema.
        QCOMPARE(notificationSoundFile(QStringLiteral("../ocean/stereo/message-new-instant"), QStringLiteral("x")), QString());
    }

    void oArquivoPedidoSoSeExistir()
    {
        const QString arquivo = cria(QStringLiteral("meu-som.oga"));
        QCOMPARE(notificationSoundFile(arquivo, QStringLiteral("ocean")), arquivo);
        QCOMPARE(notificationSoundFile(QUrl::fromLocalFile(arquivo).toString(), QStringLiteral("ocean")), arquivo);
        QCOMPARE(notificationSoundFile(m_dados.filePath(QStringLiteral("outro.oga")), QStringLiteral("ocean")), QString());
    }
};

ILHA_TEST_MAIN(TesteSonsDasNotificacoes)
#include "teste_sons_das_notificacoes.moc"
