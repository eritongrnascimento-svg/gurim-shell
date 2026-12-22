// Molas: a função de mola do mod e as constantes de animação da especificação.
// Toda animação da ilha passa por aqui.
#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>

namespace molas {
// Abrir quica um pouco; fechar não.
inline constexpr double kBounceDamping = 0.72;
inline constexpr double kOpenSeconds = 0.42;
inline constexpr double kCloseSeconds = 0.26;
// Um painel saindo da pílula: para os lados logo, para baixo um instante depois, sem passar
// do tamanho; fecha pelo mesmo caminho (mod: linhas 27692 a 27702).
inline constexpr double kPanelWidthSeconds = 0.55;
inline constexpr double kPanelHeightSeconds = 0.65;
inline constexpr double kPanelHeightDelay = 0.05;
inline constexpr double kPanelCloseSeconds = 0.42;
// Quanto o painel precisa ter descido para o conteúdo aparecer.
inline constexpr double kPanelContentsFrom = 0.45;

// O nível das animações (mod: 2937-2962): todas; parciais, sem quique e com as decorações
// na hora; nenhuma, tudo salta para o alvo.
enum Level { All = 0, Partial = 1, None = 2 };
}

// Avança `value` em direção a `target` por `dt` segundos. Devolve se ainda está em movimento;
// sem animações, salta e avisa do salto uma vez (o que depende dela também vai ao alvo).
bool springTowards(double &value, double &velocity, double target, double seconds, double dt,
                   double damping = 1.0, int level = molas::All);

// A mola com hora marcada do mod (SpringOut, 8680-8688): de 0 a 1 enquanto `t` vai de 0 a 1,
// passando um pouco do alvo; com amortecimento 1 (as animações parciais), sem passar.
double springOut(double t, double damping = 0.78);
// Mod: EaseInOutCubic, 8690-8693.
double easeInOutCubic(double t);

// Uma mola para o desenho (tipo "Mola" em QML). Quem a avança é o relógio de quadros.
class Spring : public QObject {
    Q_OBJECT
    Q_PROPERTY(double value READ value WRITE setValue NOTIFY changed)
    Q_PROPERTY(double target READ target WRITE setTarget NOTIFY changed)
    Q_PROPERTY(double seconds MEMBER m_seconds)
    Q_PROPERTY(double damping MEMBER m_damping)
    Q_PROPERTY(int level MEMBER m_level) // molas::Level
    Q_PROPERTY(bool moving READ moving NOTIFY changed)
    Q_PROPERTY(double openSeconds MEMBER openSeconds CONSTANT)
    Q_PROPERTY(double closeSeconds MEMBER closeSeconds CONSTANT)
    Q_PROPERTY(double bounceDamping MEMBER bounceDamping CONSTANT)
    Q_PROPERTY(double panelWidthSeconds MEMBER panelWidthSeconds CONSTANT)
    Q_PROPERTY(double panelHeightSeconds MEMBER panelHeightSeconds CONSTANT)
    Q_PROPERTY(double panelHeightDelay MEMBER panelHeightDelay CONSTANT)
    Q_PROPERTY(double panelCloseSeconds MEMBER panelCloseSeconds CONSTANT)
    Q_PROPERTY(double panelContentsFrom MEMBER panelContentsFrom CONSTANT)
public:
    using QObject::QObject;

    double value() const { return m_value; }
    void setValue(double value); // salta, sem animar
    double target() const { return m_target; }
    void setTarget(double target);
    bool moving() const { return m_value != m_target || m_velocity != 0; }

    Q_INVOKABLE void advance(double dt);

signals:
    void changed();

private:
    static constexpr double openSeconds = molas::kOpenSeconds;
    static constexpr double closeSeconds = molas::kCloseSeconds;
    static constexpr double bounceDamping = molas::kBounceDamping;
    static constexpr double panelWidthSeconds = molas::kPanelWidthSeconds;
    static constexpr double panelHeightSeconds = molas::kPanelHeightSeconds;
    static constexpr double panelHeightDelay = molas::kPanelHeightDelay;
    static constexpr double panelCloseSeconds = molas::kPanelCloseSeconds;
    static constexpr double panelContentsFrom = molas::kPanelContentsFrom;

    double m_value = 0;
    double m_velocity = 0;
    double m_target = 0;
    double m_seconds = molas::kOpenSeconds;
    double m_damping = 1.0;
    int m_level = molas::All;
};

// O relógio de quadros (tipo "RelogioDeQuadros" em QML): diz quanto tempo as animações avançam
// a cada quadro. Um quadro atrasado não as faz saltar (mod: 112076-112086). No ritmo da tela,
// quem chama `tick` é a FrameAnimation, a cada quadro da tela; com um limite de quadros, é o
// próprio relógio, enquanto `running`, no máximo `limit` vezes por segundo (sinal `frame`).
// O mod pula os quadros que chegam antes da hora (6618-6625); aqui uma FrameAnimation rodando
// faz a janela preparar um quadro a cada quadro da tela, mesmo pulando, então ela fica parada.
class FrameClock : public QObject {
    Q_OBJECT
    // Quadros por segundo; 0, o ritmo da tela.
    Q_PROPERTY(int limit READ limit WRITE setLimit NOTIFY changed)
    Q_PROPERTY(bool running READ running WRITE setRunning NOTIFY changed)
public:
    explicit FrameClock(QObject *parent = nullptr);

    int limit() const { return m_limit; }
    void setLimit(int limit);
    bool running() const { return m_running; }
    void setRunning(bool running);

    // Os segundos a avançar num quadro que levou `frameTime`.
    Q_INVOKABLE double tick(double frameTime) const;

signals:
    void changed();
    void frame(double seconds);

private:
    void restart();

    int m_limit = 0;
    bool m_running = false;
    QTimer m_timer;
    QElapsedTimer m_since;
};
