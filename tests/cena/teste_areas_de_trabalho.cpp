// As áreas de trabalho virtuais na ilha (mod: VirtualDesktops, DesktopsJob, DesktopRenameRequest e
// DesktopsPanel, 65561-66231; o item dos pontos, 105776; o aviso, 114632 e 67669): os pontos na
// pílula só com a opção e alguma área, a roda que troca de uma em uma, o painel com trocar, renomear,
// fechar, criar e a visão de tarefas, e o aviso de uma área trocada. Contra um VirtualDesktopManager
// simulado no barramento privado: nenhuma área de verdade é trocada, criada, fechada nem renomeada.
#include "../adaptadores/fake_kwin_desktops.h"
#include "aplicativo/desktops_binding.h"
#include "aplicativo/options_binding.h"
#include "aplicativo/window_state_binding.h"
#include "apoio/fake_window_state.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "modelo/island_model.h"

#include <QSignalSpy>
#include <QTemporaryDir>

class TesteAreasDeTrabalho : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        KwinDesktops fonte{QDBusConnection::sessionBus()};
        Ilha(const QString &arquivo, int pontos = 1, int aviso = 1, bool principal = true)
            : opcoes(arquivo, padroesDoMod())
        {
            opcoes.setValue(QStringLiteral("islandNetwork"), 0);
            opcoes.setValue(QStringLiteral("islandVolume"), 0);
            opcoes.setValue(QStringLiteral("islandDesktops"), pontos);
            opcoes.setValue(QStringLiteral("islandStatusNotices"), 1);
            opcoes.setValue(QStringLiteral("islandNoticeDesktop"), aviso);
            bindOptions(opcoes, modelo);
            bindDesktops(fonte, opcoes, modelo, principal);
        }
        bool temItem() { return modelo.items().contains(QStringLiteral("desktops")); }
        DesktopsModel *areas() { return modelo.desktops(); }
        QVariantMap linha(int i) { return areas()->rows().value(i).toMap(); }
    };
    QString arquivoNovo()
    {
        static int n = 0;
        return m_pasta.filePath(QStringLiteral("ilharc%1").arg(++n));
    }

private slots:
    // Mod 105778: os pontos vêm com a opção (desligada de saída, 120900) e alguma área.
    void osPontosSoExistemComAOpcaoEComAlgumaArea()
    {
        FakeKwinDesktops kwin;
        Ilha desligada(arquivoNovo(), 0);
        QTRY_COMPARE(desligada.areas()->count(), 3);
        QVERIFY(!desligada.temItem());
        desligada.opcoes.setValue(QStringLiteral("islandDesktops"), 1);
        QVERIFY(desligada.temItem());
        desligada.opcoes.setValue(QStringLiteral("islandDesktops"), 0);
        QVERIFY(!desligada.temItem());
    }

    // Mod 110948: sem os pontos e sem o aviso, nada é lido; qualquer um dos dois liga a leitura.
    void semAsOpcoesNadaELido()
    {
        FakeKwinDesktops kwin;
        Ilha ilha(arquivoNovo(), 0, 0);
        QTest::qWait(150);
        QVERIFY(!kwin.calls.contains(QStringLiteral("/VirtualDesktopManager org.freedesktop.DBus.Properties.GetAll")));
        QVERIFY(!ilha.fonte.watching());
        QCOMPARE(ilha.areas()->count(), 0);
        ilha.opcoes.setValue(QStringLiteral("islandNoticeDesktop"), 1);
        QTRY_COMPARE(ilha.areas()->count(), 3);
        QVERIFY(!ilha.temItem());
        ilha.opcoes.setValue(QStringLiteral("islandNoticeDesktop"), 0);
        QCOMPARE(ilha.areas()->count(), 0);
        ilha.opcoes.setValue(QStringLiteral("islandDesktops"), 1);
        QTRY_VERIFY(ilha.temItem());
    }

    // Sem o KWin, nenhuma área e nenhum ponto; com ele, a atual, o número e o nome dela (a dica, 110704).
    void semOKwinNaoHaPontos()
    {
        Ilha ilha(arquivoNovo());
        QTest::qWait(150);
        QCOMPARE(ilha.areas()->count(), 0);
        QVERIFY(!ilha.temItem());
        FakeKwinDesktops kwin;
        QTRY_VERIFY(ilha.temItem());
        QCOMPARE(ilha.areas()->count(), 3);
        QCOMPARE(ilha.areas()->current(), 0);
        QCOMPARE(ilha.areas()->currentName(), QStringLiteral("Área de trabalho 1"));
        kwin.trocaPara(kwin.idDe(1));
        QTRY_COMPARE(ilha.areas()->currentName(), QStringLiteral("Trabalho"));
    }

    // Mod 119975: a roda troca de uma em uma, para baixo a próxima e para cima a anterior, sem passar das pontas.
    void aRodaTrocaDeUmaEmUmaSemPassarDasPontas()
    {
        FakeKwinDesktops kwin;
        Ilha ilha(arquivoNovo());
        QTRY_COMPARE(ilha.areas()->count(), 3);
        ilha.areas()->step(-1);
        QTest::qWait(100);
        QCOMPARE(ilha.areas()->current(), 0);
        QVERIFY(!kwin.calls.contains(QStringLiteral("/VirtualDesktopManager org.freedesktop.DBus.Properties.Set")));
        ilha.areas()->step(1);
        QTRY_COMPARE(ilha.areas()->current(), 1);
        // Dois dentes seguidos, antes de o KWin responder: contam a partir do pedido.
        ilha.areas()->step(1);
        ilha.areas()->step(1);
        QTRY_COMPARE(ilha.areas()->current(), 2);
        ilha.areas()->step(1);
        QTest::qWait(100);
        QCOMPARE(ilha.areas()->current(), 2);
        ilha.areas()->step(-1);
        QTRY_COMPARE(ilha.areas()->current(), 1);
    }

    // Mod 118600: o clique abre a lista (também pelo mouse parado, 118075), com as áreas; as sem nome
    // levam "Área de trabalho N" (65617).
    void oPainelListaAsAreas()
    {
        FakeKwinDesktops kwin;
        Ilha ilha(arquivoNovo());
        QTRY_COMPARE(ilha.areas()->count(), 3);
        ilha.modelo.clickItem(QStringLiteral("desktops"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("desktops"));
        QCOMPARE(ilha.linha(0).value(QStringLiteral("text")).toString(), QStringLiteral("Área de trabalho 1"));
        QCOMPARE(ilha.linha(0).value(QStringLiteral("name")).toString(), QString());
        QVERIFY(ilha.linha(0).value(QStringLiteral("current")).toBool());
        QCOMPARE(ilha.linha(1).value(QStringLiteral("text")).toString(), QStringLiteral("Trabalho"));
        QCOMPARE(ilha.linha(2).value(QStringLiteral("text")).toString(), QStringLiteral("Área de trabalho 3"));
        QVERIFY(!ilha.linha(2).value(QStringLiteral("current")).toBool());
        ilha.modelo.closePanel();
        // Sem a opção, o clique não abre nada.
        ilha.opcoes.setValue(QStringLiteral("islandDesktops"), 0);
        ilha.modelo.clickItem(QStringLiteral("desktops"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QString());
    }

    // Mod 66026: o clique numa linha vai à área e fecha a lista; na atual, só fecha.
    void clicarNaLinhaVaiAAreaEFechaALista()
    {
        FakeKwinDesktops kwin;
        Ilha ilha(arquivoNovo());
        QTRY_COMPARE(ilha.areas()->count(), 3);
        ilha.modelo.clickItem(QStringLiteral("desktops"), 10);
        ilha.areas()->activate(2);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QTRY_COMPARE(ilha.areas()->current(), 2);
        QCOMPARE(kwin.property(kGerente, kInterfaceDoGerente, QStringLiteral("current")).toString(), kwin.idDe(2));
        kwin.calls.clear();
        ilha.modelo.clickItem(QStringLiteral("desktops"), 10);
        ilha.areas()->activate(2);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QTest::qWait(100);
        QVERIFY(kwin.calls.isEmpty());
    }

    // Mod 118613 (issue 86): a bolinha de uma área no item do mosaico leva a ela, pela mesma fonte do
    // painel das áreas; a mostrada não pede nada.
    void aBolinhaDoMosaicoVaiAAreaPeloKWin()
    {
        FakeKwinDesktops kwin;
        Ilha ilha(arquivoNovo());
        QTRY_COMPARE(ilha.areas()->count(), 3);
        bindTilingDesktops(ilha.fonte, ilha.modelo);
        FakeWindowState janelas;
        WindowStateBinding ligacao(janelas, ilha.modelo);
        const QRect tela(0, 0, 1920, 1080);
        ligacao.setIslandPlace(tela, QRect(860, 6, 200, 30));
        ilha.opcoes.setValue(QStringLiteral("islandKomorebiLayout"), 1);
        TilingMonitor monitor;
        monitor.screen = QStringLiteral("DP-1");
        monitor.geometry = tela;
        monitor.layout = QStringLiteral("Grid");
        monitor.current = kwin.idDe(0);
        for (int i = 0; i < 3; ++i)
            monitor.desktops.append({kwin.idDe(i), QString(), true});
        janelas.setTilingMonitors({monitor});
        kwin.calls.clear();
        ilha.modelo.clickItem(QStringLiteral("tilingDot:0"), 10);
        QTest::qWait(100);
        QVERIFY(kwin.calls.isEmpty());
        ilha.modelo.clickItem(QStringLiteral("tilingDot:2"), 10);
        QTRY_COMPARE(kwin.property(kGerente, kInterfaceDoGerente, QStringLiteral("current")).toString(), kwin.idDe(2));
    }

    // Mod 66011-66030: o "x" fecha a área (não a última), "Nova área de trabalho" cria e a visão de
    // tarefas abre a Visão geral; cada um fecha a lista.
    void fecharCriarEVisaoDeTarefas()
    {
        FakeKwinDesktops kwin;
        Ilha ilha(arquivoNovo());
        QTRY_COMPARE(ilha.areas()->count(), 3);
        ilha.modelo.clickItem(QStringLiteral("desktops"), 10);
        QVERIFY(ilha.areas()->canRemove());
        ilha.areas()->remove(1);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QTRY_COMPARE(ilha.areas()->count(), 2);
        QCOMPARE(ilha.areas()->current(), 0); // a atual não mudou
        ilha.modelo.clickItem(QStringLiteral("desktops"), 10);
        ilha.areas()->create();
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QTRY_COMPARE(ilha.areas()->count(), 3);
        ilha.modelo.clickItem(QStringLiteral("desktops"), 10);
        ilha.areas()->showOverview();
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QTRY_VERIFY(!kwin.atalhos.isEmpty());
        // A última não fecha (mod: CanRemove, 66224).
        ilha.areas()->remove(0);
        QTRY_COMPARE(ilha.areas()->count(), 2);
        ilha.areas()->remove(0);
        QTRY_COMPARE(ilha.areas()->count(), 1);
        QVERIFY(!ilha.areas()->canRemove());
        ilha.areas()->remove(0);
        QTest::qWait(100);
        QCOMPARE(ilha.areas()->count(), 1);
    }

    // Mod 66121 e 65806: o nome digitado sai sem espaços nas pontas e até 64 caracteres; o que não
    // muda o nome não pede nada; o vazio volta ao padrão.
    void renomearLimpaONomeENaoPedeSeNaoMudou()
    {
        FakeKwinDesktops kwin;
        Ilha ilha(arquivoNovo());
        QTRY_COMPARE(ilha.areas()->count(), 3);
        QCOMPARE(DesktopsModel::cleanName(QStringLiteral(" \t Casa \t ")), QStringLiteral("Casa"));
        QCOMPARE(DesktopsModel::cleanName(QStringLiteral("   ")), QString());
        QCOMPARE(DesktopsModel::cleanName(QString(80, u'a')).size(), 64);
        QCOMPARE(DesktopsModel::cleanName(QString(63, u'a') + QStringLiteral(" b")), QString(63, u'a'));
        ilha.areas()->rename(1, QStringLiteral("Trabalho"));
        ilha.areas()->rename(0, QStringLiteral("   "));
        QTest::qWait(100);
        QVERIFY(!kwin.calls.contains(QStringLiteral("/VirtualDesktopManager org.kde.KWin.VirtualDesktopManager.setDesktopName")));
        ilha.areas()->rename(0, QStringLiteral("  Casa  "));
        QTRY_COMPARE(ilha.linha(0).value(QStringLiteral("text")).toString(), QStringLiteral("Casa"));
        QCOMPARE(kwin.areas.at(0).name, QStringLiteral("Casa"));
        ilha.areas()->rename(0, QString());
        QTRY_COMPARE(ilha.linha(0).value(QStringLiteral("text")).toString(), QStringLiteral("Área de trabalho 1"));
    }

    // Mod 67669 e 114632: a área trocada dá um aviso com o número sobre o nome dela, ou o lugar entre as
    // outras; a primeira leitura só anota; com a chave desligada, ou fora da ilha principal, nada.
    void oAvisoAoTrocar()
    {
        FakeKwinDesktops kwin;
        Ilha ilha(arquivoNovo());
        QTRY_COMPARE(ilha.areas()->count(), 3);
        QVERIFY(!ilha.modelo.notifications()->bannerShown());
        kwin.trocaPara(kwin.idDe(1));
        QTRY_VERIFY(ilha.modelo.notifications()->bannerShown());
        QVariantMap aviso = ilha.modelo.notifications()->banner();
        QCOMPARE(aviso.value(QStringLiteral("summary")).toString(), QStringLiteral("Área de trabalho 2"));
        QCOMPARE(aviso.value(QStringLiteral("body")).toString(), QStringLiteral("Trabalho"));
        QCOMPARE(aviso.value(QStringLiteral("glyph")).toString(), QStringLiteral("desktop"));
        // Fica 1,5 s (kDesktopNoticeMs, 65629).
        ilha.modelo.notifications()->advance(1.4);
        QVERIFY(ilha.modelo.notifications()->bannerShown());
        ilha.modelo.notifications()->advance(0.2);
        QVERIFY(!ilha.modelo.notifications()->bannerShown());
        // Sem nome: o lugar entre as outras.
        kwin.trocaPara(kwin.idDe(2));
        QTRY_VERIFY(ilha.modelo.notifications()->bannerShown());
        aviso = ilha.modelo.notifications()->banner();
        QCOMPARE(aviso.value(QStringLiteral("summary")).toString(), QStringLiteral("Área de trabalho 3"));
        QCOMPARE(aviso.value(QStringLiteral("body")).toString(), QStringLiteral("3 / 3"));
    }

    // Mod 114634: uma área fechada antes da atual só muda o número dela; o ID é o mesmo, e não avisa.
    void umaAreaFechadaAntesDaAtualNaoAvisa()
    {
        FakeKwinDesktops kwin;
        Ilha ilha(arquivoNovo());
        QTRY_COMPARE(ilha.areas()->count(), 3);
        kwin.trocaPara(kwin.idDe(2));
        QTRY_VERIFY(ilha.modelo.notifications()->bannerShown());
        ilha.modelo.notifications()->advance(2);
        QVERIFY(!ilha.modelo.notifications()->bannerShown());
        ilha.areas()->remove(0);
        QTRY_COMPARE(ilha.areas()->count(), 2);
        QCOMPARE(ilha.areas()->current(), 1);
        QTest::qWait(100);
        QVERIFY(!ilha.modelo.notifications()->bannerShown());
    }

    void semAChaveOuForaDaPrincipalNaoAvisa()
    {
        FakeKwinDesktops kwin;
        Ilha sem(arquivoNovo(), 1, 0);
        Ilha outra(arquivoNovo(), 1, 1, false);
        QTRY_COMPARE(sem.areas()->count(), 3);
        QTRY_COMPARE(outra.areas()->count(), 3);
        kwin.trocaPara(kwin.idDe(1));
        QTRY_COMPARE(sem.areas()->current(), 1);
        QTRY_COMPARE(outra.areas()->current(), 1);
        QTest::qWait(100);
        QVERIFY(!sem.modelo.notifications()->bannerShown());
        QVERIFY(!outra.modelo.notifications()->bannerShown());
        // Ligada a chave, o que veio antes não conta: o aviso é da próxima troca.
        sem.opcoes.setValue(QStringLiteral("islandNoticeDesktop"), 1);
        kwin.trocaPara(kwin.idDe(2));
        QTRY_VERIFY(sem.modelo.notifications()->bannerShown());
    }

    // Decisão 0002: sem o KWin, as duas opções esmaecem com o motivo.
    void semOKwinAsOpcoesFicamEsmaecidas()
    {
        SettingsStore opcoes(arquivoNovo(), padroesDoMod());
        opcoes.setValue(QStringLiteral("islandStatusNotices"), 1); // sem a chave geral, o aviso esmaece por ela
        OptionsCatalog catalogo(&opcoes);
        KwinDesktops fonte(QDBusConnection::sessionBus());
        bindDesktopsOptions(fonte, catalogo);
        QTest::qWait(100);
        for (const char *id : {"pref:Desktops", "pref:NoticeDesktop"}) {
            QVERIFY(catalogo.state(QString::fromLatin1(id)).value(QStringLiteral("dimmed")).toBool());
            QVERIFY(!catalogo.state(QString::fromLatin1(id)).value(QStringLiteral("reason")).toString().isEmpty());
        }
        FakeKwinDesktops kwin;
        QTRY_VERIFY(!catalogo.state(QStringLiteral("pref:Desktops")).value(QStringLiteral("dimmed")).toBool());
        QVERIFY(!catalogo.state(QStringLiteral("pref:NoticeDesktop")).value(QStringLiteral("dimmed")).toBool());
    }
};

ILHA_DBUS_TEST_MAIN(TesteAreasDeTrabalho)
#include "teste_areas_de_trabalho.moc"
