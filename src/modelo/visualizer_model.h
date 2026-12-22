// O visualizador de áudio (islandVisualizer): sete barras ao lado da capa que seguem o som que
// está tocando (mod: Island::CheckAudioPlaying 113621, StepVisualizer 113758 e
// ReadVisualizerSound 113782; as barras em 109273). Não ouve o sistema: os picos chegam por
// setPeaks (aplicativo/visualizer_binding.h). O tempo vem de advanceTime (a volta de um
// décimo de segundo da ilha) para olhar se há som, e de step, a cada quadro, para as barras.
#pragma once

#include "sound_state.h"

#include <QColor>
#include <QHash>
#include <QList>
#include <QObject>
#include <QTimer>
#include <QVariantList>

#include <array>

// As opções do visualizador, com o padrão do mod (120990-121091).
struct VisualizerOptions {
    bool on = false;            // islandVisualizer
    int sensitivity = 100;      // islandVizSensitivity, 25 a 300 (%)
    int height = 100;           // islandVizHeight, 50 a 200 (%)
    int width = 100;            // islandVizWidth
    int spacing = 100;          // islandVizSpacing
    int color = 0;              // islandVisualizerColor: 0 a dos ícones, 1 destaque, 2 arco-íris, 3 própria, 4 a da capa
    QColor ownColor{0x64D2FF};  // islandVisualizerOwnColor
    bool smooth = false;        // islandVisualizerSmooth
    bool operator==(const VisualizerOptions &) const = default;
};

class VisualizerModel : public QObject {
    Q_OBJECT
    // O item na pílula: com a opção e algo tocando, ou ouvido (mod: 101427).
    Q_PROPERTY(bool shown READ shown NOTIFY changed)
    // A altura de cada barra, de 0 (a mínima) a 1, e a volta do arco-íris.
    Q_PROPERTY(QList<double> levels READ levels NOTIFY levelsChanged)
    Q_PROPERTY(double rainbowTurn READ rainbowTurn NOTIFY levelsChanged)
    // A aparência: a cor escolhida (VisualizerOptions::color), a própria, as barras suaves e a
    // altura, a largura e o espaço, em fração do usual (mod: VizLook, 27924).
    Q_PROPERTY(int color READ color NOTIFY changed)
    Q_PROPERTY(QColor ownColor READ ownColor NOTIFY changed)
    Q_PROPERTY(double heightScale READ heightScale NOTIFY changed)
    Q_PROPERTY(double widthScale READ widthScale NOTIFY changed)
    Q_PROPERTY(double spacingScale READ spacingScale NOTIFY changed)
    // As barras andam: à mostra, na pílula aberta ou na linha com a música.
    Q_PROPERTY(bool running READ running NOTIFY runningChanged)
public:
    explicit VisualizerModel(QObject *parent = nullptr);

    // Mod: kVizBars e kVizSilentPeak (27902-27908).
    static constexpr int kBars = 7;
    static constexpr double kSilentPeak = 0.001;

    void setOptions(const VisualizerOptions &options);
    // A linha minimizada com a música (islandMusicLine) também traz as barras, mesmo com o
    // visualizador desligado (mod: 113622 e 113725).
    void setMusicLine(bool wanted);
    // Ouve o som: com a opção ou com a linha da música.
    bool listening() const { return m_options.on || m_musicLine; }
    // O que está tocando: o reprodutor toca, e o som dele (o id em SoundStream; -1 nenhum).
    void setMedia(bool playing, int stream);
    // Os sons dos aplicativos, para saber de que app é cada pico.
    void setStreams(const QList<SoundStream> &streams);
    // Os picos de agora (AudioLevelSource::peaks).
    void setPeaks(double output, const QHash<quint32, double> &streams);
    // Os apps que trazem o visualizador (a chave vizApps: "1|app" não escolhido e "0|app"
    // escolhido, um por linha; mod: ReadAppSwitches, 56207). Os ouvidos entram sozinhos, só
    // pela ilha principal (`noteApps`).
    void setApps(const QString &stored);
    void setNotesApps(bool on) { m_notesApps = on; }
    // O nome de um app nessa lista: o executável, ou o nome que ele dá.
    static QString appOf(const SoundStream &stream);

    // A volta da ilha: a cada segundo, se há som (mod: CheckAudioPlaying), e a cada cinco, os
    // apps ouvidos (NoteHeardApps, 114055).
    void advanceTime(double seconds);
    // Um quadro: as barras andam (mod: StepVisualizer). O aplicativo chama sozinho enquanto
    // `running`; os testes chamam direto.
    void step(double seconds);
    // A ilha diz se as barras estão à vista (nem minimizada, nem afastada; mod:
    // UpdateVisualizerTimer, 113716). Paradas, voltam ao começo.
    void setSeen(bool seen);

    bool shown() const;
    bool wanted() const { return m_options.on; } // a prévia mostra o item com a opção
    QList<double> levels() const { return {m_levels.begin(), m_levels.end()}; }
    double rainbowTurn() const { return m_time * 0.12; } // mod: kRainbowTurns
    int color() const { return m_options.color; }
    QColor ownColor() const { return m_options.ownColor; }
    double heightScale() const { return m_options.height / 100.0; }
    double widthScale() const { return m_options.width / 100.0; }
    double spacingScale() const { return m_options.spacing / 100.0; }
    bool running() const { return m_seen; }

signals:
    void changed();
    void levelsChanged();
    void runningChanged();
    void listeningChanged();
    // A lista vizApps nova, para gravar.
    void appsChosen(const QString &stored);

private:
    struct App {
        QString id;
        bool off = true;
    };
    void checkPlaying();
    void noteHeardApps();
    bool noteApp(const QString &id);
    bool anyChosen() const;
    double chosenPeak() const;
    void readSound();
    void reset();

    VisualizerOptions m_options;
    bool m_musicLine = false;
    bool m_mediaPlaying = false;
    int m_mediaStream = -1;
    QList<SoundStream> m_streams;
    double m_output = 0;
    QHash<quint32, double> m_streamPeaks;
    QList<App> m_apps;
    bool m_notesApps = false;

    double m_clock = 0;       // o relógio dos olhares de cada segundo
    double m_checkIn = 0;     // o que falta para o próximo
    double m_heardAppsAt = 0; // quando olhar os apps de novo
    double m_audioHeardAt = -1e9;
    double m_listHeardAt = -1e9;
    bool m_audioPlaying = false;
    bool m_listPlaying = false;

    bool m_seen = false;
    QTimer m_frames;
    qint64 m_frameAt = 0;
    double m_time = 0;        // o relógio das barras
    double m_readClock = 0;
    double m_sinceShown = 0;
    double m_loudest = 0;
    double m_fast = 0;
    double m_slow = 0;
    double m_kick = 0;
    double m_beatAt = -1e9;
    static constexpr int kLagReadings = 2;                     // mod: kVizLagReadings
    static constexpr int kHistory = kBars / 2 * kLagReadings + 1;
    std::array<double, kHistory> m_history{};
    int m_historyAt = 0;
    std::array<double, kBars> m_phases{};
    std::array<double, kBars> m_targets{};
    std::array<double, kBars> m_levels{};
};
