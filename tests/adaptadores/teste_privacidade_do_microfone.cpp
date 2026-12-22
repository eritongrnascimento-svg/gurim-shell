// Os apps gravando o microfone (mod: WatchMicrophones, 59103, PrivacyAudioEvents, 58993: as sessões
// ativas de cada microfone) pelas gravações do servidor de som, contra um servidor falso: nenhum
// teste abre o microfone nem fala com o PulseAudio ou o PipeWire da sessão.
#include "apoio/teste.h"
#include "fontes/microphone_privacy.h"

#include <QSignalSpy>

namespace {
// As gravações que o servidor falso mostra; mudar avisa, como o servidor de verdade.
class ServidorFalso : public MicrophoneStreams {
    Q_OBJECT
public:
    bool disponivel = true;
    QList<MicrophoneRecording> gravacoes;
    bool available() const override { return disponivel; }
    QList<MicrophoneRecording> recordings() const override { return gravacoes; }
    void muda() { emit changed(); }
};

MicrophoneRecording grava(const QString &app, qint64 pid = 100)
{
    MicrophoneRecording gravacao;
    gravacao.app = app;
    gravacao.pid = pid;
    return gravacao;
}
} // namespace

class TestePrivacidadeDoMicrofone : public QObject {
    Q_OBJECT
private slots:
    // Mod 59146-59148: só a sessão ativa de um app conta; o visualizador da própria ilha, que grava o
    // monitor da saída, e a gravação parada não acendem o microfone.
    void soUmAppGravandoOMicrofoneConta()
    {
        const qint64 minha = 4242;
        MicrophoneRecording monitor = grava(QStringLiteral("ilha"), minha);
        monitor.monitor = true;
        // Outro gravador do monitor (gravar a tela com o som) também não é microfone.
        MicrophoneRecording gravador = grava(QStringLiteral("OBS"), 7);
        gravador.monitor = true;
        MicrophoneRecording parada = grava(QStringLiteral("Zoom"));
        parada.corked = true;
        MicrophoneRecording propria = grava(QStringLiteral("ilha"), minha);
        MicrophoneRecording medidor = grava(QStringLiteral("plasmashell"));
        medidor.streamName = QStringLiteral("Peak detect");
        MicrophoneRecording semNome;
        semNome.streamName = QStringLiteral("Record Stream");

        QVERIFY(MicrophonePrivacy::appOf(monitor, minha).isEmpty());
        QVERIFY(MicrophonePrivacy::appOf(gravador, minha).isEmpty());
        QVERIFY(MicrophonePrivacy::appOf(parada, minha).isEmpty());
        QVERIFY(MicrophonePrivacy::appOf(propria, minha).isEmpty());
        QVERIFY(MicrophonePrivacy::appOf(medidor, minha).isEmpty());
        QCOMPARE(MicrophonePrivacy::appOf(grava(QStringLiteral("Discord")), minha), QStringLiteral("Discord"));
        // Sem nome de app, o do fluxo.
        QCOMPARE(MicrophonePrivacy::appOf(semNome, minha), QStringLiteral("Record Stream"));
    }

    // Mod 58993-59080: a lista segue as gravações que começam e acabam, cada app uma vez (JoinNames,
    // 58970), e só enquanto alguém quer (UpdatePrivacyWatch, 110638).
    void seguiAsGravacoesSoEnquantoAlguemQuer()
    {
        ServidorFalso servidor;
        servidor.gravacoes = {grava(QStringLiteral("Discord")), grava(QStringLiteral("Chrome"), 101), grava(QStringLiteral("Discord"), 102)};
        MicrophonePrivacy fonte(servidor, 4242);
        QVERIFY(fonte.available());
        // Ninguém quer: nada é lido.
        servidor.muda();
        QVERIFY(fonte.apps().isEmpty());

        QObject ilha;
        QSignalSpy mudou(&fonte, &PrivacySource::changed);
        fonte.setWanted(&ilha, true);
        QCOMPARE(fonte.apps(), (QStringList{QStringLiteral("Discord"), QStringLiteral("Chrome")}));
        QCOMPARE(mudou.size(), 1);

        // Uma acaba: some da lista; sem mudar a lista, nada é avisado.
        servidor.gravacoes = {grava(QStringLiteral("Chrome"), 101)};
        servidor.muda();
        QCOMPARE(fonte.apps(), QStringList{QStringLiteral("Chrome")});
        const int antes = mudou.size();
        servidor.muda();
        QCOMPARE(mudou.size(), antes);

        // O último que sai esvazia a lista (mod 110649).
        fonte.setWanted(&ilha, false);
        QVERIFY(fonte.apps().isEmpty());
        QVERIFY(!fonte.watching());
    }

    // Decisão 0002: sem o servidor de som, o microfone fica sem observar e diz por quê; volta quando ele volta.
    void semOServidorDizOMotivo()
    {
        ServidorFalso servidor;
        servidor.disponivel = false;
        MicrophonePrivacy fonte(servidor, 4242);
        QVERIFY(!fonte.available());
        QVERIFY(!fonte.unavailable().isEmpty());
        QSignalSpy motivo(&fonte, &PrivacySource::availableChanged);
        servidor.disponivel = true;
        servidor.muda();
        QVERIFY(fonte.available());
        QCOMPARE(motivo.size(), 1);
    }
};

ILHA_TEST_MAIN(TestePrivacidadeDoMicrofone)
#include "teste_privacidade_do_microfone.moc"
