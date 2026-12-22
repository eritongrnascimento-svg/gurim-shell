// Leva o estado das janelas ao modelo da ilha: no monitor da ilha, há janela maximizada,
// janela sobre a pílula, tela cheia? Usado pelo aplicativo e pelos testes.
#pragma once

#include "catalogo/options_catalog.h"
#include "fontes/app_icon_color.h"
#include "fontes/window_state_source.h"
#include "modelo/island_model.h"

#include <QCoreApplication>

#include <algorithm>

// Onde a superfície da ilha é medida na tela `screen`: a área que os painéis do Plasma deixam
// livre (`inUsableArea`: estilos Ilha e Fixo), quando o script do KWin a informou; senão a tela
// inteira. `own`: a faixa que a própria ilha reserva (Fixo), que a área livre do KWin já desconta
// e volta para ela (mod: ReservedInsets).
inline QRect islandArea(const WindowStateSource &source, const QRect &screen, bool inUsableArea,
                        const QMargins &own = {})
{
    if (inUsableArea && source.available())
        for (const ScreenInfo &info : source.screens())
            if (info.geometry == screen && info.usable.isValid())
                return info.usable.marginsAdded(own) & screen;
    return screen;
}

// Quanto a área `area` fica para dentro da tela `screen`, nos eixos em que a ilha se ancora
// (`anchors`, SurfaceScene::Edge). Por cima das zonas (Fixo), o compositor conta as margens da
// borda da tela; num eixo sem âncora, ele centra a superfície na tela inteira.
inline QMargins areaInsets(const QRect &screen, const QRect &area, int anchors)
{
    const bool across = anchors & (SurfaceScene::Left | SurfaceScene::Right);
    const bool along = anchors & (SurfaceScene::Top | SurfaceScene::Bottom);
    return QMargins(across ? area.left() - screen.left() : 0, along ? area.top() - screen.top() : 0,
                    across ? screen.right() - area.right() : 0, along ? screen.bottom() - area.bottom() : 0);
}

class WindowStateBinding : public QObject {
public:
    WindowStateBinding(WindowStateSource &source, IslandModel &model, QObject *parent = nullptr)
        : QObject(parent), m_source(source), m_model(model)
    {
        connect(&source, &WindowStateSource::changed, this, &WindowStateBinding::apply);
        // O clique no item do app em foco (mod: ActivateApp, 118622); na área de trabalho, nada.
        connect(&model, &IslandModel::focusedAppActivationRequested, this, [this] {
            if (!m_focusDesktop && !m_focusWindow.isEmpty())
                m_source.activate(m_focusWindow);
        });
        // O mosaico do KWin (issue 86): os pedidos do menu, da seção e das bolinhas vão ao script. As
        // áreas de trabalho voltam por bindTilingDesktops (a fonte delas é outra).
        TilingModel *tiling = model.tiling();
        connect(tiling, &TilingModel::layoutRequested, this,
                [this](const QString &screen, const QString &layout) { m_source.setTilingLayout(screen, layout); });
        connect(tiling, &TilingModel::tilingRequested, this, [this](const QString &screen, bool on) { m_source.setTiling(screen, on); });
        connect(tiling, &TilingModel::monocleRequested, this, [this](const QString &screen) { m_source.toggleMonocle(screen); });
        connect(tiling, &TilingModel::allRequested, this, [this](bool on) { m_source.setTilingAll(on); });
        connect(tiling, &TilingModel::editorRequested, this, [this] { m_source.openTileEditor(); });
        connect(tiling, &TilingModel::focusFollowsMouseRequested, this, [this](bool on) { m_source.setFocusFollowsMouse(on); });
        apply();
    }

    // O monitor da ilha, em coordenadas globais, e o lugar da pílula aberta, contado do canto
    // da área em que a superfície é medida (islandArea): a que os painéis deixam livre nos
    // estilos Ilha e Fixo (`inUsableArea`; no Fixo, com a faixa `own`), a tela inteira na Barra.
    // `hiddenPill`: o lugar da pílula pequena de só o relógio, também contado do canto da área; sem
    // ele (nulo), vale o da pílula aberta.
    void setIslandPlace(const QRect &screen, const QRect &pill, bool inUsableArea = true, const QMargins &own = {},
                        const QRect &hiddenPill = {})
    {
        m_screen = screen;
        m_pill = pill;
        m_hiddenPill = hiddenPill.isNull() ? pill : hiddenPill;
        m_inUsableArea = inUsableArea;
        m_own = own;
        apply();
    }

private:
    void apply()
    {
        const bool available = m_source.available();
        bool maximized = false, over = false, overHiddenClock = false, fullScreen = false;
        if (available) {
            const QPoint corner = islandArea(m_source, m_screen, m_inUsableArea, m_own).topLeft();
            const QRect pill = m_pill.translated(corner);
            const QRect hiddenPill = m_hiddenPill.translated(corner);
            for (const WindowInfo &window : m_source.windows()) {
                if (!m_screen.contains(window.geometry.center()))
                    continue;
                maximized = maximized || window.maximized;
                fullScreen = fullScreen || window.fullScreen;
                over = over || window.geometry.intersects(pill);
                overHiddenClock = overHiddenClock || window.geometry.intersects(hiddenPill);
            }
        }
        m_model.setWindowStateAvailable(available);
        m_model.setWindowMaximized(maximized);
        m_model.setWindowOverIsland(over);
        m_model.setWindowOverHiddenClock(overHiddenClock);
        m_model.setFullscreen(fullScreen);
        m_model.setForegroundApp(available ? m_source.foreground().appId : QString());
        applyFocused(m_source.foreground(), available);
        applyTiling(available);
    }

    // O mosaico do monitor da ilha, achado pelo lugar dele (mod: FindKomorebiMonitor, 64982), e se
    // algum monitor está com ele ligado (o que os botões iniciar e parar olham, mod: 76031).
    void applyTiling(bool available)
    {
        const bool offered = available && m_source.tilingAvailable();
        const QList<TilingMonitor> monitors = offered ? m_source.tiling() : QList<TilingMonitor>();
        const TilingMonitor *mine = nullptr;
        bool any = false;
        for (const TilingMonitor &monitor : monitors) {
            any = any || monitor.tiling();
            if (!mine && monitor.geometry == m_screen)
                mine = &monitor;
        }
        m_model.tiling()->setState(offered, mine, any);
    }

    // O app em foco neste monitor (mod: NoteFocusedApp, 111255). Um menu ou painel do Plasma
    // não o troca, nem uma janela de outro monitor: o app fica até a janela dele fechar,
    // minimizar ou sair deste monitor ou da área de trabalho atual (CheckFocusedApp, 111350, que
    // o mod confere a cada segundo; aqui, a cada relato do script).
    void applyFocused(const ForegroundApp &app, bool available)
    {
        if (!available) {
            forgetFocused();
        } else {
            if (!m_focusWindow.isEmpty()) {
                const QList<WindowInfo> windows = m_source.windows();
                const auto it = std::find_if(windows.cbegin(), windows.cend(),
                                             [this](const WindowInfo &w) { return w.id == m_focusWindow; });
                if (it == windows.cend() || !m_screen.contains(it->geometry.center()))
                    forgetFocused();
                else if (!it->title.isEmpty())
                    m_focusTitle = it->title;
            }
            if (m_screen.contains(app.geometry.center())) {
                if (app.desktop) {
                    forgetFocused();
                    m_focusDesktop = true;
                } else if (app.normal && !app.appId.isEmpty()) {
                    if (app.appId != m_focusedId) { // o .desktop é lido uma vez por troca de app
                        m_focusedId = app.appId;
                        m_focusedInfo = appInfo(app.appId);
                    }
                    m_focusDesktop = false;
                    m_focusWindow = app.id;
                    m_focusTitle = app.title;
                }
            }
        }
        if (m_focusDesktop)
            m_model.setFocusedApp({}, {}, {}, true);
        else if (!m_focusedId.isEmpty())
            m_model.setFocusedApp(m_focusedInfo.name, m_focusedInfo.icon, m_focusTitle, false);
        else
            m_model.setFocusedApp({}, {}, {}, false);
    }

    void forgetFocused()
    {
        m_focusedId.clear();
        m_focusWindow.clear();
        m_focusTitle.clear();
        m_focusDesktop = false;
    }

    WindowStateSource &m_source;
    IslandModel &m_model;
    QRect m_screen;
    QRect m_pill;
    QRect m_hiddenPill;
    bool m_inUsableArea = true;
    QMargins m_own;
    QString m_focusedId; // o app (.desktop) em foco; vazio, nenhum
    QString m_focusWindow; // o id da janela dele no KWin
    QString m_focusTitle;
    bool m_focusDesktop = false;
    AppInfo m_focusedInfo;
};

// Sem o estado das janelas, as opções que dependem dele ficam esmaecidas com o motivo
// (decisão 0002). "Ficar sobre tela cheia" não entra: só troca a camada da superfície.
inline void bindWindowStateOptions(IslandModel &model, OptionsCatalog &catalog)
{
    auto apply = [&model, &catalog] {
        // O layout do mosaico precisa do que o KWin oferece (mod: g_komorebiFound, 85324).
        catalog.setFact(QStringLiteral("komorebiMissing"), !model.tiling()->available());
        catalog.setSourceMissing({QStringLiteral("choice:HideWhen"), QStringLiteral("pref:BarClearDesktop"),
                                  QStringLiteral("pref:WindowColor"), QStringLiteral("pref:FocusedApp"),
                                  QStringLiteral("pref:FocusedTitle")},
                                 model.windowStateAvailable()
                                     ? QString()
                                     : QCoreApplication::translate("bindings", "O script do KWin da Ilha não respondeu"));
    };
    QObject::connect(&model, &IslandModel::windowStateAvailableChanged, &catalog, apply);
    QObject::connect(model.tiling(), &TilingModel::changed, &catalog, apply);
    apply();
}
