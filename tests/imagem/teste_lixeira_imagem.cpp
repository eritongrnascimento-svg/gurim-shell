// A lixeira desenhada fora da tela (mod: RecycleBinPanel, 62549-62855, e o item na pílula, 105931
// e 110818): o ícone com a contagem ao lado e a dica; o painel com o título, o que ela tem e os
// botões; o primeiro clique em "Esvaziar" deixa o botão vermelho e pergunta, o segundo pede o
// esvaziamento (só o pedido: quem esvazia é o aplicativo, e aqui ninguém); depois a listra, o
// "✓ Esvaziada" e o pulo. Nenhuma lixeira, de verdade ou temporária, é tocada.
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QImage>
#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>
#include <QTemporaryDir>

struct Cena {
    QTemporaryDir pasta;
    SettingsStore opcoes{pasta.filePath(QStringLiteral("ilharc")), padroesDoMod()};
    IslandModel modelo;
    QQuickView ilha;
    QQuickView painel;

    Cena()
    {
        bindOptions(opcoes, modelo);
        opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        opcoes.setValue(QStringLiteral("islandVolume"), 0);
        opcoes.setValue(QStringLiteral("islandRecycleBin"), 1);
        modelo.recycleBin()->setContents(12, 300);
        loadIslandSurface(ilha, &modelo, QSize(800, 600));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(1280, 800);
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
    QQuickItem *naIlha(const QString &nome) const { return procura(ilha.rootObject(), nome); }
    QQuickItem *noPainel(const QString &nome) const { return procura(painel.rootObject(), nome); }
    static QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
    void avanca(double segundos)
    {
        modelo.advanceTime(segundos);
        QMetaObject::invokeMethod(ilha.rootObject(), "avancar", Q_ARG(QVariant, segundos));
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, segundos));
    }
    void abre()
    {
        QQuickItem *botao = naIlha(QStringLiteral("lixeira"));
        QVERIFY(botao && botao->isVisible());
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio(botao));
        QCOMPARE(modelo.openPanel(), QStringLiteral("recycleBin"));
        (void)QTest::qWaitForWindowExposed(&painel);
        avanca(5);
    }
    QString texto(const QString &nome) const
    {
        QQuickItem *i = noPainel(nome);
        return i ? i->property("text").toString() : QStringLiteral("(sem %1)").arg(nome);
    }
    QColor cor(QQuickItem *i)
    {
        const QImage quadro = painel.grabWindow().convertToFormat(QImage::Format_ARGB32);
        return QColor(quadro.pixel(meio(i) - QPoint(0, 11))); // acima do texto
    }
};

class TesteLixeiraImagem : public QObject {
    Q_OBJECT
private slots:
    // Mod 105931-105934 e 110818: o ícone, a contagem ao lado (nada vazia) e a dica.
    void oItemMostraAContagem()
    {
        Cena cena;
        QQuickItem *item = cena.naIlha(QStringLiteral("lixeira"));
        QVERIFY(item && item->isVisible());
        QCOMPARE(cena.naIlha(QStringLiteral("itensDaLixeira"))->property("text").toString(), QStringLiteral("12"));
        const double comContagem = item->width();
        QCOMPARE(item->property("nome").toString(), QString::fromUtf8("Lixeira\n12 itens · 300 KB"));
        cena.modelo.recycleBin()->setContents(0, 0);
        QCOMPARE(cena.naIlha(QStringLiteral("itensDaLixeira"))->property("text").toString(), QString());
        QVERIFY(item->width() < comContagem); // sem a contagem, só a vaga do ícone
        QCOMPARE(item->property("nome").toString(), QStringLiteral("Lixeira\nVazia"));
    }

    // Mod 62812-62827: 272 de largura úteis (300 com as margens de 14) e 40 + 10 + 28 de altura;
    // 62631-62639: o que ela tem sob o título.
    void oPainelMostraOQueTem()
    {
        Cena cena;
        cena.abre();
        QQuickItem *conteudo = cena.noPainel(QStringLiteral("painelDaLixeira"));
        QCOMPARE(conteudo->implicitWidth(), 272.0);
        QCOMPARE(conteudo->implicitHeight(), 78.0);
        QCOMPARE(cena.texto(QStringLiteral("linhaDaLixeira")), QString::fromUtf8("12 itens · 300 KB"));
        QVERIFY(!cena.noPainel(QStringLiteral("listraDaLixeira"))->isVisible());
        // Com a lixeira contada de novo (a da abertura chegando), o painel acompanha (SetContents).
        cena.modelo.recycleBin()->setContents(1, 2048);
        QCOMPARE(cena.texto(QStringLiteral("linhaDaLixeira")).left(6), QStringLiteral("1 item"));
    }

    // Mod 62726-62739 e 62666-62686: o primeiro clique pergunta (o botão fica vermelho e diz
    // "Esvaziar? Clique de novo"); o segundo esvazia; vazia, o botão não faz nada.
    void oBotaoPerguntaAntesDeEsvaziar()
    {
        Cena cena;
        cena.abre();
        RecycleBinModel *lixeira = cena.modelo.recycleBin();
        QSignalSpy pedido(lixeira, &RecycleBinModel::emptyRequested);
        QQuickItem *esvaziar = cena.noPainel(QStringLiteral("botaoEsvaziarLixeira"));
        QVERIFY(esvaziar);
        const QColor antes = cena.cor(esvaziar);
        QVERIFY2(antes.red() < 120, qPrintable(antes.name())); // cinza de vidro, não vermelho

        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(esvaziar));
        QVERIFY(lixeira->asking());
        QCOMPARE(pedido.size(), 0);
        for (int i = 0; i < 20; ++i)
            cena.avanca(0.05);
        const QColor vermelho = cena.cor(esvaziar);
        QVERIFY2(vermelho.red() > 170 && vermelho.green() < 100, qPrintable(vermelho.name()));

        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(esvaziar));
        QCOMPARE(pedido.size(), 1);
        QVERIFY(lixeira->emptying());
        cena.avanca(0.1);
        QCOMPARE(cena.texto(QStringLiteral("linhaDaLixeira")), QStringLiteral("Esvaziando…"));
        QVERIFY(cena.noPainel(QStringLiteral("listraDaLixeira"))->isVisible());
        // O ícone balança enquanto esvazia (62614): o balanço sai do repouso.
        cena.avanca(0.1);
        QVERIFY(qAbs(cena.noPainel(QStringLiteral("painelDaLixeira"))->childItems().first()->rotation()) > 0.01);

        // Deu certo: "✓ Esvaziada", a listra some e o ícone pula (62617-62622).
        lixeira->emptyFinished(true);
        lixeira->setContents(0, 0);
        QCOMPARE(cena.texto(QStringLiteral("linhaDaLixeira")), QString::fromUtf8("✓ Esvaziada"));
        QVERIFY(!cena.noPainel(QStringLiteral("listraDaLixeira"))->isVisible());
        cena.avanca(0.15);
        QVERIFY(cena.noPainel(QStringLiteral("painelDaLixeira"))->property("pulando").toBool());
        QVERIFY(cena.noPainel(QStringLiteral("painelDaLixeira"))->childItems().first()->scale() > 1.01);
        cena.avanca(1);
        QVERIFY(!cena.noPainel(QStringLiteral("painelDaLixeira"))->property("pulando").toBool());
    }

    // Mod 62640: o aviso de que não deu fica em vermelho-alaranjado.
    void quandoNaoDaParaEsvaziarOTextoFicaVermelho()
    {
        Cena cena;
        cena.abre();
        RecycleBinModel *lixeira = cena.modelo.recycleBin();
        lixeira->emptyClicked();
        lixeira->emptyClicked();
        lixeira->emptyFinished(false);
        cena.avanca(0.1);
        QCOMPARE(cena.texto(QStringLiteral("linhaDaLixeira")), QString::fromUtf8("Não deu para esvaziar"));
        const QColor cor = cena.noPainel(QStringLiteral("linhaDaLixeira"))->property("color").value<QColor>();
        QVERIFY(cor.red() > 240 && cor.green() > 100 && cor.green() < 130 && cor.blue() < 90);
    }

    // Mod 62687 e 62721: "Abrir" fecha o painel e pede o trash:/ (nada abre aqui).
    void abrirFechaOPainelEPedeALixeira()
    {
        Cena cena;
        cena.abre();
        QSignalSpy abrir(cena.modelo.recycleBin(), &RecycleBinModel::openRequested);
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(cena.noPainel(QStringLiteral("botaoAbrirLixeira"))));
        QCOMPARE(abrir.size(), 1);
        QCOMPARE(abrir.last().at(0).toUrl(), QUrl(QStringLiteral("trash:/")));
        QCOMPARE(cena.modelo.openPanel(), QString());
    }
};

ILHA_TEST_MAIN(TesteLixeiraImagem)
#include "teste_lixeira_imagem.moc"
