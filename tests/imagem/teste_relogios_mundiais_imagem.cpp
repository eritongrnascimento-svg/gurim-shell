// Os relógios de outras cidades desenhados fora da tela (mod: o item na pílula, 105813 e a largura
// de dois textos, 102208; as dicas, 110746 e 110751; o clique, 118545): um item de duas linhas por
// relógio e o globo sem nenhum, só com a opção e sem "dentro do relógio", a dica do relógio com a
// lista, e o editor no painel do calendário (adicionar pela busca, tirar, o botão do calendário). A hora é
// a dada à ilha e o fuso daqui é fixo (TZ).
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QQuickItem>
#include <QQuickView>
#include <QTemporaryDir>

#include <ctime>

struct Cena {
    QTemporaryDir pasta;
    SettingsStore opcoes{pasta.filePath(QStringLiteral("ilharc")), padroesDoMod()};
    IslandModel modelo;
    QQuickView ilha;
    QQuickView painel;

    Cena(int ligado = 1, int dentro = 0, const QString &fusos = QString())
    {
        opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        opcoes.setValue(QStringLiteral("islandVolume"), 0);
        opcoes.setValue(QStringLiteral("islandClockFormat"), 1);
        opcoes.setValue(QStringLiteral("islandWorldClocks"), ligado);
        opcoes.setValue(QStringLiteral("islandWorldClocksInClock"), dentro);
        opcoes.setValue(QStringLiteral("worldClockZones"), fusos);
        bindOptions(opcoes, modelo);
        modelo.setNow(QDateTime(QDate(2026, 1, 15), QTime(5, 0))); // 20:00 do dia 14 em Greenwich
        loadIslandSurface(ilha, &modelo, QSize(800, 600));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(1280, 800);
        loadPanelSurface(painel, &modelo, ilha.rootObject());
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
    static void todos(QQuickItem *em, const QString &nome, QList<QQuickItem *> &lista)
    {
        if (!em)
            return;
        if (em->objectName() == nome)
            lista.append(em);
        for (QQuickItem *filho : em->childItems())
            todos(filho, nome, lista);
    }
    QQuickItem *naIlha(const QString &nome) const { return procura(ilha.rootObject(), nome); }
    QQuickItem *noPainel(const QString &nome) const { return procura(painel.rootObject(), nome); }
    QList<QQuickItem *> relogios() const
    {
        QList<QQuickItem *> lista;
        todos(naIlha(QStringLiteral("relogiosMundiais")), QStringLiteral("relogioMundial"), lista);
        return lista;
    }
    static QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
    void avanca(double segundos)
    {
        modelo.advanceTime(segundos);
        QMetaObject::invokeMethod(ilha.rootObject(), "avancar", Q_ARG(QVariant, segundos));
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, segundos));
    }
    void abrePeloItem()
    {
        QQuickItem *item = naIlha(QStringLiteral("relogiosMundiais"));
        QVERIFY(item && item->isVisible());
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio(item));
        QCOMPARE(modelo.openPanel(), QStringLiteral("calendar"));
        (void)QTest::qWaitForWindowExposed(&painel);
        avanca(5);
    }
};

class TesteRelogiosMundiaisImagem : public QObject {
    Q_OBJECT
private slots:
    void initTestCase()
    {
        qputenv("TZ", "Asia/Tokyo");
        tzset();
    }

    // Mod 101417 e 105821: o item só com a opção; o globo sem relógio nenhum (nenhum relógio escrito).
    void oItemSoComAOpcaoEOGloboSemRelogio()
    {
        Cena cena(0);
        QQuickItem *item = cena.naIlha(QStringLiteral("relogiosMundiais"));
        QVERIFY(item && !item->isVisible());
        cena.opcoes.setValue(QStringLiteral("islandWorldClocks"), 1);
        QTRY_VERIFY(item->isVisible());
        QCOMPARE(cena.relogios().size(), 0);
        QVERIFY(item->property("nome").toString().contains(QStringLiteral("Relógios mundiais")));
        cena.opcoes.setValue(QStringLiteral("islandWorldClocks"), 0);
        QTRY_VERIFY(!item->isVisible());
    }

    // Mod 105823-105827 e 102208: um item de duas linhas por relógio (o nome sobre a hora, "−1" com o dia
    // atrás), cada um da largura da mais larga (mínimo de 30); com "dentro do relógio", nenhum.
    void umItemDeDuasLinhasPorRelogio()
    {
        Cena cena(1, 0, QStringLiteral("America/New_York\nAsia/Kolkata"));
        QQuickItem *grupo = cena.naIlha(QStringLiteral("relogiosMundiais"));
        QTRY_COMPARE(cena.relogios().size(), 2);
        const QList<QQuickItem *> itens = cena.relogios();
        auto texto = [&](int i, const char *nome) {
            return Cena::procura(itens[i], QString::fromLatin1(nome))->property("text").toString();
        };
        QCOMPARE(texto(0, "nomeDoRelogio"), QStringLiteral("New York"));
        QCOMPARE(texto(0, "horaDoRelogio"), QStringLiteral("15:00 −1"));
        QCOMPARE(texto(1, "nomeDoRelogio"), QStringLiteral("Kolkata"));
        QCOMPARE(texto(1, "horaDoRelogio"), QStringLiteral("01:30"));
        const double e = grupo->property("escala").toDouble();
        for (QQuickItem *item : itens)
            QVERIFY(item->width() >= qRound(30 * e) && item->width() <= qRound(140 * e));
        // Lado a lado, o grupo tem a largura dos dois e do espaço entre eles.
        QVERIFY(itens[1]->x() >= itens[0]->width());
        QCOMPARE(grupo->width(), itens[1]->x() + itens[1]->width());
        QCOMPARE(grupo->property("nome").toString(), QStringLiteral("New York  15:00\nKolkata  01:30"));
        // A hora anda com a da ilha.
        cena.modelo.setNow(QDateTime(QDate(2026, 1, 15), QTime(5, 1)));
        QTRY_COMPARE(Cena::procura(cena.relogios()[0], QStringLiteral("horaDoRelogio"))->property("text").toString(),
                     QStringLiteral("15:01 −1"));
        // Com "dentro do relógio", nenhum item.
        cena.opcoes.setValue(QStringLiteral("islandWorldClocksInClock"), 1);
        QTRY_VERIFY(!grupo->isVisible());
    }

    // Mod 110746-110751: a dica do item é a lista; a do relógio, só com "dentro do relógio", a lista com o
    // dia marcado, em uma bolha de cantos arredondados (117155).
    void asDicasDoItemEDoRelogio()
    {
        Cena cena(1, 0, QStringLiteral("America/New_York\nAsia/Kolkata"));
        QTRY_COMPARE(cena.relogios().size(), 2);
        QQuickItem *dica = cena.naIlha(QStringLiteral("dica"));
        QQuickItem *grupo = cena.naIlha(QStringLiteral("relogiosMundiais"));
        QTest::mouseMove(&cena.ilha, Cena::meio(grupo));
        QMetaObject::invokeMethod(cena.ilha.rootObject(), "avancar", Q_ARG(QVariant, 0.5));
        QTRY_VERIFY(dica->isVisible());
        QCOMPARE(dica->property("text").toString(), QStringLiteral("New York  15:00\nKolkata  01:30"));
        cena.avanca(1); // a bolha já cresceu
        QCOMPARE(cena.naIlha(QStringLiteral("bolhaDaDica"))->property("radius").toDouble(),
                 double(qRound(12 * grupo->property("escala").toDouble())));
        // O relógio, sem a opção: nenhuma dica.
        QQuickItem *hora = cena.naIlha(QStringLiteral("hora"));
        QTest::mouseMove(&cena.ilha, Cena::meio(hora));
        QTRY_VERIFY(!dica->isVisible());
        cena.opcoes.setValue(QStringLiteral("islandWorldClocksInClock"), 1);
        // (Sem o mouse mudar de item, a espera não recomeça: sai e volta.)
        QTest::mouseMove(&cena.ilha, QPoint(1, cena.ilha.height() - 1));
        QTest::mouseMove(&cena.ilha, Cena::meio(hora));
        QVERIFY(!dica->isVisible());
        QMetaObject::invokeMethod(cena.ilha.rootObject(), "avancar", Q_ARG(QVariant, 0.5));
        QTRY_VERIFY(dica->isVisible());
        QCOMPARE(dica->property("text").toString(), QStringLiteral("New York  15:00 −1\nKolkata  01:30"));
    }

    // Mod 118545: o clique no item abre o editor no painel do calendário; busca, adiciona e tira.
    void oEditorAdicionaETira()
    {
        Cena cena;
        QTRY_VERIFY(cena.naIlha(QStringLiteral("relogiosMundiais"))->isVisible());
        cena.abrePeloItem();
        QQuickItem *editor = cena.noPainel(QStringLiteral("editorDosRelogios"));
        QVERIFY(editor && editor->isVisible());
        QVERIFY(cena.noPainel(QStringLiteral("nenhumRelogio"))->isVisible());
        QQuickItem *busca = cena.noPainel(QStringLiteral("buscaDoRelogio"));
        QVERIFY(busca);
        busca->setProperty("text", QStringLiteral("kolkata"));
        QQuickItem *achado = cena.noPainel(QStringLiteral("achado-0"));
        QTRY_VERIFY(achado && achado->isVisible());
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(achado));
        QCOMPARE(cena.opcoes.value(QStringLiteral("worldClockZones")).toString(), QStringLiteral("Asia/Kolkata"));
        QTRY_COMPARE(cena.relogios().size(), 1);
        QTRY_VERIFY(cena.noPainel(QStringLiteral("relogioDaLista-0"))->isVisible());
        QTRY_VERIFY(!cena.noPainel(QStringLiteral("nenhumRelogio"))->isVisible());
        // Enter escolhe o primeiro achado.
        busca->setProperty("text", QStringLiteral("tokyo"));
        QTRY_VERIFY(cena.noPainel(QStringLiteral("achado-0"))->isVisible());
        busca->forceActiveFocus();
        QTest::keyClick(&cena.painel, Qt::Key_Return);
        QCOMPARE(cena.opcoes.value(QStringLiteral("worldClockZones")).toString(), QStringLiteral("Asia/Kolkata\nAsia/Tokyo"));
        // No limite de dois, o campo some.
        QTRY_VERIFY(!cena.noPainel(QStringLiteral("buscaDoRelogio"))->parentItem()->isVisible());
        // A Column só põe a linha nova no lugar no polish; até lá ela fica em y 0, por cima da linha 0,
        // e o clique acertava o "x" dela (sob carga, o polish atrasa). Espera as duas linhas separadas.
        QQuickItem *linha0 = cena.noPainel(QStringLiteral("relogioDaLista-0"));
        QQuickItem *linha1 = cena.noPainel(QStringLiteral("relogioDaLista-1"));
        QTRY_VERIFY(linha1->mapToScene(QPointF()).y() >= linha0->mapToScene(QPointF()).y() + linha0->height());
        QQuickItem *tirar = cena.noPainel(QStringLiteral("tirarRelogio-0"));
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(tirar));
        QCOMPARE(cena.opcoes.value(QStringLiteral("worldClockZones")).toString(), QStringLiteral("Asia/Tokyo"));
        // "Concluir" volta ao calendário.
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(cena.noPainel(QStringLiteral("concluirRelogios"))));
        QTRY_VERIFY(!cena.noPainel(QStringLiteral("editorDosRelogios"))->isVisible());
        QVERIFY(!cena.modelo.worldClocks()->editing());
    }

    // Mod 117018-117027 e 117111: a dica quebra o texto em 320 px e é tão larga quanto ele; um nome de 63 letras
    // não a leva além disso nem da superfície (117142).
    void aDicaMedeOTextoESemPassarDaSuperficie()
    {
        const QString longo = QStringLiteral("Um nome muito comprido de relogio para ver a dica quebrar em linhas");
        Cena cena(1, 1, QStringLiteral("America/New_York\t") + longo.left(63) + QStringLiteral("\nAsia/Kolkata"));
        QQuickItem *hora = cena.naIlha(QStringLiteral("hora"));
        QQuickItem *dica = cena.naIlha(QStringLiteral("dica"));
        QTest::mouseMove(&cena.ilha, Cena::meio(hora));
        QTRY_VERIFY(dica->isVisible());
        const double e = cena.naIlha(QStringLiteral("relogiosMundiais"))->property("escala").toDouble();
        QVERIFY(dica->width() <= 320 * e + 2 * qRound(12 * e) + 1);
        cena.avanca(1); // a bolha já cresceu
        int linhas = 0;
        for (QQuickItem *filho : cena.naIlha(QStringLiteral("bolhaDaDica"))->childItems())
            linhas = qMax(linhas, filho->property("lineCount").toInt());
        QVERIFY(linhas >= 3); // o nome quebrou em duas, e o outro relógio
        // Dentro da superfície também na altura: ela guarda a da dica de mais linhas (a ilha está em baixo).
        QVERIFY(dica->y() >= 0 && dica->y() + dica->height() <= cena.ilha.rootObject()->height() + 0.5);
        QVERIFY(cena.naIlha(QStringLiteral("medidaDaAltura"))->height() >= dica->height() - 0.5);
        QVERIFY(dica->x() >= 0 && dica->x() + dica->width() <= cena.ilha.rootObject()->width() + 0.5);
        QCOMPARE(cena.naIlha(QStringLiteral("bolhaDaDica"))->property("radius").toDouble(), double(qRound(12 * e)));
    }

    // Mod 117014: com as dicas desligadas só a do relógio dos relógios mundiais aparece.
    void aDicaDoRelogioApareceComAsDicasDesligadas()
    {
        Cena cena(1, 1, QStringLiteral("America/New_York\nAsia/Kolkata"));
        cena.opcoes.setValue(QStringLiteral("islandTips"), 0);
        QQuickItem *dica = cena.naIlha(QStringLiteral("dica"));
        QTest::mouseMove(&cena.ilha, Cena::meio(cena.naIlha(QStringLiteral("hora"))));
        QTRY_VERIFY(dica->isVisible());
        QCOMPARE(dica->property("text").toString(), QStringLiteral("New York  15:00 −1\nKolkata  01:30"));
    }

    // Mod 60397: o nome que o usuário dá ao relógio vale (como o DisplayName); sem ele, a cidade.
    void oEditorDaONomeAoRelogio()
    {
        Cena cena;
        cena.abrePeloItem();
        QQuickItem *nome = cena.noPainel(QStringLiteral("nomeDoRelogio"));
        QQuickItem *busca = cena.noPainel(QStringLiteral("buscaDoRelogio"));
        QVERIFY(nome && busca);
        nome->setProperty("text", QStringLiteral("Casa"));
        busca->setProperty("text", QStringLiteral("kolkata"));
        QQuickItem *achado = cena.noPainel(QStringLiteral("achado-0"));
        QTRY_VERIFY(achado && achado->isVisible());
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(achado));
        QCOMPARE(cena.opcoes.value(QStringLiteral("worldClockZones")).toString(), QStringLiteral("Asia/Kolkata\tCasa"));
        QTRY_COMPARE(Cena::procura(cena.relogios().value(0), QStringLiteral("nomeDoRelogio"))->property("text").toString(),
                     QStringLiteral("Casa"));
        QCOMPARE(nome->property("text").toString(), QString());
    }

    // O calendário aberto pelo relógio tem o botão dos relógios (sem item para clicar, com eles dentro do
    // relógio); ele abre o editor.
    void oBotaoDoCalendarioAbreOEditor()
    {
        Cena cena(1, 1);
        QCOMPARE(cena.naIlha(QStringLiteral("relogiosMundiais"))->isVisible(), false);
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, Cena::meio(cena.naIlha(QStringLiteral("hora"))));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("calendar"));
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        cena.avanca(5);
        QQuickItem *botao = cena.noPainel(QStringLiteral("botaoDosRelogios"));
        QVERIFY(botao && botao->isVisible());
        QVERIFY(!cena.noPainel(QStringLiteral("editorDosRelogios"))->isVisible());
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(botao));
        QTRY_VERIFY(cena.noPainel(QStringLiteral("editorDosRelogios"))->isVisible());
        QVERIFY(!cena.noPainel(QStringLiteral("botaoDosRelogios"))->isVisible());
        QVERIFY(cena.modelo.worldClocks()->editing());
        // Sem a opção, nenhum botão.
        cena.opcoes.setValue(QStringLiteral("islandWorldClocks"), 0);
        QTRY_VERIFY(!cena.noPainel(QStringLiteral("botaoDosRelogios"))->isVisible());
    }
};

ILHA_TEST_MAIN(TesteRelogiosMundiaisImagem)
#include "teste_relogios_mundiais_imagem.moc"
