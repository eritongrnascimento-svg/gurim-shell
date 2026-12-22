// Os indicadores de privacidade na ilha (mod: PrivacyUse, 58792, o item, 105761 e 101394, a dica, 110916,
// OnPrivacy, 110663, os anéis da câmera, 109867, e o clique, 118403): um ícone por coisa em uso, só com a
// opção (desligada de saída, 120779) e enquanto algum app usa, com a dica dizendo quais apps, os anéis da câmera
// por 4,8 s e o clique que abre a página das Configurações. Contra fontes falsas: nenhum teste abre o
// microfone, a câmera nem a localização, nem lê o PipeWire, o PulseAudio ou o GeoClue da sessão.
#include "aplicativo/options_binding.h"
#include "aplicativo/privacy_binding.h"
#include "apoio/fake_system_sources.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "catalogo/options_catalog.h"
#include "modelo/island_model.h"

#include <QSignalSpy>
#include <QTemporaryDir>

namespace {
// Uma das três partes de mentira: os apps e o motivo de não observar, na mão do teste.
class FontePrivacidade : public PrivacySource {
    Q_OBJECT
public:
    int comecou = 0;
    int parou = 0;
    void usa(const QStringList &apps) { publish(apps, unavailable()); }
    void indisponivel(const QString &motivo) { publish(apps(), motivo, limit()); }
    void vePouco(const QString &limite) { publish(apps(), unavailable(), limite); }

protected:
    void start() override { ++comecou; }
    void stop() override { ++parou; }
};
} // namespace

class TestePrivacidade : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        QStringList abertas; // o que o clique pediu para abrir ("" é a página geral)
        Ilha(const QString &arquivo, FontePrivacidade &microfone, FontePrivacidade &camera, FontePrivacidade &localizacao, int ligada = 1)
            : opcoes(arquivo, padroesDoMod())
        {
            opcoes.setValue(QStringLiteral("islandNetwork"), 0);
            opcoes.setValue(QStringLiteral("islandVolume"), 0);
            opcoes.setValue(QStringLiteral("islandPrivacy"), ligada);
            bindOptions(opcoes, modelo);
            bindPrivacy(microfone, camera, localizacao, opcoes, modelo, [this](const QString &tipo) { abertas << tipo; });
        }
        bool temItem() { return modelo.items().contains(QStringLiteral("privacy")); }
        PrivacyModel *privacidade() { return modelo.privacy(); }
    };
    QString arquivoNovo()
    {
        static int n = 0;
        return m_pasta.filePath(QStringLiteral("ilharc%1").arg(++n));
    }

private slots:
    // Mod 101394: o item só existe com a opção e enquanto algum app usa; some quando para.
    void oItemSoApareceEnquantoAlgumAppUsa()
    {
        FontePrivacidade microfone, camera, localizacao;
        Ilha ilha(arquivoNovo(), microfone, camera, localizacao);
        QVERIFY(!ilha.temItem());
        QVERIFY(!ilha.privacidade()->any());
        microfone.usa({QStringLiteral("Discord")});
        QVERIFY(ilha.temItem());
        QCOMPARE(ilha.privacidade()->kinds(), QStringList{QStringLiteral("microphone")});
        microfone.usa({});
        QVERIFY(!ilha.temItem());
        // Desligada, mesmo em uso o item não existe.
        Ilha desligada(arquivoNovo(), microfone, camera, localizacao, 0);
        localizacao.usa({QStringLiteral("mapas")});
        QVERIFY(ilha.temItem());
        QVERIFY(!desligada.temItem());
        desligada.opcoes.setValue(QStringLiteral("islandPrivacy"), 1);
        QVERIFY(desligada.temItem());
        desligada.opcoes.setValue(QStringLiteral("islandPrivacy"), 0);
        QVERIFY(!desligada.temItem());
    }

    // Mod 105761-105771: um ícone para cada um em uso, na ordem microfone, câmera e localização.
    void umIconeParaCadaUmEmUsoNaOrdemDoMod()
    {
        FontePrivacidade microfone, camera, localizacao;
        Ilha ilha(arquivoNovo(), microfone, camera, localizacao);
        localizacao.usa({QStringLiteral("mapas")});
        camera.usa({QStringLiteral("Zoom")});
        QCOMPARE(ilha.privacidade()->kinds(), (QStringList{QStringLiteral("camera"), QStringLiteral("location")}));
        microfone.usa({QStringLiteral("Discord")});
        QCOMPARE(ilha.privacidade()->kinds(), (QStringList{QStringLiteral("microphone"), QStringLiteral("camera"), QStringLiteral("location")}));
        camera.usa({});
        QCOMPARE(ilha.privacidade()->kinds(), (QStringList{QStringLiteral("microphone"), QStringLiteral("location")}));
    }

    // Mod 110916-110928: a dica junta as coisas em uso com "  ·  ", e cada uma tem os apps dela, "Discord, Chrome".
    void aDicaDizQuaisApps()
    {
        FontePrivacidade microfone, camera, localizacao;
        Ilha ilha(arquivoNovo(), microfone, camera, localizacao);
        microfone.usa({QStringLiteral("Discord"), QStringLiteral("Chrome")});
        QCOMPARE(ilha.privacidade()->text(), QStringLiteral("Microfone: Discord, Chrome"));
        camera.usa({QStringLiteral("Zoom")});
        localizacao.usa({QStringLiteral("mapas")});
        QCOMPARE(ilha.privacidade()->text(), QStringLiteral("Microfone: Discord, Chrome  ·  Câmera: Zoom  ·  Localização: mapas"));
        QCOMPARE(ilha.privacidade()->appsOf(QStringLiteral("camera")), QStringLiteral("Zoom"));
        microfone.usa({});
        QCOMPARE(ilha.privacidade()->text(), QStringLiteral("Câmera: Zoom  ·  Localização: mapas"));
    }

    // Mod 110638: as fontes só olham enquanto a opção está ligada em alguma ilha; todas as ilhas recebem o que está em uso.
    void asFontesSoOlhamComAOpcaoLigada()
    {
        FontePrivacidade microfone, camera, localizacao;
        Ilha desligada(arquivoNovo(), microfone, camera, localizacao, 0);
        QVERIFY(!microfone.watching() && !camera.watching() && !localizacao.watching());
        Ilha outra(arquivoNovo(), microfone, camera, localizacao);
        QVERIFY(microfone.watching() && camera.watching() && localizacao.watching());
        QCOMPARE(microfone.comecou, 1);
        // A segunda ilha liga: a fonte segue a mesma, sem recomeçar.
        desligada.opcoes.setValue(QStringLiteral("islandPrivacy"), 1);
        QCOMPARE(microfone.comecou, 1);
        camera.usa({QStringLiteral("Zoom")});
        QVERIFY(desligada.temItem());
        QVERIFY(outra.temItem());
        // Desligada nas duas, as fontes saem (mod 110649).
        outra.opcoes.setValue(QStringLiteral("islandPrivacy"), 0);
        QVERIFY(camera.watching());
        desligada.opcoes.setValue(QStringLiteral("islandPrivacy"), 0);
        QVERIFY(!camera.watching());
        QCOMPARE(camera.parou, 1);
        QVERIFY(!desligada.privacidade()->any());
    }

    // Mod 110671-110675 e 109867-109887: quando a câmera começa, os anéis saem por 4,8 s; ao acabar ou sem câmera, param.
    void osAneisDaCameraDuramQuatroVirgulaOitoSegundos()
    {
        FontePrivacidade microfone, camera, localizacao;
        Ilha ilha(arquivoNovo(), microfone, camera, localizacao);
        PrivacyModel *p = ilha.privacidade();
        QCOMPARE(p->cameraAge(), -1.0);
        microfone.usa({QStringLiteral("Discord")});
        QCOMPARE(p->cameraAge(), -1.0);
        camera.usa({QStringLiteral("Zoom")});
        QCOMPARE(p->cameraAge(), 0.0);
        ilha.modelo.advanceTime(1.0);
        QCOMPARE(p->cameraAge(), 1.0);
        // Outro app na câmera não reinicia os anéis (mod: só a câmera que estava vazia).
        camera.usa({QStringLiteral("Zoom"), QStringLiteral("OBS")});
        QCOMPARE(p->cameraAge(), 1.0);
        ilha.modelo.advanceTime(3.7);
        QCOMPARE(p->cameraAge(), 4.7);
        ilha.modelo.advanceTime(0.2);
        QCOMPARE(p->cameraAge(), -1.0);
        // Parou e começou de novo: anéis de novo; parou, acabam.
        camera.usa({});
        camera.usa({QStringLiteral("Zoom")});
        QCOMPARE(p->cameraAge(), 0.0);
        camera.usa({});
        QCOMPARE(p->cameraAge(), -1.0);
    }

    // Mod 118403-118415: o clique num ícone abre a página dele; a Central (73788 e 89817) fecha e abre a geral.
    void oCliqueAbreAPaginaEACentralAAbreGeral()
    {
        FontePrivacidade microfone, camera, localizacao;
        Ilha ilha(arquivoNovo(), microfone, camera, localizacao);
        microfone.usa({QStringLiteral("Discord")});
        ilha.privacidade()->open(QStringLiteral("microphone"));
        QCOMPARE(ilha.abertas, QStringList{QStringLiteral("microphone")});
        // Um clique no item da pílula não abre painel nenhum.
        ilha.modelo.clickItem(QStringLiteral("privacy"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        // O botão "Privacidade" da Central (mod 40522), com ou sem nada em uso e com o item fora da pílula.
        microfone.usa({});
        ilha.modelo.openFromControlCenter(QStringLiteral("privacy"));
        QCOMPARE(ilha.abertas, (QStringList{QStringLiteral("microphone"), QString()}));
        ilha.opcoes.setValue(QStringLiteral("controls"), QStringLiteral("privacy"));
        ilha.modelo.controlCenter()->launch(QStringLiteral("privacy"));
        QCOMPARE(ilha.abertas.size(), 3);
    }

    // Decisão 0002: com nenhuma parte observável, a opção esmaece com o motivo de cada uma; com alguma, segue.
    void aOpcaoEsmaeceSoSemNenhumaParteObservavel()
    {
        FontePrivacidade microfone, camera, localizacao;
        Ilha ilha(arquivoNovo(), microfone, camera, localizacao);
        OptionsCatalog catalogo(&ilha.opcoes);
        bindPrivacyOptions(microfone, camera, localizacao, catalogo);
        const QString id = QStringLiteral("pref:Privacy");
        QVERIFY(!catalogo.state(id).value(QStringLiteral("dimmed")).toBool());
        microfone.indisponivel(QStringLiteral("sem som"));
        camera.indisponivel(QStringLiteral("sem proc"));
        QVERIFY(!catalogo.state(id).value(QStringLiteral("dimmed")).toBool());
        localizacao.indisponivel(QStringLiteral("sem GeoClue"));
        const QVariantMap estado = catalogo.state(id);
        QVERIFY(estado.value(QStringLiteral("dimmed")).toBool());
        const QString motivo = estado.value(QStringLiteral("reason")).toString();
        QVERIFY2(motivo.contains(QStringLiteral("Microfone: sem som")) && motivo.contains(QStringLiteral("Câmera: sem proc"))
                     && motivo.contains(QStringLiteral("Localização: sem GeoClue")),
                 qPrintable(motivo));
        // Uma parte volta: a opção volta.
        camera.indisponivel(QString());
        QVERIFY(!catalogo.state(id).value(QStringLiteral("dimmed")).toBool());
    }

    // Issue 105: com alguma parte observável a opção segue ligável, e o motivo de cada parte que falta fica escrito
    // sob o nome dela (a que não dá para observar e a que se vê só em parte), como o catálogo mostra o das outras.
    void oMotivoDaParteQueFaltaFicaVisivelSemEsmaecer()
    {
        FontePrivacidade microfone, camera, localizacao;
        Ilha ilha(arquivoNovo(), microfone, camera, localizacao);
        OptionsCatalog catalogo(&ilha.opcoes);
        bindPrivacyOptions(microfone, camera, localizacao, catalogo);
        const QString id = QStringLiteral("pref:Privacy");
        QVERIFY(catalogo.state(id).value(QStringLiteral("note")).toString().isEmpty());
        localizacao.indisponivel(QStringLiteral("sem GeoClue"));
        QVariantMap estado = catalogo.state(id);
        QVERIFY(!estado.value(QStringLiteral("dimmed")).toBool());
        QVERIFY2(estado.value(QStringLiteral("note")).toString().contains(QStringLiteral("Localização: sem GeoClue")),
                 qPrintable(estado.value(QStringLiteral("note")).toString()));
        // A câmera só vê em parte: o aviso dela se soma ao da localização.
        camera.vePouco(QStringLiteral("sem o nome do app"));
        const QString aviso = catalogo.state(id).value(QStringLiteral("note")).toString();
        QVERIFY2(aviso.contains(QStringLiteral("Localização: sem GeoClue")) && aviso.contains(QStringLiteral("Câmera: sem o nome do app")),
                 qPrintable(aviso));
        QVERIFY(!catalogo.state(id).value(QStringLiteral("dimmed")).toBool());
        // Tudo volta ao normal: nenhum aviso.
        localizacao.indisponivel(QString());
        camera.vePouco(QString());
        QVERIFY(catalogo.state(id).value(QStringLiteral("note")).toString().isEmpty());
        // Sem nenhuma observável, esmaece com os motivos e o aviso sai (o motivo já está no lugar do texto).
        microfone.indisponivel(QStringLiteral("a"));
        camera.indisponivel(QStringLiteral("b"));
        localizacao.indisponivel(QStringLiteral("c"));
        QVERIFY(catalogo.state(id).value(QStringLiteral("dimmed")).toBool());
        QVERIFY(catalogo.state(id).value(QStringLiteral("note")).toString().isEmpty());
    }

    // Mod 118403-118415: cada ícone abre a página da coisa. No Plasma, o microfone no Som; a câmera e a localização nas
    // permissões dos apps Flatpak quando a instalação as tem, senão a janela geral; sempre pela porta ProcessLauncher.
    void oCliqueAbreAPaginaMaisPertoDoMod()
    {
        FakeProcessLauncher abrir;
        openPrivacySettings(abrir, QStringLiteral("microphone"), true);
        openPrivacySettings(abrir, QStringLiteral("camera"), true);
        openPrivacySettings(abrir, QStringLiteral("location"), true);
        openPrivacySettings(abrir, QStringLiteral("camera"), false);
        openPrivacySettings(abrir, QStringLiteral("location"), false);
        openPrivacySettings(abrir, QString(), false);
        QCOMPARE(abrir.commands,
                 (QStringList{QStringLiteral("systemsettings kcm_pulseaudio"), QStringLiteral("systemsettings kcm_flatpak"),
                              QStringLiteral("systemsettings kcm_flatpak"), QStringLiteral("systemsettings"), QStringLiteral("systemsettings"),
                              QStringLiteral("systemsettings")}));
    }
};

ILHA_TEST_MAIN(TestePrivacidade)
#include "teste_privacidade.moc"
