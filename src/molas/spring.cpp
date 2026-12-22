#include "spring.h"

#include <algorithm>
#include <cmath>

bool springTowards(double &value, double &velocity, double target, double seconds, double dt,
                   double damping, int level)
{
    if (level >= molas::None) {
        const bool jumped = value != target || velocity != 0;
        value = target;
        velocity = 0;
        return jumped;
    }
    if (level == molas::Partial)
        damping = std::max(damping, 1.0);
    const double omega = 8.0 / seconds;
    constexpr double kStep = 1.0 / 480;
    for (double remaining = dt; remaining > 0; remaining -= kStep) {
        const double h = std::min(remaining, kStep);
        const double acceleration =
            omega * omega * (target - value) - 2 * damping * omega * velocity;
        velocity += acceleration * h;
        value += velocity * h;
    }
    if (std::fabs(target - value) < 0.001 && std::fabs(velocity) < 0.01) {
        value = target;
        velocity = 0;
        return false;
    }
    return true;
}

double springOut(double t, double damping)
{
    const double omega = 5.2 / damping; // assenta no tempo dado
    if (damping >= 1)
        return 1 - std::exp(-omega * t) * (1 + omega * t);
    const double dampedOmega = omega * std::sqrt(1 - damping * damping);
    return 1 - std::exp(-damping * omega * t)
                   * (std::cos(dampedOmega * t) + damping * omega / dampedOmega * std::sin(dampedOmega * t));
}

double easeInOutCubic(double t)
{
    const double u = -2 * t + 2;
    return t < 0.5 ? 4 * t * t * t : 1 - u * u * u / 2;
}

void Spring::setValue(double value)
{
    m_value = value;
    m_velocity = 0;
    emit changed();
}

void Spring::setTarget(double target)
{
    m_target = target;
    emit changed();
}

void Spring::advance(double dt)
{
    if (!moving())
        return;
    springTowards(m_value, m_velocity, m_target, m_seconds, dt, m_damping, m_level);
    emit changed();
}

FrameClock::FrameClock(QObject *parent)
    : QObject(parent)
{
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        const double seconds = m_since.nsecsElapsed() / 1e9;
        m_since.start();
        emit frame(tick(seconds));
    });
}

void FrameClock::setLimit(int limit)
{
    if (limit == m_limit)
        return;
    m_limit = limit;
    restart();
    emit changed();
}

void FrameClock::setRunning(bool running)
{
    if (running == m_running)
        return;
    m_running = running;
    restart();
    emit changed();
}

void FrameClock::restart()
{
    if (!m_running || m_limit <= 0) {
        m_timer.stop();
        return;
    }
    // Para cima: 30 por segundo dá 34 ms, nunca mais que o limite.
    m_timer.start(int(std::ceil(1000.0 / m_limit)));
    m_since.start();
}

double FrameClock::tick(double frameTime) const
{
    const double longest = std::max(0.025, m_limit > 0 ? 1.5 / m_limit : 0.0);
    return std::min(frameTime, longest);
}
