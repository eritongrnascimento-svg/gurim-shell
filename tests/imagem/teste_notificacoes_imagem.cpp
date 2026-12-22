// As notificações desenhadas fora da tela, contra a fonte simulada: o sino e o ponto
// vermelho, os aplicativos com a contagem, o aviso que sai da pílula e a lista do sino.
#include "aplicativo/notifications_binding.h"
#include "apoio/fake_notification_source.h"
#include "apoio/teste.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QBuffer>
#include <cmath>
#include <QImage>
#include <QQuickItem>
#include <QQuickView>
#include <QWheelEvent>

struct Cena {
    FakeNotificationSource fonte;
    IslandModel modelo;
    QQuickView ilha;
    QQuickView painel;
    static constexpr int kLargura = 800, kAltura = 700;

    Cena()
    {
        bindNotificationSource(fonte, modelo);
        fonte.setAvailable(true);
        modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 1, 50)));
        loadIslandSurface(ilha, &modelo, QSize(kLargura, kAltura));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(kLargura, kAltura);
        loadPanelSurface(painel, &modelo, ilha.rootObject());
    }
    static QQuickItem *procura(QQuickItem *em, const QString &nome)
    {
        if (em->objectName() == nome)
            return em;
        for (QQuickItem *filho : em->childItems())
            if (QQuickItem *achado = procura(filho, nome))
                return achado;
        return nullptr;
    }
    QQuickItem *item(const QString &nome) const { return procura(ilha.rootObject(), nome); }
    QQuickItem *noPainel(const QString &nome) const { return procura(painel.rootObject(), nome); }
    static QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
    static QRect area(QQuickItem *i) { return i->mapRectToScene(QRectF(0, 0, i->width(), i->height())).toRect(); }
    QRect pilula() const { return painel.rootObject()->property("pilula").toRectF().toRect(); }
    int larguraDaPilula() const { return ilha.rootObject()->property("pilulaAberta").toRectF().toRect().width(); }
    void desenha()
    {
        QCoreApplication::processEvents();
        (void)ilha.grabWindow();
        if (painel.isVisible())
            (void)painel.grabWindow();
    }
    // O painel (ou o aviso) termina de sair da pílula.
    void assenta()
    {
        desenha();
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, 5));
        desenha();
    }
    void chega(uint id, const QString &app) { fonte.send(FakeNotificationSource::notification(id, app)); }
    void clicaNaIlha(const QString &nome)
    {
        desenha();
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio(item(nome)));
    }
    void clicaNoPainel(const QString &nome)
    {
        desenha();
        QTest::mouseClick(&painel, Qt::LeftButton, {}, meio(noPainel(nome)));
    }
};

class TesteNotificacoesImagem : public QObject {
    Q_OBJECT

private slots:
    // O sino depois do relógio, e os aplicativos antes dele (PillGroup do mod).
    void oSinoEOsAplicativosNaPilula()
    {
        Cena cena;
        cena.desenha();
        QVERIFY(cena.item(QStringLiteral("sino"))->isVisible());
        QVERIFY(!cena.item(QStringLiteral("pontoVermelho"))->isVisible());
        QVERIFY(!cena.item(QStringLiteral("aplicativos"))->isVisible());
        const int semAplicativos = cena.larguraDaPilula();
        cena.chega(1, QStringLiteral("Mensagens"));
        cena.chega(2, QStringLiteral("Mensagens"));
        cena.desenha();
        QVERIFY(cena.item(QStringLiteral("pontoVermelho"))->isVisible());
        QQuickItem *app = cena.item(QStringLiteral("aplicativo-Mensagens"));
        QVERIFY(app && app->isVisible());
        QQuickItem *contagem = Cena::procura(app, QStringLiteral("contagem"));
        QCOMPARE(contagem->childItems().first()->property("text").toString(), QStringLiteral("2"));
        // Um aplicativo: uma vaga de ícone (26) e o espaço entre itens (6) a mais.
        QCOMPARE(cena.larguraDaPilula(), semAplicativos + 26 + 6);
        const int hora = Cena::meio(cena.item(QStringLiteral("hora"))).x();
        QVERIFY(Cena::meio(app).x() < hora);
        QVERIFY(Cena::meio(cena.item(QStringLiteral("sino"))).x() > hora);
    }

    // islandFoldApps: a seta fica no lugar dos aplicativos, que saem dela e voltam com a
    // pílula crescendo e encolhendo junto (mod: 105326-105343).
    void osAplicativosRecolhidosNumaSeta()
    {
        Cena cena;
        cena.modelo.notifications()->setFoldApps(true);
        cena.desenha();
        const int semAplicativos = cena.larguraDaPilula();
        cena.chega(1, QStringLiteral("Mensagens"));
        cena.modelo.notifications()->closeBanner();
        auto anda = [&cena] {
            cena.desenha();
            QMetaObject::invokeMethod(cena.ilha.rootObject(), "avancar", Q_ARG(QVariant, 5));
            cena.desenha();
        };
        anda();
        QVERIFY(cena.item(QStringLiteral("setaDosAplicativos"))->isVisible());
        // Para fora: a seta e o aplicativo (vagas de 26, 4 entre os dois) e o espaço entre
        // itens (6).
        QCOMPARE(cena.larguraDaPilula(), semAplicativos + 26 + 4 + 26 + 6);
        cena.modelo.advanceTime(3.1);
        anda();
        QVERIFY(!cena.item(QStringLiteral("osAplicativos"))->isVisible());
        QCOMPARE(cena.larguraDaPilula(), semAplicativos + 26 + 6);
        // O clique na seta os traz de volta.
        cena.clicaNaIlha(QStringLiteral("setaDosAplicativos"));
        anda();
        QVERIFY(cena.item(QStringLiteral("aplicativo-Mensagens"))->isVisible());
        QCOMPARE(cena.larguraDaPilula(), semAplicativos + 26 + 4 + 26 + 6);
    }

    // Meta+N: a lista sai do sino (mod: OpenFromShortcut, 104748), onde a pílula o pôs.
    void aListaAbertaPeloAtalhoSaiDoSino()
    {
        Cena cena;
        cena.modelo.openFromShortcut(false);
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("notifications"));
        cena.painel.show();
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        cena.assenta();
        const QRectF pilula = cena.painel.rootObject()->property("pilula").toRectF();
        QCOMPARE(cena.noPainel(QStringLiteral("painel"))->property("ancora").toReal(),
                 pilula.x() + cena.item(QStringLiteral("sino"))->property("meio").toReal());
    }

    void oCliqueNoAplicativoExecutaAAcaoPadrao()
    {
        Cena cena;
        cena.chega(1, QStringLiteral("Mensagens"));
        cena.modelo.notifications()->closeBanner();
        cena.clicaNaIlha(QStringLiteral("aplicativo-Mensagens"));
        QCOMPARE(cena.fonte.invoked, QList<uint>{1});
        cena.desenha();
        QVERIFY(!cena.item(QStringLiteral("aplicativos"))->isVisible());
    }

    // O aviso sai de trás da pílula, sob ela; só ele recebe cliques na superfície dos painéis.
    void oAvisoSaiDaPilulaEFicaComOsCliquesSoDele()
    {
        Cena cena;
        cena.chega(1, QStringLiteral("Mensagens"));
        QVERIFY(cena.painel.rootObject()->property("visivel").toBool());
        cena.painel.show();
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        cena.assenta();
        QQuickItem *aviso = cena.noPainel(QStringLiteral("aviso"));
        const QRect alvo = aviso->property("alvo").toRectF().toRect();
        QCOMPARE(alvo.size(), QSize(380, 70));
        QCOMPARE(alvo.top(), cena.pilula().bottom() + 1 + 8);
        QCOMPARE(alvo.center().x(), cena.pilula().center().x());
        QCOMPARE(panelInputRegion(cena.painel), QRegion(alvo));
        QCOMPARE(cena.noPainel(QStringLiteral("tituloDoAviso"))->property("text").toString(), QStringLiteral("Oi"));

        cena.clicaNoPainel(QStringLiteral("fecharAviso"));
        QVERIFY(!cena.modelo.notifications()->bannerShown());
        QVERIFY(cena.fonte.invoked.isEmpty());
        cena.assenta();
        QVERIFY(!cena.painel.rootObject()->property("visivel").toBool());
    }

    // Com a ilha cuidando das notificações: sob o mouse, o campo de responder; Shift+Enter é
    // nova linha, Enter manda, e o clique no campo não executa a ação do aviso.
    void aRespostaNoAvisoComShiftEnterParaNovaLinha()
    {
        Cena cena;
        cena.painel.show();
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        Notification n = FakeNotificationSource::notification(1, QStringLiteral("Mensagens"));
        n.canReply = true;
        n.replyPlaceholder = QStringLiteral("Responder a Ana");
        cena.fonte.send(n);
        cena.assenta();
        QQuickItem *campo = cena.noPainel(QStringLiteral("campoDeResposta"));
        QVERIFY(!campo->isVisible());
        QTest::mouseMove(&cena.painel, Cena::meio(cena.noPainel(QStringLiteral("tituloDoAviso"))));
        cena.assenta();
        QTRY_VERIFY(campo->isVisible());
        cena.desenha();
        // O clique no campo chega: ele está na região de entrada da superfície.
        QVERIFY(panelInputRegion(cena.painel).contains(Cena::meio(cena.noPainel(QStringLiteral("resposta")))));
        cena.clicaNoPainel(QStringLiteral("resposta"));
        QVERIFY(cena.fonte.invoked.isEmpty());
        QTRY_VERIFY(cena.noPainel(QStringLiteral("resposta"))->hasActiveFocus());
        // O mouse sai: escrevendo, o campo fica e o aviso não some.
        QTest::mouseMove(&cena.painel, QPoint(1, cena.painel.height() - 1));
        cena.modelo.advanceTime(10);
        QVERIFY(cena.modelo.notifications()->bannerShown());
        for (const char letra : QByteArrayLiteral("Oi"))
            QTest::keyClick(&cena.painel, letra);
        // Uma nova chega enquanto se escreve: espera, e a resposta continua indo à primeira.
        cena.chega(2, QStringLiteral("Correio"));
        cena.desenha();
        QCOMPARE(cena.modelo.notifications()->banner().value(QStringLiteral("id")).toUInt(), 1u);
        QTest::keyClick(&cena.painel, Qt::Key_Return, Qt::ShiftModifier);
        for (const char letra : QByteArrayLiteral("bem"))
            QTest::keyClick(&cena.painel, letra);
        QVERIFY(cena.fonte.replies.isEmpty());
        QTest::keyClick(&cena.painel, Qt::Key_Return);
        QCOMPARE(cena.fonte.replies, QStringList{QStringLiteral("1 Oi\nbem")});
        // A que esperava sai depois, com o campo vazio e sem o foco.
        QCOMPARE(cena.modelo.notifications()->banner().value(QStringLiteral("id")).toUInt(), 2u);
        cena.desenha();
        QCOMPARE(cena.noPainel(QStringLiteral("resposta"))->property("text").toString(), QString());
        QVERIFY(!cena.noPainel(QStringLiteral("resposta"))->hasActiveFocus());
    }

    // Issue 124 (mod: IslandToast::draft, 12290, e StartBannerTyping, 107710): o que se escrevia
    // volta depois da chamada, como dica no campo, e o foco o traz para o texto.
    void oRascunhoDaRespostaVoltaDepoisDaChamada()
    {
        Cena cena;
        cena.painel.show();
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        Notification n = FakeNotificationSource::notification(1, QStringLiteral("Mensagens"));
        n.canReply = true;
        cena.fonte.send(n);
        cena.assenta();
        QTest::mouseMove(&cena.painel, Cena::meio(cena.noPainel(QStringLiteral("tituloDoAviso"))));
        cena.assenta();
        QTRY_VERIFY(cena.noPainel(QStringLiteral("campoDeResposta"))->isVisible());
        cena.desenha();
        cena.clicaNoPainel(QStringLiteral("resposta"));
        QTRY_VERIFY(cena.noPainel(QStringLiteral("resposta"))->hasActiveFocus());
        for (const char letra : QByteArrayLiteral("Oi"))
            QTest::keyClick(&cena.painel, letra);
        QCOMPARE(cena.noPainel(QStringLiteral("resposta"))->property("text").toString(), QStringLiteral("Oi"));

        Notification chamada = FakeNotificationSource::notification(2, QStringLiteral("Telefone"));
        chamada.urgent = true;
        cena.fonte.send(chamada);
        cena.assenta();
        QCOMPARE(cena.modelo.notifications()->banner().value(QStringLiteral("id")).toUInt(), 2u);
        QCOMPARE(cena.noPainel(QStringLiteral("resposta"))->property("text").toString(), QString());

        cena.modelo.notifications()->closeBanner(); // a chamada acabou
        cena.assenta();
        QCOMPARE(cena.modelo.notifications()->banner().value(QStringLiteral("id")).toUInt(), 1u);
        QCOMPARE(cena.noPainel(QStringLiteral("resposta"))->property("text").toString(), QString());
        QTest::mouseMove(&cena.painel, Cena::meio(cena.noPainel(QStringLiteral("tituloDoAviso"))));
        cena.assenta();
        QTRY_VERIFY(cena.noPainel(QStringLiteral("campoDeResposta"))->isVisible());
        cena.desenha();
        cena.clicaNoPainel(QStringLiteral("resposta"));
        QTRY_VERIFY(cena.noPainel(QStringLiteral("resposta"))->hasActiveFocus());
        QCOMPARE(cena.noPainel(QStringLiteral("resposta"))->property("text").toString(), QStringLiteral("Oi"));
        QTest::keyClick(&cena.painel, Qt::Key_Return);
        QCOMPARE(cena.fonte.replies, QStringList{QStringLiteral("1 Oi")});
    }

    // A foto que chega em image-data vira um endereço data:, que o desenho abre.
    void aFotoDoAvisoAbreDeUmEnderecoData()
    {
        Cena cena;
        cena.painel.show();
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        QImage vermelha(8, 8, QImage::Format_RGBA8888);
        vermelha.fill(Qt::red);
        QByteArray png;
        QBuffer buffer(&png);
        buffer.open(QIODevice::WriteOnly);
        vermelha.save(&buffer, "PNG");
        Notification n = FakeNotificationSource::notification(1, QStringLiteral("Mensagens"));
        n.image = QStringLiteral("data:image/png;base64,") + QString::fromLatin1(png.toBase64());
        cena.fonte.send(n);
        cena.assenta();
        QQuickItem *imagem = cena.noPainel(QStringLiteral("imagemDoAviso"));
        QVERIFY(imagem->isVisible());
        QTRY_VERIFY(imagem->property("pronta").toBool());
        // Sem o pedido do aplicativo, cantos de 8 na escala do aviso.
        QCOMPARE(imagem->property("raio").toDouble(), std::round(8 * cena.modelo.notifications()->bannerScale()));

        // Com o pedido (hint-crop = circle), um círculo: o raio é metade do lado.
        cena.modelo.notifications()->closeBanner();
        n = FakeNotificationSource::notification(2, QStringLiteral("Mensagens"));
        n.image = QStringLiteral("data:image/png;base64,") + QString::fromLatin1(png.toBase64());
        n.imageCircle = true;
        cena.fonte.send(n);
        cena.assenta();
        imagem = cena.noPainel(QStringLiteral("imagemDoAviso"));
        QTRY_VERIFY(imagem->property("pronta").toBool());
        QCOMPARE(imagem->property("raio").toDouble(), imagem->width() / 2);
    }

    void aSetaDoAvisoIgnoraOAplicativoEOCliqueExecutaAAcao()
    {
        Cena cena;
        cena.painel.show();
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        cena.chega(1, QStringLiteral("Mensagens"));
        cena.assenta();
        cena.clicaNoPainel(QStringLiteral("ignorarAplicativo"));
        QVERIFY(!cena.modelo.notifications()->bannerShown());
        cena.chega(2, QStringLiteral("Mensagens"));
        QVERIFY(!cena.modelo.notifications()->bannerShown());
        QVERIFY(cena.fonte.invoked.isEmpty());

        cena.chega(3, QStringLiteral("Correio"));
        cena.assenta();
        cena.clicaNoPainel(QStringLiteral("tituloDoAviso"));
        QCOMPARE(cena.fonte.invoked, QList<uint>{3});
    }

    // A aba Avisos: um dos nove pontos da tela, a 16 da borda; na linha de cima, sob a
    // pílula. Entra pela borda mais perto e fica com os cliques só dele.
    void oAvisoNumPontoDaTela()
    {
        Cena cena;
        cena.painel.show();
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        NotificationsModel::BannerOptions opcoes;
        opcoes.place = 3; // em cima à direita
        cena.modelo.notifications()->setBannerOptions(opcoes);
        cena.chega(1, QStringLiteral("Mensagens"));
        cena.desenha();
        QQuickItem *aviso = cena.noPainel(QStringLiteral("aviso"));
        QQuickItem *forma = Cena::procura(aviso, QStringLiteral("formaDoPainel"));
        // Ainda fora da tela, à direita.
        QVERIFY(forma->x() >= Cena::kLargura);
        cena.assenta();
        QRect alvo = aviso->property("alvo").toRectF().toRect();
        QCOMPARE(alvo.size(), QSize(380, 70));
        QCOMPARE(alvo.right() + 1, Cena::kLargura - 16);
        QCOMPARE(alvo.top(), cena.pilula().bottom() + 1 + 16);
        QCOMPARE(Cena::area(forma), alvo);
        QCOMPARE(panelInputRegion(cena.painel), QRegion(alvo));

        opcoes.place = 8; // embaixo, no meio
        cena.modelo.notifications()->setBannerOptions(opcoes);
        cena.assenta();
        alvo = aviso->property("alvo").toRectF().toRect();
        QCOMPARE(alvo.bottom() + 1, Cena::kAltura - 16);
        QCOMPARE(alvo.left(), (Cena::kLargura - 380) / 2);
    }

    // Issue 140: o ponto logo sob a ilha, na largura dela: o aviso sai dela e volta para ela, cortado na
    // borda dela (não passa por cima); em outro ponto, segue entrando por fora da tela.
    void oAvisoSobAIlhaSaiDelaEVoltaParaEla()
    {
        Cena cena;
        cena.painel.show();
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        NotificationsModel::BannerOptions opcoes;
        opcoes.place = 2; // em cima, no meio
        opcoes.size = 0;  // 50%: cabe na largura da pílula
        opcoes.width = 0;
        cena.modelo.notifications()->setBannerOptions(opcoes);
        cena.chega(1, QStringLiteral("Mensagens"));
        cena.assenta();
        QQuickItem *aviso = cena.noPainel(QStringLiteral("aviso"));
        const QRect alvo = aviso->property("alvo").toRectF().toRect();
        const QRect pilula = cena.pilula();
        QVERIFY2(alvo.left() >= pilula.left() && alvo.right() <= pilula.right(), "o aviso do teste não cabe na pílula");
        QVERIFY(aviso->property("juntoDaIlha").toBool());
        QCOMPARE(aviso->property("origem").toRectF().toRect(), pilula);
        QQuickItem *recorte = Cena::procura(aviso, QStringLiteral("recorteDoPainel"));
        QVERIFY(recorte->clip());
        QCOMPARE(int(recorte->y()), pilula.bottom() + 1); // nada desenhado da borda da pílula para cima
        QCOMPARE(Cena::area(Cena::procura(aviso, QStringLiteral("formaDoPainel"))), alvo);

        // Mais largo que a pílula (issue 142): sai dela do mesmo jeito, cortado na borda dela.
        opcoes.size = 2;
        opcoes.width = 3;
        cena.modelo.notifications()->setBannerOptions(opcoes);
        cena.assenta();
        const QRect largo = aviso->property("alvo").toRectF().toRect();
        QVERIFY2(largo.left() < pilula.left() && largo.right() > pilula.right(), "o aviso do teste não passa da pílula");
        QVERIFY(aviso->property("juntoDaIlha").toBool());
        QVERIFY(aviso->property("emVolta").toBool());
        QCOMPARE(aviso->property("origem").toRectF().toRect(), pilula);
        QVERIFY(recorte->clip());
        QCOMPARE(int(recorte->y()), pilula.bottom() + 1);

        opcoes.place = 3; // em cima à direita: longe da ilha
        opcoes.size = 0;
        opcoes.width = 0;
        cena.modelo.notifications()->setBannerOptions(opcoes);
        cena.assenta();
        QVERIFY(!aviso->property("juntoDaIlha").toBool());
        QVERIFY(!recorte->clip());
    }

    void tamanhoLarguraECantosDoAviso()
    {
        Cena cena;
        cena.painel.show();
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        NotificationsModel::BannerOptions opcoes;
        opcoes.size = 0;    // 50%
        opcoes.width = 2;   // largo: 130%
        opcoes.corners = 2; // quadrados
        cena.modelo.notifications()->setBannerOptions(opcoes);
        cena.chega(1, QStringLiteral("Mensagens"));
        cena.assenta();
        QQuickItem *aviso = cena.noPainel(QStringLiteral("aviso"));
        QCOMPARE(aviso->property("alvo").toRectF().toRect().size(), QSize(247, 35));
        QCOMPARE(Cena::procura(aviso, QStringLiteral("formaDoPainel"))->property("radius").toReal(), 0.0);
        opcoes.size = 5;    // 200%
        opcoes.width = 0;   // estreito: 80%
        opcoes.corners = 1; // menos redondos
        cena.modelo.notifications()->setBannerOptions(opcoes);
        cena.assenta();
        QCOMPARE(aviso->property("alvo").toRectF().toRect().size(), QSize(608, 140));
        QCOMPARE(Cena::procura(aviso, QStringLiteral("formaDoPainel"))->property("radius").toReal(), 26.0);
    }

    // Com "Painéis na largura da ilha", o aviso sai da largura da pílula, quando ela é maior;
    // num ponto da tela e na Barra, na sua (mod: BannerRect, 107053).
    void naLarguraDaIlhaOAvisoTemALarguraDaPilula()
    {
        Cena cena;
        cena.painel.show();
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        LookOptions aparencia;
        aparencia.panelsFollow = true;
        cena.modelo.look()->setOptions(aparencia);
        NotificationsModel::BannerOptions opcoes;
        opcoes.size = 0;  // 50%
        opcoes.width = 0; // estreito: 80%, 152 de largura
        cena.modelo.notifications()->setBannerOptions(opcoes);
        cena.chega(1, QStringLiteral("Mensagens"));
        cena.assenta();
        QQuickItem *aviso = cena.noPainel(QStringLiteral("aviso"));
        QVERIFY(cena.larguraDaPilula() > 152);
        QCOMPARE(aviso->property("alvo").toRectF().toRect().width(), cena.larguraDaPilula());
        opcoes.place = 3; // em cima à direita
        cena.modelo.notifications()->setBannerOptions(opcoes);
        cena.assenta();
        QCOMPARE(aviso->property("alvo").toRectF().toRect().width(), 152);
        opcoes.place = 0;
        cena.modelo.notifications()->setBannerOptions(opcoes);
        cena.modelo.setStyle(IslandModel::BarStyle);
        cena.assenta();
        QCOMPARE(aviso->property("alvo").toRectF().toRect().width(), 152);
    }

    // Sob o mouse, um texto longo abre em até três linhas; com a opção, rola numa linha só.
    void oTextoLongoAbreEmTresLinhasOuRola()
    {
        Cena cena;
        cena.painel.show();
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        Notification n = FakeNotificationSource::notification(1, QStringLiteral("Mensagens"));
        n.body = QStringLiteral("uma mensagem bem comprida ").repeated(12);
        cena.fonte.send(n);
        cena.assenta();
        QQuickItem *aviso = cena.noPainel(QStringLiteral("aviso"));
        QQuickItem *texto = cena.noPainel(QStringLiteral("textoDoAviso"));
        QCOMPARE(texto->property("lineCount").toInt(), 1);
        const int altura = aviso->property("alvo").toRectF().toRect().height();
        QTest::mouseMove(&cena.painel, Cena::meio(cena.noPainel(QStringLiteral("tituloDoAviso"))));
        cena.assenta();
        QCOMPARE(texto->property("lineCount").toInt(), 3);
        QVERIFY(aviso->property("alvo").toRectF().toRect().height() > altura + 20);
        QVERIFY(cena.modelo.notifications()->bannerShown()); // o mouse segura

        NotificationsModel::BannerOptions opcoes;
        opcoes.marquee = true;
        cena.modelo.notifications()->setBannerOptions(opcoes);
        cena.assenta();
        QVERIFY(!texto->isVisible());
        QQuickItem *rolante = cena.noPainel(QStringLiteral("textoRolanteDoAviso"));
        QVERIFY(rolante->isVisible());
        QVERIFY(rolante->property("rola").toBool());
        QCOMPARE(aviso->property("alvo").toRectF().toRect().height(), altura);
    }

    void oAvisoDaIlhaTemOSeuIconeESemASeta()
    {
        Cena cena;
        cena.painel.show();
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        cena.modelo.notifications()->notice(QStringLiteral("headphones"), QStringLiteral("#0A84FF"),
                                            QStringLiteral("Fones"), QStringLiteral("Conectado"));
        cena.assenta();
        QVERIFY(cena.noPainel(QStringLiteral("iconeDoAviso"))->isVisible());
        QVERIFY(!cena.noPainel(QStringLiteral("ignorarAplicativo"))->isVisible());
        QCOMPARE(cena.noPainel(QStringLiteral("fotoDoAviso"))->property("color").value<QColor>(), QColor(0x0A84FF));
        cena.clicaNoPainel(QStringLiteral("tituloDoAviso"));
        QVERIFY(!cena.modelo.notifications()->bannerShown());
        QVERIFY(cena.fonte.invoked.isEmpty());
    }

    // Com "Não incomodar" o sino vira lua; o botão do meio pede a troca.
    void oBotaoDoMeioNoSinoEALua()
    {
        Cena cena;
        NotificationsModel *n = cena.modelo.notifications();
        n->setDoNotDisturb(true, false);
        QStringList pedidos;
        QObject::connect(n, &NotificationsModel::doNotDisturbRequested, n,
                         [&pedidos](bool on) { pedidos << (on ? QStringLiteral("ligar") : QStringLiteral("desligar")); });
        cena.desenha();
        QCOMPARE(cena.item(QStringLiteral("iconeDoSino"))->property("nome").toString(), QStringLiteral("bell"));
        QTest::mouseClick(&cena.ilha, Qt::MiddleButton, {}, Cena::meio(cena.item(QStringLiteral("sino"))));
        QCOMPARE(pedidos, QStringList{QStringLiteral("ligar")});
        QVERIFY(cena.modelo.openPanel().isEmpty());
        n->setDoNotDisturb(true, true);
        cena.desenha();
        QCOMPARE(cena.item(QStringLiteral("iconeDoSino"))->property("nome").toString(), QStringLiteral("moon"));
    }

    // A engrenagem da lista: "Não incomodar", os avisos na pílula e mostrar o conteúdo.
    void aEngrenagemDaListaTemNaoIncomodarEOsAvisos()
    {
        Cena cena;
        NotificationsModel *n = cena.modelo.notifications();
        n->setDoNotDisturb(true, false);
        QStringList pedidos;
        QObject::connect(n, &NotificationsModel::doNotDisturbRequested, n,
                         [&pedidos](bool on) { pedidos << (on ? QStringLiteral("ligar") : QStringLiteral("desligar")); });
        QObject::connect(n, &NotificationsModel::optionRequested, n, [&pedidos](const QString &key, const QVariant &value) {
            pedidos << key + QLatin1Char('=') + value.toString();
        });
        cena.chega(1, QStringLiteral("Mensagens"));
        cena.painel.show();
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        cena.clicaNaIlha(QStringLiteral("sino"));
        cena.assenta();
        QVERIFY(!cena.noPainel(QStringLiteral("chavesDaLista"))->isVisible());
        const int altura = cena.noPainel(QStringLiteral("painel"))->property("alvo").toRectF().toRect().height();
        cena.clicaNoPainel(QStringLiteral("engrenagemDaLista"));
        cena.assenta();
        QVERIFY(cena.noPainel(QStringLiteral("chavesDaLista"))->isVisible());
        QVERIFY(cena.noPainel(QStringLiteral("painel"))->property("alvo").toRectF().toRect().height() > altura + 100);
        cena.clicaNoPainel(QStringLiteral("chave:naoIncomodar"));
        cena.clicaNoPainel(QStringLiteral("chave:avisosNaPilula"));
        cena.clicaNoPainel(QStringLiteral("chave:mostrarConteudo"));
        QCOMPARE(pedidos, (QStringList{QStringLiteral("ligar"), QStringLiteral("bannerEnabled=0"),
                                       QStringLiteral("notificationContent=0")}));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("notifications"));
        // Sem a interface do Plasma, a chave fica esmaecida.
        n->setDoNotDisturb(false, false);
        cena.clicaNoPainel(QStringLiteral("chave:naoIncomodar"));
        QCOMPARE(pedidos.size(), 3);
    }

    // A lista do sino: até a metade da tela, rola sob a roda e limpa uma ou todas.
    void aListaOcupaAteMetadeDaTelaRolaELimpa()
    {
        Cena cena;
        for (uint i = 1; i <= 20; ++i)
            cena.chega(i, QStringLiteral("Mensagens"));
        cena.clicaNaIlha(QStringLiteral("sino"));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("notifications"));
        cena.painel.show();
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        cena.assenta();
        QVERIFY(!cena.item(QStringLiteral("pontoVermelho"))->isVisible());
        const QRect alvo = cena.noPainel(QStringLiteral("painel"))->property("alvo").toRectF().toRect();
        QCOMPARE(alvo.width(), 360);
        QCOMPARE(alvo.height(), Cena::kAltura / 2);

        QQuickItem *rolagem = cena.noPainel(QStringLiteral("rolagemDaLista"));
        QCOMPARE(rolagem->property("contentY").toReal(), 0.0);
        const QPoint onde = Cena::meio(rolagem);
        QWheelEvent roda(onde, cena.painel.mapToGlobal(onde), QPoint(), QPoint(0, -240), Qt::NoButton, {},
                         Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(&cena.painel, &roda);
        // A mola leva a lista até lá, sem pular.
        QTRY_VERIFY(rolagem->property("contentY").toReal() > 0);
        QTRY_COMPARE(rolagem->property("contentY").toReal(), 2 * 74.0);

        // A de cima à mostra é a 18; limpar a tira só da Ilha.
        QQuickItem *limpar = cena.noPainel(QStringLiteral("limpar2"));
        cena.desenha();
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(limpar));
        QCOMPARE(cena.modelo.notifications()->list().size(), 19);
        QVERIFY(cena.fonte.invoked.isEmpty());

        cena.clicaNoPainel(QStringLiteral("limparTudo"));
        QVERIFY(cena.modelo.notifications()->list().isEmpty());
        QVERIFY(cena.fonte.invoked.isEmpty());
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("notifications"));
    }

    // A 130%, a lista cresce mas continua até a metade da tela, com o espaço interno junto.
    void comOTamanhoDosPaineisAListaContinuaAteAMetadeDaTela()
    {
        Cena cena;
        LookOptions aparencia;
        aparencia.panelSize = 130;
        cena.modelo.look()->setOptions(aparencia);
        for (uint i = 1; i <= 20; ++i)
            cena.chega(i, QStringLiteral("Mensagens"));
        cena.clicaNaIlha(QStringLiteral("sino"));
        cena.painel.show();
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        cena.assenta();
        const QRect alvo = cena.noPainel(QStringLiteral("painel"))->property("alvo").toRectF().toRect();
        QCOMPARE(alvo.width(), 468); // 360 × 1,3
        QCOMPARE(alvo.height(), Cena::kAltura / 2);
    }

    void oCliqueNaListaExecutaAAcaoPadrao()
    {
        Cena cena;
        cena.chega(5, QStringLiteral("Mensagens"));
        cena.clicaNaIlha(QStringLiteral("sino"));
        cena.painel.show();
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        cena.assenta();
        cena.clicaNoPainel(QStringLiteral("notificacao0"));
        QCOMPARE(cena.fonte.invoked, QList<uint>{5});
    }
};

ILHA_TEST_MAIN(TesteNotificacoesImagem)
#include "teste_notificacoes_imagem.moc"
