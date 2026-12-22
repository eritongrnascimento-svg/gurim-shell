// O adaptador de Bluetooth (BluezBluetoothSource, pela KF6BluezQt) contra um BlueZ simulado
// no barramento privado, que faz as vezes do barramento do sistema. Nenhum Bluetooth de
// verdade é tocado: ver ilhaRunSystemBusTest.
#include "apoio/teste_do_sistema.h"
#include "fake_dbus_service.h"
#include "fontes/bluez_bluetooth_source.h"

#include <QSignalSpy>

namespace {
const QString kAdapter = QStringLiteral("/org/bluez/hci0");
const QString kAdapter1 = QStringLiteral("org.bluez.Adapter1");
const QString kDevice1 = QStringLiteral("org.bluez.Device1");

QString caminho(const QString &endereco)
{
    return kAdapter + QStringLiteral("/dev_") + QString(endereco).replace(QLatin1Char(':'), QLatin1Char('_'));
}
}

// Um BlueZ com um adaptador e três dispositivos: fones conectados, uma caixa e um teclado
// pareados, e um celular visto mas não pareado.
struct FakeBluez : FakeDbusService {
    explicit FakeBluez(bool comAdaptador = true)
        : FakeDbusService(QDBusConnection::sessionBus(), QStringLiteral("org.bluez"))
    {
        objects[QStringLiteral("/org/bluez")] = {{QStringLiteral("org.bluez.AgentManager1"), {}},
                                                 {QStringLiteral("org.bluez.ProfileManager1"), {}}};
        if (!comAdaptador)
            return;
        objects[kAdapter][kAdapter1] = {{QStringLiteral("Address"), QStringLiteral("00:00:00:00:00:01")},
                                        {QStringLiteral("Name"), QStringLiteral("hci0")},
                                        {QStringLiteral("Alias"), QStringLiteral("Computador")},
                                        {QStringLiteral("Class"), quint32(0)},
                                        {QStringLiteral("Powered"), true},
                                        {QStringLiteral("Discoverable"), false},
                                        {QStringLiteral("Pairable"), true},
                                        {QStringLiteral("Discovering"), false},
                                        {QStringLiteral("UUIDs"), QStringList()}};
        dispositivo(QStringLiteral("AA:00:00:00:00:01"), QStringLiteral("Fones"), QStringLiteral("audio-headphones"), 0x240418, true, true);
        dispositivo(QStringLiteral("AA:00:00:00:00:02"), QStringLiteral("Caixa da sala"), QStringLiteral("audio-speakers"), 0x240414, true, false);
        dispositivo(QStringLiteral("AA:00:00:00:00:03"), QStringLiteral("Teclado"), QStringLiteral("input-keyboard"), 0x002540, true, false);
        dispositivo(QStringLiteral("AA:00:00:00:00:04"), QStringLiteral("Celular de alguém"), QStringLiteral("phone"), 0x5a020c, false, false);
        // Conectar e desconectar mudam a propriedade, como o BlueZ.
        methods[kDevice1 + QStringLiteral(".Connect")] = [this](const QDBusMessage &m) {
            setProperty(m.path(), kDevice1, QStringLiteral("Connected"), true);
            return m.createReply();
        };
        methods[kDevice1 + QStringLiteral(".Disconnect")] = [this](const QDBusMessage &m) {
            setProperty(m.path(), kDevice1, QStringLiteral("Connected"), false);
            return m.createReply();
        };
    }

    void dispositivo(const QString &endereco, const QString &nome, const QString &icone, quint32 classe, bool pareado,
                     bool conectado)
    {
        objects[caminho(endereco)][kDevice1] = {{QStringLiteral("Address"), endereco},
                                                {QStringLiteral("Name"), nome},
                                                {QStringLiteral("Alias"), nome},
                                                {QStringLiteral("Icon"), icone},
                                                {QStringLiteral("Class"), classe},
                                                {QStringLiteral("Paired"), pareado},
                                                {QStringLiteral("Trusted"), pareado},
                                                {QStringLiteral("Blocked"), false},
                                                {QStringLiteral("Connected"), conectado},
                                                {QStringLiteral("Adapter"), QVariant::fromValue(QDBusObjectPath(kAdapter))},
                                                {QStringLiteral("UUIDs"), QStringList()}};
    }
};

class TesteBluetoothDoBluez : public QObject {
    Q_OBJECT

    // Espera a fonte ficar como `pronta` diz.
    static bool espera(BluezBluetoothSource &fonte, const std::function<bool(const BluetoothState &)> &pronta)
    {
        return QTest::qWaitFor([&] { return pronta(fonte.state()); }, 3000);
    }

private slots:
    void osPareadosChegamComOTipoEOEstado()
    {
        FakeBluez bluez;
        BluezBluetoothSource fonte;
        QVERIFY2(espera(fonte, [](const BluetoothState &s) { return s.devices.size() == 3; }),
                 qPrintable(bluez.unhandled.join(QLatin1Char('\n'))));
        const BluetoothState estado = fonte.state();
        QVERIFY(estado.available);
        QVERIFY(estado.powered);
        QStringList nomes;
        for (const BluetoothDevice &d : estado.devices)
            nomes << d.name;
        nomes.sort();
        // O não pareado fica de fora.
        QCOMPARE(nomes, (QStringList{QStringLiteral("Caixa da sala"), QStringLiteral("Fones"), QStringLiteral("Teclado")}));
        for (const BluetoothDevice &d : estado.devices) {
            QCOMPARE(d.audio, d.name != QLatin1String("Teclado"));
            QCOMPARE(d.connected, d.name == QLatin1String("Fones"));
        }
    }

    void conectarEDesconectarChamamODispositivo()
    {
        FakeBluez bluez;
        BluezBluetoothSource fonte;
        QVERIFY(espera(fonte, [](const BluetoothState &s) { return s.devices.size() == 3; }));
        QSignalSpy mudou(&fonte, &BluetoothSource::changed);
        fonte.connectDevice(QStringLiteral("AA:00:00:00:00:02"));
        QVERIFY(espera(fonte, [](const BluetoothState &s) {
            for (const BluetoothDevice &d : s.devices)
                if (d.name == QLatin1String("Caixa da sala"))
                    return d.connected && !d.connecting;
            return false;
        }));
        fonte.disconnectDevice(QStringLiteral("AA:00:00:00:00:01"));
        QVERIFY(espera(fonte, [](const BluetoothState &s) {
            for (const BluetoothDevice &d : s.devices)
                if (d.name == QLatin1String("Fones"))
                    return !d.connected;
            return false;
        }));
        QVERIFY(bluez.calls.contains(caminho(QStringLiteral("AA:00:00:00:00:02")) + QStringLiteral(" org.bluez.Device1.Connect")));
        QVERIFY(bluez.calls.contains(caminho(QStringLiteral("AA:00:00:00:00:01")) + QStringLiteral(" org.bluez.Device1.Disconnect")));
        QVERIFY(mudou.count() > 0);
    }

    // Ligar e desligar pelo Powered do adaptador (nunca pelo rfkill).
    void desligarMudaOPoweredDoAdaptador()
    {
        FakeBluez bluez;
        BluezBluetoothSource fonte;
        QVERIFY(espera(fonte, [](const BluetoothState &s) { return s.available; }));
        fonte.setPowered(false);
        QVERIFY(espera(fonte, [](const BluetoothState &s) { return s.available && !s.powered; }));
        QCOMPARE(bluez.property(kAdapter, kAdapter1, QStringLiteral("Powered")).toBool(), false);
        fonte.setPowered(true);
        QVERIFY(espera(fonte, [](const BluetoothState &s) { return s.powered; }));
    }

    void semAdaptadorNaoHaBluetooth()
    {
        FakeBluez bluez(false);
        BluezBluetoothSource fonte;
        QTest::qWait(200);
        QVERIFY(!fonte.state().available);
        fonte.setPowered(true);
        fonte.connectDevice(QStringLiteral("AA:00:00:00:00:02"));
        QVERIFY(!fonte.state().available);
    }

    void semOBlueZNaoHaBluetooth()
    {
        BluezBluetoothSource fonte;
        QTest::qWait(200);
        QVERIFY(!fonte.state().available);
    }
};

ILHA_SYSTEM_DBUS_TEST_MAIN(TesteBluetoothDoBluez)
#include "teste_bluetooth_do_bluez.moc"
