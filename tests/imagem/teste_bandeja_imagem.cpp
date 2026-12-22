// A bandeja desenhada: os ícones dos aplicativos na pílula, o nome na dica, e o clique, o
// botão do meio e a roda chegando à fonte simulada com o ponto da tela.
#include "aplicativo/tray_binding.h"
#include "apoio/fake_tray_source.h"
#include "apoio/teste.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QImage>
#include <QQuickItem>
#include <QQuickView>
#include <QWheelEvent>

struct Cena {
    FakeTraySource bandeja;
    IslandModel modelo;
    QQuickView ilha;
    QQuickView painel;

    Cena()
    {
        bindTraySource(bandeja, modelo);
        modelo.tray()->setArrangement(QStringLiteral("um\ndois"), QString()); // na pílula
        modelo.setLocale(QLocale(QLocale::Portuguese, QLocale::Brazil));
        modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 1, 50)));
        modelo.controlCenter()->setItemWanted(false);
        loadIslandSurface(ilha, &modelo, QSize(800, 520)); // larga o bastante para a pílula com os doze não rolar
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(800, 520);
        loadPanelSurface(painel, &modelo, ilha.rootObject());
    }
    QList<QQuickItem *> noPainel(const QString &nome) const
    {
        QList<QQuickItem *> achados;
        procura(painel.rootObject(), nome, achados);
        std::sort(achados.begin(), achados.end(),
                  [](QQuickItem *a, QQuickItem *b) { return a->mapToScene({}).y() < b->mapToScene({}).y(); });
        return achados;
    }
    void roda(const QPoint &onde, int dy)
    {
        QWheelEvent roda(onde, ilha.mapToGlobal(onde), QPoint(), QPoint(0, dy), Qt::NoButton, {}, Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(&ilha, &roda);
    }
    // Pressiona em `de`, passa do limiar e solta em `ate`, em passos, na janela `w`.
    static void arrasta(QWindow *w, QPoint de, QPoint ate)
    {
        QTest::mousePress(w, Qt::LeftButton, {}, de);
        for (int i = 1; i <= 8; ++i)
            QTest::mouseMove(w, de + (ate - de) * i / 8, 10);
        QTest::mouseRelease(w, Qt::LeftButton, {}, ate, 10);
    }
    QStringList nomes() const
    {
        QStringList out;
        for (QQuickItem *i : icones())
            out << i->property("nome").toString();
        return out;
    }
    void anda() { QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, 5)); }
    // O relógio da ilha: a espera das dicas anda por ele (mod: 119737-119740).
    void passa(double segundos) { QMetaObject::invokeMethod(ilha.rootObject(), "avancar", Q_ARG(QVariant, segundos)); }
    void clicaNoPainel(QQuickItem *i)
    {
        (void)painel.grabWindow();
        QTest::mouseClick(&painel, Qt::LeftButton, {}, i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint());
        anda();
    }

    static void procura(QQuickItem *em, const QString &nome, QList<QQuickItem *> &achados)
    {
        if (em->objectName() == nome && em->isVisible())
            achados.append(em);
        for (QQuickItem *filho : em->childItems())
            procura(filho, nome, achados);
    }
    QList<QQuickItem *> icones() const
    {
        QList<QQuickItem *> achados;
        procura(ilha.rootObject(), QStringLiteral("iconeDaBandeja"), achados);
        std::sort(achados.begin(), achados.end(), [](QQuickItem *a, QQuickItem *b) { return a->x() < b->x(); });
        return achados;
    }
    QPoint meio(QQuickItem *i) const { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
    QPoint naTela(QQuickItem *i) const { return i->mapToGlobal(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
    QQuickItem *item(const char *nome) const { return ilha.rootObject()->findChild<QQuickItem *>(QLatin1String(nome)); }
    QRgb cor(const QPoint &onde) { return ilha.grabWindow().pixel(onde); }
    int larguraDaPilula() const { return ilha.rootObject()->property("pilulaAberta").toRectF().toRect().width(); }
};

class TesteBandejaImagem : public QObject {
    Q_OBJECT

private slots:
    void osIconesDosAplicativosAparecemNaPilula()
    {
        Cena cena;
        const int semBandeja = cena.larguraDaPilula();
        QCOMPARE(cena.icones().size(), 0);
        cena.bandeja.set({FakeTraySource::item(QStringLiteral("um")),
                          FakeTraySource::item(QStringLiteral("dois"), TrayItem::Active, qRgb(0, 255, 0))});
        QTRY_COMPARE(cena.icones().size(), 2);
        QTRY_COMPARE(cena.cor(cena.meio(cena.icones()[0])), qRgb(255, 0, 0));
        QTRY_COMPARE(cena.cor(cena.meio(cena.icones()[1])), qRgb(0, 255, 0));
        // Dois ícones a mais: duas vagas de 26 e dois espaços de 6, a 100%.
        QCOMPARE(cena.larguraDaPilula(), semBandeja + 2 * (26 + 6));
        // Antes do relógio, na ordem do mod.
        QVERIFY(cena.icones()[1]->mapToScene({}).x() < cena.item("hora")->mapToScene({}).x());
    }

    void oIconeQueMudaEDesenhadoDeNovo()
    {
        Cena cena;
        cena.bandeja.set({FakeTraySource::item(QStringLiteral("um"))});
        QTRY_COMPARE(cena.icones().size(), 1);
        QTRY_COMPARE(cena.cor(cena.meio(cena.icones()[0])), qRgb(255, 0, 0));
        cena.bandeja.set({FakeTraySource::item(QStringLiteral("um"), TrayItem::Active, qRgb(0, 0, 255))});
        QTRY_COMPARE(cena.cor(cena.meio(cena.icones()[0])), qRgb(0, 0, 255));
        cena.bandeja.set({FakeTraySource::item(QStringLiteral("um"), TrayItem::Passive)});
        QTRY_COMPARE(cena.icones().size(), 0);
    }

    // A dica espera o tempo de clique duplo (119737-119740); com outra à mostra, a troca é na hora (119735).
    void aDicaEsperaOTempoDeCliqueDuploETrocaNaHora()
    {
        Cena cena;
        cena.bandeja.set({FakeTraySource::item(QStringLiteral("um")), FakeTraySource::item(QStringLiteral("dois"))});
        QTRY_COMPARE(cena.icones().size(), 2);
        QQuickItem *dica = cena.item("dica");
        const double espera = cena.ilha.rootObject()->property("esperaDasDicas").toDouble();
        QVERIFY(espera > 0);
        QTest::mouseMove(&cena.ilha, cena.meio(cena.icones()[0]));
        QVERIFY(!dica->isVisible());
        cena.passa(espera * 0.9);
        QVERIFY(!dica->isVisible());
        cena.passa(espera * 0.2);
        QVERIFY(dica->isVisible());
        QCOMPARE(dica->property("text").toString(), QStringLiteral("Aplicativo um"));
        // Outra dica à mostra: a seguinte vem sem esperar.
        QTest::mouseMove(&cena.ilha, cena.meio(cena.icones()[1]));
        QVERIFY(dica->isVisible());
        QCOMPARE(dica->property("text").toString(), QStringLiteral("Aplicativo dois"));
        // Fora da pílula some, e a próxima espera de novo.
        cena.passa(0.1);
        QTest::mouseMove(&cena.ilha, QPoint(1, cena.ilha.height() - 1));
        QVERIFY(dica->isVisible()); // encolhe até sumir (mod: kTipOut)
        cena.passa(0.2);
        QVERIFY(!dica->isVisible());
        QTest::mouseMove(&cena.ilha, cena.meio(cena.icones()[0]));
        QVERIFY(!dica->isVisible());
    }

    // Mod 117064-117183: a dica cresce da borda junto à pílula (a de cima, com a pílula em cima) com a
    // mola, o fundo aparece 1,6 vezes mais rápido e o texto, de 0,3 a 0,8; sai encolhendo em 0,15 s,
    // com o texto e o lugar de antes.
    void aDicaCresceDoIconeESaiEncolhendo()
    {
        Cena cena;
        cena.bandeja.set({FakeTraySource::item(QStringLiteral("um")), FakeTraySource::item(QStringLiteral("dois"))});
        QTRY_COMPARE(cena.icones().size(), 2);
        QQuickItem *dica = cena.item("dica");
        const double espera = cena.ilha.rootObject()->property("esperaDasDicas").toDouble();
        QTest::mouseMove(&cena.ilha, cena.meio(cena.icones()[0]));
        cena.passa(espera * 1.1);
        QVERIFY(dica->isVisible());
        QQuickItem *bolha = nullptr;
        for (QQuickItem *filho : dica->childItems())
            if (filho->objectName() == QLatin1String("bolhaDaDica"))
                bolha = filho;
        QVERIFY(bolha);
        // Começa um ponto na borda: sem tamanho e sem cor.
        QVERIFY(bolha->width() < 1 && bolha->height() < 1);
        QCOMPARE(bolha->y(), 0.0);
        cena.passa(0.05);
        const qreal largura1 = bolha->width();
        QVERIFY(largura1 > 1 && largura1 < dica->width());
        QVERIFY(bolha->height() < dica->height());
        const qreal fundo1 = bolha->property("color").value<QColor>().alphaF();
        QVERIFY(fundo1 > 0 && fundo1 < 1);
        // O texto ainda apagado (começa em 0,3).
        QQuickItem *texto = bolha->childItems().value(0);
        QVERIFY(texto);
        QVERIFY(texto->property("color").value<QColor>().alphaF() < 0.5);
        cena.passa(0.1);
        QVERIFY(bolha->width() > largura1);
        // Assentada: do tamanho inteiro (a mola não deixa passar da conta).
        cena.passa(1);
        QCOMPARE(bolha->width(), dica->width());
        QCOMPARE(bolha->height(), dica->height());
        QCOMPARE(bolha->y(), 0.0);
        // Saindo: encolhe com o texto e o lugar de antes, mesmo com o mouse fora.
        const qreal x = dica->x();
        QTest::mouseMove(&cena.ilha, QPoint(1, cena.ilha.height() - 1));
        QVERIFY(dica->isVisible());
        cena.passa(0.075);
        QVERIFY(dica->isVisible());
        QVERIFY(bolha->width() < dica->width());
        QCOMPARE(dica->property("text").toString(), QStringLiteral("Aplicativo um"));
        QCOMPARE(dica->x(), x);
        cena.passa(0.1);
        QVERIFY(!dica->isVisible());
    }

    // Sem animações (nível 2) a dica entra e sai na hora, mas nas parciais ela anima: o mod mede
    // kTipIn e kTipOut com AnimationSeconds sem ser decoração (2956-2962).
    void semAnimacoesADicaEntraESaiNaHora()
    {
        Cena cena;
        cena.modelo.setAnimations(true, 2, 100, 0);
        cena.bandeja.set({FakeTraySource::item(QStringLiteral("um")), FakeTraySource::item(QStringLiteral("dois"))});
        QTRY_COMPARE(cena.icones().size(), 2);
        QQuickItem *dica = cena.item("dica");
        const double espera = cena.ilha.rootObject()->property("esperaDasDicas").toDouble();
        QTest::mouseMove(&cena.ilha, cena.meio(cena.icones()[0]));
        cena.passa(espera * 1.1);
        QVERIFY(dica->isVisible());
        QCOMPARE(dica->property("quanto").toDouble(), 1.0);
        QTest::mouseMove(&cena.ilha, QPoint(1, cena.ilha.height() - 1));
        QVERIFY(!dica->isVisible());
    }

    void oNomeDoAplicativoApareceSobOIcone()
    {
        Cena cena;
        cena.bandeja.set({FakeTraySource::item(QStringLiteral("um")), FakeTraySource::item(QStringLiteral("dois"))});
        QTRY_COMPARE(cena.icones().size(), 2);
        QQuickItem *dica = cena.item("dica");
        QTest::mouseMove(&cena.ilha, cena.meio(cena.icones()[1]));
        cena.passa(0.5);
        QTRY_VERIFY(dica->isVisible());
        QCOMPARE(dica->property("text").toString(), QStringLiteral("Aplicativo dois"));
        // Sob a pílula e inteira dentro da superfície.
        const QRectF bolha(dica->mapToScene({}), dica->size());
        QVERIFY(bolha.top() > cena.icones()[1]->mapToScene({0, cena.icones()[1]->height()}).y());
        QTRY_VERIFY(QRectF(0, 0, cena.ilha.width(), cena.ilha.height()).contains(QRectF(dica->mapToScene({}), dica->size())));
    }

    // Um aplicativo que muda de ícone não atrapalha o mouse sobre outro: a dica fica e o
    // clique começado antes da mudança chega.
    void aMudancaDeOutroIconeNaoAtrapalhaOMouse()
    {
        Cena cena;
        cena.bandeja.set({FakeTraySource::item(QStringLiteral("um")), FakeTraySource::item(QStringLiteral("dois"))});
        QTRY_COMPARE(cena.icones().size(), 2);
        const QPoint um = cena.meio(cena.icones()[0]);
        QTest::mouseMove(&cena.ilha, um);
        QTRY_VERIFY(cena.item("dica")->isVisible());
        cena.bandeja.set({FakeTraySource::item(QStringLiteral("um")),
                          FakeTraySource::item(QStringLiteral("dois"), TrayItem::Active, qRgb(0, 0, 255))});
        QTRY_COMPARE(cena.cor(cena.meio(cena.icones()[1])), qRgb(0, 0, 255));
        QVERIFY(cena.item("dica")->isVisible());
        QCOMPARE(cena.item("dica")->property("text").toString(), QStringLiteral("Aplicativo um"));
        QTest::mousePress(&cena.ilha, Qt::LeftButton, {}, um);
        cena.bandeja.set({FakeTraySource::item(QStringLiteral("um")), FakeTraySource::item(QStringLiteral("dois"))});
        QTest::mouseRelease(&cena.ilha, Qt::LeftButton, {}, um);
        QCOMPARE(cena.bandeja.writes.size(), 1);
        QVERIFY(cena.bandeja.writes[0].startsWith(QLatin1String("ativar um ")));
    }

    void oCliqueEARodaChegamAoAplicativoEOBotaoDoMeioSoltaDaPilula()
    {
        Cena cena;
        cena.bandeja.set({FakeTraySource::item(QStringLiteral("um")), FakeTraySource::item(QStringLiteral("dois"))});
        QTRY_COMPARE(cena.icones().size(), 2);
        QQuickItem *dois = cena.icones()[1];
        const QPoint p = cena.naTela(dois);
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, cena.meio(dois));
        cena.roda(cena.meio(dois), -120);
        QTest::mouseClick(&cena.ilha, Qt::MiddleButton, {}, cena.meio(dois));
        const QString ponto = QStringLiteral("%1 %2").arg(p.x()).arg(p.y());
        QCOMPARE(cena.bandeja.writes, (QStringList{QStringLiteral("ativar dois ") + ponto,
                                                   QStringLiteral("rolar dois -120 vertical")}));
        // O do meio soltou o "dois" da pílula: ele vai para "⋯", sem chamar o aplicativo.
        QTRY_COMPARE(cena.icones().size(), 1);
        QVERIFY(cena.item("maisDaBandeja")->isVisible());
        // O clique no ícone não abre painel nenhum da ilha.
        QCOMPARE(cena.modelo.property("openPanel").toString(), QString());
    }

    // "⋯" com os não fixados; no estilo Na pílula, eles abrem ao lado dele, doze por vez, e a
    // roda sobre eles rola a lista.
    void osNaoFixadosAbremDeLadoAPartirDoMais()
    {
        Cena cena;
        QList<TrayItem> items{FakeTraySource::item(QStringLiteral("um"))};
        for (int i = 0; i < 14; ++i)
            items << FakeTraySource::item(QStringLiteral("x%1").arg(i), TrayItem::Active, qRgb(0, 0, 255));
        cena.bandeja.set(items);
        QTRY_COMPARE(cena.icones().size(), 1);
        QQuickItem *mais = cena.item("maisDaBandeja");
        QVERIFY(mais->isVisible());
        QVERIFY(mais->mapToScene({}).x() < cena.icones()[0]->mapToScene({}).x());
        const int fechada = cena.larguraDaPilula();
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, cena.meio(mais));
        QTRY_COMPARE(cena.icones().size(), 13);
        QTRY_COMPARE(cena.larguraDaPilula(), fechada + 12 * (26 + 6));
        QCOMPARE(cena.icones()[0]->property("nome").toString(), QStringLiteral("Aplicativo x0"));
        cena.roda(cena.meio(cena.icones()[0]), -120);
        QTRY_COMPARE(cena.icones()[0]->property("nome").toString(), QStringLiteral("Aplicativo x2"));
        QCOMPARE(cena.bandeja.writes, QStringList()); // a roda rolou a lista, não foi ao aplicativo
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, cena.meio(mais));
        QTRY_COMPARE(cena.icones().size(), 1);
    }

    // Grade e Com nomes: os não fixados abrem em um painel sob a pílula; o botão do meio os fixa.
    void aGradeAbreSobAPilulaEOBotaoDoMeioFixa()
    {
        Cena cena;
        cena.modelo.tray()->setListOptions(1, 3, 12, false);
        cena.bandeja.set({FakeTraySource::item(QStringLiteral("um")), FakeTraySource::item(QStringLiteral("a")),
                          FakeTraySource::item(QStringLiteral("b")), FakeTraySource::item(QStringLiteral("c")),
                          FakeTraySource::item(QStringLiteral("d"))});
        QTRY_COMPARE(cena.icones().size(), 1);
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, cena.meio(cena.item("maisDaBandeja")));
        QCOMPARE(cena.modelo.property("openPanel").toString(), QStringLiteral("trayList"));
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        cena.anda();
        QList<QQuickItem *> celulas = cena.noPainel(QStringLiteral("iconeDaLista"));
        QCOMPARE(celulas.size(), 4);
        // Três colunas: o quarto começa a segunda linha, sob o primeiro.
        QCOMPARE(celulas[3]->x(), celulas[0]->x());
        QVERIFY(celulas[3]->y() > celulas[0]->y());
        (void)cena.painel.grabWindow();
        const QPoint b = celulas[1]->mapToScene(QPointF(20, 20)).toPoint();
        QTest::mouseClick(&cena.painel, Qt::MiddleButton, {}, b);
        QTRY_COMPARE(cena.icones().size(), 2);
        QTRY_COMPARE(cena.noPainel(QStringLiteral("iconeDaLista")).size(), 3);
        QCOMPARE(cena.bandeja.writes, QStringList());
        // De uma célula direto para a vizinha: o alfinete aparece na vizinha.
        celulas = cena.noPainel(QStringLiteral("iconeDaLista"));
        QTest::mouseMove(&cena.painel, celulas[0]->mapToScene(QPointF(20, 20)).toPoint());
        QTest::mouseMove(&cena.painel, celulas[1]->mapToScene(QPointF(20, 20)).toPoint());
        cena.modelo.advanceTime(2);
        QTRY_COMPARE(cena.noPainel(QStringLiteral("alfinete")).size(), 1);
        QCOMPARE(cena.modelo.tray()->property("pinShown").toString(), QStringLiteral("c"));
    }

    // Seis ícones numa fileira (colunas = 6) e a dica abaixo deles, sem sobrepor (issue 133).
    void aDicaDaListaFicaAbaixoDosIcones()
    {
        Cena cena;
        cena.modelo.tray()->setListOptions(1, 6, 12, false);
        QList<TrayItem> items{FakeTraySource::item(QStringLiteral("um"))};
        for (int i = 0; i < 6; ++i)
            items << FakeTraySource::item(QStringLiteral("x%1").arg(i));
        cena.bandeja.set(items);
        QTRY_COMPARE(cena.icones().size(), 1);
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, cena.meio(cena.item("maisDaBandeja")));
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        cena.anda();
        const QList<QQuickItem *> celulas = cena.noPainel(QStringLiteral("iconeDaLista"));
        QCOMPARE(celulas.size(), 6);
        const QList<QQuickItem *> dicas = cena.noPainel(QStringLiteral("dicaDaLista"));
        QCOMPARE(dicas.size(), 1);
        QVERIFY2(dicas[0]->mapToScene({}).y() >= celulas[0]->mapToScene({}).y() + celulas[0]->height(),
                 "a dica fica abaixo da fileira de ícones");
        QVERIFY(dicas[0]->height() > 0);
    }

    // Ctrl + arrastar sobre um ícone continua sendo o do grupo inteiro (islandOrderDrag).
    void ctrlEArrastarSobreUmIconeLevaOGrupo()
    {
        Cena cena;
        cena.modelo.setOrderDrag(true);
        cena.modelo.setProperty("heldModifiers", int(Qt::ControlModifier));
        cena.bandeja.set({FakeTraySource::item(QStringLiteral("um")), FakeTraySource::item(QStringLiteral("dois"))});
        QTRY_COMPARE(cena.icones().size(), 2);
        const QPoint hora = cena.item("hora")->mapToScene(QPointF(cena.item("hora")->width() + 30, 10)).toPoint();
        Cena::arrasta(&cena.ilha, cena.meio(cena.icones()[0]), QPoint(hora.x(), cena.meio(cena.icones()[0]).y()));
        QTRY_COMPARE(cena.modelo.items(), (QStringList{"clock", "tray"}));
        QCOMPARE(cena.modelo.tray()->property("items").toList().size(), 2);
        QCOMPARE(cena.modelo.tray()->items().value(0).toMap().value(QStringLiteral("id")).toString(), QStringLiteral("um"));
        QCOMPARE(cena.bandeja.writes, QStringList());
    }

    // O alfinete aparece depois de dois segundos com o mouse no ícone; clicado, solta da pílula.
    void oAlfineteApareceDepoisDeDoisSegundos()
    {
        Cena cena;
        cena.bandeja.set({FakeTraySource::item(QStringLiteral("um")), FakeTraySource::item(QStringLiteral("dois"))});
        QTRY_COMPARE(cena.icones().size(), 2);
        QQuickItem *dois = cena.icones()[1];
        QTest::mouseMove(&cena.ilha, cena.meio(dois));
        QTRY_COMPARE(cena.modelo.tray()->property("pinShown").toString(), QString());
        cena.modelo.advanceTime(1);
        QList<QQuickItem *> alfinetes;
        Cena::procura(cena.ilha.rootObject(), QStringLiteral("alfinete"), alfinetes);
        QCOMPARE(alfinetes.size(), 0);
        cena.modelo.advanceTime(1);
        Cena::procura(cena.ilha.rootObject(), QStringLiteral("alfinete"), alfinetes);
        QTRY_COMPARE(alfinetes.size(), 1);
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, cena.meio(alfinetes[0]));
        QTRY_COMPARE(cena.icones().size(), 1);
        QCOMPARE(cena.bandeja.writes, QStringList());
    }

    // Arrastar um ícone o leva a outro lugar da bandeja, sem chamar o aplicativo e sem mover a
    // pílula (que, com a opção, se arrasta pelo resto dela).
    void arrastarReordenaOsIconesNaPilula()
    {
        Cena cena;
        cena.modelo.setFreeDrag(true);
        cena.bandeja.set({FakeTraySource::item(QStringLiteral("um")), FakeTraySource::item(QStringLiteral("dois"))});
        QTRY_COMPARE(cena.icones().size(), 2);
        const double x = cena.modelo.property("placeX").toDouble();
        Cena::arrasta(&cena.ilha, cena.meio(cena.icones()[1]), cena.meio(cena.icones()[0]) - QPoint(8, 0));
        QTRY_COMPARE(cena.nomes(), (QStringList{"Aplicativo dois", "Aplicativo um"}));
        QCOMPARE(cena.bandeja.writes, QStringList());
        QCOMPARE(cena.modelo.property("placeX").toDouble(), x);
        QVERIFY(!cena.modelo.property("dragging").toBool());
        // Para fora da pílula: volta à lista dos não fixados.
        QQuickItem *um = cena.icones()[1];
        Cena::arrasta(&cena.ilha, cena.meio(um), cena.meio(um) + QPoint(0, 80));
        QTRY_COMPARE(cena.nomes(), QStringList{"Aplicativo dois"});
        QVERIFY(cena.item("maisDaBandeja")->isVisible());
        QCOMPARE(cena.bandeja.writes, QStringList());
    }

    // Da lista sob a pílula para a pílula: o ícone fica fixado onde caiu.
    void arrastarDaListaParaAPilulaFixa()
    {
        Cena cena;
        cena.modelo.tray()->setListOptions(2, 6, 12, false);
        cena.bandeja.set({FakeTraySource::item(QStringLiteral("um")), FakeTraySource::item(QStringLiteral("a"))});
        QTRY_COMPARE(cena.icones().size(), 1);
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, cena.meio(cena.item("maisDaBandeja")));
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        cena.anda();
        (void)cena.painel.grabWindow();
        QQuickItem *a = cena.noPainel(QStringLiteral("iconeDaLista")).value(0);
        QVERIFY(a);
        // O ponto do "um" no painel: o mesmo lugar na pílula, que lá fica em outro canto.
        const QPoint naPilula = cena.meio(cena.icones()[0]) - QPoint(8, 0)
                                - cena.ilha.rootObject()->property("pilulaAberta").toRectF().topLeft().toPoint();
        const QPoint ate = cena.painel.rootObject()->property("pilula").toRectF().topLeft().toPoint() + naPilula;
        const QPoint de = a->mapToScene(QPointF(20, a->height() / 2)).toPoint();
        Cena::arrasta(&cena.painel, de, ate);
        QTRY_COMPARE(cena.nomes(), (QStringList{"Aplicativo a", "Aplicativo um"}));
        QCOMPARE(cena.bandeja.writes, QStringList());
    }

    // O clique direito abre o menu do aplicativo desenhado pela ilha, no lugar da engrenagem:
    // a marca, o separador, a linha esmaecida e a seta do submenu, que abre no lugar.
    void oCliqueDireitoMostraOMenuDoAplicativo()
    {
        Cena cena;
        TrayItem um = FakeTraySource::item(QStringLiteral("um"));
        um.hasMenu = true;
        TrayMenuEntry linha, marcado = FakeTraySource::entry(4, QStringLiteral("Marcado")),
                             mais = FakeTraySource::entry(20, QStringLiteral("Mais"));
        linha.id = 2;
        linha.separator = true;
        marcado.toggle = TrayMenuEntry::Check;
        marcado.checked = true;
        mais.submenu = true;
        mais.children = {FakeTraySource::entry(21, QStringLiteral("Dentro"))};
        cena.bandeja.menus.insert(QStringLiteral("um"), {FakeTraySource::entry(1, QStringLiteral("Abrir")), linha,
                                                       FakeTraySource::entry(3, QStringLiteral("Desativado"), false),
                                                       marcado, mais});
        cena.bandeja.set({um});
        QTRY_COMPARE(cena.icones().size(), 1);
        QTest::mouseClick(&cena.ilha, Qt::RightButton, {}, cena.meio(cena.icones()[0]));
        QCOMPARE(cena.modelo.property("openPanel").toString(), QStringLiteral("trayMenu"));
        QVERIFY(!cena.item("engrenagem")->isVisible());
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        cena.anda();
        QList<QQuickItem *> linhas = cena.noPainel(QStringLiteral("linhaDoMenu"));
        QStringList rotulos;
        for (QQuickItem *l : linhas)
            rotulos << l->property("rotulo").toString();
        QCOMPARE(rotulos, (QStringList{"Abrir", "Desativado", "Marcado", "Mais"}));
        QCOMPARE(cena.noPainel(QStringLiteral("separadorDoMenu")).size(), 1);
        QCOMPARE(cena.noPainel(QStringLiteral("marcaDoMenu")).size(), 1);
        // A desativada não faz nada; o submenu abre no lugar; a linha comum vai ao aplicativo.
        cena.clicaNoPainel(linhas[1]);
        cena.clicaNoPainel(linhas[3]);
        QTRY_COMPARE(cena.noPainel(QStringLiteral("linhaDoMenu")).size(), 1);
        cena.clicaNoPainel(cena.noPainel(QStringLiteral("linhaDoMenu"))[0]);
        QCOMPARE(cena.bandeja.writes, (QStringList{"menu um 0", "menu um 20", "escolher um 21", "fechar menu"}));
        QCOMPARE(cena.modelo.property("openPanel").toString(), QString());
    }
};

ILHA_TEST_MAIN(TesteBandejaImagem)
#include "teste_bandeja_imagem.moc"
