// A ilha como serviço de notificações (decisão 0007), em barramento privado, contra um
// "plasmashell" simulado com as opções de nome do real e uma porta de reinício falsa: ela pede o
// nome sem permitir troca, reinicia o plasmashell uma vez para herdá-lo, o devolve reiniciando-o
// ao ser desligada, e responde mensagens. O plasmashell de verdade nunca é tocado.
#include "aplicativo/notifications_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "fake_notifications.h"
#include "fontes/island_notification_server.h"
#include "fontes/plasma_sources.h"
#include "fontes/plasmashell_restarter.h"

#include <QDBusConnectionInterface>
#include <QDBusReply>
#include <QProcess>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTimer>

namespace {

const QString kServico = QStringLiteral("org.freedesktop.Notifications");
const QString kCaminho = QStringLiteral("/org/freedesktop/Notifications");

QDBusConnection barramento() { return QDBusConnection::sessionBus(); }

QString dono()
{
    return barramento().interface()->serviceOwner(kServico).value();
}

// Um aplicativo qualquer, na sua própria conexão: manda notificações e ouve os sinais.
class Aplicativo : public QObject {
    Q_OBJECT
public:
    explicit Aplicativo(const QString &nome = QStringLiteral("aplicativo"))
        : m_bus(QDBusConnection::connectToBus(QDBusConnection::SessionBus, nome))
    {
        m_bus.connect(QString(), kCaminho, kServico, QStringLiteral("NotificationReplied"), this,
                      SLOT(respondida(uint, QString)));
        m_bus.connect(QString(), kCaminho, kServico, QStringLiteral("ActionInvoked"), this,
                      SLOT(acionada(uint, QString)));
        m_bus.connect(QString(), kCaminho, kServico, QStringLiteral("NotificationClosed"), this,
                      SLOT(fechada(uint, uint)));
    }
    ~Aplicativo() override { QDBusConnection::disconnectFromBus(m_bus.name()); }

    QDBusMessage chamar(const QString &metodo, const QVariantList &args = {})
    {
        QDBusMessage m = QDBusMessage::createMethodCall(kServico, kCaminho, kServico, metodo);
        m.setArguments(args);
        m.setAutoStartService(false);
        return m_bus.call(m, QDBus::BlockWithGui); // a ilha responde nesta mesma linha de execução
    }
    uint notificar(const QString &resumo, const QStringList &acoes = {}, const QVariantMap &dicas = {}, uint substitui = 0)
    {
        return chamar(QStringLiteral("Notify"), {QStringLiteral("Mensagens"), substitui, QString(), resumo,
                                                 QStringLiteral("Oi"), acoes, dicas, -1})
            .arguments()
            .value(0)
            .toUInt();
    }

    QStringList respostas, acoes, fechamentos; // "id texto", "id ação", "id motivo"

public slots:
    void respondida(uint id, const QString &texto) { respostas << QString::number(id) + QLatin1Char(' ') + texto; }
    void acionada(uint id, const QString &acao) { acoes << QString::number(id) + QLatin1Char(' ') + acao; }
    void fechada(uint id, uint motivo) { fechamentos << QString::number(id) + QLatin1Char(' ') + QString::number(motivo); }

private:
    QDBusConnection m_bus;
};

// A porta do reinício, sem tocar em nada: anota quem era o dono do nome em cada pedido e faz o
// que o teste mandar no barramento privado (por exemplo, o plasmashell cai e um novo sobe).
class ReinicioFalso : public PlasmashellRestarter {
public:
    int pedidos = 0;
    QStringList donos;          // o dono do nome no instante de cada pedido; vazio = livre
    bool resultado = true;      // o que o comando "disse"
    std::function<void()> acao; // o plasmashell morrendo e subindo de novo
    int devolucoes = 0;         // pedidos de devolução (bandeja e depois reinício)
    QString bandeja = QStringLiteral("posto"); // o que o script "disse"
    void giveBack() override
    {
        ++devolucoes;
        emit trayChecked(bandeja);
        restart();
    }
    void restart() override
    {
        ++pedidos;
        donos << dono();
        if (acao)
            acao();
        QTimer::singleShot(0, this, [this] { emit finished(resultado); });
    }
};

} // namespace

class TesteAIlhaCuida : public QObject {
    Q_OBJECT

    struct Recebidas {
        QList<Notification> novas;
        QList<uint> fechadas;
        explicit Recebidas(NotificationSource &fonte)
        {
            connect(&fonte, &NotificationSource::notified, &fonte, [this](const Notification &n) { novas << n; });
            connect(&fonte, &NotificationSource::closed, &fonte, [this](uint id) { fechadas << id; });
        }
    };

private slots:
    void cleanup()
    {
        // Cada teste começa com o nome livre.
        QTRY_VERIFY(dono().isEmpty());
    }

    void esperaNaFilaEnquantoOPlasmaEODono()
    {
        FakeNotifications plasma(FakeNotifications::Plasma);
        QVERIFY(plasma.registered);
        IslandNotificationServer ilha(barramento());
        ilha.setWanted(true);
        QTRY_VERIFY(ilha.heldByOther());
        QVERIFY(!ilha.available());
        QCOMPARE(dono(), plasma.uniqueName());
        QDBusReply<QStringList> fila = barramento().interface()->call(QStringLiteral("ListQueuedOwners"), kServico);
        QVERIFY(fila.value().contains(barramento().baseService()));
    }

    void assumeQuandoONomeEstaLivre()
    {
        IslandNotificationServer ilha(barramento());
        QSignalSpy mudou(&ilha, &NotificationSource::availableChanged);
        ilha.setWanted(true);
        QTRY_VERIFY(ilha.available());
        QVERIFY(!ilha.heldByOther());
        QCOMPARE(dono(), barramento().baseService());

        Aplicativo app;
        const QStringList capacidades = app.chamar(QStringLiteral("GetCapabilities")).arguments().value(0).toStringList();
        for (const char *c : {"body", "actions", "inline-reply", "sound", "inhibitions"})
            QVERIFY2(capacidades.contains(QLatin1String(c)), c);
        QCOMPARE(app.chamar(QStringLiteral("GetServerInformation")).arguments().value(0).toString(), QStringLiteral("Ilha"));
    }

    void desligarDevolveONome()
    {
        IslandNotificationServer ilha(barramento());
        ilha.setWanted(true);
        QTRY_VERIFY(ilha.available());
        ilha.setWanted(false);
        QTRY_VERIFY(!ilha.available());
        QTRY_VERIFY(dono().isEmpty());
        FakeNotifications plasma(FakeNotifications::Plasma);
        QVERIFY(plasma.registered);
    }

    void assumeQuandoOPlasmaCaiEORecusaOQueVolta()
    {
        auto plasma = std::make_unique<FakeNotifications>(FakeNotifications::Plasma);
        IslandNotificationServer ilha(barramento());
        ilha.setWanted(true);
        QTRY_VERIFY(ilha.heldByOther());
        plasma.reset(); // o plasmashell caiu: a ilha, na fila, fica com o serviço
        QTRY_VERIFY(ilha.available());
        QCOMPARE(dono(), barramento().baseService());

        // O plasmashell reiniciado pede o nome e é recusado: a ilha não permite a troca.
        FakeNotifications denovo(FakeNotifications::Plasma, QStringLiteral("plasmashell-de-novo"));
        QVERIFY(!denovo.registered);
        QCOMPARE(dono(), barramento().baseService());
        QVERIFY(ilha.available());
    }

    // Ligada com o plasmashell dono: um reinício pela porta, a ilha herda o nome enquanto ele
    // está morto e o novo é recusado.
    void ligadaComOPlasmaDonoReiniciaEFicaComONome()
    {
        auto plasma = std::make_unique<FakeNotifications>(FakeNotifications::Plasma);
        std::unique_ptr<FakeNotifications> novo;
        ReinicioFalso porta;
        porta.acao = [&] {
            plasma.reset();
            novo = std::make_unique<FakeNotifications>(FakeNotifications::Plasma, QStringLiteral("plasmashell-novo"));
        };
        IslandNotificationServer ilha(barramento());
        ilha.setRestarter(&porta);
        ilha.setWanted(true);
        QCOMPARE(porta.pedidos, 1); // sem espera: o pedido sai na própria ligada
        QTRY_VERIFY(ilha.available());
        QCOMPARE(dono(), barramento().baseService());
        QVERIFY(novo && !novo->registered);
        QTest::qWait(50);
        QVERIFY(!ilha.failedToTake());
        QCOMPARE(porta.pedidos, 1);

        // Nenhum outro reinício, por mais que a ilha se mexa: o mesmo desejo não repete.
        ilha.setWanted(true);
        QCOMPARE(porta.pedidos, 1);
    }

    void ligadaComONomeLivreNaoReinicia()
    {
        ReinicioFalso porta;
        IslandNotificationServer ilha(barramento());
        ilha.setRestarter(&porta);
        ilha.setWanted(true);
        QTRY_VERIFY(ilha.available());
        QTest::qWait(50);
        QCOMPARE(porta.pedidos, 0);
        FakeNotifications plasma(FakeNotifications::Plasma); // o plasmashell que chega depois é recusado
        QVERIFY(!plasma.registered);
    }

    // Desligada pela pessoa com a ilha dona: solta o nome e só então reinicia o plasmashell,
    // que o retoma. Sair ou cair não reinicia nada.
    void desligadaComAIlhaDonaSoltaEReinicia()
    {
        ReinicioFalso porta;
        std::unique_ptr<FakeNotifications> plasma;
        porta.acao = [&] { plasma = std::make_unique<FakeNotifications>(FakeNotifications::Plasma); };
        IslandNotificationServer ilha(barramento());
        ilha.setRestarter(&porta);
        ilha.setWanted(true);
        QTRY_VERIFY(ilha.available());
        QCOMPARE(porta.pedidos, 0);
        ilha.setWanted(false);
        QCOMPARE(porta.pedidos, 1);
        QCOMPARE(porta.donos, QStringList{QString()}); // o nome já estava livre quando o pedido saiu
        QVERIFY(plasma && plasma->registered);
        QTRY_VERIFY(!ilha.available());
        ilha.setWanted(false); // de novo, não faz nada
        QCOMPARE(porta.pedidos, 1);
        QCOMPARE(porta.devolucoes, 1); // a devolução passa pela bandeja antes do reinício
        QVERIFY(!ilha.trayMissing());
    }

    void semBandejaOuScriptFalhoSegueComOReinicioEAvisa_data()
    {
        QTest::addColumn<QString>("resultado");
        QTest::newRow("sem bandeja") << QStringLiteral("sem-bandeja");
        QTest::newRow("script falhou") << QStringLiteral("falhou");
    }

    void semBandejaOuScriptFalhoSegueComOReinicioEAvisa()
    {
        QFETCH(QString, resultado);
        ReinicioFalso porta;
        porta.bandeja = resultado;
        IslandNotificationServer ilha(barramento());
        ilha.setRestarter(&porta);
        ilha.setWanted(true);
        QTRY_VERIFY(ilha.available());
        ilha.setWanted(false);
        QCOMPARE(porta.pedidos, 1);
        QVERIFY(ilha.trayMissing());
        ilha.setWanted(true); // ligar de novo apaga o aviso
        QVERIFY(!ilha.trayMissing());
    }

    void jaNaBandejaNaoAvisa()
    {
        ReinicioFalso porta;
        porta.bandeja = QStringLiteral("ja");
        IslandNotificationServer ilha(barramento());
        ilha.setRestarter(&porta);
        ilha.setWanted(true);
        QTRY_VERIFY(ilha.available());
        ilha.setWanted(false);
        QCOMPARE(porta.pedidos, 1);
        QVERIFY(!ilha.trayMissing());
    }

    void desligarNaFilaNaoReinicia()
    {
        FakeNotifications plasma(FakeNotifications::Plasma);
        ReinicioFalso porta;
        IslandNotificationServer ilha(barramento());
        ilha.setRestarter(&porta); // a porta não faz nada: o nome continua do plasmashell
        ilha.setWanted(true);
        QCOMPARE(porta.pedidos, 1);
        ilha.setWanted(false);
        QCOMPARE(porta.pedidos, 1);
    }

    void sairNaoReiniciaOPlasmashell()
    {
        ReinicioFalso porta;
        {
            IslandNotificationServer ilha(barramento());
            ilha.setRestarter(&porta);
            ilha.setWanted(true);
            QTRY_VERIFY(ilha.available());
        }
        QTRY_VERIFY(dono().isEmpty());
        QCOMPARE(porta.pedidos, 0);
    }

    // O reinício não deu o nome (outro processo pegou): a ilha não insiste e a opção mostra o
    // motivo; ligar de novo é um novo desejo e um novo reinício.
    void semConseguirONomeFicaObservandoEMostraOMotivo()
    {
        FakeNotifications plasma(FakeNotifications::Plasma);
        ReinicioFalso porta; // "reinicia" sem derrubar o plasmashell
        QTemporaryDir pasta;
        SettingsStore opcoes(pasta.filePath(QStringLiteral("opcoes")), padroesDoMod());
        OptionsCatalog catalogo(&opcoes);
        IslandNotificationServer ilha(barramento());
        ilha.setRestarter(&porta);
        bindNotificationOwnership(opcoes, ilha, catalogo);
        auto estado = [&catalogo] { return catalogo.state(QStringLiteral("pref:OwnNotifications")); };
        QVERIFY(estado().value(QStringLiteral("note")).toString().isEmpty());
        QVERIFY(!estado().value(QStringLiteral("dimmed")).toBool());

        opcoes.setValue(QStringLiteral("islandOwnsNotifications"), 1);
        QCOMPARE(porta.pedidos, 1);
        QTRY_VERIFY(ilha.failedToTake());
        QTRY_VERIFY(!estado().value(QStringLiteral("note")).toString().isEmpty());
        QVERIFY(!estado().value(QStringLiteral("dimmed")).toBool()); // dá para desligar e ligar de novo
        QVERIFY(!ilha.available());
        QCOMPARE(dono(), plasma.uniqueName());
        QTest::qWait(100);
        QCOMPARE(porta.pedidos, 1); // não insiste

        opcoes.setValue(QStringLiteral("islandOwnsNotifications"), 0);
        QCOMPARE(porta.pedidos, 1); // não era a dona: nada a devolver
        QVERIFY(estado().value(QStringLiteral("note")).toString().isEmpty());
        opcoes.setValue(QStringLiteral("islandOwnsNotifications"), 1);
        QCOMPARE(porta.pedidos, 2);
    }

    void oComandoQueFalhaDeixaAIlhaObservando()
    {
        FakeNotifications plasma(FakeNotifications::Plasma);
        ReinicioFalso porta;
        porta.resultado = false;
        IslandNotificationServer ilha(barramento());
        ilha.setRestarter(&porta);
        ilha.setWanted(true);
        QTRY_VERIFY(ilha.failedToTake());
        QCOMPARE(porta.pedidos, 1);
    }

    // O dono não é o plasmashell (outro serviço de notificações): reiniciá-lo não adianta.
    void comOutroDonoNaoReinicia()
    {
        FakeNotifications outro(FakeNotifications::WithoutWatching, QStringLiteral("outro-servico"));
        QVERIFY(outro.registered);
        ReinicioFalso porta;
        IslandNotificationServer ilha(barramento());
        ilha.setRestarter(&porta);
        ilha.setWanted(true);
        QTRY_VERIFY(ilha.failedToTake());
        QCOMPARE(porta.pedidos, 0);
    }

    void oPlasmaRetomaDepoisDeAIlhaSair()
    {
        // A ilha em outra conexão, que sai soltando o nome.
        QDBusConnection propria = QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("ilha-que-sai"));
        {
            IslandNotificationServer ilha(propria);
            ilha.setWanted(true);
            QTRY_VERIFY(ilha.available());
        }
        QTRY_VERIFY(dono().isEmpty());
        FakeNotifications plasma(FakeNotifications::Plasma);
        QVERIFY(plasma.registered);
        QDBusConnection::disconnectFromBus(propria.name());
    }

    void oPlasmaRetomaDepoisDeAIlhaCair()
    {
        // A ilha em outro processo (este mesmo programa), morto com SIGKILL: não solta nada.
        QProcess ilha;
        ilha.start(QCoreApplication::applicationFilePath(), {QStringLiteral("--ilha-que-cai")});
        QByteArray saida;
        QTRY_VERIFY((saida += ilha.readAllStandardOutput()).contains("dona"));
        QVERIFY(!dono().isEmpty());
        QVERIFY(dono() != barramento().baseService());
        ilha.kill();
        QVERIFY(ilha.waitForFinished());
        QCOMPARE(ilha.exitStatus(), QProcess::CrashExit);
        QTRY_VERIFY(dono().isEmpty());
        FakeNotifications plasma(FakeNotifications::Plasma);
        QVERIFY(plasma.registered);
    }

    void recebeERespondeUmaMensagem()
    {
        IslandNotificationServer ilha(barramento());
        Recebidas recebidas(ilha);
        ilha.setWanted(true);
        QTRY_VERIFY(ilha.available());

        Aplicativo app;
        const uint id = app.notificar(QStringLiteral("Ana"),
                                      {QStringLiteral("default"), QStringLiteral("Abrir"),
                                       QStringLiteral("inline-reply"), QStringLiteral("Responder")},
                                      {{QStringLiteral("x-kde-reply-placeholder-text"), QStringLiteral("Responder a Ana")},
                                       {QStringLiteral("desktop-entry"), QStringLiteral("org.kde.mensagens")}});
        QVERIFY(id != 0);
        QTRY_COMPARE(recebidas.novas.size(), 1);
        const Notification n = recebidas.novas.first();
        QCOMPARE(n.id, id);
        QCOMPARE(n.summary, QStringLiteral("Ana"));
        QCOMPARE(n.desktopEntry, QStringLiteral("org.kde.mensagens"));
        QVERIFY(n.hasDefault);
        QVERIFY(n.canReply);
        QCOMPARE(n.replyPlaceholder, QStringLiteral("Responder a Ana"));

        ilha.reply(id, QStringLiteral("Tudo bem\ne você?"));
        QTRY_COMPARE(app.respostas, QStringList{QString::number(id) + QStringLiteral(" Tudo bem\ne você?")});
        ilha.invokeDefault(id);
        QTRY_COMPARE(app.acoes, QStringList{QString::number(id) + QStringLiteral(" default")});

        // A mesma, substituída, mantém o número; sem a ação de responder, não se responde.
        QCOMPARE(app.notificar(QStringLiteral("Ana (2)"), {}, {}, id), id);
        QTRY_COMPARE(recebidas.novas.size(), 2);
        QVERIFY(!recebidas.novas.last().canReply);
    }

    void fechamentosDosDoisLados()
    {
        IslandNotificationServer ilha(barramento());
        Recebidas recebidas(ilha);
        ilha.setWanted(true);
        QTRY_VERIFY(ilha.available());
        Aplicativo app;
        const uint primeira = app.notificar(QStringLiteral("Uma"));
        const uint segunda = app.notificar(QStringLiteral("Outra"));
        QVERIFY(primeira != segunda);

        // O aplicativo retira a dele: some da ilha (motivo 3).
        app.chamar(QStringLiteral("CloseNotification"), {primeira});
        QTRY_COMPARE(recebidas.fechadas, QList<uint>{primeira});
        QTRY_VERIFY(app.fechamentos.contains(QString::number(primeira) + QStringLiteral(" 3")));
        // A pessoa limpa a outra na ilha (motivo 2).
        ilha.dismiss(segunda);
        QTRY_VERIFY(app.fechamentos.contains(QString::number(segunda) + QStringLiteral(" 2")));
        // Uma já fechada não fecha de novo.
        ilha.dismiss(segunda);
        QTest::qWait(100);
        QCOMPARE(app.fechamentos.size(), 2);
    }

    void osSonsQueONotificacaoPede()
    {
        IslandNotificationServer ilha(barramento());
        Recebidas recebidas(ilha);
        ilha.setWanted(true);
        QTRY_VERIFY(ilha.available());
        Aplicativo app;
        app.notificar(QStringLiteral("sem dica"));
        app.notificar(QStringLiteral("nome"), {}, {{QStringLiteral("sound-name"), QStringLiteral("message-new-email")}});
        app.notificar(QStringLiteral("arquivo"), {}, {{QStringLiteral("sound-file"), QStringLiteral("/tmp/som.oga")}});
        app.notificar(QStringLiteral("quieta"), {}, {{QStringLiteral("sound-name"), QStringLiteral("bell")},
                                                       {QStringLiteral("suppress-sound"), true}});
        // Um aplicativo do KDE toca o próprio som (KNotification).
        app.notificar(QStringLiteral("kde"), {}, {{QStringLiteral("x-kde-eventId"), QStringLiteral("newMessage")}});
        QTRY_COMPARE(recebidas.novas.size(), 5);
        QStringList sons;
        for (const Notification &n : recebidas.novas)
            sons << n.sound;
        QCOMPARE(sons, (QStringList{QString(), QStringLiteral("message-new-email"), QStringLiteral("/tmp/som.oga"),
                                    QStringLiteral("silent"), QStringLiteral("silent")}));
    }

    // Ligada, a ilha pede o serviço; desligada, não pede nada. A opção nunca fica esmaecida só
    // porque o Plasma é o dono.
    void aOpcaoLigaEDesligaOServico()
    {
        QTemporaryDir pasta;
        SettingsStore opcoes(pasta.filePath(QStringLiteral("opcoes")), padroesDoMod());
        OptionsCatalog catalogo(&opcoes);
        IslandNotificationServer ilha(barramento());
        bindNotificationOwnership(opcoes, ilha, catalogo);
        auto estado = [&catalogo] { return catalogo.state(QStringLiteral("pref:OwnNotifications")); };
        QVERIFY(!estado().value(QStringLiteral("dimmed")).toBool());
        QVERIFY(dono().isEmpty()); // desligada, a ilha não pede nada
        opcoes.setValue(QStringLiteral("islandOwnsNotifications"), 1);
        QTRY_VERIFY(ilha.available());
        QVERIFY(!estado().value(QStringLiteral("dimmed")).toBool());
        opcoes.setValue(QStringLiteral("islandOwnsNotifications"), 0);
        QTRY_VERIFY(dono().isEmpty());
    }

    void naoIncomodarDaIlha()
    {
        // Com a ilha dona, o "Não incomodar" do Plasma (a mesma interface) fala com ela.
        IslandNotificationServer ilha(barramento());
        ilha.setWanted(true);
        QTRY_VERIFY(ilha.available());
        PlasmaDoNotDisturb naoIncomodar(barramento());
        QTRY_VERIFY(naoIncomodar.state().available);
        QVERIFY(!naoIncomodar.state().on);
        naoIncomodar.setOn(true);
        QTRY_VERIFY(naoIncomodar.state().on);
        naoIncomodar.setOn(false);
        QTRY_VERIFY(!naoIncomodar.state().on);

        // O pedido de um aplicativo que saiu sem desfazê-lo não deixa a ilha quieta.
        {
            Aplicativo apresentacao(QStringLiteral("apresentacao"));
            QVERIFY(apresentacao.chamar(QStringLiteral("Inhibit"), {QStringLiteral("org.kde.apresentacao"),
                                                                    QStringLiteral("Apresentando"), QVariantMap()})
                        .arguments()
                        .value(0)
                        .toUInt());
            QTRY_VERIFY(naoIncomodar.state().on);
        }
        QTRY_VERIFY(!naoIncomodar.state().on);
    }
};

// Antes de pedir o nome do serviço de notificações: o barramento tem de ser o privado dos
// testes. O da sessão tem o plasmashell, serviços ativáveis e um dono do nome.
int main(int argc, char **argv)
{
    if (!qEnvironmentVariableIsSet("ILHA_BARRAMENTO_PRIVADO")) {
        std::fputs("Este teste só roda em um barramento D-Bus privado. Use o comando único de testes do README.\n", stderr);
        return 1;
    }
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    QDBusConnectionInterface *bus = barramento().interface();
    const QStringList ativaveis = bus ? bus->activatableServiceNames().value() : QStringList{QStringLiteral("?")};
    if (!bus || ativaveis != QStringList{QStringLiteral("org.freedesktop.DBus")}
        || bus->isServiceRegistered(QStringLiteral("org.kde.plasmashell")).value()
        || bus->isServiceRegistered(kServico).value()) {
        std::fputs("O barramento não é o privado dos testes; o teste não pede o nome.\n", stderr);
        return 1;
    }
    // A ilha que o teste de falha mata: fica dona e avisa.
    if (argc > 1 && qstrcmp(argv[1], "--ilha-que-cai") == 0) {
        IslandNotificationServer ilha(barramento());
        QObject::connect(&ilha, &NotificationSource::availableChanged, &ilha, [&ilha] {
            if (ilha.available()) {
                std::fputs("dona\n", stdout);
                std::fflush(stdout);
            }
        });
        ilha.setWanted(true);
        return app.exec();
    }
    TesteAIlhaCuida test;
    return QTest::qExec(&test, argc, argv);
}

#include "teste_a_ilha_cuida.moc"
