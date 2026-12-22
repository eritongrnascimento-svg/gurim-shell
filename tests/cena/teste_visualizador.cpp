// O visualizador de áudio (issue 66; mod: CheckAudioPlaying 113621, StepVisualizer 113758,
// ReadVisualizerSound 113782, NoteVizApp 56278), no modelo com uma fonte de níveis falsa: o
// item que vem com o som, as barras que seguem o nível e param sem som, a sensibilidade, as
// barras suaves, os apps que trazem o visualizador e a opção esmaecida sem o monitor.
#include "aplicativo/options_binding.h"
#include "aplicativo/sound_binding.h"
#include "aplicativo/visualizer_binding.h"
#include "apoio/fake_audio_levels.h"
#include "apoio/fake_sound_source.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "catalogo/options_catalog.h"
#include "modelo/island_model.h"

#include <QTemporaryDir>

#include <memory>

#include <algorithm>

class TesteVisualizador : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        FakeSoundSource som;
        FakeAudioLevels niveis;
        VisualizerModel *viz = modelo.visualizer();
        explicit Ilha(const QString &arquivo) : opcoes(arquivo, padroesDoMod())
        {
            bindOptions(opcoes, modelo);
            bindSoundSource(som, modelo);
            bindVisualizer(opcoes, niveis, modelo, true);
            opcoes.setValue(QStringLiteral("islandNetwork"), 0);
            opcoes.setValue(QStringLiteral("islandVolume"), 0);
            opcoes.setValue(QStringLiteral("islandMedia"), 0);
        }
        // O som por `segundos`, em quadros de 1/60 s: a saída e os aplicativos.
        void passa(double segundos, double saida, const QHash<quint32, double> &apps = {})
        {
            for (int i = 0; i < qRound(segundos * 60); ++i) {
                niveis.toca(saida, apps);
                modelo.advanceTime(1.0 / 60);
                viz->step(1.0 / 60);
            }
        }
        bool noItem() const { return modelo.items().contains(QStringLiteral("visualizer")); }
        double meio() const { return viz->levels().at(3); }
        void tocandoNoReprodutor()
        {
            MediaPlayer p;
            p.id = QStringLiteral("org.mpris.MediaPlayer2.tocador");
            p.identity = QStringLiteral("Tocador");
            p.status = MediaPlayer::Playing;
            p.title = QStringLiteral("Música");
            modelo.media()->setState({{p}});
        }
    };
    QString arquivoNovo()
    {
        static int n = 0;
        return m_pasta.filePath(QStringLiteral("ilharc%1").arg(++n));
    }

private slots:
    // Mod 101432 e 113642: com a opção, o item vem com som na saída e sai 3 s depois do silêncio.
    void oItemVemComOSomESaiSemEle()
    {
        Ilha ilha(arquivoNovo());
        QVERIFY(!ilha.niveis.listening);
        ilha.passa(1.5, 0.4);
        QVERIFY(!ilha.noItem());
        ilha.opcoes.setValue(QStringLiteral("islandVisualizer"), 1);
        QVERIFY(ilha.niveis.listening);
        ilha.passa(1.1, 0.4);
        QVERIFY(ilha.noItem());
        ilha.passa(2, 0);
        QVERIFY(ilha.noItem());
        ilha.passa(1.5, 0);
        QVERIFY(!ilha.noItem());
    }

    // Mod 101435 e 113817: com o reprodutor tocando, o item vem já; sem som, as barras ficam
    // paradas embaixo.
    void tocandoSemSomAsBarrasFicamParadas()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcoes.setValue(QStringLiteral("islandVisualizer"), 1);
        ilha.tocandoNoReprodutor();
        QVERIFY(ilha.noItem());
        ilha.passa(1, 0);
        QVERIFY(ilha.viz->running());
        for (double nivel : ilha.viz->levels())
            QCOMPARE(nivel, 0.0);
    }

    // Mod 113835-113853: as barras seguem o nível, a do meio a mais alta e as das pontas mais
    // baixas (kVizShape); sem som, voltam paradas.
    void asBarrasSeguemONivel()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcoes.setValue(QStringLiteral("islandVisualizer"), 1);
        ilha.passa(1.5, 0.5);
        const QList<double> niveis = ilha.viz->levels();
        QCOMPARE(niveis.size(), 7);
        QVERIFY2(ilha.meio() > 0.6, qPrintable(QString::number(ilha.meio())));
        QVERIFY(niveis.first() < ilha.meio() && niveis.last() < ilha.meio());
        QVERIFY(niveis.first() > 0.2);
        ilha.passa(1.5, 0);
        for (double nivel : ilha.viz->levels())
            QVERIFY(nivel < 0.01);
    }

    // Mod 113817: a sensibilidade multiplica o nível (o som constante vale a sensibilidade).
    void aSensibilidadeMudaAAltura()
    {
        auto media = [this](int sensibilidade) {
            Ilha ilha(arquivoNovo());
            ilha.opcoes.setValue(QStringLiteral("islandVisualizer"), 1);
            ilha.opcoes.setValue(QStringLiteral("islandVizSensitivity"), sensibilidade);
            ilha.passa(1, 0.5);
            double soma = 0;
            for (int i = 0; i < 60; ++i) {
                ilha.passa(1.0 / 60, 0.5);
                soma += ilha.meio();
            }
            return soma / 60;
        };
        const double metade = media(50);
        const double usual = media(100);
        QVERIFY2(metade < usual * 0.7 && metade > usual * 0.3,
                 qPrintable(QStringLiteral("%1 %2").arg(metade).arg(usual)));
    }

    // Mod 113821-113833: com a batida, um som que pula sobre o que vinha empurra a barra do
    // meio para cima; suaves, ela sobe mais devagar e sem esse pulo.
    void barrasSuavesNaoPulamComABatida()
    {
        auto maior = [this](bool suaves) {
            Ilha ilha(arquivoNovo());
            ilha.opcoes.setValue(QStringLiteral("islandVisualizer"), 1);
            ilha.opcoes.setValue(QStringLiteral("islandVisualizerSmooth"), suaves ? 1 : 0);
            ilha.passa(0.5, 1);
            ilha.passa(1.5, 0.1); // o mais alto dos últimos segundos ainda é o 1
            double alto = 0;
            for (int i = 0; i < 12; ++i) {
                ilha.passa(1.0 / 60, 0.5);
                alto = std::max(alto, ilha.meio());
            }
            return alto;
        };
        const double suaves = maior(true);
        const double batida = maior(false);
        QVERIFY2(suaves < batida - 0.1, qPrintable(QStringLiteral("%1 %2").arg(suaves).arg(batida)));
    }

    // Mod 56278 e 114055: um app ouvido entra na lista, não escolhido; com um escolhido, só ele
    // traz o item (101433).
    void osAppsQueTrazemOVisualizador()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcoes.setValue(QStringLiteral("islandVisualizer"), 1);
        ilha.som.addStream(3, QStringLiteral("Spotify"), 1);
        SoundState estado = ilha.som.state();
        estado.streams.last().binary = QStringLiteral("spotify");
        ilha.som.set(estado);
        ilha.som.addStream(4, QStringLiteral("Firefox"), 1);
        ilha.passa(5.5, 0.4, {{3, 0.4}});
        QCOMPARE(ilha.opcoes.value(QStringLiteral("vizApps")).toString(), QStringLiteral("1|spotify\n"));
        QVERIFY(ilha.noItem());
        ilha.opcoes.setValue(QStringLiteral("vizApps"), QStringLiteral("0|spotify\n"));
        ilha.passa(6, 0.4, {{4, 0.4}});
        QVERIFY(!ilha.noItem());
        QCOMPARE(ilha.opcoes.value(QStringLiteral("vizApps")).toString(), QStringLiteral("0|spotify\n1|Firefox\n"));
        ilha.passa(1.1, 0.4, {{3, 0.4}});
        QVERIFY(ilha.noItem());
    }

    // Mod 118446: o clique no visualizador abre o painel do que está tocando.
    void oCliqueAbreOPainelDaMidia()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcoes.setValue(QStringLiteral("islandVisualizer"), 1);
        ilha.tocandoNoReprodutor();
        ilha.modelo.clickItem(QStringLiteral("visualizer"), 0);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("media"));
    }

    // Mod 113716-113741: minimizada, as barras param e voltam ao começo.
    void minimizadaAsBarrasParam()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcoes.setValue(QStringLiteral("islandVisualizer"), 1);
        ilha.passa(1.5, 0.5);
        QVERIFY(ilha.viz->running());
        ilha.modelo.toggleMinimized();
        ilha.passa(0.2, 0.5);
        QVERIFY(!ilha.viz->running());
        QCOMPARE(ilha.meio(), 0.0);
    }

    // Mod 113637: cada ilha tem o seu medidor. Uma tela com perfil próprio que liga o visualizador
    // sozinha faz a fonte ouvir; ao desligar a última ilha que quer, ela para.
    void aFonteOuveEnquantoQualquerIlhaQuer()
    {
        SettingsStore principal(arquivoNovo(), padroesDoMod());
        SettingsStore dela(arquivoNovo(), padroesDoMod());
        IslandModel ilhaPrincipal;
        auto outra = std::make_unique<IslandModel>();
        FakeAudioLevels niveis;
        bindOptions(principal, ilhaPrincipal);
        bindOptions(dela, *outra);
        bindVisualizer(principal, niveis, ilhaPrincipal, true);
        bindVisualizer(dela, niveis, *outra, false);
        principal.setValue(QStringLiteral("islandVisualizer"), 0);
        dela.setValue(QStringLiteral("islandVisualizer"), 0);
        QVERIFY(!niveis.listening);
        dela.setValue(QStringLiteral("islandVisualizer"), 1);
        QVERIFY(niveis.listening);
        principal.setValue(QStringLiteral("islandVisualizer"), 1);
        dela.setValue(QStringLiteral("islandVisualizer"), 0);
        QVERIFY(niveis.listening); // a principal ainda quer
        principal.setValue(QStringLiteral("islandVisualizer"), 0);
        QVERIFY(!niveis.listening);
        // Uma ilha que sai (a tela foi embora) deixa de contar.
        dela.setValue(QStringLiteral("islandVisualizer"), 1);
        QVERIFY(niveis.listening);
        outra.reset();
        QVERIFY(!niveis.listening);
    }

    // Decisão 0002: sem ouvir a saída, as opções do visualizador esmaecem com o motivo.
    void semOMonitorAsOpcoesEsmaecem()
    {
        Ilha ilha(arquivoNovo());
        OptionsCatalog catalogo(&ilha.opcoes);
        bindVisualizerOptions(ilha.niveis, catalogo);
        for (const char *id : {"pref:Visualizer", "slider:18", "slider:20", "slider:21", "slider:22", "lyricsApps:1",
                               "choice:VisualizerColor", "pref:VisualizerSmooth"})
            QVERIFY2(catalogo.state(QLatin1String(id)).value(QStringLiteral("available")).toBool(), id);
        ilha.niveis.setAvailable(false);
        const QVariantMap estado = catalogo.state(QStringLiteral("pref:Visualizer"));
        QVERIFY(estado.value(QStringLiteral("dimmed")).toBool());
        QCOMPARE(estado.value(QStringLiteral("reason")).toString(), QStringLiteral("O servidor de som não deixa ouvir a saída"));
        QVERIFY(catalogo.state(QStringLiteral("slider:18")).value(QStringLiteral("dimmed")).toBool());
    }

    // Mod 90141-90147: "Personalizar…" abre o seletor antes de valer; escolhida, a cor própria vale.
    void aCorPropriaSoValeEscolhida()
    {
        Ilha ilha(arquivoNovo());
        OptionsCatalog catalogo(&ilha.opcoes);
        QList<int> pedidos;
        connect(&catalogo, &OptionsCatalog::actionRequested, this,
                [&pedidos](const QString &id, int valor) { if (id == QLatin1String("choice:VisualizerColor")) pedidos << valor; });
        catalogo.setValue(QStringLiteral("choice:VisualizerColor"), 3);
        QCOMPARE(pedidos, QList<int>{3});
        QCOMPARE(ilha.opcoes.value(QStringLiteral("islandVisualizerColor")).toInt(), 0);
        catalogo.setVisualizerColor(QStringLiteral("#ff8000"));
        QCOMPARE(ilha.opcoes.value(QStringLiteral("islandVisualizerColor")).toInt(), 3);
        QCOMPARE(ilha.viz->color(), 3);
        QCOMPARE(ilha.viz->ownColor(), QColor(0xFF8000));
        catalogo.setValue(QStringLiteral("choice:VisualizerColor"), 2);
        QCOMPARE(ilha.viz->color(), 2);
    }
};

ILHA_TEST_MAIN(TesteVisualizador)
#include "teste_visualizador.moc"
