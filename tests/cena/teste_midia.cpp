// O que está tocando na cena: o item na pílula e suas partes, as fichas, os controles, a
// linha do tempo, a roda, o volume do aplicativo e o painel, contra a fonte de mídia
// simulada. Números do mod: a roda uma vez por dente e no máximo a cada 0,4 s
// (kMediaWheelSeconds, 28023), para baixo a próxima (120003); título de 150 (42981).
#include "aplicativo/media_binding.h"
#include "aplicativo/options_binding.h"
#include "aplicativo/sound_binding.h"
#include "apoio/fake_media_source.h"
#include "apoio/fake_sound_source.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "modelo/island_model.h"

#include <QSignalSpy>
#include <QTemporaryDir>

class TesteMidia : public QObject {
    Q_OBJECT

    static constexpr double kDente = 120;

    static MediaPlayer tocador(const QString &id, MediaPlayer::Status status = MediaPlayer::Playing)
    {
        return FakeMediaSource::player(id, status);
    }
    static QStringList ids(const QVariantList &players)
    {
        QStringList out;
        for (const QVariant &p : players)
            out << p.toMap().value(QStringLiteral("id")).toString();
        return out;
    }

private slots:
    // Ligar a fonte, receber mudanças e o tempo passar nunca controlam um reprodutor.
    void semGestoNenhumComandoEPedido()
    {
        FakeMediaSource midia;
        IslandModel modelo;
        bindMediaSource(midia, modelo);
        midia.set({tocador(QStringLiteral("um"))});
        midia.set({tocador(QStringLiteral("um"), MediaPlayer::Paused), tocador(QStringLiteral("dois"))});
        modelo.advanceTime(3);
        midia.set(MediaState());
        QCOMPARE(midia.writes, QStringList());
    }

    void oItemApareceComAlgoTocandoOuEmPausa()
    {
        FakeMediaSource midia;
        IslandModel modelo;
        bindMediaSource(midia, modelo);
        QVERIFY(!modelo.media()->itemShown());
        midia.set({tocador(QStringLiteral("um"), MediaPlayer::Paused)});
        QVERIFY(modelo.media()->itemShown());
        QVERIFY(!modelo.media()->playing());
        QCOMPARE(modelo.media()->title(), QStringLiteral("Garota de Ipanema"));
        QCOMPARE(modelo.media()->artist(), QStringLiteral("Tom Jobim"));
        QCOMPARE(modelo.media()->appName(), QStringLiteral("Tocador um"));
        midia.set({tocador(QStringLiteral("um"))});
        QVERIFY(modelo.media()->playing());
        // Parado não conta como tocando: o item sai depois de um instante.
        midia.set({tocador(QStringLiteral("um"), MediaPlayer::Stopped)});
        QCOMPARE(modelo.media()->title(), QString());
        modelo.advanceTime(1.5);
        QVERIFY(!modelo.media()->itemShown());
    }

    // Mod: kMediaLinger (28020). Parar e voltar logo, como ao trocar de música em alguns
    // reprodutores, não tira o item da pílula nem fecha o painel.
    void oItemFicaUmInstanteDepoisDeParar()
    {
        FakeMediaSource midia;
        IslandModel modelo;
        bindMediaSource(midia, modelo);
        midia.set({tocador(QStringLiteral("um"))});
        modelo.clickItem(QStringLiteral("media"), 30);
        midia.set({tocador(QStringLiteral("um"), MediaPlayer::Stopped)});
        modelo.advanceTime(1);
        QVERIFY(modelo.media()->itemShown());
        midia.set(MediaState());
        modelo.advanceTime(0.4);
        midia.set({tocador(QStringLiteral("um"))});
        modelo.advanceTime(1);
        QVERIFY(modelo.media()->itemShown());
        QCOMPARE(modelo.openPanel(), QStringLiteral("media"));
        // Parado de vez: sai, e o painel fecha.
        midia.set(MediaState());
        modelo.advanceTime(1.4);
        QVERIFY(modelo.media()->itemShown());
        modelo.advanceTime(0.1);
        QVERIFY(!modelo.media()->itemShown());
        QCOMPARE(modelo.openPanel(), QString());
    }

    // O padrão do mod: o item ligado e, na pílula, só a nota. Cada parte é uma opção.
    void asPartesDoItemSeguemAsOpcoes()
    {
        QTemporaryDir pasta;
        SettingsStore opcoes(pasta.filePath(QStringLiteral("ilharc")), padroesDoMod());
        FakeMediaSource midia;
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        bindMediaSource(midia, modelo);
        MediaModel *m = modelo.media();
        QVERIFY(!m->itemShown());
        midia.set({tocador(QStringLiteral("um"))});
        QVERIFY(m->itemShown());
        QVERIFY(!m->coverShown());
        QVERIFY(!m->titleShown());
        QVERIFY(!m->buttonsShown());
        QCOMPARE(m->titleLimit(), 150);
        QVERIFY(!m->titleScrolls());
        QVERIFY(!m->wheelChangesSong());

        opcoes.setValue(QStringLiteral("mediaTitle"), 1);
        QVERIFY(m->coverShown() && m->titleShown());
        opcoes.setValue(QStringLiteral("islandMediaCoverOnly"), 1);
        QVERIFY(m->coverShown() && !m->titleShown());
        opcoes.setValue(QStringLiteral("mediaButtons"), 1);
        QVERIFY(m->buttonsShown() && !m->onlyPlayPause());
        opcoes.setValue(QStringLiteral("islandMediaPlayOnly"), 1);
        QVERIFY(m->onlyPlayPause());
        opcoes.setValue(QStringLiteral("islandMediaTitleLimit"), 220);
        QCOMPARE(m->titleLimit(), 220);
        opcoes.setValue(QStringLiteral("islandMediaWheel"), 1);
        QVERIFY(m->wheelChangesSong());
        // O título rola só enquanto toca.
        opcoes.setValue(QStringLiteral("islandMediaMarquee"), 1);
        QVERIFY(m->titleScrolls());
        midia.set({tocador(QStringLiteral("um"), MediaPlayer::Paused)});
        QVERIFY(!m->titleScrolls());

        opcoes.setValue(QStringLiteral("islandMedia"), 0);
        QVERIFY(!m->itemShown());
    }

    // A aparência do painel (islandMediaStyle, 0 a 4) e os tamanhos do painel e dos botões
    // da pílula, de 100% a 200% (mod: kMediaBigMin e kMediaBigMax, 42963).
    void aAparenciaEOsTamanhosSeguemAsOpcoes()
    {
        QTemporaryDir pasta;
        SettingsStore opcoes(pasta.filePath(QStringLiteral("ilharc")), padroesDoMod());
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        MediaModel *m = modelo.media();
        QCOMPARE(m->panelStyle(), 0);
        QCOMPARE(m->panelScale(), 1.0);
        QCOMPARE(m->buttonsScale(), 1.0);
        opcoes.setValue(QStringLiteral("islandMediaStyle"), 1);
        QCOMPARE(m->panelStyle(), 1);
        opcoes.setValue(QStringLiteral("islandMediaStyle"), 4);
        QCOMPARE(m->panelStyle(), 4);
        opcoes.setValue(QStringLiteral("islandMediaPanelSize"), 150);
        QCOMPARE(m->panelScale(), 1.5);
        opcoes.setValue(QStringLiteral("islandMediaButtonsSize"), 200);
        QCOMPARE(m->buttonsScale(), 2.0);
    }

    // islandMusicLine: a linha minimizada com a capa enquanto toca, e até 3 s depois de
    // parar (mod: kMusicLineGrace, 27946), para não piscar entre músicas.
    void aLinhaComACapaFicaEnquantoTocaEUmInstanteDepois()
    {
        QTemporaryDir pasta;
        SettingsStore opcoes(pasta.filePath(QStringLiteral("ilharc")), padroesDoMod());
        FakeMediaSource midia;
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        bindMediaSource(midia, modelo);
        MediaModel *m = modelo.media();
        midia.set({tocador(QStringLiteral("um"))});
        QVERIFY(!m->musicLineShown());
        opcoes.setValue(QStringLiteral("islandMusicLine"), 1);
        QVERIFY(m->musicLineShown());
        midia.set({tocador(QStringLiteral("um"), MediaPlayer::Paused)});
        modelo.advanceTime(2.9);
        QVERIFY(m->musicLineShown());
        QSignalSpy mudou(m, &MediaModel::changed);
        modelo.advanceTime(0.2);
        QVERIFY(!m->musicLineShown());
        QVERIFY(mudou.count() > 0);
        midia.set({tocador(QStringLiteral("um"))});
        QVERIFY(m->musicLineShown());
        // Precisa do item ligado.
        opcoes.setValue(QStringLiteral("islandMedia"), 0);
        QVERIFY(!m->musicLineShown());
    }

    // As cores do Pixel saem da cor da capa (mod: MediaTone, 48452): o matiz dela, a
    // saturação dobrada até um teto, a claridade pedida; uma capa cinza dá cinzas.
    void osTonsSaemDaCorDaCapa()
    {
        const QColor vermelho = MediaModel::tone(QColor(255, 0, 0), 0.25, 0.3);
        QVERIFY(qAbs(vermelho.redF() - 0.375) < 0.01);
        QVERIFY(qAbs(vermelho.greenF() - 0.225) < 0.01);
        QVERIFY(qAbs(vermelho.blueF() - 0.225) < 0.01);
        const QColor cinza = MediaModel::tone(QColor(128, 128, 128), 0.65, 0.86);
        QVERIFY(qAbs(cinza.redF() - 0.86) < 0.01);
        QVERIFY(qAbs(cinza.greenF() - 0.86) < 0.01);
        QVERIFY(qAbs(cinza.blueF() - 0.86) < 0.01);
    }

    // islandMediaAlways: o item fica mesmo sem nada, só com a nota.
    void oItemPodeFicarSemNadaTocando()
    {
        QTemporaryDir pasta;
        SettingsStore opcoes(pasta.filePath(QStringLiteral("ilharc")), padroesDoMod());
        FakeMediaSource midia;
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        bindMediaSource(midia, modelo);
        opcoes.setValue(QStringLiteral("islandMediaAlways"), 1);
        opcoes.setValue(QStringLiteral("mediaTitle"), 1);
        opcoes.setValue(QStringLiteral("mediaButtons"), 1);
        QVERIFY(modelo.media()->itemShown());
        QVERIFY(!modelo.media()->present());
        QVERIFY(!modelo.media()->coverShown());
        QVERIFY(!modelo.media()->buttonsShown());
    }

    // Automático: o que começou a tocar por último; sem nenhum tocando, o último que tocou.
    void oAutomaticoSegueOQueComecouATocarPorUltimo()
    {
        FakeMediaSource midia;
        IslandModel modelo;
        bindMediaSource(midia, modelo);
        MediaPlayer um = tocador(QStringLiteral("um")), dois = tocador(QStringLiteral("dois"), MediaPlayer::Paused);
        dois.title = QStringLiteral("Chega de Saudade");
        midia.set({um, dois});
        QCOMPARE(modelo.media()->title(), QStringLiteral("Garota de Ipanema"));
        dois.status = MediaPlayer::Playing;
        midia.set({um, dois});
        QCOMPARE(modelo.media()->title(), QStringLiteral("Chega de Saudade"));
        dois.status = MediaPlayer::Paused;
        midia.set({um, dois});
        QCOMPARE(modelo.media()->title(), QStringLiteral("Garota de Ipanema"));
        um.status = MediaPlayer::Paused;
        midia.set({um, dois});
        QCOMPARE(modelo.media()->title(), QStringLiteral("Chega de Saudade"));
        QCOMPARE(modelo.media()->chosen(), QString());
    }

    // Com dois ou mais, fichas escolhem um; o escolhido que some volta ao Automático.
    void asFichasEscolhemUmReprodutor()
    {
        FakeMediaSource midia;
        IslandModel modelo;
        bindMediaSource(midia, modelo);
        MediaPlayer um = tocador(QStringLiteral("um")), dois = tocador(QStringLiteral("dois"), MediaPlayer::Paused);
        dois.title = QStringLiteral("Chega de Saudade");
        midia.set({um});
        QCOMPARE(modelo.media()->players().size(), 1);
        midia.set({um, dois});
        QCOMPARE(ids(modelo.media()->players()), (QStringList{QStringLiteral("um"), QStringLiteral("dois")}));
        QCOMPARE(modelo.media()->players().at(1).toMap().value(QStringLiteral("name")).toString(),
                 QStringLiteral("Tocador dois"));
        QCOMPARE(modelo.media()->players().at(1).toMap().value(QStringLiteral("icon")).toString(),
                 QStringLiteral("dois"));

        modelo.media()->choose(QStringLiteral("dois"));
        QCOMPARE(modelo.media()->chosen(), QStringLiteral("dois"));
        QCOMPARE(modelo.media()->title(), QStringLiteral("Chega de Saudade"));
        modelo.media()->playPause();
        QCOMPARE(midia.writes, QStringList{QStringLiteral("tocar/pausar dois")});
        modelo.media()->choose(QString());
        QCOMPARE(modelo.media()->title(), QStringLiteral("Garota de Ipanema"));
        modelo.media()->choose(QStringLiteral("dois"));
        midia.set({um});
        QCOMPARE(modelo.media()->chosen(), QString());
        QCOMPARE(modelo.media()->title(), QStringLiteral("Garota de Ipanema"));
        // Um que não existe não é escolhido.
        modelo.media()->choose(QStringLiteral("outro"));
        QCOMPARE(modelo.media()->chosen(), QString());
    }

    void osControlesPedemAoReprodutorAtual()
    {
        FakeMediaSource midia;
        IslandModel modelo;
        bindMediaSource(midia, modelo);
        midia.set({tocador(QStringLiteral("um"))});
        modelo.media()->playPause();
        modelo.media()->next();
        modelo.media()->previous();
        modelo.media()->seek(0.5);
        modelo.media()->raise();
        QCOMPARE(midia.writes, (QStringList{QStringLiteral("tocar/pausar um"), QStringLiteral("próxima um"),
                                            QStringLiteral("anterior um"), QStringLiteral("ponto um 100"),
                                            QStringLiteral("para a frente um")}));
        // O que o reprodutor não permite não é pedido.
        MediaPlayer limitado = tocador(QStringLiteral("um"));
        limitado.canNext = limitado.canPrevious = limitado.canSeek = limitado.canRaise = false;
        midia.set({limitado});
        midia.writes.clear();
        modelo.media()->next();
        modelo.media()->previous();
        modelo.media()->seek(0.2);
        modelo.media()->raise();
        QCOMPARE(midia.writes, QStringList());
        // Sem reprodutor, nada.
        midia.set(MediaState());
        modelo.media()->playPause();
        QCOMPARE(midia.writes, QStringList());
    }

    void aLinhaDoTempoAndaEnquantoToca()
    {
        FakeMediaSource midia;
        IslandModel modelo;
        bindMediaSource(midia, modelo);
        MediaPlayer um = tocador(QStringLiteral("um"));
        midia.set({um});
        QCOMPARE(modelo.media()->duration(), 200.0);
        QCOMPARE(modelo.media()->progress(), 0.15);
        QCOMPARE(modelo.media()->elapsedText(), QStringLiteral("0:30"));
        QCOMPARE(modelo.media()->remainingText(), QStringLiteral("-2:50"));
        modelo.advanceTime(10.5);
        QCOMPARE(modelo.media()->elapsedText(), QStringLiteral("0:40"));
        QCOMPARE(modelo.media()->remainingText(), QStringLiteral("-2:40"));
        // Outra mudança sem nova posição não a faz voltar.
        um.canNext = false;
        midia.set({um});
        QCOMPARE(modelo.media()->elapsedText(), QStringLiteral("0:40"));
        // Em pausa não anda; uma posição nova vale.
        um.status = MediaPlayer::Paused;
        um.position = 65;
        midia.set({um});
        modelo.advanceTime(5);
        QCOMPARE(modelo.media()->elapsedText(), QStringLiteral("1:05"));
        // Não passa do fim.
        um.status = MediaPlayer::Playing;
        midia.set({um});
        modelo.advanceTime(500);
        QCOMPARE(modelo.media()->progress(), 1.0);
        QCOMPARE(modelo.media()->remainingText(), QStringLiteral("-0:00"));
    }

    // Outra música, ou um salto ao mesmo ponto, recomeça a linha do tempo pelo que o
    // reprodutor informou, mesmo que o número seja o de antes.
    void aOutraMusicaRecomecaALinhaDoTempo()
    {
        FakeMediaSource midia;
        IslandModel modelo;
        bindMediaSource(midia, modelo);
        MediaPlayer um = tocador(QStringLiteral("um"));
        midia.set({um});
        modelo.advanceTime(10);
        QCOMPARE(modelo.media()->elapsedText(), QStringLiteral("0:40"));
        um.trackId = QStringLiteral("/musica/2");
        midia.set({um});
        QCOMPARE(modelo.media()->elapsedText(), QStringLiteral("0:30"));
        modelo.advanceTime(10);
        ++um.positionSerial;
        midia.set({um});
        QCOMPARE(modelo.media()->elapsedText(), QStringLiteral("0:30"));
    }

    void aRodaTrocaDeMusicaUmaVezPorDente()
    {
        FakeMediaSource midia;
        IslandModel modelo;
        bindMediaSource(midia, modelo);
        midia.set({tocador(QStringLiteral("um"))});
        modelo.media()->wheel(-kDente);
        QCOMPARE(midia.writes, QStringList{QStringLiteral("próxima um")});
        // Rápido demais: ignorado.
        modelo.advanceTime(0.1);
        modelo.media()->wheel(-kDente);
        QCOMPARE(midia.writes.size(), 1);
        modelo.advanceTime(0.5);
        modelo.media()->wheel(kDente);
        QCOMPARE(midia.writes.last(), QStringLiteral("anterior um"));
        // Um touchpad: passos pequenos somados até um dente.
        modelo.advanceTime(0.5);
        modelo.media()->wheel(-kDente / 2);
        QCOMPARE(midia.writes.size(), 2);
        modelo.advanceTime(0.1);
        modelo.media()->wheel(-kDente / 2);
        QCOMPARE(midia.writes.last(), QStringLiteral("próxima um"));
    }

    // O volume do aplicativo: o som do mesmo processo, ou do mesmo programa, ou de mesmo nome.
    void oVolumeDoAplicativoEOSomDoReprodutor()
    {
        FakeSoundSource som;
        FakeMediaSource midia;
        IslandModel modelo;
        bindSoundSource(som, modelo);
        bindMediaSource(midia, modelo);
        som.addStream(7, QStringLiteral("Outro"), 0.8);
        MediaPlayer um = tocador(QStringLiteral("um"));
        midia.set({um});
        QCOMPARE(modelo.media()->stream(), -1);

        SoundState estado = som.state();
        estado.streams = {SoundStream{7, QStringLiteral("Outro"), {}, QStringLiteral("outro"), 10},
                          SoundStream{8, QStringLiteral("Tocador um"), {}, QStringLiteral("x"), 11},
                          SoundStream{9, QStringLiteral("Y"), {}, QStringLiteral("um"), 12},
                          SoundStream{10, QStringLiteral("Z"), {}, QStringLiteral("z"), 42}};
        som.set(estado);
        QCOMPARE(modelo.media()->stream(), 9); // o programa
        estado.streams.removeAt(2);
        som.set(estado);
        QCOMPARE(modelo.media()->stream(), 8); // o nome
        um.pid = 42;
        midia.set({um});
        QCOMPARE(modelo.media()->stream(), 10); // o processo
        // O .desktop com o domínio: org.exemplo.um casa com o programa "um".
        estado.streams = {SoundStream{9, QStringLiteral("Y"), {}, QStringLiteral("um"), 12}};
        som.set(estado);
        um.desktopEntry = QStringLiteral("org.exemplo.um");
        um.pid = 0;
        midia.set({um});
        QCOMPARE(modelo.media()->stream(), 9);
    }

    void oCliqueNoItemAbreOPainelComOMixerRecolhido()
    {
        FakeMediaSource midia;
        IslandModel modelo;
        bindMediaSource(midia, modelo);
        modelo.clickItem(QStringLiteral("media"), 30);
        QCOMPARE(modelo.openPanel(), QString());
        midia.set({tocador(QStringLiteral("um"))});
        modelo.clickItem(QStringLiteral("media"), 30);
        QCOMPARE(modelo.openPanel(), QStringLiteral("media"));
        QVERIFY(!modelo.media()->mixerOpen());
        modelo.media()->toggleMixer();
        QVERIFY(modelo.media()->mixerOpen());
        modelo.closePanel();
        modelo.clickItem(QStringLiteral("media"), 30);
        QVERIFY(!modelo.media()->mixerOpen());
    }
};

ILHA_TEST_MAIN(TesteMidia)
#include "teste_midia.moc"
