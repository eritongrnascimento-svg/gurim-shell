// A prateleira desenhada fora da tela (mod: Island::DragOverAt e DropAt, 117508-117636, e
// ShelfPanel, 67976-68575): arquivos arrastados sobre a pílula (eventos de arrastar e soltar do Qt
// mandados à janela, como os do compositor) acendem a bolha e ficam guardados ao soltar; o item
// aparece com a contagem; o painel lista, abre pelo clique, tira pelo "x", limpa, rola pela roda
// e começa o arrasto para fora (só o pedido: o QDrag do sistema é do aplicativo). Arquivos numa
// pasta temporária.
#include "aplicativo/lists_binding.h"
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QFile>
#include <QMimeData>
#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>
#include <QTemporaryDir>

struct Cena {
    QTemporaryDir pasta;
    SettingsStore opcoes{pasta.filePath(QStringLiteral("ilharc")), padroesDoMod()};
    SettingsStore daPrateleira{QString(), shelfOptions()};
    IslandModel modelo;
    QQuickView ilha;
    QQuickView painel;

    Cena()
    {
        bindOptions(opcoes, modelo);
        bindShelf(daPrateleira, modelo);
        opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        opcoes.setValue(QStringLiteral("islandVolume"), 0);
        opcoes.setValue(QStringLiteral("islandShelf"), 1);
        opcoes.setValue(QStringLiteral("islandFolderDrag"), 1);
        loadIslandSurface(ilha, &modelo, QSize(800, 600));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(1280, 800);
        loadPanelSurface(painel, &modelo, ilha.rootObject());
    }
    QString cria(const QString &nome)
    {
        const QString caminho = pasta.filePath(nome);
        QFile f(caminho);
        if (f.open(QIODevice::WriteOnly))
            f.write("x");
        return caminho;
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
    QPoint meioDaPilula() const { return meio(naIlha(QStringLiteral("pilula"))); }
    void avanca(double segundos)
    {
        modelo.advanceTime(segundos);
        QMetaObject::invokeMethod(ilha.rootObject(), "avancar", Q_ARG(QVariant, segundos));
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, segundos));
    }
    QString bolha() const
    {
        QQuickItem *b = naIlha(QStringLiteral("bolhaDeTexto"));
        return b && b->isVisible() ? b->property("texto").toString() : QString();
    }

    // O arrasto chegando à pílula, como o compositor o entrega; devolve a ação aceita
    // (Qt::IgnoreAction: recusado).
    QMimeData dados;
    Qt::DropActions acoes;
    QPoint ondeEsta;
    Qt::DropAction chega(const QList<QUrl> &urls, Qt::DropActions permitidas, QPoint p = {})
    {
        dados.setUrls(urls);
        acoes = permitidas;
        ondeEsta = p.isNull() ? meioDaPilula() : p;
        QDragEnterEvent entra(ondeEsta, acoes, &dados, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&ilha, &entra);
        return anda(ondeEsta + QPoint(1, 0));
    }
    Qt::DropAction anda(QPoint p)
    {
        ondeEsta = p;
        QDragMoveEvent movido(p, acoes, &dados, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&ilha, &movido);
        return movido.isAccepted() ? movido.dropAction() : Qt::IgnoreAction;
    }
    Qt::DropAction solta(Qt::DropActions permitidas)
    {
        QDropEvent solto(QPointF(ondeEsta), permitidas, &dados, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&ilha, &solto);
        return solto.isAccepted() ? solto.dropAction() : Qt::IgnoreAction;
    }
    void sai()
    {
        QDragLeaveEvent saiu;
        QCoreApplication::sendEvent(&ilha, &saiu);
    }
    void abre()
    {
        QQuickItem *botao = naIlha(QStringLiteral("prateleira"));
        QVERIFY(botao && botao->isVisible());
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio(botao));
        QCOMPARE(modelo.openPanel(), QStringLiteral("shelf"));
        (void)QTest::qWaitForWindowExposed(&painel);
        avanca(5);
    }
    QQuickItem *linha(const QString &nome) const
    {
        QTest::qWait(20);
        return noPainel(QStringLiteral("arquivo:") + nome);
    }
};

class TestePrateleiraImagem : public QObject {
    Q_OBJECT
private slots:
    // Mod 117534-117563 e 117601-117635: arquivos sobre a pílula, copiados (só o caminho fica),
    // a bolha pedindo para soltar e, solto, quantos há; o item com a contagem (105895).
    void soltarNaPilulaGuarda()
    {
        Cena cena;
        const QString a = cena.cria(QStringLiteral("foto.png")), b = cena.cria(QStringLiteral("nota.txt"));
        QVERIFY(!cena.naIlha(QStringLiteral("prateleira"))->isVisible());
        QCOMPARE(cena.chega({QUrl::fromLocalFile(a), QUrl::fromLocalFile(b)}, Qt::CopyAction | Qt::MoveAction),
                 Qt::CopyAction);
        cena.avanca(0.5);
        QCOMPARE(cena.bolha(), QStringLiteral("Solte para pôr na prateleira"));
        QVERIFY(cena.modelo.property("pointerOnPill").toBool());
        QCOMPARE(cena.solta(Qt::CopyAction | Qt::MoveAction), Qt::CopyAction);
        QCOMPARE(cena.modelo.shelf()->paths(), (QStringList{b, a}));
        QCOMPARE(cena.bolha(), QStringLiteral("Na prateleira: 2"));
        QVERIFY(QFile::exists(a) && QFile::exists(b));
        QTRY_VERIFY(cena.naIlha(QStringLiteral("prateleira"))->isVisible());
        QCOMPARE(cena.naIlha(QStringLiteral("quantosNaPrateleira"))->property("text").toString(), QStringLiteral("2"));
        QCOMPARE(cena.naIlha(QStringLiteral("prateleira"))->property("nome").toString(),
                 QStringLiteral("Prateleira\nArquivos: 2"));
        // 1,6 s e some esmaecendo (110272).
        cena.avanca(1.7);
        cena.avanca(0.3);
        QCOMPARE(cena.bolha(), QString());
    }

    // Mod: ShelfDropEffect (117442) e DragHasFiles (67895): só arquivos daqui, copiados ou
    // ligados; nunca movidos. Desligada, a pílula não os toma. Saindo, a bolha vai embora.
    void soQuandoPode()
    {
        Cena cena;
        const QString a = cena.cria(QStringLiteral("a.txt"));
        // Cada arrasto chega e sai (o compositor manda a saída de um antes de outro chegar).
        QCOMPARE(cena.chega({QUrl::fromLocalFile(a)}, Qt::MoveAction), Qt::IgnoreAction);
        QVERIFY(!cena.modelo.textBubbleShown());
        cena.sai();
        QCOMPARE(cena.chega({QUrl(QStringLiteral("https://kde.org/"))}, Qt::CopyAction), Qt::IgnoreAction);
        cena.sai();
        QCOMPARE(cena.chega({QUrl::fromLocalFile(a)}, Qt::LinkAction), Qt::LinkAction);
        QVERIFY(cena.modelo.textBubbleShown());
        cena.sai();
        QVERIFY(!cena.modelo.textBubbleShown());
        QVERIFY(!cena.modelo.property("pointerOnPill").toBool());
        QCOMPARE(cena.modelo.shelf()->count(), 0);
        cena.opcoes.setValue(QStringLiteral("islandShelf"), 0);
        QCOMPARE(cena.chega({QUrl::fromLocalFile(a)}, Qt::CopyAction), Qt::IgnoreAction);
        QCOMPARE(cena.solta(Qt::CopyAction), Qt::IgnoreAction);
        QCOMPARE(cena.modelo.shelf()->count(), 0);
    }

    // Mod 117517-117547: sobre o item das pastas a prateleira não os toma (e a bolha vai
    // embora); no resto da pílula, sim.
    void naoSobreAsPastas()
    {
        Cena cena;
        cena.opcoes.setValue(QStringLiteral("islandFolders"), 1);
        const QString a = cena.cria(QStringLiteral("a.txt"));
        QQuickItem *pastas = cena.naIlha(QStringLiteral("pastas"));
        QTRY_VERIFY(pastas->isVisible());
        const QPoint nasPastas = Cena::meio(pastas);
        const QPoint noRelogio = Cena::meio(cena.naIlha(QStringLiteral("hora")));
        QCOMPARE(cena.chega({QUrl::fromLocalFile(a)}, Qt::CopyAction, nasPastas), Qt::IgnoreAction);
        QVERIFY(!cena.modelo.textBubbleShown());
        QCOMPARE(cena.anda(noRelogio), Qt::CopyAction);
        QVERIFY(cena.modelo.textBubbleShown());
        QCOMPARE(cena.anda(nasPastas), Qt::IgnoreAction);
        QVERIFY(!cena.modelo.textBubbleShown());
        QCOMPARE(cena.solta(Qt::CopyAction), Qt::IgnoreAction);
        QCOMPARE(cena.modelo.shelf()->count(), 0);
        QCOMPARE(cena.chega({QUrl::fromLocalFile(a)}, Qt::CopyAction, noRelogio), Qt::CopyAction);
        QCOMPARE(cena.solta(Qt::CopyAction), Qt::CopyAction);
        QCOMPARE(cena.modelo.shelf()->count(), 1);
    }

    // Mod: ShelfPanel (68053-68313): o nome e a pasta; o "x" sob o mouse tira; o clique abre e
    // fecha; "Limpar tudo" esvazia e o painel fecha (FollowShelf, 75781).
    void oPainelListaAbreETira()
    {
        Cena cena;
        const QString a = cena.cria(QStringLiteral("um.txt")), b = cena.cria(QStringLiteral("dois.txt")),
                      c = cena.cria(QStringLiteral("tres.txt"));
        cena.modelo.shelf()->add({QUrl::fromLocalFile(a), QUrl::fromLocalFile(b), QUrl::fromLocalFile(c)});
        cena.abre();
        QCOMPARE(cena.noPainel(QStringLiteral("tituloDaPrateleira"))->property("text").toString(), QStringLiteral("Prateleira"));
        QQuickItem *dois = cena.linha(QStringLiteral("dois.txt"));
        QVERIFY(dois && dois->isVisible());
        QCOMPARE(Cena::procura(dois, QStringLiteral("pasta"))->property("text").toString(), cena.pasta.path());
        QTest::mouseMove(&cena.painel, Cena::meio(dois));
        QQuickItem *x = Cena::procura(dois, QStringLiteral("tirarDaPrateleira"));
        QTRY_VERIFY(x->isVisible());
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(x));
        QCOMPARE(cena.modelo.shelf()->paths(), (QStringList{c, a}));
        QVERIFY(QFile::exists(b));

        QSignalSpy abertos(cena.modelo.shelf(), &ShelfModel::openRequested);
        QQuickItem *um = cena.linha(QStringLiteral("um.txt"));
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(um) - QPoint(80, 0));
        QCOMPARE(abertos.count(), 1);
        QCOMPARE(abertos.at(0).at(0).toUrl(), QUrl::fromLocalFile(a));
        QCOMPARE(cena.modelo.openPanel(), QString());

        cena.abre();
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(cena.noPainel(QStringLiteral("limparTudo"))));
        QCOMPARE(cena.modelo.shelf()->count(), 0);
        QCOMPARE(cena.modelo.openPanel(), QString());
    }

    // Mod: OnMouseMove (68222) e DragOut (68365): segurado e arrastado 6 px, o arquivo sai
    // (copiado por islandFolderDrag); enquanto sai, a superfície do painel só fica com o painel,
    // para o soltar cair no app de baixo.
    void arrastarParaFora()
    {
        Cena cena;
        const QString a = cena.cria(QStringLiteral("sai.txt"));
        cena.modelo.shelf()->add({QUrl::fromLocalFile(a)});
        cena.abre();
        QSignalSpy pedidos(cena.modelo.shelf(), &ShelfModel::dragRequested);
        const QPoint p = Cena::meio(cena.linha(QStringLiteral("sai.txt"))) - QPoint(80, 0);
        QTest::mousePress(&cena.painel, Qt::LeftButton, {}, p);
        QTest::mouseMove(&cena.painel, p + QPoint(3, 0));
        QCOMPARE(pedidos.count(), 0);
        QTest::mouseMove(&cena.painel, p + QPoint(10, 0));
        QCOMPARE(pedidos.count(), 1);
        QCOMPARE(pedidos.at(0).at(0).toString(), a);
        QCOMPARE(pedidos.at(0).at(1).toInt(), int(Qt::CopyAction));
        QCOMPARE(panelInputRegion(cena.painel).boundingRect().size(),
                 cena.noPainel(QStringLiteral("painel"))->property("alvo").toRectF().toAlignedRect().size());
        // O soltar acontece fora; a linha não abre o arquivo.
        QSignalSpy abertos(cena.modelo.shelf(), &ShelfModel::openRequested);
        QTest::mouseRelease(&cena.painel, Qt::LeftButton, {}, p + QPoint(10, 0));
        cena.modelo.shelf()->dragDone(Qt::CopyAction);
        QCOMPARE(abertos.count(), 0);
        QCOMPARE(panelInputRegion(cena.painel).boundingRect().size(), cena.painel.size());
        QCOMPARE(cena.modelo.shelf()->count(), 1);
    }

    // Mod 68373-68380 e DrawAsk (68165): a pergunta sob a lista; "Movidos" fica lembrado.
    void aPerguntaSobALista()
    {
        Cena cena;
        cena.opcoes.setValue(QStringLiteral("islandFolderDrag"), 0);
        const QString a = cena.cria(QStringLiteral("pergunta.txt"));
        cena.modelo.shelf()->add({QUrl::fromLocalFile(a)});
        cena.abre();
        const QPoint p = Cena::meio(cena.linha(QStringLiteral("pergunta.txt"))) - QPoint(80, 0);
        QTest::mousePress(&cena.painel, Qt::LeftButton, {}, p);
        QTest::mouseMove(&cena.painel, p + QPoint(10, 0));
        QTest::mouseRelease(&cena.painel, Qt::LeftButton, {}, p + QPoint(10, 0));
        cena.avanca(5);
        QQuickItem *pergunta = cena.noPainel(QStringLiteral("perguntaDaPrateleira"));
        QTRY_VERIFY(pergunta->isVisible());
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(Cena::procura(pergunta, QStringLiteral("movidos"))));
        QCOMPARE(cena.opcoes.value(QStringLiteral("islandFolderDrag")).toInt(), 2);
        QVERIFY(!cena.modelo.shelf()->asking());
    }

    // Mod: Layout (68504) e OnWheel (68316): até 7 linhas; a roda rola uma a cada meio dente.
    void seteLinhasEARoda()
    {
        Cena cena;
        QList<QUrl> muitos;
        for (int i = 0; i < 9; ++i)
            muitos << QUrl::fromLocalFile(cena.cria(QStringLiteral("f%1").arg(i)));
        cena.modelo.shelf()->add(muitos); // f8 primeiro
        cena.abre();
        QQuickItem *conteudo = cena.noPainel(QStringLiteral("painelDaPrateleira"));
        QCOMPARE(conteudo->implicitHeight(), 32 + 7 * 52.0);
        QVERIFY(cena.linha(QStringLiteral("f8"))->isVisible());
        QVERIFY(!cena.linha(QStringLiteral("f1"))->isVisible());
        const QPoint p = Cena::meio(cena.linha(QStringLiteral("f5")));
        QWheelEvent roda(p, cena.painel.mapToGlobal(p), QPoint(), QPoint(0, -120), Qt::NoButton, Qt::NoModifier,
                         Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(&cena.painel, &roda);
        QTRY_COMPARE(conteudo->property("topo").toInt(), 2);
        QVERIFY(!cena.linha(QStringLiteral("f8"))->isVisible());
        QVERIFY(cena.linha(QStringLiteral("f0"))->isVisible());
    }

    // Mod: AfterPrune (75796) e Draw (68075): todos sumidos ao abrir, a prateleira vazia diz como usar.
    void vaziaDizComoUsar()
    {
        Cena cena;
        const QString a = cena.cria(QStringLiteral("some.txt"));
        cena.modelo.shelf()->add({QUrl::fromLocalFile(a)});
        QFile::remove(a);
        cena.abre();
        QQuickItem *vazia = cena.noPainel(QStringLiteral("prateleiraVazia"));
        QTRY_VERIFY(vazia && vazia->isVisible());
        QVERIFY(!cena.noPainel(QStringLiteral("limparTudo"))->isVisible());
        QCOMPARE(cena.noPainel(QStringLiteral("painelDaPrateleira"))->implicitHeight(), 112.0);
    }
};

ILHA_TEST_MAIN(TestePrateleiraImagem)
#include "teste_prateleira_imagem.moc"
