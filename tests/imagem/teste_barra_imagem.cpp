// A Barra desenhada fora da tela, numa tela de 800 × 300: os itens nos cantos com o relógio
// no meio (islandBarCorners e islandBarFixedSides; mod: 106263 e 106522-106560) e a Barra em
// pé com os itens de cima para baixo e a data sob a hora (mod: 106572 e 110004).
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QQuickItem>
#include <functional>
#include <QQuickView>
#include <QTemporaryDir>

struct Cena {
    QTemporaryDir pasta;
    SettingsStore opcoes{pasta.filePath(QStringLiteral("ilharc")), padroesDoMod()};
    IslandModel modelo;
    QQuickView ilha;

    // `antes` mexe nas opções antes de a superfície existir: o relógio guarda o lugar da disposição
    // anterior (mod: m_clockAfter), e o equilíbrio só vale na primeira.
    explicit Cena(const std::function<void(Cena &)> &antes = {})
    {
        bindOptions(opcoes, modelo);
        modelo.sound()->setState(SoundState{true, 0.5});
        opcao("islandMediaAlways", 1);
        opcao("islandBar", 1);
        modelo.setLocale(QLocale(QLocale::Portuguese, QLocale::Brazil));
        modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 1)));
        if (antes)
            antes(*this);
        loadIslandSurface(ilha, &modelo, QSize(800, 300));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(400, 200));
    }
    void opcao(const char *chave, const QVariant &valor) { opcoes.setValue(QLatin1String(chave), valor); }
    // A ordem como o mod a grava: com todos os grupos, estes primeiro.
    void ordem(const QString &inicio)
    {
        QString texto = inicio;
        for (QChar c : PillOrder::encode(PillOrder::decode(QString())))
            if (!inicio.contains(c))
                texto += c;
        opcao("islandOrder", texto);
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
    QQuickItem *item(const QString &nome) const { return procura(ilha.rootObject(), nome); }
    // Onde o item aparece na superfície (girado em pé, o retângulo que o envolve).
    QRectF area(const QString &nome)
    {
        QCoreApplication::processEvents();
        QQuickItem *i = item(nome);
        return i ? i->mapRectToScene(QRectF(0, 0, i->width(), i->height())) : QRectF();
    }
    // O fim do que está tocando, com os seus botões.
    qreal fimDaMidia() { return std::max(area(QStringLiteral("midia")).right(), area(QStringLiteral("botoesDeMidia")).right()); }
};

class TesteBarraImagem : public QObject {
    Q_OBJECT

private slots:
    // Mod (106522-106538): com o relógio no meio e o alinhamento automático, o relógio fica no
    // meio da tela e os outros itens em volta dele.
    void comORelogioNoMeioEleFicaNoMeioDaTela()
    {
        Cena cena;
        cena.opcao("islandClockCenter", 1);
        QVERIFY2(qAbs(cena.area(QStringLiteral("hora")).center().x() - 400) <= 1,
                 qPrintable(QString::number(cena.area(QStringLiteral("hora")).center().x())));
        QVERIFY(cena.area(QStringLiteral("volume")).right() < cena.area(QStringLiteral("hora")).left());
        QVERIFY(cena.area(QStringLiteral("hora")).left() - cena.area(QStringLiteral("volume")).right() < 20);
        // Com um alinhamento escolhido, os itens vão juntos para ele.
        cena.opcao("islandBarAlign", 1);
        QCOMPARE(qRound(cena.area(QStringLiteral("volume")).left()), 12);
        QVERIFY(cena.area(QStringLiteral("hora")).center().x() < 300);
    }

    // Mod (106540-106560): nos cantos, os itens antes do relógio encostam na ponta da
    // esquerda, os depois dele na da direita, e o relógio fica no meio da tela, com qualquer
    // alinhamento.
    void nosCantosOsItensVaoParaAsPontasEORelogioFicaNoMeio()
    {
        Cena cena;
        cena.opcao("islandClockCenter", 1);
        cena.opcao("islandBarAlign", 1);
        cena.opcao("islandBarCorners", 1);
        QCOMPARE(qRound(cena.area(QStringLiteral("volume")).left()), 12);
        QVERIFY2(qAbs(cena.area(QStringLiteral("hora")).center().x() - 400) <= 1,
                 qPrintable(QString::number(cena.area(QStringLiteral("hora")).center().x())));
        QVERIFY2(qAbs(cena.fimDaMidia() - (800 - 12)) <= 1, qPrintable(QString::number(cena.fimDaMidia())));
        // Sem o relógio no meio, a opção não muda nada.
        cena.opcao("islandClockCenter", 0);
        QCOMPARE(qRound(cena.area(QStringLiteral("volume")).left()), 12);
        QVERIFY(cena.area(QStringLiteral("hora")).center().x() < 300);
    }

    // Mod (106263): "do seu lado" deixa o relógio onde a ordem o põe, em vez de onde os dois
    // lados ficam mais parecidos; os itens também vão para os cantos.
    void doSeuLadoORelogioFicaOndeAOrdemOPoe()
    {
        Cena cena([](Cena &c) {
            c.ordem(QStringLiteral("375"));
            c.opcao("islandClockCenter", 1);
            c.opcao("islandBarCorners", 1);
        });
        // Equilibrado: o volume antes do relógio e o que está tocando depois.
        QVERIFY(cena.area(QStringLiteral("midia")).left() > cena.area(QStringLiteral("hora")).right());
        cena.opcao("islandBarFixedSides", 1);
        QCOMPARE(qRound(cena.area(QStringLiteral("volume")).left()), 12);
        QVERIFY(cena.area(QStringLiteral("midia")).right() < cena.area(QStringLiteral("hora")).left());
        QVERIFY(qAbs(cena.area(QStringLiteral("hora")).center().x() - 400) <= 1);
    }

    // Mod (106572): em pé, os itens ligados vão de cima para baixo, na ordem, no meio da
    // largura da barra, de pé (não deitados).
    void aBarraEmPeMostraOsItensDeCimaParaBaixo()
    {
        Cena cena;
        cena.opcao("islandBarSide", 1);
        QTRY_COMPARE(cena.ilha.height(), 300);
        const QRectF volume = cena.area(QStringLiteral("volume"));
        const QRectF hora = cena.area(QStringLiteral("hora"));
        const QRectF midia = cena.area(QStringLiteral("midia"));
        QVERIFY(!volume.isEmpty() && !midia.isEmpty());
        QVERIFY(volume.bottom() <= hora.top() + 1);
        QVERIFY(hora.bottom() <= midia.top() + 1);
        for (const QRectF &r : {volume, hora, midia})
            QVERIFY2(qAbs(r.center().x() - 23) <= 1, qPrintable(QString::number(r.center().x())));
        // Automático: no fim, embaixo, a 12 da ponta.
        const qreal fim = std::max(midia.bottom(), cena.area(QStringLiteral("botoesDeMidia")).bottom());
        QVERIFY2(qAbs(fim - (300 - 12)) <= 1, qPrintable(QString::number(fim)));
        // De pé: o volume é tão largo quanto alto, como deitado.
        QCOMPARE(qRound(volume.width()), cena.modelo.look()->iconSlot());
    }

    // Mod (103736 e 110004): em pé, a hora sem segundos e, sob ela, o dia e o mês em letra
    // menor e mais apagada.
    void naBarraEmPeADataFicaSobAHora()
    {
        Cena cena;
        QVERIFY(!cena.item(QStringLiteral("dataSobAHora")));
        cena.opcao("islandBarSide", 2);
        QTRY_COMPARE(cena.ilha.height(), 300);
        QQuickItem *data = cena.item(QStringLiteral("dataSobAHora"));
        QVERIFY(data);
        QCOMPARE(data->property("text").toString(), QStringLiteral("3 out"));
        QQuickItem *hora = cena.item(QStringLiteral("textoDaHora"));
        QVERIFY(!cena.item(QStringLiteral("hora"))->property("color").value<QColor>().alpha());
        QVERIFY(hora);
        QCOMPARE(hora->property("text").toString(), QStringLiteral("20:01"));
        const QRectF emCima = hora->mapRectToScene(QRectF(0, 0, hora->width(), hora->height()));
        const QRectF embaixo = data->mapRectToScene(QRectF(0, 0, data->width(), data->height()));
        QVERIFY(emCima.center().y() < embaixo.center().y());
        QVERIFY(qAbs(emCima.center().x() - embaixo.center().x()) <= 1);
        QVERIFY(data->property("opacity").toReal() < 1 || data->property("color").value<QColor>().alphaF() < 1);
    }

    // Mod (117031): em pé, a dica sai ao lado da barra, na altura do item sob o mouse; a
    // superfície cresce para ela caber.
    void naBarraEmPeADicaSaiAoLadoDoItem()
    {
        for (int lado : {1, 2}) {
            Cena cena;
            cena.opcao("islandBarSide", lado);
            QTRY_COMPARE(cena.ilha.height(), 300);
            // A largura para a dica já está reservada: o mouse em cima não muda a superfície.
            QTRY_VERIFY(cena.ilha.width() > 46);
            // A janela recebe o tamanho da superfície um passo depois: espera chegar, sem relógio.
            QTRY_COMPARE(cena.ilha.width(), qRound(cena.ilha.rootObject()->width()));
            const int largura = cena.ilha.width();
            const QRectF volume = cena.area(QStringLiteral("volume"));
            QTest::mouseMove(&cena.ilha, volume.center().toPoint());
            QTRY_VERIFY(cena.item(QStringLiteral("dica")));
            QCOMPARE(cena.ilha.width(), largura);
            const QRectF dica = cena.area(QStringLiteral("dica"));
            if (lado == 1)
                QCOMPARE(qRound(dica.left()), 46 + 6);
            else
                QCOMPARE(qRound(dica.right()), largura - 46 - 6);
            QVERIFY2(qAbs(dica.center().y() - volume.center().y()) <= 1, qPrintable(QString::number(dica.center().y())));
        }
    }

    // Mod, HiddenClockRect (103468): escondida pelo atalho, a Barra em pé fica com a pílula
    // pequena da hora, larga como ela e no meio da lateral, com 3/4 da largura ao menos.
    void aBarraEmPeEscondidaFicaComAPilulaPequenaNoMeioDaLateral()
    {
        Cena cena;
        cena.opcao("islandBarSide", 1);
        cena.opcao("islandHideClock", 1);
        QTRY_COMPARE(cena.ilha.height(), 300);
        cena.modelo.toggleMinimized();
        QMetaObject::invokeMethod(cena.ilha.rootObject(), "avancar", Q_ARG(QVariant, 5.0));
        const QRectF pilula = cena.area(QStringLiteral("pilula"));
        QCOMPARE(pilula.left(), 0.0);
        QCOMPARE(pilula.width(), 46.0);
        QVERIFY2(pilula.height() >= 46 * 0.75 && pilula.height() < 60, qPrintable(QString::number(pilula.height())));
        QVERIFY(qAbs(pilula.center().y() - 150) <= 1);
        const QRectF hora = cena.area(QStringLiteral("horaEscondida"));
        QVERIFY(pilula.contains(hora.center()));
        QVERIFY(qAbs(hora.center().y() - 150) <= 1);
    }
};

ILHA_TEST_MAIN(TesteBarraImagem)
#include "teste_barra_imagem.moc"
