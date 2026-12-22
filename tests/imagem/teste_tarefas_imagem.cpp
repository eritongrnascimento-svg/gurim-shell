// As tarefas desenhadas fora da tela (mod: TasksPanel, 51925-52629): o botão na pílula abre o
// painel; "Nova tarefa" abre a caixa e Enter adiciona; o círculo conclui a tarefa, que desce
// para "Concluídas", e a traz de volta; sob o mouse, editar e apagar. Com o painel aberto, a
// letra digitada abre a caixa; as linhas crescem, encolhem e deslizam.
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
        opcoes.setValue(QStringLiteral("islandTasks"), 1);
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
    QQuickItem *noPainel(const QString &nome) const { return procura(painel.rootObject(), nome); }
    // A linha procurada já no lugar: a lista refeita se dispõe no quadro seguinte, e as linhas
    // de antes saem depois.
    QQuickItem *naTarefa(const QString &titulo, const char *nome) const
    {
        QTest::qWait(20);
        QQuickItem *linha = noPainel(QStringLiteral("tarefa:") + titulo);
        return linha ? procura(linha, QLatin1String(nome)) : nullptr;
    }
    static QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
    void abre()
    {
        QQuickItem *botao = procura(ilha.rootObject(), QStringLiteral("tarefas"));
        QVERIFY(botao && botao->isVisible());
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio(botao));
        QCOMPARE(modelo.openPanel(), QStringLiteral("tasks"));
        (void)QTest::qWaitForWindowExposed(&painel);
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, 5));
    }
    void clica(QQuickItem *i) { QTest::mouseClick(&painel, Qt::LeftButton, {}, meio(i)); }
    void avanca(double segundos) { QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, segundos)); }
    bool pedeOTeclado() const { return painel.rootObject()->property("pedeOTeclado").toBool(); }
    void digita(const QByteArray &texto)
    {
        for (const char c : texto)
            QTest::keyClick(&painel, c);
    }
    QStringList titulos()
    {
        QStringList saida;
        for (const QVariant &v : modelo.tasks()->tasks())
            saida << v.toMap().value(QStringLiteral("title")).toString();
        return saida;
    }
};

class TesteTarefasImagem : public QObject {
    Q_OBJECT
private slots:
    void novaTarefaComEnter()
    {
        Cena cena;
        cena.abre();
        QCOMPARE(cena.noPainel(QStringLiteral("nadaPendente"))->property("text").toString(), QStringLiteral("Nada pendente"));
        QVERIFY(!cena.noPainel(QStringLiteral("caixaDaTarefa"))->isVisible());
        cena.clica(cena.noPainel(QStringLiteral("novaTarefa")));
        QQuickItem *caixa = cena.noPainel(QStringLiteral("caixaDaTarefa"));
        QVERIFY(caixa->isVisible());
        QTRY_VERIFY(caixa->hasActiveFocus());
        cena.digita("Pagar a luz");
        QTest::keyClick(&cena.painel, Qt::Key_Return);
        QCOMPARE(cena.titulos(), QStringList{"Pagar a luz"});
        QVERIFY(!caixa->isVisible());
        QVERIFY(cena.noPainel(QStringLiteral("tarefa:Pagar a luz")));
        QCOMPARE(cena.noPainel(QStringLiteral("tarefasEmAndamento"))->property("text").toString(),
                 QStringLiteral("1 em andamento"));
        // Esc com a caixa aberta só a fecha; o seguinte fecha o painel.
        cena.clica(cena.noPainel(QStringLiteral("novaTarefa")));
        QTRY_VERIFY(caixa->hasActiveFocus());
        QTest::keyClick(&cena.painel, Qt::Key_Escape);
        QVERIFY(!caixa->isVisible());
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("tasks"));
        QTest::keyClick(&cena.painel, Qt::Key_Escape);
        QCOMPARE(cena.modelo.openPanel(), QString());
    }

    void oCirculoConcluiEDesmarca()
    {
        Cena cena;
        cena.modelo.tasks()->add(QStringLiteral("um"));
        cena.modelo.tasks()->add(QStringLiteral("dois"));
        cena.abre();
        cena.clica(cena.naTarefa(QStringLiteral("um"), "marcar"));
        QVERIFY(!cena.modelo.tasks()->tasks().at(1).toMap().value(QStringLiteral("done")).toBool()); // ainda no lugar
        QTRY_VERIFY(cena.naTarefa(QStringLiteral("um"), "tituloDaTarefa")->property("font").value<QFont>().strikeOut());
        cena.modelo.setNow(QDateTime(QDate(2026, 10, 6), QTime(14, 50, 1)));
        QCOMPARE(cena.modelo.tasks()->completed(), 1);
        QVERIFY(cena.noPainel(QStringLiteral("concluidas"))->isVisible());
        QCOMPARE(cena.noPainel(QStringLiteral("concluidas"))->property("text").toString(), QStringLiteral("Concluídas  ·  1"));
        QVERIFY(cena.naTarefa(QStringLiteral("um"), "tituloDaTarefa")->property("font").value<QFont>().strikeOut());

        // Clicado de novo antes de descer, fica.
        cena.clica(cena.naTarefa(QStringLiteral("dois"), "marcar"));
        cena.clica(cena.naTarefa(QStringLiteral("dois"), "marcar"));
        cena.modelo.setNow(QDateTime(QDate(2026, 10, 6), QTime(14, 50, 2)));
        QCOMPARE(cena.modelo.tasks()->completed(), 1);

        cena.clica(cena.naTarefa(QStringLiteral("um"), "marcar"));
        QCOMPARE(cena.modelo.tasks()->completed(), 0);
        QCOMPARE(cena.titulos(), (QStringList{"dois", "um"}));
    }

    void editarEApagarSobOMouse()
    {
        Cena cena;
        cena.modelo.tasks()->add(QStringLiteral("um"));
        cena.abre();
        QQuickItem *linha = cena.noPainel(QStringLiteral("tarefa:um"));
        QVERIFY(!cena.naTarefa(QStringLiteral("um"), "editarTarefa")->isVisible());
        QTest::mouseMove(&cena.painel, Cena::meio(linha));
        QTRY_VERIFY(cena.naTarefa(QStringLiteral("um"), "editarTarefa")->isVisible());
        cena.clica(cena.naTarefa(QStringLiteral("um"), "editarTarefa"));
        QQuickItem *caixa = cena.noPainel(QStringLiteral("caixaDaTarefa"));
        QCOMPARE(caixa->property("text").toString(), QStringLiteral("um"));
        QTRY_VERIFY(caixa->hasActiveFocus());
        cena.digita("!");
        QTest::keyClick(&cena.painel, Qt::Key_Return);
        QCOMPARE(cena.titulos(), QStringList{"um!"});

        linha = cena.noPainel(QStringLiteral("tarefa:um!"));
        QTest::mouseMove(&cena.painel, Cena::meio(linha));
        QTRY_VERIFY(cena.naTarefa(QStringLiteral("um!"), "apagarTarefa")->isVisible());
        cena.clica(cena.naTarefa(QStringLiteral("um!"), "apagarTarefa"));
        // Encolhe primeiro e só então sai (mod: RowLeaves, 51989).
        QCOMPARE(cena.titulos(), QStringList{"um!"});
        cena.avanca(5);
        QVERIFY(cena.titulos().isEmpty());
    }

    // Aberto pelo clique, o painel pede o teclado, e a letra digitada sem clique nele abre
    // "Nova tarefa" com ela (mod 52011); aberto pelo mouse parado, não pede (mod 30599).
    void digitarSemCliqueAbreANovaTarefa()
    {
        Cena cena;
        cena.abre();
        QVERIFY(cena.pedeOTeclado());
        cena.digita("Pagar");
        QQuickItem *caixa = cena.noPainel(QStringLiteral("caixaDaTarefa"));
        QVERIFY(caixa->isVisible());
        QTRY_VERIFY(caixa->hasActiveFocus());
        QCOMPARE(caixa->property("text").toString(), QStringLiteral("Pagar"));
        QTest::keyClick(&cena.painel, Qt::Key_Return);
        QCOMPARE(cena.titulos(), QStringList{"Pagar"});
        // Enter com a caixa fechada não abre nada; Esc fecha o painel.
        QTest::keyClick(&cena.painel, Qt::Key_Return);
        QVERIFY(!caixa->isVisible());
        QTest::keyClick(&cena.painel, Qt::Key_Escape);
        QCOMPARE(cena.modelo.openPanel(), QString());
        QVERIFY(!cena.pedeOTeclado());
    }

    void soOPainelDeEscreverAbertoPorCliquePedeOTeclado()
    {
        Cena cena;
        cena.modelo.setHoverOpens(true);
        cena.modelo.hoverItem(QStringLiteral("tasks"), 70);
        cena.modelo.advanceTime(0.45);
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("tasks"));
        QVERIFY(cena.modelo.panelQuiet());
        QVERIFY(!cena.pedeOTeclado());
        cena.modelo.pressPanel();
        QVERIFY(cena.pedeOTeclado());
        cena.modelo.clickItem(QStringLiteral("clock"), 70);
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("calendar"));
        QVERIFY(!cena.pedeOTeclado());
    }

    // A nova cresce de nada até as 46 (mod: RowArrives, 52233).
    void aNovaCresce()
    {
        Cena cena;
        cena.abre();
        cena.digita("um");
        QTest::keyClick(&cena.painel, Qt::Key_Return);
        QQuickItem *linha = cena.noPainel(QStringLiteral("tarefa:um"));
        QVERIFY(linha->height() < 1);
        cena.avanca(0.1);
        QVERIFY(linha->height() > 1 && linha->height() < 46);
        cena.avanca(5);
        QCOMPARE(linha->height(), 46.0);
    }

    // A marcada desliza para o topo das concluídas, depois de "Concluídas" (mod 52064-52072):
    // dois no topo, um embaixo (52), e depois de marcada, em 52 + 4 + 28.
    void aMarcadaDeslizaParaAsConcluidas()
    {
        Cena cena;
        cena.modelo.tasks()->add(QStringLiteral("um"));
        cena.modelo.tasks()->add(QStringLiteral("dois"));
        cena.abre();
        QCOMPARE(cena.noPainel(QStringLiteral("tarefa:um"))->y(), 52.0);
        cena.clica(cena.naTarefa(QStringLiteral("um"), "marcar"));
        cena.modelo.setNow(QDateTime(QDate(2026, 10, 6), QTime(14, 50, 1)));
        QCOMPARE(cena.modelo.tasks()->completed(), 1);
        QQuickItem *linha = cena.noPainel(QStringLiteral("tarefa:um"));
        QCOMPARE(linha->y(), 52.0);
        cena.avanca(0.1);
        QVERIFY(linha->y() > 52 && linha->y() < 84);
        cena.avanca(5);
        QCOMPARE(linha->y(), 84.0);
    }

    // Sem animações, tudo salta para o lugar no primeiro quadro (issue 08).
    void semAnimacoesSalta()
    {
        Cena cena;
        cena.modelo.setAnimations(false, 0, 100, 0);
        cena.modelo.tasks()->add(QStringLiteral("um"));
        cena.modelo.tasks()->add(QStringLiteral("dois"));
        cena.abre();
        cena.clica(cena.naTarefa(QStringLiteral("um"), "marcar"));
        cena.modelo.setNow(QDateTime(QDate(2026, 10, 6), QTime(14, 50, 1)));
        cena.avanca(0.001);
        QCOMPARE(cena.noPainel(QStringLiteral("tarefa:um"))->y(), 84.0);
    }

    // As de baixo sobem enquanto a apagada encolhe, sem nunca descer, nem quando ela sai.
    void asDeBaixoSobemSemPulo()
    {
        Cena cena;
        cena.modelo.tasks()->add(QStringLiteral("um"));
        cena.modelo.tasks()->add(QStringLiteral("dois"));
        cena.abre();
        QTest::mouseMove(&cena.painel, Cena::meio(cena.noPainel(QStringLiteral("tarefa:dois"))));
        QTRY_VERIFY(cena.naTarefa(QStringLiteral("dois"), "apagarTarefa")->isVisible());
        cena.clica(cena.naTarefa(QStringLiteral("dois"), "apagarTarefa"));
        double antes = cena.noPainel(QStringLiteral("tarefa:um"))->y();
        for (int i = 0; i < 100 && cena.titulos().size() == 2; ++i) {
            cena.avanca(0.02);
            const double agora = cena.noPainel(QStringLiteral("tarefa:um"))->y();
            QVERIFY2(agora <= antes + 1e-9, qPrintable(QStringLiteral("%1 > %2").arg(agora).arg(antes)));
            antes = agora;
        }
        QCOMPARE(cena.titulos(), QStringList{"um"});
        cena.avanca(0.02);
        QVERIFY(cena.noPainel(QStringLiteral("tarefa:um"))->y() <= antes + 1e-9);
    }

    // Fechado no meio do encolher, a apagada sai de vez.
    void fecharNoMeioApagaDeVez()
    {
        Cena cena;
        cena.modelo.tasks()->add(QStringLiteral("um"));
        cena.abre();
        QTest::mouseMove(&cena.painel, Cena::meio(cena.noPainel(QStringLiteral("tarefa:um"))));
        QTRY_VERIFY(cena.naTarefa(QStringLiteral("um"), "apagarTarefa")->isVisible());
        cena.clica(cena.naTarefa(QStringLiteral("um"), "apagarTarefa"));
        cena.modelo.closePanel();
        QVERIFY(cena.titulos().isEmpty());
    }
};

ILHA_TEST_MAIN(TesteTarefasImagem)
#include "teste_tarefas_imagem.moc"
