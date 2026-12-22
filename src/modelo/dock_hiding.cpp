#include "dock_hiding.h"

#include "molas/dock_motion.h"

#include <algorithm>

void DockHiding::setOptions(const DockHideOptions &options)
{
    if (options == m_options)
        return;
    const bool above = aboveFullscreen();
    m_options = options;
    emit optionsChanged();
    if (above != aboveFullscreen())
        emit aboveFullscreenChanged();
    evaluate();
}

void DockHiding::setWindows(bool maximized, bool over, bool fullScreen)
{
    if (maximized == m_maximized && over == m_over && fullScreen == m_fullScreen)
        return;
    const bool above = aboveFullscreen();
    m_maximized = maximized;
    m_over = over;
    m_fullScreen = fullScreen;
    if (above != aboveFullscreen())
        emit aboveFullscreenChanged();
    evaluate();
}

void DockHiding::setLaunching(bool launching)
{
    if (launching == m_launching)
        return;
    m_launching = launching;
    // O app abriu: a dock ainda fica o tempo escolhido (mod: KeepDockShown, 5571).
    if (!launching && m_options.keepOpen && m_shown)
        m_hold = std::max(m_hold, m_options.keepOpenDuration / 1000.0);
    evaluate();
}

void DockHiding::setHovered(bool hovered)
{
    if (hovered == m_hovered)
        return;
    m_hovered = hovered;
    emit hoveredChanged();
    evaluate();
}

void DockHiding::setHeld(bool held)
{
    if (held == m_held)
        return;
    m_held = held;
    emit heldChanged();
    evaluate();
}

bool DockHiding::covered() const
{
    switch (m_options.when) {
    case DockHideOptions::MouseLeaves: return true;
    case DockHideOptions::Maximized: return m_maximized;
    case DockHideOptions::WindowOver: return m_over;
    default: return false;
    }
}

void DockHiding::evaluate()
{
    const bool was = waiting();
    const bool kept = (m_options.keepOpen && m_launching) || m_hold > 0 || m_held;
    const bool want = !blocked() && (!covered() || m_hovered || kept);
    if (want == m_shown) {
        m_wait = 0;
    } else if (m_wait <= 0 || m_target != want) {
        // Só o mouse na borda espera para mostrar; a tela cheia esconde na hora.
        const int delay = want ? (kept || !covered() ? 0 : m_options.showDelay) : (blocked() ? 0 : m_options.hideDelay);
        m_target = want;
        m_wait = delay / 1000.0;
        if (delay <= 0)
            setShown(want);
    }
    if (was != waiting())
        emit waitingChanged();
}

void DockHiding::setShown(bool shown)
{
    m_wait = 0;
    if (shown == m_shown)
        return;
    m_shown = shown;
    emit shownChanged();
}

void DockHiding::advance(double seconds)
{
    if (seconds <= 0 || !waiting())
        return;
    const bool was = waiting();
    if (m_hold > 0)
        m_hold = std::max(0.0, m_hold - seconds);
    if (m_wait > 0) {
        m_wait -= seconds;
        if (m_wait <= 0)
            setShown(m_target);
    }
    evaluate();
    if (was != waiting())
        emit waitingChanged();
}

int DockHiding::attention()
{
    if (blocked())
        return Ignore; // nada incomoda a tela cheia (mod: 14483)
    if (m_shown && m_wait <= 0)
        return Bounce;
    switch (m_options.attention) {
    case DockHideOptions::IconPeeks: return Peek;
    case DockHideOptions::DockShows: {
        // Por um instante: os três pulos e um pouco mais (mod: kAttentionShowWindow, 9492).
        const bool was = waiting();
        m_hold = std::max(m_hold, molas::kDockBounceGroupSeconds + 1.0);
        evaluate();
        if (was != waiting())
            emit waitingChanged();
        return Bounce;
    }
    default: return Ignore;
    }
}
