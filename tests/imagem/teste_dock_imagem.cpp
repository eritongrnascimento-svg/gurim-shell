// A dock desenhada fora da tela (decisão 0008; .scratch/dock/issues/01 e 02): a prateleira do tamanho dos
// ícones, a folga até a borda sem tinta e sem clique, o clique que abre o app, a região do vidro com
// os cantos da prateleira, a largura máxima com a roda rolando o que sobra, a dock sem ícones, o ponto
// do app aberto, a linha separadora e os botões do mouse. E o movimento (issue 03): o ícone que cresce
// sob o mouse com a prateleira alargando, e o que pula.
// Os apps são dados de mentira no modelo e abrir é só um registro: nada é aberto.
#include <QStandardPaths>
#include "apoio/fake_window_blur.h"
#include "apoio/teste.h"
#include "modelo/dock_hiding.h"
#include "desenho/dock_view.h"
#include "desenho/thumb_provider.h"
#include "modelo/dock_model.h"
#include "modelo/island_model.h"

#include <QDir>
#include <QImage>
#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QVariantList>
#include <QWheelEvent>
#include <cmath>

struct Cena {
    IslandModel ilha; // só pela aparência (as cores do tema)
    DockModel dock;
    DockHiding esconder;
    FakeWindowBlur desfoque;
    QQuickView janela;
    QStringList abertos, trazidas, minimizadas;

    // `esconde`: com o DockHiding desta tela; `animacoes`: obedecendo às animações do modelo da ilha.
    explicit Cena(int apps = 3, QSize tela = QSize(1920, 1080), bool esconde = false, bool animacoes = false)
    {
        QList<LauncherApp> lista;
        QStringList fixados;
        for (int i = 0; i < apps; ++i) {
            LauncherApp a;
            a.id = QStringLiteral("app%1.desktop").arg(i);
            a.name = QStringLiteral("App %1").arg(i);
            a.desktopPath = QStringLiteral("/apps/") + a.id;
            lista << a;
            fixados << a.id;
        }
        dock.setApps(lista);
        dock.setPinnedText(fixados.join(QLatin1Char('\n')));
        dock.setBlurAvailable(true);
        dock.setOn(true);
        dock.setStarter([this](const LauncherApp &a) {
            abertos << a.id;
            return true;
        });
        QObject::connect(&dock, &DockModel::activateRequested, &janela, [this](const QString &id) { trazidas << id; });
        QObject::connect(&dock, &DockModel::minimizeRequested, &janela, [this](const QString &id) { minimizadas << id; });
        loadDockSurface(janela, &dock, ilha.look(), tela, nullptr, &desfoque, animacoes ? &ilha : nullptr, esconde ? &esconder : nullptr);
        janela.show();
        (void)QTest::qWaitForWindowExposed(&janela);
    }
    QQuickItem *raiz() const { return janela.rootObject(); }
    // Pela árvore do desenho: os ícones nascem de um Repeater, fora da árvore de objetos da raiz.
    static QQuickItem *procura(QQuickItem *em, const QString &nome)
    {
        if (em->objectName() == nome)
            return em;
        for (QQuickItem *filho : em->childItems())
            if (QQuickItem *achado = procura(filho, nome))
                return achado;
        return nullptr;
    }
    QQuickItem *item(const QString &nome) const { return procura(raiz(), nome); }
    static QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
    // A prateleira na superfície: em volta dela há a folga dos lados, a de cima e a de baixo.
    QRect prateleira() const
    {
        QQuickItem *p = item(QStringLiteral("prateleiraDaDock"));
        return p->mapRectToScene(QRectF(0, 0, p->width(), p->height())).toRect();
    }
    void poeOMouseEm(QPoint ponto)
    {
        // Dois passos: um teste anterior pode ter deixado o mouse neste mesmo ponto, e aí o Qt não vê movimento.
        QTest::mouseMove(&janela, ponto + QPoint(2, 0));
        QTest::mouseMove(&janela, ponto);
        QCoreApplication::processEvents();
        QCoreApplication::processEvents(); // o aviso do mouse à DockHiding vai um instante depois
    }
    void avanca(double segundos, int quadros = 1)
    {
        for (int i = 0; i < quadros; ++i)
            QMetaObject::invokeMethod(raiz(), "avancar", Q_ARG(QVariant, segundos));
    }
    AppWindow janelaDe(const QString &app, const QString &id = QStringLiteral("{1}"))
    {
        AppWindow j;
        j.id = id;
        j.appId = app;
        return j;
    }
};

class FakeRunnerSearch : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList results READ results NOTIFY resultsChanged)
public:
    QVariantList results() const { return m_results; }
    void setResults(QVariantList results) { m_results = std::move(results); emit resultsChanged(); }
    Q_INVOKABLE void setQuery(const QString &) {}
signals:
    void resultsChanged();
private:
    QVariantList m_results;
};

class TesteDockImagem : public QObject {
    Q_OBJECT

private slots:
    void aPrateleiraTemOTamanhoDosIconesMaisORespiro()
    {
        Cena c;
        QCOMPARE(c.janela.status(), QQuickView::Ready);
        // Três ícones de 48 com 8 entre eles e 8 de respiro em volta.
        const QRect p = c.prateleira();
        QCOMPARE(p.size(), QSize(3 * 48 + 2 * 8 + 2 * 8, 48 + 2 * 8));
        // Em volta: o lugar do ícone ampliado e do pulo em cima, o da fileira alargada dos lados, e 2 de
        // folga até a borda da tela. Com o nome do app ligado (o padrão), mais 30 em cima para o rótulo.
        QCOMPARE(p.y(), int(std::ceil(48 * 0.7 + 48 * 0.55)) + 30);
        QVERIFY(p.x() > 40);
        QCOMPARE(c.janela.size(), QSize(p.width() + 2 * p.x(), p.y() + p.height() + 2));
        // Só a prateleira recebe cliques.
        QCOMPARE(c.raiz()->property("areaDaDock").toRectF().toRect(), p);
        QCOMPARE(dockInputRegion(c.janela), QRegion(p));
        QVERIFY(c.raiz()->property("comItens").toBool());
    }

    // O vidro da dock está sempre lá (issue 11): a tinta meio transparente, a luz na borda e a sombra por
    // fora, mesmo com o vidro da ilha desligado (o padrão desta cena) e sem o desfoque do KWin.
    void aPrateleiraESempreDeVidroComLuzESombra()
    {
        Cena c;
        QVERIFY(!c.ilha.look()->property("glassOn").toBool());
        const QRect p = c.prateleira();
        QImage imagem = c.janela.grabWindow();
        if (qEnvironmentVariableIsSet("ILHA_GUARDA_IMAGEM"))
            imagem.save(qEnvironmentVariable("ILHA_GUARDA_IMAGEM"));
        const int tinta = imagem.pixelColor(p.x() + 6, p.center().y()).alpha(); // no respiro, fora dos ícones e da borda
        QVERIFY2(tinta > 100 && tinta < 170, qPrintable(QString::number(tinta)));
        // A borda de luz no alto é mais clara que o meio; a sombra sai um pouco da forma e acaba logo.
        QVERIFY(imagem.pixelColor(p.center().x(), p.y()).lightness() > imagem.pixelColor(p.x() + 6, p.center().y()).lightness() + 20);
        const int sombra = imagem.pixelColor(p.x() - 2, p.center().y()).alpha();
        QVERIFY2(sombra > 0 && sombra < 40, qPrintable(QString::number(sombra)));
        QCOMPARE(imagem.pixelColor(p.center().x(), p.y() - 20).alpha(), 0); // acima, longe da sombra
        QVERIFY(c.item(QStringLiteral("vidroDaDock"))->isVisible());
        QVERIFY(c.item(QStringLiteral("sombraDaDock"))->isVisible());
        // Em 0% de tinta fica o vidro puro: quase nada no meio, a borda de luz ainda lá.
        DockLook pura;
        pura.backgroundOpacity = 0;
        c.dock.setLook(pura);
        imagem = c.janela.grabWindow();
        QVERIFY(imagem.pixelColor(p.x() + 6, p.center().y()).alpha() < 40);
        QVERIFY(imagem.pixelColor(p.center().x(), p.y()).alpha() > 60);
        // Sem o desfoque do KWin: o fundo quase liso, e a luz e a sombra continuam.
        c.dock.setBlurAvailable(false);
        imagem = c.janela.grabWindow();
        QVERIFY(imagem.pixelColor(p.x() + 6, p.center().y()).alpha() > 220);
        QVERIFY(imagem.pixelColor(p.center().x(), p.y()).lightness() > imagem.pixelColor(p.x() + 6, p.center().y()).lightness() + 20);
        QVERIFY(imagem.pixelColor(p.x() - 2, p.center().y()).alpha() > 0);
        QVERIFY(c.item(QStringLiteral("vidroDaDock"))->isVisible());
    }

    void oCliqueAbreOApp()
    {
        Cena c;
        QQuickItem *segundo = c.item(QStringLiteral("appDaDock:app1.desktop"));
        QVERIFY(segundo);
        QCOMPARE(segundo->size(), QSizeF(48, 48));
        QTest::mouseClick(&c.janela, Qt::LeftButton, {}, Cena::meio(segundo));
        QCOMPARE(c.abertos, QStringList{QStringLiteral("app1.desktop")});
    }

    void aAparenciaMudaODesenho()
    {
        Cena c;
        DockLook outra;
        outra.iconSize = 64;
        outra.iconGap = 4;
        outra.bottomGap = 10;
        outra.corner = 0;
        c.dock.setLook(outra);
        // O respiro acompanha o ícone: 64 / 6, arredondado.
        QTRY_COMPARE(c.prateleira().size(), QSize(3 * 64 + 2 * 4 + 2 * 11, 64 + 2 * 11));
        const QRect p = c.prateleira();
        QTRY_COMPARE(c.janela.height(), p.y() + p.height() + 10);
        QVERIFY(c.janela.grabWindow().pixelColor(p.x(), p.y()).alpha() > 0); // canto reto
    }

    void oVidroPedeODesfoqueNaFormaDaPrateleira()
    {
        Cena c;
        (void)c.janela.grabWindow();
        QTRY_COMPARE(c.desfoque.regionOf(&c.janela), roundedRegion(c.prateleira(), 22));
        c.dock.setBlurAvailable(false);
        (void)c.janela.grabWindow();
        QTRY_VERIFY(c.desfoque.regionOf(&c.janela).isEmpty());
    }

    void alemDaLarguraMaximaARodaRolaOsIconesENadaCresce()
    {
        Cena c(8, QSize(400, 300));
        DockLook estreita;
        estreita.maxWidth = 50;
        c.dock.setLook(estreita);
        QTRY_COMPARE(c.prateleira().width(), 200);
        QQuickItem *rolo = c.item(QStringLiteral("roloDaDock"));
        QVERIFY(rolo && rolo->property("sobra").toBool());
        QCOMPARE(rolo->property("contentX").toReal(), 0.0);
        // Sem ampliação, a folga dos lados é só a da sombra do vidro (12 de cada lado).
        QTRY_COMPARE(c.janela.width(), 200 + 24);
        QWheelEvent roda(QPointF(100, 50), c.janela.mapToGlobal(QPointF(100, 50)), QPoint(), QPoint(0, -120), Qt::NoButton,
                         Qt::NoModifier, Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(&c.janela, &roda);
        QCOMPARE(rolo->property("contentX").toReal(), 120.0);
        // O mouse em cima não amplia o que está rolando.
        QTest::mouseMove(&c.janela, c.prateleira().center());
        c.avanca(0.1, 10);
        QCOMPARE(c.prateleira().width(), 200);
        // Com lugar para todos, nada rola.
        estreita.maxWidth = 100;
        estreita.iconSize = 24;
        c.dock.setLook(estreita);
        QTRY_VERIFY(!rolo->property("sobra").toBool());
        QCOMPARE(rolo->property("contentX").toReal(), 0.0);
    }

    // --- Apps abertos (issue 02) ---

    void oAppAbertoTemUmPontoNoRespiroSobOIcone()
    {
        Cena c;
        c.dock.setWindows({c.janelaDe(QStringLiteral("app1"))}, QString());
        QQuickItem *ponto = c.item(QStringLiteral("pontoDaDock:app1.desktop"));
        QVERIFY(ponto && ponto->isVisible());
        QVERIFY(!c.item(QStringLiteral("pontoDaDock:app0.desktop"))->isVisible());
        // Sob o ícone, centrado, dentro da prateleira: 4 px no respiro de 8.
        const QRect p = c.prateleira();
        const QRectF lugar = ponto->mapRectToScene(QRectF(0, 0, ponto->width(), ponto->height()));
        // Gurim OS: a marca é uma faixa da largura do ícone com o desenho do estilo no meio (o ponto,
        // no estilo padrão): 4 px de altura, centrada sob o ícone.
        QCOMPARE(lugar.center(), QPointF(p.x() + 8 + 48 + 8 + 24, p.y() + 8 + 48 + 2 + 2));
        QCOMPARE(lugar.height(), 4.0);
        QVERIFY(c.janela.grabWindow().pixelColor(lugar.center().toPoint()).alpha() > 200);
        DockLook semPonto;
        semPonto.dots = false;
        c.dock.setLook(semPonto);
        QVERIFY(!ponto->isVisible());
    }

    void osAbertosNaoFixadosVemDepoisDeUmaLinhaFina()
    {
        Cena c(2);
        AppWindow solta;
        solta.id = QStringLiteral("{1}");
        solta.windowClass = QStringLiteral("solta");
        c.dock.setWindows({solta}, QString());
        // Dois fixados, a linha (um respiro de largura) e a janela sem .desktop.
        QCOMPARE(c.prateleira().width(), 3 * 48 + 8 + 3 * 8 + 2 * 8);
        QTRY_VERIFY(c.janela.width() > c.prateleira().right()); // a janela acompanha no quadro seguinte
        QQuickItem *linha = c.item(QStringLiteral("separadorDaDock"));
        QVERIFY(linha);
        QCOMPARE(linha->width(), 8.0);
        QVERIFY(c.item(QStringLiteral("appDaDock:window:solta")));
        // O clique na linha não faz nada.
        QTest::mouseClick(&c.janela, Qt::LeftButton, {}, Cena::meio(linha));
        QVERIFY(c.abertos.isEmpty() && c.trazidas.isEmpty());
    }

    void oCliqueTrazOuMinimizaEOBotaoDoMeioAbreOutraJanela()
    {
        Cena c;
        c.dock.setWindows({c.janelaDe(QStringLiteral("app1"))}, QString());
        const auto app = [&c] { return c.item(QStringLiteral("appDaDock:app1.desktop")); };
        QTest::mouseClick(&c.janela, Qt::LeftButton, {}, Cena::meio(app()));
        QCOMPARE(c.trazidas, QStringList{QStringLiteral("{1}")});
        c.dock.setWindows({c.janelaDe(QStringLiteral("app1"))}, QStringLiteral("{1}"));
        QTest::mouseClick(&c.janela, Qt::LeftButton, {}, Cena::meio(app()));
        QCOMPARE(c.minimizadas, QStringList{QStringLiteral("{1}")});
        QTest::mouseClick(&c.janela, Qt::MiddleButton, {}, Cena::meio(app()));
        QCOMPARE(c.abertos, QStringList{QStringLiteral("app1.desktop")});
        QCOMPARE(c.trazidas.size(), 1);
    }

    // --- Ampliação e pulo (issue 03) ---

    void sobOMouseOIconeCresceParaCimaEAPrateleiraAlarga()
    {
        Cena c;
        const QRect repouso = c.prateleira();
        QQuickItem *meio = c.item(QStringLiteral("appDaDock:app1.desktop"));
        const QRectF antes = meio->mapRectToScene(QRectF(0, 0, meio->width(), meio->height()));
        c.poeOMouseEm(antes.center().toPoint());
        QVERIFY(c.raiz()->property("mouseNaDock").toBool());
        c.avanca(1.0 / 60, 120);
        // 170%: cresce da base, que fica no lugar, e continua no meio.
        const QRectF depois = meio->mapRectToScene(QRectF(0, 0, meio->width(), meio->height()));
        QVERIFY(qAbs(depois.width() - 48 * 1.7) < 0.01);
        QVERIFY(qAbs(depois.bottom() - antes.bottom()) < 0.01);
        QVERIFY(qAbs(depois.center().x() - antes.center().x()) < 0.01);
        // Os vizinhos crescem menos e se afastam; a prateleira alarga igual para os dois lados.
        QQuickItem *vizinho = c.item(QStringLiteral("appDaDock:app0.desktop"));
        QVERIFY(vizinho->width() > 48 && vizinho->width() < meio->width());
        const QRect larga = c.prateleira();
        QVERIFY(larga.width() > repouso.width() + 40);
        QVERIFY(qAbs(larga.center().x() - repouso.center().x()) <= 1);
        QCOMPARE(larga.y(), repouso.y());
        QVERIFY(larga.x() >= 0 && larga.right() < c.janela.width());
        // O clique vale no que o ícone passou da prateleira, e o vidro acompanha a prateleira larga.
        const QRect area = c.raiz()->property("areaDaDock").toRectF().toRect();
        QVERIFY(area.top() < larga.top() - 20 && area.top() >= 0);
        QVERIFY(qAbs(area.width() - larga.width()) <= 1); // arredondada para fora
        QTest::mouseClick(&c.janela, Qt::LeftButton, {}, QPoint(int(depois.center().x()), int(depois.top()) + 4));
        QCOMPARE(c.abertos, QStringList{QStringLiteral("app1.desktop")});
        (void)c.janela.grabWindow();
        QTRY_COMPARE(c.desfoque.regionOf(&c.janela).boundingRect().width(), larga.width());
        // O app clicado pula até abrir: a janela dele chega, e o grupo de pulos em curso é o último.
        c.dock.setWindows({c.janelaDe(QStringLiteral("app1"))}, QString());

        // O mouse sai: tudo volta ao repouso.
        c.poeOMouseEm(QPoint(1, 1));
        QVERIFY(!c.raiz()->property("mouseNaDock").toBool());
        c.avanca(1.0 / 60, 120);
        QCOMPARE(c.prateleira(), repouso);
        QCOMPARE(c.item(QStringLiteral("appDaDock:app1.desktop"))->width(), 48.0); // os itens foram refeitos
        QCOMPARE(c.raiz()->property("areaDaDock").toRectF().toRect(), repouso);
    }

    void em100PorCentoOMouseNaoMudaNada()
    {
        Cena c;
        DockLook semOnda;
        semOnda.magnification = 100;
        c.dock.setLook(semOnda);
        QTRY_COMPARE(c.janela.width(), c.prateleira().width() + 24); // dos lados, só a folga da sombra do vidro
        const QRect repouso = c.prateleira();
        QTest::mouseMove(&c.janela, repouso.center());
        c.avanca(1.0 / 60, 30);
        QCOMPARE(c.prateleira(), repouso);
    }

    void oIconePulaEOPontoFicaNoChao()
    {
        Cena c;
        c.dock.setWindows({}, QString()); // o script já respondeu
        c.dock.setWindows({c.janelaDe(QStringLiteral("app1"))}, QString());
        QQuickItem *app = c.item(QStringLiteral("appDaDock:app1.desktop"));
        QQuickItem *ponto = c.item(QStringLiteral("pontoDaDock:app1.desktop"));
        const qreal chao = app->mapToScene(QPointF(0, 0)).y();
        const qreal pontoNoChao = ponto->mapToScene(QPointF(0, 0)).y();
        // O app abriu: no meio do primeiro pulo está 55% do ícone acima.
        c.avanca(0.21);
        QVERIFY(qAbs(chao - app->mapToScene(QPointF(0, 0)).y() - 48 * 0.55) < 0.01);
        QVERIFY(qAbs(ponto->mapToScene(QPointF(0, 0)).y() - pontoNoChao) < 0.01);
        QVERIFY(app->mapToScene(QPointF(0, 0)).y() >= 0); // cabe na superfície
        c.avanca(0.5, 4);
        QVERIFY(qAbs(app->mapToScene(QPointF(0, 0)).y() - chao) < 0.01);
    }

    // --- Menus e lista de janelas (issue 06) ---

    void oCliqueNumAppComVariasJanelasPedeAListaEOUmaSoTrazAJanela()
    {
        Cena c;
        c.dock.setWindows({c.janelaDe(QStringLiteral("app1"), QStringLiteral("{1}")), c.janelaDe(QStringLiteral("app1"), QStringLiteral("{2}")),
                           c.janelaDe(QStringLiteral("app2"), QStringLiteral("{3}"))}, QString());
        QQuickItem *varias = c.item(QStringLiteral("appDaDock:app1.desktop"));
        QTest::mouseClick(&c.janela, Qt::LeftButton, {}, Cena::meio(varias));
        QVERIFY(c.trazidas.isEmpty());
        QCOMPARE(c.raiz()->property("menuPedido").toString(), QStringLiteral("app1.desktop"));
        QVERIFY(c.raiz()->property("janelasDoMenu").toBool());
        QTest::mouseClick(&c.janela, Qt::LeftButton, {}, Cena::meio(c.item(QStringLiteral("appDaDock:app2.desktop"))));
        QCOMPARE(c.trazidas, QStringList{QStringLiteral("{3}")});
        // O botão direito pede o menu, não a lista.
        QTest::mouseClick(&c.janela, Qt::RightButton, {}, Cena::meio(varias));
        QVERIFY(!c.raiz()->property("janelasDoMenu").toBool());
        QCOMPARE(c.raiz()->property("pedidos").toInt(), 2);
    }

    void oCliqueNaoSePerdeSeAJanelaEmFocoMudaComOBotaoApertado()
    {
        Cena c;
        c.dock.setWindows({c.janelaDe(QStringLiteral("app1"))}, QString());
        QQuickItem *app = c.item(QStringLiteral("appDaDock:app1.desktop"));
        const QPoint onde = Cena::meio(app);
        QTest::mousePress(&c.janela, Qt::LeftButton, {}, onde);
        // No meio do clique o foco muda e outro app abre: os ícones continuam os mesmos.
        c.dock.setWindows({c.janelaDe(QStringLiteral("app1")), c.janelaDe(QStringLiteral("solto"), QStringLiteral("{5}"))}, QStringLiteral("{5}"));
        QCOMPARE(c.item(QStringLiteral("appDaDock:app1.desktop")), app);
        QTest::mouseRelease(&c.janela, Qt::LeftButton, {}, onde);
        QCOMPARE(c.trazidas, QStringList{QStringLiteral("{1}")});
    }

    void aListaDeJanelasMostraOsTitulosEEscolherTrazAJanela()
    {
        Cena c;
        AppWindow a = c.janelaDe(QStringLiteral("app1"), QStringLiteral("{1}")), b = c.janelaDe(QStringLiteral("app1"), QStringLiteral("{2}"));
        a.title = QStringLiteral("Primeira");
        b.title = QStringLiteral("Segunda");
        c.dock.setWindows({a, b}, QString());
        QQuickView sobre;
        sobre.resize(800, 600);
        loadDockOverlay(sobre, &c.dock, c.ilha.look());
        sobre.show();
        QVERIFY(QTest::qWaitForWindowExposed(&sobre));
        QQuickItem *raiz = sobre.rootObject();
        raiz->setProperty("ancora", 400.0);
        raiz->setProperty("chao", 500.0);
        raiz->setProperty("janelas", true);
        raiz->setProperty("menuDe", QStringLiteral("app1.desktop"));
        QQuickItem *segunda = nullptr;
        QTRY_VERIFY((segunda = Cena::procura(raiz, QStringLiteral("linhaDoMenu:window:{2}"))));
        QTRY_VERIFY(segunda->mapToScene(QPointF(0, 0)).y() > 400);
        QTest::mouseClick(&sobre, Qt::LeftButton, {}, Cena::meio(segunda));
        QCOMPARE(c.trazidas, QStringList{QStringLiteral("{2}")});
        QVERIFY(!raiz->property("aberto").toBool());
        // O menu do mesmo app: nova janela, linha, desafixar, fechar todas.
        raiz->setProperty("janelas", false);
        raiz->setProperty("menuDe", QStringLiteral("app1.desktop"));
        QTRY_VERIFY(Cena::procura(raiz, QStringLiteral("linhaDoMenu:unpin")));
        QVERIFY(Cena::procura(raiz, QStringLiteral("separadorDoMenu")));
        QTRY_VERIFY(Cena::procura(raiz, QStringLiteral("linhaDoMenu:unpin"))->y() > 30); // as linhas se arrumam no quadro seguinte
        QTest::mouseClick(&sobre, Qt::LeftButton, {}, Cena::meio(Cena::procura(raiz, QStringLiteral("linhaDoMenu:unpin"))));
        QVERIFY(!c.dock.pinned().contains(QStringLiteral("app1.desktop")));
    }

    // --- Grade de apps (issue 08) ---

    void oBotaoDosAppsFicaNoComecoEPedeAGrade()
    {
        Cena c;
        const int sem = c.prateleira().width();
        c.dock.setLauncher(true);
        QTRY_COMPARE(c.prateleira().width(), sem + 48 + 8 + 8 + 8); // o botão, uma linha e os espaços
        QTRY_VERIFY(c.janela.width() > c.prateleira().right());
        QQuickItem *botao = c.item(QStringLiteral("appDaDock:launcher"));
        QVERIFY(botao);
        QVERIFY(Cena::meio(botao).x() < Cena::meio(c.item(QStringLiteral("appDaDock:app0.desktop"))).x());
        QTest::mouseClick(&c.janela, Qt::LeftButton, {}, Cena::meio(botao));
        QCOMPARE(c.raiz()->property("menuPedido").toString(), QStringLiteral("launcher"));
        QVERIFY(c.abertos.isEmpty());
        // O botão não se arrasta nem conta como fixado.
        QCOMPARE(c.raiz()->property("fixados").toInt(), 3);
    }

    void aGradeMostraTodosOsAppsFiltraPelaBuscaEFechaAoAbrirUm()
    {
        Cena c(5);
        QQuickView sobre;
        sobre.resize(1000, 700);
        loadDockOverlay(sobre, &c.dock, c.ilha.look(), nullptr, &c.desfoque);
        QCOMPARE(sobre.status(), QQuickView::Ready);
        sobre.show();
        QVERIFY(QTest::qWaitForWindowExposed(&sobre));
        sobre.requestActivate();
        QQuickItem *raiz = sobre.rootObject();
        raiz->setProperty("menuDe", QStringLiteral("launcher"));
        QVERIFY(raiz->property("grade").toBool());
        QTRY_VERIFY(raiz->property("aberto").toBool()); // sem menu, mas não fecha: é a grade
        QQuickItem *busca = Cena::procura(raiz, QStringLiteral("buscaDaGrade"));
        QVERIFY(busca && busca->hasActiveFocus());
        // Todos os apps, em ordem, e o fundo cobre a tela (sobre o vidro: meio transparente, e o desfoque
        // pedido na tela toda).
        QTRY_VERIFY(Cena::procura(raiz, QStringLiteral("appDaGrade:app4.desktop")));
        QQuickItem *primeiro = Cena::procura(raiz, QStringLiteral("appDaGrade:app0.desktop"));
        QQuickItem *segundo = Cena::procura(raiz, QStringLiteral("appDaGrade:app1.desktop"));
        QVERIFY(Cena::meio(primeiro).x() < Cena::meio(segundo).x());
        const QImage imagem = sobre.grabWindow();
        const int alfa = imagem.pixelColor(5, 5).alpha();
        QVERIFY2(alfa > 100 && alfa < 180, qPrintable(QString::number(alfa)));
        QTRY_COMPARE(c.desfoque.regionOf(&sobre).boundingRect(), QRect(0, 0, 1000, 700));
        // Sem o desfoque, quase liso.
        c.dock.setBlurAvailable(false);
        QVERIFY(sobre.grabWindow().pixelColor(5, 5).alpha() > 230);
        // A busca filtra, sem maiúsculas.
        for (const char letra : {'A', 'P', 'P', ' ', '3'})
            QTest::keyClick(&sobre, letra, letra >= 'A' && letra <= 'Z' ? Qt::ShiftModifier : Qt::NoModifier);
        QTRY_VERIFY(!Cena::procura(raiz, QStringLiteral("appDaGrade:app0.desktop")));
        QVERIFY(Cena::procura(raiz, QStringLiteral("appDaGrade:app3.desktop")));
        // Enter abre o primeiro achado e a grade fecha.
        QTest::keyClick(&sobre, Qt::Key_Return);
        QCOMPARE(c.abertos, QStringList{QStringLiteral("app3.desktop")});
        QVERIFY(!raiz->property("aberto").toBool());
        // De novo: a busca volta vazia; o clique num app o abre e fecha.
        raiz->setProperty("menuDe", QStringLiteral("launcher"));
        QCOMPARE(busca->property("text").toString(), QString());
        QQuickItem *quarto = nullptr;
        QTRY_VERIFY((quarto = Cena::procura(raiz, QStringLiteral("appDaGrade:app4.desktop"))));
        QTest::mouseClick(&sobre, Qt::LeftButton, {}, Cena::meio(quarto));
        QCOMPARE(c.abertos.last(), QStringLiteral("app4.desktop"));
        QVERIFY(!raiz->property("aberto").toBool());
        // O clique fora de um ícone (no fundo, e num lugar vazio da grade) e o Esc fecham sem abrir nada.
        raiz->setProperty("menuDe", QStringLiteral("launcher"));
        QTest::mouseClick(&sobre, Qt::LeftButton, {}, QPoint(10, 10));
        QVERIFY(!raiz->property("aberto").toBool());
        raiz->setProperty("menuDe", QStringLiteral("launcher"));
        QQuickItem *grade = Cena::procura(raiz, QStringLiteral("gradeDeApps"));
        QTest::mouseClick(&sobre, Qt::LeftButton, {}, grade->mapToScene(QPointF(grade->width() - 20, grade->height() - 20)).toPoint());
        QVERIFY(!raiz->property("aberto").toBool());
        raiz->setProperty("menuDe", QStringLiteral("launcher"));
        QTest::keyClick(&sobre, Qt::Key_Escape);
        QVERIFY(!raiz->property("aberto").toBool());
        QCOMPARE(c.abertos.size(), 2);
    }

    // --- Arrastar (issue 07) ---

    void arrastarUmFixadoParaOLadoOMudaDeLugarSemAbrirOApp()
    {
        Cena c;
        const QPoint primeiro = Cena::meio(c.item(QStringLiteral("appDaDock:app0.desktop")));
        const QPoint terceiro = Cena::meio(c.item(QStringLiteral("appDaDock:app2.desktop")));
        QTest::mousePress(&c.janela, Qt::LeftButton, {}, primeiro);
        QTest::mouseMove(&c.janela, primeiro + QPoint(6, 0));
        QCOMPARE(c.raiz()->property("arrastado").toString(), QString()); // 6 px ainda é clique
        QTest::mouseMove(&c.janela, primeiro + QPoint(40, 0));
        QCOMPARE(c.raiz()->property("arrastado").toString(), QStringLiteral("app0.desktop"));
        QQuickItem *marca = c.item(QStringLiteral("marcaDoArrasto"));
        QVERIFY(marca && marca->isVisible());
        // No meio do arrasto a janela em foco muda e um app abre: o arrasto continua.
        c.dock.setWindows({c.janelaDe(QStringLiteral("solto"), QStringLiteral("{5}"))}, QStringLiteral("{5}"));
        QCOMPARE(c.raiz()->property("arrastado").toString(), QStringLiteral("app0.desktop"));
        QTest::mouseMove(&c.janela, QPoint(terceiro.x() + 4, primeiro.y()));
        // O ícone acompanha o mouse, e nada amplia enquanto isso.
        QQuickItem *app = c.item(QStringLiteral("appDaDock:app0.desktop"));
        QTRY_VERIFY(qAbs(Cena::meio(app).x() - (terceiro.x() + 4)) <= 2);
        c.avanca(1.0 / 60, 30);
        QCOMPARE(app->width(), 48.0);
        QTest::mouseRelease(&c.janela, Qt::LeftButton, {}, QPoint(terceiro.x() + 4, primeiro.y()));
        QCOMPARE(c.dock.pinned(), (QStringList{QStringLiteral("app1.desktop"), QStringLiteral("app2.desktop"), QStringLiteral("app0.desktop")}));
        QCOMPARE(c.raiz()->property("arrastado").toString(), QString());
        QVERIFY(c.abertos.isEmpty()); // soltar não é clique
        QVERIFY(!marca->isVisible());
        // Um app aberto e não fixado não se arrasta: o gesto acaba num clique comum.
        QQuickItem *solto = c.item(QStringLiteral("appDaDock:window:solto"));
        QVERIFY(solto);
        QTest::mousePress(&c.janela, Qt::LeftButton, {}, Cena::meio(solto));
        QTest::mouseMove(&c.janela, Cena::meio(solto) + QPoint(-15, 0));
        QCOMPARE(c.raiz()->property("arrastado").toString(), QString());
        QTest::mouseRelease(&c.janela, Qt::LeftButton, {}, Cena::meio(solto) + QPoint(-15, 0));
        QCOMPARE(c.dock.pinned().size(), 3);
    }

    void comOBotaoDosAppsArrastarUmaCasaAndaUmaCasa()
    {
        Cena c;
        c.dock.setLauncher(true);
        QTRY_VERIFY(c.item(QStringLiteral("appDaDock:launcher")));
        QQuickItem *primeiro = nullptr;
        QTRY_VERIFY((primeiro = c.item(QStringLiteral("appDaDock:app0.desktop"))) && Cena::meio(primeiro).x() > Cena::meio(c.item(QStringLiteral("appDaDock:launcher"))).x());
        const QPoint de = Cena::meio(primeiro);
        const QPoint segundo = Cena::meio(c.item(QStringLiteral("appDaDock:app1.desktop")));
        const QPoint terceiro = Cena::meio(c.item(QStringLiteral("appDaDock:app2.desktop")));
        QTest::mousePress(&c.janela, Qt::LeftButton, {}, de);
        QTest::mouseMove(&c.janela, de + QPoint(20, 0));
        QTest::mouseMove(&c.janela, QPoint(segundo.x(), de.y()));
        // A marca fica entre o segundo e o terceiro.
        QQuickItem *marca = c.item(QStringLiteral("marcaDoArrasto"));
        QTRY_VERIFY(qAbs(marca->mapToScene(QPointF(1, 0)).x() - (segundo.x() + terceiro.x()) / 2.0) <= 2);
        QTest::mouseRelease(&c.janela, Qt::LeftButton, {}, QPoint(segundo.x(), de.y()));
        QCOMPARE(c.dock.pinned(), (QStringList{QStringLiteral("app1.desktop"), QStringLiteral("app0.desktop"), QStringLiteral("app2.desktop")}));
        // E de volta: o último para o começo.
        QQuickItem *ultimo = c.item(QStringLiteral("appDaDock:app2.desktop"));
        const QPoint fim = Cena::meio(ultimo);
        QTest::mousePress(&c.janela, Qt::LeftButton, {}, fim);
        QTest::mouseMove(&c.janela, fim - QPoint(20, 0));
        QTest::mouseMove(&c.janela, QPoint(de.x(), fim.y()));
        QTest::mouseRelease(&c.janela, Qt::LeftButton, {}, QPoint(de.x(), fim.y()));
        QCOMPARE(c.dock.pinned().first(), QStringLiteral("app2.desktop"));
    }

    // --- Lixeira e menu (issue 05) ---

    void aLixeiraEUmIconeNoFimEOBotaoDireitoPedeOMenuDela()
    {
        Cena c;
        const int semLixeira = c.prateleira().width();
        c.dock.setTrash(true, false);
        // Mais uma linha (um respiro) e um ícone, com os espaços.
        QTRY_COMPARE(c.prateleira().width(), semLixeira + 8 + 8 + 48 + 8);
        QQuickItem *lixeira = c.item(QStringLiteral("appDaDock:trash"));
        QVERIFY(lixeira);
        QTRY_VERIFY(c.janela.width() > c.prateleira().right()); // a janela acompanha no quadro seguinte
        int abertas = 0;
        QObject::connect(&c.dock, &DockModel::trashOpenRequested, &c.janela, [&abertas] { ++abertas; });
        QTest::mouseClick(&c.janela, Qt::LeftButton, {}, Cena::meio(lixeira));
        QCOMPARE(abertas, 1);
        // O botão direito não abre nada: pede o menu, dizendo o item e o meio do ícone.
        QTest::mouseClick(&c.janela, Qt::RightButton, {}, Cena::meio(lixeira));
        QCOMPARE(abertas, 1);
        QCOMPARE(c.raiz()->property("menuPedido").toString(), QStringLiteral("trash"));
        QCOMPARE(c.raiz()->property("pedidos").toInt(), 1);
        QVERIFY(qAbs(c.raiz()->property("centroDoMenu").toReal() - Cena::meio(lixeira).x()) <= 1);
    }

    void oMenuAbrePorCimaDaDockEOCliqueForaOFecha()
    {
        Cena c;
        c.dock.setTrash(true, true);
        c.dock.setTrashState(false, true);
        QQuickView sobre;
        sobre.resize(800, 600);
        loadDockOverlay(sobre, &c.dock, c.ilha.look());
        QCOMPARE(sobre.status(), QQuickView::Ready);
        sobre.show();
        QVERIFY(QTest::qWaitForWindowExposed(&sobre));
        QQuickItem *raiz = sobre.rootObject();
        QVERIFY(!raiz->property("aberto").toBool());
        raiz->setProperty("ancora", 790.0); // perto da beira: o menu não sai da tela
        raiz->setProperty("chao", 500.0);
        raiz->setProperty("menuDe", QStringLiteral("trash"));
        QVERIFY(raiz->property("aberto").toBool());
        QQuickItem *menu = Cena::procura(raiz, QStringLiteral("menuDaDock"));
        QVERIFY(menu && menu->isVisible());
        QTRY_COMPARE(menu->height(), 2 * 30.0 + 12); // as linhas se arrumam no quadro seguinte
        const QRectF lugar = menu->mapRectToScene(QRectF(0, 0, menu->width(), menu->height()));
        QCOMPARE(lugar.bottom(), 500.0);
        QCOMPARE(lugar.right(), 792.0);
        QCOMPARE(lugar.height(), 2 * 30.0 + 12);
        QVERIFY(sobre.grabWindow().pixelColor(lugar.center().toPoint()).alpha() > 200);
        // "Esvaziar" pergunta e o menu fica; o clique seguinte vai ao modelo e o menu fecha.
        QSignalSpy esvazia(&c.dock, &DockModel::trashEmptyClicked);
        QQuickItem *linha = Cena::procura(raiz, QStringLiteral("linhaDoMenu:empty"));
        QVERIFY(linha);
        QTest::mouseClick(&sobre, Qt::LeftButton, {}, Cena::meio(linha));
        QCOMPARE(esvazia.size(), 1);
        QVERIFY(raiz->property("aberto").toBool());
        c.dock.setTrashState(true, true); // a lixeira perguntou
        linha = Cena::procura(raiz, QStringLiteral("linhaDoMenu:empty"));
        QTest::mouseClick(&sobre, Qt::LeftButton, {}, Cena::meio(linha));
        QCOMPARE(esvazia.size(), 2);
        QVERIFY(!raiz->property("aberto").toBool());
        // O clique fora e o Esc fecham sem pedir nada.
        raiz->setProperty("menuDe", QStringLiteral("trash"));
        QTest::mouseClick(&sobre, Qt::LeftButton, {}, QPoint(20, 20));
        QVERIFY(!raiz->property("aberto").toBool());
        raiz->setProperty("menuDe", QStringLiteral("trash"));
        QTest::keyClick(&sobre, Qt::Key_Escape);
        QVERIFY(!raiz->property("aberto").toBool());
        QCOMPARE(esvazia.size(), 2);
        // Um item sem menu não abre nada; e o menu fecha se o item some.
        raiz->setProperty("menuDe", QStringLiteral("nada"));
        QTRY_VERIFY(!raiz->property("aberto").toBool());
        raiz->setProperty("menuDe", QStringLiteral("trash"));
        c.dock.setTrash(false, false);
        QTRY_VERIFY(!raiz->property("aberto").toBool());
    }

    // --- Esconder (issue 04) ---

    void escondidaADockDesceParaForaESoABordaRecebeOMouse()
    {
        Cena c(3, QSize(1920, 1080), true);
        const QRect repouso = c.prateleira();
        QCOMPARE(c.raiz()->property("faixa").toInt(), repouso.height() + 2);
        QCOMPARE(c.raiz()->property("repouso").toSizeF().toSize(), repouso.size());
        // Numa dock que se esconde, a área do mouse vai até a borda da tela (2 px abaixo da prateleira).
        QCOMPARE(c.raiz()->property("areaDaDock").toRectF().toRect(), repouso.adjusted(0, 0, 0, 2));
        (void)c.janela.grabWindow();
        QTRY_VERIFY(!c.desfoque.regionOf(&c.janela).isEmpty());

        c.esconder.setWindows(false, true, false); // uma janela por cima
        c.avanca(0.11, 3);
        QVERIFY(c.esconder.shown());               // a espera de 400 ms
        c.avanca(0.11);
        QVERIFY(!c.esconder.shown());
        // A meio caminho (220 ms para sair): descendo.
        QVERIFY(c.prateleira().y() > repouso.y() && c.prateleira().y() < c.janela.height());
        c.avanca(0.1, 3);
        QVERIFY(c.prateleira().y() >= c.janela.height()); // fora da tela
        const QImage imagem = c.janela.grabWindow();
        QCOMPARE(imagem.pixelColor(repouso.center()).alpha(), 0);
        QTRY_VERIFY(c.desfoque.regionOf(&c.janela).isEmpty());
        // Só as duas últimas linhas, na largura da prateleira, recebem o mouse.
        const QRect borda(repouso.x(), c.janela.height() - 2, repouso.width(), 2);
        QCOMPARE(c.raiz()->property("areaDaDock").toRectF().toRect(), borda);
        QCOMPARE(dockInputRegion(c.janela), QRegion(borda));

        // O mouse na última linha a traz de volta e, parado ali, não a deixa ir embora.
        c.poeOMouseEm(QPoint(repouso.center().x(), c.janela.height() - 1));
        QVERIFY(c.esconder.hovered() && c.esconder.shown());
        c.avanca(0.1, 5);
        QCOMPARE(c.prateleira().y(), repouso.y()); // de volta ao lugar (mais larga: o mouse amplia os ícones)
        c.avanca(0.5, 4);
        QVERIFY(c.esconder.shown());
        // O mouse sai: espera e vai.
        c.poeOMouseEm(QPoint(1, 1));
        c.avanca(0.1, 10);
        QVERIFY(!c.esconder.shown());
        QVERIFY(c.prateleira().y() >= c.janela.height());
    }

    void semAnimacoesADockSomeEVoltaDeUmaVez()
    {
        Cena c(3, QSize(1920, 1080), true, true);
        c.ilha.setAnimations(true, 2, 100, 0);
        c.esconder.setWindows(false, true, false);
        c.avanca(0.5);
        QVERIFY(!c.esconder.shown());
        c.avanca(0.001);
        QVERIFY(c.prateleira().y() >= c.janela.height());
    }

    void comADockEscondidaOIconeQuePedeAtencaoEspiaSozinho()
    {
        Cena c(3, QSize(1920, 1080), true);
        c.dock.setWindows({}, QString()); // o script já respondeu
        c.dock.setWindows({c.janelaDe(QStringLiteral("app1"))}, QString());
        c.avanca(0.1, 20); // o pulo de abrir acabou
        c.esconder.setWindows(false, true, false);
        c.avanca(0.1, 10);
        QVERIFY(c.prateleira().y() >= c.janela.height());
        AppWindow pede = c.janelaDe(QStringLiteral("app1"));
        pede.attention = true;
        c.dock.setWindows({pede}, QString());
        c.avanca(0.1, 4); // subiu
        QQuickItem *app = c.item(QStringLiteral("appDaDock:app1.desktop"));
        const QRectF lugar = app->mapRectToScene(QRectF(0, 0, app->width(), app->height()));
        // Inteiro à mostra, a 10 px da borda quando no chão (aqui talvez no ar), e os outros escondidos.
        QVERIFY(lugar.bottom() <= c.janela.height() - 10 + 0.01 && lugar.top() >= 0);
        QQuickItem *outro = c.item(QStringLiteral("appDaDock:app0.desktop"));
        QVERIFY(outro->mapToScene(QPointF(0, 0)).y() >= c.janela.height());
        QVERIFY(!c.esconder.shown());
        // Depois dos pulos ele desce.
        c.avanca(0.1, 25);
        app = c.item(QStringLiteral("appDaDock:app1.desktop"));
        QVERIFY(app->mapToScene(QPointF(0, 0)).y() >= c.janela.height());
    }

    void semIconesNaoHaDock()
    {
        Cena c(0);
        QVERIFY(!c.raiz()->property("comItens").toBool());
        QVERIFY(c.raiz()->property("formasDoVidro").toList().isEmpty());
    }

    // Gurim OS: os modos da grade ("Pastas | Categorias"), a pasta por categoria e o menu do app com o
    // que mais se faz com ele. Com ILHA_PREVIA=<pasta>, salva as imagens (a prévia fora da tela).
    void aGradePorCategoriaJuntaOsAppsEOMenuDoAppTemOsItensDoGurim()
    {
        Cena c(0);
        QList<LauncherApp> lista;
        const QList<std::pair<QString, QString>> apps{{QStringLiteral("Xadrez"), QStringLiteral("Game;BoardGame;")},
                                                      {QStringLiteral("Paciência"), QStringLiteral("Game;CardGame;")},
                                                      {QStringLiteral("Planilha"), QStringLiteral("Office;Spreadsheet;")},
                                                      {QStringLiteral("Texto"), QStringLiteral("Office;WordProcessor;")},
                                                      {QStringLiteral("Terminal"), QStringLiteral("System;TerminalEmulator;")}};
        for (const auto &[nome, categorias] : apps) {
            LauncherApp a;
            a.id = nome.toLower() + QStringLiteral(".desktop");
            a.name = nome;
            a.categories = categorias;
            a.file = QStringLiteral("/usr/bin/") + nome.toLower();
            a.desktopPath = QStringLiteral("/apps/") + a.id;
            lista << a;
        }
        c.dock.setApps(lista);
        QQuickView sobre;
        sobre.resize(1000, 700);
        loadDockOverlay(sobre, &c.dock, c.ilha.look(), nullptr, &c.desfoque);
        QCOMPARE(sobre.status(), QQuickView::Ready);
        sobre.show();
        QVERIFY(QTest::qWaitForWindowExposed(&sobre));
        QQuickItem *raiz = sobre.rootObject();
        raiz->setProperty("menuDe", QStringLiteral("launcher"));
        const QString previa = qEnvironmentVariable("ILHA_PREVIA");
        auto salva = [&](const char *nome) {
            if (previa.isEmpty())
                return;
            QTest::qWait(600); // a grade abre com uma animação
            sobre.grabWindow().save(previa + QLatin1Char('/') + QLatin1String(nome) + QStringLiteral(".png"));
        };
        // No modo Pastas (o padrão), nenhuma pasta: as categorias não juntam nada.
        QTRY_VERIFY(Cena::procura(raiz, QStringLiteral("appDaGrade:xadrez.desktop")));
        QVERIFY(Cena::procura(raiz, QStringLiteral("modoDaGrade:auto"))->isVisible());
        QVERIFY(Cena::procura(raiz, QStringLiteral("modoDaGrade:categoria"))->isVisible());
        QVERIFY(!Cena::procura(raiz, QStringLiteral("appDaGrade:pasta:Jogos")));
        salva("grade-pastas");
        // O botão Categorias: os jogos, o escritório e o sistema em pastas, e o pedido para gravar.
        QSignalSpy pedido(&c.dock, &DockModel::groupModeRequested);
        QTest::mouseClick(&sobre, Qt::LeftButton, {}, Cena::meio(Cena::procura(raiz, QStringLiteral("modoDaGrade:categoria"))));
        QCOMPARE(pedido.size(), 1);
        QCOMPARE(c.dock.groupMode(), QStringLiteral("categoria"));
        QTRY_VERIFY(Cena::procura(raiz, QStringLiteral("appDaGrade:pasta:Jogos")));
        QVERIFY(Cena::procura(raiz, QStringLiteral("appDaGrade:pasta:Escritório")));
        QVERIFY(Cena::procura(raiz, QStringLiteral("appDaGrade:pasta:Sistema")));
        QVERIFY(!Cena::procura(raiz, QStringLiteral("appDaGrade:xadrez.desktop")));
        salva("grade-categorias");
        // O clique na pasta abre o painel dela com zoom, a partir da pasta; ao fim, inteiro e opaco.
        QTest::mouseClick(&sobre, Qt::LeftButton, {}, Cena::meio(Cena::procura(raiz, QStringLiteral("appDaGrade:pasta:Jogos"))));
        QQuickItem *painelDaPasta = Cena::procura(raiz, QStringLiteral("painelDaPasta"));
        if (!previa.isEmpty()) {
            QTest::qWait(90);
            sobre.grabWindow().save(previa + QStringLiteral("/pasta-abrindo.png"));
        }
        QTRY_COMPARE(raiz->property("aberturaDaPasta").toDouble(), 1.0);
        QVERIFY(painelDaPasta->isVisible());
        QCOMPARE(painelDaPasta->opacity(), 1.0);
        QVERIFY(Cena::procura(raiz, QStringLiteral("appDaPasta:xadrez.desktop")));
        salva("pasta-aberta");
        // O Esc fecha encolhendo de volta: o conteúdo fica até o fim e então some.
        QTest::keyClick(&sobre, Qt::Key_Escape);
        QVERIFY(painelDaPasta->isVisible());
        QTRY_VERIFY(!painelDaPasta->isVisible());
        QVERIFY(raiz->property("grade").toBool());
        // De volta ao modo Pastas, o botão direito num app abre o menu com os itens do Gurim.
        c.dock.requestGroupMode(QStringLiteral("auto"));
        QTRY_VERIFY(Cena::procura(raiz, QStringLiteral("appDaGrade:xadrez.desktop")));
        QTest::mouseClick(&sobre, Qt::RightButton, {}, Cena::meio(Cena::procura(raiz, QStringLiteral("appDaGrade:xadrez.desktop"))));
        QTRY_VERIFY(Cena::procura(raiz, QStringLiteral("menuDaDock"))->isVisible());
        for (const char *linha : {"pin", "desktop", "folder", "shortcut", "properties", "tofolder", "uninstall"})
            QVERIFY2(Cena::procura(raiz, QStringLiteral("linhaDoMenu:") + QLatin1String(linha)), linha);
        // "Editar o atalho" só com o kmenuedit instalado.
        QCOMPARE(Cena::procura(raiz, QStringLiteral("linhaDoMenu:edit")) != nullptr,
                 !QStandardPaths::findExecutable(QStringLiteral("kmenuedit")).isEmpty());
        salva("menu-do-app");
        // "Desinstalar…" pede ao aplicativo, com o .desktop e o programa.
        QSignalSpy comando(&c.dock, &DockModel::appCommandRequested);
        QTest::mouseClick(&sobre, Qt::LeftButton, {}, Cena::meio(Cena::procura(raiz, QStringLiteral("linhaDoMenu:uninstall"))));
        QCOMPARE(comando.size(), 1);
        QCOMPARE(comando.first(), (QVariantList{QStringLiteral("uninstall"), QStringLiteral("/apps/xadrez.desktop"), QStringLiteral("/usr/bin/xadrez")}));
        // "Mover para a pasta…" com um nome: a pasta é do usuário e vale até com um app só.
        QSignalSpy gravar(&c.dock, &DockModel::gridFoldersRequested);
        c.dock.moveToFolder(QStringLiteral("texto.desktop"), QStringLiteral("Meus"));
        QTRY_VERIFY(Cena::procura(raiz, QStringLiteral("appDaGrade:pasta:Meus")));
        QCOMPARE(gravar.size(), 1);
        QCOMPARE(gravar.first().first().toString(), QStringLiteral("texto.desktop\tMeus"));
        salva("grade-pasta-do-usuario");
    }

    void jogosDasLojasCriamPastasPorOrigemMesmoComUmSoJogo()
    {
        Cena c(0);
        QList<LauncherApp> jogos;
        auto adiciona = [&jogos](const QString &id, const QString &nome, const QString &exec, const QString &path) {
            LauncherApp app;
            app.id = id;
            app.name = nome;
            app.exec = exec;
            app.categories = QStringLiteral("Game;ActionGame;");
            app.desktopPath = path;
            jogos << app;
        };
        adiciona(QStringLiteral("steam_app_227300.desktop"), QStringLiteral("Euro Truck Simulator 2"),
                 QStringLiteral("steam steam://rungameid/227300"),
                 QStringLiteral("/home/test/.local/share/applications/steam_app_227300.desktop"));
        adiciona(QStringLiteral("steam.desktop"), QStringLiteral("Install Steam"),
                 QStringLiteral("sh -c 'STEAM_FRAME_FORCE_CLOSE=1 steam %U'"),
                 QStringLiteral("/home/test/.local/share/applications/steam.desktop"));
        adiciona(QStringLiteral("heroic-hades.desktop"), QStringLiteral("Hades"),
                 QStringLiteral("heroic://launch/legendary/Hades"),
                 QStringLiteral("/home/test/.local/share/applications/heroic/hades.desktop"));
        adiciona(QStringLiteral("itch-celeste.desktop"), QStringLiteral("Celeste"),
                 QStringLiteral("itch://launch/celeste"),
                 QStringLiteral("/home/test/.local/share/applications/celeste.desktop"));
        c.dock.setApps(jogos);

        QQuickView sobre;
        sobre.resize(1000, 700);
        loadDockOverlay(sobre, &c.dock, c.ilha.look(), nullptr, &c.desfoque);
        QCOMPARE(sobre.status(), QQuickView::Ready);
        sobre.show();
        QVERIFY(QTest::qWaitForWindowExposed(&sobre));
        QQuickItem *raiz = sobre.rootObject();
        raiz->setProperty("menuDe", QStringLiteral("launcher"));
        QTRY_VERIFY(Cena::procura(raiz, QStringLiteral("appDaGrade:pasta:Steam")));
        QVERIFY(Cena::procura(raiz, QStringLiteral("appDaGrade:pasta:Heroic Games")));
        QVERIFY(Cena::procura(raiz, QStringLiteral("appDaGrade:pasta:itch.io")));
        QVERIFY(!Cena::procura(raiz, QStringLiteral("appDaGrade:pasta:Outros jogos")));
    }

    void buscaDaGradeMostraPreviewPropriedadesEIconeFallback()
    {
        QTemporaryDir arquivos(QCoreApplication::applicationDirPath() + QStringLiteral("/preview-busca-XXXXXX"));
        QVERIFY(arquivos.isValid());
        const QString caminho = arquivos.filePath(QStringLiteral("manual do usuário.png"));
        QImage amostra(480, 320, QImage::Format_ARGB32_Premultiplied);
        amostra.fill(QColor(QStringLiteral("#3979d0")));
        QVERIFY(amostra.save(caminho));
        const QUrl url = QUrl::fromLocalFile(caminho);
        FakeRunnerSearch busca;
        busca.setResults({QVariantMap{{QStringLiteral("id"), QStringLiteral("local:teste")},
                                      {QStringLiteral("matchId"), QStringLiteral("local:teste")},
                                      {QStringLiteral("name"), QStringLiteral("manual do usuário.png")},
                                      {QStringLiteral("icon"), QStringLiteral("image-x-generic")},
                                      {QStringLiteral("subtitle"), QStringLiteral("Downloads")},
                                      {QStringLiteral("source"), QStringLiteral("file")},
                                      {QStringLiteral("url"), url.toString()},
                                      {QStringLiteral("path"), caminho},
                                      {QStringLiteral("props"), QStringLiteral("4 KiB · hoje")}}});

        Cena c(0);
        QQuickView sobre;
        sobre.resize(1000, 700);
        sobre.engine()->addImageProvider(QStringLiteral("miniatura"), new ThumbProvider);
        loadDockOverlay(sobre, &c.dock, c.ilha.look(), nullptr, &c.desfoque);
        QCOMPARE(sobre.status(), QQuickView::Ready);
        sobre.show();
        QVERIFY(QTest::qWaitForWindowExposed(&sobre));
        QQuickItem *raiz = sobre.rootObject();
        raiz->setProperty("menuDe", QStringLiteral("launcher"));
        raiz->setProperty("buscaGlobal", QVariant::fromValue(static_cast<QObject *>(&busca)));
        QQuickItem *campo = Cena::procura(raiz, QStringLiteral("buscaDaGrade"));
        QVERIFY(campo);
        campo->setProperty("text", QStringLiteral("manual"));
        QQuickItem *painel = Cena::procura(raiz, QStringLiteral("detalhesDoArquivoSelecionado"));
        QTRY_VERIFY(painel && painel->isVisible());
        QQuickItem *preview = Cena::procura(raiz, QStringLiteral("previewDoArquivoSelecionado"));
        QTRY_VERIFY(preview && preview->isVisible());
        QCOMPARE(Cena::procura(raiz, QStringLiteral("caminhoDoArquivoSelecionado"))->property("text").toString(), caminho);
        const QString previa = qEnvironmentVariable("ILHA_PREVIA");
        if (!previa.isEmpty()) {
            QDir().mkpath(previa);
            sobre.grabWindow().save(previa + QStringLiteral("/grade-busca-arquivo.png"));
        }
    }

    // Gurim OS: o nome do app sob o mouse e os cinco estilos de marca, sobre um papel de parede claro e
    // um escuro. A tinta da prateleira (marcas, separador) segue a faixa de baixo do papel de parede vista
    // através do fundo da prateleira; o nome, numa bolha opaca, fica na cor do tema. Com
    // ILHA_PREVIA=<pasta>, salva cada caso.
    void aDockSeLeSobrePapelDeParedeClaroEEscuro()
    {
        const QString previa = qEnvironmentVariable("ILHA_PREVIA");
        // O luma do papel de parede como o PlasmaWallpaper mede, e o contraste do WCAG (sRGB linearizado).
        auto luz = [](QColor c) { return 0.299 * c.redF() + 0.587 * c.greenF() + 0.114 * c.blueF(); };
        auto relativa = [](QColor c) {
            auto lin = [](double v) { return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
            return 0.2126 * lin(c.redF()) + 0.7152 * lin(c.greenF()) + 0.0722 * lin(c.blueF());
        };
        auto contraste = [&](QColor a, QColor b) {
            const double x = relativa(a), y = relativa(b);
            return (std::max(x, y) + 0.05) / (std::min(x, y) + 0.05);
        };
        for (const bool claro : {false, true}) {
            for (int estilo = 0; estilo < 5; ++estilo) {
                Cena c(5);
                const QColor parede = claro ? QColor(0xEC, 0xE6, 0xD6) : QColor(0x10, 0x18, 0x24);
                c.janela.setColor(parede);
                c.ilha.look()->setWallpaperBands(luz(parede), luz(parede));
                DockLook look;
                look.indicator = estilo;
                look.labels = true;
                look.glassStyle = 1; // o "Vidro da Ilha" do Gurim: a tinta fosca da ilha
                c.dock.setLook(look);
                c.dock.setWindows({c.janelaDe(QStringLiteral("app1")), c.janelaDe(QStringLiteral("app3"), QStringLiteral("{2}"))},
                                  QStringLiteral("{1}"));
                c.poeOMouseEm(Cena::meio(c.item(QStringLiteral("appDaDock:app2.desktop"))));
                QTest::qWait(220); // o nome aparece com um fade
                QQuickItem *rotulo = c.item(QStringLiteral("rotuloDaDock"));
                QVERIFY(rotulo && rotulo->isVisible());
                QCOMPARE(rotulo->property("texto").toString(), QStringLiteral("App 2"));
                const QImage foto = c.janela.grabWindow();
                if (!previa.isEmpty())
                    foto.save(previa + QStringLiteral("/dock-%1-marca%2.png").arg(claro ? QStringLiteral("claro") : QStringLiteral("escuro")).arg(estilo));
                // A tinta contra o que se vê da prateleira (a ponta esquerda, sem ícone).
                const QColor tinta = c.raiz()->property("tinta").value<QColor>();
                const QRect p = c.prateleira();
                const QColor fundoDaPrateleira = foto.pixelColor(p.left() + 4, p.center().y());
                QVERIFY2(contraste(tinta, fundoDaPrateleira) >= 3.0,
                         qPrintable(QStringLiteral("estilo %1 %2: tinta %3 sobre %4").arg(estilo).arg(claro)
                                        .arg(tinta.name(), fundoDaPrateleira.name())));
                // O nome, na bolha opaca, na cor do tema (não muda com o papel de parede).
                QCOMPARE(c.raiz()->property("tintaSolida").value<QColor>(), c.ilha.look()->solidText());
            }
        }
    }
};

ILHA_TEST_MAIN(TesteDockImagem)
#include "teste_dock_imagem.moc"
