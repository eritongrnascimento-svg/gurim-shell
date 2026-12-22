// Os apps usando a câmera (mod: o monitor de atividade de sensores, 58986 e CameraActivity, 59160) pelos
// processos com um /dev/video* aberto, lendo só os links de <proc>/<pid>/fd de uma árvore de mentira em
// uma pasta temporária: nenhum teste abre a câmera nem lê o /proc da sessão.
#include "apoio/teste.h"
#include "fontes/camera_privacy.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

#include <unistd.h>

namespace {
// Um processo de mentira: <raiz>/<pid>/comm e os links de fd, cada um apontando para onde se diz.
void processo(const QString &raiz, int pid, const QString &nome, const QStringList &abertos)
{
    const QString pasta = QStringLiteral("%1/%2").arg(raiz).arg(pid);
    QVERIFY2(QDir().mkpath(pasta + QStringLiteral("/fd")), "mkpath");
    QFile comm(pasta + QStringLiteral("/comm"));
    QVERIFY(comm.open(QIODevice::WriteOnly));
    comm.write(nome.toUtf8() + "\n");
    comm.close();
    int n = 3;
    for (const QString &alvo : abertos)
        QVERIFY(QFile::link(alvo, QStringLiteral("%1/fd/%2").arg(pasta).arg(n++)));
}
void acabou(const QString &raiz, int pid)
{
    QDir(QStringLiteral("%1/%2").arg(raiz).arg(pid)).removeRecursively();
}

// O registro do PipeWire de mentira: quem usa a câmera, na mão do teste (nenhum teste liga ao PipeWire real).
class ClientesFalsos : public CameraClients {
    Q_OBJECT
public:
    QList<CameraClient> lista;
    QString motivo;
    bool olhando = false;
    void setWatching(bool watching) override { olhando = watching; }
    QString unavailable() const override { return motivo; }
    QList<CameraClient> clients() const override { return lista; }
    void muda(const QList<CameraClient> &novos)
    {
        lista = novos;
        emit changed();
    }
};
} // namespace

class TestePrivacidadeDaCamera : public QObject {
    Q_OBJECT
private slots:
    // Os apps com um nó de vídeo aberto, cada um uma vez; quem só tem um socket ou outro arquivo aberto não conta,
    // nem um /dev/videoX que não é número.
    void listaOsProcessosComANoDeVideoAberto()
    {
        QTemporaryDir proc;
        const QString raiz = proc.path();
        processo(raiz, 10, QStringLiteral("zoom"), {QStringLiteral("/dev/video0"), QStringLiteral("socket:[1234]")});
        processo(raiz, 11, QStringLiteral("firefox"), {QStringLiteral("/usr/share/x"), QStringLiteral("/dev/video0"), QStringLiteral("/dev/video1")});
        processo(raiz, 12, QStringLiteral("discord"), {QStringLiteral("/dev/null"), QStringLiteral("/dev/videoXYZ")});
        processo(raiz, 13, QStringLiteral("obs"), {QStringLiteral("/dev/video12")});
        // Não é processo: ignorado.
        QVERIFY(QDir().mkpath(raiz + QStringLiteral("/self/fd")));
        QVERIFY(QFile::link(QStringLiteral("/dev/video0"), raiz + QStringLiteral("/self/fd/3")));

        CameraPrivacy fonte(raiz, 20);
        QVERIFY(fonte.available());
        // Ninguém quer: não olha.
        QVERIFY(fonte.apps().isEmpty());
        QObject ilha;
        fonte.setWanted(&ilha, true);
        QCOMPARE(fonte.apps(), (QStringList{QStringLiteral("zoom"), QStringLiteral("firefox"), QStringLiteral("obs")}));
        fonte.setWanted(&ilha, false);
        QVERIFY(fonte.apps().isEmpty());
    }

    // Mod 59160-59270: começa e acaba o uso; o olhar periódico acha os dois.
    void seguiOQueComecaEAcaba()
    {
        QTemporaryDir proc;
        const QString raiz = proc.path();
        CameraPrivacy fonte(raiz, 20);
        QObject ilha;
        QSignalSpy mudou(&fonte, &PrivacySource::changed);
        fonte.setWanted(&ilha, true);
        QVERIFY(fonte.apps().isEmpty());
        QVERIFY(mudou.isEmpty());

        processo(raiz, 20, QStringLiteral("zoom"), {QStringLiteral("/dev/video0")});
        QTRY_COMPARE(fonte.apps(), QStringList{QStringLiteral("zoom")});
        QCOMPARE(mudou.size(), 1);
        // Sem mudança, nenhum aviso.
        QTest::qWait(80);
        QCOMPARE(mudou.size(), 1);

        acabou(raiz, 20);
        QTRY_VERIFY(fonte.apps().isEmpty());
        QCOMPARE(mudou.size(), 2);
    }

    // Quem abre a câmera pelo PipeWire (o portal) aparece como o servidor: o app de fato não está no /proc.
    void oServidorDeMidiaAparecePeloNomeDele()
    {
        QCOMPARE(CameraPrivacy::displayName(QStringLiteral("wireplumber")), QStringLiteral("PipeWire"));
        QCOMPARE(CameraPrivacy::displayName(QStringLiteral("pipewire")), QStringLiteral("PipeWire"));
        QCOMPARE(CameraPrivacy::displayName(QStringLiteral("firefox")), QStringLiteral("firefox"));
    }

    // O próprio processo da ilha não conta, e o executável, quando se lê, dá o nome do programa.
    void aIlhaNaoContaEOExecutavelDaONome()
    {
        QTemporaryDir proc;
        const QString raiz = proc.path();
        processo(raiz, int(::getpid()), QStringLiteral("ilha"), {QStringLiteral("/dev/video0")});
        processo(raiz, 30, QStringLiteral("chrome-sandbox-1"), {QStringLiteral("/dev/video2")});
        QVERIFY(QFile::link(QStringLiteral("/opt/google/chrome/chrome"), raiz + QStringLiteral("/30/exe")));
        CameraPrivacy fonte(raiz, 20);
        QObject ilha;
        fonte.setWanted(&ilha, true);
        QCOMPARE(fonte.apps(), QStringList{QStringLiteral("chrome")});
    }

    // Issue 105: a câmera aberta pelo portal (o servidor tem o nó aberto) tem o nome do app do registro do PipeWire:
    // application.name, senão o id do Flatpak, senão o programa do pid; o próprio processo não conta.
    void oAppDoPortalVemDoRegistroDoPipeWire()
    {
        QTemporaryDir proc;
        const QString raiz = proc.path();
        processo(raiz, 40, QStringLiteral("wireplumber"), {QStringLiteral("/dev/video0")});
        processo(raiz, 41, QStringLiteral("zoom"), {QStringLiteral("/dev/video2")});
        processo(raiz, 42, QStringLiteral("cheese"), {});
        ClientesFalsos pipewire;
        CameraPrivacy fonte(raiz, 20, &pipewire);
        QVERIFY(!pipewire.olhando);
        QObject ilha;
        fonte.setWanted(&ilha, true);
        QVERIFY(pipewire.olhando);
        // O servidor segura o nó e ninguém disse quem pede (ainda): "PipeWire", e nada falta ver.
        QCOMPARE(fonte.apps(), (QStringList{QStringLiteral("PipeWire"), QStringLiteral("zoom")}));
        QVERIFY(fonte.limit().isEmpty());
        // O registro diz quem pediu: o nome do app no lugar de "PipeWire", e o aviso do registro vale pelo sinal.
        pipewire.muda({{QStringLiteral("Firefox"), QStringLiteral("org.mozilla.firefox"), 900},
                       {QString(), QStringLiteral("org.gnome.Cheese"), 901},
                       {QString(), QString(), 42},
                       {QStringLiteral("ilha"), QString(), qint64(::getpid())}});
        QCOMPARE(fonte.apps(), (QStringList{QStringLiteral("zoom"), QStringLiteral("Firefox"), QStringLiteral("org.gnome.Cheese"), QStringLiteral("cheese")}));
        // Ninguém mais na câmera: some.
        pipewire.muda({});
        QCOMPARE(fonte.apps(), (QStringList{QStringLiteral("PipeWire"), QStringLiteral("zoom")}));
        fonte.setWanted(&ilha, false);
        QVERIFY(!pipewire.olhando);
    }

    // O que não dá para observar fica com o motivo: sem o PipeWire (ou sem a leitura dele) o app do portal fica
    // "PipeWire" e a fonte diz que o nome não pôde ser lido, sem deixar de observar o resto.
    void semOPipeWireOAvisoDizOMotivo()
    {
        QTemporaryDir proc;
        const QString raiz = proc.path();
        processo(raiz, 50, QStringLiteral("pipewire"), {QStringLiteral("/dev/video0")});
        ClientesFalsos pipewire;
        pipewire.motivo = QStringLiteral("o PipeWire não respondeu");
        CameraPrivacy fonte(raiz, 20, &pipewire);
        QSignalSpy mudou(&fonte, &PrivacySource::availableChanged);
        QObject ilha;
        fonte.setWanted(&ilha, true);
        QVERIFY(fonte.available());
        QCOMPARE(fonte.apps(), QStringList{QStringLiteral("PipeWire")});
        QVERIFY2(fonte.limit().contains(QStringLiteral("PipeWire")) && fonte.limit().contains(QStringLiteral("o PipeWire não respondeu")),
                 qPrintable(fonte.limit()));
        QCOMPARE(mudou.size(), 1);
        // Sem a leitura nenhuma (a fonte criada sem registro): o mesmo aviso.
        CameraPrivacy semRegistro(raiz, 20);
        semRegistro.setWanted(&ilha, true);
        QVERIFY(!semRegistro.limit().isEmpty());
        // Quando o registro volta, o aviso sai.
        pipewire.motivo.clear();
        pipewire.muda({});
        QVERIFY(fonte.limit().isEmpty());
        QCOMPARE(mudou.size(), 2);
    }

    // Decisão 0002: sem o /proc, a câmera fica sem observar e diz por quê.
    void semOProcDizOMotivo()
    {
        CameraPrivacy fonte(QStringLiteral("/nao/existe/proc"), 20);
        QVERIFY(!fonte.available());
        QVERIFY(!fonte.unavailable().isEmpty());
        QObject ilha;
        fonte.setWanted(&ilha, true);
        QVERIFY(fonte.apps().isEmpty());
    }
    void repousoPorEventosNaoVarreTodosOsProcessos()
    {
        QTemporaryDir proc, dev;
        QFile camera(dev.filePath(QStringLiteral("video0")));
        QVERIFY(camera.open(QIODevice::WriteOnly)); camera.close();
        CameraPrivacy fonte(proc.path(), 20, nullptr, nullptr, dev.path());
        QObject ilha;
        fonte.setWanted(&ilha, true);
        QVERIFY(fonte.eventDriven());
        const quint64 inicio = fonte.scanCount();
        QTest::qWait(150);
        QCOMPARE(fonte.scanCount(), inicio);
        processo(proc.path(), 21, QStringLiteral("zoom"), {QStringLiteral("/dev/video0")});
        QVERIFY(camera.open(QIODevice::ReadOnly));
        QTRY_COMPARE(fonte.apps(), QStringList{QStringLiteral("zoom")});
        // Em uso, mantém a resolução original inclusive para fd herdado/nomes que mudam.
        acabou(proc.path(), 21);
        camera.close();
        QTRY_VERIFY(fonte.apps().isEmpty());
        // A consulta periódica em uso pode vencer o evento de close que já está na fila.
        // Drenar esse último evento antes de medir ausência de varreduras em repouso.
        QTest::qWait(75);
        const quint64 depois = fonte.scanCount();
        QTest::qWait(150);
        QCOMPARE(fonte.scanCount(), depois);
        fonte.setWanted(&ilha, false);
        QVERIFY(!fonte.eventDriven());
    }

    // Com um app do portal usando a câmera (só o PipeWire sabe) ou com um app parado nela, nada de varrer
    // todos os processos a cada passo: eram 120 ms de processador por segundo.
    void emUsoOlhaSoQuemJaUsa()
    {
        QTemporaryDir proc, dev;
        QFile camera(dev.filePath(QStringLiteral("video0")));
        QVERIFY(camera.open(QIODevice::WriteOnly)); camera.close();
        processo(proc.path(), 31, QStringLiteral("obs"), {QStringLiteral("/dev/video0")});
        CameraPrivacy fonte(proc.path(), 20, nullptr, nullptr, dev.path());
        QObject ilha;
        fonte.setWanted(&ilha, true);
        QVERIFY(fonte.eventDriven());
        QCOMPARE(fonte.apps(), QStringList{QStringLiteral("obs")});
        const quint64 inicio = fonte.scanCount();
        QTest::qWait(620); // uns 30 passos
        QVERIFY2(fonte.scanCount() - inicio <= 4, qPrintable(QString::number(fonte.scanCount() - inicio)));
        acabou(proc.path(), 31); // sem evento nenhum: o próximo passo vê
        QTRY_VERIFY_WITH_TIMEOUT(fonte.apps().isEmpty(), 200);
    }

    void cameraConectadaDepoisTambemAcordaOObservador()
    {
        QTemporaryDir proc, dev;
        CameraPrivacy fonte(proc.path(), 20, nullptr, nullptr, dev.path());
        QObject ilha;
        fonte.setWanted(&ilha, true);
        QVERIFY(fonte.eventDriven());
        processo(proc.path(), 22, QStringLiteral("obs"), {QStringLiteral("/dev/video2")});
        QFile nova(dev.filePath(QStringLiteral("video2")));
        QVERIFY(nova.open(QIODevice::WriteOnly)); nova.close();
        QTRY_COMPARE(fonte.apps(), QStringList{QStringLiteral("obs")});
        acabou(proc.path(), 22);
        QVERIFY(QFile::remove(nova.fileName()));
        QTRY_VERIFY(fonte.apps().isEmpty());
    }

    void semEventosMantemOComportamentoDePrivacidade()
    {
        QTemporaryDir proc;
        CameraPrivacy fonte(proc.path(), 20, nullptr, nullptr, proc.filePath(QStringLiteral("dev-inexistente")));
        QObject ilha;
        fonte.setWanted(&ilha, true);
        QVERIFY(!fonte.eventDriven());
        processo(proc.path(), 23, QStringLiteral("firefox"), {QStringLiteral("/dev/video0")});
        QTRY_COMPARE(fonte.apps(), QStringList{QStringLiteral("firefox")});
        acabou(proc.path(), 23);
        QTRY_VERIFY(fonte.apps().isEmpty());
    }

};

ILHA_TEST_MAIN(TestePrivacidadeDaCamera)
#include "teste_privacidade_da_camera.moc"
