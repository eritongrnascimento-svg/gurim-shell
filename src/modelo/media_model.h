// O que está tocando na ilha: o item na pílula, o painel e os pedidos de cada gesto
// (mod: Island::UpdateMediaShown, MediaTitleScrolls, a roda em 119988 e MediaPanel).
// Não fala com o sistema: recebe o estado e emite pedidos; quem os liga à fonte de mídia é
// aplicativo/media_binding.h.
#pragma once

#include "media_state.h"
#include "sound_state.h"

#include <QColor>
#include <QObject>
#include <QVariantList>

#include <algorithm>

// As opções da aba "O que está tocando", com o padrão do mod.
struct MediaOptions {
    bool item = true;       // islandMedia
    bool always = false;    // islandMediaAlways: na pílula mesmo sem nada tocando
    bool buttons = false;   // mediaButtons
    bool playOnly = false;  // islandMediaPlayOnly
    bool title = false;     // mediaTitle: a capa e o título no lugar da nota
    bool coverOnly = false; // islandMediaCoverOnly
    int titleLimit = 150;   // islandMediaTitleLimit, em pixels a 100%
    bool marquee = false;   // islandMediaMarquee
    bool wheel = false;     // islandMediaWheel: a roda troca a música, não o volume
    int style = 0;          // islandMediaStyle: 0 a usual, 1 Pixel, 2 One UI, 3 Windows 11, 4 só a capa
    int panelSize = 100;    // islandMediaPanelSize, em % do usual
    int buttonsSize = 100;  // islandMediaButtonsSize: os botões da pílula, em %
    bool musicLine = false; // islandMusicLine: a linha minimizada com a capa enquanto toca
};

class MediaModel : public QObject {
    Q_OBJECT
    // O item na pílula: com a opção ligada e algo tocando ou em pausa (ou sempre).
    Q_PROPERTY(bool itemShown READ itemShown NOTIFY changed)
    // Há o que mostrar: um reprodutor tocando ou em pausa.
    Q_PROPERTY(bool present READ present NOTIFY changed)
    Q_PROPERTY(bool playing READ playing NOTIFY changed)
    // As partes do item: a capa (no lugar da nota), o título ao lado dela, os botões.
    Q_PROPERTY(bool coverShown READ coverShown NOTIFY changed)
    Q_PROPERTY(bool titleShown READ titleShown NOTIFY changed)
    Q_PROPERTY(bool buttonsShown READ buttonsShown NOTIFY changed)
    Q_PROPERTY(bool onlyPlayPause READ onlyPlayPause NOTIFY changed)
    Q_PROPERTY(int titleLimit READ titleLimit NOTIFY changed)
    Q_PROPERTY(bool titleScrolls READ titleScrolls NOTIFY changed)
    Q_PROPERTY(bool wheelChangesSong READ wheelChangesSong NOTIFY changed)
    // A aparência do painel (MediaOptions::style) e os tamanhos, 1 a 2 vezes o usual.
    Q_PROPERTY(int panelStyle READ panelStyle NOTIFY changed)
    Q_PROPERTY(double panelScale READ panelScale NOTIFY changed)
    Q_PROPERTY(double buttonsScale READ buttonsScale NOTIFY changed)
    // A linha minimizada vira a pílula fina com a capa: enquanto toca e um instante depois.
    Q_PROPERTY(bool musicLineShown READ musicLineShown NOTIFY changed)
    // O reprodutor atual.
    Q_PROPERTY(QString title READ title NOTIFY changed)
    Q_PROPERTY(QString artist READ artist NOTIFY changed)
    Q_PROPERTY(QString artUrl READ artUrl NOTIFY changed)
    Q_PROPERTY(QString appName READ appName NOTIFY changed)
    // O .desktop do aplicativo, de onde a ilha tira o ícone dele; vazio sem ele.
    Q_PROPERTY(QString appIcon READ appIcon NOTIFY changed)
    Q_PROPERTY(bool canPrevious READ canPrevious NOTIFY changed)
    Q_PROPERTY(bool canNext READ canNext NOTIFY changed)
    Q_PROPERTY(bool canPlayPause READ canPlayPause NOTIFY changed)
    Q_PROPERTY(bool canSeek READ canSeek NOTIFY changed)
    // A linha do tempo: segundos, de 0 a 1, e os tempos decorrido e restante ("1:05", "-2:15").
    Q_PROPERTY(double duration READ duration NOTIFY changed)
    // Mudam a cada décimo de segundo enquanto toca: com um sinal só deles, o resto do
    // desenho não é refeito a cada passo.
    Q_PROPERTY(double progress READ progress NOTIFY positionChanged)
    Q_PROPERTY(QString elapsedText READ elapsedText NOTIFY positionChanged)
    Q_PROPERTY(QString remainingText READ remainingText NOTIFY positionChanged)
    // As fichas, com dois reprodutores ou mais: {id, name, icon}; "" é o Automático.
    Q_PROPERTY(QVariantList players READ players NOTIFY changed)
    Q_PROPERTY(QString chosen READ chosen NOTIFY changed)
    // O som do aplicativo que toca (o id em SoundModel::streams), ou -1.
    Q_PROPERTY(int stream READ stream NOTIFY changed)
    Q_PROPERTY(bool mixerOpen READ mixerOpen NOTIFY changed)
public:
    using QObject::QObject;

    void setState(const MediaState &state);
    void setOptions(const MediaOptions &options);
    // Os sons dos aplicativos, para achar o do reprodutor atual.
    void setStreams(const QList<SoundStream> &streams);
    // O tempo que passou: a linha do tempo anda e a roda volta a valer.
    void advanceTime(double seconds);

    // Fica um instante depois de parar (mod: kMediaLinger), para não piscar entre músicas.
    bool itemWanted() const { return m_options.item; } // islandMedia
    bool itemShown() const { return m_options.item && (present() || m_options.always || m_linger > 0); }
    bool present() const;
    bool playing() const;
    bool coverShown() const { return m_options.title && present(); }
    bool titleShown() const { return coverShown() && !m_options.coverOnly; }
    const MediaOptions &options() const { return m_options; }
    bool buttonsShown() const { return m_options.buttons && present(); }
    bool onlyPlayPause() const { return m_options.playOnly; }
    int titleLimit() const { return m_options.titleLimit; }
    bool titleScrolls() const { return m_options.marquee && playing(); }
    bool wheelChangesSong() const { return m_options.wheel; }
    int panelStyle() const { return std::clamp(m_options.style, 0, 4); }
    double panelScale() const { return std::clamp(m_options.panelSize, 100, 200) / 100.0; }
    double buttonsScale() const { return std::clamp(m_options.buttonsSize, 100, 200) / 100.0; }
    bool musicLineShown() const
    {
        return m_options.musicLine && m_options.item && present() && (playing() || m_musicGrace > 0);
    }
    // Um tom com o matiz de `seed` (a cor da capa), a saturação dela dobrada até
    // `saturation` e a claridade `lightness` (HSL, 0 a 1). Mod: MediaTone (48452).
    Q_INVOKABLE static QColor tone(const QColor &seed, double saturation, double lightness);
    QString title() const;
    QString artist() const;
    QString artUrl() const;
    QString appName() const;
    QString appIcon() const;
    bool canPrevious() const;
    bool canNext() const;
    bool canPlayPause() const;
    bool canSeek() const;
    double duration() const;
    // A posição mostrada, em segundos (andando enquanto toca).
    double position() const { return m_position; }
    // O app do reprodutor: o nome do .desktop, ou o nome dele sem um.
    QString appId() const;
    double progress() const;
    QString elapsedText() const;
    QString remainingText() const;
    QVariantList players() const;
    QString chosen() const { return m_chosen; }
    int stream() const;
    bool mixerOpen() const { return m_mixerOpen; }

    Q_INVOKABLE void playPause();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void next();
    // Pula para um ponto da linha do tempo, de 0 a 1.
    Q_INVOKABLE void seek(double fraction);
    // O clique na capa: o aplicativo para a frente.
    Q_INVOKABLE void raise();
    // Uma ficha: o id de um reprodutor, ou "" para o Automático.
    Q_INVOKABLE void choose(const QString &id);
    // A roda sobre o item: a próxima música (para baixo) ou a anterior, uma vez por dente
    // e no máximo uma a cada 0,4 s.
    Q_INVOKABLE void wheel(double delta);
    Q_INVOKABLE void toggleMixer();
    // O painel abriu: o mixer começa recolhido.
    void collapseMixer();

signals:
    void changed();
    void positionChanged();
    // Os pedidos à fonte de mídia, para o reprodutor `id`.
    void playPauseRequested(const QString &id);
    void previousRequested(const QString &id);
    void nextRequested(const QString &id);
    void positionRequested(const QString &id, double seconds);
    void raiseRequested(const QString &id);

private:
    const MediaPlayer *current() const;
    void followPosition();

    MediaState m_state;
    MediaOptions m_options;
    QList<SoundStream> m_streams;
    QStringList m_recent; // os reprodutores, do que começou a tocar por último ao primeiro
    QString m_chosen;
    QString m_shownId;    // o reprodutor, a música e o aviso da posição mostrada
    QString m_shownTrack;
    int m_shownSerial = 0;
    double m_reported = 0; // a posição que ele informou
    double m_position = 0; // a posição mostrada, andando enquanto toca
    bool m_mixerOpen = false;
    double m_linger = 0; // o que falta para o item sair depois de parar
    double m_musicGrace = 0; // o que falta para a linha com a capa sair depois de parar
    double m_clock = 0;
    double m_wheelAt = -1;
    double m_skippedAt = -1;
    double m_wheelDelta = 0;
};
