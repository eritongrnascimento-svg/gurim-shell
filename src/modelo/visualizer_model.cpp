#include "visualizer_model.h"

#include <QDateTime>

#include <algorithm>
#include <cmath>

namespace {
// Mod 27898-27912: a leitura do som e os quadros; a forma das barras e o balanço de cada uma.
constexpr double kStepSeconds = 1.0 / 30;
constexpr double kFrameSeconds = 1.0 / 60;
constexpr double kShape[VisualizerModel::kBars] = {0.5, 0.73, 0.93, 1.0, 0.93, 0.73, 0.5};
constexpr double kSpeeds[VisualizerModel::kBars] = {4.3, 5.9, 3.7, 6.4, 4.9, 5.3, 4.6};
constexpr int kAppsKept = 12; // mod: kLyricsAppsKept (56128)
} // namespace

VisualizerModel::VisualizerModel(QObject *parent) : QObject(parent)
{
    m_frames.setInterval(16);
    m_frames.setTimerType(Qt::PreciseTimer);
    connect(&m_frames, &QTimer::timeout, this, [this] {
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        step(std::clamp((now - m_frameAt) / 1000.0, 0.0, 0.25));
        m_frameAt = now;
    });
}

void VisualizerModel::setOptions(const VisualizerOptions &options)
{
    if (options == m_options)
        return;
    const bool wasListening = listening();
    m_options = options;
    if (listening() != wasListening) {
        checkPlaying();
        emit listeningChanged();
    }
    emit changed();
}

void VisualizerModel::setMusicLine(bool wanted)
{
    if (wanted == m_musicLine)
        return;
    const bool wasListening = listening();
    m_musicLine = wanted;
    if (listening() != wasListening) {
        checkPlaying();
        emit listeningChanged();
    }
}

void VisualizerModel::setMedia(bool playing, int stream)
{
    m_mediaStream = stream;
    if (playing == m_mediaPlaying)
        return;
    m_mediaPlaying = playing;
    emit changed();
}

void VisualizerModel::setStreams(const QList<SoundStream> &streams) { m_streams = streams; }

void VisualizerModel::setPeaks(double output, const QHash<quint32, double> &streams)
{
    m_output = output;
    m_streamPeaks = streams;
}

QString VisualizerModel::appOf(const SoundStream &stream)
{
    return stream.binary.isEmpty() ? stream.name : stream.binary;
}

void VisualizerModel::setApps(const QString &stored)
{
    QList<App> apps;
    for (const QString &line : stored.split(QLatin1Char('\n')))
        if (line.size() > 2 && line.at(1) == QLatin1Char('|') && apps.size() < kAppsKept)
            apps.append({line.mid(2), line.at(0) == QLatin1Char('1')});
    const bool before = anyChosen();
    m_apps = apps;
    if (anyChosen() != before) {
        m_listHeardAt = -1e9;
        checkPlaying();
        emit changed();
    }
}

bool VisualizerModel::anyChosen() const
{
    return std::any_of(m_apps.begin(), m_apps.end(), [](const App &app) { return !app.off; });
}

// Mod: VizAppsChosen e m_vizListMeters (113653-113673): o mais alto dos apps escolhidos.
double VisualizerModel::chosenPeak() const
{
    double peak = 0;
    for (const SoundStream &stream : m_streams) {
        const QString app = appOf(stream);
        if (std::any_of(m_apps.begin(), m_apps.end(), [&app](const App &a) { return !a.off && a.id == app; }))
            peak = std::max(peak, m_streamPeaks.value(stream.id));
    }
    return peak;
}

void VisualizerModel::advanceTime(double seconds)
{
    m_clock += seconds;
    m_checkIn -= seconds;
    if (m_checkIn > 0)
        return;
    m_checkIn = 1;
    checkPlaying();
}

// Mod: CheckAudioPlaying (113621): algum som na saída, mantido 3 s depois de calar (entre
// músicas); com apps escolhidos, um deles ouvido.
void VisualizerModel::checkPlaying()
{
    const bool wasShown = shown();
    if (!listening()) {
        m_audioPlaying = m_listPlaying = false;
    } else {
        if (m_output > kSilentPeak)
            m_audioHeardAt = m_clock;
        m_audioPlaying = m_clock - m_audioHeardAt < 3;
        if (anyChosen()) {
            if (chosenPeak() > kSilentPeak)
                m_listHeardAt = m_clock;
            m_listPlaying = m_clock - m_listHeardAt < 3;
        } else {
            m_listPlaying = false;
        }
        noteHeardApps();
    }
    if (shown() != wasShown)
        emit changed();
}

// Mod: NoteHeardApps (114055): a cada 5 s com som, pela ilha principal com o visualizador
// ligado, cada app ouvido entra na lista. shortcut: só os apps com som; o mod lista também o
// reprodutor tocando mudo (o dele toca por um som que esta lista já vê).
void VisualizerModel::noteHeardApps()
{
    if (!m_notesApps || !m_audioPlaying || !m_options.on || m_clock < m_heardAppsAt)
        return;
    m_heardAppsAt = m_clock + 5;
    bool listed = false;
    for (const SoundStream &stream : m_streams)
        if (m_streamPeaks.value(stream.id) > kSilentPeak)
            listed = noteApp(appOf(stream)) || listed;
    if (!listed)
        return;
    QString text;
    for (const App &app : std::as_const(m_apps))
        text += (app.off ? QStringLiteral("1|") : QStringLiteral("0|")) + app.id + QLatin1Char('\n');
    emit appsChosen(text);
}

// Mod: NoteVizApp (56278): novo, não escolhido; um já na lista por outro nome não entra de
// novo; cheia, sai o mais velho não escolhido.
bool VisualizerModel::noteApp(const QString &id)
{
    const QString program = id.toLower();
    if (id.isEmpty() || std::any_of(m_apps.begin(), m_apps.end(), [&](const App &app) {
            return app.id == id || app.id.toLower().contains(program);
        }))
        return false;
    if (m_apps.size() >= kAppsKept) {
        const auto off = std::find_if(m_apps.begin(), m_apps.end(), [](const App &app) { return app.off; });
        if (off == m_apps.end())
            return false;
        m_apps.erase(off);
    }
    m_apps.append({id, true});
    return true;
}

bool VisualizerModel::shown() const
{
    return m_options.on && (anyChosen() ? m_listPlaying : m_mediaPlaying || m_audioPlaying);
}

void VisualizerModel::setSeen(bool seen)
{
    if (seen == m_seen)
        return;
    m_seen = seen;
    if (seen) {
        m_readClock = 0;
        m_frameAt = QDateTime::currentMSecsSinceEpoch();
        m_frames.start();
    } else {
        m_frames.stop();
        reset();
    }
    emit runningChanged();
}

void VisualizerModel::reset()
{
    m_levels = {};
    m_targets = {};
    m_history = {};
    m_kick = m_fast = m_slow = 0;
    emit levelsChanged();
}

// Mod: StepVisualizer (113758): o som lido num passo fixo; as barras o seguem a cada quadro,
// no máximo 60 por segundo, subindo rápido e descendo devagar.
void VisualizerModel::step(double seconds)
{
    if (!m_seen)
        return;
    m_time += seconds;
    m_readClock += seconds;
    if (m_readClock >= kStepSeconds) {
        m_readClock = std::fmod(m_readClock, kStepSeconds); // atrasado: uma leitura, não as perdidas
        readSound();
    }
    m_sinceShown += seconds;
    if (m_sinceShown < kFrameSeconds - 1e-9)
        return;
    const double steps = m_sinceShown / kStepSeconds;
    m_sinceShown = 0;
    const bool smooth = m_options.smooth;
    const double up = 1 - std::pow(1 - (smooth ? 0.35 : 0.55), steps);
    const double down = 1 - std::pow(1 - (smooth ? 0.18 : 0.25), steps);
    for (int i = 0; i < kBars; ++i)
        m_levels[i] += (m_targets[i] - m_levels[i]) * (m_targets[i] > m_levels[i] ? up : down);
    emit levelsChanged();
}

// Mod: ReadVisualizerSound (113782): o som do app que toca, senão o de um app escolhido,
// senão o da saída. O nível segue o mais alto dos últimos segundos, vezes a sensibilidade; a
// barra do meio o mostra primeiro e as do lado um pouco depois, como uma onda.
void VisualizerModel::readSound()
{
    double peak = m_mediaStream >= 0 ? m_streamPeaks.value(quint32(m_mediaStream)) : 0;
    if (peak <= kSilentPeak) {
        const double list = chosenPeak();
        peak = list > kSilentPeak ? list : m_output;
    }
    m_loudest = std::max({peak, m_loudest * 0.995, 0.05}); // cai à metade em uns 4 s
    const double gain = m_options.sensitivity / 100.0 / m_loudest;
    const double sound = std::clamp(peak * gain, 0.0, 1.2);
    const bool smooth = m_options.smooth;
    if (smooth) {
        m_fast += (sound - m_fast) * (sound > m_fast ? 0.5 : 0.12);
        m_kick = 0;
    } else {
        m_fast += (sound - m_fast) * (sound > m_fast ? 0.65 : 0.2);
        m_slow += (m_fast - m_slow) * 0.04;
        m_kick *= 0.82;
        if (m_fast > m_slow * 1.25 + 0.05 && m_time - m_beatAt > 0.18) {
            m_beatAt = m_time;
            m_kick = 0.35;
        }
    }
    m_historyAt = (m_historyAt + 1) % kHistory;
    m_history[m_historyAt] = m_fast + m_kick;
    constexpr int middle = kBars / 2;
    for (int i = 0; i < kBars; ++i) {
        const int back = std::abs(i - middle) * kLagReadings;
        const double level = m_history[(m_historyAt + kHistory - back) % kHistory];
        m_phases[i] += kStepSeconds * kSpeeds[i];
        const double sway = 0.6 * std::sin(m_phases[i]) + 0.4 * std::sin(m_phases[i] * 1.618 + i);
        m_targets[i] = std::clamp(level * kShape[i] * (smooth ? 0.85 + 0.15 * sway : 0.8 + 0.25 * sway), 0.0, 1.0);
    }
}
