// A fonte da bandeja (StatusNotifierItem) contra um watcher e itens simulados em
// barramento privado. Nenhum teste fala com a bandeja de verdade.
#include "apoio/teste.h"
#include "fake_status_notifier.h"
#include "fontes/sni_tray_source.h"

#include <QCoreApplication>
#include <QDBusConnectionInterface>
#include <QDir>
#include <QTemporaryDir>

class TesteBandejaSni : public QObject {
    Q_OBJECT

    static QDBusConnectionInterface *barramento() { return QDBusConnection::sessionBus().interface(); }
    static TrayItem item(const SniTraySource &fonte, int i = 0) { return fonte.state().items.value(i); }
    static QRgb cor(const TrayItem &item)
    {
        return item.icon.isNull() ? 0 : item.icon.pixel(item.icon.width() / 2, item.icon.height() / 2);
    }

private slots:
    void initTestCase()
    {
        // O barramento privado começa sem watcher: nada aqui é o kded6 da sessão.
        QVERIFY(!barramento()->isServiceRegistered(FakeStatusNotifierWatcher::kName));
    }

    void aIlhaSeRegistraComoHospedeiraSemTomarOWatcher()
    {
        FakeStatusNotifierWatcher watcher;
        SniTraySource fonte(QDBusConnection::sessionBus());
        QCOMPARE(fonte.hostName(),
                 QStringLiteral("org.kde.StatusNotifierHost-%1").arg(QCoreApplication::applicationPid()));
        QTRY_COMPARE(watcher.hosts, QStringList{fonte.hostName()});
        QCOMPARE(barramento()->serviceOwner(fonte.hostName()).value(), QDBusConnection::sessionBus().baseService());
        // O watcher continua sendo o mesmo: a bandeja do Plasma segue com ele.
        QCOMPARE(barramento()->serviceOwner(FakeStatusNotifierWatcher::kName).value(), watcher.uniqueName());
    }

    void semWatcherNaoHaBandejaEONomeDeleFicaLivre()
    {
        SniTraySource fonte(QDBusConnection::sessionBus());
        QTest::qWait(100);
        QCOMPARE(fonte.state().items.size(), 0);
        QVERIFY(!barramento()->isServiceRegistered(FakeStatusNotifierWatcher::kName));
    }

    void oWatcherQueChegaDepoisRecebeAHospedeiraEOQueSaiLevaOsItens()
    {
        SniTraySource fonte(QDBusConnection::sessionBus());
        FakeStatusNotifierItem app(QStringLiteral("um"), QStringLiteral("org.kde.StatusNotifierItem-1-1"));
        auto *watcher = new FakeStatusNotifierWatcher;
        watcher->items = {app.key()};
        QTRY_COMPARE(watcher->hosts, QStringList{fonte.hostName()});
        QTRY_COMPARE(item(fonte).title, QStringLiteral("Aplicativo um"));
        delete watcher;
        QTRY_COMPARE(fonte.state().items.size(), 0);
        // De volta (o kded6 reiniciado): registra-se de novo e relê os itens.
        FakeStatusNotifierWatcher outro;
        outro.items = {app.key()};
        QTRY_COMPARE(outro.hosts, QStringList{fonte.hostName()});
        QTRY_COMPARE(fonte.state().items.size(), 1);
    }

    void osItensRegistradosAparecemComNomeEIconeEOsQueSaemSomem()
    {
        FakeStatusNotifierWatcher watcher;
        FakeStatusNotifierItem um(QStringLiteral("um"), QStringLiteral("org.kde.StatusNotifierItem-1-1"));
        watcher.items = {um.key()};
        SniTraySource fonte(QDBusConnection::sessionBus());
        QTRY_COMPARE(item(fonte).title, QStringLiteral("Aplicativo um"));
        QCOMPARE(item(fonte).id, QStringLiteral("org.kde.StatusNotifierItem-1-1/StatusNotifierItem"));
        QCOMPARE(item(fonte).status, TrayItem::Active);
        QCOMPARE(cor(item(fonte)), qRgb(255, 0, 0));

        // Só o nome único da conexão e outro caminho, como a libappindicator.
        FakeStatusNotifierItem dois(QStringLiteral("dois"), QString(), QStringLiteral("/org/ayatana/NotificationItem/dois"));
        dois.values.title.clear(); // sem Title, vale o Id
        watcher.add(dois.key());
        QTRY_COMPARE(item(fonte, 1).title, QStringLiteral("dois"));
        QCOMPARE(item(fonte, 1).id, dois.key());

        watcher.remove(um.key());
        QTRY_COMPARE(fonte.state().items.size(), 1);
        QCOMPARE(item(fonte).id, dois.key());
    }

    // Sem Title, como o painel do Plasma: o título da dica antes do Id (os apps do Electron
    // mandam Id "discord_status_icon_1" e a dica "Discord"). A chave guardada continua o Id.
    void semTitleValeOTituloDaDica()
    {
        FakeStatusNotifierWatcher watcher;
        FakeStatusNotifierItem app(QStringLiteral("discord_status_icon_1"), QStringLiteral("org.kde.StatusNotifierItem-7-1"));
        app.values.title.clear();
        app.values.toolTip.title = QStringLiteral("Discord");
        watcher.items = {app.key()};
        SniTraySource fonte(QDBusConnection::sessionBus());
        QTRY_COMPARE(item(fonte).title, QStringLiteral("Discord"));
        QCOMPARE(item(fonte).key, QStringLiteral("discord_status_icon_1"));
        app.setToolTipTitle(QStringLiteral("Discord - 3 mensagens"));
        QTRY_COMPARE(item(fonte).title, QStringLiteral("Discord - 3 mensagens"));
    }

    // Um item só aparece depois de lido: sem valores, nem um espaço vazio na pílula, nem um
    // passivo visto como ativo por um instante; o que não responde nunca aparece.
    void oItemSoApareceDepoisDeLido()
    {
        FakeStatusNotifierWatcher watcher;
        FakeStatusNotifierItem app(QStringLiteral("um"), QStringLiteral("org.kde.StatusNotifierItem-1-1"));
        app.values.status = QStringLiteral("Passive");
        watcher.items = {QStringLiteral("org.kde.StatusNotifierItem-9-9/StatusNotifierItem"), app.key()};
        SniTraySource fonte(QDBusConnection::sessionBus());
        QList<TrayItem> vistos;
        connect(&fonte, &TraySource::changed, this, [&] { vistos += fonte.state().items; });
        QTRY_COMPARE(fonte.state().items.size(), 1);
        QTest::qWait(100);
        QCOMPARE(fonte.state().items.size(), 1);
        for (const TrayItem &visto : std::as_const(vistos)) {
            QCOMPARE(visto.id, app.key());
            QCOMPARE(visto.status, TrayItem::Passive);
        }
    }

    void acompanhaONomeOIconeEOEstado()
    {
        FakeStatusNotifierWatcher watcher;
        FakeStatusNotifierItem app(QStringLiteral("um"), QStringLiteral("org.kde.StatusNotifierItem-1-1"));
        watcher.items = {app.key()};
        SniTraySource fonte(QDBusConnection::sessionBus());
        QTRY_COMPARE(cor(item(fonte)), qRgb(255, 0, 0));

        app.setTitle(QStringLiteral("Outro nome"));
        QTRY_COMPARE(item(fonte).title, QStringLiteral("Outro nome"));
        // Vários tamanhos: o maior.
        app.setIcon({FakeIconPixmap::filled(8, qRgb(0, 0, 255)), FakeIconPixmap::filled(32, qRgb(0, 255, 0))});
        QTRY_COMPARE(cor(item(fonte)), qRgb(0, 255, 0));
        QCOMPARE(item(fonte).icon.width(), 32);

        // Pedindo atenção, o ícone de atenção; sem ele, o de sempre.
        app.values.attentionIconPixmap = {FakeIconPixmap::filled(16, qRgb(0, 0, 255))};
        app.setStatus(QStringLiteral("NeedsAttention"));
        QTRY_COMPARE(item(fonte).status, TrayItem::NeedsAttention);
        QCOMPARE(cor(item(fonte)), qRgb(0, 0, 255));
        app.setStatus(QStringLiteral("Passive"));
        QTRY_COMPARE(item(fonte).status, TrayItem::Passive);
        QCOMPARE(cor(item(fonte)), qRgb(0, 255, 0));
    }

    // O ícone pelo nome, na pasta de ícones que o aplicativo indica (IconThemePath).
    void oIconePeloNomeVemDaPastaDoAplicativo()
    {
        QTemporaryDir pasta;
        QVERIFY(QDir().mkpath(pasta.filePath(QStringLiteral("hicolor/22x22/apps"))));
        QImage verde(22, 22, QImage::Format_ARGB32);
        verde.fill(qRgb(0, 255, 0));
        QVERIFY(verde.save(pasta.filePath(QStringLiteral("hicolor/22x22/apps/app-um.png"))));

        FakeStatusNotifierWatcher watcher;
        FakeStatusNotifierItem app(QStringLiteral("um"), QStringLiteral("org.kde.StatusNotifierItem-1-1"));
        app.values.iconPixmap.clear();
        app.values.iconName = QStringLiteral("app-um");
        app.values.iconThemePath = pasta.path();
        watcher.items = {app.key()};
        SniTraySource fonte(QDBusConnection::sessionBus());
        QTRY_COMPARE(cor(item(fonte)), qRgb(0, 255, 0));
    }

    void oCliqueOBotaoDoMeioEARodaChegamAoAplicativo()
    {
        FakeStatusNotifierWatcher watcher;
        FakeStatusNotifierItem um(QStringLiteral("um"), QStringLiteral("org.kde.StatusNotifierItem-1-1"));
        FakeStatusNotifierItem dois(QStringLiteral("dois"), QStringLiteral("org.kde.StatusNotifierItem-1-2"));
        watcher.items = {um.key(), dois.key()};
        SniTraySource fonte(QDBusConnection::sessionBus());
        QTRY_COMPARE(fonte.state().items.size(), 2);

        fonte.activate(um.key(), 100, 5);
        fonte.secondaryActivate(um.key(), 101, 6);
        // A orientação em minúsculas, como o painel do Plasma (StatusNotifierItem.qml).
        fonte.scroll(um.key(), -120, Qt::Vertical);
        fonte.scroll(um.key(), 120, Qt::Horizontal);
        fonte.activate(QStringLiteral("desconhecido/x"), 1, 1); // nada
        QTRY_COMPARE(um.values.calls, (QStringList{QStringLiteral("Activate 100 5"),
                                                   QStringLiteral("SecondaryActivate 101 6"),
                                                   QStringLiteral("Scroll -120 vertical"),
                                                   QStringLiteral("Scroll 120 horizontal")}));
        QCOMPARE(dois.values.calls, QStringList());
    }

    static QStringList rotulos(const QList<TrayMenuEntry> &menu)
    {
        QStringList out;
        for (const TrayMenuEntry &e : menu)
            out << e.label;
        return out;
    }

    // O menu do aplicativo (com.canonical.dbusmenu), contra um aplicativo simulado.
    void oMenuDoAplicativoChegaComSubmenusMarcasEItensDesativados()
    {
        FakeStatusNotifierWatcher watcher;
        FakeStatusNotifierItem app(QStringLiteral("um"), QStringLiteral("org.kde.StatusNotifierItem-1-1"));
        app.addMenu();
        watcher.items = {app.key()};
        SniTraySource fonte(QDBusConnection::sessionBus());
        QTRY_COMPARE(fonte.state().items.size(), 1);
        QVERIFY(item(fonte).hasMenu);
        QVERIFY(!item(fonte).itemIsMenu);
        // A chave de fixar: o Id do aplicativo, que não muda entre uma sessão e outra.
        QCOMPARE(item(fonte).key, QStringLiteral("um"));
        QCOMPARE(fonte.state().menuItem, QString());
        QCOMPARE(app.values.calls, QStringList()); // nada antes do gesto

        fonte.openMenu(app.key(), 0);
        QTRY_COMPARE(fonte.state().menuItem, app.key());
        QTRY_COMPARE(rotulos(fonte.state().menu),
                     (QStringList{"Abrir", "", "Desativado", "Marcado", "Escolha", "Mais", "Sair"}));
        const QList<TrayMenuEntry> menu = fonte.state().menu;
        QCOMPARE(menu[0].id, 1);
        QVERIFY(menu[0].enabled && !menu[0].separator && menu[0].toggle == TrayMenuEntry::NoToggle);
        QVERIFY(menu[1].separator);
        QVERIFY(!menu[2].enabled);
        QCOMPARE(menu[3].toggle, TrayMenuEntry::Check);
        QVERIFY(menu[3].checked);
        QCOMPARE(menu[4].toggle, TrayMenuEntry::Radio);
        QVERIFY(!menu[4].checked);
        QVERIFY(menu[5].submenu);
        QVERIFY(menu[5].children.isEmpty());
        QVERIFY(!menu[6].submenu);
        QVERIFY(app.values.calls.contains(QStringLiteral("AboutToShow 0")));

        // O submenu que só se preenche depois de pedido.
        fonte.openMenu(app.key(), FakeMenuAdaptor::kLazy);
        QTRY_COMPARE(rotulos(fonte.state().menu.value(5).children), QStringList{"Dentro"});
        QVERIFY(app.values.calls.contains(QStringLiteral("AboutToShow 20")));

        fonte.clickMenuEntry(app.key(), 30);
        QTRY_VERIFY(app.values.calls.contains(QStringLiteral("Event 30 clicked 0")));
        fonte.closeMenu();
        QCOMPARE(fonte.state().menuItem, QString());
        QVERIFY(fonte.state().menu.isEmpty());
    }

    void oMenuQueMudaNoAplicativoEPedidoDeNovo()
    {
        FakeStatusNotifierWatcher watcher;
        FakeStatusNotifierItem app(QStringLiteral("um"), QStringLiteral("org.kde.StatusNotifierItem-1-1"));
        FakeMenuAdaptor *menu = app.addMenu();
        watcher.items = {app.key()};
        SniTraySource fonte(QDBusConnection::sessionBus());
        QTRY_COMPARE(fonte.state().items.size(), 1);
        fonte.openMenu(app.key(), 0);
        QTRY_COMPARE(fonte.state().menu.size(), 7);
        menu->root.children[0].props[QStringLiteral("label")] = QStringLiteral("Reabrir");
        menu->changed();
        QTRY_COMPARE(fonte.state().menu.value(0).label, QStringLiteral("Reabrir"));
        // O aplicativo que sai leva o menu junto.
        watcher.remove(app.key());
        QTRY_COMPARE(fonte.state().items.size(), 0);
        QCOMPARE(fonte.state().menuItem, QString());
        QVERIFY(fonte.state().menu.isEmpty());
    }

    // Sem menu, o clique direito vai ao aplicativo (ContextMenu), como no painel do Plasma.
    void oAplicativoSemMenuRecebeOPedidoDeMenu()
    {
        FakeStatusNotifierWatcher watcher;
        FakeStatusNotifierItem app(QStringLiteral("um"), QStringLiteral("org.kde.StatusNotifierItem-1-1"));
        app.values.itemIsMenu = true;
        watcher.items = {app.key()};
        SniTraySource fonte(QDBusConnection::sessionBus());
        QTRY_COMPARE(fonte.state().items.size(), 1);
        QVERIFY(!item(fonte).hasMenu);
        QVERIFY(item(fonte).itemIsMenu);
        fonte.contextMenu(app.key(), 5, 6);
        fonte.openMenu(app.key(), 0); // sem menu: nada
        QTRY_COMPARE(app.values.calls, QStringList{QStringLiteral("ContextMenu 5 6")});
        QTest::qWait(50);
        QCOMPARE(fonte.state().menuItem, QString());
    }

    // Ler os itens e acompanhar as mudanças nunca chama um aplicativo.
    void semGestoNenhumAplicativoEChamado()
    {
        FakeStatusNotifierWatcher watcher;
        FakeStatusNotifierItem app(QStringLiteral("um"), QStringLiteral("org.kde.StatusNotifierItem-1-1"));
        watcher.items = {app.key()};
        SniTraySource fonte(QDBusConnection::sessionBus());
        QTRY_COMPARE(fonte.state().items.size(), 1);
        app.setTitle(QStringLiteral("x"));
        app.setStatus(QStringLiteral("NeedsAttention"));
        QTRY_COMPARE(item(fonte).status, TrayItem::NeedsAttention);
        QCOMPARE(app.values.calls, QStringList());
    }
};

ILHA_DBUS_TEST_MAIN(TesteBandejaSni)
#include "teste_bandeja_sni.moc"
