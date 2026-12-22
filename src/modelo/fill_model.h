// A pílula enchendo como uma barra de carregamento (mod: UpdateFill, 113144, e DrawFill, 113349):
// o progresso dos trabalhos (downloads, cópias) ou, num notebook, a carga da bateria enquanto
// carrega, na cor escolhida (FillColorRgb, 35338), com o fim de um download (feito: brilha com um
// visto; cancelado: escorre de volta). O desenho está em desenho/Preenchimento.qml; aqui só a
// decisão. O tempo vem de advanceTime, como o dos outros modelos.
#pragma once

#include <QColor>
#include <algorithm>
#include <cmath>
#include <QObject>
#include <QVariantList>

// O que o mod conta em TBPF_* (13044-13048 e 12981-12984): nenhum, sem valor, normal, erro, pausado.
namespace ProgressState {
inline constexpr int None = 0;
inline constexpr int Indeterminate = 1;
inline constexpr int Normal = 2;
inline constexpr int Error = 4;
inline constexpr int Paused = 8;
}

// O progresso que as fontes dizem, já somado (mod: PublishProgress, 13056): o pior estado, o menor
// valor em milésimos, se são só cópias de arquivos (13136) e se são só navegadores (13137).
struct ProgressReading {
    int state = ProgressState::None;
    int permille = 0;
    bool copy = false;
    bool browsers = false;
    bool operator==(const ProgressReading &) const = default;
};

// O que se enche e com que cor (mod: kFillDownloads, kFillCopies, kFillCharge, 35317-35319).
enum FillKind { FillDownloads = 0, FillCopies = 1, FillCharge = 2 };

struct FillOptions {
    bool download = false;  // islandDownloadFill
    bool charge = false;    // islandChargeFill
    bool stalled = true;    // islandDownloadStalled
    int ring = 0;           // islandBatteryRing: 0 desligado, 1 no entalhe da bateria ou na pílula, 2 em todos (mod: 41953)
    int style = 1;          // islandFillStyle: 0 simples, 1 onda líquida, 2 brilho e partículas
    int color[3] = {0, 0, 0}; // islandFillColor, ...CopyColor, ...ChargeColor: 0 verde, 1 azul, 2 destaque, 3 própria
    QColor own[3] = {QColor(0x30D158), QColor(0x30D158), QColor(0x30D158)};
    bool operator==(const FillOptions &) const = default;
};

class FillModel : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool wanted READ wanted NOTIFY changed)
    Q_PROPERTY(double target READ target NOTIFY changed)
    Q_PROPERTY(bool unknown READ unknown NOTIFY changed)
    Q_PROPERTY(QColor color READ color NOTIFY changed)
    // O estado que se vê (ProgressState); em download: nenhum quando é a carga da bateria.
    Q_PROPERTY(int state READ state NOTIFY changed)
    // 0 nenhum, 1 feito, 2 cancelado (mod: kFillEndNone, kFillEndDone, kFillEndCanceled, 35582).
    Q_PROPERTY(int end READ end NOTIFY changed)
    Q_PROPERTY(int style READ style NOTIFY changed)
    Q_PROPERTY(bool download READ download NOTIFY changed)
    Q_PROPERTY(bool moving READ moving NOTIFY changed)
    // O anel com a carga da bateria (mod: islandBatteryRing, 41953; UpdateRingPercent, 113250): a
    // opção e a carga em por cento inteiro (-1: o computador não tem bateria; mod: BatteryPercentNow, 42715).
    Q_PROPERTY(int ring READ ring NOTIFY ringChanged)
    Q_PROPERTY(int ringPercent READ ringPercent NOTIFY ringChanged)
    // A largura de cada entalhe (esquerda, meio, direita; 0: não está): a barra corre por todos como uma só.
    Q_PROPERTY(QVariantList notchWidths READ notchWidths NOTIFY notchesChanged)
    // O aviso saindo da pílula (mod: BannerMorph, 75456; vai de -0,05 a 1,08) e o que sobra do
    // preenchimento e do anel com ele à mostra: `1 - banner * 3`, de 0 a 1 (mod: 108527, 108784, 108790).
    Q_PROPERTY(double banner READ banner NOTIFY bannerChanged)
    Q_PROPERTY(double bannerLeft READ bannerLeft NOTIFY bannerChanged)
public:
    using QObject::QObject;

    // Mod: kDownloadStalledSeconds (5815), kProgressSureSeconds (12959), kFillDoneSeconds e
    // kFillCanceledSeconds (35585-35586).
    static constexpr double kStalledSeconds = 30;
    static constexpr double kSureSeconds = 5;
    static constexpr double kDoneSeconds = 1.3;
    static constexpr double kCanceledSeconds = 0.9;
    // Mod: kBootProgressSeconds (5818).
    static constexpr double kBootSeconds = 30;

    bool wanted() const { return m_wanted; }
    double target() const { return m_target; }
    bool unknown() const { return m_unknown; }
    QColor color() const { return m_color; }
    int state() const { return m_shownState; }
    int end() const { return m_end; }
    int style() const { return m_options.style; }
    bool download() const { return m_download; }
    int ring() const { return m_options.ring; }
    int ringPercent() const { return m_battery ? std::clamp(int(std::lround(m_percent)), 0, 100) : -1; }
    bool moving() const { return m_moving; }
    double banner() const { return std::max({m_banners[0], m_banners[1], m_banners[2]}); }
    double bannerLeft() const { return 1 - std::clamp(banner() * 3, 0.0, 1.0); }
    // Alguma das duas opções de encher ligada (a fonte só olha com a primeira).
    bool downloadWanted() const { return m_options.download; }
    const FillOptions &options() const { return m_options; }

    QVariantList notchWidths() const { return {m_notches[0], m_notches[1], m_notches[2]}; }
    Q_INVOKABLE void setNotchWidth(int place, double width);
    // Quanto o aviso de cada superfície de painéis (uma por entalhe) já saiu da pílula; vale o maior.
    Q_INVOKABLE void setBanner(int place, double morph);
    // O fim (feito ou cancelado) anda no relógio dos quadros do desenho, não só no de um décimo de
    // segundo (mod: UpdateFill roda a cada quadro enquanto há um fim, 112288): `seconds` é o tempo do
    // desenho desde que o fim começou, na velocidade das animações; vale o maior que chegar.
    Q_INVOKABLE void endElapsed(double seconds);
    void setOptions(const FillOptions &options);
    // O destaque do Plasma, a cor "Destaque do Windows" do mod (FillChoiceRgb, 35327).
    void setAccent(const QColor &accent);
    // As animações (mod: AnimationSeconds, 2956): o nível e a velocidade em por cento.
    void setAnimations(int level, int speed);
    void setProgress(const ProgressReading &reading);
    // A carga e se carrega de fato (mod: 113169-113172: não só ligada na tomada).
    void setCharge(bool battery, double percent, bool charging);
    // Logo depois de ligar o computador, apps que se restauram dizem um progresso que não têm: nenhum
    // enche a pílula até então (mod: g_progressFrom, 120201-120203).
    void suppressProgressFor(double seconds);
    void advanceTime(double seconds);

signals:
    void changed();
    void notchesChanged();
    void ringChanged();
    void bannerChanged();

private:
    void update();
    QColor kindColor(int kind) const;

    FillOptions m_options;
    QColor m_accent{0x0A, 0x85, 0xFF};
    int m_level = 0;
    int m_speed = 125;
    ProgressReading m_reading;
    double m_now = 0;
    double m_movedAt = 0;
    double m_seenAt = 0;
    double m_stateAt = 0;
    int m_endChanged = 0;
    double m_from = 0;
    bool m_battery = false;
    double m_percent = 0;
    bool m_charging = false;

    bool m_wanted = false;
    double m_target = 0;
    bool m_unknown = false;
    QColor m_color{0x30D158};
    int m_shownState = ProgressState::None;
    int m_end = 0;
    double m_endAt = 0;
    double m_endFrames = 0;
    double m_banners[3] = {0, 0, 0};
    bool m_download = false;
    bool m_moving = false;
    double m_notches[3] = {0, 0, 0};
};
