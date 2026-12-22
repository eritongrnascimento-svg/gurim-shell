// Os ícones dos aplicativos no lugar da inicial (issue 119; mod: DrawAppIcon 112003, 88995, 93607,
// 95632, 96426, 107144): com um tema de ícones falso (um ícone vermelho) e um .desktop falso, cada
// lugar mostra o ícone quando o tema o tem e a inicial só quando não tem.
#include "aplicativo/media_binding.h"
#include "aplicativo/notifications_binding.h"
#include "apoio/fake_media_source.h"
#include "apoio/fake_sound_source.h"
#include "aplicativo/sound_binding.h"
#include "apoio/fake_notification_source.h"
#include "apoio/teste.h"
#include "apoio/tema_de_icones_falso.h"
#include "desenho/panel_view.h"
#include "fontes/notification_hints.h"
#include "desenho/surface_view.h"
#include "desenho/app_icon_provider.h"
#include "modelo/island_model.h"

#include <QImage>
#include <QQuickItem>
#include <QQuickView>

namespace {
struct Cena {
    FakeNotificationSource fonte;
    FakeSoundSource som;
    FakeMediaSource midia;
    IslandModel modelo;
    QQuickView ilha;
    QQuickView painel;

    Cena()
    {
        bindNotificationSource(fonte, modelo);
        bindSoundSource(som, modelo);
        bindMediaSource(midia, modelo);
        fonte.setAvailable(true);
        modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 1, 50)));
        loadIslandSurface(ilha, &modelo, QSize(800, 700));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        painel.resize(800, 700);
        loadPanelSurface(painel, &modelo, ilha.rootObject());
        painel.show();
        (void)QTest::qWaitForWindowExposed(&painel);
    }
    static QQuickItem *procura(QQuickItem *em, const QString &nome)
    {
        if (em->objectName() == nome)
            return em;
        for (QQuickItem *filho : em->childItems())
            if (QQuickItem *achado = procura(filho, nome))
                return achado;
        return nullptr;
    }
    static QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
    QQuickItem *item(const QString &nome) const { return procura(ilha.rootObject(), nome); }
    QQuickItem *noPainel(const QString &nome) const { return procura(painel.rootObject(), nome); }
    void desenha()
    {
        QCoreApplication::processEvents();
        (void)ilha.grabWindow();
        (void)painel.grabWindow();
    }
    void assenta()
    {
        desenha();
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, 5));
        desenha();
    }
    void manda(const Notification &n)
    {
        fonte.send(n);
        assenta();
    }
    // O ícone do aplicativo ou a inicial dele: o `comIcone` do IconeDoApp e o que a inicial mostra.
    static bool comIcone(QQuickItem *icone) { return icone && icone->property("comIcone").toBool(); }
    static bool comInicial(QQuickItem *icone)
    {
        QQuickItem *inicial = procura(icone, QStringLiteral("inicialDoApp"));
        return inicial && inicial->isVisible();
    }
};
} // namespace

class TesteIconesDosAppsImagem : public QObject {
    Q_OBJECT

    TemaFalso *m_tema = nullptr;

private slots:
    void initTestCase() { m_tema = new TemaFalso; }
    void cleanupTestCase() { delete m_tema; }

    // O provedor: o ícone do tema, o do .desktop (também em minúsculas) e, sem nenhum, um pixel.
    void oProvedorAchaOIconeDoTemaEODoDesktop_data()
    {
        QTest::addColumn<QString>("id");
        QTest::addColumn<bool>("achou");
        QTest::newRow("tema") << kIcone << true;
        QTest::newRow("desktop") << QStringLiteral("entrada") << true;
        QTest::newRow("desktop em maiúscula, como o som informa") << QStringLiteral("Entrada") << true;
        QTest::newRow("ausente") << QStringLiteral("nao-existe-no-tema") << false;
        QTest::newRow("vazio") << QString() << false;
    }
    void oProvedorAchaOIconeDoTemaEODoDesktop()
    {
        QFETCH(QString, id);
        QFETCH(bool, achou);
        AppIconProvider provedor;
        QSize tamanho;
        const QImage imagem = provedor.requestImage(id, &tamanho, QSize(24, 24));
        QCOMPARE(tamanho, achou ? QSize(24, 24) : QSize(1, 1));
        if (achou)
            QCOMPARE(imagem.pixelColor(12, 12), QColor(Qt::red));
    }

    // O ícone do aviso vem do appIcon e, sem ele, do desktop-entry; sem foto, enche o círculo.
    void oAvisoMostraOIconeEASoSemIconeAInicial()
    {
        Cena cena;
        Notification n = FakeNotificationSource::notification(1, QStringLiteral("Mensagens"));
        n.appIcon = kIcone;
        cena.manda(n);
        QQuickItem *icone = cena.noPainel(QStringLiteral("iconeDoAplicativoDoAviso"));
        QVERIFY(icone && icone->isVisible());
        QVERIFY(Cena::comIcone(icone));
        QVERIFY(!Cena::comInicial(icone));
        QVERIFY(!cena.noPainel(QStringLiteral("iconeNoCantoDoAviso"))->isVisible());

        // O desktop-entry no lugar do appIcon.
        cena.modelo.notifications()->closeBanner();
        n = FakeNotificationSource::notification(2, QStringLiteral("Entrada"));
        n.desktopEntry = QStringLiteral("entrada");
        cena.manda(n);
        icone = cena.noPainel(QStringLiteral("iconeDoAplicativoDoAviso"));
        QVERIFY(Cena::comIcone(icone));

        // Um ícone que o tema não tem: a inicial.
        cena.modelo.notifications()->closeBanner();
        n = FakeNotificationSource::notification(3, QStringLiteral("Zebra"));
        n.appIcon = QStringLiteral("nao-existe-no-tema");
        cena.manda(n);
        icone = cena.noPainel(QStringLiteral("iconeDoAplicativoDoAviso"));
        QVERIFY(!Cena::comIcone(icone));
        QVERIFY(Cena::comInicial(icone));
    }

    // Com foto, o ícone vai pequeno no canto dela: 45% do lado, 3 para fora (mod: 107165-107172).
    void comFotoOIconeVaiPequenoNoCanto()
    {
        Cena cena;
        QImage foto(64, 64, QImage::Format_RGB32);
        foto.fill(Qt::blue);
        const QString arquivo = m_tema->pasta.filePath(QStringLiteral("foto.png"));
        QVERIFY(foto.save(arquivo));
        Notification n = FakeNotificationSource::notification(1, QStringLiteral("Mensagens"));
        n.appIcon = kIcone;
        n.image = QUrl::fromLocalFile(arquivo).toString();
        cena.manda(n);
        QQuickItem *foto36 = cena.noPainel(QStringLiteral("fotoDoAviso"));
        QQuickItem *canto = cena.noPainel(QStringLiteral("iconeNoCantoDoAviso"));
        QVERIFY(canto && canto->isVisible());
        QVERIFY(Cena::comIcone(canto));
        QCOMPARE(canto->width(), std::round(foto36->width() * 0.45));
        QCOMPARE(canto->x() + canto->width(), foto36->x() + foto36->width() + 3);
        // O ícone grande some: a foto toma o lugar dele.
        QVERIFY(!cena.noPainel(QStringLiteral("iconeDoAplicativoDoAviso"))->isVisible());

        // Foto sem ícone do app: nada no canto.
        cena.modelo.notifications()->closeBanner();
        n = FakeNotificationSource::notification(2, QStringLiteral("Zebra"));
        n.image = QUrl::fromLocalFile(arquivo).toString();
        cena.manda(n);
        QVERIFY(!cena.noPainel(QStringLiteral("iconeNoCantoDoAviso"))->isVisible());
    }

    // O appIcon da chamada D-Bus chega à notificação (nome do tema, caminho ou file://).
    void oAppIconDaChamadaChegaAoModelo()
    {
        QCOMPARE(notificationFromDBus(0, QStringLiteral("A"), kIcone, {}, {}, {}, {}).appIcon, kIcone);
        QCOMPARE(notificationFromDBus(0, QStringLiteral("A"), QStringLiteral("file:///tmp/a.png"), {}, {}, {}, {}).appIcon,
                 QStringLiteral("/tmp/a.png"));
        QCOMPARE(notificationFromDBus(0, QStringLiteral("A"), {}, {}, {}, {}, {}).appIcon, QString());
        // O `notify-send -i nome`: o nome do ícone vem em image-path, com o app_icon vazio.
        QCOMPARE(notificationFromDBus(0, QStringLiteral("A"), {}, {}, {}, {}, {{QStringLiteral("image-path"), kIcone}}).appIcon, kIcone);
        QCOMPARE(notificationFromDBus(0, QStringLiteral("A"), {}, {}, {}, {}, {{QStringLiteral("image-path"), QStringLiteral("/tmp/a.png")}}).appIcon, QString());
    }

    // A mídia: o ícone do aplicativo vem do DesktopEntry do MPRIS, no painel e em cada ficha.
    void aMidiaDaOIconeDoDesktopEntry()
    {
        FakeMediaSource midia;
        IslandModel modelo;
        bindMediaSource(midia, modelo);
        midia.set(QList<MediaPlayer>{FakeMediaSource::player(QStringLiteral("entrada")),
                                     FakeMediaSource::player(QStringLiteral("outro"), MediaPlayer::Paused)});
        MediaModel *m = modelo.media();
        QCOMPARE(m->appIcon(), QStringLiteral("entrada"));
        const QVariantList jogadores = m->players();
        QCOMPARE(jogadores.at(0).toMap().value(QStringLiteral("icon")).toString(), QStringLiteral("entrada"));
        QVERIFY(jogadores.at(0).toMap().value(QStringLiteral("playing")).toBool());
        QVERIFY(!jogadores.at(1).toMap().value(QStringLiteral("playing")).toBool());
    }

    // O mixer do painel de som: o ícone do app dentro do círculo; sem ícone, a inicial.
    void oMixerMostraOIconeDoApp()
    {
        Cena cena;
        SoundState estado = cena.som.state();
        estado.streams = {SoundStream{1, QStringLiteral("Navegador"), kIcone, {}, 0, 0.8},
                          SoundStream{2, QStringLiteral("Zebra"), QStringLiteral("nao-existe-no-tema"), {}, 0, 0.3}};
        cena.som.set(estado);
        cena.desenha();
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, Cena::meio(cena.item(QStringLiteral("volume"))));
        cena.assenta();
        cena.assenta();
        QQuickItem *botao = cena.noPainel(QStringLiteral("botaoDoMixer"));
        QVERIFY(botao);
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(botao));
        cena.assenta();
        QQuickItem *com = cena.noPainel(QStringLiteral("aplicativo0"));
        QQuickItem *sem = cena.noPainel(QStringLiteral("aplicativo1"));
        QVERIFY(com && sem);
        QVERIFY(Cena::comIcone(Cena::procura(com, QStringLiteral("iconeDoApp"))->parentItem()));
        QVERIFY(!Cena::comInicial(com));
        QVERIFY(!Cena::comIcone(Cena::procura(sem, QStringLiteral("iconeDoApp"))->parentItem()));
        QVERIFY(Cena::comInicial(sem));
        // O dispositivo (a primeira linha) segue com o desenho dele, sem o ícone de app.
        QVERIFY(!Cena::comInicial(cena.noPainel(QStringLiteral("dispositivoNoMixer"))));
    }

    // O painel de mídia: o ícone ao lado do nome do app, nas fichas e nos volumes do mixer.
    void oPainelDeMidiaMostraOIconeDoApp()
    {
        Cena cena;
        cena.midia.set({FakeMediaSource::player(QStringLiteral("entrada")),
                        FakeMediaSource::player(QStringLiteral("outro"), MediaPlayer::Paused)});
        SoundState estado = cena.som.state();
        estado.streams = {SoundStream{1, QStringLiteral("Navegador"), kIcone, {}, 0, 0.8},
                          SoundStream{2, QStringLiteral("Zebra"), QStringLiteral("nao-existe-no-tema"), {}, 0, 0.3}};
        cena.som.set(estado);
        cena.desenha();
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, Cena::meio(cena.item(QStringLiteral("midia"))));
        cena.assenta();
        cena.assenta();
        // Ao lado do nome: o do "entrada" (o .desktop) tem ícone.
        QVERIFY(Cena::comIcone(cena.noPainel(QStringLiteral("iconeAoLadoDoNome"))));
        // As fichas: a 1 é a do "entrada", a 2 a do "outro" (sem .desktop).
        QVERIFY(Cena::comIcone(Cena::procura(cena.noPainel(QStringLiteral("ficha1")), QStringLiteral("iconeDoApp"))->parentItem()));
        QQuickItem *outra = cena.noPainel(QStringLiteral("ficha2"));
        QVERIFY(!Cena::comIcone(Cena::procura(outra, QStringLiteral("iconeDoApp"))->parentItem()));
        QVERIFY(Cena::comInicial(outra));
        // O mixer do painel.
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(cena.noPainel(QStringLiteral("abreOMixer"))));
        cena.assenta();
        QQuickItem *com = cena.noPainel(QStringLiteral("volumeNoMixer0"));
        QQuickItem *sem = cena.noPainel(QStringLiteral("volumeNoMixer1"));
        QVERIFY(com && sem);
        QVERIFY(Cena::comIcone(Cena::procura(com, QStringLiteral("iconeDoApp"))->parentItem()));
        QVERIFY(Cena::comInicial(sem));
    }

    // Os apps com aviso na pílula e a lista do sino.
    void aPilulaEAListaMostramOIcone()
    {
        Cena cena;
        Notification n = FakeNotificationSource::notification(1, QStringLiteral("Mensagens"));
        n.appIcon = kIcone;
        cena.fonte.send(n);
        cena.fonte.send(FakeNotificationSource::notification(2, QStringLiteral("Zebra")));
        cena.modelo.notifications()->closeBanner();
        cena.desenha();
        QQuickItem *comIcone = Cena::procura(cena.item(QStringLiteral("aplicativo-Mensagens")), QStringLiteral("iconeDoAppComAviso"));
        QQuickItem *semIcone = Cena::procura(cena.item(QStringLiteral("aplicativo-Zebra")), QStringLiteral("iconeDoAppComAviso"));
        QVERIFY(Cena::comIcone(comIcone));
        QVERIFY(!Cena::comIcone(semIcone));
        QVERIFY(Cena::comInicial(semIcone));

        // A lista: o mais novo primeiro (Zebra, sem ícone), depois Mensagens.
        const QVariantList lista = cena.modelo.notifications()->list();
        QCOMPARE(lista.at(0).toMap().value(QStringLiteral("icon")).toString(), QString());
        QCOMPARE(lista.at(1).toMap().value(QStringLiteral("icon")).toString(), kIcone);
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, Cena::meio(cena.item(QStringLiteral("sino"))));
        cena.assenta();
        QQuickItem *zebra = cena.noPainel(QStringLiteral("iconeDaNotificacao0"));
        QQuickItem *mensagens = cena.noPainel(QStringLiteral("iconeDaNotificacao1"));
        QVERIFY(zebra && mensagens);
        QVERIFY(Cena::comIcone(mensagens));
        QVERIFY(!Cena::comIcone(zebra));
        QVERIFY(Cena::comInicial(zebra));
    }

    // A foto na lista: cantos de 8, ou círculo quando o aplicativo pede; o ícone grande não aparece
    // atrás dela e o pequeno fica no canto.
    void aFotoNaListaTemCantosOuEhRedonda()
    {
        Cena cena;
        QImage foto(64, 64, QImage::Format_RGB32);
        foto.fill(Qt::blue);
        const QString arquivo = m_tema->pasta.filePath(QStringLiteral("foto-lista.png"));
        QVERIFY(foto.save(arquivo));
        Notification n = FakeNotificationSource::notification(1, QStringLiteral("Mensagens"));
        n.appIcon = kIcone;
        n.image = QUrl::fromLocalFile(arquivo).toString();
        cena.manda(n);
        cena.modelo.notifications()->closeBanner();
        n = FakeNotificationSource::notification(2, QStringLiteral("Mensagens"));
        n.appIcon = kIcone;
        n.image = QUrl::fromLocalFile(arquivo).toString();
        n.imageCircle = true;
        cena.manda(n);
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, Cena::meio(cena.item(QStringLiteral("sino"))));
        cena.assenta();
        QQuickItem *redonda = cena.noPainel(QStringLiteral("fotoDaNotificacao0"));
        QQuickItem *cantos = cena.noPainel(QStringLiteral("fotoDaNotificacao1"));
        QVERIFY(redonda && cantos);
        QTRY_VERIFY(redonda->property("pronta").toBool());
        QTRY_VERIFY(cantos->property("pronta").toBool());
        QCOMPARE(redonda->property("raio").toDouble(), redonda->width() / 2);
        QCOMPARE(cantos->property("raio").toDouble(), 8.0);
        QVERIFY(!Cena::comIcone(cena.noPainel(QStringLiteral("iconeDaNotificacao1"))));
        QVERIFY(cena.noPainel(QStringLiteral("iconeNoCantoDaNotificacao1"))->isVisible());
    }
};

ILHA_TEST_MAIN(TesteIconesDosAppsImagem)
#include "teste_icones_dos_apps_imagem.moc"
