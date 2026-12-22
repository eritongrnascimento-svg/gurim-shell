// A fonte de mídia (MPRIS) contra reprodutores simulados em barramento privado.
#include "apoio/teste.h"
#include "fake_mpris_player.h"
#include "fontes/mpris_media_source.h"

#include <QCoreApplication>
#include <QSignalSpy>

#include <limits>
#include <memory>

class TesteMidiaMpris : public QObject {
    Q_OBJECT

    static MediaPlayer first(const MprisMediaSource &fonte)
    {
        return fonte.state().players.value(0);
    }

private slots:
    void encontraOReprodutorEOQueEleToca()
    {
        FakeMprisPlayer tocador(QStringLiteral("tocador"), QStringLiteral("file:///tmp/capa.png"));
        MprisMediaSource fonte(QDBusConnection::sessionBus());
        QTRY_COMPARE(first(fonte).title, QStringLiteral("Garota de Ipanema"));
        const MediaPlayer p = first(fonte);
        QCOMPARE(fonte.state().players.size(), 1);
        QCOMPARE(p.id, QStringLiteral("org.mpris.MediaPlayer2.tocador"));
        QCOMPARE(p.artist, QStringLiteral("Tom Jobim"));
        QCOMPARE(p.artUrl, QStringLiteral("file:///tmp/capa.png"));
        QCOMPARE(p.trackId, QStringLiteral("/musica/1"));
        QCOMPARE(p.duration, 200.0);
        QCOMPARE(p.status, MediaPlayer::Playing);
        QVERIFY(p.canNext && p.canPrevious && p.canPlayPause && p.canSeek);
        QTRY_COMPARE(first(fonte).identity, QStringLiteral("Tocador tocador"));
        QTRY_COMPARE(first(fonte).position, 30.0);
        QTRY_COMPARE(first(fonte).pid, QCoreApplication::applicationPid());
        QCOMPARE(first(fonte).desktopEntry, QStringLiteral("tocador"));
        QVERIFY(first(fonte).canRaise);
    }

    void acompanhaAMusicaOEstadoEOPonto()
    {
        FakeMprisPlayer tocador(QStringLiteral("tocador"));
        MprisMediaSource fonte(QDBusConnection::sessionBus());
        QTRY_COMPARE(first(fonte).position, 30.0);

        // Outra música: a posição é lida de novo, porque não é avisada.
        tocador.values.player.insert(QStringLiteral("Position"), qlonglong(0));
        tocador.change(QStringLiteral("Metadata"),
                       FakeMprisPlayer::metadata(QStringLiteral("/musica/2"), QStringLiteral("Chega de Saudade"),
                                                 QStringLiteral("João Gilberto"), 120));
        QTRY_COMPARE(first(fonte).title, QStringLiteral("Chega de Saudade"));
        QCOMPARE(first(fonte).artist, QStringLiteral("João Gilberto"));
        QCOMPARE(first(fonte).duration, 120.0);
        QCOMPARE(first(fonte).artUrl, QString());
        QTRY_COMPARE(first(fonte).position, 0.0);

        tocador.change(QStringLiteral("PlaybackStatus"), QStringLiteral("Paused"));
        QTRY_COMPARE(first(fonte).status, MediaPlayer::Paused);
        tocador.change(QStringLiteral("CanGoNext"), false);
        QTRY_VERIFY(!first(fonte).canNext);
        tocador.seek(75'500'000);
        QTRY_COMPARE(first(fonte).position, 75.5);
        // Um salto ao mesmo ponto também é avisado ao modelo.
        const int antes = first(fonte).positionSerial;
        tocador.seek(75'500'000);
        QTRY_VERIFY(first(fonte).positionSerial > antes);
    }

    void oReprodutorQueChegaDepoisApareceEOQueSaiSome()
    {
        MprisMediaSource fonte(QDBusConnection::sessionBus());
        QTest::qWait(50);
        QCOMPARE(fonte.state().players.size(), 0);
        auto *um = new FakeMprisPlayer(QStringLiteral("um"));
        QTRY_COMPARE(first(fonte).title, QStringLiteral("Garota de Ipanema"));
        FakeMprisPlayer dois(QStringLiteral("dois"));
        QTRY_COMPARE(fonte.state().players.size(), 2);
        QCOMPARE(fonte.state().players.at(1).id, QStringLiteral("org.mpris.MediaPlayer2.dois"));
        delete um;
        QTRY_COMPARE(fonte.state().players.size(), 1);
        QCOMPARE(first(fonte).id, QStringLiteral("org.mpris.MediaPlayer2.dois"));
        // As mudanças de um reprodutor só valem para ele.
        dois.change(QStringLiteral("PlaybackStatus"), QStringLiteral("Stopped"));
        QTRY_COMPARE(first(fonte).status, MediaPlayer::Stopped);
    }

    void osComandosChegamAoReprodutorEscolhido()
    {
        FakeMprisPlayer um(QStringLiteral("um")), dois(QStringLiteral("dois"));
        MprisMediaSource fonte(QDBusConnection::sessionBus());
        QTRY_COMPARE(fonte.state().players.size(), 2);
        QTRY_COMPARE(fonte.state().players.at(1).trackId, QStringLiteral("/musica/1"));
        const QString id = QStringLiteral("org.mpris.MediaPlayer2.dois");
        fonte.playPause(id);
        fonte.next(id);
        fonte.previous(id);
        fonte.setPosition(id, 90);
        fonte.raise(id);
        QTRY_COMPARE(dois.values.calls.size(), 5);
        QCOMPARE(dois.values.calls, (QStringList{QStringLiteral("PlayPause"), QStringLiteral("Next"),
                                                 QStringLiteral("Previous"),
                                                 QStringLiteral("SetPosition /musica/1 90000000"),
                                                 QStringLiteral("Raise")}));
        QCOMPARE(um.values.calls, QStringList());
        // Um reprodutor que não existe não recebe nada.
        fonte.next(QStringLiteral("org.mpris.MediaPlayer2.outro"));
    }

    // Sem a música informada, pular a um ponto vira um salto a partir de onde está.
    void semAMusicaPularEUmSaltoRelativo()
    {
        FakeMprisPlayer tocador(QStringLiteral("tocador"));
        QVariantMap semMusica = tocador.values.player.value(QStringLiteral("Metadata")).toMap();
        semMusica.remove(QStringLiteral("mpris:trackid"));
        tocador.values.player.insert(QStringLiteral("Metadata"), semMusica);
        MprisMediaSource fonte(QDBusConnection::sessionBus());
        QTRY_COMPARE(first(fonte).position, 30.0);
        fonte.setPosition(first(fonte).id, 50);
        QTRY_COMPARE(tocador.values.calls, QStringList{QStringLiteral("Seek 20000000")});
    }

    // Uma transmissão ao vivo (a Twitch no Brave manda INT64_MAX) não tem duração: sem linha do tempo.
    void duracaoInvalidaViraDesconhecida_data()
    {
        QTest::addColumn<QVariant>("comprimento");
        QTest::newRow("INT64_MAX") << QVariant(std::numeric_limits<qlonglong>::max());
        QTest::newRow("UINT64_MAX") << QVariant(std::numeric_limits<qulonglong>::max());
        QTest::newRow("infinito") << QVariant(std::numeric_limits<double>::infinity());
        QTest::newRow("zero") << QVariant(qlonglong(0));
        QTest::newRow("negativa") << QVariant(qlonglong(-5'000'000));
    }
    void duracaoInvalidaViraDesconhecida()
    {
        QFETCH(QVariant, comprimento);
        FakeMprisPlayer tocador(QStringLiteral("aovivo"));
        QVariantMap aoVivo = tocador.values.player.value(QStringLiteral("Metadata")).toMap();
        aoVivo.insert(QStringLiteral("mpris:length"), comprimento);
        tocador.values.player.insert(QStringLiteral("Metadata"), aoVivo);
        MprisMediaSource fonte(QDBusConnection::sessionBus());
        QTRY_COMPARE(first(fonte).title, QStringLiteral("Garota de Ipanema"));
        QCOMPARE(first(fonte).duration, 0.0);
    }

    // O plasma-browser-integration diz em kde:pid de que navegador é; o reprodutor do próprio
    // navegador (dono do nome com esse pid) fica escondido, como no miniaplicativo do Plasma.
    static void integra(FakeMprisPlayer &integracao, qint64 pid)
    {
        QVariantMap metadata = integracao.values.player.value(QStringLiteral("Metadata")).toMap();
        metadata.insert(QStringLiteral("kde:pid"), int(pid));
        integracao.change(QStringLiteral("Metadata"), metadata);
    }

    void aIntegracaoDoNavegadorEscondeOReprodutorDoNavegador_data()
    {
        QTest::addColumn<bool>("integracaoPrimeiro");
        QTest::newRow("navegador primeiro") << false;
        QTest::newRow("integração primeiro") << true;
    }
    void aIntegracaoDoNavegadorEscondeOReprodutorDoNavegador()
    {
        QFETCH(bool, integracaoPrimeiro);
        // Os simulados moram todos neste processo: o pid do "navegador" é o deste teste.
        const qint64 navegador = QCoreApplication::applicationPid();
        std::unique_ptr<FakeMprisPlayer> brave, integracao;
        MprisMediaSource fonte(QDBusConnection::sessionBus());
        if (integracaoPrimeiro) {
            integracao = std::make_unique<FakeMprisPlayer>(QStringLiteral("plasma-browser-integration"));
            integra(*integracao, navegador);
            QTRY_COMPARE(fonte.state().players.size(), 1);
        }
        brave = std::make_unique<FakeMprisPlayer>(QStringLiteral("brave.instance4577"));
        if (!integracaoPrimeiro) {
            QTRY_COMPARE(fonte.state().players.size(), 1);
            integracao = std::make_unique<FakeMprisPlayer>(QStringLiteral("plasma-browser-integration"));
            integra(*integracao, navegador);
        }
        QTRY_COMPARE(first(fonte).id, QStringLiteral("org.mpris.MediaPlayer2.plasma-browser-integration"));
        QTRY_COMPARE(fonte.state().players.size(), 1);
        QTest::qWait(50);
        QCOMPARE(fonte.state().players.size(), 1);

        // Sem a integração, o reprodutor do navegador volta.
        integracao.reset();
        QTRY_COMPARE(first(fonte).id, QStringLiteral("org.mpris.MediaPlayer2.brave.instance4577"));
        QCOMPARE(fonte.state().players.size(), 1);
    }

    void umKdePidDeOutroProcessoNaoEscondeNada()
    {
        FakeMprisPlayer um(QStringLiteral("um")), integracao(QStringLiteral("plasma-browser-integration"));
        integra(integracao, QCoreApplication::applicationPid() + 1);
        MprisMediaSource fonte(QDBusConnection::sessionBus());
        QTRY_COMPARE(fonte.state().players.size(), 2);
        QTest::qWait(50);
        QCOMPARE(fonte.state().players.size(), 2);
    }

    // Ler e acompanhar nunca manda comando: só um gesto do usuário controla o reprodutor.
    void semGestoNenhumComandoEEnviado()
    {
        FakeMprisPlayer tocador(QStringLiteral("tocador"));
        MprisMediaSource fonte(QDBusConnection::sessionBus());
        QTRY_COMPARE(first(fonte).position, 30.0);
        tocador.change(QStringLiteral("PlaybackStatus"), QStringLiteral("Paused"));
        tocador.seek(1'000'000);
        QTRY_COMPARE(first(fonte).position, 1.0);
        QCOMPARE(tocador.values.calls, QStringList());
    }
};

ILHA_DBUS_TEST_MAIN(TesteMidiaMpris)
#include "teste_midia_mpris.moc"
