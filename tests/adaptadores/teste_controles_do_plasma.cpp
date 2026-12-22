// Os adaptadores dos controles do Plasma (luz noturna do KWin, "Não incomodar" do servidor
// de notificações, brilho do PowerDevil) contra serviços simulados no barramento privado.
// Nenhuma luz noturna, notificação ou tela de verdade é tocada.
#include "apoio/teste.h"
#include "fake_dbus_service.h"
#include "fontes/plasma_sources.h"

namespace {
// Cada serviço simulado na sua conexão: a de um serviço "de fora" da ilha.
QDBusConnection conexao(const QString &nome)
{
    return QDBusConnection::connectToBus(QDBusConnection::SessionBus, nome);
}

const QString kLuz = QStringLiteral("/org/kde/KWin/NightLight");
const QString kLuzI = QStringLiteral("org.kde.KWin.NightLight");

struct FakeNightLight : FakeDbusService {
    explicit FakeNightLight(bool enabled = true)
        : FakeDbusService(conexao(QStringLiteral("kwin")), QStringLiteral("org.kde.KWin"))
    {
        objects[kLuz][kLuzI] = {{QStringLiteral("available"), true},
                                {QStringLiteral("enabled"), enabled},
                                {QStringLiteral("inhibited"), false},
                                {QStringLiteral("running"), enabled}};
        methods[kLuzI + QStringLiteral(".inhibit")] = [this](const QDBusMessage &m) {
            setProperty(kLuz, kLuzI, QStringLiteral("inhibited"), true);
            return m.createReply(QVariant::fromValue(uint(7)));
        };
        methods[kLuzI + QStringLiteral(".uninhibit")] = [this](const QDBusMessage &m) {
            uninhibited << m.arguments().value(0).toUInt();
            setProperty(kLuz, kLuzI, QStringLiteral("inhibited"), false);
            return m.createReply();
        };
    }
    QList<uint> uninhibited;
};

const QString kNot = QStringLiteral("/org/freedesktop/Notifications");
const QString kNotI = QStringLiteral("org.freedesktop.Notifications");

struct FakeNotificacoes : FakeDbusService {
    FakeNotificacoes()
        : FakeDbusService(conexao(QStringLiteral("plasmashell")), kNotI)
    {
        objects[kNot][kNotI] = {{QStringLiteral("Inhibited"), false}};
        methods[kNotI + QStringLiteral(".Inhibit")] = [this](const QDBusMessage &m) {
            inhibits << m.arguments().value(0).toString();
            setProperty(kNot, kNotI, QStringLiteral("Inhibited"), true);
            return m.createReply(QVariant::fromValue(uint(3)));
        };
        methods[kNotI + QStringLiteral(".UnInhibit")] = [this](const QDBusMessage &m) {
            if (m.arguments().value(0).toUInt() == 3)
                setProperty(kNot, kNotI, QStringLiteral("Inhibited"), false);
            return m.createReply();
        };
    }
    QStringList inhibits;
};

// Os atalhos globais do plasmashell: "toggle do not disturb" desliga o "Não incomodar" do Plasma.
struct FakeAtalhosGlobais : FakeDbusService {
    explicit FakeAtalhosGlobais(FakeNotificacoes &notificacoes)
        : FakeDbusService(conexao(QStringLiteral("kglobalaccel")), QStringLiteral("org.kde.kglobalaccel"))
    {
        methods[QStringLiteral("org.kde.kglobalaccel.Component.invokeShortcut")] = [this, &notificacoes](const QDBusMessage &m) {
            invoked << m.path() + QLatin1Char(' ') + m.arguments().value(0).toString();
            notificacoes.setProperty(kNot, kNotI, QStringLiteral("Inhibited"), false);
            return m.createReply();
        };
    }
    QStringList invoked;
};

const QString kBrilho = QStringLiteral("/org/kde/ScreenBrightness");
const QString kBrilhoI = QStringLiteral("org.kde.ScreenBrightness");
const QString kTelaI = QStringLiteral("org.kde.ScreenBrightness.Display");

struct FakePowerDevil : FakeDbusService {
    FakePowerDevil()
        : FakeDbusService(conexao(QStringLiteral("powerdevil")), kBrilhoI)
    {
        objects[kBrilho][kBrilhoI] = {{QStringLiteral("DisplaysDBusNames"), QStringList{QStringLiteral("display0"), QStringLiteral("display1")}}};
        tela(QStringLiteral("display0"), QStringLiteral("Tela do notebook"), 9000, 10000);
        tela(QStringLiteral("display1"), QStringLiteral("Monitor"), 30, 100);
        methods[kTelaI + QStringLiteral(".SetBrightness")] = [this](const QDBusMessage &m) {
            const QString nome = m.path().section(QLatin1Char('/'), -1);
            const int valor = m.arguments().value(0).toInt();
            sets << nome + QLatin1Char(' ') + QString::number(valor);
            objects[m.path()][kTelaI][QStringLiteral("Brightness")] = valor;
            emitSignal(kBrilho, kBrilhoI, QStringLiteral("BrightnessChanged"), {nome, valor, QString(), QString()});
            return m.createReply();
        };
    }
    void tela(const QString &nome, const QString &rotulo, int brilho, int maximo)
    {
        objects[kBrilho + QLatin1Char('/') + nome][kTelaI] = {{QStringLiteral("Label"), rotulo},
                                                              {QStringLiteral("IsInternal"), false},
                                                              {QStringLiteral("Brightness"), brilho},
                                                              {QStringLiteral("MaxBrightness"), maximo}};
    }
    QStringList sets;
};

bool espera(SwitchSource &fonte, const std::function<bool(const SwitchState &)> &pronta)
{
    return QTest::qWaitFor([&] { return pronta(fonte.state()); }, 3000);
}
bool espera(BrightnessSource &fonte, const std::function<bool(const BrightnessState &)> &pronta)
{
    return QTest::qWaitFor([&] { return pronta(fonte.state()); }, 3000);
}
} // namespace

class TesteControlesDoPlasma : public QObject {
    Q_OBJECT
private slots:
    // Ligada: ativada e não suspensa. Desligar suspende; ligar desfaz a suspensão da ilha.
    void aLuzNoturnaSuspendeEVolta()
    {
        FakeNightLight kwin;
        KWinNightLight fonte(QDBusConnection::sessionBus());
        QVERIFY(espera(fonte, [](const SwitchState &s) { return s.available && s.on; }));
        QVERIFY(fonte.state().configured);
        fonte.setOn(false);
        QVERIFY(espera(fonte, [](const SwitchState &s) { return !s.on; }));
        fonte.setOn(true);
        QVERIFY(espera(fonte, [](const SwitchState &s) { return s.on; }));
        QCOMPARE(kwin.uninhibited, QList<uint>{7});
        QCOMPARE(kwin.unhandled, QStringList());
    }

    // Desativada nas Configurações do sistema: a ilha não a liga (o KWin só deixa suspender).
    void desativadaNasConfiguracoesNaoLiga()
    {
        FakeNightLight kwin(false);
        KWinNightLight fonte(QDBusConnection::sessionBus());
        QVERIFY(espera(fonte, [](const SwitchState &s) { return s.available; }));
        QVERIFY(!fonte.state().configured);
        fonte.setOn(true);
        fonte.setOn(false);
        QTest::qWait(100);
        QVERIFY(!kwin.calls.join(QLatin1Char('\n')).contains(QStringLiteral("inhibit")));
    }

    // Sem o KWin ao iniciar: indisponível; quando ele chega, a fonte pergunta de novo.
    void semOKWinFicaIndisponivelAteEleChegar()
    {
        KWinNightLight fonte(QDBusConnection::sessionBus());
        QTest::qWait(100);
        QVERIFY(!fonte.state().available);
        FakeNightLight kwin;
        QVERIFY(espera(fonte, [](const SwitchState &s) { return s.available && s.on; }));
    }

    void naoIncomodarLigaEDesligaPelaIlha()
    {
        FakeNotificacoes notificacoes;
        PlasmaDoNotDisturb fonte(QDBusConnection::sessionBus());
        QVERIFY(espera(fonte, [](const SwitchState &s) { return s.available && !s.on; }));
        fonte.setOn(true);
        QVERIFY(espera(fonte, [](const SwitchState &s) { return s.on; }));
        QCOMPARE(notificacoes.inhibits, QStringList{QStringLiteral("ilha")});
        fonte.setOn(false);
        QVERIFY(espera(fonte, [](const SwitchState &s) { return !s.on; }));
        QCOMPARE(notificacoes.unhandled, QStringList());
    }

    // Ligado pelo Plasma (a ilha não tem a suspensão): desliga pelo atalho do plasmashell.
    void naoIncomodarDoPlasmaDesligaPeloAtalho()
    {
        FakeNotificacoes notificacoes;
        notificacoes.objects[kNot][kNotI][QStringLiteral("Inhibited")] = true;
        FakeAtalhosGlobais atalhos(notificacoes);
        PlasmaDoNotDisturb fonte(QDBusConnection::sessionBus());
        QVERIFY(espera(fonte, [](const SwitchState &s) { return s.on; }));
        fonte.setOn(false);
        QVERIFY(espera(fonte, [](const SwitchState &s) { return !s.on; }));
        QCOMPARE(atalhos.invoked, QStringList{QStringLiteral("/component/plasmashell toggle do not disturb")});
    }

    void semServidorDeNotificacoesFicaIndisponivel()
    {
        PlasmaDoNotDisturb fonte(QDBusConnection::sessionBus());
        QTest::qWait(150);
        QVERIFY(!fonte.state().available);
    }

    void oBrilhoTemCadaTela()
    {
        FakePowerDevil powerdevil;
        PowerDevilBrightness fonte(QDBusConnection::sessionBus());
        QVERIFY2((espera(fonte, [](const BrightnessState &s) { return s.displays.size() == 2; })),
                 qPrintable(powerdevil.unhandled.join(QLatin1Char('\n'))));
        const BrightnessState estado = fonte.state();
        QVERIFY(estado.available);
        QCOMPARE(estado.displays.at(0), (BrightnessDisplay{QStringLiteral("display0"), QStringLiteral("Tela do notebook"), 9000, 10000}));
        QCOMPARE(estado.displays.at(1).label, QStringLiteral("Monitor"));
    }

    void mudarOBrilhoPedeAoPowerDevil()
    {
        FakePowerDevil powerdevil;
        PowerDevilBrightness fonte(QDBusConnection::sessionBus());
        QVERIFY((espera(fonte, [](const BrightnessState &s) { return s.displays.size() == 2; })));
        fonte.setBrightness(QStringLiteral("display1"), 55);
        QVERIFY((espera(fonte, [](const BrightnessState &s) {
            return s.displays.size() == 2 && s.displays.at(1).brightness == 55;
        })));
        QCOMPARE(powerdevil.sets, QStringList{QStringLiteral("display1 55")});
    }

    // Uma tela que sai, ou o PowerDevil que some: a fonte acompanha.
    void telasQueSaemESemPowerDevil()
    {
        auto powerdevil = std::make_unique<FakePowerDevil>();
        PowerDevilBrightness fonte(QDBusConnection::sessionBus());
        QVERIFY((espera(fonte, [](const BrightnessState &s) { return s.displays.size() == 2; })));
        powerdevil->objects[kBrilho][kBrilhoI][QStringLiteral("DisplaysDBusNames")] = QStringList{QStringLiteral("display0")};
        powerdevil->emitSignal(kBrilho, kBrilhoI, QStringLiteral("DisplayRemoved"), {QStringLiteral("display1")});
        QVERIFY((espera(fonte, [](const BrightnessState &s) { return s.displays.size() == 1; })));
        powerdevil.reset();
        QVERIFY((espera(fonte, [](const BrightnessState &s) { return !s.available; })));
    }
};

ILHA_DBUS_TEST_MAIN(TesteControlesDoPlasma)
#include "teste_controles_do_plasma.moc"
