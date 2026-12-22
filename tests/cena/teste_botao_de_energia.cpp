// O botão de energia no modelo (mod: PowerAction, PowerAsks, OnlyPowerAction e PowerPanel, 49089-49686;
// o item, 101361 e 105694; o clique, 118091 e 118490; as opções, 41550 e 41923-41935): o item só
// aparece com a opção e alguma ação que valha; as linhas na ordem do mod, com o traço antes de bloquear
// e sair; reiniciar, desligar e sair perguntam antes (islandPowerConfirm); com só uma ação o clique a
// executa. O modelo só PEDE (runRequested): aqui não há sistema nenhum, nem simulado.
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "modelo/island_model.h"

#include <QSignalSpy>
#include <QTemporaryDir>

class TesteBotaoDeEnergia : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        PowerModel *energia = modelo.power();
        QSignalSpy pedidos{energia, &PowerModel::runRequested};
        explicit Ilha(const QString &arquivo)
            : opcoes(arquivo, padroesDoMod())
        {
            bindOptions(opcoes, modelo);
            opcoes.setValue(QStringLiteral("islandNetwork"), 0);
            opcoes.setValue(QStringLiteral("islandVolume"), 0);
            opcoes.setValue(QStringLiteral("islandPower"), 1);
            energia->setRunDelay(10);
        }
        bool noItem() const { return modelo.items().contains(QStringLiteral("power")); }
        void soAs(const QStringList &chaves)
        {
            for (const char *c : {"islandPowerSleep", "islandPowerHibernate", "islandPowerRestart", "islandPowerShutDown",
                                  "islandPowerLock", "islandPowerSignOut"})
                opcoes.setValue(QString::fromLatin1(c), chaves.contains(QString::fromLatin1(c)) ? 1 : 0);
        }
        QList<int> linhas() const
        {
            QList<int> acoes;
            for (const QVariant &l : energia->rows())
                acoes << l.toMap().value(QStringLiteral("action")).toInt();
            return acoes;
        }
    };
    QString arquivoNovo()
    {
        static int n = 0;
        return m_pasta.filePath(QStringLiteral("ilharc%1").arg(++n));
    }

private slots:
    // Mod 41553 e 101361: a opção (desligada de fábrica, 121114) e alguma ação ligada que valha.
    void oItemSoApareceComAOpcaoEAlgumaAcao()
    {
        Ilha ilha(arquivoNovo());
        QVERIFY(ilha.noItem());
        ilha.opcoes.setValue(QStringLiteral("islandPower"), 0);
        QVERIFY(!ilha.noItem());
        ilha.opcoes.setValue(QStringLiteral("islandPower"), 1);
        QVERIFY(ilha.noItem());
        // Nenhuma ação ligada: sem item (o mod: a lista de ações vazia, 101365).
        ilha.soAs({});
        QVERIFY(!ilha.noItem());
        ilha.soAs({QStringLiteral("islandPowerLock")});
        QVERIFY(ilha.noItem());
        // Só o que o sistema não faz: sem item.
        ilha.energia->setAllowed(PowerModel::Lock, false);
        QVERIFY(!ilha.noItem());
        ilha.energia->setAllowed(PowerModel::Lock, true);
        QVERIFY(ilha.noItem());
    }

    // Mod 49527-49536: a ordem das ações, e o traço antes de bloquear e sair só com linhas acima.
    void asLinhasSaoAsLigadasNaOrdemDoMod()
    {
        Ilha ilha(arquivoNovo());
        QCOMPARE(ilha.linhas(), (QList<int>{0, 1, 2, 3, 4, 5}));
        const QVariantList todas = ilha.energia->rows();
        QVERIFY(!todas.at(3).toMap().value(QStringLiteral("separator")).toBool());
        QVERIFY(todas.at(4).toMap().value(QStringLiteral("separator")).toBool()); // bloquear
        QVERIFY(!todas.at(5).toMap().value(QStringLiteral("separator")).toBool());
        QCOMPARE(todas.at(0).toMap().value(QStringLiteral("name")).toString(), QStringLiteral("Suspender"));
        QCOMPARE(todas.at(5).toMap().value(QStringLiteral("name")).toString(), QStringLiteral("Sair"));
        // Só as da sessão: sem linhas acima, sem traço.
        ilha.soAs({QStringLiteral("islandPowerLock"), QStringLiteral("islandPowerSignOut")});
        QCOMPARE(ilha.linhas(), (QList<int>{4, 5}));
        QVERIFY(!ilha.energia->rows().at(0).toMap().value(QStringLiteral("separator")).toBool());
        ilha.soAs({QStringLiteral("islandPowerRestart"), QStringLiteral("islandPowerSignOut")});
        QCOMPARE(ilha.linhas(), (QList<int>{2, 5}));
        QVERIFY(ilha.energia->rows().at(1).toMap().value(QStringLiteral("separator")).toBool());
    }

    // O que o sistema não faz continua na lista, esmaecido (allowed falso), e a linha não vale.
    void oQueOSistemaNaoFazFicaEsmaecido()
    {
        Ilha ilha(arquivoNovo());
        ilha.energia->setAllowed(PowerModel::Hibernate, false);
        QCOMPARE(ilha.linhas().size(), 6);
        QVERIFY(!ilha.energia->rows().at(1).toMap().value(QStringLiteral("allowed")).toBool());
        QVERIFY(ilha.energia->rows().at(0).toMap().value(QStringLiteral("allowed")).toBool());
        ilha.modelo.clickItem(QStringLiteral("power"), 10);
        ilha.energia->activate(PowerModel::Hibernate);
        QTest::qWait(60);
        QVERIFY(ilha.pedidos.isEmpty());
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("power"));
    }

    // Mod 49131: só reiniciar, desligar e sair perguntam, e só com islandPowerConfirm.
    void soTresPerguntam()
    {
        Ilha ilha(arquivoNovo());
        for (int a = 0; a < PowerModel::Count; ++a)
            QCOMPARE(ilha.energia->asks(a), a == PowerModel::Restart || a == PowerModel::ShutDown || a == PowerModel::SignOut);
        ilha.opcoes.setValue(QStringLiteral("islandPowerConfirm"), 0);
        for (int a = 0; a < PowerModel::Count; ++a)
            QVERIFY(!ilha.energia->asks(a));
    }

    // Mod 49342-49361: clicar numa linha que pergunta abre a pergunta (de novo, fecha); as outras fecham
    // o menu e rodam depois de 380 ms (49483), uma vez só.
    void aPerguntaAbreECancelaEOutrasRodamDepoisDeFechar()
    {
        QCOMPARE(PowerModel::kRunDelayMs, 380);
        Ilha ilha(arquivoNovo());
        ilha.modelo.clickItem(QStringLiteral("power"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("power"));
        ilha.energia->activate(PowerModel::Restart);
        QCOMPARE(ilha.energia->confirm(), int(PowerModel::Restart));
        QCOMPARE(ilha.energia->question(), QStringLiteral("Reiniciar agora?"));
        QCOMPARE(ilha.energia->confirmName(), QStringLiteral("Reiniciar"));
        ilha.energia->activate(PowerModel::Restart);
        QCOMPARE(ilha.energia->confirm(), -1);
        ilha.energia->activate(PowerModel::ShutDown);
        QCOMPARE(ilha.energia->question(), QStringLiteral("Desligar agora?"));
        // Outra linha que pergunta: a pergunta passa para ela.
        ilha.energia->activate(PowerModel::SignOut);
        QCOMPARE(ilha.energia->question(), QStringLiteral("Sair agora?"));
        ilha.energia->cancel();
        QVERIFY(ilha.pedidos.isEmpty());
        // Suspender não pergunta: fecha o menu e pede.
        ilha.energia->activate(PowerModel::Sleep);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QVERIFY(QTest::qWaitFor([&] { return ilha.pedidos.size() == 1; }, 2000));
        QCOMPARE(ilha.pedidos.first().first().toInt(), int(PowerModel::Sleep));
        QTest::qWait(60);
        QCOMPARE(ilha.pedidos.size(), 1);
    }

    // Mod 49348 e 49364-49376: o botão da pergunta, e Esc e Enter. Esc fecha a pergunta antes de fechar o
    // menu; Enter a confirma. Fechar o menu desfaz a pergunta (OnOpen, 49313).
    void confirmarPedeSoDepoisDeConfirmar()
    {
        Ilha ilha(arquivoNovo());
        ilha.modelo.clickItem(QStringLiteral("power"), 10);
        QVERIFY(!ilha.energia->escape()); // sem pergunta: o Esc é do menu
        ilha.energia->confirmed();        // sem pergunta: nada
        QTest::qWait(60);
        QVERIFY(ilha.pedidos.isEmpty());
        ilha.energia->activate(PowerModel::ShutDown);
        QVERIFY(ilha.energia->escape());
        QCOMPARE(ilha.energia->confirm(), -1);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("power"));
        ilha.energia->activate(PowerModel::ShutDown);
        ilha.modelo.closePanel();
        QCOMPARE(ilha.energia->confirm(), -1);
        QTest::qWait(60);
        QVERIFY(ilha.pedidos.isEmpty());
        // Aberto de novo, a confirmação vale (e fecha o menu antes de pedir).
        ilha.modelo.clickItem(QStringLiteral("power"), 10);
        ilha.energia->activate(PowerModel::ShutDown);
        ilha.energia->confirmed();
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QVERIFY(QTest::qWaitFor([&] { return ilha.pedidos.size() == 1; }, 2000));
        QCOMPARE(ilha.pedidos.first().first().toInt(), int(PowerModel::ShutDown));
    }

    // Mod 49200 e 118490: com só uma ação ligada, o clique a executa e nada abre; se ela pergunta, abre o
    // menu (118091), e o mouse parado também só abre quando o clique abriria.
    void comUmaSoOCliqueRodaSemMenu()
    {
        Ilha ilha(arquivoNovo());
        QCOMPARE(ilha.energia->only(), -1);
        QVERIFY(!ilha.energia->runsOnClick());
        ilha.soAs({QStringLiteral("islandPowerLock")});
        QCOMPARE(ilha.energia->only(), int(PowerModel::Lock));
        QVERIFY(ilha.energia->runsOnClick());
        ilha.modelo.clickItem(QStringLiteral("power"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QCOMPARE(ilha.pedidos.size(), 1);
        QCOMPARE(ilha.pedidos.first().first().toInt(), int(PowerModel::Lock));
        // O mouse parado não abre menu nenhum (HoverPanel, 118091).
        ilha.opcoes.setValue(QStringLiteral("islandHoverOpen"), 1);
        ilha.modelo.setPointerOnPill(true);
        ilha.modelo.hoverItem(QStringLiteral("power"), 10);
        ilha.modelo.advanceTime(0.45);
        QCOMPARE(ilha.modelo.openPanel(), QString());

        // A única, mas que pergunta: o menu abre; sem pergunta, volta a rodar no clique.
        ilha.soAs({QStringLiteral("islandPowerRestart")});
        QVERIFY(!ilha.energia->runsOnClick());
        ilha.modelo.clickItem(QStringLiteral("power"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("power"));
        QCOMPARE(ilha.pedidos.size(), 1);
        // E o mouse parado abre esse (como um clique abriria).
        ilha.modelo.closePanel();
        ilha.modelo.hoverItem(QString(), 0); // fechado com o mouse no item, só reabre depois de sair e voltar
        ilha.modelo.hoverItem(QStringLiteral("power"), 10);
        ilha.modelo.advanceTime(0.45);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("power"));
        ilha.modelo.closePanel();
        ilha.opcoes.setValue(QStringLiteral("islandPowerConfirm"), 0);
        QVERIFY(ilha.energia->runsOnClick());
        ilha.modelo.clickItem(QStringLiteral("power"), 10);
        QCOMPARE(ilha.pedidos.size(), 2);
        QCOMPARE(ilha.pedidos.last().first().toInt(), int(PowerModel::Restart));
        // Com a ação que o sistema não faz, não conta: das duas ligadas, uma só vale.
        ilha.soAs({QStringLiteral("islandPowerHibernate"), QStringLiteral("islandPowerLock")});
        QCOMPARE(ilha.energia->only(), -1);
        ilha.energia->setAllowed(PowerModel::Hibernate, false);
        QCOMPARE(ilha.energia->only(), int(PowerModel::Lock));
    }

    // Mod 118085 e 118490: o botão da Central faz o que o clique no item faz.
    void oBotaoDaCentralFazOQueOCliqueFaz()
    {
        Ilha ilha(arquivoNovo());
        QVERIFY(ilha.modelo.controlCenter()->addable().contains(QStringLiteral("power")));
        ilha.modelo.openFromControlCenter(QStringLiteral("power"));
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("power"));
        ilha.modelo.closePanel();
        ilha.soAs({QStringLiteral("islandPowerSleep")});
        ilha.modelo.openFromControlCenter(QStringLiteral("power"));
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QCOMPARE(ilha.pedidos.size(), 1);
    }

    // O menu aberto fecha quando o item sai (a opção desligada ou nenhuma ação que valha).
    void oMenuFechaQuandoOItemSai()
    {
        Ilha ilha(arquivoNovo());
        ilha.modelo.clickItem(QStringLiteral("power"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("power"));
        ilha.opcoes.setValue(QStringLiteral("islandPower"), 0);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        ilha.opcoes.setValue(QStringLiteral("islandPower"), 1);
        ilha.modelo.clickItem(QStringLiteral("power"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("power"));
        ilha.soAs({});
        QCOMPARE(ilha.modelo.openPanel(), QString());
    }

    // O sistema deixa de permitir nos 380 ms entre fechar e pedir: nada é pedido.
    void oQueDeixouDeValerNaoVai()
    {
        Ilha ilha(arquivoNovo());
        ilha.energia->setRunDelay(60);
        ilha.modelo.clickItem(QStringLiteral("power"), 10);
        ilha.energia->activate(PowerModel::Sleep);
        ilha.energia->setAllowed(PowerModel::Sleep, false);
        QTest::qWait(150);
        QVERIFY(ilha.pedidos.isEmpty());
    }

    // A dica e o nome do botão (mod 42101).
    void aDicaENomeDoBotao()
    {
        QCOMPARE(PowerModel::tip(), QStringLiteral("Botão de desligar"));
    }
};

ILHA_TEST_MAIN(TesteBotaoDeEnergia)
#include "teste_botao_de_energia.moc"
