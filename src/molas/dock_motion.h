// O movimento da dock (decisão 0008; mod: a onda de ampliação, 6995-7110, e o pulo, 3549-3574 e 6440):
// cada ícone cresce conforme o mouse chega perto, os vizinhos abrem espaço, e um ícone pula quando o
// app abre ou pede atenção. Aqui só as contas, por quadro; quem desenha é Dock.qml (tipo
// "MovimentoDaDock" em QML) e quem diz quando pular é o DockModel.
#pragma once

#include <QHash>
#include <QObject>
#include <QStringList>
#include <QVariant>

namespace molas {
// Mod: kBounceTime, kBounceGroupPause e kBouncesPerGroup (3549-3551): pulos em grupos de três, cada
// um um pouco mais baixo, como no macOS.
inline constexpr double kDockBounceSeconds = 0.42;
inline constexpr double kDockBouncePause = 0.25;
inline constexpr int kDockBouncesPerGroup = 3;
inline constexpr double kDockBounceGroupSeconds = kDockBouncesPerGroup * kDockBounceSeconds + kDockBouncePause;
// O quanto do ícone ele sobe no pulo mais alto (mod: kDockBounce, 5148).
inline constexpr double kDockBounceShare = 0.55;
// A rapidez com que a ampliação segue o mouse (mod: kMagnificationFollow, 5127).
inline constexpr double kDockMagnificationFollow = 18;
// O ícone que espia com a dock escondida: sobe, pula um grupo e desce (mod: kAttentionRiseTime e
// kAttentionSinkTime, 12700).
inline constexpr double kDockPeekRise = 0.28;
inline constexpr double kDockPeekSink = 0.24;
// Grupos de pulos enquanto o app clicado não abre: uns 30 s, e ele para (mod: kLaunchWaitBounceGroups).
inline constexpr int kDockLaunchWaitGroups = 20;
}

// A altura de uma sequência de pulos aos `elapsed` segundos, de 0 (em repouso) a 1 (o mais alto); cada
// pulo é uma parábola. `done` diz que a sequência acabou (mod: BounceSequence, 3560).
double dockBounceSequence(double elapsed, int groups, bool *done);
// O quanto um ícone a `distance` do mouse (em alcances: 1 é a beira da onda) cresce, de 0 a 1 (mod: 7029).
double dockMagnificationBell(double distance);

class DockMotion : public QObject {
    Q_OBJECT
    // Um id por item, na ordem, e a largura de cada um em repouso (os ícones, e as linhas, mais finas).
    Q_PROPERTY(QStringList keys READ keys WRITE setKeys NOTIFY layoutChanged)
    Q_PROPERTY(QVariantList widths READ widths WRITE setWidths NOTIFY layoutChanged)
    Q_PROPERTY(double gap MEMBER m_gap NOTIFY layoutChanged)
    // O ícone sob o mouse fica `magnification` vezes maior (1: sem ampliação); `range`: o alcance em px.
    Q_PROPERTY(double magnification MEMBER m_magnification NOTIFY layoutChanged)
    Q_PROPERTY(double range MEMBER m_range NOTIFY layoutChanged)
    // Onde o mouse está, contado da beira esquerda da fileira em repouso; `hovering` falso: fora da dock.
    Q_PROPERTY(double mouseX MEMBER m_mouseX NOTIFY mouseChanged)
    Q_PROPERTY(bool hovering MEMBER m_hovering NOTIFY mouseChanged)
    Q_PROPERTY(int level MEMBER m_level NOTIFY layoutChanged) // molas::Level
    // Por item, na ordem: a escala, o meio (da beira esquerda da fileira em repouso; os vizinhos se
    // afastam, e a fileira alarga para os dois lados) e o quanto ele está no ar (0 a 1).
    Q_PROPERTY(QVariantList scales READ scales NOTIFY moved)
    Q_PROPERTY(QVariantList centers READ centers NOTIFY moved)
    Q_PROPERTY(QVariantList lifts READ lifts NOTIFY moved)
    // O quanto cada item está para fora de uma dock escondida, espiando (0 a 1).
    Q_PROPERTY(QVariantList peeks READ peeks NOTIFY moved)
    // O quanto a fileira está mais larga que em repouso.
    Q_PROPERTY(double grow READ grow NOTIFY moved)
    Q_PROPERTY(double restWidth READ restWidth NOTIFY layoutChanged)
    Q_PROPERTY(bool moving READ moving NOTIFY movingChanged)

public:
    explicit DockMotion(QObject *parent = nullptr);

    QStringList keys() const { return m_keys; }
    void setKeys(const QStringList &keys);
    QVariantList widths() const;
    void setWidths(const QVariantList &widths);

    QVariantList scales() const;
    QVariantList centers() const;
    QVariantList lifts() const;
    QVariantList peeks() const;
    double grow() const;
    double restWidth() const;
    bool moving() const { return m_moving; }

    // Um quadro: `dt` segundos, já na velocidade das animações.
    Q_INVOKABLE void advance(double dt);
    // O item `key` pula `groups` grupos de três pulos, a partir de agora.
    Q_INVOKABLE void bounce(const QString &key, int groups);
    // O item `key` espia de uma dock escondida: sobe, pula um grupo e desce.
    Q_INVOKABLE void peek(const QString &key);
    // O app que pulava à espera abriu: o grupo em curso é o último (mod: 5556).
    Q_INVOKABLE void settle(const QString &key);

signals:
    void layoutChanged();
    void mouseChanged();
    void moved();
    void movingChanged();

private:
    struct State {
        double scale = 1;
        double bounceElapsed = -1; // < 0: parado
        int bounceGroups = 0;
        double peekElapsed = -1; // < 0: não espia
    };
    double restCenter(int index) const;
    double targetScale(int index) const;
    bool settled() const;
    void wake();

    QStringList m_keys;
    QList<double> m_widths;
    double m_gap = 0;
    double m_magnification = 1;
    double m_range = 150;
    double m_mouseX = 0;
    bool m_hovering = false;
    int m_level = 0;
    QHash<QString, State> m_states;
    bool m_moving = false;
};
