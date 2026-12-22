#include "dock_motion.h"

#include "spring.h"

#include <algorithm>
#include <cmath>

double dockBounceSequence(double elapsed, int groups, bool *done)
{
    *done = false;
    if (elapsed < 0)
        return 0;
    const int group = int(elapsed / molas::kDockBounceGroupSeconds);
    if (group >= groups) {
        *done = true;
        return 0;
    }
    const double inGroup = elapsed - group * molas::kDockBounceGroupSeconds;
    const int bounce = int(inGroup / molas::kDockBounceSeconds);
    if (bounce >= molas::kDockBouncesPerGroup)
        return 0; // a pausa entre os grupos
    const double phase = (inGroup - bounce * molas::kDockBounceSeconds) / molas::kDockBounceSeconds;
    return (1.0 - 0.18 * bounce) * 4 * phase * (1 - phase);
}

double dockMagnificationBell(double distance)
{
    distance = std::fabs(distance);
    return distance < 1 ? 0.5 + 0.5 * std::cos(M_PI * distance) : 0;
}

DockMotion::DockMotion(QObject *parent)
    : QObject(parent)
{
    // O que muda o alvo põe a dock em movimento de novo.
    connect(this, &DockMotion::layoutChanged, this, &DockMotion::wake);
    connect(this, &DockMotion::mouseChanged, this, &DockMotion::wake);
}

void DockMotion::setKeys(const QStringList &keys)
{
    if (keys == m_keys)
        return;
    m_keys = keys;
    // O que saiu da dock esquece o seu estado; o que ficou segue de onde estava.
    for (auto it = m_states.begin(); it != m_states.end();)
        it = m_keys.contains(it.key()) ? std::next(it) : m_states.erase(it);
    emit layoutChanged();
    emit moved();
}

QVariantList DockMotion::widths() const
{
    QVariantList list;
    for (double width : m_widths)
        list << width;
    return list;
}

void DockMotion::setWidths(const QVariantList &widths)
{
    QList<double> list;
    for (const QVariant &width : widths)
        list << width.toDouble();
    if (list == m_widths)
        return;
    m_widths = list;
    emit layoutChanged();
    emit moved();
}

double DockMotion::restCenter(int index) const
{
    double x = 0;
    for (int i = 0; i < index; ++i)
        x += m_widths.value(i) + m_gap;
    return x + m_widths.value(index) / 2;
}

double DockMotion::restWidth() const
{
    double width = 0;
    for (double w : m_widths)
        width += w;
    return width + m_gap * std::max<qsizetype>(0, m_widths.size() - 1);
}

// O alvo da escala: a onda em volta do mouse. As linhas separadoras não crescem.
double DockMotion::targetScale(int index) const
{
    if (!m_hovering || m_magnification <= 1 || m_range <= 0 || m_keys.value(index).isEmpty())
        return 1;
    return 1 + (m_magnification - 1) * dockMagnificationBell((m_mouseX - restCenter(index)) / m_range);
}

QVariantList DockMotion::scales() const
{
    QVariantList list;
    for (const QString &key : m_keys)
        list << m_states.value(key).scale;
    return list;
}

double DockMotion::grow() const
{
    double grow = 0;
    for (int i = 0; i < m_keys.size(); ++i)
        grow += m_widths.value(i) * (m_states.value(m_keys.at(i)).scale - 1);
    return grow;
}

// Mod: 7104-7107. Cada ícone é empurrado pelos que cresceram antes dele, e a fileira alarga igual
// para os dois lados.
QVariantList DockMotion::centers() const
{
    QVariantList list;
    const double rowGrow = grow();
    double before = 0;
    for (int i = 0; i < m_keys.size(); ++i) {
        const double itemGrow = m_widths.value(i) * (m_states.value(m_keys.at(i)).scale - 1);
        list << restCenter(i) + before + itemGrow / 2 - rowGrow / 2;
        before += itemGrow;
    }
    return list;
}

QVariantList DockMotion::lifts() const
{
    QVariantList list;
    for (const QString &key : m_keys) {
        const State state = m_states.value(key);
        bool done = false;
        list << (state.bounceElapsed < 0 ? 0.0 : dockBounceSequence(state.bounceElapsed, state.bounceGroups, &done));
    }
    return list;
}

QVariantList DockMotion::peeks() const
{
    const double hold = molas::kDockPeekRise + molas::kDockBounceGroupSeconds;
    QVariantList list;
    for (const QString &key : m_keys) {
        const double t = m_states.value(key).peekElapsed;
        if (t < 0)
            list << 0.0;
        else if (t < molas::kDockPeekRise)
            list << easeInOutCubic(t / molas::kDockPeekRise);
        else if (t < hold)
            list << 1.0;
        else
            list << 1 - easeInOutCubic(std::min(1.0, (t - hold) / molas::kDockPeekSink));
    }
    return list;
}

void DockMotion::peek(const QString &key)
{
    if (key.isEmpty() || !m_keys.contains(key))
        return;
    State &state = m_states[key];
    if (state.peekElapsed < 0)
        state.peekElapsed = 0;
    wake();
}

bool DockMotion::settled() const
{
    for (int i = 0; i < m_keys.size(); ++i) {
        const State state = m_states.value(m_keys.at(i));
        if (state.scale != targetScale(i) || state.bounceElapsed >= 0 || state.peekElapsed >= 0)
            return false;
    }
    return true;
}

void DockMotion::wake()
{
    const bool moving = !settled();
    if (moving == m_moving)
        return;
    m_moving = moving;
    emit movingChanged();
}

void DockMotion::advance(double dt)
{
    if (dt <= 0)
        return;
    // Sem animações a ampliação salta para o alvo (mod: 6958).
    const double follow = m_level >= molas::None ? 1.0 : 1 - std::exp(-dt * molas::kDockMagnificationFollow);
    for (int i = 0; i < m_keys.size(); ++i) {
        if (m_keys.at(i).isEmpty())
            continue;
        State &state = m_states[m_keys.at(i)];
        const double target = targetScale(i);
        state.scale += (target - state.scale) * follow;
        if (std::fabs(target - state.scale) < 0.002)
            state.scale = target;
        double step = dt; // o quanto os pulos andam neste quadro
        if (state.peekElapsed >= 0) {
            const double before = state.peekElapsed;
            state.peekElapsed += dt;
            // Já para fora, pula um grupo (no nível "parcial", só espia).
            if (before < molas::kDockPeekRise && state.peekElapsed >= molas::kDockPeekRise && m_level < molas::Partial) {
                state.bounceElapsed = 0;
                state.bounceGroups = 1;
                step = state.peekElapsed - molas::kDockPeekRise; // só o que passou do fim da subida
            }
            if (state.peekElapsed >= molas::kDockPeekRise + molas::kDockBounceGroupSeconds + molas::kDockPeekSink)
                state.peekElapsed = -1;
        }
        if (state.bounceElapsed >= 0) {
            // Os pulos são enfeite: fora do nível "todas", nenhum (mod: BounceOffset, 6446).
            bool done = m_level >= molas::Partial;
            if (!done) {
                state.bounceElapsed += step;
                dockBounceSequence(state.bounceElapsed, state.bounceGroups, &done);
            }
            if (done)
                state.bounceElapsed = -1;
        }
    }
    emit moved();
    wake();
}

void DockMotion::bounce(const QString &key, int groups)
{
    if (key.isEmpty() || !m_keys.contains(key) || groups <= 0 || m_level >= molas::Partial)
        return;
    State &state = m_states[key];
    state.bounceElapsed = 0;
    state.bounceGroups = groups;
    wake();
}

void DockMotion::settle(const QString &key)
{
    const auto state = m_states.find(key);
    if (state == m_states.end() || state->bounceElapsed < 0)
        return;
    state->bounceGroups = std::min(state->bounceGroups, int(state->bounceElapsed / molas::kDockBounceGroupSeconds) + 1);
}
