// Substituto da fonte do estado das janelas: janelas simuladas.
#pragma once

#include "fontes/window_state_source.h"

class FakeWindowState : public WindowStateSource {
public:
    bool available() const override { return m_available; }
    QList<WindowInfo> windows() const override { return m_windows; }
    QList<ScreenInfo> screens() const override { return m_screens; }
    ForegroundApp foreground() const override { return m_foreground; }

    void activate(const QString &windowId) override { activated << windowId; }
    QStringList activated; // as janelas que a ilha pediu para trazer à frente
    // A dock (decisão 0008): os apps abertos e o que ela pediu.
    QList<AppWindow> appWindows() const override { return m_appWindows; }
    void minimize(const QString &windowId) override { minimized << windowId; }
    void close(const QString &windowId) override { closed << windowId; }
    QStringList minimized, closed;
    void setAppWindows(const QList<AppWindow> &windows, const QString &activeId = QString())
    {
        m_available = true;
        m_appWindows = windows;
        m_foreground.id = activeId;
        emit changed();
    }

    // O mosaico do KWin (issue 86): o que o script relatou e o que a ilha pediu.
    bool tilingAvailable() const override { return m_tilingOffered; }
    QList<TilingMonitor> tiling() const override { return m_tiling; }
    void setTilingLayout(const QString &screen, const QString &layout) override { requests << "layout " + screen + " " + layout; }
    void setTiling(const QString &screen, bool on) override { requests << QStringLiteral("tiling %1 %2").arg(screen).arg(on); }
    void toggleMonocle(const QString &screen) override { requests << "monocle " + screen; }
    void setTilingAll(bool on) override { requests << QStringLiteral("all %1").arg(on); }
    void openTileEditor() override { requests << "editor"; }
    // Como a fonte real: desligar o que não está ligado não é pedido nenhum.
    void setFocusFollowsMouse(bool on) override
    {
        if (!on && !m_focusFollows)
            return;
        m_focusFollows = on;
        requests << QStringLiteral("focus %1").arg(on);
    }
    QStringList requests; // os pedidos do mosaico, na ordem
    void setTilingMonitors(const QList<TilingMonitor> &monitors, bool offered = true)
    {
        m_available = true;
        m_tilingOffered = offered;
        m_tiling = monitors;
        emit changed();
    }

    // O script respondeu, com estas janelas.
    void set(const QList<WindowInfo> &windows)
    {
        m_available = true;
        m_windows = windows;
        emit changed();
    }
    void setScreens(const QList<ScreenInfo> &screens)
    {
        m_screens = screens;
        emit changed();
    }
    void setForeground(const ForegroundApp &app)
    {
        m_available = true;
        m_foreground = app;
        emit changed();
    }
    // O script parou de responder (o KWin saiu).
    void lose()
    {
        m_available = false;
        m_windows.clear();
        emit changed();
    }

private:
    bool m_available = false;
    QList<WindowInfo> m_windows;
    QList<AppWindow> m_appWindows;
    QList<ScreenInfo> m_screens;
    ForegroundApp m_foreground;
    QList<TilingMonitor> m_tiling;
    bool m_tilingOffered = false;
    bool m_focusFollows = false;
};
