// Gurim OS: o menu aberto do estilo Painel (MenuGlobalAberto.qml) desenhado fora da tela, com um
// GlobalMenu de mentira (um QtObject com as mesmas propriedades e funções). O menu do Gurim abre e o
// clique numa linha pede a ação; o menu do app abre com o submenu ao lado; e nada disso deixa erro de
// QML (o painel ficava sem a `raiz` e não abria: 10/12/2026). Com ILHA_SALVAR_IMAGEM=<pasta>, a foto.
#include "apoio/teste.h"
#include "modelo/island_model.h"
#include "molas/spring.h"

#include <QScreen>
#include <QImage>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>

namespace {
QStringList g_erros;
QtMessageHandler g_anterior = nullptr;
void anota(QtMsgType tipo, const QMessageLogContext &contexto, const QString &texto)
{
    if (texto.contains(QLatin1String("TypeError")) || texto.contains(QLatin1String("ReferenceError"))
        || texto.contains(QLatin1String("Binding loop")))
        g_erros << texto;
    if (g_anterior)
        g_anterior(tipo, contexto, texto);
}

QQuickItem *procura(QQuickItem *em, const QString &nome)
{
    if (em->objectName() == nome)
        return em;
    for (QQuickItem *filho : em->childItems())
        if (QQuickItem *achado = procura(filho, nome))
            return achado;
    return nullptr;
}
QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
} // namespace

class TesteMenuGlobalImagem : public QObject {
    Q_OBJECT

    IslandModel m_ilha;
    QQuickView m_janela;
    QObject *m_fonte = nullptr;

private slots:
    void initTestCase()
    {
        qmlRegisterType<Spring>("Ilha", 1, 0, "Mola");
        g_anterior = qInstallMessageHandler(anota);
        LookOptions visual;
        visual.gurim = true;
        m_ilha.look()->setOptions(visual);
        m_ilha.look()->setSystemColors(QColor(0xA3, 0xD1, 0x3C), true);
        QQmlComponent fonte(m_janela.engine());
        fonte.setData(R"(
import QtQuick
QtObject {
    property string openKey: ""
    property real openX: 0
    property var titles: [{key: "gurim", x: 8, width: 35}, {key: "app", x: 45, width: 70}, {key: "1", x: 117, width: 70}]
    property real barHeight: 28
    property string appName: "Dolphin"
    property var menus: [{id: 1, label: "Arquivo", enabled: true, children: [
        {id: 2, label: "Nova janela", shortcut: "Ctrl+N", enabled: true},
        {id: 3, separator: true},
        {id: 4, label: "Recentes", submenu: true, enabled: true, children: [{id: 5, label: "fotos", enabled: true}]}]}]
    property string acao: ""
    function open(k, x) { openKey = k; openX = x }
    function close() { openKey = "" }
    function systemAction(a) { acao = a; close() }
    function windowAction(a) { acao = "janela:" + a; close() }
    function activate(i) { acao = "item:" + i; close() }
    function prepare(i) { }
}
)", QUrl());
        m_fonte = fonte.create();
        QVERIFY2(m_fonte, qPrintable(fonte.errorString()));
        m_janela.setResizeMode(QQuickView::SizeRootObjectToView);
        m_janela.setInitialProperties({{QStringLiteral("fonte"), QVariant::fromValue(m_fonte)},
                                       {QStringLiteral("aparencia"), QVariant::fromValue(static_cast<QObject *>(m_ilha.look()))}});
        m_janela.setSource(QUrl(QStringLiteral("qrc:/ilha/MenuGlobalAberto.qml")));
        QCOMPARE(m_janela.status(), QQuickView::Ready);
        m_janela.resize(900, 500);
        m_janela.show();
        QVERIFY(QTest::qWaitForWindowExposed(&m_janela));
    }
    void cleanupTestCase()
    {
        qInstallMessageHandler(g_anterior);
        m_janela.setSource(QUrl()); // o desenho sai antes da fonte que ele lê
        delete m_fonte;
    }
    void init() { g_erros.clear(); }

    void oMenuDoGurimAbreEOCliquePedeAAcao()
    {
        m_fonte->setProperty("acao", QString());
        QMetaObject::invokeMethod(m_fonte, "open", Q_ARG(QVariant, QStringLiteral("gurim")), Q_ARG(QVariant, 8.0));
        QCoreApplication::processEvents();
        // Abre como os painéis da ilha: a forma sai do título na barra (da largura dele) e cresce até o menu.
        QQuickItem *forma = procura(m_janela.rootObject(), QStringLiteral("formaDoMenuGlobal"));
        QVERIFY(forma);
        QVERIFY(m_janela.rootObject()->property("emMovimento").toBool());
        QVERIFY(forma->width() < 120);
        QTRY_VERIFY(!m_janela.rootObject()->property("emMovimento").toBool());
        QVERIFY(forma->width() > 150);
        QQuickItem *painel = procura(m_janela.rootObject(), QStringLiteral("painelDoMenuGlobal"));
        QVERIFY(painel);
        QVERIFY(painel->width() > 150);
        QVERIFY(painel->height() > 200);
        QCOMPARE(painel->property("raiz").value<QQuickItem *>(), m_janela.rootObject());
        QCOMPARE(qRound(painel->mapToScene(QPointF(0, 0)).y()), 28 + 2);
        if (qEnvironmentVariableIsSet("ILHA_SALVAR_IMAGEM"))
        {
            m_janela.grabWindow().save(qEnvironmentVariable("ILHA_SALVAR_IMAGEM") + QStringLiteral("/menu-do-gurim.png"));
            // No tema claro também (o contraste do menu: fundo claro com o texto escuro).
            m_ilha.look()->setSystemColors(QColor(0x3D, 0xAE, 0xE9), false);
            QTest::qWait(400);
            m_janela.grabWindow().save(qEnvironmentVariable("ILHA_SALVAR_IMAGEM") + QStringLiteral("/menu-do-gurim-claro.png"));
            m_ilha.look()->setSystemColors(QColor(0xA3, 0xD1, 0x3C), true);
            QTest::qWait(400);
        }
        QQuickItem *sobre = procura(painel, QStringLiteral("linhaDoMenuGlobal:Sobre este computador"));
        QVERIFY(sobre);
        QTest::mouseClick(&m_janela, Qt::LeftButton, {}, meio(sobre));
        QCOMPARE(m_fonte->property("acao").toString(), QStringLiteral("about"));
        QCOMPARE(m_fonte->property("openKey").toString(), QString());
        // Fecha animando, como os painéis: a janela fica à mostra até a forma voltar para o título.
        QVERIFY(m_janela.rootObject()->property("aMostra").toBool());
        QTRY_VERIFY(!m_janela.rootObject()->property("aMostra").toBool());
        QVERIFY2(g_erros.isEmpty(), qPrintable(g_erros.join(QLatin1Char('\n'))));
    }

    void oMenuDoAppAbreComOSubmenuAoLado()
    {
        m_fonte->setProperty("acao", QString());
        QMetaObject::invokeMethod(m_fonte, "open", Q_ARG(QVariant, QStringLiteral("1")), Q_ARG(QVariant, 117.0));
        QCoreApplication::processEvents();
        QTRY_VERIFY(!m_janela.rootObject()->property("emMovimento").toBool());
        QQuickItem *painel = procura(m_janela.rootObject(), QStringLiteral("painelDoMenuGlobal"));
        QVERIFY(painel);
        QQuickItem *recentes = procura(painel, QStringLiteral("linhaDoMenuGlobal:Recentes"));
        QVERIFY(recentes);
        QTest::mouseMove(&m_janela, meio(recentes));
        QTest::mouseClick(&m_janela, Qt::LeftButton, {}, meio(recentes));
        QCoreApplication::processEvents();
        QQuickItem *fotos = procura(m_janela.rootObject(), QStringLiteral("linhaDoMenuGlobal:fotos"));
        QVERIFY(fotos);
        QVERIFY(fotos->mapToScene(QPointF(0, 0)).x() > painel->mapToScene(QPointF(0, 0)).x() + painel->width() - 10);
        if (qEnvironmentVariableIsSet("ILHA_SALVAR_IMAGEM"))
            m_janela.grabWindow().save(qEnvironmentVariable("ILHA_SALVAR_IMAGEM") + QStringLiteral("/menu-do-app.png"));
        QTest::mouseClick(&m_janela, Qt::LeftButton, {}, meio(fotos));
        QCOMPARE(m_fonte->property("acao").toString(), QStringLiteral("item:5"));
        QVERIFY2(g_erros.isEmpty(), qPrintable(g_erros.join(QLatin1Char('\n'))));
    }

    // Trocar de título com um menu aberto não desliza de novo.
    void trocarDeTituloNaoDeslizaDeNovo()
    {
        QMetaObject::invokeMethod(m_fonte, "open", Q_ARG(QVariant, QStringLiteral("app")), Q_ARG(QVariant, 45.0));
        QTRY_VERIFY(!m_janela.rootObject()->property("emMovimento").toBool());
        QMetaObject::invokeMethod(m_fonte, "open", Q_ARG(QVariant, QStringLiteral("1")), Q_ARG(QVariant, 117.0));
        QCoreApplication::processEvents();
        QVERIFY(!m_janela.rootObject()->property("emMovimento").toBool());
        QMetaObject::invokeMethod(m_fonte, "close");
        QCoreApplication::processEvents();
    }

    // O botão do logo é um widget à parte (BotaoDoSistema, fonte própria): o logo no canto, a linha fina
    // depois dele; e a faixa do menu global não tem mais o logo, só o nome do app e os menus.
    void oLogoEUmWidgetSeparadoDoMenuGlobal()
    {
        QQuickView botao(m_janela.engine(), nullptr);
        QQmlComponent fonteDoSistema(m_janela.engine());
        fonteDoSistema.setData("import QtQuick\nQtObject { property string openKey: \"\"; property var titles: []; "
                               "property real barHeight: 0; property string screen: \"\"; function open(k, x) { openKey = k } }", QUrl());
        QObject *fonte = fonteDoSistema.create();
        QVERIFY(fonte);
        botao.setInitialProperties({{QStringLiteral("fonte"), QVariant::fromValue(fonte)},
                                    {QStringLiteral("aparencia"), QVariant::fromValue(static_cast<QObject *>(m_ilha.look()))}});
        botao.setSource(QUrl(QStringLiteral("qrc:/ilha/BotaoDoSistema.qml")));
        QCOMPARE(botao.status(), QQuickView::Ready);
        botao.rootObject()->setHeight(28);
        botao.resize(60, 28);
        botao.show();
        QVERIFY(QTest::qWaitForWindowExposed(&botao));
        QQuickItem *logo = procura(botao.rootObject(), QStringLiteral("blocoDoMenu:gurim"));
        QQuickItem *linha = procura(botao.rootObject(), QStringLiteral("divisaoDoLogo"));
        QVERIFY(logo && linha && linha->isVisible());
        // Gurim OS: o logo fica a 2 px do canto, mas o clique vale desde o canto da tela (x = 0, y = 0).
        QCOMPARE(qRound(logo->mapToScene(QPointF(0, 0)).x()), 2);
        QVERIFY(linha->mapToScene(QPointF(0, 0)).x() > logo->width());
        QTRY_COMPARE(fonte->property("titles").toList().size(), 1);
        QTest::mouseClick(&botao, Qt::LeftButton, {}, logo->mapToScene(QPointF(8, 10)).toPoint());
        QCOMPARE(fonte->property("openKey").toString(), QStringLiteral("gurim"));
        // o menu abre na tela deste logo (com dois monitores, não na da ilha principal)
        QCOMPARE(fonte->property("screen").toString(), botao.screen()->name());
        fonte->setProperty("openKey", QString());
        QTest::mouseClick(&botao, Qt::LeftButton, {}, QPoint(0, 1)); // (0, 0) no QtTest é o meio
        QCOMPARE(fonte->property("openKey").toString(), QStringLiteral("gurim"));
        // o menu global não foi tocado
        QCOMPARE(m_fonte->property("openKey").toString(), QString());
        if (qEnvironmentVariableIsSet("ILHA_SALVAR_IMAGEM"))
            botao.grabWindow().save(qEnvironmentVariable("ILHA_SALVAR_IMAGEM") + QStringLiteral("/botao-do-logo.png"));
        botao.setSource(QUrl());
        delete fonte;

        QQuickView faixa(m_janela.engine(), nullptr);
        faixa.setInitialProperties({{QStringLiteral("fonte"), QVariant::fromValue(m_fonte)},
                                    {QStringLiteral("aparencia"), QVariant::fromValue(static_cast<QObject *>(m_ilha.look()))}});
        faixa.setSource(QUrl(QStringLiteral("qrc:/ilha/FaixaDoMenu.qml")));
        QCOMPARE(faixa.status(), QQuickView::Ready);
        faixa.rootObject()->setHeight(28);
        faixa.resize(700, 28);
        faixa.show();
        QVERIFY(QTest::qWaitForWindowExposed(&faixa));
        QVERIFY(!procura(faixa.rootObject(), QStringLiteral("blocoDoMenu:gurim")));
        QQuickItem *app = procura(faixa.rootObject(), QStringLiteral("blocoDoMenu:app"));
        QVERIFY(app);
        QCOMPARE(qRound(app->mapToScene(QPointF(0, 0)).x()), 0);
        QTRY_VERIFY(!m_fonte->property("titles").toList().isEmpty());
        for (const QVariant &t : m_fonte->property("titles").toList())
            QVERIFY(t.toMap().value(QStringLiteral("key")).toString() != QStringLiteral("gurim"));
        QVERIFY2(g_erros.isEmpty(), qPrintable(g_erros.join(QLatin1Char('\n'))));
        faixa.setSource(QUrl());
        // a fonte de mentira volta com o logo, para os outros testes da superfície
        m_fonte->setProperty("titles", QVariantList{QVariantMap{{QStringLiteral("key"), QStringLiteral("gurim")}, {QStringLiteral("x"), 8}, {QStringLiteral("width"), 35}},
                                                     QVariantMap{{QStringLiteral("key"), QStringLiteral("app")}, {QStringLiteral("x"), 45}, {QStringLiteral("width"), 70}},
                                                     QVariantMap{{QStringLiteral("key"), QStringLiteral("1")}, {QStringLiteral("x"), 117}, {QStringLiteral("width"), 70}}});
    }

    // Os menus que não cabem na faixa ficam no "»", nenhum some; com espaço, o "»" não aparece.
    void osMenusQueNaoCabemFicamNoMais()
    {
        const QVariant menusDeAntes = m_fonte->property("menus");
        const QVariant titulosDeAntes = m_fonte->property("titles");
        QVariantList menus;
        for (int i = 1; i <= 14; ++i)
            menus << QVariantMap{{QStringLiteral("id"), i * 10}, {QStringLiteral("label"), QStringLiteral("Menu %1").arg(i)},
                                 {QStringLiteral("enabled"), true}, {QStringLiteral("submenu"), true},
                                 {QStringLiteral("children"), QVariantList{QVariantMap{{QStringLiteral("id"), i * 10 + 1},
                                     {QStringLiteral("label"), QStringLiteral("item %1").arg(i)}, {QStringLiteral("enabled"), true}}}}};
        m_fonte->setProperty("menus", menus);
        QQuickView faixa(m_janela.engine(), nullptr);
        faixa.setInitialProperties({{QStringLiteral("fonte"), QVariant::fromValue(m_fonte)}, {QStringLiteral("larguraMaxima"), 500},
                                    {QStringLiteral("aparencia"), QVariant::fromValue(static_cast<QObject *>(m_ilha.look()))}});
        faixa.setSource(QUrl(QStringLiteral("qrc:/ilha/FaixaDoMenu.qml")));
        QCOMPARE(faixa.status(), QQuickView::Ready);
        faixa.rootObject()->setHeight(28);
        faixa.resize(2000, 28);
        faixa.show();
        QVERIFY(QTest::qWaitForWindowExposed(&faixa));
        auto chaves = [this] {
            QStringList c;
            for (const QVariant &t : m_fonte->property("titles").toList())
                c << t.toMap().value(QStringLiteral("key")).toString();
            return c;
        };
        QTRY_VERIFY(chaves().contains(QStringLiteral("mais")));
        const int naFaixa = chaves().size() - 2; // sem o app e o "»"
        QVERIFY(naFaixa > 0 && naFaixa < 14);
        const QVariantMap ultimo = m_fonte->property("titles").toList().constLast().toMap();
        QVERIFY(ultimo.value(QStringLiteral("x")).toReal() + ultimo.value(QStringLiteral("width")).toReal() <= 500);
        QMetaObject::invokeMethod(m_fonte, "open", Q_ARG(QVariant, QStringLiteral("mais")), Q_ARG(QVariant, ultimo.value(QStringLiteral("x"))));
        QTRY_VERIFY(!m_janela.rootObject()->property("emMovimento").toBool());
        QQuickItem *painel = procura(m_janela.rootObject(), QStringLiteral("painelDoMenuGlobal"));
        QVERIFY(painel);
        QCOMPARE(painel->property("linhas").toList().size(), 14 - naFaixa);
        QQuickItem *linha = procura(painel, QStringLiteral("linhaDoMenuGlobal:Menu 14"));
        QVERIFY(linha);
        QTest::mouseClick(&m_janela, Qt::LeftButton, {}, meio(linha));
        QCoreApplication::processEvents();
        QQuickItem *item = procura(m_janela.rootObject(), QStringLiteral("linhaDoMenuGlobal:item 14"));
        QVERIFY(item);
        QTest::mouseClick(&m_janela, Qt::LeftButton, {}, meio(item));
        QCOMPARE(m_fonte->property("acao").toString(), QStringLiteral("item:141"));

        faixa.rootObject()->setProperty("larguraMaxima", 1900);
        QTRY_COMPARE(chaves().size(), 15);
        QVERIFY(!chaves().contains(QStringLiteral("mais")));
        faixa.rootObject()->setProperty("larguraMaxima", 0);
        QTRY_COMPARE(chaves(), (QStringList{QStringLiteral("app"), QStringLiteral("mais")}));
        QVERIFY2(g_erros.isEmpty(), qPrintable(g_erros.join(QLatin1Char('\n'))));
        faixa.setSource(QUrl());
        m_fonte->setProperty("menus", menusDeAntes);
        m_fonte->setProperty("titles", titulosDeAntes);
    }

    // O menu do logo é separado do menu global: o mouse que passa pelo nome do app (o caminho do logo até o
    // menu dele) não troca para o menu da janela, as setas não saem dele, e um clique num título só o fecha.
    // Do outro lado, passar pelo logo com um menu do app aberto não abre o do sistema.
    void oMenuDoLogoESeparadoDoMenuGlobal()
    {
        QMetaObject::invokeMethod(m_fonte, "open", Q_ARG(QVariant, QStringLiteral("gurim")), Q_ARG(QVariant, 8.0));
        QCoreApplication::processEvents();
        QTest::mouseMove(&m_janela, QPoint(60, 14));
        QTest::mouseMove(&m_janela, QPoint(140, 14));
        QCOMPARE(m_fonte->property("openKey").toString(), QStringLiteral("gurim"));
        QMetaObject::invokeMethod(m_janela.rootObject(), "trocar", Q_ARG(QVariant, 1));
        QCOMPARE(m_fonte->property("openKey").toString(), QStringLiteral("gurim"));
        QTest::mouseClick(&m_janela, Qt::LeftButton, {}, QPoint(60, 14));
        QCOMPARE(m_fonte->property("openKey").toString(), QString());

        QMetaObject::invokeMethod(m_fonte, "open", Q_ARG(QVariant, QStringLiteral("app")), Q_ARG(QVariant, 45.0));
        QCoreApplication::processEvents();
        QTest::mouseMove(&m_janela, QPoint(20, 14));
        QCOMPARE(m_fonte->property("openKey").toString(), QStringLiteral("app"));
        QMetaObject::invokeMethod(m_janela.rootObject(), "trocar", Q_ARG(QVariant, -1));
        QCOMPARE(m_fonte->property("openKey").toString(), QStringLiteral("1"));
        QTest::mouseMove(&m_janela, QPoint(60, 14));
        QCOMPARE(m_fonte->property("openKey").toString(), QStringLiteral("app"));
        QMetaObject::invokeMethod(m_fonte, "close");
        QTRY_VERIFY(!m_janela.rootObject()->property("aMostra").toBool());
        QVERIFY2(g_erros.isEmpty(), qPrintable(g_erros.join(QLatin1Char('\n'))));
    }

    void oCliqueForaFecha()
    {
        QMetaObject::invokeMethod(m_fonte, "open", Q_ARG(QVariant, QStringLiteral("app")), Q_ARG(QVariant, 45.0));
        QCoreApplication::processEvents();
        QVERIFY(procura(m_janela.rootObject(), QStringLiteral("painelDoMenuGlobal")));
        QTest::mouseClick(&m_janela, Qt::LeftButton, {}, QPoint(700, 400));
        QCOMPARE(m_fonte->property("openKey").toString(), QString());
        QVERIFY2(g_erros.isEmpty(), qPrintable(g_erros.join(QLatin1Char('\n'))));
    }
};

ILHA_TEST_MAIN(TesteMenuGlobalImagem)
#include "teste_menu_global_imagem.moc"
