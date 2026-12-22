// O botão de energia de ponta a ponta (mod: PowerPanel, OnlyPowerAction e RunPowerAction, 49089-49686,
// e o clique, 118091 e 118490): a ilha com as opções, a ligação ao sistema (power_binding.h) e os
// serviços simulados no barramento privado (login1, ScreenSaver e org.kde.Shutdown). Confere o que o
// simulado recebeu: nada sem a confirmação quando ela vale, o pedido certo depois dela, e nada do que o
// sistema não faz. Nenhum serviço de verdade é chamado: nada é suspenso, reiniciado, desligado,
// bloqueado nem encerrado.
#include "apoio/teste_do_sistema.h"
#include "aplicativo/options_binding.h"
#include "aplicativo/power_binding.h"
#include "apoio/padroes_do_mod.h"
#include "catalogo/options_catalog.h"
#include "fake_energia.h"
#include "modelo/island_model.h"

#include <QTemporaryDir>

namespace {
bool espera(const std::function<bool()> &pronta)
{
    return QTest::qWaitFor(pronta, 3000);
}
} // namespace

class TesteBotaoDeEnergia : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    struct Ilha {
        FakeLogin1 login;
        FakeScreenSaver bloqueio;
        FakeShutdown sair;
        SettingsStore opcoes;
        IslandModel modelo;
        SessionPower fonte{QDBusConnection::systemBus(), QDBusConnection::sessionBus()};
        PowerModel *energia = modelo.power();
        explicit Ilha(const QString &arquivo)
            : opcoes(arquivo, padroesDoMod())
        {
            bindOptions(opcoes, modelo);
            bindPower(fonte, modelo);
            opcoes.setValue(QStringLiteral("islandPower"), 1);
            energia->setRunDelay(20);
        }
        // Só uma ação ligada.
        void soUma(const QString &chave)
        {
            for (const char *outra : {"islandPowerSleep", "islandPowerHibernate", "islandPowerRestart", "islandPowerShutDown",
                                      "islandPowerLock", "islandPowerSignOut"})
                opcoes.setValue(QString::fromLatin1(outra), QLatin1String(outra) == chave ? 1 : 0);
        }
        bool nada() const { return login.pedidos.isEmpty() && bloqueio.pedidos.isEmpty() && sair.pedidos.isEmpty(); }
    };
    QString arquivoNovo()
    {
        static int n = 0;
        return m_pasta.filePath(QStringLiteral("ilharc%1").arg(++n));
    }

private slots:
    // Reiniciar, desligar e sair perguntam antes (mod: PowerAsks, 49131): nada chega ao sistema até o
    // botão da pergunta; "Cancelar" não pede nada; depois da confirmação (e do menu fechado) vai o pedido.
    void naoPedeNadaSemAConfirmacao()
    {
        Ilha ilha(arquivoNovo());
        QVERIFY(espera([&] { return ilha.login.calls.count() >= 4; }));
        ilha.modelo.clickItem(QStringLiteral("power"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("power"));
        for (const auto acao : {PowerModel::Restart, PowerModel::ShutDown, PowerModel::SignOut}) {
            ilha.energia->activate(acao);
            QCOMPARE(ilha.energia->confirm(), int(acao));
            ilha.energia->cancel();
            QCOMPARE(ilha.energia->confirm(), -1);
        }
        QTest::qWait(150);
        QVERIFY(ilha.nada());
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("power"));

        ilha.energia->activate(PowerModel::Restart);
        ilha.energia->confirmed();
        // O menu fecha primeiro; o pedido vai depois.
        QCOMPARE(ilha.modelo.openPanel(), QString());
        // Pela sessão do Plasma (mod: Run, 49481), os apps podendo segurar; nunca o Reboot do login1.
        QVERIFY(espera([&] { return !ilha.sair.pedidos.isEmpty(); }));
        QCOMPARE(ilha.sair.pedidos, QStringList{QStringLiteral("logoutAndReboot")});
        QVERIFY(ilha.bloqueio.pedidos.isEmpty());

        ilha.modelo.clickItem(QStringLiteral("power"), 10);
        ilha.energia->activate(PowerModel::ShutDown);
        ilha.energia->confirmed();
        QVERIFY(espera([&] { return ilha.sair.pedidos.size() == 2; }));
        QCOMPARE(ilha.sair.pedidos.last(), QStringLiteral("logoutAndShutdown"));

        ilha.modelo.clickItem(QStringLiteral("power"), 10);
        ilha.energia->activate(PowerModel::SignOut);
        ilha.energia->confirmed();
        QVERIFY(espera([&] { return ilha.sair.pedidos.size() == 3; }));
        QCOMPARE(ilha.sair.pedidos, (QStringList{QStringLiteral("logoutAndReboot"), QStringLiteral("logoutAndShutdown"), QStringLiteral("logout")}));
        // Reiniciar e desligar nunca chegam ao Reboot/PowerOff do login1.
        QVERIFY(ilha.login.pedidos.isEmpty());
        QVERIFY2(ilha.login.unhandled.isEmpty() && ilha.sair.unhandled.isEmpty(), "chamada que o simulado não conhece");
    }

    // Suspender, hibernar e bloquear não perguntam: a linha pede na hora (depois de fechar o menu).
    void asQueNaoPerguntamPedemNaHora()
    {
        Ilha ilha(arquivoNovo());
        QVERIFY(espera([&] { return ilha.login.calls.count() >= 4; }));
        int pedidos = 0;
        for (const auto acao : {PowerModel::Sleep, PowerModel::Hibernate, PowerModel::Lock}) {
            ilha.modelo.clickItem(QStringLiteral("power"), 10);
            ilha.energia->activate(acao);
            QCOMPARE(ilha.energia->confirm(), -1);
            QCOMPARE(ilha.modelo.openPanel(), QString());
            // Um pedido de cada vez, como o menu: o seguinte só depois de o sistema receber o anterior.
            ++pedidos;
            QVERIFY(espera([&] { return ilha.login.pedidos.size() + ilha.bloqueio.pedidos.size() == pedidos; }));
        }
        QVERIFY(espera([&] { return ilha.login.pedidos.size() == 2 && ilha.bloqueio.pedidos.size() == 1; }));
        QCOMPARE(ilha.login.pedidos, (QStringList{QStringLiteral("Suspend(interactive=true)"), QStringLiteral("Hibernate(interactive=true)")}));
        QCOMPARE(ilha.bloqueio.pedidos, QStringList{QStringLiteral("Lock")});
    }

    // Com a pergunta desligada (islandPowerConfirm, mod 49132), reiniciar roda no primeiro clique.
    void semAPerguntaRodaNoPrimeiroClique()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcoes.setValue(QStringLiteral("islandPowerConfirm"), 0);
        QVERIFY(espera([&] { return ilha.login.calls.count() >= 4; }));
        ilha.modelo.clickItem(QStringLiteral("power"), 10);
        ilha.energia->activate(PowerModel::Restart);
        QCOMPARE(ilha.energia->confirm(), -1);
        QVERIFY(espera([&] { return !ilha.sair.pedidos.isEmpty(); }));
        QCOMPARE(ilha.sair.pedidos, QStringList{QStringLiteral("logoutAndReboot")});
        QVERIFY(ilha.login.pedidos.isEmpty());
    }

    // Com só uma ação ligada, o clique no botão a executa, sem o menu (mod 118490); se ela pergunta, o
    // menu abre para perguntar (118091) e nada vai sem a confirmação.
    void comUmaSoOCliqueRodaSemMenu()
    {
        Ilha ilha(arquivoNovo());
        QVERIFY(espera([&] { return ilha.login.calls.count() >= 4; }));
        ilha.soUma(QStringLiteral("islandPowerLock"));
        ilha.modelo.clickItem(QStringLiteral("power"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QVERIFY(espera([&] { return ilha.bloqueio.pedidos.size() == 1; }));

        ilha.soUma(QStringLiteral("islandPowerShutDown"));
        ilha.modelo.clickItem(QStringLiteral("power"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("power"));
        QTest::qWait(150);
        QVERIFY(ilha.sair.pedidos.isEmpty());
        // Sem a pergunta, a única ação roda no clique, sem o menu.
        ilha.modelo.closePanel();
        ilha.opcoes.setValue(QStringLiteral("islandPowerConfirm"), 0);
        ilha.modelo.clickItem(QStringLiteral("power"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QVERIFY(espera([&] { return !ilha.sair.pedidos.isEmpty(); }));
        QCOMPARE(ilha.sair.pedidos, QStringList{QStringLiteral("logoutAndShutdown")});
        QVERIFY(ilha.login.pedidos.isEmpty());
    }

    // O que o sistema não faz fica esmaecido e não é pedido: sem Hibernar no login1 a linha não vale, e o
    // clique nela não chega ao simulado.
    void oQueOSistemaNaoFazFicaEsmaecido()
    {
        Ilha ilha(arquivoNovo());
        ilha.login.pode[QStringLiteral("CanHibernate")] = QStringLiteral("na");
        ilha.fonte.refresh();
        QVERIFY(espera([&] { return !ilha.energia->usable(PowerModel::Hibernate); }));
        bool vista = false;
        for (const QVariant &linha : ilha.energia->rows())
            if (linha.toMap().value(QStringLiteral("action")).toInt() == PowerModel::Hibernate) {
                vista = true;
                QVERIFY(!linha.toMap().value(QStringLiteral("allowed")).toBool());
            }
        QVERIFY(vista); // a linha continua, só esmaecida
        ilha.modelo.clickItem(QStringLiteral("power"), 10);
        ilha.energia->activate(PowerModel::Hibernate);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("power")); // nada aconteceu
        QTest::qWait(150);
        QVERIFY(ilha.nada());
    }

    // Decisão 0002: o que o sistema não faz esmaece a opção da ação, com o motivo; sem nenhuma ação, o botão
    // também; e as opções voltam quando o sistema volta.
    void oQueOSistemaNaoFazEsmaeceAsOpcoes()
    {
        Ilha ilha(arquivoNovo());
        OptionsCatalog catalogo(&ilha.opcoes);
        bindPowerOptions(ilha.fonte, catalogo);
        auto esmaecida = [&](const char *id) { return catalogo.state(QString::fromLatin1(id)).value(QStringLiteral("dimmed")).toBool(); };
        QVERIFY(espera([&] { return ilha.login.calls.count() >= 4; }));
        QVERIFY(!esmaecida("pref:PowerHibernate") && !esmaecida("pref:Power"));
        ilha.login.pode[QStringLiteral("CanHibernate")] = QStringLiteral("na");
        ilha.fonte.refresh();
        QVERIFY(espera([&] { return esmaecida("pref:PowerHibernate"); }));
        QVERIFY(catalogo.state(QStringLiteral("pref:PowerHibernate")).value(QStringLiteral("reason")).toString().contains(QStringLiteral("hibernar")));
        QVERIFY(!esmaecida("pref:PowerSleep") && !esmaecida("pref:PowerLock") && !esmaecida("pref:Power"));
        ilha.login.pode[QStringLiteral("CanHibernate")] = QStringLiteral("yes");
        ilha.fonte.refresh();
        QVERIFY(espera([&] { return !esmaecida("pref:PowerHibernate"); }));
    }

    // Sem o login1 e sem o Plasma, todas esmaecem, a mãe com elas.
    void semNadaTodasEsmaecem()
    {
        QTemporaryDir pasta;
        SettingsStore opcoes(pasta.filePath(QStringLiteral("ilharc")), padroesDoMod());
        SessionPower fonte(QDBusConnection::systemBus(), QDBusConnection::sessionBus());
        OptionsCatalog catalogo(&opcoes);
        bindPowerOptions(fonte, catalogo);
        for (const char *id : {"pref:Power", "pref:PowerSleep", "pref:PowerHibernate", "pref:PowerRestart", "pref:PowerShutDown",
                               "pref:PowerLock", "pref:PowerSignOut"})
            QVERIFY2(espera([&] { return catalogo.state(QString::fromLatin1(id)).value(QStringLiteral("dimmed")).toBool(); }), id);
    }

    // Sem o sistema (nenhum serviço), o item nem aparece e nada é pedido.
    void semOSistemaOItemSai()
    {
        QTemporaryDir pasta;
        SettingsStore opcoes(pasta.filePath(QStringLiteral("ilharc")), padroesDoMod());
        IslandModel modelo;
        SessionPower fonte(QDBusConnection::systemBus(), QDBusConnection::sessionBus());
        bindOptions(opcoes, modelo);
        bindPower(fonte, modelo);
        opcoes.setValue(QStringLiteral("islandPower"), 1);
        QVERIFY(espera([&] { return !modelo.items().contains(QStringLiteral("power")); }));
        modelo.clickItem(QStringLiteral("power"), 10);
        QCOMPARE(modelo.openPanel(), QString());
    }
};

ILHA_SYSTEM_DBUS_TEST_MAIN(TesteBotaoDeEnergia)
#include "teste_botao_de_energia_ponta_a_ponta.moc"
