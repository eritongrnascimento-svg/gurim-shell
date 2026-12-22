// O progresso dos trabalhos (mod: as barras sob os botões da barra de tarefas, 12936-13179) pelo
// que o Plasma vê: as chamadas dos apps ao servidor de trabalhos do plasmashell, observadas sem tomar
// o lugar dele, e o progresso no ícone dos apps (Unity LauncherEntry). Contra um
// `org.kde.JobViewServer` simulado no barramento privado: o simulado segue dono do nome e recebe
// toda chamada; nada é registrado nem enviado pela ilha.
#include "apoio/teste.h"
#include "fake_dbus_service.h"
#include "fontes/job_progress.h"

#include <QDBusConnectionInterface>
#include <QSignalSpy>

namespace {
const QString kServidor = QStringLiteral("org.kde.JobViewServer");

QDBusConnection conexao(const QString &nome)
{
    return QDBusConnection::connectToBus(QDBusConnection::SessionBus, nome);
}
}

class TesteTrabalhosDoPlasma : public QObject {
    Q_OBJECT

    // Um app com um trabalho: o que o KIO manda ao plasmashell (KUiServerV2JobTracker).
    struct Aplicativo {
        QDBusConnection barramento;
        QString nome;
        explicit Aplicativo(const QString &n)
            : barramento(conexao(n))
            , nome(n)
        {
        }
        ~Aplicativo() { QDBusConnection::disconnectFromBus(nome); }
        void atualiza(const QString &trabalho, const QVariantMap &propriedades)
        {
            auto m = QDBusMessage::createMethodCall(kServidor, trabalho, QStringLiteral("org.kde.JobViewV3"), QStringLiteral("update"));
            m << propriedades;
            barramento.send(m);
        }
        void termina(const QString &trabalho, uint codigo = 0)
        {
            auto m = QDBusMessage::createMethodCall(kServidor, trabalho, QStringLiteral("org.kde.JobViewV3"), QStringLiteral("terminate"));
            m << codigo << QString() << QVariantMap();
            barramento.send(m);
        }
        void icone(const QString &uri, const QVariantMap &propriedades)
        {
            auto m = QDBusMessage::createSignal(QStringLiteral("/com/canonical/unity/launcherentry/1"),
                                                QStringLiteral("com.canonical.Unity.LauncherEntry"), QStringLiteral("Update"));
            m << uri << propriedades;
            barramento.send(m);
        }
    };

    // Espera a fonte ver o que o app mandou.
    static bool espera(JobProgress &fonte, const std::function<bool(const ProgressReading &)> &pronta)
    {
        for (int i = 0; i < 100 && !pronta(fonte.reading()); ++i)
            QTest::qWait(20);
        return pronta(fonte.reading());
    }
    static ProgressReading leitura(int estado, int milesimos, bool copia, bool navegador = false)
    {
        return {estado, milesimos, copia, navegador};
    }
    static QVariantMap p(const QString &chave, const QVariant &valor) { return {{chave, valor}}; }

private slots:
    // Uma cópia do Dolphin: sem valor até o primeiro percentual, depois o percentual em milésimos, e
    // some quando termina. O servidor do Plasma segue dono do nome e recebe tudo.
    void umaCopiaDoKde()
    {
        FakeDbusService plasma(conexao(QStringLiteral("plasma")), kServidor);
        JobProgress fonte(QDBusConnection::sessionBus());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QTest::qWait(100); // o barramento vira monitor
        QVERIFY(fonte.jobsAvailable());
        Aplicativo dolphin(QStringLiteral("dolphin"));
        const QString trabalho = QStringLiteral("/JobViewServer/JobViewV3_1");
        dolphin.atualiza(trabalho, {{QStringLiteral("title"), QStringLiteral("Copiando")}, {QStringLiteral("descriptionValue1"), QStringLiteral("file:///a/b")}});
        QVERIFY(espera(fonte, [](const ProgressReading &r) { return r == leitura(ProgressState::Indeterminate, 0, true); }));
        dolphin.atualiza(trabalho, p(QStringLiteral("percent"), 40u));
        QVERIFY(espera(fonte, [](const ProgressReading &r) { return r == leitura(ProgressState::Normal, 400, true); }));
        dolphin.atualiza(trabalho, p(QStringLiteral("percent"), 41u)); // só o que mudou
        QVERIFY(espera(fonte, [](const ProgressReading &r) { return r.permille == 410; }));
        dolphin.termina(trabalho);
        QVERIFY(espera(fonte, [](const ProgressReading &r) { return r == ProgressReading(); }));
        // O simulado não perdeu o nome nem uma chamada: a ilha só observou.
        QVERIFY(conexao(QStringLiteral("quem")).interface()->serviceOwner(kServidor).isValid());
        QVERIFY(plasma.calls.filter(QStringLiteral("JobViewV3.update")).size() >= 3);
        QVERIFY(plasma.calls.filter(QStringLiteral("JobViewV3.terminate")).size() == 1);
    }

    // A origem na web é um download; pausado e erro são os estados do Plasma.
    void downloadsPausadoEErro()
    {
        FakeDbusService plasma(conexao(QStringLiteral("plasma")), kServidor);
        JobProgress fonte(QDBusConnection::sessionBus());
        fonte.setErrorHoldMs(200);
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QTest::qWait(100);
        Aplicativo kget(QStringLiteral("kget"));
        const QString trabalho = QStringLiteral("/JobViewServer/JobViewV3_2");
        kget.atualiza(trabalho, {{QStringLiteral("percent"), 10u}, {QStringLiteral("descriptionValue1"), QStringLiteral("https://exemplo.test/x.iso")}});
        QVERIFY(espera(fonte, [](const ProgressReading &r) { return r == leitura(ProgressState::Normal, 100, false); }));
        kget.atualiza(trabalho, p(QStringLiteral("suspended"), true));
        QVERIFY(espera(fonte, [](const ProgressReading &r) { return r.state == ProgressState::Paused && r.permille == 100; }));
        kget.atualiza(trabalho, p(QStringLiteral("suspended"), false));
        QVERIFY(espera(fonte, [](const ProgressReading &r) { return r.state == ProgressState::Normal; }));
        kget.termina(trabalho, 6); // um erro do KIO: fica vermelho um instante
        QVERIFY(espera(fonte, [](const ProgressReading &r) { return r.state == ProgressState::Error; }));
        QVERIFY(espera(fonte, [](const ProgressReading &r) { return r.state == ProgressState::None; }));
        // O usuário cancelar (código 1) não é erro.
        kget.atualiza(trabalho, p(QStringLiteral("percent"), 50u));
        QVERIFY(espera(fonte, [](const ProgressReading &r) { return r.state == ProgressState::Normal; }));
        kget.termina(trabalho, 1);
        QVERIFY(espera(fonte, [](const ProgressReading &r) { return r.state == ProgressState::None; }));
    }

    // Vários trabalhos juntos: o pior estado e o menor valor (mod 13060-13076); cópias só quando
    // todos são cópias.
    void variosTrabalhosSomam()
    {
        FakeDbusService plasma(conexao(QStringLiteral("plasma")), kServidor);
        JobProgress fonte(QDBusConnection::sessionBus());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QTest::qWait(100);
        Aplicativo a(QStringLiteral("a")), b(QStringLiteral("b"));
        a.atualiza(QStringLiteral("/JobViewServer/JobViewV3_3"), p(QStringLiteral("percent"), 70u));
        b.atualiza(QStringLiteral("/JobViewServer/JobViewV3_4"), p(QStringLiteral("percent"), 30u));
        QVERIFY(espera(fonte, [](const ProgressReading &r) { return r == leitura(ProgressState::Normal, 300, true); }));
        b.atualiza(QStringLiteral("/JobViewServer/JobViewV3_4"), p(QStringLiteral("suspended"), true));
        QVERIFY(espera(fonte, [](const ProgressReading &r) { return r.state == ProgressState::Paused; }));
        a.icone(QStringLiteral("application://firefox.desktop"), {{QStringLiteral("progress"), 0.1}, {QStringLiteral("progress-visible"), true}});
        QVERIFY(espera(fonte, [](const ProgressReading &r) { return !r.copy && r.state == ProgressState::Paused; }));
    }

    // Um app que some com o trabalho aberto (travou) não deixa a pílula cheia para sempre.
    void oAppQueSomeLevaOsTrabalhos()
    {
        FakeDbusService plasma(conexao(QStringLiteral("plasma")), kServidor);
        JobProgress fonte(QDBusConnection::sessionBus());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QTest::qWait(100);
        {
            Aplicativo morre(QStringLiteral("morre"));
            morre.atualiza(QStringLiteral("/JobViewServer/JobViewV3_5"), p(QStringLiteral("percent"), 20u));
            QVERIFY(espera(fonte, [](const ProgressReading &r) { return r.state == ProgressState::Normal; }));
        }
        QVERIFY(espera(fonte, [](const ProgressReading &r) { return r.state == ProgressState::None; }));
    }

    // O progresso no ícone (Unity LauncherEntry): o navegador baixando; some quando deixa de aparecer.
    void oProgressoNoIconeDosApps()
    {
        JobProgress fonte(QDBusConnection::sessionBus());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QTest::qWait(100);
        Aplicativo chrome(QStringLiteral("chrome"));
        const QString uri = QStringLiteral("application://google-chrome.desktop");
        chrome.icone(uri, {{QStringLiteral("progress"), 0.25}, {QStringLiteral("progress-visible"), true}});
        QVERIFY(espera(fonte, [](const ProgressReading &r) { return r == leitura(ProgressState::Normal, 250, false, true); }));
        chrome.icone(uri, p(QStringLiteral("progress"), 0.5)); // só o valor muda
        QVERIFY(espera(fonte, [](const ProgressReading &r) { return r.permille == 500; }));
        // Um contador de não lidos não é progresso.
        chrome.icone(QStringLiteral("application://outro.desktop"), {{QStringLiteral("count"), 3}, {QStringLiteral("count-visible"), true}});
        QTest::qWait(60);
        QCOMPARE(fonte.reading().permille, 500);
        chrome.icone(uri, p(QStringLiteral("progress-visible"), false));
        QVERIFY(espera(fonte, [](const ProgressReading &r) { return r == ProgressReading(); }));
    }

    // Sem ninguém querendo, nada é observado (mod: g_progressWanted); e ao deixar de querer, some.
    void soObservaEnquantoAlguemQuer()
    {
        FakeDbusService plasma(conexao(QStringLiteral("plasma")), kServidor);
        JobProgress fonte(QDBusConnection::sessionBus());
        Aplicativo a(QStringLiteral("a"));
        a.atualiza(QStringLiteral("/JobViewServer/JobViewV3_6"), p(QStringLiteral("percent"), 20u));
        QTest::qWait(100);
        QCOMPARE(fonte.reading(), ProgressReading());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QTest::qWait(100);
        a.atualiza(QStringLiteral("/JobViewServer/JobViewV3_6"), p(QStringLiteral("percent"), 30u));
        QVERIFY(espera(fonte, [](const ProgressReading &r) { return r.state == ProgressState::Normal; }));
        fonte.setWanted(&cliente, false);
        QCOMPARE(fonte.reading(), ProgressReading());
        QVERIFY(!fonte.watching());
    }
};

ILHA_DBUS_TEST_MAIN(TesteTrabalhosDoPlasma)
#include "teste_trabalhos_do_plasma.moc"
