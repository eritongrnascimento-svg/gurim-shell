#include "media_model.h"

#include <QVariantMap>
#include <cmath>

namespace {
constexpr double kNotch = 120;
constexpr double kWheelSeconds = 0.4; // mod: kMediaWheelSeconds
constexpr double kLinger = 1.5;       // mod: kMediaLinger
constexpr double kMusicLineGrace = 3; // mod: kMusicLineGrace

// "3:05", ou "1:02:03" a partir de uma hora.
QString clockText(double seconds)
{
    const qint64 s = qint64(std::max(0.0, seconds));
    const QString rest = QStringLiteral("%1").arg(s % 60, 2, 10, QLatin1Char('0'));
    if (s >= 3600)
        return QStringLiteral("%1:%2:%3").arg(s / 3600).arg((s / 60) % 60, 2, 10, QLatin1Char('0')).arg(rest);
    return QStringLiteral("%1:%2").arg(s / 60).arg(rest);
}
} // namespace

void MediaModel::setState(const MediaState &state)
{
    auto find = [&state](const QString &id) -> const MediaPlayer * {
        for (const MediaPlayer &p : state.players)
            if (p.id == id)
                return &p;
        return nullptr;
    };
    auto wasPlaying = [this](const QString &id) {
        for (const MediaPlayer &p : m_state.players)
            if (p.id == id)
                return p.status == MediaPlayer::Playing;
        return false;
    };
    const bool wasPresent = present();
    const bool wasPlayingNow = playing();
    QStringList recent;
    for (const QString &id : std::as_const(m_recent))
        if (find(id))
            recent << id;
    for (const MediaPlayer &p : state.players) {
        if (!recent.contains(p.id))
            recent << p.id;
        if (p.status == MediaPlayer::Playing && !wasPlaying(p.id)) {
            recent.removeOne(p.id);
            recent.prepend(p.id);
        }
    }
    m_recent = recent;
    if (!m_chosen.isEmpty() && !find(m_chosen))
        m_chosen.clear();
    m_state = state;
    if (present())
        m_linger = 0;
    else if (wasPresent)
        m_linger = kLinger;
    if (playing())
        m_musicGrace = 0;
    else if (wasPlayingNow)
        m_musicGrace = kMusicLineGrace;
    followPosition();
    emit changed();
    emit positionChanged();
}

void MediaModel::setOptions(const MediaOptions &options)
{
    m_options = options;
    emit changed();
}

void MediaModel::setStreams(const QList<SoundStream> &streams)
{
    if (streams == m_streams)
        return;
    m_streams = streams;
    emit changed();
}

const MediaPlayer *MediaModel::current() const
{
    auto find = [this](const QString &id) -> const MediaPlayer * {
        for (const MediaPlayer &p : m_state.players)
            if (p.id == id)
                return &p;
        return nullptr;
    };
    if (!m_chosen.isEmpty())
        return find(m_chosen);
    const MediaPlayer *paused = nullptr, *any = nullptr;
    for (const QString &id : m_recent) {
        const MediaPlayer *p = find(id);
        if (!p)
            continue;
        if (p->status == MediaPlayer::Playing)
            return p;
        if (!paused && p->status == MediaPlayer::Paused)
            paused = p;
        if (!any)
            any = p;
    }
    return paused ? paused : any;
}

// A posição informada vale quando é nova, ou de outro reprodutor; senão a mostrada segue andando.
void MediaModel::followPosition()
{
    const MediaPlayer *p = current();
    if (!p) {
        m_shownId.clear();
        m_position = 0;
        return;
    }
    if (p->id != m_shownId || p->trackId != m_shownTrack || p->positionSerial != m_shownSerial
        || p->position != m_reported) {
        m_shownId = p->id;
        m_shownTrack = p->trackId;
        m_shownSerial = p->positionSerial;
        m_reported = p->position;
        m_position = p->position;
    }
}

void MediaModel::advanceTime(double seconds)
{
    m_clock += seconds;
    if (m_linger > 0) {
        m_linger -= seconds;
        if (m_linger <= 1e-9) {
            m_linger = 0;
            emit changed();
        }
    }
    if (m_musicGrace > 0) {
        m_musicGrace -= seconds;
        if (m_musicGrace <= 1e-9) {
            m_musicGrace = 0;
            emit changed();
        }
    }
    if (!playing())
        return;
    m_position += seconds;
    if (duration() > 0)
        m_position = std::min(m_position, duration());
    emit positionChanged();
}

bool MediaModel::present() const
{
    const MediaPlayer *p = current();
    return p && p->status != MediaPlayer::Stopped;
}

bool MediaModel::playing() const
{
    const MediaPlayer *p = current();
    return p && p->status == MediaPlayer::Playing;
}

QString MediaModel::title() const { return present() ? current()->title : QString(); }
QString MediaModel::artist() const { return present() ? current()->artist : QString(); }
QString MediaModel::artUrl() const { return present() ? current()->artUrl : QString(); }

QString MediaModel::appName() const
{
    const MediaPlayer *p = current();
    if (!p)
        return {};
    return !p->identity.isEmpty() ? p->identity : !p->desktopEntry.isEmpty() ? p->desktopEntry : p->id;
}

QString MediaModel::appIcon() const
{
    const MediaPlayer *p = current();
    return p ? p->desktopEntry : QString();
}

QString MediaModel::appId() const
{
    const MediaPlayer *p = current();
    if (!p)
        return {};
    return !p->desktopEntry.isEmpty() ? p->desktopEntry : !p->identity.isEmpty() ? p->identity : p->id;
}

bool MediaModel::canPrevious() const { return present() && current()->canPrevious; }
bool MediaModel::canNext() const { return present() && current()->canNext; }
bool MediaModel::canPlayPause() const { return current() && current()->canPlayPause; }
bool MediaModel::canSeek() const { return present() && current()->canSeek && duration() > 0; }
double MediaModel::duration() const { return present() ? current()->duration : 0; }

double MediaModel::progress() const
{
    return duration() > 0 ? std::clamp(m_position / duration(), 0.0, 1.0) : 0;
}

QString MediaModel::elapsedText() const
{
    return duration() > 0 ? clockText(std::floor(std::min(m_position, duration()))) : QString();
}

QString MediaModel::remainingText() const
{
    if (duration() <= 0)
        return {};
    return QLatin1Char('-') + clockText(std::floor(duration()) - std::floor(std::min(m_position, duration())));
}

QVariantList MediaModel::players() const
{
    QVariantList list;
    for (const MediaPlayer &p : m_state.players)
        list << QVariantMap{{QStringLiteral("id"), p.id},
                            {QStringLiteral("name"), !p.identity.isEmpty() ? p.identity : p.desktopEntry},
                            {QStringLiteral("icon"), p.desktopEntry},
                            {QStringLiteral("playing"), p.status == MediaPlayer::Playing}};
    return list;
}

int MediaModel::stream() const
{
    const MediaPlayer *p = current();
    if (!p)
        return -1;
    for (const SoundStream &s : m_streams)
        if (p->pid > 0 && s.pid == p->pid)
            return int(s.id);
    // Navegadores tocam de um processo filho: vale também o programa e o nome.
    const QString entry = p->desktopEntry.toLower();
    for (const SoundStream &s : m_streams) {
        const QString binary = s.binary.toLower();
        if (!binary.isEmpty() && (entry == binary || entry.endsWith(QLatin1Char('.') + binary)))
            return int(s.id);
    }
    for (const SoundStream &s : m_streams)
        if (!p->identity.isEmpty() && s.name.compare(p->identity, Qt::CaseInsensitive) == 0)
            return int(s.id);
    return -1;
}

void MediaModel::playPause()
{
    if (canPlayPause())
        emit playPauseRequested(current()->id);
}

void MediaModel::previous()
{
    if (canPrevious())
        emit previousRequested(current()->id);
}

void MediaModel::next()
{
    if (canNext())
        emit nextRequested(current()->id);
}

void MediaModel::seek(double fraction)
{
    if (!canSeek())
        return;
    m_position = std::clamp(fraction, 0.0, 1.0) * duration();
    emit positionRequested(current()->id, m_position);
    emit positionChanged();
}

void MediaModel::raise()
{
    if (current() && current()->canRaise)
        emit raiseRequested(current()->id);
}

void MediaModel::choose(const QString &id)
{
    bool known = id.isEmpty();
    for (const MediaPlayer &p : m_state.players)
        known = known || p.id == id;
    if (!known || id == m_chosen)
        return;
    m_chosen = id;
    followPosition();
    emit changed();
    emit positionChanged();
}

void MediaModel::wheel(double delta)
{
    if (m_wheelAt < 0 || m_clock - m_wheelAt > kWheelSeconds)
        m_wheelDelta = 0;
    m_wheelAt = m_clock;
    m_wheelDelta += delta;
    if (std::abs(m_wheelDelta) >= kNotch && (m_skippedAt < 0 || m_clock - m_skippedAt >= kWheelSeconds)) {
        if (m_wheelDelta < 0)
            next();
        else
            previous();
        m_skippedAt = m_clock;
        m_wheelDelta = 0;
    }
}

void MediaModel::toggleMixer()
{
    m_mixerOpen = !m_mixerOpen;
    emit changed();
}

void MediaModel::collapseMixer()
{
    if (!m_mixerOpen)
        return;
    m_mixerOpen = false;
    emit changed();
}

QColor MediaModel::tone(const QColor &seed, double saturation, double lightness)
{
    const double r = seed.redF(), g = seed.greenF(), b = seed.blueF();
    const double top = std::max({r, g, b});
    const double chroma = top - std::min({r, g, b});
    const double light = top - chroma / 2;
    double hue = 0; // em sextos de volta
    double seedSaturation = 0;
    if (chroma > 0.0001) {
        hue = top == r ? std::fmod((g - b) / chroma + 6, 6.0) : top == g ? (b - r) / chroma + 2 : (r - g) / chroma + 4;
        seedSaturation = chroma / std::max(0.0001, 1 - std::fabs(2 * light - 1));
    }
    const double s = std::min(std::min(seedSaturation, 1.0) * 2, saturation);
    const double l = std::clamp(lightness, 0.0, 1.0);
    const double c = (1 - std::fabs(2 * l - 1)) * s;
    const double x = c * (1 - std::fabs(std::fmod(hue, 2.0) - 1));
    const double parts[6][3] = {{c, x, 0}, {x, c, 0}, {0, c, x}, {0, x, c}, {x, 0, c}, {c, 0, x}};
    const double *p = parts[std::clamp(int(hue), 0, 5)];
    const double m = l - c / 2;
    return QColor::fromRgbF(float(p[0] + m), float(p[1] + m), float(p[2] + m));
}
