// O adaptador de energia (UPower e power-profiles-daemon) contra serviços simulados no
// barramento privado, que faz as vezes do barramento do sistema. Nenhuma bateria ou perfil
// de energia de verdade é tocado: ver ilhaRunSystemBusTest.
#include "apoio/teste_do_sistema.h"
#include "fake_dbus_service.h"
#include "fontes/upower_power_source.h"

namespace {
QDBusConnection conexao(const QString &nome)
{
    return QDBusConnection::connectToBus(QDBusConnection::SessionBus, nome);
}

const QString kBateria = QStringLiteral("/org/freedesktop/UPower/devices/DisplayDevice");
const QString kDevice = QStringLiteral("org.freedesktop.UPower.Device");

struct FakeUPower : FakeDbusService {
    explicit FakeUPower(bool bateria = true)
        : FakeDbusService(conexao(QStringLiteral("upower")), QStringLiteral("org.freedesktop.UPower"))
    {
        objects[kBateria][kDevice] = {{QStringLiteral("IsPresent"), bateria},
                                      {QStringLiteral("Type"), uint(bateria ? 2 : 0)},
                                      {QStringLiteral("Percentage"), bateria ? 76.0 : 0.0},
                                      {QStringLiteral("State"), uint(bateria ? 2 : 0)}};
    }
};

using Perfis = QList<QVariantMap>;

// O power-profiles-daemon com o nome novo, ou só o antigo (net.hadess).
struct FakePerfis : FakeDbusService {
    explicit FakePerfis(bool antigo = false)
        : FakeDbusService(conexao(QStringLiteral("ppd")),
                          antigo ? QStringLiteral("net.hadess.PowerProfiles") : QStringLiteral("org.freedesktop.UPower.PowerProfiles"))
        , caminho(antigo ? QStringLiteral("/net/hadess/PowerProfiles") : QStringLiteral("/org/freedesktop/UPower/PowerProfiles"))
        , interface(antigo ? QStringLiteral("net.hadess.PowerProfiles") : QStringLiteral("org.freedesktop.UPower.PowerProfiles"))
    {
        qDBusRegisterMetaType<Perfis>();
        Perfis perfis;
        for (const char *nome : {"power-saver", "balanced", "performance"})
            perfis << QVariantMap{{QStringLiteral("Profile"), QLatin1String(nome)}, {QStringLiteral("Driver"), QStringLiteral("x")}};
        objects[caminho][interface] = {{QStringLiteral("ActiveProfile"), QStringLiteral("balanced")},
                                       {QStringLiteral("Profiles"), QVariant::fromValue(perfis)}};
    }
    QString caminho;
    QString interface;
};

bool espera(UPowerPowerSource &fonte, const std::function<bool(const PowerState &)> &pronta)
{
    return QTest::qWaitFor([&] { return pronta(fonte.state()); }, 3000);
}
} // namespace

class TesteEnergiaDoUPower : public QObject {
    Q_OBJECT
private slots:
    void aBateriaChegaComONivelEACarga()
    {
        FakeUPower upower;
        UPowerPowerSource fonte;
        QVERIFY2(espera(fonte, [](const PowerState &s) { return s.battery; }), qPrintable(upower.unhandled.join(QLatin1Char('\n'))));
        QCOMPARE(fonte.state().percent, 76.0);
        QVERIFY(!fonte.state().charging);
        upower.setProperties(kBateria, kDevice, {{QStringLiteral("State"), uint(1)}, {QStringLiteral("Percentage"), 77.0}});
        QVERIFY(espera(fonte, [](const PowerState &s) { return s.charging && s.percent == 77.0; }));
    }

    // No carregador é carregando, cheia ou segurada pelo limite de carga (mod: ACLineStatus).
    void noCarregadorMesmoCheia_data()
    {
        QTest::addColumn<uint>("estado");
        QTest::addColumn<bool>("noCarregador");
        QTest::newRow("carregando") << 1u << true;
        QTest::newRow("descarregando") << 2u << false;
        QTest::newRow("cheia") << 4u << true;
        QTest::newRow("segurada pelo limite") << 5u << true;
    }
    void noCarregadorMesmoCheia()
    {
        QFETCH(uint, estado);
        QFETCH(bool, noCarregador);
        FakeUPower upower;
        upower.objects[kBateria][kDevice][QStringLiteral("State")] = estado;
        UPowerPowerSource fonte;
        QVERIFY(espera(fonte, [](const PowerState &s) { return s.battery; }));
        QCOMPARE(fonte.state().charging, noCarregador);
        // Carregando de fato (a pílula enche, mod 113169-113172) só no estado 1 do UPower: cheia ou
        // segurada por um limite de carga está na tomada e não carrega.
        QCOMPARE(fonte.state().chargingNow, estado == 1u);
    }

    void semBateriaNaoHaBateria()
    {
        FakeUPower upower(false);
        FakePerfis perfis;
        UPowerPowerSource fonte;
        QVERIFY(espera(fonte, [](const PowerState &s) { return !s.profiles.isEmpty(); }));
        QVERIFY(!fonte.state().battery);
    }

    void osPerfisChegamETrocam_data()
    {
        QTest::addColumn<bool>("antigo");
        QTest::newRow("UPower.PowerProfiles") << false;
        QTest::newRow("net.hadess") << true;
    }
    void osPerfisChegamETrocam()
    {
        QFETCH(bool, antigo);
        FakePerfis perfis(antigo);
        UPowerPowerSource fonte;
        QVERIFY2(espera(fonte, [](const PowerState &s) { return s.profiles.size() == 3; }),
                 qPrintable(perfis.unhandled.join(QLatin1Char('\n'))));
        QCOMPARE(fonte.state().profiles,
                 (QStringList{QStringLiteral("power-saver"), QStringLiteral("balanced"), QStringLiteral("performance")}));
        QCOMPARE(fonte.state().profile, QStringLiteral("balanced"));
        fonte.setProfile(QStringLiteral("power-saver"));
        QVERIFY(espera(fonte, [](const PowerState &s) { return s.profile == QLatin1String("power-saver"); }));
        QCOMPARE(perfis.property(perfis.caminho, perfis.interface, QStringLiteral("ActiveProfile")).toString(),
                 QStringLiteral("power-saver"));
    }

    void semOsServicosNadaAparece()
    {
        UPowerPowerSource fonte;
        QTest::qWait(150);
        QCOMPARE(fonte.state(), PowerState());
    }
};

ILHA_SYSTEM_DBUS_TEST_MAIN(TesteEnergiaDoUPower)
#include "teste_energia_do_upower.moc"
