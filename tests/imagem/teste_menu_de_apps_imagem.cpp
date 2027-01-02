// Gurim OS: o menu de apps (dockAppMenu) desenhado fora da tela: no meio dela, com a barra do Gurim 11 e
// com a dock do Gurim Mac; os favoritos que se arrastam; o monitor, o calendário e as notificações; a busca,
// a mesma da grade; e o tamanho em telas pequenas. Com ILHA_SALVAR_IMAGEM=<pasta>, grava as prévias sobre o
// papel de parede de ILHA_FUNDO; ILHA_ICONES=<pasta> dá os ícones (<nome>.png).
// Os apps, os avisos e as medidas são de mentira: nada é aberto nem mudado no sistema.
#include "apoio/fake_window_blur.h"
#include "apoio/teste.h"
#include "desenho/dock_view.h"
#include "modelo/dock_model.h"
#include "modelo/island_model.h"

#include <QFile>
#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>

// QTest::keyClicks é dos widgets; aqui, letra por letra.
static void digita(QWindow *janela, const QString &texto)
{
    for (const QChar letra : texto)
        QTest::keyClick(janela, letra.toLatin1());
}

// A busca da grade (KRunnerSearch), de mentira: guarda o que se pediu e devolve sempre o mesmo.
class BuscaDeMentira : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList results READ results NOTIFY resultsChanged)
public:
    QStringList pedidos, abertos;
    QVariantList results() const
    {
        if (pedidos.isEmpty() || pedidos.last().isEmpty())
            return {};
        auto item = [](const char *fonte, const QString &id, const QString &nome, const QString &icone, const QString &sub, const QString &props) {
            return QVariantMap{{QStringLiteral("source"), QLatin1String(fonte)}, {QStringLiteral("id"), id}, {QStringLiteral("matchId"), id},
                               {QStringLiteral("name"), nome}, {QStringLiteral("icon"), icone}, {QStringLiteral("subtitle"), sub},
                               {QStringLiteral("props"), props},
                               {QStringLiteral("url"), qstrcmp(fonte, "file") == 0 ? QStringLiteral("file:///nada/") + nome : QString()}};
        };
        return {item("file", QStringLiteral("f1"), QStringLiteral("captura-tela-gde.png"), QStringLiteral("image-png"), QStringLiteral("Imagens"), QStringLiteral("1,8 MB · ontem")),
                item("file", QStringLiteral("f2"), QStringLiteral("captura-31-12.mp4"), QStringLiteral("video-mp4"), QStringLiteral("Vídeos"), QStringLiteral("214 MB · hoje")),
                item("runner", QStringLiteral("r1"), QStringLiteral("Atalho de captura"), QStringLiteral("preferences-desktop-keyboard"), QStringLiteral("Configurações"), QString())};
    }
    Q_INVOKABLE void setQuery(const QString &texto)
    {
        pedidos << texto;
        emit resultsChanged();
    }
    Q_INVOKABLE bool runMatch(const QString &id)
    {
        abertos << id;
        return true;
    }
signals:
    void resultsChanged();
};

struct CenaDoMenu {
    IslandModel ilha;
    DockModel dock;
    FakeWindowBlur desfoque;
    BuscaDeMentira busca;
    QQuickView janela, sobre;
    QStringList abertos;
    QSize tela;

    CenaDoMenu(QSize tamanho = QSize(1920, 1080), bool barra = true, bool widgets = true, bool escuro = true)
        : tela(tamanho)
    {
        LookOptions visual;
        visual.gurim = true;
        ilha.look()->setOptions(visual);
        ilha.look()->setSystemColors(escuro ? QColor(0xFF, 0xC0, 0x2E) : QColor(0x1D, 0x4E, 0xD8), escuro);
        ilha.setNow(QDateTime(QDate(2026, 12, 31), QTime(13, 7)));
        CalendarEntries eventos;
        for (const auto &[hora, titulo] : {std::pair{15, QStringLiteral("Gravar vídeo do GDE")}, std::pair{20, QStringLiteral("Ceia em família")}}) {
            CalendarEntry e;
            e.title = titulo;
            e.start = QDateTime(QDate(2026, 12, 31), QTime(hora, 0));
            e.end = e.start.addSecs(3600);
            e.color = QColor(0xFF, 0xC0, 0x2E);
            eventos << e;
        }
        ilha.calendar()->setAgendaEntries(eventos);
        ilha.notifications()->setAvailable(true);
        UsageDetails uso;
        uso.cpu = 18, uso.cpuMhz = 3600, uso.ram = 41, uso.ramUsed = 6979321856, uso.ramTotal = 17179869184;
        uso.gpu = 36, uso.gpuTemperature = 610, uso.diskTotal = 220LL << 30, uso.diskUsed = 136LL << 30;
        ilha.usage()->setDetails(uso);

        const QString pasta = qEnvironmentVariable("ILHA_ICONES");
        const QList<std::pair<QString, QString>> apps = {
            {QStringLiteral("Files"), QStringLiteral("files")}, {QStringLiteral("Chrome"), QStringLiteral("chrome")},
            {QStringLiteral("Steam"), QStringLiteral("steam")}, {QStringLiteral("Gurim Store"), QStringLiteral("store")},
            {QStringLiteral("Terminal"), QStringLiteral("terminal")}, {QStringLiteral("OBS Studio"), QStringLiteral("obs")},
            {QStringLiteral("Discord"), QStringLiteral("discord")}, {QStringLiteral("Update"), QStringLiteral("update")},
            {QStringLiteral("Player"), QStringLiteral("player")}, {QStringLiteral("Fotos"), QStringLiteral("fotos")},
            {QStringLiteral("Kdenlive"), QStringLiteral("kdenlive")}, {QStringLiteral("Captura"), QStringLiteral("captura")},
            {QStringLiteral("Effects"), QStringLiteral("effects")}, {QStringLiteral("Gurim GPU"), QStringLiteral("gpu")},
            {QStringLiteral("Monitor"), QStringLiteral("monitor")}, {QStringLiteral("Jogos"), QStringLiteral("jogos")},
            {QStringLiteral("Agenda"), QStringLiteral("agenda")}, {QStringLiteral("NotePad"), QStringLiteral("notepad")},
            {QStringLiteral("Notes"), QStringLiteral("notes")}, {QStringLiteral("Calculadora"), QStringLiteral("calculadora")},
            {QStringLiteral("PDF"), QStringLiteral("pdf")}, {QStringLiteral("Câmera"), QStringLiteral("camera")},
            {QStringLiteral("Smart"), QStringLiteral("smart")}, {QStringLiteral("Archive"), QStringLiteral("archive")},
            {QStringLiteral("Boas-vindas"), QStringLiteral("welcome")}};
        QList<LauncherApp> lista;
        QStringList ids;
        for (const auto &[nome, icone] : apps) {
            LauncherApp a;
            a.id = icone + QStringLiteral(".desktop");
            a.name = nome;
            a.icon = pasta.isEmpty() ? icone : pasta + QLatin1Char('/') + icone + QStringLiteral(".png");
            a.desktopPath = QStringLiteral("/apps/") + a.id;
            lista << a;
            ids << a.id;
        }
        dock.setApps(lista);
        dock.setPinnedText(ids.mid(0, 7).join(QLatin1Char('\n')));
        dock.setFavoritesText(ids.mid(0, 24).join(QLatin1Char('\n')));
        DockLook look;
        look.bar = barra;
        look.iconSize = barra ? 32 : 48;
        look.bottomGap = 6;
        look.glassStyle = 1;
        look.appMenu = true;
        look.appMenuWidgets = widgets;
        dock.setLook(look);
        dock.setLauncher(true);
        dock.setBarItemsText(QStringLiteral("cpu,rede,som,relogio"));
        dock.setBlurAvailable(true);
        dock.setOn(true);
        dock.setStarter([this](const LauncherApp &a) {
            abertos << a.id;
            return true;
        });
        loadDockSurface(janela, &dock, ilha.look(), tela, nullptr, &desfoque, &ilha, nullptr);
        janela.show();
        (void)QTest::qWaitForWindowExposed(&janela);
        sobre.resize(tela);
        loadDockOverlay(sobre, &dock, ilha.look(), nullptr, &desfoque, &busca, &ilha);
        sobre.show();
        (void)QTest::qWaitForWindowExposed(&sobre);
    }
    QQuickItem *raiz() const { return sobre.rootObject(); }
    static QQuickItem *procura(QQuickItem *em, const QString &nome)
    {
        if (em->objectName() == nome)
            return em;
        for (QQuickItem *filho : em->childItems())
            if (QQuickItem *achado = procura(filho, nome))
                return achado;
        return nullptr;
    }
    QQuickItem *item(const char *nome) const { return procura(raiz(), QString::fromUtf8(nome)); }
    bool aVista(const char *nome) const { QQuickItem *i = item(nome); return i && i->isVisible(); }
    static QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
    double chao() const
    {
        const QRectF area = janela.rootObject()->property("areaDaDock").toRectF();
        return tela.height() - (janela.height() - area.y()) - 8;
    }
    void abre()
    {
        raiz()->setProperty("chao", chao());
        raiz()->setProperty("menuDe", QStringLiteral("launcher"));
        QTest::qWait(520); // a animação de abrir (404 ms)
    }
    QRect painel() const
    {
        QQuickItem *m = item("menuDeApps");
        return QRectF(m->x(), m->y(), m->width(), m->height()).toRect();
    }
    void clica(const char *nome, Qt::MouseButton botao = Qt::LeftButton) { QTest::mouseClick(&sobre, botao, {}, meio(item(nome))); }
    void chega(uint id, const QString &app, const QString &icone, const QString &titulo, const QString &texto, bool responde)
    {
        Notification n;
        n.id = id, n.appName = app, n.summary = titulo, n.body = texto, n.canReply = responde;
        const QString pasta = qEnvironmentVariable("ILHA_ICONES");
        n.appIcon = pasta.isEmpty() ? icone : pasta + QLatin1Char('/') + icone + QStringLiteral(".png");
        ilha.notifications()->add(n);
    }
    void foto(const QString &arquivo)
    {
        const QString pasta = qEnvironmentVariable("ILHA_SALVAR_IMAGEM");
        if (pasta.isEmpty())
            return;
        QImage fundo(qEnvironmentVariable("ILHA_FUNDO"));
        if (fundo.isNull()) {
            fundo = QImage(tela, QImage::Format_ARGB32_Premultiplied);
            fundo.fill(QColor(0x2E, 0x4A, 0x52));
        }
        fundo = fundo.scaled(tela, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation).copy(QRect(QPoint(0, 0), tela))
                    .convertToFormat(QImage::Format_ARGB32_Premultiplied);
        const QPoint origem((tela.width() - janela.width()) / 2, tela.height() - janela.height());
        const QImage embaixo = janela.grabWindow(), emCima = sobre.grabWindow();
        const QImage borrado = fundo.scaled(tela / 14, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                                   .scaled(tela, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        QPainter p(&fundo);
        p.setRenderHint(QPainter::Antialiasing);
        const QRectF d = janela.rootObject()->property("areaDaDock").toRectF().translated(origem);
        for (const auto &[r, raio] : {std::pair{QRectF(painel()), item("menuDeApps")->property("radius").toDouble()}, std::pair{d, 14.0}}) {
            QPainterPath forma;
            forma.addRoundedRect(r, raio, raio);
            p.setClipPath(forma);
            p.drawImage(0, 0, borrado);
        }
        p.setClipping(false);
        p.drawImage(origem, embaixo);
        p.drawImage(0, 0, emCima);
        p.end();
        fundo.save(pasta + QLatin1Char('/') + arquivo);
    }
};

class TesteMenuDeAppsImagem : public QObject {
    Q_OBJECT
private slots:
    void ficaNoMeioNosDoisLayouts()
    {
        for (const bool barra : {true, false}) {
            CenaDoMenu c(QSize(1920, 1080), barra);
            QCOMPARE(c.sobre.status(), QQuickView::Ready);
            c.abre();
            QVERIFY(c.aVista("menuDeApps"));
            QVERIFY(!c.item("zoomDaGrade")->isVisible());
            const QRect p = c.painel();
            QCOMPARE(p.center().x(), 959);
            QCOMPARE(p.bottom() + 1, qRound(c.chao()));
            QVERIFY(p.top() > 40);
            // O canto das janelas do Gurim.
            QVERIFY(c.item("menuDeApps")->property("radius").toInt() >= 14);
            c.foto(barra ? QStringLiteral("menu-gurim11.png") : QStringLiteral("menu-gurim-mac.png"));
        }
    }

    void semAOpcaoAbreAGrade()
    {
        CenaDoMenu c;
        DockLook look = c.dock.look();
        look.appMenu = false;
        c.dock.setLook(look);
        c.abre();
        QVERIFY(!c.aVista("menuDeApps"));
        QVERIFY(c.aVista("zoomDaGrade"));
    }

    void oGAbreOMenuEOCliqueDireitoAEnergia()
    {
        CenaDoMenu c;
        QQuickItem *g = CenaDoMenu::procura(c.janela.rootObject(), QStringLiteral("botaoGDaBarra"));
        QTest::mouseClick(&c.janela, Qt::LeftButton, {}, CenaDoMenu::meio(g));
        QCOMPARE(c.janela.rootObject()->property("menuPedido").toString(), QStringLiteral("launcher"));
        QTest::mouseClick(&c.janela, Qt::RightButton, {}, CenaDoMenu::meio(g));
        QCOMPARE(c.janela.rootObject()->property("menuPedido").toString(), QStringLiteral("energia"));
    }

    void arrastarMudaAOrdem()
    {
        CenaDoMenu c;
        c.abre();
        QSignalSpy pedido(&c.dock, &DockModel::favoritesRequested);
        const QPoint de = CenaDoMenu::meio(c.item("favoritoDoMenu:kdenlive.desktop"));
        const QPoint para = CenaDoMenu::meio(c.item("favoritoDoMenu:chrome.desktop"));
        QTest::mousePress(&c.sobre, Qt::LeftButton, {}, de);
        for (int i = 1; i <= 8; ++i)
            QTest::mouseMove(&c.sobre, de + (para - de) * i / 8, 10);
        QTest::qWait(200);
        c.chega(9, QStringLiteral("Discord"), QStringLiteral("discord"), QStringLiteral("Ana"), QStringLiteral("Chego às oito, levo a sobremesa"), true);
        QTest::qWait(50);
        c.foto(QStringLiteral("menu-arrastando.png"));
        QTest::mouseRelease(&c.sobre, Qt::LeftButton, {}, para);
        QCOMPARE(pedido.count(), 1);
        QCOMPARE(c.dock.favorites().mid(0, 4), (QStringList{QStringLiteral("files.desktop"), QStringLiteral("kdenlive.desktop"),
                                                            QStringLiteral("chrome.desktop"), QStringLiteral("steam.desktop")}));
        QVERIFY(c.abertos.isEmpty()); // soltar não abre o app
        // Um clique sem arrastar abre e fecha o menu.
        c.clica("favoritoDoMenu:steam.desktop");
        QCOMPARE(c.abertos, QStringList{QStringLiteral("steam.desktop")});
        QTest::qWait(260);
        QCOMPARE(c.raiz()->property("menuDe").toString(), QString());
    }

    void oMenuDoBotaoDireitoTiraDosFavoritos()
    {
        CenaDoMenu c;
        c.abre();
        c.clica("favoritoDoMenu:notes.desktop", Qt::RightButton);
        QVERIFY(c.aVista("menuDaDock"));
        const QRectF m = c.item("menuDaDock")->mapRectToScene(QRectF(0, 0, 240, c.item("menuDaDock")->height()));
        QVERIFY(QRectF(0, 0, 1920, 1080).contains(m));
        c.clica("linhaDoMenu:favorite");
        QVERIFY(!c.dock.favorites().contains(QStringLiteral("notes.desktop")));
        QVERIFY(c.aVista("menuDeApps")); // continua aberto
        c.dock.toggleFavorite(QStringLiteral("notes.desktop"));
        QCOMPARE(c.dock.favorites().last(), QStringLiteral("notes.desktop"));
    }

    void semFavoritosNaoVoltaAosIniciais()
    {
        CenaDoMenu c;
        QSignalSpy pedido(&c.dock, &DockModel::favoritesRequested);
        for (const QString &id : c.dock.favorites())
            c.dock.toggleFavorite(id);
        QVERIFY(c.dock.favorites().isEmpty());
        DockModel outra;
        outra.setFavoritesText(pedido.last().at(0).toString());
        QVERIFY(outra.favorites().isEmpty());
    }

    void osCartoesMedemSoAbertosEMostramAsNotificacoes()
    {
        CenaDoMenu c;
        QVERIFY(!c.ilha.usage()->menuOpen());
        c.abre();
        QVERIFY(c.ilha.usage()->menuOpen());
        QVERIFY(c.ilha.usage()->wantsUsage() && c.ilha.usage()->wantsGpu());
        for (const char *medida : {"medidaDoMenu:cpu", "medidaDoMenu:gpu", "medidaDoMenu:ram", "medidaDoMenu:disk"})
            QVERIFY(c.aVista(medida));
        QVERIFY(!c.aVista("notificacoesDoMenu"));
        const double cheio = c.item("calendarioDoMenu")->width();
        c.chega(1, QStringLiteral("Captura"), QStringLiteral("captura"), QStringLiteral("Gravação salva"), QStringLiteral("video-31-12.mp4"), false);
        c.chega(2, QStringLiteral("Update"), QStringLiteral("update"), QStringLiteral("2 atualizações"), QStringLiteral("Captura 1.3.4 e Gurim Store 0.8.5"), false);
        c.chega(3, QStringLiteral("Discord"), QStringLiteral("discord"), QStringLiteral("Ana"), QStringLiteral("Chego às oito, levo a sobremesa"), true);
        QTest::qWait(60);
        QVERIFY(c.aVista("notificacoesDoMenu"));
        QVERIFY(c.item("calendarioDoMenu")->width() < cheio / 2);
        QVERIFY(c.aVista("responderDoMenu:3") && !c.aVista("responderDoMenu:2"));
        c.foto(QStringLiteral("menu-notificacoes.png"));
        // Responder pela lista: o texto vai ao aplicativo.
        QSignalSpy resposta(c.ilha.notifications(), &NotificationsModel::replyRequested);
        c.clica("responderDoMenu:3");
        digita(&c.sobre, QStringLiteral("ok"));
        QTest::keyClick(&c.sobre, Qt::Key_Return);
        QCOMPARE(resposta.count(), 1);
        QCOMPARE(resposta.at(0).at(1).toString(), QStringLiteral("ok"));
        // Limpar devolve o calendário do mês.
        c.clica("limparNotificacoesDoMenu");
        QTest::qWait(30);
        QVERIFY(!c.aVista("notificacoesDoMenu"));
        QCOMPARE(c.item("calendarioDoMenu")->width(), cheio);
        QTest::keyClick(&c.sobre, Qt::Key_Escape);
        QTest::qWait(260);
        QVERIFY(!c.ilha.usage()->menuOpen());
    }

    void semWidgetsFicaMaisBaixo()
    {
        CenaDoMenu com, sem(QSize(1920, 1080), true, false);
        com.abre();
        sem.abre();
        QVERIFY(!sem.aVista("cartoesDoMenu"));
        QVERIFY(!sem.ilha.usage()->menuOpen());
        QVERIFY(sem.painel().height() < com.painel().height() - 200);
        sem.foto(QStringLiteral("menu-sem-widgets.png"));
    }

    void aBuscaEAMesmaDaGrade()
    {
        CenaDoMenu c;
        c.abre();
        digita(&c.sobre, QStringLiteral("captu"));
        QCOMPARE(c.busca.pedidos.last(), QStringLiteral("captu"));
        QTest::qWait(80);
        QVERIFY(c.aVista("resultadosDoMenu") && c.aVista("detalhesDoMenu"));
        QCOMPARE(c.item("menuDeApps")->property("achados").toList().size(), 5); // o app, dois arquivos, um ajuste e a web
        c.foto(QStringLiteral("menu-busca.png"));
        QTest::keyClick(&c.sobre, Qt::Key_Down);
        QTest::keyClick(&c.sobre, Qt::Key_Return);
        QCOMPARE(c.busca.abertos, QStringList{QStringLiteral("f1")});
        QTest::qWait(260);
        c.abre();
        QCOMPARE(c.item("campoDoMenu")->property("text").toString(), QString()); // abre sempre limpo
        digita(&c.sobre, QStringLiteral("captu"));
        QTest::keyClick(&c.sobre, Qt::Key_Return);
        QCOMPARE(c.abertos, QStringList{QStringLiteral("captura.desktop")});
    }

    void oEscVoltaPorPartes()
    {
        CenaDoMenu c;
        c.abre();
        c.clica("todosOsAppsDoMenu");
        QTest::qWait(30);
        QVERIFY(c.aVista("todosDoMenu"));
        QVERIFY(c.item("appDoMenu:welcome.desktop") || c.item("appDoMenu:agenda.desktop"));
        c.foto(QStringLiteral("menu-todos.png"));
        digita(&c.sobre, QStringLiteral("a"));
        QTest::keyClick(&c.sobre, Qt::Key_Escape);
        QVERIFY(c.aVista("todosDoMenu"));
        QTest::keyClick(&c.sobre, Qt::Key_Escape);
        QVERIFY(c.aVista("favoritosDoMenu"));
        QTest::keyClick(&c.sobre, Qt::Key_Escape);
        QTest::qWait(260);
        QCOMPARE(c.raiz()->property("menuDe").toString(), QString());
        // O clique fora fecha de uma vez, mesmo com texto na busca.
        c.abre();
        digita(&c.sobre, QStringLiteral("a"));
        QTest::mouseClick(&c.sobre, Qt::LeftButton, {}, QPoint(20, 200));
        QTest::qWait(260);
        QCOMPARE(c.raiz()->property("menuDe").toString(), QString());
    }

    void aEnergiaAbreSobreOMenu()
    {
        CenaDoMenu c;
        c.abre();
        c.clica("energiaDoMenu");
        QVERIFY(c.aVista("soltoDoMenu") && c.aVista("menuDeApps"));
        c.foto(QStringLiteral("menu-energia.png"));
        // Desligar pergunta na própria linha, e o menu continua aberto.
        const QByteArray desligar = "soltaDoMenu:energia:" + QByteArray::number(int(PowerModel::ShutDown));
        c.clica(desligar.constData());
        QCOMPARE(c.ilha.power()->property("confirm").toInt(), int(PowerModel::ShutDown));
        QVERIFY(c.aVista(desligar.constData()) && c.aVista("menuDeApps"));
        // O Esc e um segundo clique fecham só ela.
        QTest::keyClick(&c.sobre, Qt::Key_Escape);
        QVERIFY(!c.aVista("soltoDoMenu") && c.aVista("menuDeApps"));
        c.clica("energiaDoMenu");
        c.clica("energiaDoMenu");
        QVERIFY(!c.aVista("soltoDoMenu") && c.aVista("menuDeApps"));
    }

    void oBotaoDosCardsAbreAAbaDoSistema()
    {
        for (const bool noInicio : {true, false}) {
            CenaDoMenu c(QSize(1920, 1080), true, noInicio);
            c.abre();
            QVERIFY(!c.aVista("cardsDoSistema"));
            c.clica("botaoDosCards");
            QVERIFY(c.aVista("cardsDoSistema") && c.aVista("cartoesDoMenu"));
            for (const char *card : {"climaDoMenu", "musicaDoMenu", "somDoMenu", "controlesDoMenu", "monitorDoMenu"})
                QVERIFY2(c.aVista(card), card);
            QVERIFY(!c.aVista("favoritoDoMenu:files.desktop"));
            if (noInicio)
                c.foto(QStringLiteral("menu-cards.png"));
            // O Esc volta aos favoritos, e o botão também.
            QTest::keyClick(&c.sobre, Qt::Key_Escape);
            QVERIFY(!c.aVista("cardsDoSistema") && c.aVista("menuDeApps"));
            QCOMPARE(c.aVista("cartoesDoMenu"), noInicio);
            c.clica("botaoDosCards");
            c.clica("botaoDosCards");
            QVERIFY(!c.aVista("cardsDoSistema") && c.aVista("menuDeApps"));
            QCOMPARE(c.dock.appMenuWidgets(), noInicio);
        }
    }

    void osCardsCabemEmTelasPequenas()
    {
        for (const QSize tela : {QSize(1366, 768), QSize(1280, 720)}) {
            CenaDoMenu c(tela);
            c.abre();
            if (!c.aVista("botaoDosCards"))
                continue;
            c.clica("botaoDosCards");
            QVERIFY(QRect(QPoint(0, 0), tela).contains(c.painel()));
            c.foto(QStringLiteral("menu-cards-%1.png").arg(tela.width()));
        }
    }

    void oCliqueDireitoAbreAsConfiguracoesDoMenu()
    {
        for (const char *onde : {"energiaDoMenu", "ajustesDoMenu", "botaoDosCards"}) {
            CenaDoMenu c;
            c.abre();
            c.clica(onde, Qt::RightButton);
            QVERIFY(c.aVista("soltaDoMenu:grade") && c.aVista("soltaDoMenu:cartoes"));
        }
        CenaDoMenu c;
        QSignalSpy trocou(&c.dock, &DockModel::appMenuRequested);
        c.abre();
        // Num lugar vazio do menu também, junto do mouse.
        const QRect p = c.painel();
        QTest::mouseClick(&c.sobre, Qt::RightButton, {}, p.topLeft() + QPoint(300, 24));
        QVERIFY(c.aVista("soltaDoMenu:grade"));
        QVERIFY(QRectF(QPointF(0, 0), c.item("menuDeApps")->size()).contains(QRectF(c.item("soltoDoMenu")->position(), c.item("soltoDoMenu")->size())));
        c.foto(QStringLiteral("menu-ajustes.png"));
        c.clica("soltaDoMenu:grade");
        QCOMPARE(trocou.size(), 1);
        QCOMPARE(trocou.value(0).value(0).toBool(), false);
        QCOMPARE(c.raiz()->property("menuDe").toString(), QString());
        c.abre();
        QVERIFY(c.aVista("zoomDaGrade") && !c.aVista("menuDeApps"));
    }

    void aContaMostraAFotoEOsAtalhos()
    {
        CenaDoMenu c;
        c.abre();
        c.clica("contaDoMenu", Qt::RightButton);
        QVERIFY(c.aVista("soltaDoMenu:account") && c.aVista("soltaDoMenu:accountLock") && c.aVista("menuDeApps"));
        QCOMPARE(c.aVista("fotoDoMenu"), !ProfileImageProvider::file().isEmpty());
        c.foto(QStringLiteral("menu-conta.png"));
    }

    void oBotaoDaDockTrocaEntreOMenuEAGrade()
    {
        CenaDoMenu c;
        QSignalSpy trocou(&c.dock, &DockModel::appMenuRequested);
        const QString botao = QStringLiteral("botaoDosApps");
        QCOMPARE(c.dock.menu(botao).value(0).toMap().value(QStringLiteral("id")).toString(), QStringLiteral("usegrid"));
        c.dock.runMenu(botao, QStringLiteral("usegrid"));
        QCOMPARE(c.dock.menu(botao).value(0).toMap().value(QStringLiteral("id")).toString(), QStringLiteral("usemenu"));
        c.dock.runMenu(botao, QStringLiteral("usemenu"));
        QCOMPARE(trocou.size(), 2);
        QVERIFY(c.dock.appMenu());
    }

    void cabeEmTelasPequenas()
    {
        for (const QSize tela : {QSize(1366, 768), QSize(1280, 720), QSize(1024, 600), QSize(800, 600)}) {
            CenaDoMenu c(tela);
            c.abre();
            const QRect p = c.painel();
            QVERIFY2(QRect(QPoint(0, 0), tela).contains(p), qPrintable(QStringLiteral("%1x%2").arg(tela.width()).arg(tela.height())));
            c.foto(QStringLiteral("menu-%1.png").arg(tela.width()));
        }
    }

    void oTemaClaro()
    {
        CenaDoMenu c(QSize(1920, 1080), true, true, false);
        c.chega(3, QStringLiteral("Discord"), QStringLiteral("discord"), QStringLiteral("Ana"), QStringLiteral("Chego às oito, levo a sobremesa"), true);
        c.abre();
        c.foto(QStringLiteral("menu-claro.png"));
    }
};

ILHA_TEST_MAIN(TesteMenuDeAppsImagem)
#include "teste_menu_de_apps_imagem.moc"
