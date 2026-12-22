// A fonte de notificações contra um serviço simulado em barramento privado: observa sem
// tirar o serviço do dono, recebe as novas e os fechamentos, e só pede a ação padrão.
#include "apoio/teste.h"
#include "fake_notifications.h"
#include "fontes/plasma_notification_source.h"

#include <QDBusArgument>
#include <QDBusConnectionInterface>
#include <QDBusPendingCall>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QSignalSpy>
#include <QTemporaryDir>

class TesteNotificacoes : public QObject {
    Q_OBJECT

    // As notificações que a fonte entregou, na ordem.
    struct Recebidas {
        QList<Notification> novas;
        QList<uint> fechadas;
        explicit Recebidas(NotificationSource &fonte)
        {
            connect(&fonte, &NotificationSource::notified, &fonte, [this](const Notification &n) { novas << n; });
            connect(&fonte, &NotificationSource::closed, &fonte, [this](uint id) { fechadas << id; });
        }
    };

    static QDBusConnection barramento() { return QDBusConnection::sessionBus(); }

private slots:
    void observaQuandoOServicoEDoPlasmaSemTomarODono()
    {
        FakeNotifications servico(FakeNotifications::Plasma);
        PlasmaNotificationSource fonte(barramento());
        QTRY_VERIFY(fonte.available());
        QCOMPARE(servico.manager->watchers, QStringList{barramento().baseService()});
        // O dono continua o mesmo: a Ilha nunca pede o nome.
        QCOMPARE(barramento().interface()->serviceOwner(QStringLiteral("org.freedesktop.Notifications")).value(),
                 servico.uniqueName());
    }

    void indisponivelComOutroServicoDeNotificacoes()
    {
        FakeNotifications servico(FakeNotifications::WithoutWatching);
        PlasmaNotificationSource fonte(barramento());
        QTest::qWait(300);
        QVERIFY(!fonte.available());
    }

    void indisponivelSemServicoDeNotificacoes()
    {
        PlasmaNotificationSource fonte(barramento());
        QTest::qWait(300);
        QVERIFY(!fonte.available());
        // Sondar não inicia serviço nenhum.
        QVERIFY(!barramento().interface()->isServiceRegistered(QStringLiteral("org.freedesktop.Notifications")));
    }

    void recebeCadaNovaECadaFechamento()
    {
        FakeNotifications servico(FakeNotifications::Plasma);
        PlasmaNotificationSource fonte(barramento());
        Recebidas recebidas(fonte);
        QTRY_VERIFY(fonte.available());

        servico.notify(7, QStringLiteral("Mensagens"), QStringLiteral("Ana"), QStringLiteral("Oi, <b>tudo</b> bem?"),
                       {QStringLiteral("default"), QStringLiteral("Abrir"), QStringLiteral("ler"), QStringLiteral("Ler")},
                       {{QStringLiteral("desktop-entry"), QStringLiteral("org.kde.mensagens")}});
        QTRY_COMPARE(recebidas.novas.size(), 1);
        const Notification n = recebidas.novas.first();
        QCOMPARE(n.id, 7u);
        QCOMPARE(n.appName, QStringLiteral("Mensagens"));
        QCOMPARE(n.desktopEntry, QStringLiteral("org.kde.mensagens"));
        QCOMPARE(n.summary, QStringLiteral("Ana"));
        QCOMPARE(n.body, QStringLiteral("Oi, tudo bem?")); // a marcação vira texto simples
        QVERIFY(n.hasDefault);
        QVERIFY(n.image.isEmpty());

        servico.notify(8, QStringLiteral("Outro"), QStringLiteral("Sem ação"), QString(),
                       {QStringLiteral("ler"), QStringLiteral("default")});
        QTRY_COMPARE(recebidas.novas.size(), 2);
        QVERIFY(!recebidas.novas.last().hasDefault); // "default" ali é o texto, não a ação

        servico.revoke(7);
        QTRY_COMPARE(recebidas.fechadas, QList<uint>{7});
    }

    // Chamadas e alarmes (urgência crítica, ou a categoria de chamada) vêm primeiro nos avisos.
    void aUrgenciaCriticaEAChamadaSaoUrgentes()
    {
        FakeNotifications servico(FakeNotifications::Plasma);
        PlasmaNotificationSource fonte(barramento());
        Recebidas recebidas(fonte);
        QTRY_VERIFY(fonte.available());
        servico.notify(1, QStringLiteral("Alarme"), QStringLiteral("Acordar"), QString(), {},
                       {{QStringLiteral("urgency"), QVariant::fromValue<uchar>(2)}});
        servico.notify(2, QStringLiteral("Telefone"), QStringLiteral("Ana"), QString(), {},
                       {{QStringLiteral("category"), QStringLiteral("call.incoming")}});
        servico.notify(3, QStringLiteral("Mensagens"), QStringLiteral("Oi"), QString(), {},
                       {{QStringLiteral("urgency"), QVariant::fromValue<uchar>(1)},
                        {QStringLiteral("category"), QStringLiteral("im.received")}});
        QTRY_COMPARE(recebidas.novas.size(), 3);
        QVERIFY(recebidas.novas.at(0).urgent);
        QVERIFY(recebidas.novas.at(1).urgent);
        QVERIFY(!recebidas.novas.at(2).urgent);
        // Só a chamada repete o som (issue 124).
        QVERIFY(!recebidas.novas.at(0).loop);
        QVERIFY(recebidas.novas.at(1).loop);
        QVERIFY(!recebidas.novas.at(2).loop);
    }

    void aFotoDeQuemEnviouVemDaImagemOuDoCaminho()
    {
        FakeNotifications servico(FakeNotifications::Plasma);
        PlasmaNotificationSource fonte(barramento());
        Recebidas recebidas(fonte);
        QTRY_VERIFY(fonte.available());
        QTemporaryDir temporaria;
        QVERIFY(temporaria.isValid());
        const QString caminho = temporaria.filePath(QStringLiteral("caio.png"));
        QImage miniatura(2, 2, QImage::Format_RGBA8888);
        miniatura.fill(Qt::red);
        QVERIFY(miniatura.save(caminho));

        // image-data: (iiibiiay) largura, altura, linha, alfa, bits, canais, bytes.
        QByteArray vermelho;
        for (int i = 0; i < 4; ++i)
            vermelho.append("\xff\x00\x00\xff", 4);
        QDBusArgument imagem;
        imagem.beginStructure();
        imagem << 2 << 2 << 8 << true << 8 << 4 << vermelho;
        imagem.endStructure();
        servico.notify(1, QStringLiteral("Chat"), QStringLiteral("Bia"), QString(), {},
                       {{QStringLiteral("image-data"), QVariant::fromValue(imagem)}});
        servico.notify(2, QStringLiteral("Chat"), QStringLiteral("Caio"), QString(), {},
                       {{QStringLiteral("image-path"), caminho}});
        servico.notify(3, QStringLiteral("Chat"), QStringLiteral("Dani"), QString(), {},
                       {{QStringLiteral("image-path"), QStringLiteral("nome-de-icone")}});
        QTRY_COMPARE(recebidas.novas.size(), 3);
        // O app pode apagar a miniatura logo após enviar Notify; a Shell já guardou uma cópia.
        QVERIFY(QFile::remove(caminho));

        const QString dados = recebidas.novas[0].image;
        QVERIFY2(dados.startsWith(QLatin1String("data:image/png;base64,")), qPrintable(dados));
        const QImage foto = QImage::fromData(QByteArray::fromBase64(dados.mid(22).toLatin1()));
        QCOMPARE(foto.size(), QSize(2, 2));
        QCOMPARE(foto.pixelColor(1, 1), QColor(Qt::red));
        const QString caminhoCopiado = recebidas.novas[1].image;
        QVERIFY(caminhoCopiado.startsWith(QLatin1String("data:image/png;base64,")));
        const QImage fotoCopiada = QImage::fromData(QByteArray::fromBase64(caminhoCopiado.mid(22).toLatin1()));
        QCOMPARE(fotoCopiada.size(), QSize(2, 2));
        QCOMPARE(fotoCopiada.pixelColor(1, 1), QColor(Qt::red));
        QVERIFY(recebidas.novas[2].image.isEmpty()); // um nome de ícone não é foto
        QVERIFY(!recebidas.novas[1].imageCircle);
    }

    // Um app em Flatpak (o Chrome do WhatsApp Web) manda a foto no /tmp do sandbox, que no
    // sistema fica em $XDG_RUNTIME_DIR/.flatpak/<app>/tmp: a foto e o logo vêm de lá.
    void aFotoNoTmpDeUmFlatpakVemDaPastaDele()
    {
        QTemporaryDir runtime;
        QVERIFY(runtime.isValid());
        const QByteArray antes = qgetenv("XDG_RUNTIME_DIR");
        qputenv("XDG_RUNTIME_DIR", runtime.path().toLocal8Bit());
        const QString unica = QStringLiteral("com.exemplo.Chat.scoped_dir.%1").arg(QCoreApplication::applicationPid());
        const QString dentro = runtime.path() + QStringLiteral("/.flatpak/com.exemplo.Chat/tmp/") + unica;
        QVERIFY(QDir().mkpath(dentro));
        QImage foto(4, 4, QImage::Format_RGBA8888);
        foto.fill(Qt::blue);
        QVERIFY(foto.save(dentro + QStringLiteral("/icon.png")));
        QVERIFY(foto.save(dentro + QStringLiteral("/logo.png")));

        FakeNotifications servico(FakeNotifications::Plasma);
        PlasmaNotificationSource fonte(barramento());
        Recebidas recebidas(fonte);
        QTRY_VERIFY(fonte.available());
        servico.notify(1, QStringLiteral("WhatsApp"), QStringLiteral("Bia"), QString(), {},
                       {{QStringLiteral("image-path"), QStringLiteral("/tmp/%1/icon.png").arg(unica)}},
                       0, QStringLiteral("file:///tmp/%1/logo.png").arg(unica));
        QTRY_COMPARE(recebidas.novas.size(), 1);
        qputenv("XDG_RUNTIME_DIR", antes);

        const QString dados = recebidas.novas[0].image;
        QVERIFY2(dados.startsWith(QLatin1String("data:image/png;base64,")), qPrintable(dados));
        const QImage copia = QImage::fromData(QByteArray::fromBase64(dados.mid(22).toLatin1()));
        QCOMPARE(copia.pixelColor(1, 1), QColor(Qt::blue));
        QCOMPARE(recebidas.novas[0].appIcon, dentro + QStringLiteral("/logo.png"));
    }

    // O pedido de foto redonda (hint-crop = circle, como no toast do mod).
    void oAplicativoPodePedirAFotoRedonda()
    {
        FakeNotifications servico(FakeNotifications::Plasma);
        PlasmaNotificationSource fonte(barramento());
        Recebidas recebidas(fonte);
        QTRY_VERIFY(fonte.available());
        servico.notify(1, QStringLiteral("Chat"), QStringLiteral("Caio"), QString(), {},
                       {{QStringLiteral("image-path"), QStringLiteral("/tmp/caio.png")},
                        {QStringLiteral("hint-crop"), QStringLiteral("circle")}});
        QTRY_COMPARE(recebidas.novas.size(), 1);
        QVERIFY(recebidas.novas[0].imageCircle);
    }

    // Uma foto na internet nunca vira `image` aqui: fica à parte, para WebPictures baixar só
    // com a opção (o desenho baixaria sozinho um endereço https).
    void aFotoNaInternetFicaAParte()
    {
        FakeNotifications servico(FakeNotifications::Plasma);
        PlasmaNotificationSource fonte(barramento());
        Recebidas recebidas(fonte);
        QTRY_VERIFY(fonte.available());
        servico.notify(1, QStringLiteral("Chat"), QStringLiteral("Ana"), QString(), {},
                       {{QStringLiteral("image-path"), QStringLiteral("https://fotos.exemplo/ana.png")}});
        QTRY_COMPARE(recebidas.novas.size(), 1);
        QVERIFY(recebidas.novas[0].image.isEmpty());
        QCOMPARE(recebidas.novas[0].webPicture, QStringLiteral("https://fotos.exemplo/ana.png"));
    }

    // KNotification::setUrls (a captura que o Spectacle salvou) chega em x-kde-urls.
    void oArquivoDeQueElaFalaVemDeXKdeUrls()
    {
        FakeNotifications servico(FakeNotifications::Plasma);
        PlasmaNotificationSource fonte(barramento());
        Recebidas recebidas(fonte);
        QTRY_VERIFY(fonte.available());
        servico.notify(1, QStringLiteral("Spectacle"), QStringLiteral("Captura salva"), QString(), {},
                       {{QStringLiteral("x-kde-urls"), QStringList{QStringLiteral("file:///tmp/Captura.png")}}});
        servico.notify(2, QStringLiteral("Navegador"), QStringLiteral("Baixado"), QString(), {},
                       {{QStringLiteral("x-kde-urls"), QStringList{QStringLiteral("https://exemplo.com/a.png")}}});
        QTRY_COMPARE(recebidas.novas.size(), 2);
        QCOMPARE(recebidas.novas[0].file, QStringLiteral("file:///tmp/Captura.png"));
        QVERIFY(recebidas.novas[1].file.isEmpty());
    }

    void umaImagemMalFormadaNaoViraFoto()
    {
        FakeNotifications servico(FakeNotifications::Plasma);
        PlasmaNotificationSource fonte(barramento());
        Recebidas recebidas(fonte);
        QTRY_VERIFY(fonte.available());
        QDBusArgument curta;
        curta.beginStructure();
        curta << 100 << 100 << 400 << true << 8 << 4 << QByteArray("pouco");
        curta.endStructure();
        servico.notify(1, QStringLiteral("Chat"), QStringLiteral("Bia"), QString(), {},
                       {{QStringLiteral("image-data"), QVariant::fromValue(curta)}});
        QTRY_COMPARE(recebidas.novas.size(), 1);
        QVERIFY(recebidas.novas.first().image.isEmpty());
    }

    // Só o dono do serviço fala pelo observador: outro processo não inventa notificações.
    void ignoraQuemNaoEODonoDoServico()
    {
        FakeNotifications servico(FakeNotifications::Plasma);
        PlasmaNotificationSource fonte(barramento());
        Recebidas recebidas(fonte);
        QTRY_VERIFY(fonte.available());

        QDBusConnection intruso = QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("intruso"));
        QDBusMessage falsa = QDBusMessage::createMethodCall(barramento().baseService(), QStringLiteral("/NotificationWatcher"),
                                                            QStringLiteral("org.kde.NotificationWatcher"), QStringLiteral("Notify"));
        falsa.setArguments({9u, QStringLiteral("Banco"), 0u, QString(), QStringLiteral("Senha"), QString(),
                            QStringList(), QVariantMap(), -1});
        // Sem bloquear: quem responde é este mesmo processo.
        QDBusPendingCall chamada = intruso.asyncCall(falsa);
        QTRY_VERIFY(chamada.isFinished());
        QVERIFY(recebidas.novas.isEmpty());
        servico.notify(10, QStringLiteral("Mensagens"), QStringLiteral("Ana"), QString());
        QTRY_COMPARE(recebidas.novas.size(), 1);
        QCOMPARE(recebidas.novas.first().id, 10u);
        QDBusConnection::disconnectFromBus(intruso.name());
    }

    // A ação padrão é o único pedido ao serviço: limpar na Ilha não fecha nada no Plasma.
    void pedeSoAAcaoPadrao()
    {
        FakeNotifications servico(FakeNotifications::Plasma);
        PlasmaNotificationSource fonte(barramento());
        QTRY_VERIFY(fonte.available());
        fonte.invokeDefault(7);
        QTRY_COMPARE(servico.manager->invoked, QStringList{QStringLiteral("7 default")});
        QVERIFY(servico.server->closed.isEmpty());
    }

    // O plasmashell reiniciado: a fonte fica indisponível sem ele e volta a observar o novo.
    void voltaAObservarQuandoODonoDoServicoMuda()
    {
        auto servico = std::make_unique<FakeNotifications>(FakeNotifications::Plasma);
        PlasmaNotificationSource fonte(barramento());
        QTRY_VERIFY(fonte.available());
        servico.reset();
        QTRY_VERIFY(!fonte.available());
        servico = std::make_unique<FakeNotifications>(FakeNotifications::Plasma, QStringLiteral("outro-plasmashell"));
        QTRY_VERIFY(fonte.available());
        QCOMPARE(servico->manager->watchers, QStringList{barramento().baseService()});

        Recebidas recebidas(fonte);
        servico->notify(1, QStringLiteral("Mensagens"), QStringLiteral("Ana"), QString());
        QTRY_COMPARE(recebidas.novas.size(), 1);
    }

    void aoSairDeixaDeObservar()
    {
        FakeNotifications servico(FakeNotifications::Plasma);
        {
            PlasmaNotificationSource fonte(barramento());
            QTRY_VERIFY(fonte.available());
        }
        QTRY_VERIFY(servico.manager->watchers.isEmpty());
    }
};

ILHA_DBUS_TEST_MAIN(TesteNotificacoes)
#include "teste_notificacoes.moc"
