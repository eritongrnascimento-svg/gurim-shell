// O adaptador de rede (NmNetworkSource, pela KF6NetworkManagerQt) contra um NetworkManager
// simulado no barramento privado, que faz as vezes do barramento do sistema. Nenhuma rede de
// verdade é tocada: ver ilhaRunSystemBusTest.
// A biblioteca guarda o NetworkManager em um objeto único por processo: um só serviço
// simulado serve a todos os casos, que rodam em ordem e partem do estado deixado pelo anterior.
// A biblioteca faz chamadas que bloqueiam: o serviço simulado responde de outra linha de
// execução, e o teste só o lê e muda por `noServico`.
#include "apoio/teste_do_sistema.h"
#include "fake_dbus_service.h"
#include "fontes/nm_network_source.h"

#include <QThread>

namespace {
const QString kNm = QStringLiteral("org.freedesktop.NetworkManager");
const QString kRaiz = QStringLiteral("/org/freedesktop/NetworkManager");
const QString kDevice = kNm + QStringLiteral(".Device");
const QString kWireless = kNm + QStringLiteral(".Device.Wireless");
const QString kWired = kNm + QStringLiteral(".Device.Wired");
const QString kAp = kNm + QStringLiteral(".AccessPoint");
const QString kSettings = kNm + QStringLiteral(".Settings");
const QString kConnection = kNm + QStringLiteral(".Settings.Connection");
const QString kWifi = kRaiz + QStringLiteral("/Devices/1");
const QString kCabo = kRaiz + QStringLiteral("/Devices/2");
const QString kConfiguracoes = kRaiz + QStringLiteral("/Settings");

QVariant caminhos(const QStringList &lista)
{
    QList<QDBusObjectPath> paths;
    for (const QString &p : lista)
        paths << QDBusObjectPath(p);
    return QVariant::fromValue(paths);
}
QVariant caminho(const QString &p)
{
    return QVariant::fromValue(QDBusObjectPath(p));
}
QVariant motivo(uint estado, uint razao)
{
    QDBusArgument arg;
    arg.beginStructure();
    arg << estado << razao;
    arg.endStructure();
    return QVariant::fromValue(arg);
}
QString ponto(int i)
{
    return kRaiz + QStringLiteral("/AccessPoint/%1").arg(i);
}
QString conexao(int i)
{
    return kConfiguracoes + QStringLiteral("/%1").arg(i);
}
}

// Um NetworkManager com uma placa de Wi-Fi conectada a "Casa", três outras redes ao alcance
// (uma guardada, uma protegida, uma aberta), e uma placa de cabo sem cabo.
struct FakeNetworkManager : FakeDbusService {
    QStringList pontos;
    QStringList conexoes;
    int proximaConexao = 10;

    FakeNetworkManager()
        // Uma conexão própria, aberta na linha do serviço: a da sessão entrega as chamadas na
        // linha principal, que a biblioteca deixa parada enquanto espera a resposta.
        : FakeDbusService(QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("networkmanager-simulado")),
                          QStringLiteral("org.freedesktop.NetworkManager"))
    {
        objects[kRaiz][kNm] = {{QStringLiteral("Devices"), caminhos({kWifi, kCabo})},
                               {QStringLiteral("AllDevices"), caminhos({kWifi, kCabo})},
                               {QStringLiteral("ActiveConnections"), caminhos({})},
                               {QStringLiteral("PrimaryConnection"), caminho(QStringLiteral("/"))},
                               {QStringLiteral("ActivatingConnection"), caminho(QStringLiteral("/"))},
                               {QStringLiteral("NetworkingEnabled"), true},
                               {QStringLiteral("WirelessEnabled"), true},
                               {QStringLiteral("WirelessHardwareEnabled"), true},
                               {QStringLiteral("WwanEnabled"), false},
                               {QStringLiteral("WwanHardwareEnabled"), false},
                               {QStringLiteral("State"), 70u},
                               {QStringLiteral("Connectivity"), 4u},
                               {QStringLiteral("Metered"), 0u},
                               {QStringLiteral("Version"), QStringLiteral("1.52.0")}};
        dispositivo(kWifi, 2, QStringLiteral("wlan0"));
        dispositivo(kCabo, 1, QStringLiteral("enp0s1"));
        objects[kCabo][kWired] = {{QStringLiteral("HwAddress"), QStringLiteral("00:11:22:33:44:56")},
                                  {QStringLiteral("PermHwAddress"), QStringLiteral("00:11:22:33:44:56")},
                                  {QStringLiteral("Speed"), 0u},
                                  {QStringLiteral("Carrier"), false}};
        objects[kCabo][kDevice][QStringLiteral("State")] = 20u; // indisponível: sem cabo
        rede(1, "Casa", 90, true);
        rede(2, "Trabalho", 40, true);
        rede(3, "Vizinho", 60, true);
        rede(4, "Café aberto", 30, false);
        objects[kWifi][kWireless] = {{QStringLiteral("HwAddress"), QStringLiteral("00:11:22:33:44:55")},
                                     {QStringLiteral("PermHwAddress"), QStringLiteral("00:11:22:33:44:55")},
                                     {QStringLiteral("Mode"), 2u},
                                     {QStringLiteral("Bitrate"), 0u},
                                     {QStringLiteral("AccessPoints"), caminhos(pontos)},
                                     {QStringLiteral("ActiveAccessPoint"), caminho(ponto(1))},
                                     {QStringLiteral("WirelessCapabilities"), 0u},
                                     {QStringLiteral("LastScan"), qint64(0)}};
        guardada(1, "Casa");
        guardada(2, "Trabalho");
        objects[kConfiguracoes][kSettings] = {{QStringLiteral("Connections"), caminhos(conexoes)},
                                             {QStringLiteral("Hostname"), QStringLiteral("computador")},
                                             {QStringLiteral("CanModify"), true}};

        methods[kNm + QStringLiteral(".GetDevices")] = [](const QDBusMessage &m) {
            return m.createReply(caminhos({kWifi, kCabo}));
        };
        methods[kNm + QStringLiteral(".GetAllDevices")] = methods[kNm + QStringLiteral(".GetDevices")];
        methods[kWireless + QStringLiteral(".GetAllAccessPoints")] = [this](const QDBusMessage &m) {
            return m.createReply(caminhos(pontos));
        };
        methods[kWireless + QStringLiteral(".GetAccessPoints")] = methods[kWireless + QStringLiteral(".GetAllAccessPoints")];
        methods[kSettings + QStringLiteral(".ListConnections")] = [this](const QDBusMessage &m) {
            return m.createReply(caminhos(conexoes));
        };
        methods[kConnection + QStringLiteral(".GetSettings")] = [this](const QDBusMessage &m) {
            return m.createReply(QVariant::fromValue(configuracoes.value(m.path())));
        };
        methods[kConnection + QStringLiteral(".Delete")] = [this](const QDBusMessage &m) {
            conexoes.removeAll(m.path());
            configuracoes.remove(m.path());
            objects.remove(m.path());
            setProperty(kConfiguracoes, kSettings, QStringLiteral("Connections"), caminhos(conexoes));
            emitSignal(kConfiguracoes, kSettings, QStringLiteral("ConnectionRemoved"), {caminho(m.path())});
            emitSignal(m.path(), kConnection, QStringLiteral("Removed"), {});
            return m.createReply();
        };
        methods[kNm + QStringLiteral(".ActivateConnection")] = [this](const QDBusMessage &m) {
            pedidos << QStringLiteral("ativar %1 %2 %3").arg(m.arguments().value(0).value<QDBusObjectPath>().path(),
                                                             m.arguments().value(1).value<QDBusObjectPath>().path(),
                                                             m.arguments().value(2).value<QDBusObjectPath>().path());
            return m.createReply(caminho(kRaiz + QStringLiteral("/ActiveConnection/1")));
        };
        methods[kNm + QStringLiteral(".AddAndActivateConnection")] = [this](const QDBusMessage &m) {
            const QDBusArgument arg = m.arguments().value(0).value<QDBusArgument>();
            FakeInterfaces config;
            arg >> config;
            pedidos << QStringLiteral("criar %1 %2 %3 %4")
                           .arg(QString::fromUtf8(config.value(QStringLiteral("802-11-wireless")).value(QStringLiteral("ssid")).toByteArray()),
                                config.value(QStringLiteral("802-11-wireless-security")).value(QStringLiteral("psk")).toString(),
                                m.arguments().value(1).value<QDBusObjectPath>().path(),
                                m.arguments().value(2).value<QDBusObjectPath>().path());
            // Como o NetworkManager: o perfil novo fica guardado, mesmo se a ativação falhar.
            const QString novo = conexao(proximaConexao++);
            guardada(novo, config.value(QStringLiteral("802-11-wireless")).value(QStringLiteral("ssid")).toByteArray());
            setProperty(kConfiguracoes, kSettings, QStringLiteral("Connections"), caminhos(conexoes));
            emitSignal(kConfiguracoes, kSettings, QStringLiteral("NewConnection"), {caminho(novo)});
            return m.createReply(QVariantList{caminho(novo), caminho(kRaiz + QStringLiteral("/ActiveConnection/1"))});
        };
        methods[kDevice + QStringLiteral(".Disconnect")] = [this](const QDBusMessage &m) {
            pedidos << QStringLiteral("desconectar %1").arg(m.path());
            return m.createReply();
        };
    }

    // O que o adaptador pediu: "ativar ...", "criar ssid senha placa ponto", "desconectar placa".
    QStringList pedidos;
    QMap<QString, FakeInterfaces> configuracoes;

    void dispositivo(const QString &path, uint tipo, const QString &nome)
    {
        objects[path][kDevice] = {{QStringLiteral("Udi"), path},
                                  {QStringLiteral("Path"), QString()},
                                  {QStringLiteral("Interface"), nome},
                                  {QStringLiteral("IpInterface"), nome},
                                  {QStringLiteral("Driver"), QStringLiteral("simulado")},
                                  {QStringLiteral("DeviceType"), tipo},
                                  {QStringLiteral("State"), 100u},
                                  {QStringLiteral("StateReason"), motivo(100, 0)},
                                  {QStringLiteral("Managed"), true},
                                  {QStringLiteral("Autoconnect"), true},
                                  {QStringLiteral("ActiveConnection"), caminho(QStringLiteral("/"))},
                                  {QStringLiteral("Ip4Config"), caminho(QStringLiteral("/"))},
                                  {QStringLiteral("Ip6Config"), caminho(QStringLiteral("/"))},
                                  {QStringLiteral("Dhcp4Config"), caminho(QStringLiteral("/"))},
                                  {QStringLiteral("Dhcp6Config"), caminho(QStringLiteral("/"))},
                                  {QStringLiteral("AvailableConnections"), caminhos({})},
                                  {QStringLiteral("Capabilities"), 0u},
                                  {QStringLiteral("Mtu"), 1500u},
                                  {QStringLiteral("Real"), true}};
    }
    void rede(int i, const char *ssid, int sinal, bool protegida)
    {
        pontos << ponto(i);
        objects[ponto(i)][kAp] = {{QStringLiteral("Ssid"), QByteArray(ssid)},
                                  {QStringLiteral("Strength"), QVariant::fromValue(uchar(sinal))},
                                  {QStringLiteral("Flags"), protegida ? 1u : 0u},
                                  {QStringLiteral("WpaFlags"), 0u},
                                  {QStringLiteral("RsnFlags"), protegida ? 0x188u : 0u},
                                  {QStringLiteral("Frequency"), 2412u},
                                  {QStringLiteral("HwAddress"), QStringLiteral("AA:BB:CC:00:00:0%1").arg(i)},
                                  {QStringLiteral("Mode"), 2u},
                                  {QStringLiteral("MaxBitrate"), 54000u},
                                  {QStringLiteral("LastSeen"), 1}};
    }
    void guardada(int i, const char *ssid) { guardada(conexao(i), QByteArray(ssid)); }
    void guardada(const QString &path, const QByteArray &ssid)
    {
        conexoes << path;
        objects[path][kConnection] = {{QStringLiteral("Unsaved"), false}, {QStringLiteral("Flags"), 0u},
                                      {QStringLiteral("Filename"), QString()}};
        configuracoes[path] = {{QStringLiteral("connection"),
                                {{QStringLiteral("id"), QString::fromUtf8(ssid)},
                                 {QStringLiteral("uuid"), QStringLiteral("00000000-0000-0000-0000-%1").arg(path.section(QLatin1Char('/'), -1).rightJustified(12, QLatin1Char('0')))},
                                 {QStringLiteral("type"), QStringLiteral("802-11-wireless")}}},
                               {QStringLiteral("802-11-wireless"), {{QStringLiteral("ssid"), ssid}}}};
    }
};

class TesteRedesDoNetworkManager : public QObject {
    Q_OBJECT

    FakeNetworkManager *m_nm = nullptr;
    NmNetworkSource *m_fonte = nullptr;
    QThread m_linha;
    QObject m_noServico; // vive na linha do serviço

    // Roda `f` na linha do serviço simulado e devolve o resultado.
    template<typename F>
    auto noServico(F f)
    {
        decltype(f()) resultado;
        QMetaObject::invokeMethod(&m_noServico, [&] { resultado = f(); }, Qt::BlockingQueuedConnection);
        return resultado;
    }
    void noServicoFaz(const std::function<void()> &f)
    {
        QMetaObject::invokeMethod(&m_noServico, f, Qt::BlockingQueuedConnection);
    }
    QStringList pedidos() { return noServico([this] { return m_nm->pedidos; }); }

    bool espera(const std::function<bool(const NetworkState &)> &pronta)
    {
        return QTest::qWaitFor([&] { return pronta(m_fonte->state()); }, 3000);
    }
    const WifiNetwork *rede(const NetworkState &estado, const QString &ssid)
    {
        for (const WifiNetwork &r : estado.networks)
            if (r.ssid == ssid)
                return &r;
        return nullptr;
    }

private slots:
    void initTestCase()
    {
        m_noServico.moveToThread(&m_linha);
        m_linha.start();
        noServicoFaz([this] { m_nm = new FakeNetworkManager; });
        m_fonte = new NmNetworkSource;
    }
    void cleanupTestCase()
    {
        delete m_fonte;
        noServicoFaz([this] { delete m_nm; });
        m_linha.quit();
        m_linha.wait();
    }
    void cleanup()
    {
        const QStringList semResposta = noServico([this] { return m_nm->unhandled; });
        if (!semResposta.isEmpty())
            qWarning().noquote() << "Sem resposta no NetworkManager simulado:" << semResposta;
    }

    void asRedesChegamComOSinalEAProtecao()
    {
        QVERIFY2(espera([](const NetworkState &s) { return s.networks.size() == 4; }),
                 qPrintable(noServico([this] { return m_nm->unhandled; }).join(QLatin1Char('\n'))));
        const NetworkState estado = m_fonte->state();
        QVERIFY(estado.wifiAvailable);
        QVERIFY(estado.wifiEnabled);
        QStringList ordem;
        for (const WifiNetwork &r : estado.networks)
            ordem << r.ssid;
        // A mais forte primeiro.
        QCOMPARE(ordem, (QStringList{QStringLiteral("Casa"), QStringLiteral("Vizinho"), QStringLiteral("Trabalho"),
                                     QStringLiteral("Café aberto")}));
        const NetworkState s = m_fonte->state();
        QVERIFY(rede(s, QStringLiteral("Casa"))->connected);
        QCOMPARE(rede(s, QStringLiteral("Casa"))->strength, 90);
        QVERIFY(rede(s, QStringLiteral("Casa"))->known);
        QVERIFY(rede(s, QStringLiteral("Trabalho"))->known);
        QVERIFY(!rede(s, QStringLiteral("Vizinho"))->known);
        QVERIFY(rede(s, QStringLiteral("Vizinho"))->secured);
        QVERIFY(!rede(s, QStringLiteral("Café aberto"))->secured);
        QVERIFY(!rede(s, QStringLiteral("Trabalho"))->connected);
    }

    void oCaboMostraOEstadoEAVelocidade()
    {
        QVERIFY(m_fonte->state().wiredAvailable);
        QVERIFY(!m_fonte->state().wiredConnected);
        noServicoFaz([this] { m_nm->setProperties(kCabo, kWired, {{QStringLiteral("Carrier"), true}, {QStringLiteral("Speed"), 1000u}}); });
        noServicoFaz([this] { m_nm->setProperty(kCabo, kDevice, QStringLiteral("State"), 100u); });
        noServicoFaz([this] { m_nm->emitSignal(kCabo, kDevice, QStringLiteral("StateChanged"), {100u, 20u, 0u}); });
        QVERIFY(espera([](const NetworkState &s) { return s.wiredConnected; }));
        QCOMPARE(m_fonte->state().wiredSpeed, 1000);
    }

    void umaRedeGuardadaConectaPelaConexaoGuardada()
    {
        m_fonte->connectTo(QStringLiteral("Trabalho"), QString());
        QVERIFY(QTest::qWaitFor([&] { return !pedidos().isEmpty(); }, 3000));
        QCOMPARE(pedidos().last(), QStringLiteral("ativar %1 %2 %3").arg(conexao(2), kWifi, ponto(2)));
    }

    void umaRedeNovaConectaComASenha()
    {
        m_fonte->connectTo(QStringLiteral("Vizinho"), QStringLiteral("segredo"));
        QVERIFY(QTest::qWaitFor([&] { return pedidos().size() == 2; }, 3000));
        QCOMPARE(pedidos().last(), QStringLiteral("criar Vizinho segredo %1 %2").arg(kWifi, ponto(3)));
        QVERIFY(espera([this](const NetworkState &s) { return rede(s, QStringLiteral("Vizinho"))->known; }));
    }

    // A placa falha com um motivo: a Central mostra a rede e o motivo.
    void aFalhaTrazOMotivo()
    {
        noServicoFaz([this] { m_nm->setProperty(kWifi, kDevice, QStringLiteral("State"), 40u); });
        noServicoFaz([this] { m_nm->emitSignal(kWifi, kDevice, QStringLiteral("StateChanged"), {40u, 100u, 0u}); });
        QVERIFY(espera([](const NetworkState &s) { return s.connecting == QLatin1String("Casa") || s.connecting == QLatin1String("Vizinho"); }));
        noServicoFaz([this] { m_nm->setProperty(kWifi, kDevice, QStringLiteral("State"), 120u); });
        noServicoFaz([this] { m_nm->emitSignal(kWifi, kDevice, QStringLiteral("StateChanged"), {120u, 40u, 7u}); });
        QVERIFY(espera([](const NetworkState &s) { return s.failure != NetworkFailure::None; }));
        QCOMPARE(m_fonte->state().failedNetwork, QStringLiteral("Vizinho"));
        QCOMPARE(m_fonte->state().failure, NetworkFailure::WrongPassword);
        QCOMPARE(m_fonte->state().connecting, QString());
        // O perfil criado com a senha errada é apagado: a rede volta a pedir a senha.
        QVERIFY(espera([this](const NetworkState &s) { return !rede(s, QStringLiteral("Vizinho"))->known; }));
        QVERIFY(noServico([this] { return m_nm->calls; }).contains(conexao(10) + QLatin1Char(' ') + kConnection + QStringLiteral(".Delete")));
    }

    void desconectarPedeAPlaca()
    {
        noServicoFaz([this] { m_nm->setProperty(kWifi, kDevice, QStringLiteral("State"), 100u); });
        noServicoFaz([this] { m_nm->emitSignal(kWifi, kDevice, QStringLiteral("StateChanged"), {100u, 120u, 0u}); });
        m_fonte->disconnectFrom(QStringLiteral("Casa"));
        QVERIFY(QTest::qWaitFor([&] { return pedidos().last().startsWith(QLatin1String("desconectar")); }, 3000));
        QCOMPARE(pedidos().last(), QStringLiteral("desconectar %1").arg(kWifi));
    }

    void esquecerApagaAConexaoGuardada()
    {
        m_fonte->forget(QStringLiteral("Trabalho"));
        QVERIFY(espera([this](const NetworkState &s) { return rede(s, QStringLiteral("Trabalho")) && !rede(s, QStringLiteral("Trabalho"))->known; }));
        QVERIFY(noServico([this] { return m_nm->calls; }).contains(conexao(2) + QLatin1Char(' ') + kConnection + QStringLiteral(".Delete")));
    }

    void ligarEDesligarOWiFi()
    {
        m_fonte->setWifiEnabled(false);
        QVERIFY(QTest::qWaitFor([&] {
            return !noServico([this] { return m_nm->property(kRaiz, kNm, QStringLiteral("WirelessEnabled")); }).toBool();
        }, 3000));
        QVERIFY(espera([](const NetworkState &s) { return !s.wifiEnabled; }));
    }
};

ILHA_SYSTEM_DBUS_TEST_MAIN(TesteRedesDoNetworkManager)
#include "teste_redes_do_networkmanager.moc"
