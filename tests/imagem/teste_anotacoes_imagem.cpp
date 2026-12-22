// As anotações desenhadas fora da tela (mod: NotesPanel, 51279-51901): o botão na pílula abre o
// painel; o que se digita na caixa vira anotação com Ctrl+Enter; Tópicos e Enter fazem a lista
// de tópicos; o clique numa anotação a edita, Esc larga a edição e só o seguinte fecha o
// painel; o "x" apaga e o botão de copiar mostra o visto. Aberto, o que se digita vai para a
// caixa sem clique; a anotação nova cresce e a apagada encolhe.
#include "aplicativo/lists_binding.h"
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QQuickItem>
#include <QQuickView>
#include <QTemporaryDir>

struct Cena {
    QTemporaryDir pasta;
    SettingsStore opcoes{pasta.filePath(QStringLiteral("ilharc")), padroesDoMod()};
    SettingsStore listas{QString(), listOptions()};
    IslandModel modelo;
    QQuickView ilha;
    QQuickView painel;

    Cena()
    {
        bindOptions(opcoes, modelo);
        bindLists(listas, modelo);
        opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        opcoes.setValue(QStringLiteral("islandVolume"), 0);
        opcoes.setValue(QStringLiteral("islandNotes"), 1);
        modelo.setNow(QDateTime(QDate(2026, 10, 6), QTime(14, 50)));
        loadIslandSurface(ilha, &modelo, QSize(800, 600));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(800, 600);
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
    QQuickItem *item(const char *nome) const { return procura(ilha.rootObject(), QLatin1String(nome)); }
    QQuickItem *noPainel(const char *nome) const { return procura(painel.rootObject(), QLatin1String(nome)); }
    static QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
    void abre()
    {
        QQuickItem *botao = item("anotacoes");
        QVERIFY(botao && botao->isVisible());
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio(botao));
        QCOMPARE(modelo.openPanel(), QStringLiteral("notes"));
        (void)QTest::qWaitForWindowExposed(&painel);
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, 5));
    }
    void clica(const char *nome) { QTest::mouseClick(&painel, Qt::LeftButton, {}, meio(noPainel(nome))); }
    void digita(const QByteArray &texto)
    {
        for (const char c : texto)
            QTest::keyClick(&painel, c);
    }
    void avanca(double segundos) { QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, segundos)); }
    QString texto(const char *nome) const { return noPainel(nome)->property("text").toString(); }
};

class TesteAnotacoesImagem : public QObject {
    Q_OBJECT
private slots:
    void escreverEAdicionarComCtrlEnter()
    {
        Cena cena;
        cena.abre();
        QVERIFY(cena.noPainel("semAnotacoes")->isVisible());
        QCOMPARE(cena.texto("tituloDasAnotacoes"), QStringLiteral("Anotações"));
        cena.clica("caixaDaAnotacao");
        QTRY_VERIFY(cena.noPainel("caixaDaAnotacao")->hasActiveFocus());
        cena.digita("Comprar pao");
        QCOMPARE(cena.texto("contagemDaAnotacao"), QStringLiteral("11 / 2000"));
        QTest::keyClick(&cena.painel, Qt::Key_Return, Qt::ControlModifier);
        QCOMPARE(cena.modelo.notes()->notes().size(), 1);
        QCOMPARE(cena.texto("caixaDaAnotacao"), QString());
        QCOMPARE(cena.texto("textoDaAnotacao0"), QStringLiteral("Comprar pao"));
        QCOMPARE(cena.texto("tituloDasAnotacoes"), QStringLiteral("Anotações  ·  1"));
        QVERIFY(!cena.noPainel("semAnotacoes")->isVisible());
        // O botão também adiciona.
        cena.digita("Outra");
        cena.clica("adicionarAnotacao");
        QCOMPARE(cena.texto("textoDaAnotacao0"), QStringLiteral("Outra"));
    }

    void topicosEEnter()
    {
        Cena cena;
        cena.abre();
        cena.clica("caixaDaAnotacao");
        QTRY_VERIFY(cena.noPainel("caixaDaAnotacao")->hasActiveFocus());
        cena.clica("topicos");
        cena.digita("um");
        QTest::keyClick(&cena.painel, Qt::Key_Return);
        cena.digita("dois");
        QTest::keyClick(&cena.painel, Qt::Key_Return);
        QTest::keyClick(&cena.painel, Qt::Key_Return);
        cena.digita("fim");
        QCOMPARE(cena.modelo.notes()->draft(), QStringLiteral("• um\n• dois\nfim"));
    }

    void editarEscECopiarEApagar()
    {
        Cena cena;
        cena.modelo.notes()->setDraft(QStringLiteral("primeira"));
        cena.modelo.notes()->commit();
        cena.abre();
        cena.clica("textoDaAnotacao0");
        QCOMPARE(cena.texto("caixaDaAnotacao"), QStringLiteral("primeira"));
        QVERIFY(cena.noPainel("salvarAnotacao")->isVisible());
        QVERIFY(cena.noPainel("caixaDaAnotacao")->hasActiveFocus());
        cena.digita("!");
        cena.clica("salvarAnotacao");
        QCOMPARE(cena.texto("textoDaAnotacao0"), QStringLiteral("primeira!"));

        // Esc larga a edição e o painel fica; o seguinte fecha.
        cena.clica("editarAnotacao0");
        QVERIFY(cena.modelo.notes()->editing() != 0);
        QTest::keyClick(&cena.painel, Qt::Key_Escape);
        QCOMPARE(cena.modelo.notes()->editing(), 0.0);
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("notes"));

        cena.clica("copiarAnotacao0");
        QCOMPARE(cena.noPainel("copiarAnotacao0")->property("icone").toString(), QStringLiteral("check"));
        cena.clica("apagarAnotacao0");
        QCOMPARE(cena.modelo.notes()->notes().size(), 1); // encolhe primeiro (mod 51341)
        cena.avanca(5);
        QVERIFY(cena.modelo.notes()->notes().isEmpty());
        QVERIFY(cena.noPainel("semAnotacoes")->isVisible());

        QTest::keyClick(&cena.painel, Qt::Key_Escape);
        QCOMPARE(cena.modelo.openPanel(), QString());
    }

    // Aberto pelo clique, o painel pede o teclado e a caixa já o recebe, com o cursor no fim
    // (mod: OnOpen 51290, OnChar 51378).
    void oQueSeDigitaVaiParaACaixaSemClique()
    {
        Cena cena;
        cena.modelo.notes()->setDraft(QStringLiteral("rascunho"));
        cena.abre();
        QVERIFY(cena.painel.rootObject()->property("pedeOTeclado").toBool());
        QTRY_VERIFY(cena.noPainel("caixaDaAnotacao")->hasActiveFocus());
        cena.digita("!");
        QCOMPARE(cena.modelo.notes()->draft(), QStringLiteral("rascunho!"));
    }

    // A nova cresce de nada (mod: RowArrives, 51526); a apagada encolhe esmaecendo e só então
    // sai (RowLeaves, 51341); fechado o painel no meio, sai de vez.
    void aNovaCresceEAApagadaEncolhe()
    {
        Cena cena;
        cena.abre();
        cena.digita("um");
        QTest::keyClick(&cena.painel, Qt::Key_Return, Qt::ControlModifier);
        QQuickItem *linha = cena.noPainel("anotacao0");
        QVERIFY(linha->height() < 1);
        cena.avanca(0.1);
        QVERIFY(linha->height() > 1 && linha->height() < 66);
        cena.avanca(5);
        QCOMPARE(linha->height(), 66.0);
        QCOMPARE(linha->opacity(), 1.0);

        QTest::qWait(20); // a lista se dispõe no quadro seguinte
        cena.clica("apagarAnotacao0");
        cena.avanca(0.1);
        QVERIFY(linha->height() > 1 && linha->height() < 66);
        QVERIFY(linha->opacity() < 1);
        QCOMPARE(cena.modelo.notes()->notes().size(), 1);
        cena.modelo.closePanel();
        QVERIFY(cena.modelo.notes()->notes().isEmpty());
    }

    // Mod 51372: sem anotação aberta, Esc fecha o painel e o que estava escrito fica.
    void escFechaSemPerderORascunho()
    {
        Cena cena;
        cena.abre();
        cena.clica("caixaDaAnotacao");
        QTRY_VERIFY(cena.noPainel("caixaDaAnotacao")->hasActiveFocus());
        cena.digita("pela metade");
        QTest::keyClick(&cena.painel, Qt::Key_Escape);
        QCOMPARE(cena.modelo.openPanel(), QString());
        QCOMPARE(cena.modelo.notes()->draft(), QStringLiteral("pela metade"));
    }

    // Mod 51272: a caixa não passa de 2000 caracteres.
    void aCaixaParaEm2000()
    {
        Cena cena;
        cena.modelo.notes()->setDraft(QString(1999, u'a'));
        cena.abre();
        // No meio da parte à mostra da caixa (o texto longo rola).
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {},
                          Cena::meio(cena.noPainel("caixaDaAnotacao")->parentItem()->parentItem()));
        QTRY_VERIFY(cena.noPainel("caixaDaAnotacao")->hasActiveFocus());
        QTest::keyClick(&cena.painel, Qt::Key_End, Qt::ControlModifier);
        cena.digita("bcd");
        QCOMPARE(cena.texto("caixaDaAnotacao").size(), 2000);
        QCOMPARE(cena.modelo.notes()->draft(), QString(1999, u'a') + u'b');
    }
};

ILHA_TEST_MAIN(TesteAnotacoesImagem)
#include "teste_anotacoes_imagem.moc"
