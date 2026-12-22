// bannerWebPictures (mod: ToastImage 91499, DownloadPicture 91544): a foto https de quem
// enviou só é baixada com a opção, até 4 MB; a notificação sai na hora sem ela e de novo com
// ela. Nenhum pedido sai da máquina: a rede de teste leva todo https ao servidor local.
#include "aplicativo/notifications_binding.h"
#include "apoio/fake_http_server.h"
#include "apoio/fake_notification_source.h"
#include "apoio/rede_de_teste.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "fontes/web_pictures.h"

#include <QBuffer>
#include <QImage>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QTemporaryDir>

namespace {
QByteArray png(int lado)
{
    QImage imagem(lado, lado, QImage::Format_RGB32);
    imagem.fill(Qt::red);
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    imagem.save(&buffer, "PNG");
    return bytes;
}
} // namespace

class TesteFotosDaWeb : public QObject {
    Q_OBJECT

    struct Cena {
        FakeHttpServer servidor;
        RedeDeTeste rede;
        WebPictures fotos{&rede};
        FakeNotificationSource fonte;
        QList<Notification> entregues;
        Cena()
        {
            rede.servidor = QUrl(servidor.url());
            servidor.body = png(4);
            fotos.watch(fonte);
            connect(&fonte, &NotificationSource::notified, &fonte, [this](const Notification &n) { entregues << n; });
        }
        void chega(uint id, const QString &foto)
        {
            Notification n = FakeNotificationSource::notification(id, QStringLiteral("Chat"));
            n.webPicture = foto;
            fonte.send(n);
        }
    };

private slots:
    void semAOpcaoNadaEBaixado()
    {
        Cena cena;
        cena.chega(1, QStringLiteral("https://fotos.exemplo/ana.png"));
        QTest::qWait(300);
        QCOMPARE(cena.servidor.requests, 0);
        QCOMPARE(cena.entregues.size(), 1);
        QVERIFY(cena.entregues.first().image.isEmpty());
    }

    void comAOpcaoAFotoHttpsEBaixadaEANotificacaoSaiDeNovoComEla()
    {
        Cena cena;
        cena.fotos.setEnabled(true);
        cena.chega(1, QStringLiteral("https://fotos.exemplo/ana.png"));
        QVERIFY(cena.entregues.first().image.isEmpty()); // na hora, sem a foto
        QTRY_COMPARE(cena.entregues.size(), 2);
        QCOMPARE(cena.servidor.requests, 1);
        const Notification comFoto = cena.entregues.last();
        QCOMPARE(comFoto.id, 1u);
        QVERIFY(comFoto.webPicture.isEmpty());
        QVERIFY(comFoto.updateOnly);
        QVERIFY2(comFoto.image.startsWith(QLatin1String("data:image/png;base64,")), qPrintable(comFoto.image));
        const QImage foto = QImage::fromData(QByteArray::fromBase64(comFoto.image.mid(22).toLatin1()));
        QCOMPARE(foto.size(), QSize(4, 4));
        QCOMPARE(foto.pixelColor(1, 1), QColor(Qt::red));
    }

    void soHttps()
    {
        Cena cena;
        cena.fotos.setEnabled(true);
        cena.chega(1, QStringLiteral("http://fotos.exemplo/ana.png"));
        QTest::qWait(300);
        QCOMPARE(cena.servidor.requests, 0);
        QCOMPARE(cena.entregues.size(), 1);
    }

    // O mod: até 4 MB (DownloadPicture), e o que não é imagem não vira foto.
    void maisDe4MbOuOQueNaoEImagemFicaSemFoto()
    {
        Cena cena;
        cena.fotos.setEnabled(true);
        cena.servidor.body = png(4) + QByteArray(4 * 1024 * 1024, 'x');
        cena.chega(1, QStringLiteral("https://fotos.exemplo/grande.png"));
        QTRY_COMPARE(cena.servidor.requests, 1);
        cena.servidor.body = "<html>não é imagem</html>";
        cena.chega(2, QStringLiteral("https://fotos.exemplo/pagina.html"));
        QTRY_COMPARE(cena.servidor.requests, 2);
        QTest::qWait(500);
        QCOMPARE(cena.entregues.size(), 2);
    }

    // Retirada (ou substituída) antes da foto chegar: a foto não a traz de volta.
    void aRetiradaAntesDaFotoNaoVoltaComEla()
    {
        Cena cena;
        cena.fotos.setEnabled(true);
        cena.chega(1, QStringLiteral("https://fotos.exemplo/ana.png"));
        cena.fonte.revoke(1);
        QTest::qWait(500);
        QCOMPARE(cena.entregues.size(), 1);
    }

    void aOpcaoVemDoArmazenamento()
    {
        QTemporaryDir pasta;
        SettingsStore opcoes(pasta.filePath(QStringLiteral("opcoes")), padroesDoMod());
        Cena cena;
        bindWebPictures(opcoes, cena.fotos);
        cena.chega(1, QStringLiteral("https://fotos.exemplo/ana.png"));
        opcoes.setValue(QStringLiteral("bannerWebPictures"), 1);
        cena.chega(2, QStringLiteral("https://fotos.exemplo/bia.png"));
        QTRY_COMPARE(cena.entregues.size(), 3);
        QCOMPARE(cena.servidor.requests, 1);
        opcoes.setValue(QStringLiteral("bannerWebPictures"), 0);
        cena.chega(3, QStringLiteral("https://fotos.exemplo/caio.png"));
        QTest::qWait(300);
        QCOMPARE(cena.servidor.requests, 1);
    }
};

ILHA_TEST_MAIN(TesteFotosDaWeb)
#include "teste_fotos_da_web.moc"
