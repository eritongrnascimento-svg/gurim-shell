// A bandeja na cena: os ícones dos aplicativos como o grupo da bandeja do mod
// (PillGroup::Tray = 1, no entalhe da direita por padrão), contra a fonte simulada.
#include "aplicativo/options_binding.h"
#include "aplicativo/tray_binding.h"
#include "apoio/fake_tray_source.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "modelo/island_model.h"

#include <QFile>
#include <QTemporaryDir>

class TesteBandeja : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;

    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        FakeTraySource bandeja;
        explicit Ilha(const QString &arquivo) : opcoes(arquivo, padroesDoMod())
        {
            bindOptions(opcoes, modelo);
            bindTraySource(bandeja, modelo);
            opcao("islandNetwork", 0); // sem a fonte da Central
        }
        void opcao(const char *chave, const QVariant &valor) { opcoes.setValue(QLatin1String(chave), valor); }
        TrayModel *m() { return modelo.tray(); }
        // Os fixados, na pílula, e os outros, que abrem de "⋯".
        static QStringList nomesDe(const QVariantList &lista)
        {
            QStringList out;
            for (const QVariant &i : lista)
                out << i.toMap().value(QStringLiteral("name")).toString();
            return out;
        }
        QStringList nomes() { return nomesDe(m()->items()); }
        QStringList outros() { return nomesDe(m()->more()); }
        QString guardado(const char *chave) { return opcoes.value(QLatin1String(chave)).toString(); }
        QString icone(int i) { return m()->items().value(i).toMap().value(QStringLiteral("icon")).toString(); }
    };
    QString arquivoNovo()
    {
        const QString arquivo = m_pasta.filePath(QStringLiteral("ilharc"));
        QFile::remove(arquivo);
        return arquivo;
    }

private slots:
    void osIconesDosAplicativosEntramNaPilulaComoOGrupoDaBandeja()
    {
        Ilha ilha(arquivoNovo());
        QVERIFY(!ilha.m()->itemShown());
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock"}));
        ilha.opcao("trayPinned", QStringLiteral("um\ndois"));
        ilha.bandeja.set({FakeTraySource::item(QStringLiteral("um")), FakeTraySource::item(QStringLiteral("dois"))});
        QVERIFY(ilha.m()->itemShown());
        QCOMPARE(ilha.nomes(), (QStringList{"Aplicativo um", "Aplicativo dois"}));
        // Grupo 1 da ordem do mod: antes do relógio (5).
        QCOMPARE(ilha.modelo.items(), (QStringList{"tray", "clock"}));
        ilha.opcao("islandOrder", QStringLiteral("51"));
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock", "tray"}));
        ilha.bandeja.set({});
        QVERIFY(!ilha.m()->itemShown());
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock"}));
    }

    // Como na bandeja do painel do Plasma: o aplicativo em segundo plano (Passive) fica fora.
    void oAplicativoPassivoFicaForaDaPilula()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("trayPinned", QStringLiteral("um\ndois"));
        ilha.bandeja.set({FakeTraySource::item(QStringLiteral("um"), TrayItem::Passive),
                          FakeTraySource::item(QStringLiteral("dois"), TrayItem::NeedsAttention)});
        QCOMPARE(ilha.nomes(), (QStringList{"Aplicativo dois"}));
        ilha.bandeja.set({FakeTraySource::item(QStringLiteral("um"), TrayItem::Passive)});
        QVERIFY(!ilha.m()->itemShown());
    }

    void aOpcaoTiraABandejaDaPilula()
    {
        Ilha ilha(arquivoNovo());
        ilha.bandeja.set({FakeTraySource::item(QStringLiteral("um"))});
        ilha.opcao("islandTray", 0);
        QVERIFY(!ilha.m()->itemShown());
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock"}));
        ilha.opcao("islandTray", 1);
        QCOMPARE(ilha.modelo.items(), (QStringList{"tray", "clock"}));
    }

    // Com entalhes, a bandeja fica no da direita (mod: DefaultNotchSide).
    void comEntalhesABandejaFicaNoDaDireita()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("islandPillNotches", 3);
        ilha.bandeja.set({FakeTraySource::item(QStringLiteral("um"))});
        QCOMPARE(ilha.modelo.notch(2)->items(), (QStringList{"tray"}));
        QVERIFY(!ilha.modelo.notch(2)->empty());
        QVERIFY(!ilha.modelo.notch(0)->items().contains(QStringLiteral("tray")));
    }

    // O ícone muda de endereço quando muda, para o desenho buscá-lo de novo.
    void oIconeQueMudaGanhaOutroEndereco()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("trayPinned", QStringLiteral("um"));
        ilha.bandeja.set({FakeTraySource::item(QStringLiteral("um"))});
        const QString antes = ilha.icone(0);
        QVERIFY(antes.startsWith(QLatin1String("image://bandeja/")));
        QCOMPARE(ilha.m()->icon(QStringLiteral("um")).pixel(0, 0), qRgb(255, 0, 0));
        ilha.bandeja.set({FakeTraySource::item(QStringLiteral("um"), TrayItem::Active, qRgb(0, 255, 0))});
        QVERIFY(ilha.icone(0) != antes);
        QCOMPARE(ilha.m()->icon(QStringLiteral("um")).pixel(0, 0), qRgb(0, 255, 0));
        QVERIFY(ilha.m()->icon(QStringLiteral("nenhum")).isNull());
    }

    void osGestosVaoAoAplicativo()
    {
        Ilha ilha(arquivoNovo());
        ilha.bandeja.set({FakeTraySource::item(QStringLiteral("um"))});
        ilha.m()->activate(QStringLiteral("um"), 10, 20);
        // A roda: cada eixo à parte, e um eixo parado não é enviado (Plasma: kmix).
        ilha.m()->wheel(QStringLiteral("um"), 0, -120);
        ilha.m()->wheel(QStringLiteral("um"), 120, 0);
        ilha.m()->wheel(QStringLiteral("um"), 0, 0);
        QCOMPARE(ilha.bandeja.writes, (QStringList{"ativar um 10 20", "rolar um -120 vertical",
                                                  "rolar um 120 horizontal"}));
    }

    // Sem nada fixado, todos abrem de "⋯" e o grupo continua na pílula (mod: g_trayPinned).
    void semFixadosTodosFicamForaDaPilula()
    {
        Ilha ilha(arquivoNovo());
        ilha.bandeja.set({FakeTraySource::item(QStringLiteral("um")), FakeTraySource::item(QStringLiteral("dois"))});
        QVERIFY(ilha.m()->itemShown());
        QCOMPARE(ilha.modelo.items(), (QStringList{"tray", "clock"}));
        QCOMPARE(ilha.nomes(), QStringList());
        QCOMPARE(ilha.outros(), (QStringList{"Aplicativo um", "Aplicativo dois"}));
    }

    // Fixar (o botão do meio ou o alfinete) leva o ícone à pílula e o tira de novo; os
    // fixados ficam gravados na chave do mod, um Id por linha.
    void fixarLevaOIconeAPilulaEFicaGravado()
    {
        const QString arquivo = arquivoNovo();
        {
            Ilha ilha(arquivo);
            ilha.bandeja.set({FakeTraySource::item(QStringLiteral("um")), FakeTraySource::item(QStringLiteral("dois"))});
            ilha.m()->togglePin(QStringLiteral("dois"));
            ilha.m()->togglePin(QStringLiteral("um"));
            QCOMPARE(ilha.nomes(), (QStringList{"Aplicativo um", "Aplicativo dois"}));
            QCOMPARE(ilha.outros(), QStringList());
            QCOMPARE(ilha.guardado("trayPinned"), QStringLiteral("dois\num"));
            ilha.m()->togglePin(QStringLiteral("dois"));
            QCOMPARE(ilha.nomes(), QStringList{"Aplicativo um"});
            QCOMPARE(ilha.outros(), QStringList{"Aplicativo dois"});
            QCOMPARE(ilha.guardado("trayPinned"), QStringLiteral("um"));
            ilha.m()->togglePin(QStringLiteral("nenhum")); // nada
            QCOMPARE(ilha.guardado("trayPinned"), QStringLiteral("um"));
            QCOMPARE(ilha.bandeja.writes, QStringList()); // fixar não chama o aplicativo
        }
        // De volta, o fixado continua, mesmo que o aplicativo chegue depois.
        Ilha ilha(arquivo);
        QCOMPARE(ilha.guardado("trayPinned"), QStringLiteral("um"));
        ilha.bandeja.set({FakeTraySource::item(QStringLiteral("dois")), FakeTraySource::item(QStringLiteral("um"))});
        QCOMPARE(ilha.nomes(), QStringList{"Aplicativo um"});
    }

    // A chave é o Id do aplicativo, não o nome no barramento, que muda a cada vez.
    void aChaveDeFixarEOIdDoAplicativo()
    {
        Ilha ilha(arquivoNovo());
        TrayItem item = FakeTraySource::item(QStringLiteral(":1.42/StatusNotifierItem"));
        item.key = QStringLiteral("nextcloud");
        ilha.bandeja.set({item});
        ilha.m()->togglePin(item.id);
        QCOMPARE(ilha.guardado("trayPinned"), QStringLiteral("nextcloud"));
        item.id = QStringLiteral(":1.77/StatusNotifierItem");
        ilha.bandeja.set({item});
        QCOMPARE(ilha.nomes(), QStringList{item.title});
    }

    static QList<TrayItem> muitos(int n)
    {
        QList<TrayItem> items;
        for (int i = 1; i <= n; ++i)
            items << FakeTraySource::item(QStringLiteral("a%1").arg(i, 2, 10, QLatin1Char('0')));
        return items;
    }
    static QStringList nomesDe(int de, int ate)
    {
        QStringList out;
        for (int i = de; i <= ate; ++i)
            out << QStringLiteral("Aplicativo a%1").arg(i, 2, 10, QLatin1Char('0'));
        return out;
    }

    // Estilo "Na pílula" (o padrão): "⋯" abre os outros de lado, doze por vez (trayListIsland),
    // e a roda sobre eles rola a lista em vez de ir ao aplicativo (mod: ScrollTrayList).
    void oMaisAbreOsOutrosNaPilulaDozePorVezERolaComARoda()
    {
        Ilha ilha(arquivoNovo());
        ilha.bandeja.set(muitos(14));
        QVERIFY(!ilha.m()->listOpen());
        QCOMPARE(ilha.m()->openMore().size(), 0);
        ilha.m()->clickMore(10);
        QVERIFY(ilha.m()->listOpen());
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QCOMPARE(Ilha::nomesDe(ilha.m()->openMore()), nomesDe(1, 12));
        // Um degrau da roda para baixo: dois ícones adiante, até o fim.
        QVERIFY(ilha.m()->wheelList(-120));
        QCOMPARE(Ilha::nomesDe(ilha.m()->openMore()), nomesDe(3, 14));
        QVERIFY(ilha.m()->wheelList(-120));
        QCOMPARE(Ilha::nomesDe(ilha.m()->openMore()), nomesDe(3, 14));
        QVERIFY(ilha.m()->wheelList(120));
        QCOMPARE(Ilha::nomesDe(ilha.m()->openMore()), nomesDe(1, 12));
        QCOMPARE(ilha.bandeja.writes, QStringList());
        // O clique em um deles vai ao aplicativo e fecha a lista.
        ilha.m()->activate(QStringLiteral("a05"), 1, 2);
        QCOMPARE(ilha.bandeja.writes, QStringList{"ativar a05 1 2"});
        QVERIFY(!ilha.m()->listOpen());
        // "Manter a lista aberta".
        ilha.opcao("trayKeepOpen", 1);
        ilha.m()->clickMore(10);
        ilha.m()->activate(QStringLiteral("a05"), 1, 2);
        QVERIFY(ilha.m()->listOpen());
        ilha.m()->clickMore(10);
        QVERIFY(!ilha.m()->listOpen());
        // Quantos por vez é uma opção; sem passar do limite, a roda não rola nada.
        ilha.opcao("trayListIsland", 4);
        ilha.m()->clickMore(10);
        QCOMPARE(Ilha::nomesDe(ilha.m()->openMore()), nomesDe(1, 4));
        ilha.bandeja.set(muitos(3));
        QVERIFY(!ilha.m()->wheelList(-120));
    }

    // Os estilos Grade e Com nomes: os outros abrem em um painel sob a pílula; o número de
    // colunas da grade é uma opção.
    void aGradeEAListaComNomesAbremEmUmPainel()
    {
        Ilha ilha(arquivoNovo());
        ilha.bandeja.set(muitos(3));
        ilha.opcao("islandTrayStyle", 1);
        QCOMPARE(ilha.m()->style(), 1);
        QCOMPARE(ilha.m()->columns(), 6);
        ilha.opcao("islandTrayColumns", 8);
        QCOMPARE(ilha.m()->columns(), 8);
        ilha.m()->clickMore(33);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("trayList"));
        QCOMPARE(ilha.modelo.panelAnchor(), 33.0);
        QVERIFY(!ilha.m()->listOpen()); // nada abre na pílula
        ilha.m()->clickMore(33);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        ilha.opcao("islandTrayStyle", 2);
        ilha.m()->clickMore(33);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("trayList"));
        ilha.m()->activate(QStringLiteral("a02"), 1, 2);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QCOMPARE(ilha.bandeja.writes, QStringList{"ativar a02 1 2"});
    }

    // O alfinete aparece depois de dois segundos com o mouse sobre o mesmo ícone (mod: kPinDelayMs).
    void oAlfineteApareceDepoisDeDoisSegundos()
    {
        Ilha ilha(arquivoNovo());
        ilha.bandeja.set(muitos(2));
        ilha.m()->hoverIcon(QStringLiteral("a01"));
        ilha.modelo.advanceTime(1.9);
        QCOMPARE(ilha.m()->pinShown(), QString());
        ilha.modelo.advanceTime(0.1);
        QCOMPARE(ilha.m()->pinShown(), QStringLiteral("a01"));
        ilha.m()->hoverIcon(QStringLiteral("a02"));
        QCOMPARE(ilha.m()->pinShown(), QString());
        ilha.modelo.advanceTime(2);
        QCOMPARE(ilha.m()->pinShown(), QStringLiteral("a02"));
        ilha.m()->hoverIcon(QString());
        ilha.modelo.advanceTime(3);
        QCOMPARE(ilha.m()->pinShown(), QString());
    }

    // Arrastar: antes de outro ícone, ou no fim, na pílula (fixa) ou na lista (solta). A ordem
    // fica gravada, também a dos aplicativos que não estão abertos agora.
    void arrastarReordenaEntreAPilulaEALista()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcao("trayPinned", QStringLiteral("a01\na02"));
        ilha.bandeja.set(muitos(4));
        QCOMPARE(ilha.nomes(), nomesDe(1, 2));
        ilha.m()->move(QStringLiteral("a02"), QStringLiteral("a01"), true);
        QCOMPARE(ilha.nomes(), (QStringList{"Aplicativo a02", "Aplicativo a01"}));
        QCOMPARE(ilha.guardado("trayOrder"), QStringLiteral("a02\na01\na03\na04"));
        // Da lista para a pílula, no fim; e de volta, antes de outro da lista.
        ilha.m()->move(QStringLiteral("a04"), QString(), true);
        QCOMPARE(ilha.nomes(), (QStringList{"Aplicativo a02", "Aplicativo a01", "Aplicativo a04"}));
        QCOMPARE(ilha.outros(), QStringList{"Aplicativo a03"});
        QCOMPARE(ilha.guardado("trayPinned"), QStringLiteral("a01\na02\na04"));
        ilha.m()->move(QStringLiteral("a01"), QStringLiteral("a03"), false);
        QCOMPARE(ilha.nomes(), (QStringList{"Aplicativo a02", "Aplicativo a04"}));
        QCOMPARE(ilha.outros(), (QStringList{"Aplicativo a01", "Aplicativo a03"}));
        // Um aplicativo fechado guarda o lugar dele.
        ilha.bandeja.set(muitos(4).mid(1));
        ilha.m()->move(QStringLiteral("a03"), QString(), false);
        QVERIFY(ilha.guardado("trayOrder").split(QLatin1Char('\n')).contains(QStringLiteral("a01")));
        ilha.bandeja.set(muitos(4));
        QCOMPARE(ilha.outros(), (QStringList{"Aplicativo a01", "Aplicativo a03"}));
        QCOMPARE(ilha.bandeja.writes, QStringList());
    }

    static QStringList rotulos(const QVariantList &menu)
    {
        QStringList out;
        for (const QVariant &e : menu)
            out << e.toMap().value(QStringLiteral("label")).toString();
        return out;
    }
    static TrayItem comMenu(const QString &id, bool itemIsMenu = false)
    {
        TrayItem item = FakeTraySource::item(id);
        item.hasMenu = true;
        item.itemIsMenu = itemIsMenu;
        return item;
    }
    void menuSimulado(Ilha &ilha)
    {
        TrayMenuEntry mais = FakeTraySource::entry(20, QStringLiteral("Mais"));
        mais.submenu = true;
        mais.children = {FakeTraySource::entry(21, QStringLiteral("Dentro"))};
        TrayMenuEntry linha;
        linha.id = 2;
        linha.separator = true;
        ilha.bandeja.menus.insert(QStringLiteral("um"),
                                  {FakeTraySource::entry(1, QStringLiteral("Abrir")), linha,
                                   FakeTraySource::entry(3, QStringLiteral("Desativado"), false), mais,
                                   FakeTraySource::entry(30, QStringLiteral("Sair"))});
    }

    // O clique direito abre o menu do aplicativo em um painel sob o ícone.
    void oCliqueDireitoAbreOMenuDoAplicativo()
    {
        Ilha ilha(arquivoNovo());
        menuSimulado(ilha);
        ilha.bandeja.set({comMenu(QStringLiteral("um"))});
        ilha.m()->contextClick(QStringLiteral("um"), 10, 20, 42);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("trayMenu"));
        QCOMPARE(ilha.modelo.panelAnchor(), 42.0);
        QCOMPARE(rotulos(ilha.m()->menu()), (QStringList{"Abrir", "", "Desativado", "Mais", "Sair"}));
        QCOMPARE(ilha.m()->menuDepth(), 0);
        // Desativado e separador não fazem nada.
        ilha.m()->clickMenuEntry(3);
        ilha.m()->clickMenuEntry(2);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("trayMenu"));
        // O submenu abre no lugar, pedido ao aplicativo; a volta sobe um nível.
        ilha.m()->clickMenuEntry(20);
        QCOMPARE(rotulos(ilha.m()->menu()), QStringList{"Dentro"});
        QCOMPARE(ilha.m()->menuDepth(), 1);
        QCOMPARE(ilha.m()->menuTitle(), QStringLiteral("Mais"));
        ilha.m()->menuBack();
        QCOMPARE(ilha.m()->menuDepth(), 0);
        QCOMPARE(ilha.m()->menuTitle(), QStringLiteral("Aplicativo um"));
        ilha.m()->clickMenuEntry(30);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QCOMPARE(ilha.bandeja.writes,
                 (QStringList{"menu um 0", "menu um 20", "escolher um 30", "fechar menu"}));
    }

    void fecharOPainelFechaOMenuEOAplicativoQueSaiFechaOPainel()
    {
        Ilha ilha(arquivoNovo());
        menuSimulado(ilha);
        ilha.bandeja.set({comMenu(QStringLiteral("um"))});
        ilha.m()->contextClick(QStringLiteral("um"), 10, 20, 42);
        ilha.modelo.closePanel();
        QCOMPARE(ilha.bandeja.writes, (QStringList{"menu um 0", "fechar menu"}));
        ilha.m()->contextClick(QStringLiteral("um"), 10, 20, 42);
        ilha.bandeja.set({});
        QCOMPARE(ilha.modelo.openPanel(), QString());
    }

    // Sem menu, o pedido vai ao aplicativo; o que é só menu (ItemIsMenu) o abre no clique.
    void semMenuOPedidoVaiAoAplicativoEOItemQueEMenuAbreNoClique()
    {
        Ilha ilha(arquivoNovo());
        menuSimulado(ilha);
        ilha.bandeja.set({FakeTraySource::item(QStringLiteral("dois")), comMenu(QStringLiteral("um"), true)});
        ilha.m()->contextClick(QStringLiteral("dois"), 5, 6, 0);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        ilha.m()->activate(QStringLiteral("um"), 10, 20, 30);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("trayMenu"));
        QCOMPARE(ilha.bandeja.writes, (QStringList{"contexto dois 5 6", "menu um 0"}));
    }

    void semGestoNenhumAplicativoEChamado()
    {
        Ilha ilha(arquivoNovo());
        ilha.bandeja.set({FakeTraySource::item(QStringLiteral("um"))});
        ilha.bandeja.set({FakeTraySource::item(QStringLiteral("um"), TrayItem::NeedsAttention)});
        ilha.modelo.advanceTime(3);
        ilha.bandeja.set({});
        QCOMPARE(ilha.bandeja.writes, QStringList());
    }
};

ILHA_TEST_MAIN(TesteBandeja)
#include "teste_bandeja.moc"
