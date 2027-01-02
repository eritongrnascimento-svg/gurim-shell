// Liga a dock (decisão 0008) ao que fica guardado e às fontes do sistema: as opções da aba Dock e os
// fixados ficam em `store`, a lista de apps vem dos .desktop (DesktopApps), e abrir um app entra
// como `start`: o aplicativo passa o de verdade, os testes um que só anota o pedido. Também decide
// em quais telas a dock aparece e se há um painel do Plasma na mesma borda. Usado pelo aplicativo
// e pelos testes.
#pragma once

#include "aplicativo/glass_binding.h"
#include "armazenamento/monitors.h"
#include "armazenamento/settings_store.h"
#include "fontes/desktop_apps.h"
#include "fontes/window_state_source.h"
#include "modelo/dock_hiding.h"
#include "modelo/dock_model.h"
#include "modelo/recycle_bin_model.h"

#include <QFile>
#include <QObject>
#include <QStandardPaths>

#include <algorithm>
#include <functional>

// O app padrão de um tipo: a primeira entrada de [Default Applications] nos mimeapps.list dados,
// do mais importante para o menos (especificação "MIME Applications" do freedesktop). Vazio sem nenhuma.
inline QString defaultAppFor(const QStringList &mimeappsFiles, const QString &mime)
{
    for (const QString &path : mimeappsFiles) {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly))
            continue;
        bool inDefaults = false;
        while (!file.atEnd()) {
            const QString line = QString::fromUtf8(file.readLine()).trimmed();
            if (line.startsWith(QLatin1Char('['))) {
                inDefaults = line == QLatin1String("[Default Applications]");
            } else if (inDefaults && line.startsWith(mime + QLatin1Char('='))) {
                const QStringList ids = line.mid(mime.size() + 1).split(QLatin1Char(';'), Qt::SkipEmptyParts);
                if (!ids.isEmpty())
                    return ids.first().trimmed();
            }
        }
    }
    return {};
}

// Os mimeapps.list da sessão, na ordem da especificação: a configuração do usuário e do sistema,
// depois as pastas de aplicativos.
inline QStringList systemMimeappsFiles()
{
    return QStandardPaths::locateAll(QStandardPaths::GenericConfigLocation, QStringLiteral("mimeapps.list"))
        + QStandardPaths::locateAll(QStandardPaths::ApplicationsLocation, QStringLiteral("mimeapps.list"));
}

// Os fixados de quem nunca mexeu neles: o gerenciador de arquivos e o navegador padrão do sistema,
// o terminal e as Configurações do Sistema (os quatro do roteiro que deu origem à dock). O que não
// está instalado fica de fora.
inline QStringList initialDockPins(const QList<LauncherApp> &apps, const QStringList &mimeappsFiles)
{
    QString files = defaultAppFor(mimeappsFiles, QStringLiteral("inode/directory"));
    if (files.isEmpty())
        files = QStringLiteral("org.kde.dolphin.desktop");
    QString browser = defaultAppFor(mimeappsFiles, QStringLiteral("x-scheme-handler/https"));
    if (browser.isEmpty())
        browser = defaultAppFor(mimeappsFiles, QStringLiteral("x-scheme-handler/http"));
    // O Konsole continua para quem já o tem na dock; sem ele, entra o terminal do Gurim.
    const QString konsole = QStringLiteral("org.kde.konsole.desktop");
    const bool hasKonsole = std::any_of(apps.begin(), apps.end(), [&konsole](const LauncherApp &app) { return app.id == konsole; });
    const QString terminal = hasKonsole ? konsole : QStringLiteral("io.github.gurim.Terminal.desktop");
    QStringList pins;
    // Gurim OS: a loja, o player e o Gurim Update entram depois do navegador (só se instalados).
    for (const QString &id : {files, browser, QStringLiteral("lume-store.desktop"), QStringLiteral("io.github.gurim.Player.desktop"),
                              QStringLiteral("gurim-update.desktop"), terminal,
                              QStringLiteral("systemsettings.desktop")}) {
        const bool installed = std::any_of(apps.begin(), apps.end(), [&id](const LauncherApp &app) { return app.id == id; });
        if (installed && !pins.contains(id))
            pins << id;
    }
    return pins;
}

inline DockLook dockLookOf(const SettingsStore &store)
{
    auto number = [&store](const char *key) { return store.value(QLatin1String(key)).toInt(); };
    DockLook look;
    look.iconSize = number("dockIconSize");
    look.iconGap = number("dockIconGap");
    look.backgroundOpacity = number("dockBackgroundOpacity");
    look.corner = number("dockCorner");
    look.glassStyle = std::clamp(number("dockGlassStyle"), 0, 1);
    look.dropActivate = number("dockDropActivate") != 0;
    look.bottomGap = number("dockBottomGap");
    look.maxWidth = number("dockMaxWidth");
    look.dots = number("dockDots") != 0;
    look.indicator = std::clamp(number("dockIndicator"), 0, 4);
    look.labels = number("dockLabels") != 0;
    look.separator = number("dockSeparator") != 0;
    look.magnification = number("dockMagnification");
    look.magnificationRange = number("dockMagnificationRange");
    look.bounce = number("dockBounce") != 0;
    look.bar = number("dockBar") != 0;
    look.appMenu = number("dockAppMenu") != 0;
    look.appMenuWidgets = number("dockAppMenuWidgets") != 0;
    return look;
}

inline DockHideOptions dockHideOptionsOf(const SettingsStore &store)
{
    auto number = [&store](const char *key) { return store.value(QLatin1String(key)).toInt(); };
    DockHideOptions options;
    options.when = number("dockHideWhen");
    options.showDelay = number("dockShowDelay");
    options.hideDelay = number("dockHideDelay");
    options.showDuration = number("dockShowDuration");
    options.hideDuration = number("dockHideDuration");
    options.revealHeight = number("dockRevealHeight");
    options.fullscreenGuard = number("dockFullscreenGuard") != 0;
    options.keepOpen = number("dockKeepOpen") != 0;
    options.keepOpenDuration = number("dockKeepOpenDuration");
    options.attention = number("dockAttention");
    return options;
}

// As janelas da tela `screen` que decidem se a dock se esconde. `shelf`: o tamanho da prateleira em
// repouso (não o de agora: a dock ampliada ou a meio caminho não foge de si mesma), a `bottomGap` da
// área que os painéis deixam livre.
struct DockWindowFacts {
    bool maximized = false, over = false, fullScreen = false;
    bool operator==(const DockWindowFacts &) const = default;
};
inline DockWindowFacts dockWindowFacts(const WindowStateSource &source, const QRect &screen, const QSize &shelf, int bottomGap)
{
    DockWindowFacts facts;
    if (!source.available())
        return facts;
    QRect usable = screen;
    for (const ScreenInfo &info : source.screens())
        if (info.geometry == screen && info.usable.isValid())
            usable = info.usable;
    const QRect place(screen.center().x() - shelf.width() / 2, usable.bottom() + 1 - bottomGap - shelf.height(), shelf.width(),
                      shelf.height());
    for (const WindowInfo &window : source.windows()) {
        if (!screen.contains(window.geometry.center()))
            continue;
        facts.maximized = facts.maximized || window.maximized;
        facts.fullScreen = facts.fullScreen || window.fullScreen;
        facts.over = facts.over || window.geometry.intersects(place);
    }
    return facts;
}

inline void bindDock(DesktopApps &source, SettingsStore &store, DockModel &dock, BlurEffectSource &effect, PowerSource &power,
                     std::function<bool(const LauncherApp &)> start, const QStringList &mimeappsFiles)
{
    auto apply = [&store, &dock, &source] {
        const bool on = store.value(QStringLiteral("dockOn")).toInt() != 0;
        // A lista de apps só é lida quando a dock liga.
        // Depois, DesktopApps::watch relê sozinho quando um app é instalado ou removido.
        if (on && !dock.on())
            source.readAsync();
        dock.setLook(dockLookOf(store));
        dock.setPinnedText(store.value(QStringLiteral("dockPinned")).toString());
        dock.setFavoritesText(store.value(QStringLiteral("dockMenuFavorites")).toString());
        dock.setBarItemsText(store.value(QStringLiteral("dockBarItems")).toString());
        dock.setGroupMode(store.value(QStringLiteral("gradeAgrupar")).toString());
        dock.setGridFoldersText(store.value(QStringLiteral("gradePastas")).toString());
        dock.setCurrentDesktopOnly(store.value(QStringLiteral("dockCurrentDesktop")).toInt() != 0);
        dock.setLauncher(store.value(QStringLiteral("dockLauncher")).toInt() != 0);
        dock.setOn(on);
    };
    QObject::connect(&store, &SettingsStore::valueChanged, &dock, [apply](const QString &key) {
        if (key.startsWith(QLatin1String("dock")))
            apply();
    });
    QObject::connect(&source, &DesktopApps::listed, &dock, [&dock, mimeappsFiles](const QList<LauncherApp> &apps) {
        dock.setInitialPins(initialDockPins(apps, mimeappsFiles));
        dock.setApps(apps);
    });
    // Sem o efeito Desfoque e na economia de energia não há desfoque atrás da dock: o fundo fica quase liso.
    auto glass = [&effect, &power, &dock] { dock.setBlurAvailable(effect.loaded() && !energySaverOn(power)); };
    QObject::connect(&effect, &BlurEffectSource::changed, &dock, glass);
    QObject::connect(&power, &PowerSource::changed, &dock, glass);
    dock.setStarter(std::move(start));
    // Fixar, desafixar e mudar a ordem pela dock vão para o que fica guardado.
    QObject::connect(&dock, &DockModel::pinsChanged, &store, [&store](const QString &text) { store.setValue(QStringLiteral("dockPinned"), text); });
    QObject::connect(&dock, &DockModel::favoritesRequested, &store,
                     [&store](const QString &text) { store.setValue(QStringLiteral("dockMenuFavorites"), text); });
    QObject::connect(&dock, &DockModel::appMenuRequested, &store,
                     [&store](bool on) { store.setValue(QStringLiteral("dockAppMenu"), on ? 1 : 0); });
    QObject::connect(&dock, &DockModel::appMenuWidgetsRequested, &store,
                     [&store](bool on) { store.setValue(QStringLiteral("dockAppMenuWidgets"), on ? 1 : 0); });
    QObject::connect(&dock, &DockModel::barItemsRequested, &store,
                     [&store](const QString &text) { store.setValue(QStringLiteral("dockBarItems"), text); });
    QObject::connect(&dock, &DockModel::groupModeRequested, &store,
                     [&store](const QString &mode) { store.setValue(QStringLiteral("gradeAgrupar"), mode); });
    QObject::connect(&dock, &DockModel::gridFoldersRequested, &store,
                     [&store](const QString &text) { store.setValue(QStringLiteral("gradePastas"), text); });
    glass();
    apply();
}

// A lixeira da dock (issue 05 da dock): a opção, o que a lixeira tem e a pergunta do "Esvaziar" vêm do
// RecycleBinModel da ilha principal, que já conta e esvazia (recycle_binding.h); abrir fica com quem
// usa (`open`): os testes não abrem nada.
inline void bindDockTrash(SettingsStore &store, DockModel &dock, RecycleBinModel &bin, std::function<void()> open,
                          std::function<void(const QList<QUrl> &)> moveToTrash = {})
{
    // Os arquivos soltos na lixeira: quem os manda para lá é o aplicativo (o KIO); nos testes, ninguém.
    if (moveToTrash)
        QObject::connect(&dock, &DockModel::trashDropRequested, &dock, std::move(moveToTrash));
    auto apply = [&store, &dock, &bin] {
        dock.setTrash(store.value(QStringLiteral("dockTrash")).toInt() != 0, bin.items() > 0);
        dock.setTrashState(bin.asking(), bin.canEmpty());
    };
    QObject::connect(&store, &SettingsStore::valueChanged, &dock, [apply](const QString &key) {
        if (key == QLatin1String("dockTrash"))
            apply();
    });
    QObject::connect(&bin, &RecycleBinModel::changed, &dock, apply);
    QObject::connect(&dock, &DockModel::trashOpenRequested, &dock, std::move(open));
    QObject::connect(&dock, &DockModel::trashEmptyClicked, &bin, &RecycleBinModel::emptyClicked);
    apply();
}

// Os apps abertos: as janelas vêm do script do KWin, e os cliques pedem a ele que traga a janela para a
// frente ou a minimize. Sem o script, a dock só tem os fixados.
inline void bindDockWindows(WindowStateSource &windows, DockModel &dock)
{
    auto apply = [&windows, &dock] {
        if (windows.available())
            dock.setWindows(windows.appWindows(), windows.foreground().id);
        else
            dock.forgetWindows();
    };
    QObject::connect(&windows, &WindowStateSource::changed, &dock, apply);
    QObject::connect(&dock, &DockModel::closeRequested, &windows, &WindowStateSource::close);
    apply();
}

// Onde a dock pode ficar e onde fica.
struct DockScreens {
    QStringList wanted; // as telas em que a dock apareceria, pelas opções
    QStringList shown;  // dessas, as que têm lugar: sem a ilha na borda de baixo
    // Nenhuma das telas tem lugar: a opção de ligar fica esmaecida com o motivo (fato dockNoRoom).
    bool noRoom() const { return !wanted.isEmpty() && shown.isEmpty(); }
};

// As telas da dock: as mesmas das ilhas; só a principal do sistema com "Só no monitor principal" ou
// com a ilha no modo "segue o mouse" (a dock não pula de tela). `islandAtBottom`: a ilha dessa tela
// está na borda de baixo, onde a dock ficaria.
inline DockScreens dockScreens(const QList<IslandSpot> &islands, bool primaryOnly, bool followsMouse, const QString &primary,
                               const std::function<bool(const QString &)> &islandAtBottom)
{
    DockScreens screens;
    if (primaryOnly || followsMouse) {
        if (!primary.isEmpty())
            screens.wanted << primary;
    } else {
        for (const IslandSpot &spot : islands)
            if (!screens.wanted.contains(spot.screen))
                screens.wanted << spot.screen;
    }
    for (const QString &screen : screens.wanted)
        if (!islandAtBottom(screen))
            screens.shown << screen;
    return screens;
}

// O que fazer com os painéis do Plasma da borda de baixo (decisão 0009): saem com a dock à mostra;
// voltam só por escolha do usuário (a dock ou a opção desligada), não porque a dock ficou sem tela por
// um instante: cada troca reinicia o plasmashell.
enum class PanelSwitch { Hide, Restore, Leave };
inline PanelSwitch dockPanelSwitch(bool dockOn, bool hidePanel, bool shownSomewhere)
{
    if (!dockOn || !hidePanel)
        return PanelSwitch::Restore;
    return shownSomewhere ? PanelSwitch::Hide : PanelSwitch::Leave;
}

// Um painel do Plasma na borda de baixo da tela: deitado e na metade de baixo dela.
inline bool panelAtBottom(const QRect &screen, const QList<QRect> &panels)
{
    return std::any_of(panels.begin(), panels.end(), [&screen](const QRect &panel) {
        return panel.intersects(screen) && panel.width() >= panel.height() && panel.center().y() > screen.center().y();
    });
}
