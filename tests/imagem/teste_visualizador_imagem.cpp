// O visualizador de áudio desenhado fora da tela, com uma fonte de níveis falsa (issue 66; mod:
// PillGroup::Visualizer 105902, as barras em 109273, VizLook 27924 e VisualizerChoiceRgb 35553):
// as sete barras na pílula, a do meio mais alta, paradas sem som; a largura e o espaço que
// mudam o lugar do item; a cor própria, o arco-íris e a cor da capa.
#include "aplicativo/options_binding.h"
#include "aplicativo/visualizer_binding.h"
#include "apoio/fake_audio_levels.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QImage>
#include <QQuickItem>
#include <QQuickView>
#include <QTemporaryDir>
#include <QUrl>

struct Cena {
    QTemporaryDir pasta;
    SettingsStore opcoes{pasta.filePath(QStringLiteral("ilharc")), padroesDoMod()};
    IslandModel modelo;
    FakeAudioLevels niveis;
    QQuickView ilha;

    Cena()
    {
        bindOptions(opcoes, modelo);
        bindVisualizer(opcoes, niveis, modelo, true);
        opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        opcoes.setValue(QStringLiteral("islandVolume"), 0);
        opcoes.setValue(QStringLiteral("islandMedia"), 0);
        opcoes.setValue(QStringLiteral("islandVisualizer"), 1);
        modelo.setNow(QDateTime(QDate(2026, 10, 6), QTime(14, 50)));
        loadIslandSurface(ilha, &modelo, QSize(800, 600));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
    }
    void passa(double segundos, double saida)
    {
        for (int i = 0; i < qRound(segundos * 60); ++i) {
            niveis.toca(saida);
            modelo.advanceTime(1.0 / 60);
            modelo.visualizer()->step(1.0 / 60);
        }
        QCoreApplication::processEvents();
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
    // Uma das barras na pílula (as da linha com a música têm os mesmos nomes).
    QQuickItem *barra(int i) const { return procura(item("visualizador"), QStringLiteral("barra%1").arg(i)); }
    QColor corDa(int i) const { return barra(i)->property("color").value<QColor>(); }
};

class TesteVisualizadorImagem : public QObject {
    Q_OBJECT
private slots:
    // Mod 105902 e 109273: com som, o item vem com as barras de 3 (2,5 arredondado) e 2 entre
    // elas, 33 ao todo mais 4; a do meio mais alta, até 15; sem som, todas baixam a 3.
    void asBarrasSeguemOSomNaPilula()
    {
        Cena cena;
        QVERIFY(!cena.item("visualizador")->isVisible());
        cena.passa(1.5, 0.5);
        QQuickItem *visualizador = cena.item("visualizador");
        QVERIFY(visualizador->isVisible());
        QCOMPARE(visualizador->width(), 37.0);
        const qreal meio = cena.barra(3)->height();
        QVERIFY2(meio > 10 && meio <= 15, qPrintable(QString::number(meio)));
        QVERIFY(cena.barra(0)->height() < meio);
        QCOMPARE(cena.barra(0)->width(), 3.0);
        // Desenhada: a tinta da barra do meio, clara, sobre o fundo escuro da pílula.
        const QImage imagem = cena.ilha.grabWindow();
        QQuickItem *barra = cena.barra(3);
        const QColor tinta = imagem.pixelColor(barra->mapToScene(QPointF(1.5, barra->height() / 2)).toPoint());
        QVERIFY2(tinta.lightness() > 180, qPrintable(tinta.name()));
        cena.passa(2, 0);
        for (int i = 0; i < 7; ++i)
            QVERIFY(cena.barra(i)->height() < 3.05);
    }

    // Mod 27924 e 105903: a largura e o espaço em 200% dão barras de 5 com 3 entre elas, e o
    // item mais largo; a altura em 200% para antes de sair da pílula.
    void aLarguraEOEspacoAlargamOItem()
    {
        Cena cena;
        cena.opcoes.setValue(QStringLiteral("islandVizWidth"), 200);
        cena.opcoes.setValue(QStringLiteral("islandVizSpacing"), 200);
        cena.opcoes.setValue(QStringLiteral("islandVizHeight"), 200);
        cena.passa(1.5, 0.5);
        QCOMPARE(cena.barra(0)->width(), 5.0);
        QCOMPARE(cena.barra(1)->x() - cena.barra(0)->x(), 8.0);
        QCOMPARE(cena.item("visualizador")->width(), 7 * 5.0 + 6 * 3 + 4);
        QVERIFY(cena.barra(3)->height() <= cena.item("visualizador")->height() - 6);
    }

    // Mod 35553 e 109289-109301: a cor própria vale para todas; o arco-íris dá a cada barra o
    // seu matiz.
    void aCorPropriaEOArcoIris()
    {
        Cena cena;
        cena.opcoes.setValue(QStringLiteral("islandVisualizerOwnColor"), 0xFF3B30);
        cena.opcoes.setValue(QStringLiteral("islandVisualizerColor"), 3);
        cena.passa(1, 0.5);
        QCOMPARE(cena.corDa(0).rgb(), QColor(0xFF3B30).rgb());
        QCOMPARE(cena.corDa(6).rgb(), QColor(0xFF3B30).rgb());
        cena.opcoes.setValue(QStringLiteral("islandVisualizerColor"), 2);
        cena.passa(0.1, 0.5);
        QVERIFY(qAbs(cena.corDa(0).hueF() - cena.corDa(3).hueF()) > 0.2);
        QCOMPARE(cena.corDa(0).saturationF(), 1.0);
    }

    // Mod 100704-100712: a cor da capa, a média dela o mais clara que dá: uma capa azul-escura
    // pinta as barras de azul.
    void aCorDaCapa()
    {
        Cena cena;
        QImage capa(16, 16, QImage::Format_RGB32);
        capa.fill(QColor(0, 0, 100));
        const QString arquivo = cena.pasta.filePath(QStringLiteral("capa.png"));
        QVERIFY(capa.save(arquivo));
        MediaPlayer p;
        p.id = QStringLiteral("org.mpris.MediaPlayer2.tocador");
        p.status = MediaPlayer::Playing;
        p.title = QStringLiteral("Música");
        p.artUrl = QUrl::fromLocalFile(arquivo).toString();
        cena.modelo.media()->setState({{p}});
        cena.opcoes.setValue(QStringLiteral("islandVisualizerColor"), 4);
        cena.passa(1, 0.5);
        QTRY_COMPARE(cena.corDa(3).rgb(), QColor(0, 0, 255).rgb());
    }
};

ILHA_TEST_MAIN(TesteVisualizadorImagem)
#include "teste_visualizador_imagem.moc"
