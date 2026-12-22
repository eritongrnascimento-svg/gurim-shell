#include "sound_model.h"

#include <QVariantMap>
#include <cmath>
#include <utility>

namespace {
QString percent(double volume)
{
    return QString::number(std::lround(volume * 100)) + QLatin1Char('%');
}
}

void SoundModel::setState(const SoundState &state)
{
    if (state == m_state)
        return;
    m_state = state;
    emit changed();
}

void SoundModel::setItemWanted(bool on)
{
    if (on == m_itemWanted)
        return;
    m_itemWanted = on;
    emit changed();
}

void SoundModel::setPercentWanted(bool on)
{
    if (on == m_percentWanted)
        return;
    m_percentWanted = on;
    emit changed();
}

void SoundModel::setMicrophoneWanted(bool on)
{
    if (on == m_microphoneWanted)
        return;
    m_microphoneWanted = on;
    emit changed();
}

void SoundModel::toggleMicrophone()
{
    if (m_state.microphone)
        emit microphoneMutedRequested(!m_state.microphoneMuted);
}

QString SoundModel::percentText() const
{
    return m_state.available ? percent(m_state.volume) : QString();
}

int SoundModel::level() const
{
    if (m_state.muted)
        return -1;
    if (m_state.volume <= 0.001)
        return 0;
    return qBound(1, int(m_state.volume * 3) + 1, 3);
}

QVariantList SoundModel::outputs() const
{
    QVariantList list;
    for (const SoundOutput &output : m_state.outputs)
        list << QVariantMap{{QStringLiteral("id"), output.id},
                            {QStringLiteral("name"), output.name},
                            {QStringLiteral("isDefault"), output.isDefault},
                            {QStringLiteral("glyph"), output.glyph}};
    return list;
}

QVariantList SoundModel::inputs() const
{
    QVariantList list;
    for (const SoundOutput &input : m_state.inputs)
        list << QVariantMap{{QStringLiteral("id"), input.id},
                            {QStringLiteral("name"), input.name},
                            {QStringLiteral("isDefault"), input.isDefault},
                            {QStringLiteral("glyph"), input.glyph}};
    return list;
}

QVariantList SoundModel::streams() const
{
    QVariantList list;
    for (const SoundStream &stream : m_state.streams)
        list << QVariantMap{{QStringLiteral("id"), stream.id},
                            {QStringLiteral("name"), stream.name},
                            {QStringLiteral("icon"), stream.icon},
                            {QStringLiteral("volume"), stream.volume},
                            {QStringLiteral("muted"), stream.muted},
                            {QStringLiteral("percentText"), percent(stream.volume)}};
    return list;
}

void SoundModel::wheel(double delta, bool shift)
{
    if (!m_state.available || delta == 0)
        return;
    if (shift) {
        if ((m_wheelRest > 0) != (delta > 0))
            m_wheelRest = 0;
        m_wheelRest += delta;
        if (std::abs(m_wheelRest) < 120)
            return;
        const int direction = m_wheelRest < 0 ? 1 : -1;
        m_wheelRest = 0;
        stepOutput(direction);
        return;
    }
    const double wanted = m_state.volume + 0.02 * delta / 120;
    if (wanted > 0 && m_state.muted)
        emit mutedRequested(false);
    changeVolume(wanted);
    // Mod: 120030-120035, só sem a porcentagem ao lado; o nível é o de changeVolume.
    if (!m_percentWanted)
        emit volumeBubble(percent(qBound(0.0, wanted, qMax(1.0, m_state.volume))));
}

// Mod: StepShiftChoice (111761). A partir do mostrado, ou do em uso, dando a volta.
void SoundModel::stepOutput(int direction)
{
    if (m_stepIndex < 0)
        m_stepOutputs = m_state.outputs;
    const int count = int(m_stepOutputs.size());
    if (count == 0)
        return;
    int current = -1;
    for (int i = 0; i < count; ++i)
        if (m_stepOutputs.at(i).isDefault)
            current = i;
    const int from = m_stepIndex >= 0 ? m_stepIndex : current;
    m_stepIndex = from < 0 ? (direction > 0 ? 0 : count - 1) : (from + direction + count) % count;
    m_stepSeconds = 0;
    emit outputBubble(m_stepOutputs.at(m_stepIndex).name);
}

// Mod: ApplyShiftChoice (111803), ao soltar o Shift. Sem o estado das teclas (o Shift veio
// só no evento da roda), vale depois de uma pausa na roda, como a dos perfis.
void SoundModel::advanceOutputStep(double seconds, bool shiftHeld)
{
    if (m_stepIndex < 0)
        return;
    m_stepSeconds += seconds;
    if (shiftHeld) {
        m_stepShiftHeld = true;
        return;
    }
    if (m_stepShiftHeld || m_stepSeconds >= 0.8 - 1e-9) {
        m_stepShiftHeld = false;
        const SoundOutput chosen = m_stepOutputs.value(std::exchange(m_stepIndex, -1));
        m_stepOutputs.clear();
        emit outputBubble(QStringLiteral("✓ ") + chosen.name);
        chooseOutput(chosen.id);
    }
}

void SoundModel::toggleMute()
{
    if (m_state.available)
        emit mutedRequested(!m_state.muted);
}

void SoundModel::changeVolume(double volume)
{
    if (!m_state.available)
        return;
    // Até 100%. Um volume que já passa disso (o servidor permite) não é puxado para baixo
    // por um pedido de aumentar.
    volume = qBound(0.0, volume, qMax(1.0, m_state.volume));
    if (!qFuzzyCompare(volume + 1, m_state.volume + 1))
        emit volumeRequested(volume);
}

void SoundModel::chooseOutput(const QString &id)
{
    for (const SoundOutput &output : m_state.outputs)
        if (output.id == id && !output.isDefault)
            emit defaultOutputRequested(id);
}

void SoundModel::chooseInput(const QString &id)
{
    for (const SoundOutput &input : m_state.inputs)
        if (input.id == id && !input.isDefault)
            emit defaultInputRequested(id);
}

void SoundModel::changeStreamVolume(quint32 stream, double volume)
{
    for (const SoundStream &s : m_state.streams)
        if (s.id == stream && !qFuzzyCompare(qBound(0.0, volume, 1.0) + 1, s.volume + 1))
            emit streamVolumeRequested(stream, qBound(0.0, volume, 1.0));
}

void SoundModel::toggleStreamMute(quint32 stream)
{
    for (const SoundStream &s : m_state.streams)
        if (s.id == stream)
            emit streamMutedRequested(stream, !s.muted);
}
