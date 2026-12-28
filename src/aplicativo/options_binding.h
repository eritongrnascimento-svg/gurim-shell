// Leva as opções do armazenamento ao modelo da ilha, ao iniciar e a cada mudança.
// Usado pelo aplicativo e pelos testes, para que os dois liguem o mesmo.
#pragma once

#include "armazenamento/settings_store.h"
#include "catalogo/options_catalog.h"
#include "idioma/languages.h"
#include "modelo/island_model.h"

// As opções da aba Aparência, com os nomes de chave do mod.
// ownSize: o tamanho da ilha próprio do app em foco, em %, ou -1 como em todos (mod: IslandPlace::size).
inline LookOptions lookOptions(const SettingsStore &store, int ownSize = -1)
{
    auto number = [&store](const char *key) { return store.value(QLatin1String(key)).toInt(); };
    auto text = [&store](const char *key) { return store.value(QLatin1String(key)).toString(); };
    LookOptions look;
    look.theme = number("islandTheme");
    look.customBackground = number("islandColorBackground");
    look.customText = number("islandColorText");
    look.customIcons = number("islandColorIcons");
    look.followWindow = number("islandWindowColor") != 0;
    look.opacity = number("islandOpacity");
    look.size = ownSize >= 0 ? ownSize : number("islandSize");
    look.iconSize = number("islandIconSize");
    look.textSize = number("islandTextSize");
    look.pillHeight = number("islandPillHeight");
    look.pillCorners = number("islandPillCorners");
    look.pillEnds = number("islandPillEnds");
    look.edge = number("islandEdge");
    look.textFont = text("islandTextFont");
    look.clockFont = text("islandClockFont");
    look.tips = number("islandTips") != 0;
    look.hoverHighlight = number("islandHoverHighlight") != 0;
    look.panelSize = number("islandPanelSize");
    look.panelsFollow = number("islandPanelsFollow") != 0;
    look.liquidGlass = number("islandLiquidGlass") != 0;
    look.glassTranslucent = number("islandGlassTranslucent") != 0;
    look.glassLight = number("islandGlassLight") != 0;
    look.glassStyle = number("islandGlassStyle");
    look.frosted = number("islandFrosted") != 0;
    look.glassBlur = number("islandGlassBlur");
    look.gurim = number("gurimLook") != 0;
    look.adaptiveText = number("gurimAdaptiveText") != 0;
    look.accentText = number("gurimAccentText") != 0;
    return look;
}

inline void bindOptions(SettingsStore &store, IslandModel &model)
{
    auto apply = [&store, &model] {
        // O estilo antes: ele diz qual das listas por app vale (mod: AppPlacesStyleOf, 42805).
        model.setStyle(store.value(QStringLiteral("islandBar")).toInt());
        model.setFixedNotches(store.value(QStringLiteral("islandNotches")).toInt());
        model.setPillNotches(store.value(QStringLiteral("islandPillNotches")).toInt());
        // O lugar próprio do app em foco liga e desliga os grupos (mod: GroupWanted, 101336-101342).
        auto stored = [&store](const char *key) { return store.value(QLatin1String(key)).toInt(); };
        auto places = [&store, &stored](const char *key) {
            return loadAppPlaces(store.value(QLatin1String(key)).toString(), stored);
        };
        model.setAppPlaces(places("appPlaces"), places("appPlacesFixed"), places("appPlacesBar"));
        auto option = [&store, &model](const char *key) {
            const AppPlace *app = model.appPlace();
            const int own = app ? appPlaceOptionOverride(*app, key) : -1;
            return own >= 0 ? own : store.value(QLatin1String(key)).toInt();
        };
        // O relógio e o formato das datas, que segue o idioma escolhido (0: o do sistema).
        ClockOptions clock;
        clock.time = option("islandClock") != 0;
        clock.format = option("islandClockFormat");
        clock.seconds = option("clockSeconds") > 0;
        clock.weekday = option("clockWeekday") != 0;
        clock.date = option("clockDate") != 0;
        clock.year = option("clockYear") != 0;
        clock.dateOrder = option("islandDateOrder");
        clock.monthNumber = option("islandMonthNumber") != 0;
        model.setClockOptions(clock);
        model.setLocale(Languages::dateLocale(option("islandLanguage"), QLocale::system()));
        model.setHoverOpens(option("islandHoverOpen") != 0);
        model.sound()->setItemWanted(option("islandVolume") != 0);
        model.controlCenter()->setItemWanted(option("islandNetwork") != 0);
        model.controlCenter()->setPillItems(option("islandBattery") != 0, option("islandBatteryPercent") != 0,
                                            option("islandBrightness") != 0);
        model.controlCenter()->setControls(store.value(QStringLiteral("controls")).toString());
        // Os botões da Central na pílula, cada um com a sua opção (pillNetwork, pillLock...).
        QStringList pillActions;
        for (const QString &key : ControlCenterModel::pillActionKeys())
            if (option((QStringLiteral("pill") + key.at(0).toUpper() + key.mid(1)).toLatin1().constData()) != 0)
                pillActions << key;
        model.controlCenter()->setPillActions(pillActions);
        model.sound()->setPercentWanted(option("islandVolumePercent") != 0);
        model.sound()->setMicrophoneWanted(option("islandMicrophone") != 0);
        MediaOptions media;
        media.item = option("islandMedia") != 0;
        media.always = option("islandMediaAlways") != 0;
        media.buttons = option("mediaButtons") != 0;
        media.playOnly = option("islandMediaPlayOnly") != 0;
        media.title = option("mediaTitle") != 0;
        media.coverOnly = option("islandMediaCoverOnly") != 0;
        media.titleLimit = option("islandMediaTitleLimit");
        media.marquee = option("islandMediaMarquee") != 0;
        media.wheel = option("islandMediaWheel") != 0;
        media.style = option("islandMediaStyle");
        media.panelSize = option("islandMediaPanelSize");
        media.buttonsSize = option("islandMediaButtonsSize");
        media.musicLine = option("islandMusicLine") != 0;
        model.media()->setOptions(media);
        // O visualizador de áudio (aba O que está tocando; mod: 120990-121091).
        VisualizerOptions visualizer;
        visualizer.on = option("islandVisualizer") != 0;
        visualizer.sensitivity = std::clamp(option("islandVizSensitivity"), 25, 300);
        visualizer.height = std::clamp(option("islandVizHeight"), 50, 200);
        visualizer.width = std::clamp(option("islandVizWidth"), 50, 200);
        visualizer.spacing = std::clamp(option("islandVizSpacing"), 50, 200);
        visualizer.color = std::clamp(option("islandVisualizerColor"), 0, 4);
        visualizer.ownColor = QColor::fromRgb(QRgb(option("islandVisualizerOwnColor") & 0xFFFFFF));
        visualizer.smooth = option("islandVisualizerSmooth") != 0;
        model.visualizer()->setOptions(visualizer);
        // A pílula como barra de progresso (a aba Sistema, mod 41790-41810): as cores de cada tipo, a
        // própria de cada um e o estilo da animação.
        FillOptions fill;
        fill.download = option("islandDownloadFill") != 0;
        fill.charge = option("islandChargeFill") != 0;
        fill.stalled = option("islandDownloadStalled") != 0;
        fill.ring = std::clamp(option("islandBatteryRing"), 0, 2); // mod: 98161
        fill.style = std::clamp(option("islandFillStyle"), 0, 2);
        fill.color[FillDownloads] = std::clamp(option("islandFillColor"), 0, 3);
        fill.color[FillCopies] = std::clamp(option("islandFillCopyColor"), 0, 3);
        fill.color[FillCharge] = std::clamp(option("islandFillChargeColor"), 0, 3);
        fill.own[FillDownloads] = QColor::fromRgb(QRgb(option("islandFillOwnColor") & 0xFFFFFF));
        fill.own[FillCopies] = QColor::fromRgb(QRgb(option("islandFillCopyOwnColor") & 0xFFFFFF));
        fill.own[FillCharge] = QColor::fromRgb(QRgb(option("islandFillChargeOwnColor") & 0xFFFFFF));
        model.fill()->setOptions(fill);
        model.visualizer()->setMusicLine(media.musicLine && media.item);
        model.tray()->setItemWanted(option("islandTray") != 0);
        model.tray()->setListOptions(option("islandTrayStyle"), option("islandTrayColumns"), option("trayListIsland"),
                                     option("trayKeepOpen") != 0);
        model.tray()->setArrangement(store.value(QStringLiteral("trayPinned")).toString(),
                                     store.value(QStringLiteral("trayOrder")).toString());
        // As notificações: o sino, os aplicativos com notificações e um ícone por aplicativo.
        model.notifications()->setBellWanted(option("islandBell") != 0);
        model.notifications()->setDndSilent(option("islandDndSilent") != 0);
        model.notifications()->setAppsWanted(option("islandApps") != 0);
        model.notifications()->setGroupApps(option("islandGroupApps") != 0);
        model.notifications()->setFoldApps(option("islandFoldApps") != 0);
        model.notifications()->setScreenshotFolder(option("islandScreenshotFolder") != 0);
        // A aba Avisos e a engrenagem da lista.
        NotificationsModel::BannerOptions banner;
        banner.enabled = option("bannerEnabled") != 0;
        banner.minimized = option("bannerMinimized") != 0;
        banner.content = option("notificationContent") != 0;
        banner.marquee = option("islandBannerMarquee") != 0;
        banner.size = option("islandBannerSize");
        banner.width = option("islandBannerWidth");
        banner.corners = option("islandBannerCorners");
        banner.place = option("islandBannerPlace");
        model.notifications()->setBannerOptions(banner);
        StatusNotices::Options notices;
        notices.all = option("islandStatusNotices") != 0;
        notices.charger = option("islandNoticeCharger") != 0;
        notices.lowBattery = option("islandNoticeLowBattery") != 0;
        notices.bluetooth = option("islandNoticeBluetooth") != 0;
        notices.doNotDisturb = option("islandNoticeDnd") != 0;
        notices.desktop = option("islandNoticeDesktop") != 0;
        notices.capsLock = option("islandCapsLock") != 0;
        model.statusNotices()->setOptions(notices);
        model.setAutoHide(store.value(QStringLiteral("islandAutoHide")).toInt() != 0);
        model.setHideDelay(store.value(QStringLiteral("islandAutoHideDelay")).toInt());
        model.setLineOpensOnClick(store.value(QStringLiteral("islandLineClick")).toInt() != 0);
        model.setArrowKeepsOpen(store.value(QStringLiteral("islandArrowPins")).toInt() != 0);
        model.setHideWhen(option("islandHideWhen"));
        model.setLineFade(option("islandLineFade"));
        model.setLineOpacity(option("islandLineOpacity"));
        model.setActivationWidth(option("islandActivationWidth"));
        model.setOverFullscreen(option("islandOverFullscreen") != 0);
        // O resto da aba Esconder.
        model.setZoneAsPill(option("islandZoneAsPill") != 0);
        model.setMinimizeButton(option("islandMinimizeButton") != 0);
        model.setHideClock(option("islandHideClock") != 0);
        model.setHideClockEdge(option("islandHideClockEdge") != 0);
        model.setClickThroughKey(option("islandClickThroughKey") != 0);
        // Antes das cores: sem animações, uma troca que muda as duas já troca as cores na hora.
        const PackedAnimations animations(option("animationsIsland"));
        model.setAnimations(animations.on, animations.level, animations.speed, animations.frames);
        model.look()->setOptions(lookOptions(store, model.appSpot() ? model.appSpot()->size() : -1));
        // Estilo e opções da Barra.
        model.setBarSide(store.value(QStringLiteral("islandBarSide")).toInt());
        model.setBarAlign(store.value(QStringLiteral("islandBarAlign")).toInt());
        model.setBarCorners(store.value(QStringLiteral("islandBarCorners")).toInt() != 0);
        model.setBarFixedSides(store.value(QStringLiteral("islandBarFixedSides")).toInt() != 0);
        model.setBarInnerCorners(store.value(QStringLiteral("islandBarInnerCorners")).toInt());
        // A barra transparente não vale com o vidro, que tem a sua própria cara (mod: BarClearOption, 110353).
        model.setBarClear(store.value(QStringLiteral("islandBarClear")).toInt() != 0
                          && store.value(QStringLiteral("islandLiquidGlass")).toInt() == 0);
        model.setBarClearDesktop(store.value(QStringLiteral("islandBarClearDesktop")).toInt() != 0);
        // Entalhes: uma escolha para o estilo Fixo e outra para o estilo Ilha.
        model.setNotchCurve(store.value(QStringLiteral("islandNotchCurve")).toInt());
        model.setNotchEach(store.value(QStringLiteral("islandNotchEach")).toInt() != 0);
        model.setNotchHideEmpty(store.value(QStringLiteral("islandNotchHideEmpty")).toInt() != 0);
        model.setNotchOpen(store.value(QStringLiteral("islandNotchOpen")).toInt());
        model.setNotchSides(store.value(QStringLiteral("islandNotchSides")).toString());
        model.setOrder(store.value(QStringLiteral("islandOrder")).toString());
        // O relógio no meio, o do app se ele escolheu (mod: PlaceClockCenter, 44064).
        const AppPlace *own = model.appPlace();
        model.setClockCenter(own && own->center() >= 0 ? own->center() != 0 : option("islandClockCenter") != 0);
        model.setOrderDrag(option("islandOrderDrag") != 0);
        model.setProfilesWanted(option("islandProfiles") != 0);
        model.setThemeButtonWanted(option("islandThemeButton") != 0);
        model.setFocusedOptions(option("islandFocusedApp") != 0, option("islandFocusedTitle") != 0);
        // O mosaico do KWin no lugar do komorebi (mod: islandKomorebiLayout, islandKomorebiHideEmpty, komorebiWhkd e
        // komorebiMasir, 121015-121101).
        model.tiling()->setOptions(option("islandKomorebiLayout") != 0, option("islandKomorebiHideEmpty") != 0,
                                   option("komorebiWhkd") != 0, option("komorebiMasir") != 0);
        model.setCountdownOptions(option("islandCountdown") != 0, option("islandCountdownEvents") != 0);
        model.setCountdownKinds(option("islandCountdownAlarms") != 0, option("islandCountdownTimer") != 0,
                                option("islandCountdownPomodoro") != 0);
        model.setTimerOptions(option("islandTimer") != 0, option("islandTimerLine") != 0);
        model.weather()->setOptions(option("islandWeather") != 0, option("islandWeatherCards") != 0,
                                    option("islandWeatherUnit"), option("islandWeatherIcons"));
        model.lyrics()->setOptions(option("islandLyrics") != 0, option("islandLyricsSize"), option("islandLyricsWidth"),
                                   option("islandLyricsColor"), option("islandLyricsOwnColor"),
                                   option("islandLyricsInTitle") != 0, option("islandLyricsIcon") != 0);
        model.setNotesWanted(option("islandNotes") != 0);
        model.setTasksWanted(option("islandTasks") != 0);
        // As pastas e lugares (mod: islandFolders, islandFolderThumbnails e islandFolderDrag).
        model.setFoldersWanted(option("islandFolders") != 0);
        model.folders()->setThumbnails(option("islandFolderThumbnails") != 0);
        model.folders()->setDragChoice(option("islandFolderDrag"));
        model.setShortcutsWanted(option("islandShortcuts") != 0);
        // As atualizações: o item e o painel (mod: islandUpdates, 121141).
        model.setUpdatesWanted(option("islandUpdates") != 0);
        // A prateleira, com as opções das pastas que valem para ela (mod: islandShelf,
        // islandShelfLimit, islandFolderThumbnails e islandFolderDrag; 68109 e 68374).
        model.setShelfWanted(option("islandShelf") != 0);
        model.shelf()->setLimitChoice(option("islandShelfLimit"));
        model.shelf()->setThumbnails(option("islandFolderThumbnails") != 0);
        model.shelf()->setDragChoice(option("islandFolderDrag"));
        // Os papéis de parede e a transição (mod: islandWallpaper e islandWallpaperTransition,
        // 121011-121014).
        model.setWallpaperWanted(option("islandWallpaper") != 0);
        model.wallpapers()->setTransition(option("islandWallpaperTransition"));
        // A lixeira e o tamanho a partir do qual ela aparece (mod: islandRecycleBin e
        // islandRecycleMinSize, 121004 e 120998).
        model.setRecycleBinWanted(option("islandRecycleBin") != 0);
        model.recycleBin()->setMinSizeChoice(option("islandRecycleMinSize"));
        // O botão de energia, a opção de cada ação e a pergunta antes de reiniciar, desligar e sair (mod:
        // islandPower e islandPowerSleep a islandPowerConfirm, 120814-120825).
        model.power()->setWanted(option("islandPower") != 0);
        model.power()->setActionOn(PowerModel::Sleep, option("islandPowerSleep") != 0);
        model.power()->setActionOn(PowerModel::Hibernate, option("islandPowerHibernate") != 0);
        model.power()->setActionOn(PowerModel::Restart, option("islandPowerRestart") != 0);
        model.power()->setActionOn(PowerModel::ShutDown, option("islandPowerShutDown") != 0);
        model.power()->setActionOn(PowerModel::Lock, option("islandPowerLock") != 0);
        model.power()->setActionOn(PowerModel::SignOut, option("islandPowerSignOut") != 0);
        model.power()->setConfirmWanted(option("islandPowerConfirm") != 0);
        // Os pendrives: o ícone e o aviso ao conectar (mod: islandUsbDrives e islandUsbNotify, 120780).
        model.setDrivesWanted(option("islandUsbDrives") != 0);
        model.drives()->setNotify(option("islandUsbNotify") != 0);
        // O lançador de apps: o ícone e o painel (mod: islandLauncher, 120842).
        model.setLauncherWanted(option("islandLauncher") != 0);
        // Os comandos do usuário: o ícone, o painel e os botões (mod: islandCommands, 120793).
        model.setCommandsWanted(option("islandCommands") != 0);
        // O uso de IA: o item e cada agente (mod: islandAiUsage, islandAiClaude e islandAiCodex, 120784).
        model.setAiUsageOptions(option("islandAiUsage") != 0, option("islandAiClaude") != 0, option("islandAiCodex") != 0);
        // As áreas de trabalho virtuais: os pontos (mod: islandDesktops, 120900).
        model.setDesktopsWanted(option("islandDesktops") != 0);
        // O idioma do teclado: o texto e o painel (mod: islandInputMethod, 120778).
        model.setKeyboardWanted(option("islandInputMethod") != 0);
        // Os indicadores de privacidade: os ícones só enquanto algum app usa (mod: islandPrivacy, 120779).
        model.setPrivacyWanted(option("islandPrivacy") != 0);
        // O uso do processador, da memória e da memória de vídeo e a velocidade da rede (mod: usageCpu,
        // usageRam, usageVram e islandNetSpeed, 121119-121121 e 120957).
        model.setUsageOptions(option("usageCpu") != 0, option("usageRam") != 0, option("usageVram") != 0, option("islandNetSpeed") != 0);
        // Os relógios de outras cidades (mod: islandWorldClocks e islandWorldClocksInClock, 120958 e
        // 120855) e os fusos que a ilha guarda no lugar dos relógios adicionais do Windows.
        model.setWorldClocksOptions(option("islandWorldClocks") != 0, option("islandWorldClocksInClock") != 0);
        model.worldClocks()->setStored(store.value(QStringLiteral("worldClockZones")).toString());
        // Posição: o lugar da pílula, a distância das bordas, arrastar e ficar em pé.
        model.setPlace(option("placeX"), option("placeY"));
        model.setEdgeGap(option("islandGap"));
        model.setFreeDrag(option("islandFreeDrag") != 0);
        model.setVerticalSides(option("islandVerticalSides") != 0);
    };
    QObject::connect(&store, &SettingsStore::valueChanged, &model, apply);
    // O app em foco mudou: os grupos dele valem de novo.
    QObject::connect(&model, &IslandModel::appPlaceSwitched, &model, apply);
    // "Lembrar minha escolha" da pergunta dos arquivos arrastados (mod: SetIslandPref, 71342).
    QObject::connect(model.folders(), &FoldersModel::dragChoiceChosen, &store,
                     [&store](int choice) { store.setValue(QStringLiteral("islandFolderDrag"), choice); });
    // A transição escolhida no painel dos papéis de parede (mod: SetIslandPref, 73277).
    QObject::connect(model.wallpapers(), &WallpapersModel::transitionChosen, &store,
                     [&store](int transition) { store.setValue(QStringLiteral("islandWallpaperTransition"), transition); });
    // A mesma escolha, na pergunta da prateleira (mod: SetIslandPref, 68284).
    QObject::connect(model.shelf(), &ShelfModel::dragChoiceChosen, &store,
                     [&store](int choice) { store.setValue(QStringLiteral("islandFolderDrag"), choice); });
    // Os relógios adicionados ou tirados no painel do calendário.
    QObject::connect(model.worldClocks(), &WorldClocksModel::storedChanged, &store,
                     [&store](const QString &text) { store.setValue(QStringLiteral("worldClockZones"), text); });
    // A engrenagem da lista de notificações.
    QObject::connect(model.notifications(), &NotificationsModel::optionRequested, &store, &SettingsStore::setValue);
    // A ordem e os entalhes escolhidos na prévia ou na ilha voltam ao armazenamento.
    QObject::connect(&model, &IslandModel::arrangementChosen, &store,
                     [&store](const QString &order, const QString &sides) {
                         // Os lados antes: a ordem nova ainda não lida não desfaz o que mudou.
                         store.setValue(QStringLiteral("islandNotchSides"), sides);
                         store.setValue(QStringLiteral("islandOrder"), order);
                     });
    // Os controles escolhidos no modo "Editar" da Central.
    QObject::connect(model.controlCenter(), &ControlCenterModel::controlsChosen, &store,
                     [&store](const QString &text) { store.setValue(QStringLiteral("controls"), text); });
    // Os ícones fixados da bandeja e a ordem deles, escolhidos na ilha.
    QObject::connect(model.tray(), &TrayModel::arrangementChosen, &store,
                     [&store](const QString &pinned, const QString &order) {
                         store.setValue(QStringLiteral("trayPinned"), pinned);
                         store.setValue(QStringLiteral("trayOrder"), order);
                     });
    // A pílula solta depois de arrastada: o lugar dela fica gravado (o do app, se é dele).
    QObject::connect(&model, &IslandModel::placeChosen, &store, [&store](const QString &appId, int x, int y) {
        if (appId.isEmpty()) {
            store.setValue(QStringLiteral("placeX"), x);
            store.setValue(QStringLiteral("placeY"), y);
            return;
        }
        QList<AppPlace> places = loadAppPlaces(store.value(QStringLiteral("appPlaces")).toString(),
                                               [&store](const char *key) { return store.value(QLatin1String(key)).toInt(); });
        const int index = findAppPlace(places, appId);
        if (index < 0)
            return;
        places[index].x = x;
        places[index].y = y;
        store.setValue(QStringLiteral("appPlaces"), encodeAppPlaces(places));
    });
    apply();
}
