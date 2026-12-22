// As áreas de trabalho virtuais desenhadas fora da tela (mod: o item dos pontos, 105776 e 109818, e
// DesktopsPanel, 65918-66231): os pontos na pílula só com a opção e alguma área, a roda sobre eles, o
// painel com as áreas, "Nova área de trabalho" e "Visão de tarefas", e o lápis que abre a caixa do
// nome. Só o pedido: quem troca, renomeia e fecha é a fonte do sistema (testada com um KWin
// simulado), e aqui nenhuma área de verdade é tocada.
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
#include <QWheelEvent>

struct Cena {
    QTemporaryDir pasta;
    SettingsStore opcoes{pasta.filePath(QStringLiteral("ilharc")), padroesDoMod()};
    IslandModel modelo;
    QQuickView ilha;
    QQuickView painel;

    Cena(int pontos = 1)
    {
        opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        opcoes.setValue(QStringLiteral("islandVolume"), 0);
        opcoes.setValue(QStringLiteral("islandDesktops"), pontos);
        bindOptions(opcoes, modelo);
        loadIslandSurface(ilha, &modelo, QSize(800, 600));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(1280, 800);
        loadPanelSurface(painel, &modelo, ilha.rootObject());
    }
    // As áreas que o KWin diria: a primeira atual, e o nome de cada uma ("" sem).
    void areas(const QStringList &nomes, int atual = 0)
    {
        DesktopsState estado;
        estado.available = true;
        for (int i = 0; i < nomes.size(); ++i)
            estado.desktops.append({QStringLiteral("id%1").arg(i), nomes[i]});
        estado.currentId = QStringLiteral("id%1").arg(atual);
        modelo.desktops()->setState(estado);
    }
    static QQuickItem *procura(QQuickItem *em, const QString &nome)
    {
        if (!em)
            return nullptr;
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
        QQuickItem *pontos = naIlha(QStringLiteral("areasDeTrabalho"));
        QVERIFY(pontos && pontos->isVisible());
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio(pontos));
        QCOMPARE(modelo.openPanel(), QStringLiteral("desktops"));
        (void)QTest::qWaitForWindowExposed(&painel);
        avanca(5);
    }
    static void roda(QQuickWindow &janela, QPoint p, int delta)
    {
        QWheelEvent e(p, janela.mapToGlobal(p), QPoint(), QPoint(0, delta), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(&janela, &e);
    }
};

class TesteAreasDeTrabalhoImagem : public QObject {
    Q_OBJECT
private slots:
    // Mod 105778 e 109818: os pontos só com a opção e alguma área; um ponto por área (a atual com 10 de
    // comprimento e as outras com 4), e a dica é o nome da atual (110704).
    void ospontosSoComOpcaoEAlgumaArea()
    {
        Cena cena;
        QVERIFY(!cena.naIlha(QStringLiteral("areasDeTrabalho"))->isVisible());
        cena.areas({QString(), QStringLiteral("Trabalho"), QString()}, 1);
        QQuickItem *pontos = cena.naIlha(QStringLiteral("areasDeTrabalho"));
        QTRY_VERIFY(pontos->isVisible());
        QCOMPARE(pontos->property("nome").toString(), QStringLiteral("Trabalho"));
        const double e = pontos->property("escala").toDouble();
        QCOMPARE(pontos->width(), qRound((3 * 8 + 8) * e));
        QCOMPARE(pontos->childItems().size() > 0, true);
        cena.areas({});
        QTRY_VERIFY(!pontos->isVisible());
        cena.areas({QString()});
        QTRY_VERIFY(pontos->isVisible());
        // Sem a opção, nenhum ponto.
        cena.opcoes.setValue(QStringLiteral("islandDesktops"), 0);
        QTRY_VERIFY(!pontos->isVisible());
    }

    // Mod 119975: a roda para baixo pede a próxima, para cima a anterior.
    void aRodaPedeAProximaEAAnterior()
    {
        Cena cena;
        cena.areas({QString(), QString(), QString()}, 1);
        QQuickItem *pontos = cena.naIlha(QStringLiteral("areasDeTrabalho"));
        QTRY_VERIFY(pontos->isVisible());
        QSignalSpy pediu(cena.modelo.desktops(), &DesktopsModel::switchRequested);
        Cena::roda(cena.ilha, Cena::meio(pontos), -120);
        QCOMPARE(pediu.size(), 1);
        QCOMPARE(pediu.last().first().toString(), QStringLiteral("id2"));
        cena.areas({QString(), QString(), QString()}, 2); // o KWin confirma: a próxima conta dela
        Cena::roda(cena.ilha, Cena::meio(pontos), 120);
        QCOMPARE(pediu.size(), 2);
        QCOMPARE(pediu.last().first().toString(), QStringLiteral("id1"));
    }

    // Mod 66152-66170: o painel de 244 (260 e as duas margens de 8), uma linha de 36 por área, 7 antes
    // de "Nova área de trabalho"; um clique na linha vai à área; "Nova" e a visão de tarefas pedem.
    void oPainelMostraEPede()
    {
        Cena cena;
        cena.areas({QString(), QStringLiteral("Trabalho"), QString()});
        QTRY_VERIFY(cena.naIlha(QStringLiteral("areasDeTrabalho"))->isVisible());
        cena.abre();
        QQuickItem *conteudo = cena.noPainel(QStringLiteral("painelDasAreasDeTrabalho"));
        QVERIFY(conteudo);
        QCOMPARE(conteudo->implicitWidth(), 244.0);
        QCOMPARE(conteudo->implicitHeight(), 5 * 36.0 + 7);
        QQuickItem *um = cena.noPainel(QStringLiteral("area:Área de trabalho 1"));
        QQuickItem *dois = cena.noPainel(QStringLiteral("area:Trabalho"));
        QQuickItem *nova = cena.noPainel(QStringLiteral("areaNova"));
        QQuickItem *visao = cena.noPainel(QStringLiteral("visaoDeTarefas"));
        QVERIFY(um && dois && nova && visao);
        QCOMPARE(dois->y(), 36.0);
        QCOMPARE(nova->y(), 3 * 36.0 + 7);
        QCOMPARE(visao->y(), 4 * 36.0 + 7);
        // A atual leva o destaque (o azul do padrão), as outras não.
        const QImage quadro = cena.painel.grabWindow();
        const QColor atual = quadro.pixelColor(Cena::meio(um) + QPoint(60, 0));
        const QColor outra = quadro.pixelColor(Cena::meio(dois) + QPoint(60, 0));
        QVERIFY2(atual.blue() > outra.blue() + 20, qPrintable(atual.name() + QLatin1Char(' ') + outra.name()));

        QSignalSpy pediuCriar(cena.modelo.desktops(), &DesktopsModel::createRequested);
        QSignalSpy pediuVisao(cena.modelo.desktops(), &DesktopsModel::overviewRequested);
        QSignalSpy pediuTrocar(cena.modelo.desktops(), &DesktopsModel::switchRequested);
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(dois) + QPoint(-40, 0));
        QCOMPARE(pediuTrocar.size(), 1);
        QCOMPARE(pediuTrocar.first().first().toString(), QStringLiteral("id1"));
        QCOMPARE(cena.modelo.openPanel(), QString());
        cena.abre();
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(cena.noPainel(QStringLiteral("areaNova"))));
        QCOMPARE(pediuCriar.size(), 1);
        QCOMPARE(cena.modelo.openPanel(), QString());
        cena.abre();
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(cena.noPainel(QStringLiteral("visaoDeTarefas"))));
        QCOMPARE(pediuVisao.size(), 1);
    }

    // Mod 66011-66025 e 66121: o "x" fecha a área; o lápis abre a caixa com o nome, Enter o salva.
    void oLapisRenomeiaEOXFecha()
    {
        Cena cena;
        cena.areas({QString(), QStringLiteral("Trabalho"), QString()});
        QTRY_VERIFY(cena.naIlha(QStringLiteral("areasDeTrabalho"))->isVisible());
        cena.abre();
        QQuickItem *dois = cena.noPainel(QStringLiteral("area:Trabalho"));
        QVERIFY(dois);
        const QPoint noLapis = cena.painel.contentItem()->mapFromItem(dois, QPointF(dois->width() - 45, dois->height() / 2)).toPoint();
        const QPoint noX = cena.painel.contentItem()->mapFromItem(dois, QPointF(dois->width() - 15, dois->height() / 2)).toPoint();
        QSignalSpy pediuFechar(cena.modelo.desktops(), &DesktopsModel::removeRequested);
        QSignalSpy pediuNome(cena.modelo.desktops(), &DesktopsModel::renameRequested);
        QTest::mouseMove(&cena.painel, noLapis);
        cena.avanca(1);
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, noLapis);
        QQuickItem *caixa = cena.noPainel(QStringLiteral("caixaDoNomeDaArea"));
        QVERIFY(caixa);
        QTRY_COMPARE(caixa->property("text").toString(), QStringLiteral("Trabalho"));
        caixa->setProperty("text", QStringLiteral("  Casa "));
        QTest::keyClick(&cena.painel, Qt::Key_Return);
        QCOMPARE(pediuNome.size(), 1);
        QCOMPARE(pediuNome.first().at(0).toString(), QStringLiteral("id1"));
        QCOMPARE(pediuNome.first().at(1).toString(), QStringLiteral("Casa"));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("desktops")); // renomear não fecha a lista
        QTest::mouseMove(&cena.painel, noX);
        cena.avanca(1);
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, noX);
        QCOMPARE(pediuFechar.size(), 1);
        QCOMPARE(pediuFechar.first().first().toString(), QStringLiteral("id1"));
        QCOMPARE(cena.modelo.openPanel(), QString());
    }
};

ILHA_TEST_MAIN(TesteAreasDeTrabalhoImagem)
#include "teste_areas_de_trabalho_imagem.moc"
