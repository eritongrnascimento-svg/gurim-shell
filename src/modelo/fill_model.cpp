#include "fill_model.h"

#include <algorithm>

void FillModel::setOptions(const FillOptions &options)
{
    if (options == m_options)
        return;
    const int ring = m_options.ring;
    m_options = options;
    update();
    emit changed(); // o estilo e as cores próprias não passam por update()
    if (ring != options.ring)
        emit ringChanged();
}

void FillModel::setNotchWidth(int place, double width)
{
    if (place < 0 || place > 2 || m_notches[place] == width)
        return;
    m_notches[place] = width;
    emit notchesChanged();
}

void FillModel::setAccent(const QColor &accent)
{
    if (accent == m_accent)
        return;
    m_accent = accent;
    update();
}

void FillModel::setAnimations(int level, int speed)
{
    m_level = level;
    m_speed = std::max(speed, 1);
}

// Mod: UpdateFill, 113157-113166: o estado do download, e g_downloadMovedAt (118963-118965).
void FillModel::setProgress(const ProgressReading &reading)
{
    if (reading == m_reading)
        return;
    if (reading.state != m_reading.state || reading.permille != m_reading.permille)
        m_movedAt = m_now;
    // Mod: g_progressSeenAt (12142-12146): quando o progresso de agora começou.
    if (reading.state == ProgressState::None)
        m_seenAt = 0;
    else if (m_reading.state == ProgressState::None)
        m_seenAt = m_now;
    m_reading = reading;
    update();
}

void FillModel::setCharge(bool battery, double percent, bool charging)
{
    if (battery == m_battery && percent == m_percent && charging == m_charging)
        return;
    const int ring = ringPercent();
    m_battery = battery;
    m_percent = percent;
    m_charging = charging;
    update();
    if (ring != ringPercent())
        emit ringChanged();
}

void FillModel::suppressProgressFor(double seconds)
{
    m_from = m_now + seconds;
    update();
}

void FillModel::advanceTime(double seconds)
{
    m_now += seconds;
    update();
}

void FillModel::setBanner(int place, double morph)
{
    place = std::clamp(place, 0, 2);
    if (m_banners[place] == morph)
        return;
    m_banners[place] = morph;
    emit bannerChanged();
}

void FillModel::endElapsed(double seconds)
{
    if (m_end == 0 || seconds <= m_endFrames)
        return;
    m_endFrames = seconds;
    update();
}

// Mod: FillChoiceRgb (35323): verde, azul, o destaque ou a própria.
QColor FillModel::kindColor(int kind) const
{
    switch (m_options.color[kind]) {
    case 1:
        return QColor(0x0A, 0x84, 0xFF);
    case 2:
        return m_accent;
    case 3:
        return m_options.own[kind];
    default:
        return QColor(0x30, 0xD1, 0x58);
    }
}

void FillModel::update()
{
    bool wanted = false;
    double target = 0;
    QColor color = kindColor(m_reading.copy ? FillCopies : FillDownloads);
    bool unknown = false;
    bool download = false;
    // Mod: TaskbarDownloadState (113130): o navegador parado há 30 s está pausado, até onde dá para
    // saber; e PublishProgress (13147): um progresso novo só vale depois de 5 s, o de cópias já.
    int state = m_reading.state;
    if (state != ProgressState::None && !m_reading.copy && m_now - m_seenAt < kSureSeconds)
        state = ProgressState::None;
    if (state == ProgressState::Normal && m_reading.browsers && m_options.stalled && m_now - m_movedAt >= kStalledSeconds)
        state = ProgressState::Paused;
    if (m_options.download && state != ProgressState::None && m_now >= m_from) {
        wanted = true;
        download = true;
        unknown = state == ProgressState::Indeterminate;
        target = unknown ? 1.0 : m_reading.permille / 1000.0;
        if (state == ProgressState::Error)
            color = QColor::fromRgbF(1.0f, 0.27f, 0.23f);
        else if (state == ProgressState::Paused)
            color = QColor::fromRgbF(1.0f, 0.8f, 0.0f);
    } else if (m_options.charge) {
        // Carregando, e não só na tomada (um limite de carga, como 80%, mantém na tomada sem carregar).
        if (m_battery && m_charging && m_percent < 100) {
            wanted = true;
            target = m_percent / 100.0;
            color = kindColor(FillCharge);
        }
    }
    const int shownState = download ? state : ProgressState::None;
    // Um download que acabou: feito se chegou ao fim, cancelado se não; ainda se vê um instante, e a
    // carga depois dele (mod: 113183-113203).
    if (download) {
        m_end = 0;
    } else if (m_wanted && m_download && m_end == 0) {
        m_end = m_target >= 0.97 && !m_unknown ? 1 : 2;
        m_endAt = m_now;
        m_endFrames = 0;
    }
    if (m_end != 0) {
        const bool done = m_end == 1;
        const double seconds = m_level >= 2 ? 0 : (done ? kDoneSeconds : kCanceledSeconds) * 100.0 / m_speed;
        // O relógio de um décimo de segundo chega a atrasar até um décimo; o dos quadros, não.
        if (std::max(m_now - m_endAt, m_endFrames * 100.0 / m_speed) < seconds) {
            wanted = true;
            download = true;
            target = done ? 1.0 : 0.0;
            color = m_color;
        } else {
            m_end = 0;
        }
    }
    if (shownState != m_shownState)
        m_stateAt = m_now;
    // Desenhado de novo a cada quadro enquanto algo nele se mexe.
    const bool moving = wanted
        && (unknown || state == ProgressState::Normal || m_end != 0 || shownState == ProgressState::Paused
            || (shownState == ProgressState::Error && m_now - m_stateAt < 0.7) || m_options.style != 0);
    const bool same = wanted == m_wanted && target == m_target && moving == m_moving && unknown == m_unknown && color == m_color
        && shownState == m_shownState && download == m_download;
    m_wanted = wanted;
    m_target = target;
    m_moving = moving;
    m_unknown = unknown;
    m_color = color;
    m_shownState = shownState;
    m_download = download;
    if (!same || m_endChanged != m_end) {
        m_endChanged = m_end;
        emit changed();
    }
}
