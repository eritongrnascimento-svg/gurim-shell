// As atualizações pelo PackageKit (mod: UpdatesThreadProc, 58108, e o relógio, 101733 e 119232) contra um
// PackageKit simulado no barramento privado, que faz as vezes do barramento do sistema (ver
// ilhaRunSystemBusTest). Nada de verdade é lido, baixado nem instalado: o simulado só diz o que o teste
// manda, e o teste confere que a ilha só chamou métodos de leitura.
#include "apoio/teste_do_sistema.h"
#include "fake_packagekit.h"
#include "fontes/package_updates.h"

#include <QSignalSpy>
#include <QTemporaryDir>

namespace {
bool espera(const std::function<bool()> &pronta, int ms = 3000)
{
    return QTest::qWaitFor(pronta, ms);
}

QList<FakeUpdate> tres()
{
    return {{QStringLiteral("firefox"), QStringLiteral("120.0"), QStringLiteral("121.0")},
            {QStringLiteral("Bash"), QStringLiteral("5.1"), QStringLiteral("5.2")},
            {QStringLiteral("linux"), QStringLiteral("6.1.1"), QStringLiteral("6.2.0")}};
}
} // namespace

class TesteAtualizacoesDoPackageKit : public QObject {
    Q_OBJECT
private slots:
    // Mod 58118: a lista com o nome e as versões (a que sai e a que entra), na ordem dos nomes.
    void listaAsAtualizacoesComAsVersoes()
    {
        FakePackageKit pk;
        pk.atualizacoes = tres();
        PackageUpdates fonte(QDBusConnection::systemBus());
        QVERIFY(espera([&] { return fonte.available(); }));
        QSignalSpy acabou(&fonte, &PackageUpdates::checked);
        fonte.check();
        QVERIFY(fonte.checking());
        QVERIFY2(espera([&] { return acabou.size() == 1; }), qPrintable(pk.unhandled.join(u'\n')));
        QCOMPARE(acabou.first().at(0).value<UpdatesOutcome>(), UpdatesOutcome::Ok);
        const auto lista = acabou.first().at(1).value<QList<PackageUpdate>>();
        QCOMPARE(lista.size(), 3);
        QCOMPARE(lista.at(0), (PackageUpdate{QStringLiteral("Bash"), QStringLiteral("5.1"), QStringLiteral("5.2")}));
        QCOMPARE(lista.at(1), (PackageUpdate{QStringLiteral("firefox"), QStringLiteral("120.0"), QStringLiteral("121.0")}));
        QCOMPARE(lista.at(2).available, QStringLiteral("6.2.0"));
        QVERIFY(!fonte.checking());
        QVERIFY(pk.unhandled.isEmpty());
    }

    // O mais importante: só se lê. Nada de atualizar o cache, baixar nem instalar.
    void soChamaMetodosDeLeitura()
    {
        FakePackageKit pk;
        pk.atualizacoes = tres();
        PackageUpdates fonte(QDBusConnection::systemBus());
        QVERIFY(espera([&] { return fonte.available(); }));
        QSignalSpy acabou(&fonte, &PackageUpdates::checked);
        fonte.check();
        QVERIFY(espera([&] { return acabou.size() == 1; }));
        QVERIFY2(pk.soLeitura(), qPrintable(pk.calls.join(u'\n')));
        QCOMPARE(pk.vezes(QStringLiteral("GetUpdates")), 1);
        QCOMPARE(pk.vezes(QStringLiteral("Resolve")), 1);
        QCOMPARE(pk.vezes(QStringLiteral("RefreshCache")), 0);
        QCOMPARE(pk.vezes(QStringLiteral("UpdatePackages")), 0);
        QCOMPARE(pk.vezes(QStringLiteral("InstallPackages")), 0);
    }

    // Sem nenhuma à espera, o resultado é uma lista vazia e "deu certo" (a ilha diz "Tudo atualizado").
    void semNenhumaDizTudoAtualizado()
    {
        FakePackageKit pk;
        PackageUpdates fonte(QDBusConnection::systemBus());
        QVERIFY(espera([&] { return fonte.available(); }));
        QSignalSpy acabou(&fonte, &PackageUpdates::checked);
        fonte.check();
        QVERIFY(espera([&] { return acabou.size() == 1; }));
        QCOMPARE(acabou.first().at(0).value<UpdatesOutcome>(), UpdatesOutcome::Ok);
        QVERIFY(acabou.first().at(1).value<QList<PackageUpdate>>().isEmpty());
        QCOMPARE(pk.vezes(QStringLiteral("Resolve")), 0);
    }

    // Uma de cada vez (mod 102268): pedir de novo durante uma olhada não abre outra transação.
    void umaOlhadaDeCadaVez()
    {
        FakePackageKit pk;
        pk.atualizacoes = tres();
        PackageUpdates fonte(QDBusConnection::systemBus());
        QVERIFY(espera([&] { return fonte.available(); }));
        QSignalSpy acabou(&fonte, &PackageUpdates::checked);
        fonte.check();
        fonte.check();
        QVERIFY(espera([&] { return acabou.size() == 1; }));
        QTest::qWait(100);
        QCOMPARE(acabou.size(), 1);
        QCOMPARE(pk.vezes(QStringLiteral("CreateTransaction")), 2); // GetUpdates e Resolve, de uma olhada só
    }

    // Sem o Resolve, a lista vem só com a versão nova (as instaladas são enfeite).
    void semAsVersoesInstaladasMostraSoANova()
    {
        FakePackageKit pk;
        pk.atualizacoes = tres();
        pk.erroNoResolve = true;
        PackageUpdates fonte(QDBusConnection::systemBus());
        QVERIFY(espera([&] { return fonte.available(); }));
        QSignalSpy acabou(&fonte, &PackageUpdates::checked);
        fonte.check();
        QVERIFY(espera([&] { return acabou.size() == 1; }));
        QCOMPARE(acabou.first().at(0).value<UpdatesOutcome>(), UpdatesOutcome::Ok);
        const auto lista = acabou.first().at(1).value<QList<PackageUpdate>>();
        QCOMPARE(lista.size(), 3);
        QVERIFY(lista.at(0).version.isEmpty());
        QCOMPARE(lista.at(0).available, QStringLiteral("5.2"));
    }

    // Mod 58155: o PackageKit respondeu mas não listou.
    void umErroDoPackageKitNaoListouEFalhou()
    {
        FakePackageKit pk;
        pk.erroNaLista = true;
        PackageUpdates fonte(QDBusConnection::systemBus());
        QVERIFY(espera([&] { return fonte.available(); }));
        QSignalSpy acabou(&fonte, &PackageUpdates::checked);
        fonte.check();
        QVERIFY(espera([&] { return acabou.size() == 1; }));
        QCOMPARE(acabou.first().at(0).value<UpdatesOutcome>(), UpdatesOutcome::Failed);
        QVERIFY(acabou.first().at(1).value<QList<PackageUpdate>>().isEmpty());
    }

    void recusarAbrirATransacaoFalhou()
    {
        FakePackageKit pk;
        pk.recusaCriar = true;
        PackageUpdates fonte(QDBusConnection::systemBus());
        QVERIFY(espera([&] { return fonte.available(); }));
        QSignalSpy acabou(&fonte, &PackageUpdates::checked);
        fonte.check();
        QVERIFY(espera([&] { return acabou.size() == 1; }));
        QCOMPARE(acabou.first().at(0).value<UpdatesOutcome>(), UpdatesOutcome::Failed);
    }

    // Mod 58117: desiste de uma olhada que não acaba (2 minutos no mod; aqui o tempo é de teste).
    void desisteDeUmaOlhadaQueNaoAcaba()
    {
        FakePackageKit pk;
        pk.calada = true;
        PackageUpdates fonte(QDBusConnection::systemBus());
        fonte.setTiming(20000, 300);
        QVERIFY(espera([&] { return fonte.available(); }));
        QSignalSpy acabou(&fonte, &PackageUpdates::checked);
        fonte.check();
        QVERIFY(fonte.checking());
        QVERIFY(espera([&] { return acabou.size() == 1; }));
        QCOMPARE(acabou.first().at(0).value<UpdatesOutcome>(), UpdatesOutcome::Failed);
        QVERIFY(!fonte.checking());
    }

    // Decisão 0002: sem o PackageKit no barramento, não está disponível, e olhar diz que falta.
    void semOPackageKitNaoEstaDisponivel()
    {
        PackageUpdates sem(QDBusConnection::systemBus());
        QTest::qWait(200);
        QVERIFY(!sem.available());
        QSignalSpy acabou(&sem, &PackageUpdates::checked);
        sem.check();
        QVERIFY(espera([&] { return acabou.size() == 1; }));
        QCOMPARE(acabou.first().at(0).value<UpdatesOutcome>(), UpdatesOutcome::Missing);
        FakePackageKit pk;
        QVERIFY(espera([&] { return sem.available(); }));
    }

    // Mod 101755: olha um instante depois de alguém querer (20 s no mod), e não antes nem sem ninguém.
    void olhaUmInstanteDepoisDeAlguemQuerer()
    {
        FakePackageKit pk;
        pk.atualizacoes = tres();
        PackageUpdates fonte(QDBusConnection::systemBus());
        fonte.setTiming(400, 5000);
        QVERIFY(espera([&] { return fonte.available(); }));
        QSignalSpy acabou(&fonte, &PackageUpdates::checked);
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QVERIFY(fonte.watching());
        QTest::qWait(200);
        QCOMPARE(acabou.size(), 0);
        QVERIFY(espera([&] { return acabou.size() == 1; }));
        // Sem ninguém querendo, nada mais (mod: 101748).
        fonte.setWanted(&cliente, false);
        QVERIFY(!fonte.watching());
    }

    void semNinguemQuerendoNaoOlha()
    {
        FakePackageKit pk;
        PackageUpdates fonte(QDBusConnection::systemBus());
        fonte.setTiming(100, 5000);
        QSignalSpy acabou(&fonte, &PackageUpdates::checked);
        QObject cliente;
        fonte.setWanted(&cliente, true);
        fonte.setWanted(&cliente, false);
        QTest::qWait(400);
        QCOMPARE(acabou.size(), 0);
        QCOMPARE(pk.transacoes, 0);
    }

    // Mod 119232: a hora da próxima olhada vem da frequência escolhida; trocá-la confere na hora, e só
    // olha se já passou o tempo.
    void aFrequenciaDecideQuandoOlhaDeNovo()
    {
        FakePackageKit pk;
        pk.atualizacoes = tres();
        qint64 agora = 1000000;
        PackageUpdates fonte(QDBusConnection::systemBus());
        fonte.setClock([&agora] { return agora; });
        fonte.setTiming(100, 5000);
        QVERIFY(espera([&] { return fonte.available(); }));
        QSignalSpy acabou(&fonte, &PackageUpdates::checked);
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QVERIFY(espera([&] { return acabou.size() == 1; }));
        // Duas horas depois, na frequência de 3 em 3 horas: ainda não é hora.
        agora += 2LL * 3600 * 1000;
        fonte.setEvery(1);
        QTest::qWait(1400);
        QCOMPARE(acabou.size(), 1);
        // Na de 1 em 1 hora, já passou: olha de novo.
        fonte.setEvery(0);
        QVERIFY(espera([&] { return acabou.size() == 2; }, 4000));
        QVERIFY(pk.soLeitura());
    }

    // A lista guarda o id completo de cada uma (é o que UpdatePackages pede); nada o chama sem o clique.
    void aListaTrazOIdCompletoENaoAtualizaSozinha()
    {
        FakePackageKit pk;
        pk.atualizacoes = tres();
        PackageUpdates fonte(QDBusConnection::systemBus());
        QVERIFY(espera([&] { return fonte.available(); }));
        QSignalSpy acabou(&fonte, &PackageUpdates::checked);
        fonte.check();
        QVERIFY(espera([&] { return acabou.size() == 1; }));
        QCOMPARE(acabou.first().at(1).value<QList<PackageUpdate>>().at(0).id, QStringLiteral("Bash;5.2;x86_64;repo"));
        QVERIFY(!fonte.updating());
        QCOMPARE(pk.vezes(QStringLiteral("UpdatePackages")), 0);
    }

    // Mod 58065: o pedido vai com só confiáveis; Percentage e Status chegam por PropertiesChanged e Finished fecha.
    void atualizarSegueATransacao()
    {
        FakePackageKit pk;
        PackageUpdates fonte(QDBusConnection::systemBus());
        QVERIFY(espera([&] { return fonte.available(); }));
        QSignalSpy andamento(&fonte, &PackageUpdates::updateProgress);
        QSignalSpy acabou(&fonte, &PackageUpdates::updateEnded);
        fonte.updatePackages({QStringLiteral("a;1;x86_64;repo")});
        QVERIFY(fonte.updating());
        QVERIFY2(espera([&] { return acabou.size() == 1; }), qPrintable(pk.unhandled.join(u'\n')));
        QCOMPARE(acabou.first().at(0).value<UpdateResult>(), UpdateResult::Ok);
        QVERIFY(!fonte.updating());
        QVERIFY(andamento.size() >= 2);
        QCOMPARE(andamento.last().at(0).toInt(), 80);
        QCOMPARE(andamento.last().at(1).toUInt(), 9u);
        QCOMPARE(pk.updateCalls.size(), 1);
        QCOMPARE(pk.updateCalls.first().value(0).toULongLong(), qulonglong(2));
        // Sem ids, nada; e a olhada não corre no meio.
        fonte.updatePackages({});
        QVERIFY(!fonte.updating());
    }

    void atualizarSemOPackageKitDizSemResposta()
    {
        PackageUpdates fonte(QDBusConnection::systemBus());
        QSignalSpy acabou(&fonte, &PackageUpdates::updateEnded);
        fonte.updatePackages({QStringLiteral("a;1;x86_64;repo")});
        QVERIFY(espera([&] { return acabou.size() == 1; }));
        QCOMPARE(acabou.first().at(0).value<UpdateResult>(), UpdateResult::Unresponsive);
        QVERIFY(!fonte.updating());
    }

    // No Gurim OS a lista é a do Gurim Update (`--listar`), com os grupos dele; "(novo)" fica sem versão.
    void leALinhaDoGurimUpdate()
    {
        const QString saida = QStringLiteral("(3 em liberação gradual do Ubuntu, ficam para depois)\n\n"
                                             "== Base do sistema — Risco baixo (2)\n"
                                             "   libfoo1  1.0-1 -> 1.1-1\n"
                                             "   gurim-novo  (novo) -> 2.0\n"
                                             "\n== Apps Flatpak — Risco baixo (1)\n"
                                             "   ! aviso do grupo\n"
                                             "   Firefox  130.0 -> 131.0\n"
                                             "\n3 atualização(ões); risco alto: nenhum\n");
        const QList<PackageUpdate> lista = PackageUpdates::parseGurimList(saida);
        QCOMPARE(lista.size(), 3);
        QCOMPARE(lista.at(0), (PackageUpdate{QStringLiteral("libfoo1"), QStringLiteral("1.0-1"), QStringLiteral("1.1-1")}));
        QCOMPARE(lista.at(1), (PackageUpdate{QStringLiteral("gurim-novo"), QString(), QStringLiteral("2.0")}));
        QCOMPARE(lista.at(2).name, QStringLiteral("Firefox"));
    }

    // Com o Gurim Update: olha pelo programa dele (sem o PackageKit) e atualizar não instala nada: responde
    // "sem resposta", e o modelo abre o Gurim Update, que simula e instala.
    void comOGurimUpdateListaPorEleEAtualizarAbreEle()
    {
        QTemporaryDir pasta;
        QVERIFY(pasta.isValid());
        const QString programa = pasta.filePath(QStringLiteral("gurim-update"));
        QFile arquivo(programa);
        QVERIFY(arquivo.open(QIODevice::WriteOnly));
        arquivo.write("#!/bin/sh\n[ \"$1\" = --listar ] || exit 3\nprintf '== Base — Risco baixo (1)\\n   bash  5.1 -> 5.2\\n'\n");
        arquivo.close();
        arquivo.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        PackageUpdates fonte(QDBusConnection::systemBus());
        fonte.useGurimUpdate(programa);
        QVERIFY(fonte.available());
        QVERIFY(fonte.gurimUpdate());
        QSignalSpy acabou(&fonte, &PackageUpdates::checked);
        fonte.check();
        QVERIFY(espera([&] { return acabou.size() == 1; }));
        QCOMPARE(acabou.first().at(0).value<UpdatesOutcome>(), UpdatesOutcome::Ok);
        const auto lista = acabou.first().at(1).value<QList<PackageUpdate>>();
        QCOMPARE(lista.size(), 1);
        QCOMPARE(lista.first(), (PackageUpdate{QStringLiteral("bash"), QStringLiteral("5.1"), QStringLiteral("5.2")}));
        QSignalSpy atualizou(&fonte, &PackageUpdates::updateEnded);
        fonte.updatePackages({QStringLiteral("bash")});
        QVERIFY(espera([&] { return atualizou.size() == 1; }));
        QCOMPARE(atualizou.first().at(0).value<UpdateResult>(), UpdateResult::Unresponsive);
        QVERIFY(!fonte.updating());
    }
};

ILHA_SYSTEM_DBUS_TEST_MAIN(TesteAtualizacoesDoPackageKit)
#include "teste_atualizacoes_do_packagekit.moc"
