// As atualizações na ilha (mod: UpdatesData e UpdatesPanel, 57727-58698, o item em 105741, a conta no
// ponto vermelho em 102301 e 110072, e OpenUpdates, 73756): o ícone com a opção ligada, a conta das que
// esperam (as ignoradas não contam), o painel com a lista, as caixas de marcar, "Atualizar" e "Atualizar
// marcados" pelo PackageKit (só ao clique; a linha segue a transação; o Discover só se ele sumiu),
// "Ignorar" e "Verificar a cada", guardados. Contra um PackageKit simulado no barramento privado (ver
// ilhaRunSystemBusTest): nada de verdade é lido, baixado nem instalado, e o Discover é só um registro.
#include "../adaptadores/fake_packagekit.h"
#include "aplicativo/options_binding.h"
#include "aplicativo/updates_binding.h"
#include "apoio/teste_do_sistema.h"
#include "apoio/padroes_do_mod.h"
#include "modelo/island_model.h"

#include <QSignalSpy>
#include <QTemporaryDir>

#include <memory>

namespace {
QList<FakeUpdate> tres()
{
    return {{QStringLiteral("firefox"), QStringLiteral("120.0"), QStringLiteral("121.0")},
            {QStringLiteral("bash"), QStringLiteral("5.1"), QStringLiteral("5.2")},
            {QStringLiteral("linux"), QStringLiteral("6.1.1"), QStringLiteral("6.2.0")}};
}
} // namespace

class TesteAtualizacoes : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        PackageUpdates fonte{QDBusConnection::systemBus()};
        int discover = 0;
        qint64 agora = 1000000000;
        Ilha(const QString &arquivo, int ligada = 1, int comecaEm = 30)
            : opcoes(arquivo, padroesDoMod())
        {
            opcoes.setValue(QStringLiteral("islandNetwork"), 0);
            opcoes.setValue(QStringLiteral("islandVolume"), 0);
            opcoes.setValue(QStringLiteral("islandUpdates"), ligada);
            bindOptions(opcoes, modelo);
            fonte.setTiming(comecaEm, 5000);
            fonte.setClock([this] { return agora; });
            modelo.updates()->setClock([this] { return agora; });
            bindUpdates(fonte, opcoes, opcoes, modelo, [this] { ++discover; });
        }
        UpdatesModel *u() { return modelo.updates(); }
        bool temIcone() { return modelo.items().contains(QStringLiteral("updates")); }
        QVariantMap linha(int i) { return u()->rows().value(i).toMap(); }
        QVariantMap pacote(const QString &nome)
        {
            for (const QVariant &l : u()->rows())
                if (l.toMap().value(QStringLiteral("name")).toString() == nome)
                    return l.toMap();
            return {};
        }
        QStringList tipos()
        {
            QStringList t;
            for (const QVariant &l : u()->rows())
                t << l.toMap().value(QStringLiteral("kind")).toString();
            return t;
        }
        QStringList nomes()
        {
            QStringList n;
            for (const QVariant &l : u()->rows())
                if (l.toMap().value(QStringLiteral("kind")).toString() == QLatin1String("app"))
                    n << l.toMap().value(QStringLiteral("name")).toString();
            return n;
        }
    };
    QString arquivoNovo()
    {
        static int n = 0;
        return m_pasta.filePath(QStringLiteral("ilharc%1").arg(++n));
    }

private slots:
    // Mod 42245: o ícone existe sempre que a opção está ligada, com ou sem atualizações.
    void oIconeExisteComAOpcaoLigada()
    {
        Ilha desligada(arquivoNovo(), 0, 60000);
        QVERIFY(!desligada.temIcone());
        QVERIFY(!desligada.fonte.watching());
        Ilha ilha(arquivoNovo(), 1, 60000);
        QVERIFY(ilha.temIcone());
        QCOMPARE(ilha.u()->count(), 0);
        QVERIFY(ilha.fonte.watching());
        ilha.opcoes.setValue(QStringLiteral("islandUpdates"), 0);
        QVERIFY(!ilha.temIcone());
        QVERIFY(!ilha.fonte.watching());
    }

    // Mod 102301: a conta é das que esperam, sem as ignoradas; ignorar e mostrar de novo a mudam, e ficam.
    void aContaNaoTemAsIgnoradasEFicaGuardada()
    {
        FakePackageKit pk;
        pk.atualizacoes = tres();
        const QString arquivo = arquivoNovo();
        {
            Ilha ilha(arquivo);
            QTRY_COMPARE(ilha.u()->count(), 3);
            ilha.u()->toggleIgnored(QStringLiteral("firefox"));
            QCOMPARE(ilha.u()->count(), 2);
            QCOMPARE(ilha.opcoes.value(QStringLiteral("updatesIgnored")).toString(), QStringLiteral("firefox\n"));
            // As ignoradas vão para o fim, sob o título delas.
            QCOMPARE(ilha.nomes(), (QStringList{QStringLiteral("bash"), QStringLiteral("linux"), QStringLiteral("firefox")}));
            QCOMPARE(ilha.tipos(), (QStringList{QStringLiteral("title"), QStringLiteral("app"), QStringLiteral("app"),
                                               QStringLiteral("ignoredTitle"), QStringLiteral("app"), QStringLiteral("discover")}));
            QVERIFY(ilha.linha(4).value(QStringLiteral("ignored")).toBool());
        }
        Ilha depois(arquivo);
        QCOMPARE(depois.u()->ignoredText(), QStringLiteral("firefox\n"));
        QTRY_COMPARE(depois.u()->count(), 2);
        depois.u()->toggleIgnored(QStringLiteral("firefox"));
        QCOMPARE(depois.u()->count(), 3);
        QCOMPARE(depois.opcoes.value(QStringLiteral("updatesIgnored")).toString(), QString());
    }

    // Mod 57800: no máximo 64 ignoradas; a mais antiga sai.
    void ignoraNoMaximoSessentaEQuatro()
    {
        Ilha ilha(arquivoNovo(), 1, 60000);
        for (int i = 0; i < 70; ++i)
            ilha.u()->toggleIgnored(QStringLiteral("p%1").arg(i));
        const QStringList guardadas = ilha.opcoes.value(QStringLiteral("updatesIgnored")).toString().split(u'\n', Qt::SkipEmptyParts);
        QCOMPARE(guardadas.size(), 64);
        QCOMPARE(guardadas.first(), QStringLiteral("p6"));
    }

    // Mod 58492: o título tem a conta, e "Atualizar tudo" só com mais de uma; cada linha tem o nome e "versão → nova".
    void oPainelListaComNomeEVersoes()
    {
        FakePackageKit pk;
        pk.atualizacoes = tres();
        Ilha ilha(arquivoNovo());
        QTRY_COMPARE(ilha.u()->count(), 3);
        ilha.modelo.clickItem(QStringLiteral("updates"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("updates"));
        const QVariantMap titulo = ilha.linha(0);
        QCOMPARE(titulo.value(QStringLiteral("kind")).toString(), QStringLiteral("title"));
        QVERIFY(titulo.value(QStringLiteral("text")).toString().endsWith(QStringLiteral("  ·  3")));
        QVERIFY(titulo.value(QStringLiteral("all")).toBool());
        QCOMPARE(ilha.linha(1).value(QStringLiteral("name")).toString(), QStringLiteral("bash"));
        QCOMPARE(ilha.linha(1).value(QStringLiteral("versions")).toString(), QStringLiteral("5.1  →  5.2"));
        // Com uma só, sem o botão de tudo.
        ilha.u()->toggleIgnored(QStringLiteral("bash"));
        ilha.u()->toggleIgnored(QStringLiteral("linux"));
        QVERIFY(!ilha.linha(0).value(QStringLiteral("all")).toBool());
    }

    // Mod 73756: abrir olha se ainda não olhou, se algum foi ao Discover ou se faz mais de meia hora; senão, não.
    void abrirSoOlhaDeNovoQuandoPrecisa()
    {
        FakePackageKit pk;
        pk.atualizacoes = tres();
        Ilha ilha(arquivoNovo(), 1, 60000);
        QVERIFY(ilha.tipos().contains(QStringLiteral("status")));
        QCOMPARE(ilha.linha(1).value(QStringLiteral("text")).toString(), QStringLiteral("Ainda não verificado"));
        ilha.modelo.clickItem(QStringLiteral("updates"), 10);
        QTRY_COMPARE(ilha.u()->count(), 3);
        QCOMPARE(pk.vezes(QStringLiteral("GetUpdates")), 1);
        // Fechada e aberta logo depois: não olha.
        ilha.modelo.clickItem(QStringLiteral("updates"), 10);
        ilha.modelo.clickItem(QStringLiteral("updates"), 10);
        QTest::qWait(100);
        QCOMPARE(pk.vezes(QStringLiteral("GetUpdates")), 1);
        // Mais de meia hora depois, sim.
        ilha.modelo.clickItem(QStringLiteral("updates"), 10);
        ilha.agora += 31LL * 60 * 1000;
        ilha.modelo.clickItem(QStringLiteral("updates"), 10);
        QTRY_COMPARE(pk.vezes(QStringLiteral("GetUpdates")), 2);
        QTRY_VERIFY(!ilha.u()->checking());
        // Depois de atualizar alguma (pelo clique), também.
        ilha.modelo.clickItem(QStringLiteral("updates"), 10);
        ilha.u()->updateApp(QStringLiteral("bash"));
        QTRY_COMPARE(ilha.pacote(QStringLiteral("bash")).value(QStringLiteral("state")).toInt(), int(UpdateState::Done));
        ilha.modelo.clickItem(QStringLiteral("updates"), 10);
        QTRY_COMPARE(pk.vezes(QStringLiteral("GetUpdates")), 3);
        QCOMPARE(pk.updateCalls.size(), 1);
    }

    // Mod 58234-58258 e a decisão da issue 110: "Atualizar" pede ao PackageKit (UpdatePackages) só os
    // pacotes da linha, só depois do clique, com só confiáveis e `interactive=true` (o polkit pede a senha).
    void nadaAtualizaSemOClique()
    {
        FakePackageKit pk;
        pk.atualizacoes = tres();
        Ilha ilha(arquivoNovo());
        QTRY_COMPARE(ilha.u()->count(), 3);
        // Abrir o painel, marcar, olhar de novo, mudar a frequência e deixar o relógio rodar: nada atualiza.
        ilha.modelo.clickItem(QStringLiteral("updates"), 10);
        ilha.u()->toggleTick(QStringLiteral("bash"));
        ilha.u()->check();
        QTRY_VERIFY(!ilha.u()->checking());
        ilha.u()->chooseEvery(1);
        ilha.agora += 5LL * 3600 * 1000;
        QTest::qWait(1500);
        QCOMPARE(pk.vezes(QStringLiteral("UpdatePackages")), 0);
        QVERIFY(pk.updateCalls.isEmpty());
        QVERIFY(pk.soLeitura());
        // O clique: uma chamada, com os pacotes certos.
        ilha.u()->updateApp(QStringLiteral("linux"));
        QTRY_COMPARE(pk.updateCalls.size(), 1);
        QCOMPARE(pk.updateCalls.first().value(0).toULongLong(), qulonglong(2)); // 1 << ONLY_TRUSTED
        QCOMPARE(pk.updateCalls.first().value(1).toStringList(), (QStringList{QStringLiteral("linux;6.2.0;x86_64;repo")}));
        QVERIFY(pk.hints.last().contains(QStringLiteral("interactive=true")));
        QTRY_COMPARE(ilha.pacote(QStringLiteral("linux")).value(QStringLiteral("state")).toInt(), int(UpdateState::Done));
        QCOMPARE(pk.vezes(QStringLiteral("RefreshCache")), 0);
        QCOMPARE(pk.updateCalls.size(), 1);
        QCOMPARE(ilha.discover, 0);
        // As outras continuam esperando.
        QCOMPARE(ilha.pacote(QStringLiteral("bash")).value(QStringLiteral("state")).toInt(), int(UpdateState::Waiting));
    }

    // Mod 58540 e 58234-58249: as caixas marcam; o botão diz "Atualizar marcados (N)" e atualiza só as marcadas;
    // sem marcadas, todas as não ignoradas. Pedir desmarca (58091).
    void marcadosAtualizamSoOsMarcados()
    {
        FakePackageKit pk;
        pk.atualizacoes = tres();
        Ilha ilha(arquivoNovo());
        QTRY_COMPARE(ilha.u()->count(), 3);
        QCOMPARE(ilha.linha(0).value(QStringLiteral("allText")).toString(), QStringLiteral("Atualizar tudo"));
        QVERIFY(ilha.pacote(QStringLiteral("bash")).value(QStringLiteral("tickable")).toBool());
        ilha.u()->toggleTick(QStringLiteral("bash"));
        ilha.u()->toggleTick(QStringLiteral("linux"));
        QVERIFY(ilha.pacote(QStringLiteral("bash")).value(QStringLiteral("ticked")).toBool());
        QCOMPARE(ilha.linha(0).value(QStringLiteral("allText")).toString(), QStringLiteral("Atualizar marcados (2)"));
        // Marcar não é uma lista nova (a lista não entra de mansinho de novo).
        QSignalSpy outra(ilha.u(), &UpdatesModel::listChanged);
        ilha.u()->toggleTick(QStringLiteral("firefox"));
        ilha.u()->toggleTick(QStringLiteral("firefox"));
        QCOMPARE(outra.size(), 0);
        // Olhar de novo mantém as marcadas (58143).
        QSignalSpy acabou(&ilha.fonte, &PackageUpdates::checked);
        ilha.u()->check();
        QTRY_COMPARE(acabou.size(), 1);
        QVERIFY(ilha.pacote(QStringLiteral("linux")).value(QStringLiteral("ticked")).toBool());
        ilha.u()->updateAll();
        QTRY_COMPARE(pk.updateCalls.size(), 1);
        QCOMPARE(pk.updateCalls.first().value(1).toStringList(),
                 (QStringList{QStringLiteral("bash;5.2;x86_64;repo"), QStringLiteral("linux;6.2.0;x86_64;repo")}));
        QVERIFY(!ilha.pacote(QStringLiteral("bash")).value(QStringLiteral("ticked")).toBool());
        QCOMPARE(ilha.pacote(QStringLiteral("firefox")).value(QStringLiteral("state")).toInt(), int(UpdateState::Waiting));
        QTRY_COMPARE(ilha.pacote(QStringLiteral("bash")).value(QStringLiteral("state")).toInt(), int(UpdateState::Done));
    }

    void semMarcadasAtualizaTodasMenosAsIgnoradas()
    {
        FakePackageKit pk;
        pk.atualizacoes = tres();
        Ilha ilha(arquivoNovo());
        QTRY_COMPARE(ilha.u()->count(), 3);
        ilha.u()->toggleTick(QStringLiteral("firefox"));
        ilha.u()->toggleIgnored(QStringLiteral("firefox")); // ignorar desmarca (57803)
        QVERIFY(!ilha.pacote(QStringLiteral("firefox")).value(QStringLiteral("ticked")).toBool());
        QVERIFY(!ilha.pacote(QStringLiteral("firefox")).value(QStringLiteral("tickable")).toBool());
        ilha.u()->toggleTick(QStringLiteral("firefox")); // as ignoradas não marcam (58468)
        QVERIFY(!ilha.pacote(QStringLiteral("firefox")).value(QStringLiteral("ticked")).toBool());
        ilha.u()->updateAll();
        QTRY_COMPARE(pk.updateCalls.size(), 1);
        QCOMPARE(pk.updateCalls.first().value(1).toStringList().size(), 2);
        // Com uma só, sem caixa (58579) e sem marcar.
        QTRY_VERIFY(!ilha.u()->checking());
        ilha.u()->toggleIgnored(QStringLiteral("bash"));
        QVERIFY(!ilha.pacote(QStringLiteral("linux")).value(QStringLiteral("tickable")).toBool());
        ilha.u()->toggleTick(QStringLiteral("linux"));
        QVERIFY(!ilha.pacote(QStringLiteral("linux")).value(QStringLiteral("ticked")).toBool());
    }

    // O estado de cada linha (mod: 57718, 58621-58625): atualizando com o andamento, feita; uma de cada vez;
    // olhar de novo e ainda listada com a mesma versão: "Feche para concluir" (estado 5).
    void aLinhaSegueATransacao()
    {
        FakePackageKit pk;
        pk.atualizacoes = tres();
        pk.seguraAtualizacao = true;
        Ilha ilha(arquivoNovo());
        QTRY_COMPARE(ilha.u()->count(), 3);
        ilha.u()->updateApp(QStringLiteral("bash"));
        QCOMPARE(ilha.pacote(QStringLiteral("bash")).value(QStringLiteral("state")).toInt(), int(UpdateState::Updating));
        QTRY_COMPARE(ilha.pacote(QStringLiteral("bash")).value(QStringLiteral("stateText")).toString(), QStringLiteral("Baixando 40%"));
        QCOMPARE(ilha.pacote(QStringLiteral("linux")).value(QStringLiteral("stateText")).toString(), QString());
        // Uma só transação: outro pedido no meio não sai.
        ilha.u()->updateApp(QStringLiteral("linux"));
        QTest::qWait(100);
        QCOMPARE(pk.updateCalls.size(), 1);
        QCOMPARE(ilha.pacote(QStringLiteral("linux")).value(QStringLiteral("state")).toInt(), int(UpdateState::Waiting));
        // O andamento não faz a lista entrar de novo.
        QSignalSpy outra(ilha.u(), &UpdatesModel::listChanged);
        pk.terminaAtualizacao();
        QTRY_COMPARE(ilha.pacote(QStringLiteral("bash")).value(QStringLiteral("stateText")).toString(), QStringLiteral("Atualizado"));
        QCOMPARE(outra.size(), 1); // Updating → Done muda o estado
        // O painel aberto de novo olha (alguma foi atualizada); o falso ainda a lista com a mesma versão.
        QSignalSpy acabou(&ilha.fonte, &PackageUpdates::checked);
        ilha.u()->panelOpened();
        QTRY_COMPARE(acabou.size(), 1);
        QCOMPARE(ilha.pacote(QStringLiteral("bash")).value(QStringLiteral("stateText")).toString(), QStringLiteral("Feche para concluir"));
        // Sumida da lista, a linha some.
        pk.atualizacoes = {pk.atualizacoes.at(0), pk.atualizacoes.at(2)};
        ilha.u()->check();
        QTRY_COMPARE(acabou.size(), 2);
        QCOMPARE(ilha.nomes().size(), 2);
    }

    // Falhou: o que o PackageKit disse na linha, "Tentar de novo"; sem tentar sozinho, só pelo clique.
    void aFalhaApareceENaoTentaDeNovoSozinha()
    {
        FakePackageKit pk;
        pk.atualizacoes = tres();
        pk.falhaAtualizar = true;
        Ilha ilha(arquivoNovo());
        QTRY_COMPARE(ilha.u()->count(), 3);
        ilha.u()->updateApp(QStringLiteral("bash"));
        QTRY_COMPARE(ilha.pacote(QStringLiteral("bash")).value(QStringLiteral("state")).toInt(), int(UpdateState::Failed));
        QCOMPARE(ilha.pacote(QStringLiteral("bash")).value(QStringLiteral("error")).toString(), QStringLiteral("sem permissão"));
        QCOMPARE(ilha.pacote(QStringLiteral("bash")).value(QStringLiteral("stateText")).toString(), QStringLiteral("Tentar de novo"));
        QTest::qWait(300);
        QCOMPARE(pk.updateCalls.size(), 1);
        QCOMPARE(ilha.discover, 0);
        pk.falhaAtualizar = false;
        ilha.u()->updateApp(QStringLiteral("bash"));
        QTRY_COMPARE(ilha.pacote(QStringLiteral("bash")).value(QStringLiteral("state")).toInt(), int(UpdateState::Done));
        QCOMPARE(pk.updateCalls.size(), 2);
    }

    // A recusa do método (a senha negada pode vir assim) também é "falhou", não o Discover.
    void aRecusaDoMetodoFalha()
    {
        FakePackageKit pk;
        pk.atualizacoes = tres();
        pk.recusaAtualizar = true;
        Ilha ilha(arquivoNovo());
        QTRY_COMPARE(ilha.u()->count(), 3);
        ilha.u()->updateApp(QStringLiteral("bash"));
        QTRY_COMPARE(ilha.pacote(QStringLiteral("bash")).value(QStringLiteral("state")).toInt(), int(UpdateState::Failed));
        QCOMPARE(ilha.pacote(QStringLiteral("bash")).value(QStringLiteral("error")).toString(), QStringLiteral("senha negada"));
        QCOMPARE(ilha.discover, 0);
    }

    // O que a issue 85 fazia segue de caminho: se o PackageKit sumiu (nem abre a transação), o Discover.
    void semOPackageKitOClicaCaiNoDiscover()
    {
        auto pk = std::make_unique<FakePackageKit>();
        pk->atualizacoes = tres();
        Ilha ilha(arquivoNovo());
        QTRY_COMPARE(ilha.u()->count(), 3);
        pk.reset();
        ilha.u()->updateApp(QStringLiteral("linux"));
        QTRY_COMPARE(ilha.discover, 1);
        QVERIFY(ilha.pacote(QStringLiteral("linux")).value(QStringLiteral("inDiscover")).toBool());
        QCOMPARE(ilha.pacote(QStringLiteral("linux")).value(QStringLiteral("state")).toInt(), int(UpdateState::Waiting));
        // Um nome que não está na lista não abre nada.
        ilha.u()->updateApp(QStringLiteral("nenhum"));
        QTest::qWait(100);
        QCOMPARE(ilha.discover, 1);
    }

    // Mod 58286: "Abrir o Discover" fecha o painel; "Ver no Discover" (quando não listou) não.
    void abrirODiscoverDoFimFechaOPainel()
    {
        FakePackageKit pk;
        Ilha ilha(arquivoNovo(), 1, 60000);
        ilha.modelo.clickItem(QStringLiteral("updates"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("updates"));
        ilha.u()->openDiscover();
        QCOMPARE(ilha.discover, 1);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("updates"));
        ilha.u()->openDiscoverAndClose();
        QCOMPARE(ilha.discover, 2);
        QCOMPARE(ilha.modelo.openPanel(), QString());
    }

    // Mod 58549: nada na lista diz o porquê: ainda não, tudo atualizado, o PackageKit não conseguiu, ou não está.
    void semNenhumaDizOPorque()
    {
        FakePackageKit pk;
        Ilha ilha(arquivoNovo(), 1, 60000);
        QCOMPARE(ilha.u()->statusText(), QStringLiteral("Ainda não verificado"));
        ilha.u()->check();
        QTRY_COMPARE(ilha.u()->statusText(), QStringLiteral("Tudo atualizado"));
        QVERIFY(!ilha.linha(1).value(QStringLiteral("button")).toBool());
        pk.erroNaLista = true;
        ilha.u()->check();
        QTRY_COMPARE(ilha.u()->statusText(), QStringLiteral("O PackageKit não conseguiu listar"));
        QVERIFY(ilha.linha(1).value(QStringLiteral("button")).toBool());
    }

    void semOPackageKitDiz()
    {
        Ilha ilha(arquivoNovo(), 1, 60000);
        QTest::qWait(200);
        ilha.u()->check();
        QTRY_COMPARE(ilha.u()->statusText(), QStringLiteral("O PackageKit não está rodando"));
        QVERIFY(!ilha.u()->checking());
    }

    // Mod 58291: "Verificar a cada" 1, 3, 6, 12 ou 24 h; a escolha fica guardada (da conta) e vale para a fonte.
    void aFrequenciaFicaGuardada()
    {
        const QString arquivo = arquivoNovo();
        {
            Ilha ilha(arquivo, 1, 60000);
            QCOMPARE(ilha.u()->every(), 0);
            QCOMPARE(ilha.u()->everyHours(), (QVariantList{1, 3, 6, 12, 24}));
            ilha.u()->chooseEvery(3);
            QCOMPARE(ilha.opcoes.value(QStringLiteral("updatesCheckEvery")).toInt(), 3);
            ilha.u()->chooseEvery(9); // fora das cinco: nada
            QCOMPARE(ilha.u()->every(), 3);
        }
        Ilha depois(arquivo, 1, 60000);
        QCOMPARE(depois.u()->every(), 3);
    }

    // O que é da conta não vai no perfil e Redefinir não apaga (mod: kBackupValues, 99016).
    void ignoradasEFrequenciaSaoDaConta()
    {
        QVERIFY(!profileKeys().contains(QStringLiteral("updatesIgnored")));
        QVERIFY(!profileKeys().contains(QStringLiteral("updatesCheckEvery")));
        QVERIFY(!resetKeys().contains(QStringLiteral("updatesIgnored")));
        QVERIFY(keptKeys().contains(QStringLiteral("updatesIgnored")));
    }

    // O botão "Atualizações" da Central abre o painel (mod: ControlId::Updates, 40506 e 89756).
    void aCentralAbreOPainel()
    {
        FakePackageKit pk;
        Ilha ilha(arquivoNovo(), 1, 60000);
        ilha.modelo.openFromControlCenter(QStringLiteral("updates"));
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("updates"));
    }

    // Decisão 0002: sem o PackageKit, a opção esmaece com o motivo; com ele, não.
    void semOPackageKitAOpcaoEsmaece()
    {
        Ilha ilha(arquivoNovo(), 1, 60000);
        OptionsCatalog catalogo(&ilha.opcoes);
        bindUpdatesOptions(ilha.fonte, catalogo);
        QTest::qWait(200);
        const QVariantMap estado = catalogo.state(QStringLiteral("pref:Updates"));
        QVERIFY(estado.value(QStringLiteral("dimmed")).toBool());
        QCOMPARE(estado.value(QStringLiteral("reason")).toString(), QStringLiteral("O PackageKit não está rodando"));
        FakePackageKit pk;
        QTRY_VERIFY(!catalogo.state(QStringLiteral("pref:Updates")).value(QStringLiteral("dimmed")).toBool());
    }

    // No Gurim OS: o título e os botões falam do Gurim Update, e o fim da lista também abre a Gurim Store.
    void noGurimOSOPainelFalaDoGurimUpdateEAbreALoja()
    {
        UpdatesModel modelo;
        QCOMPARE(modelo.tool(), QStringLiteral("Discover"));
        modelo.setGurim(true, true);
        QCOMPARE(modelo.tool(), QStringLiteral("Gurim Update"));
        QVERIFY(modelo.store());
        modelo.setChecked(UpdatesOutcome::Ok, {{QStringLiteral("bash"), QStringLiteral("5.1"), QStringLiteral("5.2"), QStringLiteral("bash")}});
        const QVariantList linhas = modelo.rows();
        QVERIFY(linhas.first().toMap().value(QStringLiteral("text")).toString().startsWith(QStringLiteral("Sistema e apps (Gurim Update)")));
        QCOMPARE(linhas.at(linhas.size() - 2).toMap().value(QStringLiteral("kind")).toString(), QStringLiteral("discover"));
        QCOMPARE(linhas.last().toMap().value(QStringLiteral("kind")).toString(), QStringLiteral("store"));
        QSignalSpy loja(&modelo, &UpdatesModel::storeRequested);
        QSignalSpy fechou(&modelo, &UpdatesModel::closeRequested);
        modelo.openStoreAndClose();
        QCOMPARE(loja.size(), 1);
        QCOMPARE(fechou.size(), 1);
        // Atualizar: o Gurim Update responde "sem resposta" e a linha vai para ele.
        QSignalSpy abriu(&modelo, &UpdatesModel::discoverRequested);
        modelo.updateApp(QStringLiteral("bash"));
        modelo.setUpdateEnded(UpdateResult::Unresponsive, QString());
        QCOMPARE(abriu.size(), 1);
        QVERIFY(modelo.rows().at(1).toMap().value(QStringLiteral("inDiscover")).toBool());
    }
};

ILHA_SYSTEM_DBUS_TEST_MAIN(TesteAtualizacoes)
#include "teste_atualizacoes.moc"
