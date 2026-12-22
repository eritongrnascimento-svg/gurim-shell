// Quando a dock de uma tela está à mostra (decisão 0008; mod: os modos de esconder da barra, 1380-1430,
// e KeepDockShown, 5571): ela se esconde conforme o modo escolhido e as janelas dessa tela, e volta com
// o mouse na borda, enquanto um app clicado abre, ou quando um app pede atenção. Uma por tela: as
// janelas de cada monitor são outras. O tempo entra por advance(), como na ilha; os testes o adiantam.
#pragma once

#include <QObject>

struct DockHideOptions {
    enum When { Never, MouseLeaves, Maximized, WindowOver };
    enum Attention { IconPeeks, DockShows, Nothing };
    int when = WindowOver;
    int showDelay = 0;      // ms com o mouse na borda antes de voltar
    int hideDelay = 400;    // ms depois de o motivo para ficar acabar
    int showDuration = 260; // ms de entrar e de sair
    int hideDuration = 220;
    int revealHeight = 0; // px da borda que traz de volta; 0: automática
    bool fullscreenGuard = true;
    bool keepOpen = true;        // fica enquanto o app clicado abre...
    int keepOpenDuration = 1500; // ...e mais este tanto, em ms
    int attention = IconPeeks;
    bool operator==(const DockHideOptions &) const = default;
};

class DockHiding : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool shown READ shown NOTIFY shownChanged)
    // Algum modo que esconde está escolhido: a área do mouse vai até a borda da tela.
    Q_PROPERTY(bool hides READ hides NOTIFY optionsChanged)
    // "Nunca": a dock reserva a sua faixa, e as janelas maximizadas param acima dela.
    Q_PROPERTY(bool reserves READ reserves NOTIFY optionsChanged)
    Q_PROPERTY(double showSeconds READ showSeconds NOTIFY optionsChanged)
    Q_PROPERTY(double hideSeconds READ hideSeconds NOTIFY optionsChanged)
    Q_PROPERTY(int revealHeight READ revealHeight NOTIFY optionsChanged)
    // Sem a guarda, a dock sobe por cima de uma janela em tela cheia.
    Q_PROPERTY(bool aboveFullscreen READ aboveFullscreen NOTIFY aboveFullscreenChanged)
    // O mouse sobre a dock ou, com ela escondida, na borda que a traz de volta.
    Q_PROPERTY(bool hovered READ hovered WRITE setHovered NOTIFY hoveredChanged)
    // Um menu da dock (ou a grade de apps) está aberto por cima dela: a dock fica.
    Q_PROPERTY(bool held READ held WRITE setHeld NOTIFY heldChanged)
    // Há uma espera correndo: quem desenha mantém o relógio ligado e chama advance().
    Q_PROPERTY(bool waiting READ waiting NOTIFY waitingChanged)

public:
    // O que fazer com um app que pede atenção (attention()).
    enum Asked { Ignore, Bounce, Peek };
    Q_ENUM(Asked)

    using QObject::QObject;

    void setOptions(const DockHideOptions &options);
    // As janelas desta tela: há uma maximizada, uma sobre o lugar da dock, uma em tela cheia.
    void setWindows(bool maximized, bool over, bool fullScreen);
    // Um app clicado na dock ainda não abriu.
    void setLaunching(bool launching);
    void setHovered(bool hovered);
    void setHeld(bool held);
    bool held() const { return m_held; }

    bool shown() const { return m_shown; }
    bool hides() const { return m_options.when != DockHideOptions::Never; }
    bool reserves() const { return m_options.when == DockHideOptions::Never; }
    double showSeconds() const { return m_options.showDuration / 1000.0; }
    double hideSeconds() const { return m_options.hideDuration / 1000.0; }
    // Automática: as duas últimas linhas da tela (mod: EdgeStripPixels, 8856).
    int revealHeight() const { return m_options.revealHeight > 0 ? m_options.revealHeight : 2; }
    bool aboveFullscreen() const { return !m_options.fullscreenGuard && m_fullScreen; }
    bool hovered() const { return m_hovered; }
    bool waiting() const { return m_wait > 0 || m_hold > 0; }

    Q_INVOKABLE void advance(double seconds);
    // Um app pediu atenção: com a dock à mostra o ícone pula; escondida, conforme a opção, o ícone
    // espia, a dock aparece por um instante (e o ícone pula), ou nada.
    Q_INVOKABLE int attention();

signals:
    void shownChanged();
    void optionsChanged();
    void aboveFullscreenChanged();
    void hoveredChanged();
    void heldChanged();
    void waitingChanged();

private:
    bool blocked() const { return m_fullScreen && m_options.fullscreenGuard; }
    bool covered() const;
    void evaluate();
    void setShown(bool shown);

    DockHideOptions m_options;
    bool m_maximized = false, m_over = false, m_fullScreen = false;
    bool m_launching = false, m_hovered = false, m_held = false;
    bool m_shown = true;
    double m_wait = 0;      // s até trocar para m_target
    bool m_target = true;
    double m_hold = 0; // s em que fica à mostra de qualquer jeito (o app abriu há pouco, pediu atenção)
};
