// As letras das músicas (islandLyrics, desligado por padrão porque acessa a internet): a linha
// cantada agora na pílula (ou no lugar do título, ou só um ícone) e todas no painel delas, a
// linha de agora acesa (mod: 55930-56930, Island::UpdateLyrics 112641 e StepLyrics 112742). A
// posição vem do que está tocando (MediaModel); não fala com a rede: pede (fetchRequested) e
// recebe (answer). Só pede com a opção ligada, só para músicas e só dos apps ligados na lista.
#pragma once

#include "lyrics_state.h"

#include <QColor>
#include <QObject>
#include <QVariantList>

class MediaModel;

class LyricsModel : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool wanted READ wanted NOTIFY changed)
    // A pílula: o item (a linha, ou o ícone), a linha cantada agora ("" entre as linhas, em
    // pausa ou sem tempos) e se ela vai no lugar do título (islandLyricsInTitle).
    Q_PROPERTY(bool itemShown READ itemShown NOTIFY lineChanged)
    Q_PROPERTY(bool iconShown READ iconShown NOTIFY changed)
    Q_PROPERTY(QString line READ line NOTIFY lineChanged)
    Q_PROPERTY(bool inTitle READ inTitle NOTIFY lineChanged)
    // islandLyricsSize: o tamanho da linha na pílula, em pixels a 100% (mod: LyricsFormat, 112782).
    Q_PROPERTY(double textSize READ textSize NOTIFY changed)
    // islandLyricsWidth: o mais larga que a linha fica (mod: kLyricsMaxWidths, 35357), e se a
    // largura segue cada linha ("Segue a linha") ou fica na da mais larga.
    Q_PROPERTY(int maxWidth READ maxWidth NOTIFY changed)
    Q_PROPERTY(bool widthFollows READ widthFollows NOTIFY changed)
    // islandLyricsColor: 0 a do texto, 1 o destaque do sistema, 2 a própria (ownColor).
    Q_PROPERTY(int colorChoice READ colorChoice NOTIFY changed)
    Q_PROPERTY(QColor ownColor READ ownColor NOTIFY changed)
    // O painel: a música, as linhas ({text, at}), a de agora (-1 antes da primeira) e, sem linhas,
    // o porquê (mod: LyricsPanel::Draw, 56657).
    Q_PROPERTY(QString title READ title NOTIFY changed)
    Q_PROPERTY(QString artist READ artist NOTIFY changed)
    Q_PROPERTY(QVariantList lines READ lines NOTIFY linesChanged)
    Q_PROPERTY(bool synced READ synced NOTIFY changed)
    Q_PROPERTY(int current READ current NOTIFY lineChanged)
    Q_PROPERTY(bool canSeek READ canSeek NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
public:
    explicit LyricsModel(MediaModel *media, QObject *parent = nullptr);

    // Mod: kLyricsRetrySeconds (55956), kLyricsKept (55964), kLyricsAppsKept (56128),
    // kLyricsLead (56397), kLyricsMinSeconds e kLyricsMaxSeconds (55980).
    static constexpr double kRetrySeconds = 60;
    static constexpr int kKept = 12;
    static constexpr int kAppsKept = 12;
    static constexpr double kLead = 0.25;
    static constexpr double kMinSeconds = 45;
    static constexpr double kMaxSeconds = 20 * 60;
    enum Skip { SkipNone, SkipNotSong, SkipApp };

    void setOptions(bool on, int size, int width, int color, int ownColor, bool inTitle, bool icon);
    // A lista dos apps vistos tocando (lyricsApps): "1|<app>" desligado, "0|<app>" ligado, um
    // por linha (mod: ReadAppSwitches, 56207).
    void setApps(const QString &text);
    // Confere a música de agora; um pedido que se perdeu (a fonte ligada depois) vai de novo.
    void refresh();
    // O tempo que passou: uma busca que falhou é tentada de novo depois de um minuto.
    void advanceTime(double seconds);
    // O que a fonte respondeu.
    void answer(const SongLyrics &lyrics);

    // Uma linha do painel: a música vai até ela (mod: LyricsPanel::OnMouseUp, 56741).
    Q_INVOKABLE void seekTo(int line);

    // O artista como é pedido: sem o álbum que alguns apps põem junto ("Artista — Álbum",
    // "Artista • Álbum") e sem o " - Topic" dos canais (mod: LyricsArtist, 56001).
    static QString artistOf(const QString &artist);
    // Por que não procurar: não é música, ou o app está desligado (mod: LyricsSkipFor, 56012).
    static Skip skipFor(const QString &title, const QString &artist, const QString &appName, double duration,
                        bool appOff);
    // A linha cantada em `at` segundos: o índice, -1 antes da primeira (mod: LyricLineAt, 56400).
    static int lineAt(const SongLyrics &lyrics, double at);

    bool wanted() const { return m_on; }
    bool itemShown() const;
    bool iconShown() const { return m_on && m_icon && !m_lyrics.lines.isEmpty(); }
    QString line() const { return m_line; }
    bool inTitle() const;
    double textSize() const { return m_size == 0 ? 11.5 : m_size == 2 ? 15 : 13; }
    int maxWidth() const;
    bool widthFollows() const { return m_width == 0; }
    int colorChoice() const { return m_color; }
    QColor ownColor() const { return QColor::fromRgb(QRgb(m_ownColor & 0xFFFFFF)); }
    QString title() const;
    QString artist() const;
    QVariantList lines() const;
    bool synced() const { return m_lyrics.synced; }
    int current() const { return m_current; }
    bool canSeek() const;
    QString status() const;

signals:
    void changed();
    // A linha de agora mudou (a cada linha da música, não a cada passo do tempo).
    void lineChanged();
    // Outras linhas (outra música, ou a letra que chegou): o painel refaz a lista só então.
    void linesChanged();
    // Pede a letra de uma música.
    void fetchRequested(const LyricsRequest &request);
    // Um app novo na lista: o texto novo de lyricsApps, para guardar.
    void appsChosen(const QString &text);

private:
    struct App {
        QString id;
        bool off = false;
    };
    QString appId() const;
    LyricsRequest request() const;
    bool appOff(const QString &id) const;
    void noteApp(const QString &id);
    void update();
    void follow(bool force = false);

    MediaModel *m_media;
    bool m_on = false;
    int m_size = 1;
    int m_width = 0;
    int m_color = 0;
    int m_ownColor = 0x64D2FF;
    bool m_inTitle = false;
    bool m_icon = false;
    QList<App> m_apps;
    QList<SongLyrics> m_kept; // as últimas músicas, procuradas uma vez cada
    QString m_key;            // a música de agora
    SongLyrics m_lyrics;
    Skip m_skip = SkipNone;
    bool m_searching = false;
    double m_clock = 0;
    double m_failedAt = 0;
    int m_current = -1;
    QString m_line;
};
