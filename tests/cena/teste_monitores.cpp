// As ilhas de cada arranjo de telas (aba Monitores): em qual tela fica a principal, quais telas
// ganham uma ilha, quais mostram as notificações e com qual perfil. Telas simuladas, em um
// armazenamento em pasta temporária; nada lê nem muda as telas reais.
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "aplicativo/screen_settings.h"
#include "armazenamento/monitors.h"
#include "armazenamento/profiles.h"
#include "armazenamento/settings_store.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <memory>

namespace {
const ScreenSpot kEsquerda{QStringLiteral("DP-1"), QRect(0, 0, 1920, 1080)};
const ScreenSpot kDireita{QStringLiteral("HDMI-A-1"), QRect(1920, 0, 1280, 1024)};
const ScreenSpot kEmCima{QStringLiteral("DP-2"), QRect(0, -1080, 1920, 1080)};

QString telasDe(const QList<IslandSpot> &ilhas)
{
    QStringList partes;
    for (const IslandSpot &ilha : ilhas)
        partes << (ilha.main ? QStringLiteral("*") : QString()) + ilha.screen;
    return partes.join(QLatin1Char(' '));
}
}

class TesteMonitores : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    std::unique_ptr<SettingsStore> m_opcoes;
    std::unique_ptr<Monitors> m_monitores;
    bool m_ocupada = false;

    void muda(const char *chave, const QVariant &v) { m_opcoes->setValue(QLatin1String(chave), v); }
    QVariant valor(const char *chave) const { return m_opcoes->value(QLatin1String(chave)); }
    QString ilhas() const { return telasDe(m_monitores->islands()); }

private slots:
    void init()
    {
        static int n = 0;
        m_monitores.reset();
        m_opcoes = std::make_unique<SettingsStore>(m_pasta.filePath(QStringLiteral("ilharc%1").arg(++n)),
                                                   padroesDoMod());
        m_monitores = std::make_unique<Monitors>(m_opcoes.get());
        m_ocupada = false;
        m_monitores->setBusy([this] { return m_ocupada; });
        m_monitores->setScreens({kEsquerda, kDireita}, kDireita.name);
    }

    void semTelaNaoHaIlha()
    {
        m_monitores->setScreens({}, QString());
        QCOMPARE(ilhas(), QString());
    }

    void comUmaTelaAIlhaFicaNela()
    {
        m_monitores->setScreens({kEsquerda}, kEsquerda.name);
        QCOMPARE(ilhas(), QStringLiteral("*DP-1"));
    }

    void porPadraoAIlhaFicaNaTelaPrincipal()
    {
        QCOMPARE(ilhas(), QStringLiteral("*HDMI-A-1"));
    }

    void aTelaEscolhidaNoMapaRecebeAIlha()
    {
        m_monitores->choose(kEsquerda.name);
        QCOMPARE(valor("islandMonitor"), QVariant(QStringLiteral("DP-1")));
        QCOMPARE(ilhas(), QStringLiteral("*DP-1"));
    }

    void semATelaEscolhidaAIlhaVoltaParaAPrincipal()
    {
        m_monitores->choose(kEsquerda.name);
        m_monitores->setScreens({kDireita, kEmCima}, kDireita.name);
        QCOMPARE(ilhas(), QStringLiteral("*HDMI-A-1"));
        // A escolha fica guardada: a tela volta, a ilha volta para ela.
        m_monitores->setScreens({kEsquerda, kDireita, kEmCima}, kDireita.name);
        QCOMPARE(ilhas(), QStringLiteral("*DP-1"));
    }

    void emTodosOsMonitoresCadaTelaTemASuaIlha()
    {
        m_monitores->setMode(Monitors::Every);
        QCOMPARE(valor("islandAllMonitors"), QVariant(1));
        QCOMPARE(valor("islandFollowMouse"), QVariant(0));
        QCOMPARE(ilhas(), QStringLiteral("DP-1 *HDMI-A-1"));
        m_monitores->setScreens({kEsquerda, kDireita, kEmCima}, kDireita.name);
        QCOMPARE(ilhas(), QStringLiteral("DP-1 *HDMI-A-1 DP-2"));
    }

    void ligarOuDesligarUmaTelaCriaOuTiraASuaIlha()
    {
        m_monitores->setMode(Monitors::Every);
        QSignalSpy mudou(m_monitores.get(), &Monitors::islandsChanged);
        m_monitores->setScreens({kEsquerda, kDireita, kEmCima}, kDireita.name);
        QCOMPARE(mudou.size(), 1);
        QCOMPARE(ilhas(), QStringLiteral("DP-1 *HDMI-A-1 DP-2"));
        m_monitores->setScreens({kDireita, kEmCima}, kDireita.name);
        QCOMPARE(ilhas(), QStringLiteral("*HDMI-A-1 DP-2"));
        // A tela da principal saiu: a principal vai para outra na hora.
        m_monitores->setScreens({kEmCima}, kEmCima.name);
        QCOMPARE(ilhas(), QStringLiteral("*DP-2"));
    }

    void porPadraoSoAPrincipalMostraAsNotificacoes()
    {
        m_monitores->setMode(Monitors::Every);
        const QList<IslandSpot> lista = m_monitores->islands();
        QCOMPARE(lista.size(), 2);
        QVERIFY(!lista.at(0).notifies);
        QVERIFY(lista.at(1).notifies);
    }

    void oUsuarioEscolheQuaisIlhasMostramAsNotificacoes()
    {
        m_monitores->setMode(Monitors::Every);
        m_monitores->setNotifies(kEsquerda.name, true);
        m_monitores->setNotifies(QString(), false); // a principal
        QCOMPARE(valor("notifyMainIsland"), QVariant(0));
        QCOMPARE(valor("notifyScreens"), QVariant(QStringLiteral("DP-1\n")));
        const QList<IslandSpot> lista = m_monitores->islands();
        QVERIFY(lista.at(0).notifies);
        QVERIFY(!lista.at(1).notifies);
    }

    void cadaOutraTelaUsaIgualAPrincipalOuUmPerfilProprio()
    {
        m_monitores->setMode(Monitors::Every);
        m_monitores->setScreens({kEsquerda, kDireita, kEmCima}, kDireita.name);
        m_monitores->setProfileIds({3, 5});
        QCOMPARE(m_monitores->islands().at(0).profile, -1);
        m_monitores->setProfile(kEsquerda.name, 5);
        QCOMPARE(valor("monitorProfiles"), QVariant(QStringLiteral("5\tDP-1\n")));
        QCOMPARE(m_monitores->islands().at(0).profile, 5);
        QCOMPARE(m_monitores->islands().at(1).profile, -1); // a principal usa as configurações
        QCOMPARE(m_monitores->islands().at(2).profile, -1);
        m_monitores->setProfile(kEsquerda.name, -1);
        QCOMPARE(valor("monitorProfiles"), QVariant(QString()));
        QCOMPARE(m_monitores->islands().at(0).profile, -1);
    }

    void umPerfilApagadoVoltaAIgualAPrincipal()
    {
        m_monitores->setMode(Monitors::Every);
        m_monitores->setProfileIds({5});
        m_monitores->setProfile(kEsquerda.name, 5);
        QSignalSpy mudou(m_monitores.get(), &Monitors::islandsChanged);
        m_monitores->setProfileIds({});
        QCOMPARE(mudou.size(), 1);
        QCOMPARE(m_monitores->islands().at(0).profile, -1);
    }

    void asEscolhasDeTelaFicamForaDosPerfisEDoRedefinir()
    {
        for (const char *chave : {"monitorProfiles", "notifyScreens", "notifyMainIsland"}) {
            QVERIFY2(keptKeys().contains(QLatin1String(chave)), chave);
            QVERIFY2(!profileKeys().contains(QLatin1String(chave)), chave);
        }
        // Como no mod, a tela escolhida vai no perfil.
        QVERIFY(profileKeys().contains(QStringLiteral("islandMonitor")));
    }

    // A ilha de outra tela com perfil próprio: as configurações da principal com as do perfil
    // por cima. O que não é do perfil (eventos, agendas) vai para as da principal.
    void aIlhaComPerfilProprioUsaOPerfilPorCimaDaPrincipal()
    {
        Profiles perfis(m_opcoes.get(), profileKeys(), resetKeys());
        muda("islandBar", 2);
        const int barra = perfis.add();
        perfis.add(); // o em uso agora, que guarda as mudanças a seguir
        muda("islandBar", 0);
        muda("islandSize", 120);

        ScreenSettings tela(*m_opcoes, perfis, barra, profileKeys());
        SettingsStore &dela = tela.store();
        QCOMPARE(dela.value(QStringLiteral("islandBar")), QVariant(2));
        QCOMPARE(dela.value(QStringLiteral("islandSize")), QVariant(100)); // o do perfil
        // A principal muda; a do perfil não.
        muda("islandBar", 1);
        QCOMPARE(dela.value(QStringLiteral("islandBar")), QVariant(2));
        // "Salvar o atual nele": a outra tela passa a usar o perfil novo.
        perfis.update(barra);
        QCOMPARE(dela.value(QStringLiteral("islandBar")), QVariant(1));
        QCOMPARE(dela.value(QStringLiteral("islandSize")), QVariant(120));
        // Um evento criado na ilha da outra tela fica guardado com os da principal.
        dela.setValue(QStringLiteral("events"), QStringLiteral("x"));
        QCOMPARE(valor("events"), QVariant(QStringLiteral("x")));
        // Mudanças de configuração nela (um arraste) ficam no perfil dela, sem tocar a principal.
        dela.setValue(QStringLiteral("placeX"), 0);
        QCOMPARE(valor("placeX"), QVariant(500));
        QCOMPARE(perfis.values(barra).value(QStringLiteral("placeX")), QVariant(0));
        // Um perfil relido não a desfaz; e outra tela com o
        // mesmo perfil a vê.
        perfis.setValue(barra, QStringLiteral("islandSize"), 130);
        QCOMPARE(dela.value(QStringLiteral("placeX")), QVariant(0));
        QCOMPARE(dela.value(QStringLiteral("islandSize")), QVariant(130));
        ScreenSettings irma(*m_opcoes, perfis, barra, profileKeys());
        QCOMPARE(irma.store().value(QStringLiteral("placeX")), QVariant(0));
        irma.store().setValue(QStringLiteral("placeX"), 7);
        QCOMPARE(dela.value(QStringLiteral("placeX")), QVariant(7));
        QCOMPARE(valor("placeX"), QVariant(500));
        // Um perfil que sumiu não recebe nada.
        perfis.setValue(99, QStringLiteral("placeX"), 1);
        QVERIFY(perfis.values(99).isEmpty());
    }

    void seguindoOMouseAIlhaVaiParaATelaDeleDepoisDeUmInstante()
    {
        m_monitores->setMode(Monitors::FollowMouse);
        QCOMPARE(valor("islandFollowMouse"), QVariant(1));
        QCOMPARE(valor("islandAllMonitors"), QVariant(0));
        m_monitores->setMouseScreen(kDireita.name);
        QCOMPARE(ilhas(), QStringLiteral("*HDMI-A-1"));
        m_monitores->setMouseScreen(kEsquerda.name);
        // Passar o mouse por uma tela não leva a ilha (mod: 0,4 s).
        QCOMPARE(ilhas(), QStringLiteral("*HDMI-A-1"));
        QTRY_COMPARE_WITH_TIMEOUT(ilhas(), QStringLiteral("*DP-1"), 2000);
    }

    void oMouseQueVoltaLogoNaoLevaAIlha()
    {
        m_monitores->setMode(Monitors::FollowMouse);
        m_monitores->setMouseScreen(kDireita.name);
        m_monitores->setMouseScreen(kEsquerda.name);
        QTest::qWait(100);
        m_monitores->setMouseScreen(kDireita.name);
        QTest::qWait(700);
        QCOMPARE(ilhas(), QStringLiteral("*HDMI-A-1"));
    }

    void emUsoAIlhaEsperaParaMudarDeTela()
    {
        m_ocupada = true; // um painel aberto, um aviso à mostra, um arraste
        m_monitores->choose(kEsquerda.name);
        QTest::qWait(400);
        QCOMPARE(ilhas(), QStringLiteral("*HDMI-A-1"));
        m_ocupada = false;
        QTRY_COMPARE_WITH_TIMEOUT(ilhas(), QStringLiteral("*DP-1"), 2000);
    }

    void comEntalhesOuEmTodasSeguirOMouseNaoVale()
    {
        m_monitores->setMode(Monitors::FollowMouse);
        m_monitores->setNotches(true);
        QVERIFY(!m_monitores->followMissing().isEmpty());
        QCOMPARE(m_monitores->mode(), int(Monitors::One));
        m_monitores->setMouseScreen(kEsquerda.name);
        QTest::qWait(700);
        QCOMPARE(ilhas(), QStringLiteral("*HDMI-A-1"));
        // Com entalhes, o botão "Segue o mouse" não faz nada.
        m_monitores->setMode(Monitors::FollowMouse);
        QCOMPARE(valor("islandFollowMouse"), QVariant(1)); // nada mudou
        QCOMPARE(m_monitores->mode(), int(Monitors::One));
    }

    void semATelaDoMouseSeguirOMouseFicaIndisponivelComOMotivo()
    {
        QCOMPARE(m_monitores->followMissing(), QStringLiteral("O script do KWin da Ilha não respondeu"));
        m_monitores->setMouseScreen(kDireita.name);
        QCOMPARE(m_monitores->followMissing(), QString());
        m_monitores->setNotches(true);
        QCOMPARE(m_monitores->followMissing(),
                 QStringLiteral("Segue o mouse fica indisponível com entalhes na ilha principal."));
    }

    void oMapaMostraOArranjoRealComAsIlhasMarcadas()
    {
        m_monitores->setMode(Monitors::Every);
        m_monitores->setScreens({kEsquerda, kDireita, kEmCima}, kDireita.name);
        const QVariantList telas = m_monitores->screens();
        QCOMPARE(telas.size(), 3);
        const QVariantMap primeira = telas.at(0).toMap();
        QCOMPARE(primeira.value(QStringLiteral("name")).toString(), QStringLiteral("DP-1"));
        QCOMPARE(primeira.value(QStringLiteral("number")).toInt(), 1);
        QCOMPARE(primeira.value(QStringLiteral("geometry")).toRect(), QRect(0, 0, 1920, 1080));
        QCOMPARE(primeira.value(QStringLiteral("island")).toString(), QStringLiteral("Ilha"));
        QCOMPARE(telas.at(1).toMap().value(QStringLiteral("island")).toString(), QStringLiteral("Ilha principal"));
        // Fora de "todos", só a escolhida tem ilha.
        m_monitores->setMode(Monitors::One);
        QCOMPARE(m_monitores->screens().at(0).toMap().value(QStringLiteral("island")).toString(), QString());
    }

    void comTodasCadaOutraIlhaTemSeuCartao()
    {
        QVERIFY(m_monitores->cards().isEmpty());
        m_monitores->setMode(Monitors::Every);
        m_monitores->setNotifies(kEsquerda.name, true);
        const QVariantList cartoes = m_monitores->cards();
        QCOMPARE(cartoes.size(), 2);
        const QVariantMap principal = cartoes.at(0).toMap();
        QCOMPARE(principal.value(QStringLiteral("title")).toString(), QStringLiteral("Monitor 2 · ilha principal"));
        QCOMPARE(principal.value(QStringLiteral("name")).toString(), QString());
        QCOMPARE(principal.value(QStringLiteral("main")).toBool(), true);
        QCOMPARE(principal.value(QStringLiteral("notifies")).toBool(), true);
        const QVariantMap outra = cartoes.at(1).toMap();
        QCOMPARE(outra.value(QStringLiteral("title")).toString(), QStringLiteral("Monitor 1"));
        QCOMPARE(outra.value(QStringLiteral("name")).toString(), QStringLiteral("DP-1"));
        QCOMPARE(outra.value(QStringLiteral("notifies")).toBool(), true);
        QCOMPARE(outra.value(QStringLiteral("profile")).toInt(), -1);
    }
};

ILHA_TEST_MAIN(TesteMonitores)
#include "teste_monitores.moc"
