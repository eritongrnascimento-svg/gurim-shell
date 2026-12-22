// Os itens que não cabem rolam com a roda, e o entalhe para antes do vizinho (mod: 106444-106521,
// ScrollPill, 75279, e NotchBodyMax, 106799); o relógio no meio não troca de lado à toa (106279-106305).
#include "aplicativo/tray_binding.h"
#include "apoio/fake_tray_source.h"
#include "apoio/teste.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QJSValue>
#include <QQuickItem>
#include <QQuickView>
#include <QWheelEvent>

struct Cena {
    FakeTraySource bandeja;
    IslandModel modelo;
    QQuickView ilha;
    QSize tela;

    // `icones` ícones fixados na bandeja alargam a pílula; `entalhes` 0 é a ilha inteira e `lugar`, o
    // entalhe desta superfície.
    Cena(QSize tamanho, int icones, int entalhes = 0, int lugar = 1, bool barra = false, bool relogioNoMeio = false,
         bool volume = false)
        : tela(tamanho)
    {
        bindTraySource(bandeja, modelo);
        QStringList ids;
        QList<TrayItem> itens;
        for (int i = 0; i < icones; ++i) {
            ids << QStringLiteral("x%1").arg(i);
            itens << FakeTraySource::item(ids.last(), TrayItem::Active, qRgb(0, 0, 255));
        }
        modelo.tray()->setArrangement(ids.join(QLatin1Char('\n')), QString());
        modelo.setLocale(QLocale(QLocale::Portuguese, QLocale::Brazil));
        modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 1, 50)));
        modelo.controlCenter()->setItemWanted(false);
        modelo.sound()->setState(SoundState{volume, 0.5});
        if (entalhes)
            modelo.setPillNotches(entalhes);
        if (barra)
            modelo.setStyle(IslandModel::BarStyle);
        modelo.setClockCenter(relogioNoMeio);
        bandeja.set(itens);
        carrega(ilha, entalhes ? modelo.notch(lugar) : nullptr);
    }
    void carrega(QQuickView &view, QObject *entalhe)
    {
        loadIslandSurface(view, &modelo, tela, entalhe);
        view.show();
        (void)QTest::qWaitForWindowExposed(&view);
        QTest::mouseMove(&view, QPoint(1, view.height() - 1));
    }
    QQuickItem *raiz() const { return ilha.rootObject(); }
    QQuickItem *pilula() const { return raiz()->findChild<QQuickItem *>(QStringLiteral("pilula")); }
    QVariant propriedade(const char *nome) const { return pilula()->property(nome); }
    double numero(const char *nome) const { return propriedade(nome).toDouble(); }
    QVariantMap mapa(const char *nome) const { return propriedade(nome).value<QJSValue>().toVariant().toMap(); }
    QStringList ordem() const
    {
        QStringList nomes;
        for (const QVariant &nome : mapa("disposicao").value(QStringLiteral("ordem")).toList())
            nomes << nome.toString();
        return nomes;
    }
    static QQuickItem *procura(QQuickItem *em, const QString &nome)
    {
        if (em->objectName() == nome && em->isVisible())
            return em;
        for (QQuickItem *filho : em->childItems())
            if (QQuickItem *achado = procura(filho, nome))
                return achado;
        return nullptr;
    }
    QQuickItem *item(const QString &nome) const { return procura(raiz(), nome); }
    // O primeiro ícone da bandeja à mostra e onde ele está na pílula.
    qreal xDoPrimeiroIcone() const
    {
        QQuickItem *icone = item(QStringLiteral("iconeDaBandeja"));
        return icone ? icone->mapToItem(pilula(), QPointF()).x() : -1e9; // na pílula: ela se move com a dica
    }
    QPoint meioDaPilula() const { return pilula()->mapToScene(QPointF(pilula()->width() / 2, pilula()->height() / 2)).toPoint(); }
    void roda(QPoint onde, int dx, int dy)
    {
        QWheelEvent evento(onde, ilha.mapToGlobal(onde), QPoint(), QPoint(dx, dy), Qt::NoButton, {}, Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(&ilha, &evento);
    }
    // Espera a mola chegar a `alvo`.
    bool rolouAte(double alvo) const
    {
        return qAbs(numero("rolagemAtual") - alvo) < 0.5;
    }
};

class TesteRolagemImagem : public QObject {
    Q_OBJECT
private slots:
    // Mod (106457): a pílula para a margem e mais 24 antes das bordas da tela; o resto é o que rola.
    void aPilulaParaAntesDasBordasDaTela()
    {
        Cena cena(QSize(400, 200), 14);
        QVERIFY(cena.propriedade("rolando").toBool());
        const int margem = cena.raiz()->property("margem").toInt();
        QCOMPARE(cena.propriedade("larguraAberta").toInt(), 400 - 2 * margem - 24);
        QVERIFY(cena.raiz()->width() <= 400);
        // Os itens se veem entre as pontas redondas: a largura do que aparece é a do espaço dos itens.
        QCOMPARE(cena.mapa("disposicao").value(QStringLiteral("largura")).toDouble(), cena.numero("larguraMaximaDoConteudo"));
        QVERIFY(cena.mapa("disposicao").value(QStringLiteral("excesso")).toDouble() > 100);
    }

    void comEspacoNaoHaRolagem()
    {
        Cena cena(QSize(800, 200), 3);
        QVERIFY(!cena.propriedade("rolando").toBool());
        QVERIFY(!cena.item(QStringLiteral("esmaeceOFim")));
        // A roda sem o que rolar não faz nada.
        cena.roda(cena.meioDaPilula(), 0, -120);
        QCOMPARE(cena.numero("rolagemPedida"), 0.0);
    }

    // Mod (75279, 119960): cada passo da roda anda dois ícones; os itens deslizam com a mola, a ponta
    // com mais itens além esmaece e não passa do começo nem do fim.
    void aRodaRolaOsItensEEsmaeceAPonta()
    {
        Cena cena(QSize(400, 200), 14);
        const double excesso = cena.mapa("disposicao").value(QStringLiteral("excesso")).toDouble();
        QMetaObject::invokeMethod(cena.raiz(), "avancar", Q_ARG(QVariant, 5.0)); // a pílula termina de abrir
        const qreal antes = cena.xDoPrimeiroIcone();
        QVERIFY(!cena.item(QStringLiteral("esmaeceOComeco")));
        QVERIFY(cena.item(QStringLiteral("esmaeceOFim")));
        // Para baixo (a roda de volta, -120): adiante.
        cena.roda(cena.meioDaPilula(), 0, -120);
        QCOMPARE(cena.numero("rolagemPedida"), 52.0); // 2 * a vaga de um ícone, 26
        QTRY_VERIFY(cena.rolouAte(52));
        QVERIFY2(qAbs(cena.xDoPrimeiroIcone() - (antes - 52)) < 1.0, qPrintable(QString::number(cena.xDoPrimeiroIcone()) + " antes " + QString::number(antes)));
        QVERIFY(cena.item(QStringLiteral("esmaeceOComeco")));
        QVERIFY(cena.item(QStringLiteral("esmaeceOFim")));
        // A horizontal para a direita também anda adiante, e para a esquerda, volta; a roda de ida (120),
        // volta.
        cena.roda(cena.meioDaPilula(), 120, 0);
        QCOMPARE(cena.numero("rolagemPedida"), 104.0);
        cena.roda(cena.meioDaPilula(), -120, 0);
        QCOMPARE(cena.numero("rolagemPedida"), 52.0);
        cena.roda(cena.meioDaPilula(), 0, 120);
        QCOMPARE(cena.numero("rolagemPedida"), 0.0);
        // No fim: não passa dele, e só a ponta do começo esmaece.
        for (int i = 0; i < 20; ++i)
            cena.roda(cena.meioDaPilula(), 0, -120);
        QCOMPARE(cena.numero("rolagemPedida"), excesso);
        QTRY_VERIFY(cena.rolouAte(excesso));
        QVERIFY(cena.item(QStringLiteral("esmaeceOComeco")));
        QVERIFY(!cena.item(QStringLiteral("esmaeceOFim")));
        // De volta ao começo: não passa dele.
        for (int i = 0; i < 20; ++i)
            cena.roda(cena.meioDaPilula(), 0, 120);
        QCOMPARE(cena.numero("rolagemPedida"), 0.0);
        QTRY_VERIFY(cena.rolouAte(0));
        QVERIFY(!cena.item(QStringLiteral("esmaeceOComeco")));
    }

    // Mod (119949): sobre um ícone da bandeja a roda rola a pílula (o ícone não é dos itens que usam a
    // roda), em vez de ir ao aplicativo.
    void aRodaSobreUmIconeDaBandejaRolaAPilula()
    {
        Cena cena(QSize(400, 200), 14);
        QQuickItem *icone = cena.item(QStringLiteral("iconeDaBandeja"));
        QVERIFY(icone);
        cena.roda(icone->mapToScene(QPointF(icone->width() / 2, icone->height() / 2)).toPoint(), 0, -120);
        QCOMPARE(cena.numero("rolagemPedida"), 52.0);
        QCOMPARE(cena.bandeja.writes, QStringList());
    }

    // Issue 122 com a rolagem: o meio é o do item como está na tela, e o item rolado para fora conta
    // como fora da pílula (mod: 106481, os que saem do que se vê).
    void umItemRoladoParaForaContaComoForaDaPilula()
    {
        Cena cena(QSize(400, 200), 14);
        QCOMPARE(cena.ordem(), (QStringList{QStringLiteral("tray"), QStringLiteral("clock")}));
        // O relógio vem depois dos ícones, além do que se vê.
        QVERIFY(!cena.mapa("meios").contains(QStringLiteral("clock")));
        QVERIFY(cena.mapa("meios").contains(QStringLiteral("tray")));
        const double excesso = cena.mapa("disposicao").value(QStringLiteral("excesso")).toDouble();
        for (int i = 0; i < 20; ++i)
            cena.roda(cena.meioDaPilula(), 0, -120);
        QTRY_VERIFY(cena.rolouAte(excesso));
        QVERIFY(cena.mapa("meios").contains(QStringLiteral("clock")));
        // O meio dele é onde ele está: o centro da hora, na pílula.
        QQuickItem *hora = cena.item(QStringLiteral("hora"));
        QVERIFY(hora);
        const qreal naPilula = hora->mapToItem(cena.pilula(), QPointF(hora->width() / 2, 0)).x();
        QVERIFY2(qAbs(cena.mapa("meios").value(QStringLiteral("clock")).toDouble() - naPilula) < 1.0,
                 qPrintable(QString::number(naPilula)));
    }

    // Mod (106472): o corpo do entalhe para antes do vizinho; o que passa rola.
    void oEntalheParaAntesDoVizinhoEORestoRola()
    {
        // Um só: a tela menos as curvas e a distância delas.
        Cena um(QSize(400, 200), 14, 1, 1);
        QVERIFY(um.propriedade("rolando").toBool());
        QCOMPARE(um.raiz()->property("larguraDoCorpo").toInt(), qRound(um.modelo.notchBodyMax(1, 400, 8)));
        // O corpo é o que se vê: nada passa dele.
        QCOMPARE(um.propriedade("larguraAberta").toInt(), um.raiz()->property("larguraDoCorpo").toInt());
        um.roda(um.meioDaPilula(), 0, -120);
        QCOMPARE(um.numero("rolagemPedida"), 52.0);
        QVERIFY(um.raiz()->width() <= 400);
    }

    // Dois entalhes: o dos ícones fica com o que o outro deixa; os corpos não se tocam.
    void doisEntalhesNaoSeTocam()
    {
        Cena a(QSize(400, 200), 14, 2, 0);
        int dosIcones = -1;
        for (int lugar : {0, 2})
            if (a.modelo.notch(lugar)->property("hasTray").toBool())
                dosIcones = lugar;
        QVERIFY(dosIcones >= 0);
        const int outro = dosIcones == 0 ? 2 : 0;
        QQuickView vizinho;
        Cena cena(QSize(400, 200), 14, 2, dosIcones);
        cena.carrega(vizinho, cena.modelo.notch(outro));
        QTRY_VERIFY(cena.propriedade("rolando").toBool());
        const int meu = cena.raiz()->property("larguraDoCorpo").toInt();
        const int dele = vizinho.rootObject()->property("larguraDoCorpo").toInt();
        // A distância é a das curvas e a de 8 (a 75%, a curva é 9): 18 + 8.
        QVERIFY2(meu + dele <= 400 - 18 - 8, qPrintable(QString::number(meu) + " + " + QString::number(dele)));
        QCOMPARE(meu, qRound(cena.modelo.notchBodyMax(dosIcones, 400, 8)));
    }

    // Mod (106496-106520): a Barra também rola, entre as suas pontas redondas, a meia espessura delas.
    void aBarraRolaEntreAsPontas()
    {
        Cena cena(QSize(400, 200), 14, 0, 1, true);
        QVERIFY(cena.propriedade("rolando").toBool());
        QCOMPARE(cena.numero("larguraMaximaDoConteudo"), 400.0 - 28);
        QCOMPARE(cena.mapa("disposicao").value(QStringLiteral("largura")).toDouble(), 400.0 - 28);
        // Sem o desvio de alinhamento: o que se vê é o miolo da barra, de 14 a 386.
        QQuickItem *primeiro = cena.item(QStringLiteral("iconeDaBandeja"));
        QVERIFY(primeiro);
        QVERIFY2(qAbs(primeiro->mapToScene({}).x() - (14 + (26 - primeiro->width()) / 2.0)) < 1.5,
                 qPrintable(QString::number(primeiro->mapToScene({}).x())));
        cena.roda(QPoint(200, 14), 0, -120);
        QCOMPARE(cena.numero("rolagemPedida"), 52.0);
        QTRY_VERIFY(cena.rolouAte(52));
        QVERIFY(cena.item(QStringLiteral("esmaeceOComeco")));
    }

    // Mod (106279-106284): o relógio fica onde estava enquanto outro lugar não for claramente melhor
    // (dentro de 0,6 ícone), para um item que vai e volta (o volume, aqui) não o fazer pular de lado.
    void oRelogioNaoTrocaDeLadoQuandoUmItemVaiEVolta()
    {
        Cena cena(QSize(800, 200), 1, 0, 1, false, true);
        cena.modelo.sound()->setState(SoundState{false, 0.5});
        QTRY_COMPARE(cena.ordem(), (QStringList{QStringLiteral("tray"), QStringLiteral("clock")}));
        // O volume chega: os dois lados ficam do mesmo tamanho com o relógio entre os itens (32 de
        // diferença contra 32 no fim), mas ele já estava no fim, e fica.
        cena.modelo.sound()->setState(SoundState{true, 0.5});
        QTRY_VERIFY(cena.ordem().size() == 3);
        QCOMPARE(cena.ordem().last(), QStringLiteral("clock"));
        // Vai e volta: sempre no mesmo lado.
        cena.modelo.sound()->setState(SoundState{false, 0.5});
        QTRY_COMPARE(cena.ordem().size(), 2);
        cena.modelo.sound()->setState(SoundState{true, 0.5});
        QTRY_COMPARE(cena.ordem().size(), 3);
        QCOMPARE(cena.ordem().last(), QStringLiteral("clock"));
    }

    // O contrário: o que chega com o relógio já no meio o põe onde os lados ficam parecidos.
    void semLembrancaORelogioVaiOndeOsLadosSaoParecidos()
    {
        Cena cena(QSize(800, 200), 1, 0, 1, false, true, true);
        QTRY_COMPARE(cena.ordem().size(), 3);
        QVERIFY(cena.ordem().at(1) == QStringLiteral("clock"));
    }
};

ILHA_TEST_MAIN(TesteRolagemImagem)
#include "teste_rolagem_imagem.moc"
