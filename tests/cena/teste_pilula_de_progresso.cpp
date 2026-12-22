// A pílula como barra de progresso ligada às fontes (mod: UpdateFill, 113144, e as opções 41790-41810):
// um trabalho do KDE enche a pílula só com a opção ligada, o parado do navegador aparece pausado, a
// carga vem da UPower que a ilha já lê, as cores escolhidas valem e as opções deixam de ser
// esmaecidas. Contra um servidor de trabalhos simulado no barramento privado: nenhuma cópia nem
// download de verdade, e o simulado segue dono de `org.kde.JobViewServer`.
#include "../adaptadores/fake_dbus_service.h"
#include "aplicativo/fill_binding.h"
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"

#include <QDBusConnectionInterface>
#include <QSignalSpy>
#include <QTemporaryDir>

namespace {
const QString kServidor = QStringLiteral("org.kde.JobViewServer");

QDBusConnection conexao(const QString &nome)
{
    return QDBusConnection::connectToBus(QDBusConnection::SessionBus, nome);
}

struct EnergiaDeTeste : PowerSource {
    PowerState estado;
    PowerState state() const override { return estado; }
    void setProfile(const QString &) override {}
    void muda(bool bateria, double carga, bool carregando)
    {
        estado.battery = bateria;
        estado.percent = carga;
        estado.charging = carregando;
        estado.chargingNow = carregando;
        emit changed();
    }
};
}

class TestePilulaDeProgresso : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        Ilha(const QString &arquivo, JobProgress &trabalhos, EnergiaDeTeste &energia, int baixar, int carga)
            : opcoes(arquivo, padroesDoMod())
        {
            opcoes.setValue(QStringLiteral("islandNetwork"), 0);
            opcoes.setValue(QStringLiteral("islandVolume"), 0);
            opcoes.setValue(QStringLiteral("islandDownloadFill"), baixar);
            opcoes.setValue(QStringLiteral("islandChargeFill"), carga);
            bindOptions(opcoes, modelo);
            bindFill(trabalhos, energia, modelo, 1000);
        }
        FillModel *enche() { return modelo.fill(); }
        void passa(double segundos)
        {
            for (double t = 0; t < segundos; t += 0.1)
                modelo.advanceTime(0.1);
        }
    };
    QString arquivoNovo()
    {
        static int n = 0;
        return m_pasta.filePath(QStringLiteral("ilharc%1").arg(++n));
    }
    static void manda(QDBusConnection &app, const QString &trabalho, const QVariantMap &propriedades)
    {
        auto m = QDBusMessage::createMethodCall(kServidor, trabalho, QStringLiteral("org.kde.JobViewV3"), QStringLiteral("update"));
        m << propriedades;
        app.send(m);
    }

private slots:
    // Uma cópia do Dolphin enche a pílula com a opção ligada e a esvazia quando acaba; sem a opção,
    // nem se olha os trabalhos. O servidor do Plasma segue dono do nome.
    void umaCopiaEncheAPilulaSoComAOpcao()
    {
        FakeDbusService plasma(conexao(QStringLiteral("plasma")), kServidor);
        JobProgress trabalhos(QDBusConnection::sessionBus());
        EnergiaDeTeste energia;
        Ilha desligada(arquivoNovo(), trabalhos, energia, 0, 0);
        QTest::qWait(150);
        QVERIFY(!trabalhos.watching());
        Ilha ilha(arquivoNovo(), trabalhos, energia, 1, 0);
        QTRY_VERIFY(trabalhos.watching());
        QTest::qWait(150);
        QVERIFY(trabalhos.jobsAvailable());
        QDBusConnection dolphin = conexao(QStringLiteral("dolphin"));
        manda(dolphin, QStringLiteral("/JobViewServer/JobViewV3_1"), {{QStringLiteral("percent"), 35u}});
        QTRY_VERIFY(ilha.enche()->wanted());
        QCOMPARE(ilha.enche()->target(), 0.35);
        QVERIFY(!desligada.enche()->wanted());
        // Chega ao fim: a pílula brilha (feito) e depois esvazia.
        manda(dolphin, QStringLiteral("/JobViewServer/JobViewV3_1"), {{QStringLiteral("percent"), 100u}});
        QTRY_COMPARE(ilha.enche()->target(), 1.0);
        auto m = QDBusMessage::createMethodCall(kServidor, QStringLiteral("/JobViewServer/JobViewV3_1"), QStringLiteral("org.kde.JobViewV3"),
                                                QStringLiteral("terminate"));
        m << 0u << QString() << QVariantMap();
        dolphin.send(m);
        QTRY_COMPARE(ilha.enche()->end(), 1);
        ilha.passa(1.5);
        QVERIFY(!ilha.enche()->wanted());
        QVERIFY(QDBusConnection::sessionBus().interface()->serviceOwner(kServidor).isValid());
        QDBusConnection::disconnectFromBus(QStringLiteral("dolphin"));
    }

    // Mod 113167-113176 e 5809-5815: a carga pela UPower só carregando de fato; o download de navegador
    // parado há 30 s aparece pausado (pelo progresso no ícone, como a barra de tarefas).
    void aCargaEOParadoPausado()
    {
        JobProgress trabalhos(QDBusConnection::sessionBus());
        EnergiaDeTeste energia;
        Ilha ilha(arquivoNovo(), trabalhos, energia, 1, 1);
        QTRY_VERIFY(trabalhos.watching());
        QTest::qWait(150);
        energia.muda(true, 64, true);
        QCOMPARE(ilha.enche()->target(), 0.64);
        energia.muda(true, 64, false); // na tomada, segurada pelo limite de carga
        QVERIFY(!ilha.enche()->wanted());
        energia.muda(true, 64, true);
        QDBusConnection chrome = conexao(QStringLiteral("chrome"));
        auto m = QDBusMessage::createSignal(QStringLiteral("/com/canonical/unity/launcherentry/7"), QStringLiteral("com.canonical.Unity.LauncherEntry"),
                                            QStringLiteral("Update"));
        m << QStringLiteral("application://google-chrome.desktop")
          << QVariantMap{{QStringLiteral("progress"), 0.4}, {QStringLiteral("progress-visible"), true}};
        chrome.send(m);
        QTRY_COMPARE(trabalhos.reading().permille, 400);
        QCOMPARE(ilha.enche()->download(), false); // ainda não passaram os 5 s: a carga segue
        QCOMPARE(ilha.enche()->target(), 0.64);
        ilha.passa(5.2);
        QCOMPARE(ilha.enche()->target(), 0.4);
        QCOMPARE(ilha.enche()->state(), ProgressState::Normal);
        ilha.passa(31);
        QCOMPARE(ilha.enche()->state(), ProgressState::Paused);
        QCOMPARE(ilha.enche()->color(), QColor::fromRgbF(1.0f, 0.8f, 0.0f));
        // Sem a opção "parado aparece pausado", segue normal.
        ilha.opcoes.setValue(QStringLiteral("islandDownloadStalled"), 0);
        QCOMPARE(ilha.enche()->state(), ProgressState::Normal);
        QDBusConnection::disconnectFromBus(QStringLiteral("chrome"));
    }

    // As cores e o estilo escolhidos chegam ao modelo (mod 35338, 41797-41810); "Personalizar…" guarda a cor
    // própria e passa a valer.
    void asCoresEOEstiloEscolhidos()
    {
        JobProgress trabalhos(QDBusConnection::sessionBus());
        EnergiaDeTeste energia;
        Ilha ilha(arquivoNovo(), trabalhos, energia, 0, 1);
        QCOMPARE(ilha.enche()->style(), 1); // o padrão do mod: onda líquida (120980)
        ilha.opcoes.setValue(QStringLiteral("islandFillStyle"), 2);
        QCOMPARE(ilha.enche()->style(), 2);
        energia.muda(true, 50, true);
        QCOMPARE(ilha.enche()->color(), QColor(0x30, 0xD1, 0x58));
        OptionsCatalog catalogo(&ilha.opcoes);
        catalogo.setValue(QStringLiteral("choice:FillChargeColor"), 1);
        QCOMPARE(ilha.enche()->color(), QColor(0x0A, 0x84, 0xFF));
        // "Personalizar…" só vale depois de escolhida a cor.
        QSignalSpy pediu(&catalogo, &OptionsCatalog::actionRequested);
        catalogo.setValue(QStringLiteral("choice:FillChargeColor"), 3);
        QCOMPARE(pediu.size(), 1);
        QCOMPARE(ilha.enche()->color(), QColor(0x0A, 0x84, 0xFF));
        catalogo.setFillColor(2, QStringLiteral("#123456"));
        QCOMPARE(ilha.enche()->color(), QColor(0x12, 0x34, 0x56));
        QCOMPARE(catalogo.fillColor(2), QStringLiteral("#123456"));
    }

    // As sete opções deixam de ser esmaecidas pelo "ainda não" (a decisão 0004); as que dependem de outra
    // seguem dependendo dela (mod 85238-85360).
    void asOpcoesNaoFicamEsmaecidasPeloAindaNao()
    {
        JobProgress trabalhos(QDBusConnection::sessionBus());
        SettingsStore opcoes(arquivoNovo(), padroesDoMod());
        OptionsCatalog catalogo(&opcoes);
        EnergiaDeTeste energia;
        bindFillOptions(trabalhos, energia, catalogo);
        for (const char *id : {"pref:DownloadFill", "pref:ChargeFill"}) {
            const QVariantMap estado = catalogo.state(QLatin1String(id));
            QVERIFY(!estado.value(QStringLiteral("dimmed")).toBool());
        }
        for (const char *id : {"pref:DownloadStalled", "choice:FillColor", "choice:FillCopyColor", "choice:FillChargeColor", "choice:FillStyle"}) {
            const QVariantMap estado = catalogo.state(QLatin1String(id));
            QVERIFY2(estado.value(QStringLiteral("dimmed")).toBool(), id); // as duas ligações estão desligadas
            QVERIFY2(estado.value(QStringLiteral("reason")).toString() != QLatin1String("Ainda não disponível"), id);
        }
        opcoes.setValue(QStringLiteral("islandDownloadFill"), 1);
        opcoes.setValue(QStringLiteral("islandChargeFill"), 1);
        for (const char *id : {"pref:DownloadStalled", "choice:FillColor", "choice:FillCopyColor", "choice:FillChargeColor", "choice:FillStyle"})
            QVERIFY2(!catalogo.state(QLatin1String(id)).value(QStringLiteral("dimmed")).toBool(), id);
    }

    // O anel da bateria (mod: islandBatteryRing, 41953; BatteryRingHere, 75088; UpdateRingPercent, 113250):
    // a carga vem da UPower que a ilha já lê, em por cento inteiro; sem bateria, -1 e a opção esmaecida
    // (43849); na Barra também (85205); a opção vale 0 a 2 como em SetIslandPref (98161) e o entalhe da
    // bateria é o único com o anel quando a opção é 1 (InThisNotch, 73636).
    void oAnelSegueAUPowerEAsOpcoes()
    {
        JobProgress trabalhos(QDBusConnection::sessionBus());
        EnergiaDeTeste energia;
        Ilha ilha(arquivoNovo(), trabalhos, energia, 0, 0);
        OptionsCatalog catalogo(&ilha.opcoes);
        bindFillOptions(trabalhos, energia, catalogo);
        // Sem bateria: nenhuma carga, e a opção esmaecida com o motivo do mod.
        QCOMPARE(ilha.enche()->ring(), 0); // o padrão do mod (120920)
        QCOMPARE(ilha.enche()->ringPercent(), -1);
        QVariantMap estado = catalogo.state(QStringLiteral("choice:BatteryRing"));
        QVERIFY(estado.value(QStringLiteral("dimmed")).toBool());
        QVERIFY(estado.value(QStringLiteral("reason")).toString().startsWith(QStringLiteral("Este computador não tem bateria")));
        QSignalSpy mudou(ilha.enche(), &FillModel::ringChanged);
        energia.muda(true, 63.6, false);
        QCOMPARE(ilha.enche()->ringPercent(), 64);
        QCOMPARE(mudou.size(), 1);
        energia.muda(true, 63.6, true); // só carregar não muda o anel
        QCOMPARE(mudou.size(), 1);
        energia.muda(true, 15, true);
        QCOMPARE(ilha.enche()->ringPercent(), 15);
        QVERIFY(!catalogo.state(QStringLiteral("choice:BatteryRing")).value(QStringLiteral("dimmed")).toBool());
        // A opção: 0 a 2, o resto fica preso (mod: 98161).
        catalogo.setValue(QStringLiteral("choice:BatteryRing"), 2);
        QCOMPARE(ilha.enche()->ring(), 2);
        QCOMPARE(ilha.opcoes.value(QStringLiteral("islandBatteryRing")).toInt(), 2);
        ilha.opcoes.setValue(QStringLiteral("islandBatteryRing"), 7);
        QCOMPARE(ilha.enche()->ring(), 2);
        // Na Barra a opção não vale: esmaecida.
        ilha.opcoes.setValue(QStringLiteral("islandBar"), 1);
        QVERIFY(catalogo.state(QStringLiteral("choice:BatteryRing")).value(QStringLiteral("dimmed")).toBool());
        ilha.opcoes.setValue(QStringLiteral("islandBar"), 0);
        // Com entalhes, só o da bateria é "este entalhe"; sem entalhes, a pílula é.
        QVERIFY(ilha.modelo.inBatteryNotch());
        ilha.opcoes.setValue(QStringLiteral("islandPillNotches"), 3);
        const int da = ilha.modelo.notchOf(IslandModel::Battery);
        for (int lugar = 0; lugar < 3; ++lugar)
            QCOMPARE(ilha.modelo.notch(lugar)->inBatteryNotch(), lugar == da);
        energia.muda(false, 0, false);
        QCOMPARE(ilha.enche()->ringPercent(), -1);
        QVERIFY(catalogo.state(QStringLiteral("choice:BatteryRing")).value(QStringLiteral("dimmed")).toBool());
    }
};

ILHA_DBUS_TEST_MAIN(TestePilulaDeProgresso)
#include "teste_pilula_de_progresso.moc"
