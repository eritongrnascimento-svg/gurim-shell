#include "aplicativo/calendar_binding.h"
#include "aplicativo/folders_binding.h"
#include "aplicativo/folders_kio.h"
#include "aplicativo/icons_binding.h"
#include "aplicativo/lists_binding.h"
#include "aplicativo/look_sources_binding.h"
#include "aplicativo/options_binding.h"
#include "aplicativo/profiles_binding.h"
#include "aplicativo/screen_settings.h"
#include "aplicativo/shortcut_binding.h"
#include "aplicativo/window_state_binding.h"
#include "fontes/app_icon_color.h"
#include "fontes/kwin_minimize_effect.h"
#include "fontes/krunner_search.h"
#include "desenho/thumb_provider.h"
#include "fontes/kwin_window_state.h"
#include <KIO/CopyJob>
#include <KIO/OpenFileManagerWindowJob>
#include <KPropertiesDialog>
#include <QDir>
#include <QProcess>
#include <QStandardPaths>
#include "fontes/plasma_panels.h"
#include "aplicativo/network_binding.h"
#include "aplicativo/media_binding.h"
#include "aplicativo/notices_binding.h"
#include "aplicativo/notifications_binding.h"
#include "aplicativo/sound_binding.h"
#include "aplicativo/system_binding.h"
#include "aplicativo/tray_binding.h"
#include "aplicativo/desktops_binding.h"
#include "aplicativo/dock_binding.h"
#include "aplicativo/fill_binding.h"
#include "aplicativo/keyboard_binding.h"
#include "aplicativo/clipboard_binding.h"
#include "fontes/klipper_clipboard.h"
#include "aplicativo/privacy_binding.h"
#include "fontes/pipewire_camera_clients.h"
#include "aplicativo/usage_binding.h"
#include "aplicativo/drives_binding.h"
#include "aplicativo/app_launcher_binding.h"
#include "aplicativo/commands_binding.h"
#include "aplicativo/ai_usage_binding.h"
#include "aplicativo/updates_binding.h"
#include "aplicativo/lyrics_binding.h"
#include "aplicativo/timer_binding.h"
#include "aplicativo/visualizer_binding.h"
#include "aplicativo/weather_binding.h"
#include "aplicativo/power_binding.h"
#include "aplicativo/recycle_binding.h"
#include "aplicativo/wallpaper_binding.h"
#include "aplicativo/wallpaper_change.h"
#include "armazenamento/known_options.h"
#include "armazenamento/logs.h"
#include "armazenamento/monitors.h"
#include "desenho/dock_view.h"
#include "desenho/panel_view.h"
#include "desenho/settings_view.h"
#include "desenho/surface_view.h"
#include "aplicativo/app_icon_watch.h"
#include "aplicativo/menu_global.h"
#include "fontes/bluez_bluetooth_source.h"
#include "fontes/command_launcher.h"
#include "fontes/dbus_calls.h"
#include "fontes/web_pictures.h"
#include "fontes/lrclib_lyrics.h"
#include "fontes/open_meteo_weather.h"
#include "fontes/plasma_sources.h"
#include "fontes/job_progress.h"
#include "fontes/upower_power_source.h"
#include "fontes/nm_network_source.h"
#include "fontes/mpris_media_source.h"
#include "fontes/modifier_caps_lock.h"
#include "fontes/plasma_notification_source.h"
#include "fontes/plasmashell_restarter.h"
#include "fontes/desktop_margins.h"

// Gurim OS: uma para todas as telas, criada na primeira vez (as peças por tela a usam).
static DesktopMargins &desktopMargins()
{
    static DesktopMargins margins(QDBusConnection::sessionBus());
    return margins;
}
#include "fontes/camera_privacy.h"
#include "fontes/location_privacy.h"
#include "fontes/pulse_level_source.h"
#include "fontes/pulse_microphone_streams.h"
#include "fontes/pulse_sound_source.h"
#include "fontes/usage_source.h"
#include "fontes/qt_sound_player.h"
#include "fontes/sni_tray_source.h"
#include "idioma/languages.h"
#include "modelo/island_model.h"

#include <KGlobalAccel>
#include <KGlobalShortcutInfo>
#include <KModifierKeyInfo>
#include <QAction>
#include <KWayland/Client/connection_thread.h>
#include <KWayland/Client/plasmawindowmanagement.h>
#include <KWayland/Client/registry.h>
#include <KWayland/Client/surface.h>
#include <LayerShellQt/Window>
#include <QCursor>
#include <QQuickItem>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QFile>
#include <QColorDialog>
#include <QFileDialog>
#include <QClipboard>
#include <QDrag>
#include <QIcon>
#include <QImageReader>
#include <QMimeDatabase>
#include <QMimeData>
#include "aplicativo/kio_process_launcher.h"
#include "aplicativo/glass_binding.h"
#include "aplicativo/kde_window_blur.h"
#include "fontes/kwin_blur_effect.h"
#include <QNetworkAccessManager>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QApplication>
#include <QGuiApplication>
#include <QQuickItem>
#include <QQuickWindow>
#include <QScreen>
#include <QStandardPaths>
#include <QSocketNotifier>
#include <QTimer>
#include <cstdio>
#include <fcntl.h>
#include <signal.h>
#include <filesystem>
#include <unistd.h>
#include <algorithm>
#include <map>
#include <memory>
#include <vector>

static_assert(int(LayerShellQt::Window::AnchorTop) == SurfaceScene::Top
              && int(LayerShellQt::Window::AnchorBottom) == SurfaceScene::Bottom
              && int(LayerShellQt::Window::AnchorLeft) == SurfaceScene::Left
              && int(LayerShellQt::Window::AnchorRight) == SurfaceScene::Right);

// O escopo das superfícies: com "dock", o KWin as trata como os painéis do Plasma, e o "Mostrar
// área de trabalho" não as esconde (issue 45). A camada continua a pedida (top ou overlay): no
// layer-shell o KWin a tira só dela, não do tipo.
static const QString kScope = QStringLiteral("dock");

// O LayerShellQt guarda âncoras, margens e zona até a superfície mostrar um quadro novo: numa
// pílula parada, a mudança não chegava ao KWin (issue 39: no Fixo, a pílula trocada de lugar
// ficava sobre o painel do Plasma até o mouse passar nela). Um quadro novo a leva.
static void redraw(QWindow &window)
{
    if (auto *quick = qobject_cast<QQuickWindow *>(&window))
        quick->update();
}

// Leva uma superfície da cena à janela layer-shell.
static void applyScene(const SurfaceScene &scene, QWindow &window)
{
    auto *layer = LayerShellQt::Window::get(&window);
    layer->setAnchors(LayerShellQt::Window::Anchors(scene.anchors));
    // Uma superfície ancorada em um canto só reserva com a borda declarada (protótipo).
    if (scene.exclusiveEdge)
        layer->setExclusiveEdge(LayerShellQt::Window::Anchor(scene.exclusiveEdge));
    layer->setExclusiveZone(scene.exclusiveZone);
    // Sobre aplicativos em tela cheia só a camada de cima de todas fica à mostra.
    layer->setLayer(scene.aboveFullscreen ? LayerShellQt::Window::LayerOverlay : LayerShellQt::Window::LayerTop);
    redraw(window);
}

// O script do KWin instalado junto com a Ilha. Na pasta de compilação, o CMake põe um atalho no mesmo lugar.
static QString kwinScriptFile()
{
    return QFileInfo(QCoreApplication::applicationDirPath()
                     + QLatin1String("/../share/kwin/scripts/ilha-janelas/contents/code/main.js")).canonicalFilePath();
}

// O teclado da superfície dos painéis. O KWin ativa uma superfície que aceita o teclado quando
// ela aparece, mesmo sem ela pedir (activateOnShow falso): o painel aberto tirava o foco do
// aplicativo em uso (issue 50). Ela aparece sem aceitar o teclado e passa a aceitar, pedindo
// o foco, no primeiro clique dentro de um painel ou do aviso; ao sumir, volta a não aceitar.
// Um painel de escrever aberto por clique (pedeOTeclado: anotações e tarefas) aceita o teclado
// já ao abrir, sem o clique (issue 94; mod: Panel::Open, 31237), e o larga quando fecha.
class PanelKeyboard : public QObject {
    Q_OBJECT
public:
    void watch(QQuickView &view)
    {
        m_view = &view;
        view.installEventFilter(this);
        // Na hora, antes de a superfície aparecer (ela aparece num temporizador): o KWin a ativa
        // ao mostrá-la, se ela já aceita o teclado (issue 50).
        connect(view.rootObject(), SIGNAL(pedeOTecladoChanged()), this, SLOT(request()));
    }

private slots:
    void request()
    {
        auto *layer = LayerShellQt::Window::get(m_view);
        const bool wants = m_view->rootObject()->property("pedeOTeclado").toBool();
        if (wants && layer->keyboardInteractivity() == LayerShellQt::Window::KeyboardInteractivityNone) {
            layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityOnDemand);
            if (m_view->isVisible())
                m_view->requestActivate();
            m_requested = true;
        } else if (!wants && m_requested) {
            layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
            m_requested = false;
        }
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        auto *view = static_cast<QQuickView *>(watched);
        auto *layer = LayerShellQt::Window::get(view);
        if (event->type() == QEvent::Hide) {
            layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
            m_requested = false;
        } else if (event->type() == QEvent::MouseButtonPress
                   && layer->keyboardInteractivity() == LayerShellQt::Window::KeyboardInteractivityNone
                   && view->rootObject()->property("areaDoTeclado").toRectF().contains(
                       static_cast<QMouseEvent *>(event)->position())) {
            layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityOnDemand);
            view->requestActivate();
        }
        return false;
    }

private:
    QQuickView *m_view = nullptr;
    // O teclado veio do pedido, não de um clique: sai quando o painel de escrever fecha.
    bool m_requested = false;
};

// Uma ilha em uma tela: a ilha inteira, uma superfície por entalhe, a dos painéis e a faixa
// dos estilos Fixo e Barra, ligadas a um modelo da ilha. A principal muda de tela (aba
// Monitores); as das outras telas nascem e morrem com elas.
class IslandOnScreen {
public:
    IslandOnScreen(IslandModel &model, WindowStateSource &windows, IconResolver &icons, WindowBlur &blur, QScreen *screen)
        : m_model(model), m_windows(windows), m_icons(icons), m_blur(blur), m_screen(screen), m_windowBinding(windows, model)
    {
        // O brilho da bolha é o da tela desta ilha (mod: SetBrightness, 104836).
        m_model.controlCenter()->setIslandScreen(screen->name(), screen->model());
        if (!loadIsland(m_view, nullptr))
            return;
        // A ilha inteira fica no seu lugar da tela (aba Posição): as âncoras vêm da cena e as
        // margens, do canto que a superfície pede, contado da borda de cada âncora. O mesmo
        // lugar diz se uma janela está sobre a pílula aberta. Só da ilha inteira: com entalhes
        // a regra da janela sobre a ilha não vale.
        m_placeTimer.setSingleShot(true);
        m_placeTimer.setInterval(0);
        for (const char *changed : {SIGNAL(pilulaAbertaChanged()), SIGNAL(lugarDoRelogioChanged()), SIGNAL(origemChanged()), SIGNAL(widthChanged()),
                                    SIGNAL(heightChanged())})
            QObject::connect(m_view.rootObject(), changed, &m_placeTimer, SLOT(start()));
        QObject::connect(&model, &IslandModel::placeChanged, &m_placeTimer, qOverload<>(&QTimer::start));
        QObject::connect(&m_placeTimer, &QTimer::timeout, &m_view, [this] { place(); });

        // Os painéis: outra superfície, do tamanho da tela e só nela enquanto um painel está
        // aberto. Não recebe o foco ao abrir (o aplicativo em uso continua com ele); depois de
        // um clique nela, recebe o teclado, e o Esc fecha o painel.
        // O layer-shell antes de carregar: com um aviso já à mostra na partida, a carga mostra a
        // superfície, e uma janela mostrada antes dele vira uma janela comum, com barra de título.
        auto *panelLayer = LayerShellQt::Window::get(&m_panels);
        panelLayer->setLayer(LayerShellQt::Window::LayerTop);
        panelLayer->setAnchors(LayerShellQt::Window::Anchors(
            LayerShellQt::Window::AnchorTop | LayerShellQt::Window::AnchorBottom
            | LayerShellQt::Window::AnchorLeft | LayerShellQt::Window::AnchorRight));
        panelLayer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
        panelLayer->setActivateOnShow(false);
        panelLayer->setScope(kScope);
        setScreenOf(m_panels, screen); // também antes da carga: mostrada nela, já na tela certa
        loadPanelSurface(m_panels, &model, m_view.rootObject(), &icons, &m_blur);
        if (m_panels.status() != QQuickView::Ready)
            return;
        m_panelKeyboard.watch(m_panels);

        // A faixa dos estilos Fixo e Barra: uma superfície própria, invisível e sem entrada. As
        // zonas de superfícies diferentes se somam, então só ela reserva (decisões vindas do
        // protótipo).
        // Com o vidro fosco, ela também tinge a faixa e pede o desfoque do que está atrás (decisão 0006).
        loadGlassStrip(m_reserve, &model, m_view.rootObject(), &m_blur);
        m_reserve.setFlag(Qt::WindowTransparentForInput); // no Wayland: região de entrada vazia
        auto *reserveLayer = LayerShellQt::Window::get(&m_reserve);
        reserveLayer->setLayer(LayerShellQt::Window::LayerTop); // a camada medida no protótipo
        reserveLayer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
        reserveLayer->setScope(kScope);

        for (QWindow *window : windowsOf())
            setScreenOf(*window, screen);
        QObject::connect(&model, &IslandModel::sceneChanged, &m_view, [this] { applyStyle(); });
        // A ilha que muda de borda (aba Posição) muda o espaço que os atalhos do desktop deixam livre.
        QObject::connect(&model, &IslandModel::placeChanged, &m_view, [this] {
            desktopMargins().set(m_screen->geometry(), QStringLiteral("ilha"), m_model.desktopReserve());
        });
        // A área que os painéis do Plasma deixam livre muda com eles.
        QObject::connect(&windows, &WindowStateSource::changed, &m_view, [this] { measure(); });
        applyStyle();
        m_ready = true;
    }

    bool ready() const { return m_ready; }
    QScreen *screen() const { return m_screen; }

    // As superfícies vão para outra tela (uma superfície layer-shell não passa de uma saída para
    // outra: escondida e mostrada de novo nela). `slide`: a pílula entra pelo lado de onde veio
    // e desliza até o seu lugar (mod: CheckMonitor, 100924).
    void moveTo(QScreen *screen, bool slide)
    {
        if (!m_ready || screen == m_screen)
            return;
        const QPointF from = pillCenter();
        m_screen = screen;
        m_model.controlCenter()->setIslandScreen(screen->name(), screen->model());
        for (QWindow *window : windowsOf()) {
            const bool shown = window->isVisible();
            window->hide();
            setScreenOf(*window, screen);
            if (shown && window != &m_panels)
                window->show();
        }
        applyStyle();
        QQuickItem *root = m_view.rootObject();
        if (slide && root->property("solta").toBool() && m_model.animationLevel() < 2) {
            const QRectF area = screen->geometry();
            const QPointF to = pillCenter();
            const QPointF entry(qBound(area.left(), from.x(), area.right()), qBound(area.top(), from.y(), area.bottom()));
            QMetaObject::invokeMethod(root, "chegaDe", Q_ARG(QVariant, entry - to));
        }
    }

private:
    QList<QWindow *> windowsOf()
    {
        QList<QWindow *> list{&m_view, &m_panels, &m_reserve};
        for (const auto &notch : m_notchViews)
            if (notch)
                list << notch.get();
        return list;
    }
    static void setScreenOf(QWindow &window, QScreen *screen)
    {
        window.setScreen(screen);
        LayerShellQt::Window::get(&window)->setScreen(screen);
    }

    // Uma superfície da ilha: a ilha inteira (`notch` nulo) ou um entalhe.
    bool loadIsland(QQuickView &view, QObject *notch)
    {
        loadIslandSurface(view, &m_model, m_screen->size(), notch, &m_icons, &m_blur);
        if (view.status() != QQuickView::Ready)
            return false;

        auto *layer = LayerShellQt::Window::get(&view);
        layer->setLayer(LayerShellQt::Window::LayerTop);
        layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
        layer->setScope(kScope);
        setScreenOf(view, m_screen);

        // A máscara vira a região de entrada: fora da pílula, da faixa da linha e da engrenagem o
        // clique vai para a janela de baixo. Muda com o estado, não a cada quadro da animação.
        auto updateMask = [&view] { applyInputRegion(view, islandInputRegion(view)); };
        // As áreas mudam juntas: um temporizador de disparo único junta as mudanças.
        auto *maskTimer = new QTimer(&view);
        maskTimer->setSingleShot(true);
        maskTimer->setInterval(0);
        QObject::connect(maskTimer, &QTimer::timeout, &view, updateMask);
        for (const char *changed : {SIGNAL(areaDaPilulaChanged()), SIGNAL(areaDaLinhaChanged()),
                                    SIGNAL(areaDaEngrenagemChanged()), SIGNAL(areaDoMenuGlobalChanged()),
                                    SIGNAL(areaDoBotaoDoSistemaChanged())})
            QObject::connect(view.rootObject(), changed, maskTimer, SLOT(start()));
        updateMask();
        return true;
    }

    // Onde a ilha inteira é medida: a área livre dos painéis do Plasma nos estilos Ilha e Fixo
    // (no Fixo, com a própria faixa: a pílula fica nela, acima de um painel na mesma borda), a
    // tela inteira na Barra.
    QRect area() const { return islandArea(m_windows, m_screen->geometry(), m_inUsableArea, m_ownStrip); }

    void measure()
    {
        const QSizeF size = area().size();
        if (m_view.rootObject()->property("tela").toSizeF() != size)
            m_view.rootObject()->setProperty("tela", size);
        for (const auto &notch : m_notchViews)
            if (notch)
                notch->rootObject()->setProperty("tela", QSizeF(m_screen->size()));
        place();
    }

    void place()
    {
        QQuickItem *root = m_view.rootObject();
        // Por cima das zonas (Fixo), as margens contam da borda da tela; a dos painéis cobre a
        // mesma área que a ilha, para a pílula cair no mesmo lugar nas duas.
        const QMargins inset = m_overZones ? areaInsets(m_screen->geometry(), area(), m_model.islandAnchors()) : QMargins();
        LayerShellQt::Window::get(&m_view)->setMargins(islandMargins(m_view, area().size()) + inset);
        LayerShellQt::Window::get(&m_panels)->setMargins(inset);
        redraw(m_view);
        redraw(m_panels);
        const QPoint at = root->property("origem").toPointF().toPoint();
        const QRect pill = root->property("pilulaAberta").toRectF().toRect();
        const QRect hiddenClock = root->property("lugarDoRelogio").toRectF().toRect();
        m_windowBinding.setIslandPlace(m_screen->geometry(), pill.translated(at), m_inUsableArea, m_ownStrip,
                                       hiddenClock.translated(at));
    }

    // O meio da pílula aberta na tela, em coordenadas globais.
public:
    // Uma imagem como papel de parede desta tela, chegando com a transição numa superfície logo
    // acima da área de trabalho e abaixo das janelas e dos painéis (mod: Island::ChangeWallpaper e
    // a janela da transição, 111392 e 72747-72783): camada Bottom, a tela inteira (sem respeitar
    // as faixas dos painéis), sem entrada. O círculo cresce do item na pílula (também com entalhes: o item
    // fica na superfície de um deles), ou do meio dela.
    void changeWallpaper(PlasmaWallpaper &plasma, const QString &path, int transition, std::function<void()> done)
    {
        if (!m_wallpaperView) {
            m_wallpaperView = std::make_unique<QQuickView>();
            loadWallpaperSurface(*m_wallpaperView);
            auto *layer = LayerShellQt::Window::get(m_wallpaperView.get());
            layer->setLayer(LayerShellQt::Window::LayerBottom);
            layer->setAnchors(LayerShellQt::Window::Anchors(
                LayerShellQt::Window::AnchorTop | LayerShellQt::Window::AnchorBottom
                | LayerShellQt::Window::AnchorLeft | LayerShellQt::Window::AnchorRight));
            layer->setExclusiveZone(-1);
            layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
            layer->setActivateOnShow(false);
            layer->setScope(kScope);
        }
        setScreenOf(*m_wallpaperView, m_screen);
        m_wallpaperView->resize(m_screen->size());
        QPointF origin = pillCenter();
        const QQuickItem *root = m_view.rootObject();
        if (auto *item = root->findChild<QQuickItem *>(QStringLiteral("papelDeParede")); item && item->isVisible())
            origin = QPointF(area().topLeft()) + root->property("origem").toPointF()
                + item->mapToItem(root, item->boundingRect().center());
        // Com entalhes, o item está na superfície de um deles (mod: 111399).
        for (int place = 0; place < 3; ++place) {
            const auto &notch = m_notchViews[place];
            if (!notch || !notch->isVisible())
                continue;
            const auto center = wallpaperItemCenter(*notch, notchSurfaceTopLeft(place, m_screen->size(), notch->rootObject()->width()));
            if (center)
                origin = QPointF(m_screen->geometry().topLeft()) + *center;
        }
        // Mod: AnimationSeconds(0.7) (72730): 0 sem animações.
        const double seconds = m_model.animationLevel() >= 2 ? 0 : 0.7 * 100.0 / std::max(1, m_model.animationSpeed());
        ::changeWallpaper(*m_wallpaperView, plasma, m_screen->geometry(), path, transition,
                          origin - m_screen->geometry().topLeft(), seconds, std::move(done));
    }

private:
    QPointF pillCenter() const
    {
        const QQuickItem *root = m_view.rootObject();
        return QPointF(area().topLeft()) + root->property("origem").toPointF()
            + root->property("pilulaAberta").toRectF().center();
    }

public:
    // Estilo Ilha: zona 0, as janelas passam por baixo. Fixo e Barra: a ilha ignora as zonas
    // e fica dentro da faixa que a outra superfície reserva. Com entalhes, cada um tem a sua
    // superfície, colada à borda de cima; o que saiu da cena é escondido. A faixa só fica
    // mostrada enquanto reserva: a zona que muda numa superfície já mostrada pode não chegar
    // ao KWin (o Fixo reaberto pela linha não reservava); mostrada de novo, chega com ela.
    void applyStyle()
    {
        bool whole = false, strip = false, notches[3] = {false, false, false};
        // O painel sai da ilha inteira, ou do entalhe do item que o abriu.
        const int panelNotch = m_model.panelPart()->place();
        // Os painéis na mesma área e na mesma camada da ilha: a pílula cai no mesmo lugar nas
        // duas superfícies.
        auto panelsFrom = [this](const SurfaceScene &scene, QQuickView &island) {
            auto *panelLayer = LayerShellQt::Window::get(&m_panels);
            panelLayer->setExclusiveZone(scene.exclusiveZone);
            panelLayer->setLayer(scene.aboveFullscreen ? LayerShellQt::Window::LayerOverlay
                                                       : LayerShellQt::Window::LayerTop);
            m_panels.rootObject()->setProperty("ilha", QVariant::fromValue(island.rootObject()));
        };
        const QSize screen = m_screen->size();
        m_ownStrip = {};
        m_overZones = false; // os entalhes encostam na tela: painéis sem margens
        for (const SurfaceScene &scene : m_model.surfaces()) {
            if (scene.role == SurfaceScene::Reserve) {
                strip = scene.exclusiveZone > 0;
                // A faixa mostrada que muda de borda (o lugar trocado no Fixo) é escondida e
                // mostrada de novo no fim: as âncoras novas numa superfície já mostrada não
                // chegavam ao KWin (issue 39). A zona e o tamanho chegam sem isso.
                auto *reserveLayer = LayerShellQt::Window::get(&m_reserve);
                if (m_reserve.isVisible() && strip
                    && (int(reserveLayer->anchors()) != scene.anchors
                        || (scene.exclusiveEdge && int(reserveLayer->exclusiveEdge()) != scene.exclusiveEdge))) {
                    m_reserve.hide();
                    // O script do KWin relatou a área livre ao ver a faixa nova, antes de a
                    // zona dela valer: a pílula ficava sobre o painel do Plasma. Um relato novo,
                    // depois que o KWin a aplica.
                    // shortcut: 300 ms é um palpite do tempo do KWin; trocar por um sinal se o KWin passar a avisar scripts da área livre.
                    QTimer::singleShot(300, &m_view, [this] { m_windows.refresh(); });
                }
                if (!m_model.bar()) {
                    const int edge = scene.exclusiveEdge, zone = scene.exclusiveZone;
                    m_ownStrip = QMargins(edge == SurfaceScene::Left ? zone : 0, edge == SurfaceScene::Top ? zone : 0,
                                          edge == SurfaceScene::Right ? zone : 0, edge == SurfaceScene::Bottom ? zone : 0);
                }
                applyScene(scene, m_reserve);
                // 0 em uma dimensão: a tela inteira, entre as duas âncoras.
                m_reserve.resize(scene.size.width() ? scene.size.width() : screen.width(),
                                 scene.size.height() ? scene.size.height() : screen.height());
            } else if (scene.notch < 0) {
                whole = true;
                m_overZones = scene.exclusiveZone != 0;
                m_inUsableArea = !m_model.bar();
                applyScene(scene, m_view);
                panelsFrom(scene, m_view);
            } else {
                std::unique_ptr<QQuickView> &notch = m_notchViews[scene.notch];
                if (!notch) {
                    notch = std::make_unique<QQuickView>();
                    if (!loadIsland(*notch, m_model.notch(scene.notch))) {
                        notch.reset();
                        continue;
                    }
                }
                notches[scene.notch] = true;
                applyScene(scene, *notch);
                if (scene.notch == panelNotch)
                    panelsFrom(scene, *notch);
            }
        }
        measure();
        m_view.setVisible(whole);
        // Os entalhes à mostra, para o aviso achar aquele sob o qual ele aparece.
        QVariantList shownNotches;
        for (int place = 0; place < 3; ++place)
            if (m_notchViews[place]) {
                m_notchViews[place]->setVisible(notches[place]);
                if (notches[place])
                    shownNotches.append(QVariant::fromValue(m_notchViews[place]->rootObject()));
            }
        if (m_panels.rootObject())
            m_panels.rootObject()->setProperty("entalhes", shownNotches);
        m_reserve.setVisible(strip);
        // Gurim OS: os atalhos da área de trabalho ficam fora do que a ilha ocupa, em qualquer estilo.
        desktopMargins().set(m_screen->geometry(), QStringLiteral("ilha"), m_model.desktopReserve());
    }

private:

    IslandModel &m_model;
    WindowStateSource &m_windows;
    IconResolver &m_icons;
    WindowBlur &m_blur;
    QScreen *m_screen;
    WindowStateBinding m_windowBinding;
    bool m_inUsableArea = true;
    bool m_overZones = false;
    QMargins m_ownStrip; // a faixa do Fixo, na borda dela
    bool m_ready = false;
    QQuickView m_view;
    // Uma superfície por entalhe (esquerda, meio, direita), criada quando ele aparece na cena.
    std::unique_ptr<QQuickView> m_notchViews[3];
    QQuickView m_panels;
    PanelKeyboard m_panelKeyboard;
    QQuickView m_reserve;
    QTimer m_placeTimer;
    std::unique_ptr<QQuickView> m_wallpaperView;
};

// A ilha de outra tela (aba Monitores, em todos os monitores): um modelo próprio, com as
// configurações da principal ou as do perfil dessa tela.
struct OtherIsland {
    std::unique_ptr<ScreenSettings> profile;
    IslandModel model;
    std::unique_ptr<IslandOnScreen> windows;
    int profileId = -1;
};

// A dock em uma tela (decisão 0008): uma superfície própria, colada à borda de baixo e centrada pelo
// compositor. Zona 0: as janelas passam por baixo dela, e ela fica logo acima da faixa que um painel do
// Plasma sempre visível reserva na mesma borda, sem cobri-lo (decisão 0008); um painel flutuante ou que
// se esconde não reserva faixa, e a dock fica por cima dele. Só fica à mostra com algum ícone.
class DockLauncherControl : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.gurim.IlhaLauncher")
public:
    using QObject::QObject;
    std::function<void()> toggle;

public slots:
    void openLauncher() { if (toggle) toggle(); }
};

// Informa ao KWin onde fica o ícone da janela na Dock. O efeito de minimizar selecionado no Plasma
// (por exemplo, Achatar/Kinetic) usa essa geometria para animar até o item da barra de tarefas.
class DockMinimizeGeometry : public QObject {
public:
    explicit DockMinimizeGeometry(QObject *parent = nullptr) : QObject(parent)
    {
        m_connection = KWayland::Client::ConnectionThread::fromApplication(this);
        if (!m_connection)
            return; // O protocolo só existe sob Wayland.
        m_registry = new KWayland::Client::Registry(this);
        m_registry->create(m_connection);
        connect(m_registry, &KWayland::Client::Registry::plasmaWindowManagementAnnounced, this,
                [this](quint32 name, quint32 version) {
                    qInfo() << "ilha: KWin autorizou PlasmaWindowManagement para a Dock";
                    m_management = m_registry->createPlasmaWindowManagement(name, version, this);
                });
        m_registry->setup();
        m_connection->roundtrip();
        if (m_management)
            m_connection->roundtrip();
        else
            qWarning() << "ilha: KWin não anunciou PlasmaWindowManagement; confira ilha.desktop";
    }

    void setForWindow(const QString &id, QQuickView &view, QObject *root)
    {
        if (!m_management || !root || !view.isVisible()) {
            qWarning() << "ilha: sem PlasmaWindowManagement ou Dock visível ao preparar animação" << id
                       << bool(m_management) << bool(root) << view.isVisible();
            return;
        }
        QVariant value;
        if (!QMetaObject::invokeMethod(root, "geometriaDaJanela", Q_RETURN_ARG(QVariant, value),
                                       Q_ARG(QVariant, QVariant(id)))) {
            qWarning() << "ilha: não foi possível consultar o ícone da Dock para" << id;
            return;
        }
        const QRect geometry = value.toRect();
        if (!geometry.isValid() || geometry.isEmpty()) {
            qWarning() << "ilha: ícone da Dock sem geometria para" << id << value;
            return;
        }
        KWayland::Client::Surface *surface = KWayland::Client::Surface::fromWindow(&view);
        if (!surface || !surface->isValid()) {
            qWarning() << "ilha: superfície Wayland da Dock inválida ao preparar animação" << id;
            return;
        }
        const QString wanted = normalized(id);
        for (KWayland::Client::PlasmaWindow *window : m_management->windows()) {
            if (window && normalized(QString::fromUtf8(window->uuid())) == wanted) {
                window->setMinimizedGeometry(surface, geometry);
                // A ação de minimizar é enviada em D-Bus. Um roundtrip garante que o KWin já recebeu
                // a geometria Wayland antes de iniciar o efeito de minimizar.
                m_connection->roundtrip();
                qInfo() << "ilha: geometria da Dock sincronizada para animação" << id << geometry;
                return;
            }
        }
        qWarning() << "ilha: UUID não encontrado no PlasmaWindowManagement" << id << "janelas:"
                   << m_management->windows().size();
    }

private:
    static QString normalized(QString value)
    {
        value.remove(QLatin1Char('{'));
        value.remove(QLatin1Char('}'));
        value.remove(QLatin1Char('-'));
        return value.toLower();
    }

    KWayland::Client::ConnectionThread *m_connection = nullptr;
    KWayland::Client::Registry *m_registry = nullptr;
    KWayland::Client::PlasmaWindowManagement *m_management = nullptr;
};

class DockOnScreen {
public:
    DockOnScreen(DockModel &dock, IslandModel &island, IconResolver &icons, WindowBlur &blur, QScreen *screen,
                 SettingsStore &options, WindowStateSource &windows, DockMinimizeGeometry &geometry)
        : m_screen(screen), m_geometry(geometry), m_options(options)
    {
        // O layer-shell antes de carregar: uma janela mostrada antes dele vira uma janela comum.
        auto *layer = LayerShellQt::Window::get(&m_view);
        layer->setLayer(LayerShellQt::Window::LayerTop);
        layer->setAnchors(LayerShellQt::Window::Anchors(LayerShellQt::Window::AnchorBottom));
        layer->setExclusiveZone(0);
        layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
        layer->setActivateOnShow(false);
        layer->setScope(kScope);
        m_view.setScreen(screen);
        layer->setScreen(screen);
        // A aparência e as animações são as da ilha principal.
        m_hiding.setOptions(dockHideOptionsOf(options));
        loadDockSurface(m_view, &dock, island.look(), screen->size(), &icons, &blur, &island, &m_hiding);
        if (m_view.status() != QQuickView::Ready)
            return;
        QQuickItem *root = m_view.rootObject();
        // Só a Dock sob o ponteiro publica a geometria e envia a ação. Isso mantém a posição correta
        // quando há mais de um monitor com a Dock habilitada.
        auto pointerIsHere = [this] {
            QScreen *underPointer = QGuiApplication::screenAt(QCursor::pos());
            return underPointer ? underPointer == m_screen : QGuiApplication::screens().size() == 1;
        };
        QObject::connect(&dock, &DockModel::minimizeRequested, &m_view,
                         [this, &dock, &windows, pointerIsHere](const QString &id) {
            if (!pointerIsHere()) return;
            m_geometry.setForWindow(id, m_view, m_view.rootObject());
            windows.minimize(id);
        });
        QObject::connect(&dock, &DockModel::activateRequested, &m_view,
                         [this, &dock, &windows, pointerIsHere](const QString &id) {
            if (!pointerIsHere()) return;
            m_geometry.setForWindow(id, m_view, m_view.rootObject());
            windows.activate(id);
        });
        // Esconder (issue 04 da dock): as opções, as janelas desta tela e o app que ainda abre.
        QObject::connect(&options, &SettingsStore::valueChanged, &m_hiding, [this, &options](const QString &key) {
            if (key.startsWith(QLatin1String("dock")))
                m_hiding.setOptions(dockHideOptionsOf(options));
        });
        auto facts = [this, root, &windows, &dock] {
            const DockWindowFacts f = dockWindowFacts(windows, m_screen->geometry(), root->property("repouso").toSizeF().toSize(), dock.bottomGap());
            m_hiding.setWindows(f.maximized, f.over, f.fullScreen);
        };
        QObject::connect(&windows, &WindowStateSource::changed, &m_hiding, facts);
        QObject::connect(root, SIGNAL(repousoChanged()), &m_timer, SLOT(start()));
        QObject::connect(&m_timer, &QTimer::timeout, &m_hiding, facts);
        QObject::connect(&dock, &DockModel::launchingChanged, &m_hiding, [this, &dock] { m_hiding.setLaunching(dock.launching()); });
        m_hiding.setLaunching(dock.launching());
        facts();
        // "Nunca esconder" reserva a faixa; sem a guarda, a dock sobe sobre a tela cheia.
        QObject::connect(&m_hiding, &DockHiding::optionsChanged, &m_timer, qOverload<>(&QTimer::start));
        QObject::connect(&m_hiding, &DockHiding::aboveFullscreenChanged, &m_timer, qOverload<>(&QTimer::start));
        QObject::connect(root, SIGNAL(faixaChanged()), &m_timer, SLOT(start()));
        // O menu de um ícone (botão direito) abre numa superfície do tamanho da tela, por cima da dock: só
        // assim o clique fora e o Esc o fecham. Ela só existe na tela enquanto o menu está aberto.
        m_menuTimer.setSingleShot(true);
        m_menuTimer.setInterval(0);
        QObject::connect(root, SIGNAL(pedidosChanged()), &m_menuTimer, SLOT(start()));
        m_gridTimer.setSingleShot(true);
        m_gridTimer.setInterval(0);
        QObject::connect(&m_gridTimer, &QTimer::timeout, &m_view, [this] {
            QQuickItem *dockRoot = m_view.rootObject();
            QMetaObject::invokeMethod(dockRoot, "pedeMenu", Q_ARG(QVariant, QStringLiteral("launcher")),
                                      Q_ARG(QVariant, dockRoot->property("centroDoMenu")), Q_ARG(QVariant, false));
        });
        QObject::connect(&m_menuTimer, &QTimer::timeout, &m_view, [this, &dock, &island, &windows, &icons, &blur] { openMenu(dock, island, windows, icons, blur); });
        // A máscara vira a região de entrada: na folga até a borda o clique vai para a janela de baixo.
        m_timer.setSingleShot(true);
        m_timer.setInterval(0);
        QObject::connect(&m_timer, &QTimer::timeout, &m_view, [this] { update(); });
        for (const char *changed : {SIGNAL(areaDaDockChanged()), SIGNAL(comItensChanged())})
            QObject::connect(root, changed, &m_timer, SLOT(start()));
        QObject::connect(screen, &QScreen::geometryChanged, &m_view,
                         [root, screen] { root->setProperty("tela", QSizeF(screen->size())); });
        update();
    }

    QScreen *screen() const { return m_screen; }

    void toggleLauncher()
    {
        QQuickItem *root = m_view.rootObject();
        if (!root)
            return;
        const bool alreadyOpen = m_over && m_over->rootObject()
            && m_over->rootObject()->property("menuDe").toString() == QLatin1String("launcher");
        if (alreadyOpen) {
            QMetaObject::invokeMethod(m_over->rootObject(), "fecha");
        } else {
            root->setProperty("menuPedido", QStringLiteral("launcher"));
            root->setProperty("centroDoMenu", 0.0);
            root->setProperty("janelasDoMenu", false);
        }
        root->setProperty("pedidos", root->property("pedidos").toInt() + 1);
    }

private:
    void update()
    {
        auto *layer = LayerShellQt::Window::get(&m_view);
        const int zone = m_hiding.reserves() ? m_view.rootObject()->property("faixa").toInt() : 0;
        const auto level = m_hiding.aboveFullscreen() ? LayerShellQt::Window::LayerOverlay : LayerShellQt::Window::LayerTop;
        if (zone != layer->exclusionZone() || level != layer->layer()) {
            // A zona que muda numa superfície já mostrada pode não chegar ao KWin: mostrada de novo, chega.
            m_view.hide();
            layer->setExclusiveZone(zone);
            layer->setLayer(level);
        }
        applyInputRegion(m_view, dockInputRegion(m_view));
        m_view.setVisible(m_view.rootObject()->property("comItens").toBool());
        redraw(m_view);
        // Gurim OS: na área de trabalho a Dock aparece, mesmo escondendo sozinha sobre as janelas: os
        // atalhos do desktop ficam acima dela.
        desktopMargins().set(m_screen->geometry(), QStringLiteral("dock"),
                             QMargins(0, 0, 0, m_view.isVisible() ? m_view.rootObject()->property("faixa").toInt() : 0));
    }

    void openMenu(DockModel &dock, IslandModel &island, WindowStateSource &windows, IconResolver &icons, WindowBlur &blur)
    {
        QQuickItem *root = m_view.rootObject();
        if (!m_over) {
            m_over = std::make_unique<QQuickView>();
            auto *layer = LayerShellQt::Window::get(m_over.get());
            layer->setAnchors(LayerShellQt::Window::Anchors(LayerShellQt::Window::AnchorTop | LayerShellQt::Window::AnchorBottom
                                                             | LayerShellQt::Window::AnchorLeft | LayerShellQt::Window::AnchorRight));
            layer->setExclusiveZone(-1); // a tela inteira, por cima das faixas reservadas
            // Aceita o teclado antes de aparecer: o KWin a ativa ao mostrá-la (o Esc, e a busca da grade).
            layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityOnDemand);
            layer->setScope(kScope);
            m_over->setScreen(m_screen);
            layer->setScreen(m_screen);
            m_over->engine()->addImageProvider(QStringLiteral("miniatura"), new ThumbProvider);
            loadDockOverlay(*m_over, &dock, island.look(), &icons, &blur, m_search.get(), &island);
            if (m_over->status() != QQuickView::Ready) {
                m_over.reset();
                return;
            }
            QObject::connect(m_over->rootObject(), SIGNAL(abertoChanged()), &m_menuTimer, SLOT(start()));
            // Gurim OS: "Todos os apps" no menu do G: a dock pede a grade, com a busca global.
            QObject::connect(m_over->rootObject(), SIGNAL(pedeGrade()), &m_gridTimer, SLOT(start()));
        }
        QQuickItem *over = m_over->rootObject();
        const QString asked = root->property("menuPedido").toString();
        // A busca da barra do Gurim 11 ("busca") usa o mesmo KRunner da grade.
        const bool searches = asked == QLatin1String("launcher") || asked == QLatin1String("busca");
        if (searches && !m_search)
            m_search = std::make_unique<KRunnerSearch>(); // só carrega os runners enquanto o Launchpad é usado
        if (searches) {
            // Gurim OS: a seção Busca (aba Apps e ferramentas), lida a cada abertura.
            HomeFileSearch::Options fileOptions;
            fileOptions.systemFiles = m_options.value(QStringLiteral("searchSystemFiles")).toInt() != 0;
            fileOptions.folderNames = m_options.value(QStringLiteral("searchFolderNames")).toInt() != 0;
            m_search->setFileOptions(m_options.value(QStringLiteral("searchFiles")).toInt() != 0, fileOptions);
            over->setProperty("buscaGlobal", QVariant::fromValue(static_cast<QObject *>(m_search.get())));
        }
        if (!asked.isEmpty()) {
            root->setProperty("menuPedido", QString());
            // A dock é centrada na tela e encosta na borda de baixo da área que os painéis deixam livre
            // (mais a faixa dela mesma, se reserva): o menu se apoia 8 px acima do que os ícones ocupam.
            const QRect screen = m_screen->geometry();
            int inset = 0;
            for (const ScreenInfo &info : windows.screens())
                if (info.geometry == screen && info.usable.isValid())
                    inset = std::max(0, screen.bottom() - info.usable.bottom() - (m_hiding.reserves() ? root->property("faixa").toInt() : 0));
            const QRectF area = root->property("areaDaDock").toRectF();
            over->setProperty("ancora", (screen.width() - m_view.width()) / 2.0 + root->property("centroDoMenu").toDouble());
            over->setProperty("chao", screen.height() - inset - (m_view.height() - area.y()) - 8);
            LayerShellQt::Window::get(m_over.get())
                ->setLayer(asked == QLatin1String("launcher") || m_hiding.aboveFullscreen()
                               ? LayerShellQt::Window::LayerOverlay : LayerShellQt::Window::LayerTop);
            over->setProperty("janelas", root->property("janelasDoMenu"));
            over->setProperty("menuDe", asked);
        }
        const bool open = over->property("aberto").toBool();
        m_hiding.setHeld(open); // a dock não se esconde sob o menu dela
        m_over->setVisible(open);
        if (open) {
            m_over->requestActivate();
        } else if (m_search) {
            over->setProperty("buscaGlobal", QVariant::fromValue(static_cast<QObject *>(nullptr)));
            m_search.reset(); // libera os plugins do KRunner quando a grade fecha
        }
    }

    QScreen *m_screen;
    DockMinimizeGeometry &m_geometry;
    DockHiding m_hiding; // antes da superfície, que a usa
    std::unique_ptr<KRunnerSearch> m_search;
    SettingsStore &m_options;
    QQuickView m_view;
    std::unique_ptr<QQuickView> m_over;
    QTimer m_timer, m_menuTimer, m_gridTimer;
};

static QScreen *screenNamed(const QString &name)
{
    for (QScreen *screen : QGuiApplication::screens())
        if (screen->name() == name)
            return screen;
    return nullptr;
}

// A saída de run() que pede para a Ilha começar de novo (o idioma mudou).
constexpr int kRestart = 64;
// Pedido ao começar de novo: as Configurações voltam abertas.
const QString kOpenSettings = QStringLiteral("--configuracoes");
// O que o timer corria, passado à Ilha que começa de novo.
constexpr char kTimerState[] = "ILHA_TIMER_CORRENDO";

// SIGTERM (systemctl stop, o fim da sessão) e SIGINT (Ctrl+C) fecham a ilha como o fechamento
// normal: os destrutores rodam e descarregam o script do KWin (issue 53). O manipulador só
// escreve num pipe; quem fecha é o laço do Qt. Sem mexer na máscara de sinais, que os
// programas abertos pela ilha herdariam.
static int s_signalPipe[2] = {-1, -1};
static void quitOnSignals(QCoreApplication &app)
{
    if (pipe2(s_signalPipe, O_CLOEXEC | O_NONBLOCK) != 0)
        return;
    auto *notifier = new QSocketNotifier(s_signalPipe[0], QSocketNotifier::Read, &app);
    QObject::connect(notifier, &QSocketNotifier::activated, &app, [] {
        char byte;
        while (read(s_signalPipe[0], &byte, 1) > 0) {
        }
        QCoreApplication::quit();
    });
    struct sigaction action = {};
    action.sa_handler = [](int) {
        const char byte = 1;
        (void)!write(s_signalPipe[1], &byte, 1);
    };
    sigemptyset(&action.sa_mask);
    action.sa_flags = SA_RESTART;
    sigaction(SIGTERM, &action, nullptr);
    sigaction(SIGINT, &action, nullptr);
}

static int run(int argc, char **argv)
{
    Logs::keep(); // as últimas linhas, para a aba Logs
    // Com widgets: os diálogos do KIO (o conflito de nomes ao soltar nas pastas, os erros).
    QApplication app(argc, argv);
    // A ilha só sai pelos sinais e pelo menu: nem ao fechar um diálogo do KIO com as superfícies
    // escondidas, nem ao terminar um job.
    app.setQuitOnLastWindowClosed(false);
    QCoreApplication::setQuitLockEnabled(false);
    app.setApplicationName(QStringLiteral("ilha"));
    // O KWin só anuncia protocolos Wayland privilegiados se a identidade do app tem autorização
    // declarada em ilha.desktop. Isso libera a geometria dos itens da Dock para a animação Kinetic.
    QGuiApplication::setDesktopFileName(QStringLiteral("ilha"));
    quitOnSignals(app);

    SettingsStore options(SettingsStore::defaultFile(), knownOptions());
    // Os textos no idioma escolhido ou no do sistema, antes de qualquer texto. Trocar de idioma
    // faz a Ilha começar de novo, como no mod (SetTextLanguage, 97650): os textos ficam em
    // muitos lugares.
    const int languageChoice = options.value(QStringLiteral("islandLanguage")).toInt();
    const QString language = Languages::resolve(languageChoice, QLocale::system().uiLanguages());
    Languages::install(language);
    // Os números nas Configurações (o "0,8 s" do esconder) no formato do idioma da ilha.
    QLocale::setDefault(Languages::dateLocale(languageChoice, QLocale::system()));

    // Uma Ilha só: a segunda cópia tirava do KWin o script das janelas da primeira (issue 136).
    if (const auto *bus = QDBusConnection::sessionBus().interface();
        bus && bus->isServiceRegistered(KWinWindowState::kService)) {
        std::fprintf(stderr, "%s\n", qPrintable(QCoreApplication::translate("main", "A Ilha já está rodando. Encerrando.")));
        return 2; // ilha.service não reinicia com esta saída
    }

    if (QGuiApplication::platformName() != QLatin1String("wayland")) {
        std::fprintf(stderr, "%s\n",
                     qPrintable(QCoreApplication::translate(
                                    "main", "A Ilha só funciona em uma sessão Wayland (plataforma encontrada: %1). "
                                            "Encerrando.")
                                    .arg(QGuiApplication::platformName())));
        return 2; // ilha.service não reinicia com esta saída
    }
    QObject::connect(&options, &SettingsStore::valueChanged, &app,
                     [&app, languageChoice](const QString &key, const QVariant &value) {
                         if (key == QLatin1String("islandLanguage") && value.toInt() != languageChoice)
                             app.exit(kRestart);
                     });
    // O nome do serviço de notificações o quanto antes, para a Ilha ganhar a corrida do login
    // contra o plasmashell (a opção é aplicada de novo, sem efeito, em bindNotificationOwnership).
    SystemPlasmashellRestarter plasmashellRestarter;
    IslandNotificationServer ownNotifications(QDBusConnection::sessionBus());
    ownNotifications.setRestarter(&plasmashellRestarter);
    ownNotifications.setWanted(options.value(QStringLiteral("islandOwnsNotifications")).toInt() != 0);
    // Os perfis e o backup, e o botão de perfis na pílula.
    Profiles profiles(&options, profileKeys(), resetKeys());
    // As listas do usuário (as anotações), num arquivo ao lado do ilharc, também no backup.
    SettingsStore lists(listsFile(), listOptions());
    profiles.addBackupStore(&lists);
    // A prateleira, num arquivo à parte: nem no backup (mod 67769).
    SettingsStore shelfStore(shelfFile(), shelfOptions());
    // O estado das janelas, que o script do KWin informa, e o atalho de minimizar.
    KWinWindowState windows(QDBusConnection::sessionBus(), kwinScriptFile());
    // O que a Ilha muda fora dela e precisa devolver (a política de foco do KWin): num arquivo à parte,
    // fora de perfis, backup e Redefinir.
    windows.setStateFile(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/ilhaestadorc"));
    KGlobalAccelShortcuts shortcuts;
    // Cor de destaque e modo claro ou escuro do Plasma, e a cor do ícone do aplicativo em
    // primeiro plano.
    PortalSystemColors systemColors(QDBusConnection::sessionBus());
    // O desfoque do vidro: o KWin desfoca a região que a ilha pede (KWindowEffects) e diz se o efeito está carregado.
    KdeWindowBlur windowBlur;
    KwinBlurEffect blurEffect(QDBusConnection::sessionBus());
    AppIconColor windowColor(windows);
    // O som: o servidor PulseAudio (PipeWire) da sessão. Sem ele, o item de volume não aparece.
    PulseSoundSource sound;
    // O nível do som que toca, para o visualizador: a fonte "monitor" da saída padrão, só
    // ouvida com o visualizador ligado ou a linha com a música.
    PulseLevelSource levels;
    // As redes e o Bluetooth da Central de controle: NetworkManager e BlueZ.
    NmNetworkSource network;
    BluezBluetoothSource bluetooth;
    // Os controles do sistema da Central: luz noturna, "Não incomodar" e brilho (interfaces
    // internas do Plasma, testadas ao iniciar), a bateria e os perfis de energia, e os atalhos.
    KWinNightLight nightLight(QDBusConnection::sessionBus());
    PlasmaDoNotDisturb doNotDisturb(QDBusConnection::sessionBus());
    PowerDevilBrightness brightness(QDBusConnection::sessionBus());
    UPowerPowerSource power;
    KioProcessLauncher processes;
    CommandKeysHub commandKeys; // quem quer as teclas dos comandos: todas as ilhas, registradas pela principal (mod: AnyIslandLook, 104590)
    CommandLauncher launcher(QDBusConnection::sessionBus(), processes);
    // O papel de parede de cada tela, pelo plasmashell.
    PlasmaWallpaper plasmaWallpaper(QDBusConnection::sessionBus());
    // Os pendrives, pelo UDisks2 (no barramento do sistema): uma fonte para todas as ilhas.
    UdisksDrives udisks(QDBusConnection::systemBus());
    // Os apps do lançador: os .desktop das pastas XDG, lidos fora da thread da ilha.
    DesktopApps desktopApps(DesktopApps::systemOptions());
    desktopApps.watch();
    // A mesma lista de aplicativos visíveis usada pelo lançador. Nenhum
    // comando, caminho, ícone ou URL da notificação serve como executável.
    QList<LauncherApp> notificationApps;
    QObject::connect(&desktopApps, &DesktopApps::listed, &desktopApps,
                     [&notificationApps](const QList<LauncherApp> &apps) { notificationApps = apps; });
    desktopApps.readAsync();
    // O uso de IA: os arquivos locais do Claude Code e do Codex, lidos só com a opção ligada.
    AiUsageFiles aiUsageFiles(AiUsageFiles::systemOptions());
    // As atualizações: o que o PackageKit já sabe (nada é baixado nem instalado), uma fonte para todas as ilhas.
    PackageUpdates packageUpdates(QDBusConnection::systemBus());
    // As áreas de trabalho virtuais, pelo KWin da sessão: uma fonte para todas as ilhas.
    KwinDesktops kwinDesktops(QDBusConnection::sessionBus());
    // Os layouts do teclado, pelo serviço do Plasma na sessão (org.kde.keyboard): uma fonte para todas as ilhas.
    KeyboardLayouts keyboardLayouts(QDBusConnection::sessionBus(), QStringLiteral("/usr/share/X11/xkb/rules/evdev.xml"));
    // O que foi copiado, pelo Klipper da sessão (org.kde.klipper): uma fonte para todas as ilhas.
    KlipperClipboard klipper(QDBusConnection::sessionBus());
    // O progresso dos trabalhos do KDE e dos apps (a pílula como barra de progresso): observados, sem
    // tomar o lugar do plasmashell. Uma fonte para todas as ilhas.
    JobProgress jobProgress(QDBusConnection::sessionBus());
    // Há quanto tempo o computador está ligado (/proc/uptime), para o aviso do início (mod: 120201).
    double uptime = -1;
    {
        QFile file(QStringLiteral("/proc/uptime"));
        if (file.open(QIODevice::ReadOnly))
            uptime = file.readAll().split(' ').value(0).toDouble();
    }
    // O modo do método de entrada (中/英, あ/A, 가/A), pelo fcitx5 da sessão, se houver.
    InputMethod inputMethod(QDBusConnection::sessionBus());
    // Os indicadores de privacidade: as gravações do servidor de som (o microfone), os processos com a
    // câmera aberta (/proc) e o GeoClue2 (no barramento do sistema); uma fonte de cada para todas as ilhas.
    PulseMicrophoneStreams microphoneStreams;
    MicrophonePrivacy privacyMicrophone(microphoneStreams, QCoreApplication::applicationPid());
    PipeWireCameraClients cameraClients;
    CameraPrivacy privacyCamera(QStringLiteral("/proc"), 1000, &cameraClients);
    LocationPrivacy privacyLocation(QDBusConnection::systemBus());
    // O uso do processador, da memória e da placa e a velocidade da rede: /proc e /sys, medidos só enquanto
    // alguma ilha mostra ou tem o painel aberto; uma fonte para todas as ilhas (mod: a principal mede, 101466).
    NvmlProvider nvml; // a NVML só se abre se a biblioteca existir (decisão 0002)
    UsageSource systemUsage(QStringLiteral("/"), &nvml);
    // O que está tocando: os reprodutores MPRIS da sessão.
    MprisMediaSource media(QDBusConnection::sessionBus());
    // A bandeja: a ilha se registra como hospedeira junto ao watcher da sessão, ao lado do
    // painel do Plasma.
    SniTraySource tray(QDBusConnection::sessionBus());
    // As notificações (decisões 0003 e 0007): a Ilha observa as do Plasma; com "A ilha cuida das
    // notificações e dos sons" ligada, ela é o serviço (o dono, o ownNotifications, pede o nome
    // lá em cima, cedo na partida), responde mensagens no aviso e toca os sons.
    PlasmaNotificationSource notifications(QDBusConnection::sessionBus());
    QtSoundPlayer notificationSounds;
    // As fotos https de quem enviou, só com bannerWebPictures: uma vez por notificação.
    QNetworkAccessManager webNetwork;
    WebPictures webPictures(&webNetwork);
    webPictures.watch(notifications);
    webPictures.watch(ownNotifications);
    bindWebPictures(options, webPictures);
    // O clima, só com islandWeather: uma fonte para todas as ilhas (mod: a principal mede e
    // conta às outras, 102331).
    OpenMeteoWeather weather(&webNetwork);
    // As letras, só com islandLyrics: uma fonte para todas as ilhas (mod: a principal procura
    // para todas, 112689).
    LrclibLyrics lyrics(&webNetwork);
    const bool imperial = QLocale::system().measurementSystem() == QLocale::ImperialUSSystem;
    // O calendário: os eventos do usuário, as agendas .ics e os feriados do país do sistema.
    Agendas agendas;
    // As teclas seguras segundo o compositor: no Wayland o clique e a roda chegam sem elas a
    // uma superfície sem foco de teclado (Ctrl + arrastar um item, Shift + roda no volume).
    KModifierKeyInfo keys;
    ModifierCapsLock capsLock(keys);

    // A lixeira do sistema (a pessoal e as dos volumes), uma só para todas as ilhas; vigiada
    // enquanto a opção da ilha principal está ligada.
    TrashSource trash(TrashSource::systemRoots(), TrashSource::systemStatusFile());
    // O que o botão de energia pede ao sistema: o login1 (barramento do sistema), o bloqueio e o sair
    // do Plasma (da sessão); uma fonte para todas as ilhas.
    SessionPower sessionPower(QDBusConnection::systemBus(), QDBusConnection::sessionBus());
    // Cada ilha (a principal e a de cada outra tela) recebe as mesmas fontes do sistema.
    auto bindIsland = [&](IslandModel &model, SettingsStore &store, bool main) {
        bindOptions(store, model);
        // Os relógios mundiais são os do relógio digital do Plasma, lido e vigiado, nunca escrito (mod: 60341).
        model.worldClocks()->setPlasmaFile(WorldClocksModel::defaultPlasmaFile());
        bindProfiles(profiles, model);
        bindLookSources(systemColors, windowColor, model);
        bindGlass(blurEffect, power, model);
        bindSoundSource(sound, model);
        bindNetworkSource(network, model);
        bindBluetoothSource(bluetooth, model);
        bindNightLightSource(nightLight, model);
        bindDoNotDisturbSource(doNotDisturb, model);
        bindBrightnessSource(brightness, model);
        bindPowerSource(power, model);
        bindLauncher(launcher, model);
        bindMediaSource(media, model);
        bindTraySource(tray, model);
        bindNotificationSource(notifications, model, &ownNotifications);
        // `start`: sem janela aberta, inicia o aplicativo.
        const auto openSender = [&windows, &processes, &notificationApps](const QString &desktopEntry,
                                                                          const QString &appName, bool start) {
            QString id = desktopEntry.trimmed();
            if (id.endsWith(QLatin1String(".desktop"), Qt::CaseInsensitive))
                id.chop(8);
            if ((!desktopEntry.isEmpty() && id.isEmpty()) || id.contains(QLatin1Char('/')))
                return;
            const QString name = appName.trimmed();
            const LauncherApp *match = nullptr;
            for (const LauncherApp &candidate : std::as_const(notificationApps)) {
                const QString key = candidate.id.chopped(8);
                const bool byName = !name.isEmpty() && (candidate.name.compare(name, Qt::CaseInsensitive) == 0
                                                        || key.compare(name, Qt::CaseInsensitive) == 0);
                if (id.isEmpty() ? !byName : key.compare(id, Qt::CaseInsensitive) != 0)
                    continue;
                if (match)
                    return; // Não escolher entre dois aplicativos com o mesmo nome.
                match = &candidate;
            }
            if (!match)
                return;
            const QString key = match->id.chopped(8);
            for (const AppWindow &window : windows.appWindows()) {
                const auto same = [&](const QString &value) {
                    return !value.isEmpty() && (value.compare(key, Qt::CaseInsensitive) == 0
                                                || value.compare(match->wmClass, Qt::CaseInsensitive) == 0);
                };
                if (!window.id.isEmpty() && (same(window.appId) || same(window.windowClass))) {
                    windows.activate(window.id);
                    return;
                }
            }
            if (start)
                DesktopApps::start(*match, processes);
        };
        QObject::connect(model.notifications(), &NotificationsModel::senderRequested, &model,
                         [openSender](const QString &desktopEntry, const QString &appName) {
                             openSender(desktopEntry, appName, true);
                         });
        // Depois da ação padrão: se outra janela tomou a frente (um link no navegador, a pasta de
        // uma captura), fica como está. Senão, a janela do aplicativo sobe; sem janela nenhuma,
        // ele tem três segundos para abrir a sua antes de ser iniciado.
        QObject::connect(model.notifications(), &NotificationsModel::senderExpected, &model,
                         [openSender, &windows, &model](const QString &desktopEntry, const QString &appName) {
                             const QString before = windows.foreground().id;
                             for (const bool start : {false, true}) {
                                 QTimer::singleShot(start ? 3000 : 500, &model, [=, &windows] {
                                     const QString now = windows.foreground().id;
                                     if (now.isEmpty() || now == before)
                                         openSender(desktopEntry, appName, start);
                                 });
                             }
                         });
        bindWeather(options, weather, model, language, imperial);
        bindLyrics(options, lyrics, model);
        // A ilha principal ouve e anota os apps ouvidos; as outras recebem os mesmos picos. A
        // lista dos apps é a da ilha principal, como a das letras.
        bindVisualizer(options, levels, model, main);
        bindFill(jobProgress, power, model, uptime);
        bindLists(lists, model);
        // Os comandos do usuário: a lista no arquivo das listas, abrir pela porta do KIO, as teclas só na principal.
        bindCommands(lists, store, shortcuts, model, processes, main, commandKeys);
        // A prateleira: o mesmo arquivo para todas as ilhas; as miniaturas do cache freedesktop.
        bindShelf(shelfStore, model);
        ShelfModel *shelf = model.shelf();
        shelf->setThumbnailRoot(QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation)
                                + QLatin1String("/thumbnails"));
        QObject::connect(shelf, &ShelfModel::openRequested, &model, [&processes](const QUrl &url) { processes.openUrl(url); });
        // O arquivo arrastado para fora (mod: SHDoDragDrop, 68406): só a ação escolhida, para o app
        // que o recebe copiar ou mover. Depois do evento que o começou, fora dele: o QDrag::exec
        // roda o seu próprio laço até o soltar. No Wayland o arrasto sai de uma superfície de
        // camada como de uma janela (wl_data_device.start_drag, com o botão ainda apertado nela).
        // shortcut: movido, quem apaga o original é o app que recebe (como no Dolphin); um app que
        // só copia deixa o original, sem aviso. Trocar se algum app comum fizer isso.
        QObject::connect(shelf, &ShelfModel::dragRequested, &model, [shelf](const QString &path, int action) {
            QTimer::singleShot(0, shelf, [shelf, path, action] {
                auto *drag = new QDrag(shelf);
                auto *data = new QMimeData;
                data->setUrls({QUrl::fromLocalFile(path)});
                drag->setMimeData(data);
                // A figura sob o cursor: a miniatura, ou o ícone do tipo (no mod, a do Explorador).
                // (Lida já reduzida: a miniatura pode ser a própria foto.)
                QImage picture;
                for (const QVariant &file : shelf->files())
                    if (file.toMap().value(QStringLiteral("path")).toString() == path) {
                        QImageReader reader(file.toMap().value(QStringLiteral("thumb")).toUrl().toLocalFile());
                        if (reader.canRead())
                            reader.setScaledSize(reader.size().scaled(64, 64, Qt::KeepAspectRatio));
                        picture = reader.read();
                    }
                drag->setPixmap(!picture.isNull()
                                    ? QPixmap::fromImage(picture)
                                    : QIcon::fromTheme(QMimeDatabase().mimeTypeForFile(path).iconName(),
                                                       QIcon::fromTheme(QStringLiteral("unknown"))).pixmap(32, 32));
                shelf->dragDone(drag->exec(Qt::DropAction(action), Qt::DropAction(action)));
            });
        });
        // O botão de copiar de uma anotação (mod: CopyTextToClipboard, 51330).
        QObject::connect(model.notes(), &NotesModel::copyRequested, &model,
                         [](const QString &text) { QGuiApplication::clipboard()->setText(text); });
        // Os papéis de parede: a pasta nas configurações da ilha principal, para todas as ilhas; as
        // miniaturas do cache freedesktop.
        bindWallpapers(options, model);
        // A lixeira: a contagem a todas as ilhas, e abrir é com o gerenciador de arquivos (mod:
        // ShellExecute, 62723).
        bindRecycleBin(trash, model);
        bindPower(sessionPower, model);
        QObject::connect(model.recycleBin(), &RecycleBinModel::openRequested, &model, [&processes](const QUrl &url) { processes.openUrl(url); });
        // Os pendrives: abrir no gerenciador de arquivos, o aviso de um conectado só na principal.
        bindDrives(udisks, store, model, main, [&processes](const QUrl &url) { processes.openUrl(url); });
        // O lançador de apps: abre pelo Exec do .desktop; a pasta do programa, no gerenciador de arquivos.
        bindAppLauncher(desktopApps, options, model, [&processes](const LauncherApp &app) { return DesktopApps::start(app, processes); },
                     [](const LauncherApp &app) {
                         DBusCalls::showInFileManager(QDBusConnection::sessionBus(), QUrl::fromLocalFile(app.file).toString());
                         return true;
                     });
        // As atualizações: "Atualizar" pede ao PackageKit (só ao clique); sem resposta dele, abre o Discover na página delas.
        // No Gurim OS, a lista é a do Gurim Update e quem instala é ele (com simulação e grupos de risco); o
        // fim da lista abre o Gurim Update e a Gurim Store (o pacote lume-store), no lugar do Discover.
        const QString gurimUpdate = QStandardPaths::findExecutable(QStringLiteral("gurim-update"));
        const QString gurimStore = QStandardPaths::findExecutable(QStringLiteral("lume-store"));
        if (!gurimUpdate.isEmpty())
            packageUpdates.useGurimUpdate(gurimUpdate);
        bindUpdates(packageUpdates, store, options, model,
                    [&processes, gurimUpdate] {
                        if (!gurimUpdate.isEmpty())
                            processes.run(gurimUpdate, {});
                        else
                            processes.run(QStringLiteral("plasma-discover"), {QStringLiteral("--mode"), QStringLiteral("Update")});
                    },
                    gurimStore.isEmpty() ? std::function<void()>() : std::function<void()>([&processes, gurimStore] { processes.run(gurimStore, {}); }));
        // O uso de IA: lido dos arquivos do Claude Code e do Codex; "Copiar a linha" põe a linha da
        // linha de status do Claude Code na área de transferência (mod: CopyTextToClipboard, 63614).
        bindAiUsage(aiUsageFiles, model, [](const QString &text) {
            QGuiApplication::clipboard()->setText(text);
            return true;
        });
        // As áreas de trabalho: o aviso de uma trocada só na principal.
        bindDesktops(kwinDesktops, store, model, main);
        bindTilingDesktops(kwinDesktops, model);
        // O idioma do teclado: a bolha de uma troca só na principal; "Configurações de idioma" abre
        // o teclado nas Configurações do Sistema (mod: ms-settings:regionlanguage, 64550).
        // O balão do que foi copiado (mod: OnClipboardChanged, 111682): só lê o Klipper com a opção ligada.
        bindClipboard(klipper, store, model);
        bindKeyboard(keyboardLayouts, inputMethod, store, model, main,
                     [&processes] { processes.run(QStringLiteral("systemsettings"), {QStringLiteral("kcm_keyboard")}); });
        // Os indicadores de privacidade: o clique abre a página mais próxima da do mod (118403) nas
        // Configurações do Sistema: o Som para o microfone e, se a instalação tem, as permissões dos apps
        // Flatpak (kcm_flatpak) para a câmera e a localização; senão a janela geral.
        bindPrivacy(privacyMicrophone, privacyCamera, privacyLocation, store, model, [&processes](const QString &kind) {
            openPrivacySettings(processes, kind,
                                !QStandardPaths::locate(QStandardPaths::ApplicationsLocation, QStringLiteral("kcm_flatpak.desktop")).isEmpty());
        });
        bindUsage(systemUsage, model);
        model.wallpapers()->setThumbnailRoot(QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation)
                                             + QLatin1String("/thumbnails"));
        // As pastas e lugares: os fixados, os ícones e a ordem nas configurações da ilha principal,
        // para todas as ilhas; o que elas pedem fora da ilha, aqui.
        useSystemFolders(*model.folders());
        bindFolders(options, model);
        bindFoldersKio(*model.folders());
        FoldersModel *folders = model.folders();
        QObject::connect(folders, &FoldersModel::openRequested, &model, [&processes](const QUrl &url) { processes.openUrl(url); });
        QObject::connect(folders, &FoldersModel::runRequested, &model, [&processes](const QStringList &command) {
            processes.run(command.value(0), command.mid(1));
        });
        // Copiar o arquivo (para colar no gerenciador de arquivos) e o caminho (mod: CopyFileToClipboard
        // e CopyTextToClipboard, 70478).
        QObject::connect(folders, &FoldersModel::copyFileRequested, &model, [](const QString &path) {
            auto *data = new QMimeData;
            data->setUrls({QUrl::fromLocalFile(path)});
            data->setText(path);
            QGuiApplication::clipboard()->setMimeData(data);
        });
        QObject::connect(folders, &FoldersModel::copyTextRequested, &model,
                         [](const QString &text) { QGuiApplication::clipboard()->setText(text); });
        // O arquivo arrastado para fora (mod: StartFileDrag, 69784): só a ação escolhida, para o
        // app que o recebe copiar ou mover. Depois do clique que o começou, fora dele: o
        // QDrag::exec roda o seu próprio laço até o soltar.
        // shortcut: movido, quem apaga o original é o app que recebe (como no Dolphin); um app
        // que só copia deixa o original, sem aviso. Trocar se algum app comum fizer isso.
        QObject::connect(folders, &FoldersModel::dragRequested, &model, [folders](const QString &path, int action) {
            QTimer::singleShot(0, folders, [folders, path, action] {
                auto *drag = new QDrag(folders);
                auto *data = new QMimeData;
                data->setUrls({QUrl::fromLocalFile(path)});
                drag->setMimeData(data);
                drag->setPixmap(QIcon::fromTheme(QMimeDatabase().mimeTypeForFile(path).iconName(),
                                                 QIcon::fromTheme(QStringLiteral("unknown"))).pixmap(32, 32));
                drag->exec(Qt::DropAction(action), Qt::DropAction(action));
                folders->dragDone();
            });
        });
        // islandScreenshotFolder: o clique no aviso de uma captura a mostra no gerenciador de
        // arquivos.
        QObject::connect(model.notifications(), &NotificationsModel::fileShowRequested, &model,
                         [](const QString &file) { DBusCalls::showInFileManager(QDBusConnection::sessionBus(), file); });
        // Os avisos: "Não incomodar" (o sino vira lua, o botão do meio troca), os avisos de
        // estado da energia e do Bluetooth, e o do Caps Lock.
        bindNoticeSources(doNotDisturb, power, bluetooth, capsLock, model);
        bindCalendar(store, agendas, model, [] { return QDateTime::currentDateTime(); },
                     QLocale::territoryToCode(QLocale::system().territory()),
                     Languages::dateLocale(languageChoice, QLocale::system()).name());
        model.setNow(QDateTime::currentDateTime(), TimerModel::monotonicSeconds());
    };
    IslandModel model;
    bindIsland(model, options, true);
    bindRecycleWatch(options, trash);
    // O timer e os alarmes: um só, o da ilha principal, que avisa e toca (mod: 114132 e 114227).
    bindTimer(options, model);
    // O que corria antes de a Ilha começar de novo (o idioma mudou), como o mod o mantém (60560):
    // vem pelo ambiente do execv, e sai dele para não ir aos programas que a ilha abre.
    model.timer()->restoreState(qEnvironmentVariable(kTimerState));
    qunsetenv(kTimerState);
    // Só a ilha principal toca: uma por tela tocaria o mesmo som várias vezes.
    QObject::connect(model.notifications(), &NotificationsModel::soundRequested, &notificationSounds,
                     &QtSoundPlayer::play);
    QObject::connect(model.notifications(), &NotificationsModel::soundStopRequested, &notificationSounds,
                     &QtSoundPlayer::stop);
    std::map<QString, std::unique_ptr<OtherIsland>> others;
    // O atalho de minimizar vale para as ilhas de todas as telas (mod: 118683).
    bindShortcut(options, shortcuts, model, [&model, &others] {
        QList<IslandModel *> all{&model};
        for (auto &[name, other] : others)
            all << &other->model;
        return all;
    });
    auto forEachModel = [&model, &others](auto f) {
        f(model);
        for (auto &[name, other] : others)
            f(other->model);
    };

    // Um décimo de segundo: a menor espera para esconder é de dois.
    QTimer clock;
    QElapsedTimer elapsed;
    elapsed.start();
    QObject::connect(&clock, &QTimer::timeout, &model, [&forEachModel, &elapsed] {
        const double dt = elapsed.restart() / 1000.0;
        const QDateTime now = QDateTime::currentDateTime();
        const double monotonic = TimerModel::monotonicSeconds();
        forEachModel([dt, &now, monotonic](IslandModel &island) {
            island.setNow(now, monotonic);
            island.advanceTime(dt);
        });
    });
    clock.start(100);

    auto updateKeys = [&keys, &forEachModel] {
        int held = 0;
        if (keys.isKeyPressed(Qt::Key_Control))
            held |= Qt::ControlModifier;
        if (keys.isKeyPressed(Qt::Key_Shift))
            held |= Qt::ShiftModifier;
        forEachModel([held](IslandModel &island) { island.setProperty("heldModifiers", held); });
    };
    QObject::connect(&keys, &KModifierKeyInfo::keyPressed, &model, updateKeys);
    updateKeys();

    // Os ícones: o pacote embutido e, na pasta de dados, os pacotes que o usuário baixar.
    IconResolver icons(IconResolver::defaultDataDir());
    QObject::connect(&icons, &IconResolver::openFolderRequested, &app, [&processes](const QString &folder) {
        processes.openUrl(QUrl::fromLocalFile(folder));
    });

    // As telas e as ilhas nelas (aba Monitores). A principal nasce na tela principal do
    // sistema e vai para a escolhida logo depois.
    Monitors monitors(&options);
    // Gurim OS: o menu global do estilo Painel. Fica antes das ilhas, que o recebem pelo contexto.
    GlobalMenu globalMenu;
    globalMenuForIslands() = &globalMenu;
    SystemMenu systemMenu;
    systemMenuForIslands() = &systemMenu;
    IslandOnScreen main(model, windows, icons, windowBlur, QGuiApplication::primaryScreen());
    if (!main.ready())
        return 1;
    QObject::connect(&model, &IslandModel::sceneChanged, &globalMenu, [&] { globalMenu.setEnabled(model.panelMode()); });
    globalMenu.setEnabled(model.panelMode());
    // O menu aberto: uma superfície da tela inteira por cima de tudo (como o menu da dock), na tela
    // da ilha principal; some ao fechar.
    // O mesmo para o menu do logo (SystemMenu), separado: cada um tem a sua superfície e o seu estado.
    std::unique_ptr<QQuickView> globalMenuOver, systemMenuOver;
    auto showOpenMenu = [&](auto *menu, std::unique_ptr<QQuickView> &slot, const QString &scope) {
      QObject::connect(menu, &std::remove_pointer_t<decltype(menu)>::openChanged, menu, [&, menu, scope, over = &slot] {
        std::unique_ptr<QQuickView> &globalMenuOver = *over;
        const bool open = !menu->openKey().isEmpty();
        // A tela do botão clicado (cada monitor tem a sua barra); sem ela, a da ilha principal.
        QScreen *screen = main.screen() ? main.screen() : QGuiApplication::primaryScreen();
        for (QScreen *candidate : QGuiApplication::screens())
            if (!menu->screen().isEmpty() && candidate->name() == menu->screen())
                screen = candidate;
        if (!globalMenuOver && open) {
            globalMenuOver = std::make_unique<QQuickView>();
            auto *layer = LayerShellQt::Window::get(globalMenuOver.get());
            layer->setAnchors(LayerShellQt::Window::Anchors(LayerShellQt::Window::AnchorTop | LayerShellQt::Window::AnchorBottom
                                                             | LayerShellQt::Window::AnchorLeft | LayerShellQt::Window::AnchorRight));
            layer->setExclusiveZone(-1);
            layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityOnDemand);
            layer->setLayer(LayerShellQt::Window::LayerOverlay);
            layer->setScope(scope);
            globalMenuOver->setScreen(screen);
            layer->setScreen(screen);
            installIcons(globalMenuOver->engine(), &icons);
            globalMenuOver->engine()->addImageProvider(QStringLiteral("app"), new AppIconProvider);
            installLook(*globalMenuOver, &model);
            globalMenuOver->setColor(Qt::transparent);
            globalMenuOver->setResizeMode(QQuickView::SizeRootObjectToView);
            globalMenuOver->setInitialProperties({{QStringLiteral("fonte"), QVariant::fromValue(static_cast<QObject *>(menu))},
                                                  {QStringLiteral("aparencia"), QVariant::fromValue(static_cast<QObject *>(model.look()))},
                                                  {QStringLiteral("nivel"), model.animationLevel()}});
            globalMenuOver->setSource(QUrl(QStringLiteral("qrc:/ilha/MenuGlobalAberto.qml")));
            if (globalMenuOver->status() != QQuickView::Ready) {
                globalMenuOver.reset();
                return;
            }
            // A janela fica até o menu terminar de fechar (a animação é a dos painéis da ilha): o aviso
            // do QML (aMostraChanged) dispara um timer, que acerta a visibilidade.
            QQuickView *over = globalMenuOver.get();
            auto *showWhileAnimating = new QTimer(over);
            showWhileAnimating->setSingleShot(true);
            showWhileAnimating->setInterval(0);
            QObject::connect(showWhileAnimating, &QTimer::timeout, over, [over] {
                const bool shown = over->rootObject()->property("aMostra").toBool();
                if (over->isVisible() != shown)
                    over->setVisible(shown);
            });
            QObject::connect(over->rootObject(), SIGNAL(aMostraChanged()), showWhileAnimating, SLOT(start()));
        }
        if (!globalMenuOver)
            return;
        globalMenuOver->rootObject()->setProperty("nivel", model.animationLevel());
        // Aberto noutra tela: a superfície do layer-shell só troca de tela escondida.
        if (open && globalMenuOver->screen() != screen) {
            globalMenuOver->setVisible(false);
            globalMenuOver->setScreen(screen);
            LayerShellQt::Window::get(globalMenuOver.get())->setScreen(screen);
        }
        if (open) {
            globalMenuOver->setVisible(true);
            globalMenuOver->requestActivate();
        }
    });
    };
    showOpenMenu(&globalMenu, globalMenuOver, QStringLiteral("menu-global"));
    showOpenMenu(&systemMenu, systemMenuOver, QStringLiteral("menu-do-sistema"));
    // A troca pedida por uma ilha, na tela dela; a próxima espera esta acabar (mod 111394).
    auto bindWallpaperChange = [&plasmaWallpaper](IslandModel &island, IslandOnScreen &onScreen) {
        QObject::connect(island.wallpapers(), &WallpapersModel::changeRequested, &island,
                         [&plasmaWallpaper, &onScreen, wallpapers = QPointer(island.wallpapers())](const QString &path, int transition) {
                             onScreen.changeWallpaper(plasmaWallpaper, path, transition, [wallpapers] {
                                 if (wallpapers)
                                     wallpapers->changeDone();
                             });
                         });
    };
    bindWallpaperChange(model, main);
    auto refreshWallpaperTone = [&plasmaWallpaper](IslandModel &island, QScreen *screen) {
        if (!screen)
            return;
        plasmaWallpaper.readLook(screen->geometry(), [&island](const PlasmaWallpaper::Look &look) {
            island.look()->setBrightWallpaper(look.brightWallpaper);
            island.look()->setWallpaperBands(look.topLuma, look.bottomLuma);
        });
    };
    refreshWallpaperTone(model, main.screen());
    // O Plasma atualiza este arquivo ao trocar o papel de parede pela área de trabalho. A
    // amostragem ocorre só na troca, em 32×32 pixels, nunca em um ciclo de renderização.
    QFileSystemWatcher wallpaperConfigWatcher;
    QTimer wallpaperConfigDebounce;
    wallpaperConfigDebounce.setSingleShot(true);
    wallpaperConfigDebounce.setInterval(350);
    const QString wallpaperConfig = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
        + QStringLiteral("/plasma-org.kde.plasma.desktop-appletsrc");
    if (QFileInfo::exists(wallpaperConfig))
        wallpaperConfigWatcher.addPath(wallpaperConfig);
    QObject::connect(&wallpaperConfigWatcher, &QFileSystemWatcher::fileChanged, &wallpaperConfigDebounce,
                     [&wallpaperConfigDebounce] { wallpaperConfigDebounce.start(); });
    QObject::connect(&wallpaperConfigDebounce, &QTimer::timeout, &app, [&] {
        if (QFileInfo::exists(wallpaperConfig) && !wallpaperConfigWatcher.files().contains(wallpaperConfig))
            wallpaperConfigWatcher.addPath(wallpaperConfig);
        refreshWallpaperTone(model, main.screen());
        for (auto &[name, other] : others)
            refreshWallpaperTone(other->model, other->windows->screen());
    });
    // Os seletores de pasta e de cor, fora do painel: a superfície dos painéis cobre a tela na camada de
    // cima, e um seletor modal filho dela abria atrás, com a tela inteira sem clique. O painel
    // fecha e o seletor do sistema abre sozinho, sem prender nada.
    auto pickFolder = [](IslandModel &island, const QString &title, QObject *owner, std::function<void(const QUrl &)> picked) {
        island.closePanel();
        auto *dialog = new QFileDialog(nullptr, title);
        dialog->setFileMode(QFileDialog::Directory);
        dialog->setOption(QFileDialog::ShowDirsOnly);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        QObject::connect(dialog, &QFileDialog::urlSelected, owner, picked);
        dialog->show();
        dialog->raise();
        dialog->activateWindow(); // à frente das outras janelas, se o KWin deixar
    };
    auto bindFolderPickers = [pickFolder](IslandModel &island) {
        WallpapersModel *wallpapers = island.wallpapers();
        QObject::connect(wallpapers, &WallpapersModel::pickFolderRequested, &island, [pickFolder, &island, wallpapers] {
            pickFolder(island, QCoreApplication::translate("PapeisDeParede", "A pasta com seus papéis de parede"), wallpapers,
                       [wallpapers](const QUrl &folder) {
                           wallpapers->folderPicked(folder);
                           emit wallpapers->openPanelRequested(); // de volta ao painel, com as imagens da pasta
                       });
        });
        FoldersModel *folders = island.folders();
        QObject::connect(folders, &FoldersModel::pickFolderRequested, &island, [pickFolder, &island, folders] {
            pickFolder(island, QCoreApplication::translate("Pastas", "Fixar uma pasta na ilha"), folders,
                       [folders](const QUrl &folder) { folders->addPin(folder); });
        });
        QObject::connect(folders, &FoldersModel::pickColorRequested, &island, [&island, folders](const QString &pin, const QColor &start) {
            island.closePanel();
            auto *dialog = new QColorDialog(start);
            dialog->setWindowTitle(QCoreApplication::translate("Pastas", "Ícone e cor"));
            dialog->setAttribute(Qt::WA_DeleteOnClose);
            QObject::connect(dialog, &QColorDialog::colorSelected, folders, [folders, pin](const QColor &color) {
                folders->setLook(pin, folders->lookOf(pin).value(QStringLiteral("glyph")).toInt(), int(color.rgb() & 0xffffff));
            });
            dialog->show();
            dialog->raise();
            dialog->activateWindow();
        });
    };
    bindFolderPickers(model);

    // As Configurações: uma janela comum (não layer-shell), criada no primeiro pedido.
    std::unique_ptr<QQuickView> settings;
    OptionsCatalog catalog(&options);
    catalog.setLanguage(language);
    bindIcons(options, icons, &catalog);
    bindWindowStateOptions(model, catalog);
    bindControlOptions(model, catalog);
    bindVisualizerOptions(levels, catalog);
    bindFillOptions(jobProgress, power, catalog);
    bindGlassOptions(blurEffect, power, catalog);
    // O clique no vidro fosco sem o efeito Desfoque abre a página dos efeitos: só abre, nunca muda (decisão 0006).
    QObject::connect(&catalog, &OptionsCatalog::settingsPageRequested, &catalog,
                     [&processes](const QString &page) { processes.run(QStringLiteral("systemsettings"), {page}); });
    bindWallpaperOptions(plasmaWallpaper, catalog);
    bindDrivesOptions(udisks, catalog);
    bindUpdatesOptions(packageUpdates, catalog);
    bindDesktopsOptions(kwinDesktops, catalog);
    bindKeyboardOptions(keyboardLayouts, catalog);
    bindClipboardOptions(klipper, catalog);
    bindPowerOptions(sessionPower, catalog);
    bindPrivacyOptions(privacyMicrophone, privacyCamera, privacyLocation, catalog);
    bindUsageOptions(systemUsage, catalog);
    bindNotificationOptions(model, catalog);
    bindNotificationOwnership(options, ownNotifications, catalog);
    // Os apps usados há pouco, para "Posição e ícones por app".
    // O mesmo app liga o perfil dele, se tem um (o lápis de um perfil).
    QObject::connect(&windows, &WindowStateSource::changed, &catalog, [&windows, &catalog, &profiles] {
        catalog.noteForegroundApp(windows.foreground().appId);
        profiles.noteForegroundApp(windows.foreground().appId);
    });
    Logs logs(&options, &monitors, profileKeys());
    auto openSettings = [&settings, &catalog, &icons, &model, &profiles, &monitors, &logs, &windowBlur] {
        if (!settings) {
            settings = std::make_unique<QQuickView>();
            loadSettingsWindow(*settings, &catalog, &icons, &model, &profiles, &monitors, &logs, &windowBlur);
        }
        settings->show();
        settings->raise();
        settings->requestActivate();
    };
    QObject::connect(&model, &IslandModel::settingsRequested, &app, openSettings);
    // Os links do Sobre das Configurações abrem no navegador, fora do serviço da ilha.
    QObject::connect(&model, &IslandModel::linkRequested, &app, [&processes](const QUrl &url) { processes.openUrl(url); });

    // A principal espera enquanto está em uso: um painel aberto, um aviso, um arraste.
    monitors.setBusy([&model] {
        return !model.openPanel().isEmpty() || model.notifications()->bannerShown() || model.dragging();
    });
    QObject::connect(&model, &IslandModel::sceneChanged, &monitors,
                     [&monitors, &model] { monitors.setNotches(model.notchCount() > 0); });
    monitors.setNotches(model.notchCount() > 0);
    auto profileIds = [&monitors, &profiles] { monitors.setProfileIds(profiles.ids()); };
    QObject::connect(&profiles, &Profiles::changed, &monitors, profileIds);
    profileIds();
    QObject::connect(&windows, &WindowStateSource::changed, &monitors,
                     [&monitors, &windows] { monitors.setMouseScreen(windows.mouseScreen()); });
    // As ilhas que devem existir, criadas, mudadas de tela ou tiradas. Ao iniciar, a principal
    // vai para a sua tela sem deslizar.
    // A dock (decisão 0008): uma por tela onde ela cabe, criada e tirada com a opção, as telas das
    // ilhas e o lugar de cada ilha. A aba Dock diz quando a ilha ocupa a borda de baixo (a opção
    // esmaece) e quando há um painel do Plasma nela. Com a dock à mostra, todos os painéis do
    // Plasma saem, e voltam quando ela desliga (decisão 0009).
    SystemPlasmaPanels plasmaPanels;
    DockModel dock;
    bindDock(desktopApps, options, dock, blurEffect, power,
             [&processes](const LauncherApp &app) { return DesktopApps::start(app, processes); }, systemMimeappsFiles());
    bindDockWindows(windows, dock);
    // Gurim OS: a barra do layout Gurim 11 mostra o uso do processador, que só é medido se alguém o pede.
    auto cpuForBar = [&options, &model, &dock] {
        const bool bar = options.value(QStringLiteral("dockOn")).toInt() != 0
                         && options.value(QStringLiteral("dockBar")).toInt() != 0;
        const QStringList items = dock.barItems();
        model.usage()->setForBar(bar && (items.contains(QStringLiteral("cpu")) || items.contains(QStringLiteral("ram"))),
                                 bar && items.contains(QStringLiteral("vram")), bar && items.contains(QStringLiteral("velocidade")));
    };
    QObject::connect(&options, &SettingsStore::valueChanged, model.usage(), [cpuForBar](const QString &key) {
        if (key == QLatin1String("dockOn") || key == QLatin1String("dockBar"))
            cpuForBar();
    });
    QObject::connect(&dock, &DockModel::barItemsChanged, model.usage(), cpuForBar);
    cpuForBar();
    dock.setActionStarter([&processes](const LauncherApp &app, const QString &action) { return DesktopApps::startAction(app, action, processes); });
    // Propriedades sem prender o clique: modal, a janela rodaria dentro do tratador do QML, e o menu que
    // fecha no meio dele derrubava a Ilha.
    const auto abrirPropriedades = [&dock](const QString &caminho) {
        QTimer::singleShot(0, &dock, [url = QUrl::fromLocalFile(caminho)] { KPropertiesDialog::showDialog(url, nullptr, false); });
    };
    // Gurim OS: os itens a mais do menu de um app (dock e grade).
    QObject::connect(&dock, &DockModel::appCommandRequested, &dock,
                     [&processes, abrirPropriedades](const QString &command, const QString &desktopPath, const QString &file) {
                         if (command == QLatin1String("desktop")) {
                             const QString dir = QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
                             QDir().mkpath(dir);
                             const QString destino = dir + QLatin1Char('/') + QFileInfo(desktopPath).fileName();
                             QFile::remove(destino);
                             if (QFile::copy(desktopPath, destino))
                                 QFile::setPermissions(destino, QFile::permissions(destino) | QFileDevice::ExeOwner | QFileDevice::WriteOwner);
                         } else if (command == QLatin1String("folder")) {
                             processes.openUrl(QUrl::fromLocalFile(QFileInfo(file).absolutePath()));
                         } else if (command == QLatin1String("shortcut")) {
                             KIO::highlightInFileManager({QUrl::fromLocalFile(desktopPath)});
                         } else if (command == QLatin1String("edit")) {
                             QProcess::startDetached(QStringLiteral("kmenuedit"), {QFileInfo(desktopPath).fileName()});
                         } else if (command == QLatin1String("properties")) {
                             abrirPropriedades(desktopPath);
                         } else if (command == QLatin1String("uninstall")) {
                             QProcess::startDetached(QStringLiteral(ILHA_LIBEXEC "/ilha-desinstalar"), {desktopPath});
                         } else if (command == QLatin1String("fopen")) {
                             processes.openUrl(QUrl::fromLocalFile(desktopPath));
                         } else if (command == QLatin1String("ffolder")) {
                             KIO::highlightInFileManager({QUrl::fromLocalFile(desktopPath)});
                         } else if (command == QLatin1String("fcopy")) {
                             QGuiApplication::clipboard()->setText(desktopPath);
                         } else if (command == QLatin1String("fprops")) {
                             abrirPropriedades(desktopPath);
                         }
                     });
    // "Mover para a pasta…" e "Renomear a pasta…": o nome vem de uma caixa do kdialog.
    QObject::connect(&dock, &DockModel::folderNameRequested, &dock, [&dock](const QString &id) {
        const bool renomear = id.startsWith(QLatin1String("pasta:"));
        const QStringList pastas = dock.userFolders();
        auto *proc = new QProcess(&dock);
        QStringList args{QStringLiteral("--title"), renomear ? QObject::tr("Renomear a pasta") : QObject::tr("Mover para a pasta")};
        if (renomear)
            args << QStringLiteral("--inputbox") << QObject::tr("Novo nome da pasta:") << id.mid(6);
        else
            args << QStringLiteral("--inputbox")
                 << (pastas.isEmpty() ? QObject::tr("Nome da pasta nova:")
                                      : QObject::tr("Nome da pasta (as suas: %1):").arg(pastas.join(QStringLiteral(", "))))
                 << (pastas.isEmpty() ? QString() : pastas.constFirst());
        QObject::connect(proc, &QProcess::finished, proc, [proc, &dock, id, renomear](int code) {
            const QString nome = QString::fromUtf8(proc->readAllStandardOutput()).trimmed();
            if (code == 0 && !nome.isEmpty()) {
                if (renomear)
                    dock.renameFolder(id.mid(6), nome);
                else
                    dock.moveToFolder(id, nome);
            }
            proc->deleteLater();
        });
        proc->start(QStringLiteral("kdialog"), args);
    });
    // A lixeira da dock usa a contagem e a pergunta do "Esvaziar" da lixeira da ilha principal.
    bindDockTrash(options, dock, *model.recycleBin(), [&processes] {
                      // O Files aceita URIs do GVfs, mas não se registra como
                      // tratador de trash: no KIO. Abra-o em seu próprio escopo.
                      if (qEnvironmentVariable("XDG_CURRENT_DESKTOP").split(QLatin1Char(':')).contains(QStringLiteral("Gurim"))) {
                          const QString files = QStringLiteral("/usr/bin/gurim-files");
                          if (QFileInfo(files).isExecutable() && processes.run(files, {QStringLiteral("trash:///")}))
                              return;
                      }
                      processes.openUrl(QUrl(QStringLiteral("trash:/")));
                  },
                  [](const QList<QUrl> &files) {
                      // Pelo KIO, como o Dolphin: vai para a lixeira certa de cada volume e dá para restaurar.
                      KJob *job = KIO::trash(files, KIO::HideProgressInfo);
                      QObject::connect(job, &KJob::result, job, [](KJob *j) {
                          if (j->error())
                              qWarning().noquote() << "ilha: não foi para a lixeira -" << j->errorString();
                      });
                  });
    std::map<QString, std::unique_ptr<DockOnScreen>> docks;
    DockMinimizeGeometry dockGeometry(&app);
    DockLauncherControl launcherControl;
    QDBusConnection sessionBus = QDBusConnection::sessionBus();
    if (sessionBus.registerService(QStringLiteral("org.gurim.ilha"))
        && sessionBus.registerObject(QStringLiteral("/Ilha"), &launcherControl, QDBusConnection::ExportAllSlots)) {
        launcherControl.toggle = [&docks] {
            if (!docks.empty())
                docks.begin()->second->toggleLauncher();
        };
    } else {
        qWarning() << "ilha: não foi possível registrar o atalho Super no D-Bus:" << sessionBus.lastError().message();
    }
    // Tecla Windows sozinha → GurimPad. O KWin 6 não lê mais o [ModifierOnlyShortcuts] do kwinrc: a
    // tecla Meta sozinha virou um atalho global como os outros, do KGlobalAccel, e de fábrica é do
    // lançador do Plasma ("activate application launcher"). Com a dock e o botão do GurimPad, a Ilha
    // fica com ela; se o usuário deu a tecla Meta a outra coisa, ela continua lá.
    auto *gurimPad = new QAction(&app);
    gurimPad->setObjectName(QStringLiteral("abrir-gurimpad"));
    gurimPad->setText(QCoreApplication::translate("main", "Abrir o GurimPad"));
    gurimPad->setProperty("componentName", QStringLiteral("ilha"));
    gurimPad->setProperty("componentDisplayName", QStringLiteral("Ilha"));
    QObject::connect(gurimPad, &QAction::triggered, &launcherControl, &DockLauncherControl::openLauncher);
    {
        const QKeySequence meta(Qt::Key_Meta);
        const bool comLancador = options.value(QStringLiteral("dockOn")).toInt() != 0
            && options.value(QStringLiteral("dockLauncher")).toInt() != 0;
        bool livre = true;
        for (const KGlobalShortcutInfo &dono : KGlobalAccel::globalShortcutsByKey(meta)) {
            const bool doPlasma = dono.componentUniqueName() == QLatin1String("plasmashell")
                && dono.uniqueName() == QLatin1String("activate application launcher");
            const bool daIlha = dono.componentUniqueName() == QLatin1String("ilha");
            if (!doPlasma && !daIlha)
                livre = false;
        }
        KGlobalAccel::self()->setDefaultShortcut(gurimPad, {meta}, KGlobalAccel::NoAutoloading);
        if (comLancador && livre) {
            KGlobalAccel::stealShortcutSystemwide(meta);
            KGlobalAccel::self()->setShortcut(gurimPad, {meta}, KGlobalAccel::NoAutoloading);
        } else {
            KGlobalAccel::self()->setShortcut(gurimPad, {}, KGlobalAccel::NoAutoloading);
        }
    }
    QString dockNote; // a nota só vai ao catálogo quando muda: cada ida refaz as linhas das Configurações
    auto updateDocks = [&] {
        QScreen *primary = QGuiApplication::primaryScreen();
        const auto islandAtBottom = [&](const QString &screen) {
            if (main.screen() && main.screen()->name() == screen)
                return model.atBottom();
            const auto other = others.find(screen);
            return other != others.end() && other->second->model.atBottom();
        };
        const DockScreens screens = dockScreens(monitors.islands(), options.value(QStringLiteral("dockPrimaryOnly")).toInt() != 0,
                                                monitors.mode() == Monitors::FollowMouse, primary ? primary->name() : QString(),
                                                islandAtBottom);
        catalog.setFact(QStringLiteral("dockNoRoom"), screens.noRoom());
        QStringList withPanel;
        for (const QString &name : screens.wanted)
            if (QScreen *screen = screenNamed(name); screen && panelAtBottom(screen->geometry(), windows.plasmaPanels()))
                withPanel << name;
        const QString note = withPanel.isEmpty()
            ? QString()
            : QCoreApplication::translate("bindings", "Há um painel do Plasma na borda de baixo (%1): a dock fica junto dele. "
                                                      "Com \"Tirar os painéis do Plasma\" ligado, ele sai enquanto a dock está à mostra")
                  .arg(withPanel.join(QStringLiteral(", ")));
        if (note != dockNote) {
            dockNote = note;
            catalog.setSourceNote({QStringLiteral("pref:DockOn")}, note);
        }
        for (auto it = docks.begin(); it != docks.end();) {
            const bool keep = dock.on() && screens.shown.contains(it->first) && it->second->screen() == screenNamed(it->first);
            it = keep ? std::next(it) : docks.erase(it);
        }
        // Nada disto ao encerrar a Ilha: o painel fica guardado até a dock desligar.
        const bool shown = std::any_of(screens.shown.begin(), screens.shown.end(), [](const QString &name) { return screenNamed(name); });
        // Um de cada vez no plasmashell: numa instalação nova ele ainda está sendo reiniciado pelas
        // notificações. O availableChanged do fim do reinício chama de novo.
        if (!ownNotifications.restarting()) {
            switch (dockPanelSwitch(dock.on(), options.value(QStringLiteral("dockHidePanel")).toInt() != 0, shown)) {
            case PanelSwitch::Hide: plasmaPanels.hide(); break;
            case PanelSwitch::Restore: plasmaPanels.restore(); break;
            case PanelSwitch::Leave: break;
            }
        }
        if (!dock.on())
            return;
        for (const QString &name : screens.shown) {
            QScreen *screen = screenNamed(name);
            if (screen && !docks.count(name))
                docks[name] = std::make_unique<DockOnScreen>(dock, model, icons, windowBlur, screen, options, windows, dockGeometry);
        }
    };
    QTimer dockTimer;
    dockTimer.setSingleShot(true);
    dockTimer.setInterval(0);
    QObject::connect(&dockTimer, &QTimer::timeout, &app, updateDocks);
    QObject::connect(&dock, &DockModel::onChanged, &dockTimer, qOverload<>(&QTimer::start));
    QObject::connect(&options, &SettingsStore::valueChanged, &dockTimer, [&dockTimer](const QString &key) {
        if (key == QLatin1String("dockPrimaryOnly") || key == QLatin1String("dockHidePanel"))
            dockTimer.start();
    });
    QObject::connect(&ownNotifications, &NotificationSource::availableChanged, &dockTimer, qOverload<>(&QTimer::start));
    QObject::connect(&monitors, &Monitors::changed, &dockTimer, qOverload<>(&QTimer::start));
    QObject::connect(&model, &IslandModel::placeChanged, &dockTimer, qOverload<>(&QTimer::start));
    QObject::connect(&windows, &WindowStateSource::changed, &dockTimer, qOverload<>(&QTimer::start));

    bool started = false;
    auto reconcile = [&] {
        std::map<QString, IslandSpot> wanted;
        for (const IslandSpot &spot : monitors.islands()) {
            if (spot.main) {
                model.setShowsNotifications(spot.notifies);
                if (QScreen *screen = screenNamed(spot.screen))
                    main.moveTo(screen, started);
            } else {
                wanted[spot.screen] = spot;
            }
        }
        for (auto it = others.begin(); it != others.end();) {
            const auto spot = wanted.find(it->first);
            const bool keep = spot != wanted.end() && spot->second.profile == it->second->profileId
                && it->second->windows->screen() == screenNamed(it->first);
            it = keep ? std::next(it) : others.erase(it);
        }
        for (const auto &[name, spot] : wanted) {
            QScreen *screen = screenNamed(name);
            if (!screen)
                continue;
            if (others.count(name)) {
                others[name]->model.setShowsNotifications(spot.notifies, false);
                continue;
            }
            auto other = std::make_unique<OtherIsland>();
            other->profileId = spot.profile;
            SettingsStore *store = &options;
            if (spot.profile >= 0) {
                other->profile = std::make_unique<ScreenSettings>(options, profiles, spot.profile, profileKeys());
                store = &other->profile->store();
            }
            other->model.shareTimer(model.timer());
            bindIsland(other->model, *store, false);
            other->model.setShowsNotifications(spot.notifies, false);
            // Os cliques passam por todas as ilhas juntas (mod: SetClickThrough, linha 104572).
            other->model.setClickThrough(model.clickThrough());
            QObject::connect(&model, &IslandModel::clickThroughChanged, &other->model,
                             [&model, &island = other->model] { island.setClickThrough(model.clickThrough()); });
            QObject::connect(&other->model, &IslandModel::settingsRequested, &app, openSettings);
            other->windows = std::make_unique<IslandOnScreen>(other->model, windows, icons, windowBlur, screen);
            if (!other->windows->ready())
                continue;
            bindWallpaperChange(other->model, *other->windows);
            bindFolderPickers(other->model);
            QObject::connect(&other->model, &IslandModel::placeChanged, &dockTimer, qOverload<>(&QTimer::start));
            others[name] = std::move(other);
        }
        updateKeys();
        dockTimer.start();
    };
    // Fora da pilha de quem mudou: um perfil aplicado pela pílula de outra tela pode tirar a
    // própria ilha dela.
    QTimer reconcileTimer;
    reconcileTimer.setSingleShot(true);
    reconcileTimer.setInterval(0);
    QObject::connect(&reconcileTimer, &QTimer::timeout, &app, reconcile);
    QObject::connect(&monitors, &Monitors::islandsChanged, &reconcileTimer, qOverload<>(&QTimer::start));

    // As telas do sistema, e a aba Monitores só com duas ou mais. Uma tela que sai ainda pode
    // estar na lista durante o aviso: fica de fora.
    auto updateScreens = [&monitors, &catalog](QScreen *leaving = nullptr) {
        QList<ScreenSpot> spots;
        for (QScreen *screen : QGuiApplication::screens())
            if (screen != leaving)
                spots.append({screen->name(), screen->geometry()});
        QScreen *primary = QGuiApplication::primaryScreen();
        monitors.setScreens(spots, primary && primary != leaving ? primary->name() : QString());
        catalog.setMonitorCount(spots.size());
    };
    // Uma tela que muda de tamanho: as superfícies das ilhas medidas de novo.
    auto watchScreen = [&updateScreens, &main, &others](QScreen *screen) {
        QObject::connect(screen, &QScreen::geometryChanged, screen, [&updateScreens, &main, &others] {
            updateScreens();
            main.applyStyle();
            for (auto &[name, other] : others)
                other->windows->applyStyle();
        });
    };
    for (QScreen *screen : QGuiApplication::screens())
        watchScreen(screen);
    QObject::connect(&app, &QGuiApplication::screenAdded, &monitors, [&](QScreen *screen) {
        watchScreen(screen);
        updateScreens();
    });
    // A ilha de uma tela que sai vai embora na hora, antes de o Qt mudar as janelas dela para
    // outra tela.
    QObject::connect(&app, &QGuiApplication::screenRemoved, &monitors,
                     [&updateScreens, &reconcileTimer, &reconcile, &docks](QScreen *screen) {
                         docks.erase(screen->name()); // como a ilha: antes de o Qt mudar a janela de tela
                         updateScreens(screen);
                         reconcileTimer.stop();
                         reconcile();
                     });
    QObject::connect(&app, &QGuiApplication::primaryScreenChanged, &monitors, [&updateScreens] { updateScreens(); });
    updateScreens();
    reconcile();
    started = true;

    if (app.arguments().contains(kOpenSettings))
        openSettings();
    // 10 s depois de a ilha aparecer (mod: kWhatsNewDelayMs, 27980; 119180-119189): depois de
    // uma versão nova, a ilha principal avisa das novidades, e o clique abre a aba delas. O
    // assistente não abre sozinho na primeira vez (mod: FirstInstall, 3487), de propósito: só
    // pela aba, quando o usuário quiser.
    auto openTab = [&settings, openSettings](const QString &tab) {
        openSettings();
        QMetaObject::invokeMethod(settings->rootObject(), "abreAba", Q_ARG(QVariant, tab));
    };
    QObject::connect(model.notifications(), &NotificationsModel::whatsNewOpened, &app,
                     [openTab] { openTab(QStringLiteral("WhatsNew")); });
    QTimer::singleShot(10000, &app, [&catalog, &model, openTab] {
        if (catalog.takeWhatsNewNotice())
            model.notifications()->whatsNew(QStringLiteral(ILHA_VERSION));
    });

    AppIconWatch appIconWatch; // os ícones dos apps acompanham a cor de destaque
    const int result = app.exec();
    // A janela das Configurações antes do catálogo e dos modelos que ela lê: declarada antes deles, ia
    // embora depois, e os cartões soltavam TypeError ao encerrar (issue 139).
    settings.reset();
    // Mod: OnDestroy (61018) guarda as durações mudadas; o som de um alarme não fica tocando
    // depois da ilha (102757).
    model.timer()->saveLengths();
    notificationSounds.stop();
    docks.clear();
    if (result == kRestart)
        qputenv(kTimerState, model.timer()->stateText().toUtf8());
    others.clear();
    return result;
}

int main(int argc, char **argv)
{
    // O Qt tira de argv o que é dele: a cópia serve para começar de novo igual.
    std::vector<char *> arguments(argv, argv + argc);
    // Para o desinstalador: devolve o que a dock trocou no sistema (o painel do Plasma que ela tirou,
    // decisão 0009, e o efeito de minimizar do KWin) e sai.
    if (std::any_of(arguments.begin(), arguments.end(), [](char *a) { return QByteArray("--restaurar-painel") == a; })) {
        QCoreApplication app(argc, argv);
        const bool effect = KwinMinimizeEffect::giveBackNow(QDBusConnection::sessionBus(), KwinMinimizeEffect::systemFiles());
        return plasmapanels::restore(plasmapanels::systemFiles(), plasmapanels::systemShell()) && effect ? 0 : 1;
    }
    const int result = run(argc, argv);
    if (result != kRestart)
        return result;
    // No mesmo processo: o systemd continua vendo a mesma Ilha, e nada fica para trás.
    static QByteArray open = kOpenSettings.toUtf8();
    if (std::find_if(arguments.begin(), arguments.end(), [](char *a) { return open == a; }) == arguments.end())
        arguments.push_back(open.data());
    arguments.push_back(nullptr);
    // Pelo caminho de verdade: o kernel dá ao processo o nome do arquivo do execv, e por
    // "/proc/self/exe" a ilha passaria a se chamar "exe" (issue 48). Trocado por uma
    // atualização, o arquivo de antes só existe por ali.
    std::error_code error;
    std::string self = std::filesystem::read_symlink("/proc/self/exe", error).string();
    if (error || self.ends_with(" (deleted)"))
        self = "/proc/self/exe";
    execv(self.c_str(), arguments.data());
    std::perror("ilha");
    return 1;
}

#include "main.moc"
