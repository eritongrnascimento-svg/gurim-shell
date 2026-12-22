// O som na cena: o item de volume, a roda, o botão do meio e o painel de som, contra a
// fonte de som simulada. Números do mod: 2% por dente da roda (linha 120010), os quatro
// desenhos do volume (VolumeGlyph, 104341) e a porcentagem arredondada (104851).
#include "aplicativo/options_binding.h"
#include "aplicativo/sound_binding.h"
#include "apoio/fake_sound_source.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "modelo/island_model.h"

#include <QSignalSpy>
#include <QTemporaryDir>

class TesteSom : public QObject {
    Q_OBJECT

    static constexpr double kDente = 120; // um dente da roda

private slots:
    void oItemDeVolumeMostraONivel()
    {
        FakeSoundSource som;
        IslandModel modelo;
        bindSoundSource(som, modelo);
        QVERIFY(modelo.sound()->available());
        QCOMPARE(modelo.sound()->volume(), 0.5);
        QCOMPARE(modelo.sound()->percentText(), QStringLiteral("50%"));
    }

    // Ligar a fonte e receber mudanças dela nunca escreve nela: só um gesto escreve.
    void semGestoNadaEEscritoNaFonte()
    {
        FakeSoundSource som;
        IslandModel modelo;
        bindSoundSource(som, modelo);
        SoundState estado = som.state();
        for (double volume : {0.0, 0.31, 1.0, 1.3}) {
            estado.volume = volume;
            estado.muted = !estado.muted;
            som.set(estado);
        }
        som.addStream(7, QStringLiteral("Tocador"), 0.8);
        QCOMPARE(modelo.sound()->volume(), 1.3);
        QCOMPARE(som.writes, QStringList());
    }

    void oDesenhoDoVolumeSegueONivelEOMudo_data()
    {
        QTest::addColumn<double>("volume");
        QTest::addColumn<bool>("mudo");
        QTest::addColumn<int>("desenho");
        QTest::addColumn<QString>("porcentagem");
        QTest::newRow("zero") << 0.0 << false << 0 << "0%";
        QTest::newRow("baixo") << 0.2 << false << 1 << "20%";
        QTest::newRow("um terço") << 0.34 << false << 2 << "34%";
        QTest::newRow("médio") << 0.5 << false << 2 << "50%";
        QTest::newRow("alto") << 0.67 << false << 3 << "67%";
        QTest::newRow("cheio") << 1.0 << false << 3 << "100%";
        QTest::newRow("arredonda") << 0.426 << false << 2 << "43%";
        QTest::newRow("mudo") << 0.5 << true << -1 << "50%";
    }
    void oDesenhoDoVolumeSegueONivelEOMudo()
    {
        QFETCH(double, volume);
        QFETCH(bool, mudo);
        FakeSoundSource som;
        IslandModel modelo;
        bindSoundSource(som, modelo);
        QSignalSpy mudou(modelo.sound(), &SoundModel::changed);
        SoundState estado = som.state();
        estado.volume = volume;
        estado.muted = mudo;
        som.set(estado);
        QTEST(modelo.sound()->level(), "desenho");
        QTEST(modelo.sound()->percentText(), "porcentagem");
        QCOMPARE(modelo.sound()->muted(), mudo);
        QCOMPARE(mudou.count(), volume == 0.5 && !mudo ? 0 : 1);
    }

    // Sem a porcentagem ao lado do ícone, a roda diz o volume na bolha de texto (mod: 120030);
    // com ela, não (a porcentagem já está à vista).
    void aRodaDizOVolumeNaBolhaSoSemAPorcentagemAoLado()
    {
        FakeSoundSource som;
        IslandModel modelo;
        bindSoundSource(som, modelo);
        QSignalSpy bolha(modelo.sound(), &SoundModel::volumeBubble);
        modelo.sound()->wheel(kDente, false);
        QCOMPARE(bolha.count(), 1);
        QCOMPARE(bolha.last().at(0).toString(), QStringLiteral("52%"));
        // No limite, o nível é o do limite.
        modelo.sound()->changeVolume(1);
        modelo.sound()->wheel(kDente, false);
        QCOMPARE(bolha.last().at(0).toString(), QStringLiteral("100%"));
        // Shift é a escolha da saída, não o volume.
        modelo.sound()->wheel(-kDente, true);
        QCOMPARE(bolha.count(), 2);
        modelo.sound()->setPercentWanted(true);
        modelo.sound()->wheel(-kDente, false);
        QCOMPARE(bolha.count(), 2);
    }

    void aRodaMudaOVolumeDoisPorCentoPorDente()
    {
        FakeSoundSource som;
        IslandModel modelo;
        bindSoundSource(som, modelo);
        modelo.sound()->wheel(kDente, false);
        QCOMPARE(modelo.sound()->percentText(), QStringLiteral("52%"));
        modelo.sound()->wheel(-kDente, false);
        modelo.sound()->wheel(-kDente, false);
        QCOMPARE(modelo.sound()->percentText(), QStringLiteral("48%"));
        // Uma roda de passo fino: meio dente, 1%.
        modelo.sound()->wheel(kDente / 2, false);
        QCOMPARE(modelo.sound()->percentText(), QStringLiteral("49%"));
        QCOMPARE(som.writes.size(), 4);
        QVERIFY(som.writes.first().startsWith(QStringLiteral("volume 0.52")));
    }

    void aRodaNaoPassaDeZeroNemDeCem()
    {
        FakeSoundSource som;
        IslandModel modelo;
        bindSoundSource(som, modelo);
        SoundState estado = som.state();
        estado.volume = 0.99;
        som.set(estado);
        modelo.sound()->wheel(kDente, false);
        QCOMPARE(modelo.sound()->volume(), 1.0);
        modelo.sound()->wheel(kDente, false);
        QCOMPARE(som.writes, QStringList{QStringLiteral("volume 1")});

        estado.volume = 0.01;
        som.set(estado);
        modelo.sound()->wheel(-kDente, false);
        modelo.sound()->wheel(-kDente, false);
        QCOMPARE(modelo.sound()->volume(), 0.0);
        QCOMPARE(som.writes.size(), 2);
    }

    // O servidor aceita mais de 100%: aumentar não puxa o volume para baixo.
    void aRodaParaCimaNaoBaixaUmVolumeAcimaDeCem()
    {
        FakeSoundSource som;
        IslandModel modelo;
        bindSoundSource(som, modelo);
        SoundState estado = som.state();
        estado.volume = 1.2;
        som.set(estado);
        modelo.sound()->wheel(kDente, false);
        QCOMPARE(som.writes, QStringList());
        modelo.sound()->wheel(-kDente, false);
        QCOMPARE(modelo.sound()->percentText(), QStringLiteral("118%"));
    }

    // Mod: a roda tira o mudo quando o volume resultante passa de zero.
    void aRodaTiraOMudo()
    {
        FakeSoundSource som;
        IslandModel modelo;
        bindSoundSource(som, modelo);
        modelo.sound()->toggleMute();
        QVERIFY(modelo.sound()->muted());
        modelo.sound()->wheel(-kDente, false);
        QVERIFY(!modelo.sound()->muted());
        QCOMPARE(modelo.sound()->percentText(), QStringLiteral("48%"));
    }

    void oBotaoDoMeioSilenciaEDevolveOSom()
    {
        FakeSoundSource som;
        IslandModel modelo;
        bindSoundSource(som, modelo);
        modelo.sound()->toggleMute();
        QVERIFY(modelo.sound()->muted());
        QCOMPARE(modelo.sound()->level(), -1);
        QCOMPARE(modelo.sound()->volume(), 0.5);
        modelo.sound()->toggleMute();
        QVERIFY(!modelo.sound()->muted());
        QCOMPARE(som.writes, (QStringList{QStringLiteral("mudo 1"), QStringLiteral("mudo 0")}));
    }

    // Mod (StepShiftChoice, 111761): roda para baixo, o seguinte; para cima, o anterior; dando
    // a volta. Os nomes passam na bolha de texto (111797); a escolha vale depois de uma pausa na
    // roda, e a bolha mostra "✓ nome" (ApplyShiftChoice, 111803, e 111827).
    void shiftComARodaEscolheOutroDispositivoDeSaida()
    {
        FakeSoundSource som;
        IslandModel modelo;
        bindSoundSource(som, modelo);
        const auto padrao = [&] {
            for (const QVariant &saida : modelo.sound()->outputs())
                if (saida.toMap().value(QStringLiteral("isDefault")).toBool())
                    return saida.toMap().value(QStringLiteral("id")).toString();
            return QString();
        };
        QCOMPARE(padrao(), QStringLiteral("alto-falantes"));
        QSignalSpy bolha(modelo.sound(), &SoundModel::outputBubble);
        const auto texto = [&] { return bolha.isEmpty() ? QString() : bolha.last().at(0).toString(); };
        modelo.sound()->wheel(-kDente, true);
        QCOMPARE(texto(), QStringLiteral("Fones de ouvido"));
        modelo.sound()->wheel(-kDente, true);
        QCOMPARE(texto(), QStringLiteral("Monitor HDMI"));
        modelo.sound()->wheel(-kDente, true);
        modelo.sound()->wheel(kDente, true);
        QCOMPARE(texto(), QStringLiteral("Monitor HDMI"));
        // Meio dente não passa; nada foi escolhido ainda, e o volume não muda com o Shift.
        modelo.sound()->wheel(-kDente / 2, true);
        QCOMPARE(texto(), QStringLiteral("Monitor HDMI"));
        modelo.advanceTime(0.5);
        QCOMPARE(som.writes, QStringList());
        modelo.advanceTime(0.3);
        QCOMPARE(padrao(), QStringLiteral("hdmi"));
        QCOMPARE(texto(), QStringLiteral("✓ Monitor HDMI"));
        QCOMPARE(modelo.sound()->volume(), 0.5);
        QCOMPARE(som.writes.size(), 1);
        // Quanto a bolha fica é com a bolha de texto, no relógio dela: o som não diz mais nada.
        bolha.clear();
        modelo.advanceTime(1.5);
        QVERIFY(bolha.isEmpty());
        // De novo, a partir do que está em uso; voltar ao mesmo não escreve.
        modelo.sound()->wheel(kDente, true);
        QCOMPARE(texto(), QStringLiteral("Fones de ouvido"));
        modelo.sound()->wheel(-kDente, true);
        modelo.advanceTime(0.8);
        QCOMPARE(texto(), QStringLiteral("✓ Monitor HDMI"));
        QCOMPARE(som.writes.size(), 1);
    }

    // Com o Shift seguro (do compositor), a escolha espera ele ser solto.
    void aSaidaEscolhidaValeAoSoltarOShift()
    {
        FakeSoundSource som;
        IslandModel modelo;
        bindSoundSource(som, modelo);
        QSignalSpy bolha(modelo.sound(), &SoundModel::outputBubble);
        modelo.setProperty("heldModifiers", int(Qt::ShiftModifier));
        modelo.sound()->wheel(-kDente, true);
        modelo.advanceTime(3);
        QCOMPARE(som.writes, QStringList());
        QCOMPARE(bolha.last().at(0).toString(), QStringLiteral("Fones de ouvido"));
        modelo.setProperty("heldModifiers", 0);
        modelo.advanceTime(0.1);
        QCOMPARE(som.writes, QStringList{QStringLiteral("saída fones")});
        QCOMPARE(bolha.last().at(0).toString(), QStringLiteral("✓ Fones de ouvido"));
    }

    void comUmSoDispositivoShiftComARodaNaoFazNada()
    {
        FakeSoundSource som;
        IslandModel modelo;
        bindSoundSource(som, modelo);
        SoundState estado = som.state();
        estado.outputs.resize(1);
        som.set(estado);
        modelo.sound()->wheel(-kDente, true);
        QCOMPARE(som.writes, QStringList());
    }

    void oCliqueNoItemDeVolumeAbreOPainelDeSom()
    {
        FakeSoundSource som;
        IslandModel modelo;
        bindSoundSource(som, modelo);
        modelo.clickItem(QStringLiteral("volume"), 20);
        QCOMPARE(modelo.openPanel(), QStringLiteral("sound"));
        QCOMPARE(modelo.panelAnchor(), 20.0);
        // Do som para o calendário: troca de painel, sob o outro item.
        modelo.clickItem(QStringLiteral("clock"), 90);
        QCOMPARE(modelo.openPanel(), QStringLiteral("calendar"));
    }

    void oPainelDeSomEscolheODispositivoDeSaida()
    {
        FakeSoundSource som;
        IslandModel modelo;
        bindSoundSource(som, modelo);
        QCOMPARE(modelo.sound()->outputs().size(), 3);
        // O ícone vem do tipo do dispositivo (mod, 45335-45350).
        const auto glifo = [&](int i) { return modelo.sound()->outputs().at(i).toMap().value(QStringLiteral("glyph")).toString(); };
        QCOMPARE(glifo(0), QStringLiteral("kGlyphSpeakers"));
        QCOMPARE(glifo(1), QStringLiteral("kGlyphHeadphones"));
        QCOMPARE(glifo(2), QStringLiteral("kGlyphMonitor"));
        QCOMPARE(soundOutputGlyph(QStringLiteral("headset"), QString()), QStringLiteral("kGlyphHeadphones"));
        QCOMPARE(soundOutputGlyph(QStringLiteral("tv"), QString()), QStringLiteral("kGlyphMonitor"));
        QCOMPARE(soundOutputGlyph(QString(), QStringLiteral("alsa_output.pci.hdmi-stereo")), QStringLiteral("kGlyphMonitor"));
        QCOMPARE(soundOutputGlyph(QStringLiteral("internal"), QStringLiteral("alsa_output.analog")), QStringLiteral("kGlyphSpeakers"));
        QCOMPARE(modelo.sound()->outputs().at(1).toMap().value(QStringLiteral("name")).toString(),
                 QStringLiteral("Fones de ouvido"));
        modelo.sound()->chooseOutput(QStringLiteral("fones"));
        QVERIFY(modelo.sound()->outputs().at(1).toMap().value(QStringLiteral("isDefault")).toBool());
        QVERIFY(!modelo.sound()->outputs().at(0).toMap().value(QStringLiteral("isDefault")).toBool());
        // O que já é o padrão, ou não existe, não é pedido.
        modelo.sound()->chooseOutput(QStringLiteral("fones"));
        modelo.sound()->chooseOutput(QStringLiteral("outro"));
        QCOMPARE(som.writes, QStringList{QStringLiteral("saída fones")});
    }

    void oPainelDeSomMudaOVolumeDoDispositivo()
    {
        FakeSoundSource som;
        IslandModel modelo;
        bindSoundSource(som, modelo);
        modelo.sound()->changeVolume(0.8);
        QCOMPARE(modelo.sound()->percentText(), QStringLiteral("80%"));
        modelo.sound()->changeVolume(1.7);
        QCOMPARE(modelo.sound()->volume(), 1.0);
        modelo.sound()->changeVolume(-1);
        QCOMPARE(modelo.sound()->volume(), 0.0);
    }

    void cadaAplicativoTemSeuVolumeComAPorcentagemESeuMudo()
    {
        FakeSoundSource som;
        IslandModel modelo;
        bindSoundSource(som, modelo);
        som.addStream(7, QStringLiteral("Tocador"), 0.8);
        som.addStream(9, QStringLiteral("Navegador"), 0.255, true);
        const auto fluxo = [&](int i) { return modelo.sound()->streams().at(i).toMap(); };
        QCOMPARE(modelo.sound()->streams().size(), 2);
        QCOMPARE(fluxo(0).value(QStringLiteral("name")).toString(), QStringLiteral("Tocador"));
        QCOMPARE(fluxo(0).value(QStringLiteral("percentText")).toString(), QStringLiteral("80%"));
        QCOMPARE(fluxo(1).value(QStringLiteral("percentText")).toString(), QStringLiteral("26%"));
        QVERIFY(fluxo(1).value(QStringLiteral("muted")).toBool());

        modelo.sound()->changeStreamVolume(7, 0.4);
        QCOMPARE(fluxo(0).value(QStringLiteral("percentText")).toString(), QStringLiteral("40%"));
        // Clicar no ícone do aplicativo o silencia, e outra vez devolve o som.
        modelo.sound()->toggleStreamMute(7);
        QVERIFY(fluxo(0).value(QStringLiteral("muted")).toBool());
        modelo.sound()->toggleStreamMute(9);
        QVERIFY(!fluxo(1).value(QStringLiteral("muted")).toBool());
        // O volume do dispositivo não mudou, e um aplicativo que não existe não é pedido.
        modelo.sound()->toggleStreamMute(3);
        modelo.sound()->changeStreamVolume(3, 0.1);
        QCOMPARE(modelo.sound()->volume(), 0.5);
        QCOMPARE(som.writes.size(), 3);
    }

    // Sem servidor de som: o item some, o painel não abre e nenhum gesto escreve.
    void semSomNaoHaItemNemPainel()
    {
        IslandModel semFonte;
        QVERIFY(!semFonte.sound()->itemShown());
        semFonte.clickItem(QStringLiteral("volume"), 20);
        QCOMPARE(semFonte.openPanel(), QString());

        FakeSoundSource som;
        IslandModel modelo;
        bindSoundSource(som, modelo);
        QVERIFY(modelo.sound()->itemShown());
        som.set(SoundState());
        QVERIFY(!modelo.sound()->itemShown());
        QCOMPARE(modelo.sound()->percentText(), QString());
        modelo.sound()->wheel(kDente, false);
        modelo.sound()->wheel(kDente, true);
        modelo.sound()->toggleMute();
        modelo.sound()->changeVolume(0.3);
        QCOMPARE(som.writes, QStringList());
    }

    // islandVolume (padrão: ligado) e islandVolumePercent (padrão: desligado).
    void asOpcoesMostramOItemEAPorcentagem()
    {
        QTemporaryDir pasta;
        SettingsStore opcoes(pasta.filePath(QStringLiteral("ilharc")), padroesDoMod());
        FakeSoundSource som;
        IslandModel modelo;
        bindOptions(opcoes, modelo);
        bindSoundSource(som, modelo);
        QVERIFY(modelo.sound()->itemShown());
        QVERIFY(!modelo.sound()->percentShown());
        opcoes.setValue(QStringLiteral("islandVolumePercent"), 1);
        QVERIFY(modelo.sound()->percentShown());
        opcoes.setValue(QStringLiteral("islandVolume"), 0);
        QVERIFY(!modelo.sound()->itemShown());
    }
};

ILHA_TEST_MAIN(TesteSom)
#include "teste_som.moc"
