#include "island_model.h"

#include <algorithm>
#include <cmath>

#include <QRegularExpression>
#include <QUrl>

IslandModel::IslandModel(QObject *parent)
    : IslandPart(this, -1, parent)
    , m_notches{new IslandPart(this, 0, this), new IslandPart(this, 1, this), new IslandPart(this, 2, this)}
{
    // A faixa e as curvas seguem a altura da pílula (aba Aparência).
    m_stripHeight = m_look.pillHeight() + 2 * m_edgeGap;
    connect(&m_look, &LookModel::changed, this, [this] {
        const int height = m_look.pillHeight() + 2 * m_edgeGap;
        if (height != m_stripHeight) {
            m_stripHeight = height;
            emit sceneChanged();
        }
    });
    // Um evento novo, mudado ou de uma agenda muda o tempo até o próximo.
    for (auto changed : {&CalendarModel::eventsChanged, &CalendarModel::monthChanged})
        connect(&m_calendar, changed, this, &IslandModel::updateCountdown);
    // A cor de hoje no calendário pode ser a de destaque.
    connect(&m_look, &LookModel::changed, this, [this] { m_calendar.setAccent(m_look.accent()); });
    // Gurim OS: o texto adaptativo precisa saber se a superfície é a Barra (vidro fosco) ou a pílula.
    connect(this, &IslandModel::sceneChanged, this, [this] { m_look.setBarSurface(bar(), barTransparent()); });
    connect(&m_look, &LookModel::changed, this, [this] { m_fill.setAccent(m_look.accentColor()); });
    // O lembrete de um evento é um aviso: espera o painel fechar e a ilha voltar, e segura os
    // outros avisos até ser aberto ou fechado.
    connect(&m_calendar, &CalendarModel::reminderChanged, this, [this] {
        const QVariantMap reminder = m_calendar.reminder();
        m_notifications.setReminder(reminder.value(QStringLiteral("title")).toString(),
                                    reminder.value(QStringLiteral("text")).toString(),
                                    reminder.value(QStringLiteral("missed")).toBool());
    });
    // O clique no lembrete: o calendário sai do relógio (mod: TogglePanel(m_calendar, Clock), 118272).
    connect(&m_notifications, &NotificationsModel::reminderOpened, this, &IslandModel::openReminder);
    // O painel das pastas fecha ao abrir algo (mod: Close antes de OpenPath, 71643), e os
    // seus avisos curtos saem na ilha (mod: ShowIslandNotice, 70540 e 71569).
    connect(&m_folders, &FoldersModel::closeRequested, this, &IslandModel::closePanel);
    connect(&m_folders, &FoldersModel::noticeRequested, this, [this](const QString &title, const QString &text) {
        m_notifications.notice(QStringLiteral("favorite-star"), QStringLiteral("#FF9F0A"), title, text);
    });
    connect(&m_notifications, &NotificationsModel::reminderClosed, this, [this] { m_calendar.dismissReminder(); });
    connect(&m_statusNotices, &StatusNotices::capsLockShown, this, &IslandModel::showCapsLock);
    // A prateleira: o item vem com o primeiro arquivo e sai com o último; o painel fecha quando
    // ela esvazia (mod: FollowShelf, 75781), e ao abrir um arquivo (68309).
    connect(&m_shelf, &ShelfModel::changed, this, [this] {
        if ((m_shelf.count() > 0) != m_shelfFilled) {
            m_shelfFilled = m_shelf.count() > 0;
            notchesChanged();
        }
        if (!m_shelfFilled && m_openPanel == QLatin1String("shelf"))
            closePanel();
    });
    connect(&m_shelf, &ShelfModel::closeRequested, this, &IslandModel::closePanel);
    // Os papéis de parede: a escolhida fecha o painel (mod: Close, 73284); a roda num item sem
    // imagens abre o painel (TogglePanel, 118930).
    connect(&m_wallpapers, &WallpapersModel::closeRequested, this, &IslandModel::closePanel);
    connect(&m_wallpapers, &WallpapersModel::openPanelRequested, this,
            [this] { clickItem(QStringLiteral("wallpaper"), m_wallpaperAnchor); });
    // A lixeira: o item entra e sai conforme o tamanho (mod: UpdateExtraItems, 102092); o painel
    // fecha ao abrir a lixeira (mod: Close, 62722).
    connect(&m_recycleBin, &RecycleBinModel::shownChanged, this, [this] {
        if (m_recycleBinWanted) {
            if (!m_recycleBin.sizeEnough() && m_openPanel == QLatin1String("recycleBin"))
                closePanel();
            notchesChanged();
        }
    });
    connect(&m_recycleBin, &RecycleBinModel::closeRequested, this, &IslandModel::closePanel);
    // O botão de energia: o item entra e sai com as ações que valem (mod 101361), o menu fecha
    // quando não há mais o que mostrar e antes de a ação rodar (mod: Run, 49481).
    connect(&m_power, &PowerModel::shownChanged, this, [this] {
        if (!m_power.itemShown() && m_openPanel == QLatin1String("power"))
            closePanel();
        notchesChanged();
    });
    connect(&m_power, &PowerModel::closeRequested, this, &IslandModel::closePanel);
    // A privacidade: os ícones vêm com o primeiro uso e saem com o último (mod 101394).
    connect(&m_privacy, &PrivacyModel::changed, this, &IslandModel::updatePrivacyShown);
    // O botão do painel da rede abre o monitor do sistema (mod: OpenTaskManager, 50487).
    connect(&m_usage, &UsageModel::systemMonitorRequested, this, [this] { m_controlCenter.launch(QStringLiteral("taskManager")); });
    // Os pendrives: o ícone vem com o primeiro e sai com o último (mod 101397); depois de ejetar o
    // último, a lista fecha (59945); o aviso de um que chegou abre o pendrive com o clique (118261).
    // O lançador: depois de abrir um app (ou mostrar o programa dele), o painel fecha (mod 69092).
    connect(&m_launcher, &LauncherModel::closeRequested, this, [this] {
        if (m_openPanel == QLatin1String("launcher"))
            closePanel();
    });
    // As atualizações: "Abrir o Discover" fecha o painel (mod 58286).
    connect(&m_updates, &UpdatesModel::closeRequested, this, [this] {
        if (m_openPanel == QLatin1String("updates"))
            closePanel();
    });
    connect(&m_drives, &DrivesModel::changed, this, &IslandModel::updateDrivesShown);
    connect(&m_drives, &DrivesModel::closeRequested, this, [this] {
        if (m_openPanel == QLatin1String("drives"))
            closePanel();
    });
    connect(&m_drives, &DrivesModel::noticeRequested, this, [this](const QString &title, const QString &text, const QString &key) {
        m_notifications.notice(QStringLiteral("drives"), m_look.accentColor().name(), title, text,
                               NotificationsModel::kBannerSeconds, QStringLiteral("drive:") + key);
    });
    // As áreas de trabalho: os pontos vêm com a primeira e a lista fecha quando se escolhe uma coisa
    // nela (mod 66013).
    connect(&m_desktops, &DesktopsModel::changed, this, [this] {
        updateDesktopsShown();
        if (m_desktops.count() == 0 && m_openPanel == QLatin1String("desktops"))
            closePanel();
    });
    // O mosaico do KWin: o item vem e vai com o relato e a opção, e o menu fecha quando se
    // escolhe uma linha (mod 65398).
    connect(&m_tiling, &TilingModel::changed, this, [this] {
        updateTilingShown();
        if (!m_tiling.shown() && m_openPanel == QLatin1String("tiling"))
            closePanel();
    });
    connect(&m_tiling, &TilingModel::closeRequested, this, [this] {
        if (m_openPanel == QLatin1String("tiling"))
            closePanel();
    });
    connect(&m_worldClocks, &WorldClocksModel::changed, this, &IslandModel::updateWorldClocksShown);
    connect(&m_desktops, &DesktopsModel::closeRequested, this, [this] {
        if (m_openPanel == QLatin1String("desktops"))
            closePanel();
    });
    // O idioma do teclado: o texto vem com o segundo layout e vai com a volta a um só (mod 101393);
    // a lista fecha quando se escolhe uma coisa nela (mod 64548).
    connect(&m_keyboard, &KeyboardModel::changed, this, [this] {
        updateKeyboardShown();
        if (m_keyboard.text().isEmpty() && m_openPanel == QLatin1String("keyboard"))
            closePanel();
    });
    connect(&m_keyboard, &KeyboardModel::closeRequested, this, [this] {
        if (m_openPanel == QLatin1String("keyboard"))
            closePanel();
    });
    connect(&m_notifications, &NotificationsModel::noticeActionRequested, this, [this](const QString &key) {
        if (key.startsWith(QLatin1String("drive:")))
            m_drives.open(key.mid(6));
    });
    connect(&m_notifications, &NotificationsModel::changed, this, [this] {
        if (reminderShown() != m_reminderShown) {
            m_reminderShown = reminderShown();
            emit reminderShownChanged();
        }
    });
    // O lembrete traz de volta a pílula do relógio, se estava como linha.
    connect(this, &IslandModel::reminderShownChanged, this, [this] {
        if (reminderShown())
            (notchCount() == 0 ? static_cast<IslandPart *>(this) : m_notches[notchOf(Clock)])->setMinimized(false);
    });
    // O volume que chega ou sai muda os itens dos entalhes; o nível, não.
    connect(&m_sound, &SoundModel::changed, this, [this] {
        if (m_sound.itemShown() != m_volumeShown || m_sound.microphoneShown() != m_microphoneShown) {
            m_volumeShown = m_sound.itemShown();
            m_microphoneShown = m_sound.microphoneShown();
            if (!m_volumeShown && m_openPanel == QLatin1String("sound"))
                closePanel(); // o painel sai do item, que não está mais lá
            notchesChanged();
        }
        emit orderChanged(); // a prévia mostra o volume ligado nas opções, mesmo sem som
        // O volume do aplicativo que toca vem do som dele.
        m_media.setStreams(m_sound.state().streams);
        m_visualizer.setStreams(m_sound.state().streams);
        m_visualizer.setMedia(m_media.playing(), m_media.stream());
    });
    // O clima ligado ou desligado muda os itens; desligado, o painel dele fecha.
    connect(&m_weather, &WeatherModel::changed, this, [this] {
        if (m_weather.wanted() == m_weatherWanted)
            return;
        m_weatherWanted = m_weather.wanted();
        if (!m_weatherWanted && m_openPanel == QLatin1String("weather"))
            closePanel();
        notchesChanged();
    });
    // As letras ligadas ou desligadas, e a linha que vem ou sai, mudam os itens; desligadas, o
    // painel delas fecha.
    auto lyricsItem = [this] {
        const int item = int(m_lyrics.wanted()) | int(m_lyrics.itemShown()) << 1;
        if (item == m_lyricsItem)
            return;
        m_lyricsItem = item;
        if (!m_lyrics.wanted() && m_openPanel == QLatin1String("lyrics"))
            closePanel();
        notchesChanged();
    };
    connect(&m_lyrics, &LyricsModel::changed, this, lyricsItem);
    connect(&m_lyrics, &LyricsModel::lineChanged, this, lyricsItem);
    connectTimer();
    // O visualizador que vem ou vai muda os itens; indo, o painel aberto por ele fecha.
    connect(&m_visualizer, &VisualizerModel::changed, this, [this] {
        if (m_visualizer.shown() != m_visualizerShown) {
            m_visualizerShown = m_visualizer.shown();
            if (!m_visualizerShown && m_openPanel == QLatin1String("media") && m_panelGroup == Visualizer)
                closePanel();
            notchesChanged();
        }
        emit orderChanged();
    });
    // O que está tocando que chega ou sai muda os itens dos entalhes, como o volume.
    connect(&m_media, &MediaModel::changed, this, [this] {
        m_visualizer.setMedia(m_media.playing(), m_media.stream());
        if (m_media.itemShown() != m_mediaShown) {
            m_mediaShown = m_media.itemShown();
            if (!m_mediaShown && m_openPanel == QLatin1String("media"))
                closePanel();
            notchesChanged();
        }
        emit orderChanged();
    });
    // Os ícones da bandeja também.
    connect(&m_tray, &TrayModel::changed, this, [this] {
        if (m_tray.itemShown() != m_trayShown) {
            m_trayShown = m_tray.itemShown();
            notchesChanged();
        }
        if (m_openPanel == QLatin1String("trayList") && m_tray.more().isEmpty())
            closePanel(); // o último fixado: a lista vazia fecha
        emit orderChanged();
    });
    // Os painéis da bandeja (o menu de um aplicativo) saem do grupo dela.
    connect(&m_tray, &TrayModel::panelWanted, this, [this](const QString &panel, double anchor) {
        if (panel == m_openPanel && panel == QLatin1String("trayList") && !m_panelQuiet)
            closePanel(); // "⋯" de novo fecha, como o clique em um item
        else
            openPanel(panel, anchor, false);
    });
    connect(&m_tray, &TrayModel::panelDone, this, [this] {
        if (m_openPanel.startsWith(QLatin1String("tray")))
            closePanel();
    });
    // O sino e os aplicativos com notificações também. O aviso sai do entalhe do sino, com a
    // pílula à mostra e sem painel; com um painel aberto, espera ele fechar. Na Barra de lado,
    // sai ao lado dela (mod: BannerRect, 107067).
    m_notifications.setBannerRoom([this] {
        using Room = NotificationsModel::Room;
        const IslandPart *part = notchCount() ? m_notches[notchOf(Bell)] : this;
        if (away())
            return Room::Away;
        if (!m_openPanel.isEmpty())
            return Room::Wait;
        return part->minimized() ? Room::Minimized : Room::Now;
    });
    for (auto changed : {&IslandModel::panelChanged, &IslandModel::awayChanged})
        connect(this, changed, &m_notifications, &NotificationsModel::roomChanged);
    connect(&m_notifications, &NotificationsModel::changed, this, [this] {
        // A que chega com a lista aberta já está à vista.
        if (m_openPanel == QLatin1String("notifications"))
            m_notifications.listOpened();
        if (m_notifications.bannerShown() && m_openPanel.isEmpty() && m_panelGroup != Bell) {
            IslandPart *const part = panelPart();
            m_panelGroup = Bell;
            if (part != panelPart())
                emit sceneChanged(); // a superfície do painel vai para o entalhe do sino
        }
        // Também o que se quer à mostra, que a prévia da ordem mostra.
        const int items = m_notifications.bellShown() | m_notifications.appsShown() << 1
            | m_notifications.bellWanted() << 2 | m_notifications.appsWanted() << 3;
        if (items != m_notificationItems) {
            m_notificationItems = items;
            if (!m_notifications.bellShown() && m_openPanel == QLatin1String("notifications"))
                closePanel();
            notchesChanged();
        }
    });
    // O ícone da Central de controle também.
    // E os da bateria e do brilho, com os seus painéis.
    connect(&m_controlCenter, &ControlCenterModel::itemRequested, this, &IslandModel::openFromControlCenter);
    // Arquivos arrastados para as pastas: Ctrl copia e Shift move ao soltar. O painel aberto
    // sob eles fica enquanto estão nele; soltos, fica até um clique fora, como aberto por clique
    // (mod: m_keepOpen, 69560-69563); saídos sem soltar, fecha (CloseIfDragLeft, 69314).
    m_folders.setModifiers([this] { return Qt::KeyboardModifiers(m_heldModifiers); });
    connect(&m_folders, &FoldersModel::dragLeft, this, [this](bool dropped) {
        if (dropped && m_openPanel == QLatin1String("folders") && m_panelQuiet)
            openPanel(m_openPanel, m_panelAnchor, false);
        else
            closeIfDragLeft();
    });
    m_filesOpenTimer.setSingleShot(true);
    m_filesOpenTimer.setInterval(600); // mod: kFolderOpenMs (67291)
    connect(&m_filesOpenTimer, &QTimer::timeout, this, [this] {
        if (m_filesOnItem == QLatin1String("folders") && m_openPanel != QLatin1String("folders"))
            openPanel(QStringLiteral("folders"), m_filesAnchor, true, m_filesOnItem);
    });
    m_filesLeftTimer.setSingleShot(true);
    m_filesLeftTimer.setInterval(300); // mod: kFoldersDragLeftMs (27867)
    connect(&m_filesLeftTimer, &QTimer::timeout, this, &IslandModel::closeIfDragLeft);
    // E os botões da Central na pílula; o Wi-Fi e o Bluetooth também com as suas páginas.
    connect(&m_controlCenter, &ControlCenterModel::changed, this, [this] {
        quint64 shown = 0;
        for (int group = 0; group < PillOrder::kGroups; ++group)
            if (group == Network || group == Battery || group == Brightness || group == Theme
                || !ControlCenterModel::pillAction(group).isEmpty())
                shown |= quint64(groupShown(group)) << group;
        if (shown != m_controlCenterShown) {
            m_controlCenterShown = shown;
            if ((!m_controlCenter.itemShown() && m_openPanel == QLatin1String("control"))
                || (!m_controlCenter.batteryItemShown() && m_openPanel == QLatin1String("battery"))
                || (!m_controlCenter.brightnessItemShown() && m_openPanel == QLatin1String("brightness"))
                || (!groupShown(entryOf(QStringLiteral("action:network"))) && m_openPanel == QLatin1String("wifi"))
                || (!groupShown(entryOf(QStringLiteral("action:bluetooth"))) && m_openPanel == QLatin1String("bluetooth")))
                closePanel();
            notchesChanged();
        }
        emit orderChanged();
    });
}

void IslandModel::setNow(const QTime &now)
{
    // O relógio principal avança em passos de 100 ms para manter os temporizadores da ilha
    // responsivos. A data e as strings visíveis mudam no máximo a cada segundo; evitar refazer
    // calendário, contagem regressiva e formatação em cada passo intermediário.
    const bool mudouVisivelmente = !m_now.isValid() || now.hour() != m_now.hour()
        || now.minute() != m_now.minute() || now.second() != m_now.second();
    m_now = now;
    if (mudouVisivelmente) {
        updateClock();
        updateHiddenClock();
    }
}

void IslandModel::setNow(const QDateTime &now, double monotonic)
{
    m_timer->setNow(now, monotonic);
    m_weather.setNow(now);
    m_worldClocks.setNow(now);
    m_notes.setNow(now);
    m_tasks.setNow(now);
    m_today = now.date();
    setNow(now.time());
}

void IslandModel::setClockOptions(const ClockOptions &options)
{
    m_clock = options;
    updateClock();
}

void IslandModel::setLocale(const QLocale &locale)
{
    m_locale = locale;
    m_weather.setLocale(locale);
    m_notes.setLocale(locale);
    m_folders.setLocale(locale);
    m_tasks.setLocale(locale);
    updateClock();
}

void IslandModel::updateClock()
{
    if (!m_now.isValid())
        return;
    m_calendar.update(QDateTime(m_today, m_now), clockTimeText(m_now, true, m_clock.format, m_locale),
                      m_clock.format, m_locale);
    m_timer->setClockFormat(m_clock.format, m_locale);
    m_worldClocks.setClockFormat(m_clock.format, m_locale);
    updateCountdown();
    ClockOptions shown = m_clock;
    // O relógio próprio do app em primeiro plano (mod: IslandPlace::clock).
    if (const AppPlace *app = appPlace(); app && app->number(QLatin1Char('c')) >= 0) {
        const int parts = app->number(QLatin1Char('c'));
        shown.seconds = parts & 1;
        shown.weekday = parts & 2;
        shown.date = parts & 4;
        shown.year = parts & 8;
    }
    // A pílula pequena de só o relógio: a hora sem segundos, com AM e PM (mod: linha 103744).
    QString hidden = clockTimeText(m_now, false, m_clock.format, m_locale);
    QString text;
    QString date;
    if (barSide() != BarTop || upright()) {
        // A barra e a pílula em pé são estreitas (mod: 103736): a hora sem segundos nem AM e PM,
        // e sob ela o dia e o mês, com o AM ou o PM antes. A pílula pequena, sem eles (103746).
        const qsizetype space = hidden.lastIndexOf(QLatin1Char(' '));
        const QString marker = space < 0 ? QString() : hidden.mid(space + 1);
        hidden = hidden.left(space);
        text = m_clock.time ? hidden : QString();
        ClockOptions monthDay = m_clock;
        monthDay.time = monthDay.weekday = monthDay.year = false;
        monthDay.date = true;
        date = ::clockText(m_today, m_now, monthDay, m_locale);
        if (!marker.isEmpty() && m_clock.time)
            date = marker + QLatin1Char(' ') + date;
    } else {
        text = ::clockText(m_today, m_now, shown, m_locale);
    }
    if (text == m_clockText && hidden == m_hiddenClockText && date == m_uprightDate)
        return;
    m_clockText = text;
    m_hiddenClockText = hidden;
    m_uprightDate = date;
    emit clockTextChanged();
}

// As opções da linha valem para a ilha e para cada entalhe.

void IslandModel::setAutoHide(bool on)
{
    if (on == m_autoHide)
        return; // outra opção mudou: a espera em curso continua
    m_autoHide = on;
    for (IslandPart *part : {static_cast<IslandPart *>(this), m_notches[0], m_notches[1], m_notches[2]}) {
        part->m_awaySeconds = 0;
        // Desligada, a linha que escondeu sozinha volta: o mouse não a abriria mais (issue 137).
        if (!on && part->m_minimized && part->m_autoHidden)
            part->setMinimized(false);
        emit part->arrowChanged();
    }
    if (m_style == FixedStyle)
        emit sceneChanged();
}

void IslandModel::setArrowKeepsOpen(bool on)
{
    if (on == m_arrowKeepsOpen)
        return;
    m_arrowKeepsOpen = on;
    for (IslandPart *part : {static_cast<IslandPart *>(this), m_notches[0], m_notches[1], m_notches[2]})
        emit part->arrowChanged();
}

// Tudo o que afasta a ilha ou muda a opacidade da linha passa por aqui.
template <typename Change> void IslandModel::changeShown(Change change)
{
    const bool wasAway = away();
    IslandPart *const all[] = {this, m_notches[0], m_notches[1], m_notches[2]};
    qreal opacity[4];
    for (int i = 0; i < 4; ++i)
        opacity[i] = all[i]->lineOpacity();
    change();
    if (away() != wasAway) {
        if (away()) {
            for (IslandPart *part : all)
                part->hideGear();
            closePanel();
        }
        emit awayChanged();
    }
    for (int i = 0; i < 4; ++i)
        if (all[i]->lineOpacity() != opacity[i])
            emit all[i]->lineOpacityChanged();
}

QList<IslandPart *> IslandModel::parts() const
{
    const QList<IslandPart *> notched = notches();
    return notched.isEmpty() ? QList<IslandPart *>{const_cast<IslandModel *>(this)} : notched;
}

void IslandModel::setLineFade(int choice)
{
    changeShown([&] { m_lineFade = qBound(0, choice, 3); });
}

void IslandModel::setLineOpacity(int percent)
{
    changeShown([&] { m_lineOpacity = qBound(0, percent, 100); });
}

// Mod: ApplyAnimationChoice, 3013-3023.
void IslandModel::setAnimations(bool on, int level, int speed, int rate)
{
    static constexpr int kFrameRates[] = {0, 90, 60, 30};
    level = on ? qBound(0, level, 2) : 2;
    speed = qBound(50, speed, 200);
    const int limit = kFrameRates[qBound(0, rate, 3)];
    if (level == m_animationLevel && speed == m_animationSpeed && limit == m_frameLimit)
        return;
    m_animationLevel = level;
    m_animationSpeed = speed;
    m_frameLimit = limit;
    m_fill.setAnimations(level, speed);
    m_usage.setAnimations(level, speed);
    // As decorações (a troca de cores) ficam na hora a partir das parciais.
    m_look.setDecorationsInstant(level >= 1);
    emit animationsChanged();
}

void IslandModel::setActivationWidth(int pixels)
{
    pixels = qBound(120, pixels, 600);
    if (pixels == m_activationWidth)
        return;
    m_activationWidth = pixels;
    emit activationWidthChanged();
}

void IslandModel::setOverFullscreen(bool on)
{
    if (on == m_overFullscreen)
        return;
    changeShown([&] { m_overFullscreen = on; });
    emit sceneChanged();
}

void IslandModel::setFullscreen(bool fullscreen)
{
    changeShown([&] { m_fullscreen = fullscreen; });
}

void IslandModel::setWindowOverIsland(bool over)
{
    // Uma janela sob a pílula pequena a troca pela linha, e leva a Barra escondida embora.
    changeShown([&] { m_windowOver = over; });
    updateHiddenClock();
}

void IslandModel::setWindowOverHiddenClock(bool over)
{
    changeShown([&] { m_windowOverHiddenClock = over; });
    updateHiddenClock();
}

// A aba Esconder.

void IslandModel::setZoneAsPill(bool on)
{
    if (on == m_zoneAsPill)
        return;
    m_zoneAsPill = on;
    emit activationWidthChanged();
}

void IslandModel::setMinimizeButton(bool on)
{
    if (on == m_minimizeButton)
        return;
    m_minimizeButton = on;
    for (IslandPart *part : {static_cast<IslandPart *>(this), m_notches[0], m_notches[1], m_notches[2]}) {
        emit part->notchChanged();
        emit part->arrowChanged();
    }
}

void IslandModel::setHideClock(bool on)
{
    if (on == m_hideClock)
        return;
    changeShown([&] { m_hideClock = on; });
    updateHiddenClock();
}

void IslandModel::setHideClockEdge(bool on)
{
    if (on == m_hideClockEdge)
        return;
    m_hideClockEdge = on;
    emit hiddenClockChanged();
}

// Mod: HiddenTimeWanted (linha 103223) e HiddenClockCovered (103515). Escondida sozinha (o
// minimizar do usuário mostra a linha), nos estilos Ilha e Fixo junto à borda de cima ou de
// baixo, sem entalhes e sem janela embaixo; a Barra escondida pelo atalho, de qualquer lado.
// A janela embaixo é a que cobre o lugar da pílula pequena, não o da aberta (103515-103525); a
// Barra escondida some por inteiro com uma janela sobre o lugar dela.
bool IslandModel::hiddenClock() const
{
    return hiddenTime() || timerLine();
}

bool IslandModel::hiddenTime() const
{
    if (!m_hideClock)
        return false;
    if (bar())
        return m_barHidden && !(m_windowStateAvailable && m_windowOver);
    return m_autoHide && minimized() && m_autoHidden && notchCount() == 0 && !upright()
        && !(m_windowStateAvailable && m_windowOverHiddenClock);
}

// Mod: TimerLineWanted (103237). Um timer, o Pomodoro ou o cronômetro correndo com a ilha
// minimizada, de qualquer jeito e também com janelas embaixo; na Barra escondida, ao lado da
// hora, onde ela fica (com uma janela embaixo, a Barra some por inteiro: 103216). Nem nos
// entalhes nem em pé: a linha deles não tem lugar.
bool IslandModel::timerLine() const
{
    if (!m_timerLine || !m_timerWanted || upright() || (bar() && barSide() != BarTop) || !m_timer->anyActive())
        return false;
    if (bar())
        return hiddenTime();
    return minimized() && notchCount() == 0;
}

// Mod: HiddenPillText (103274): a hora, o tempo do timer, ou os dois.
QString IslandModel::hiddenPillText() const
{
    const QString timer = timerLine() ? m_timer->pillText() : QString();
    if (timer.isEmpty())
        return m_hiddenClockText;
    return hiddenTime() ? m_hiddenClockText + QStringLiteral("   ") + timer : timer;
}

void IslandModel::updateHiddenClock()
{
    if (hiddenClock() != m_hiddenClockShown) {
        m_hiddenClockShown = !m_hiddenClockShown;
        emit hiddenClockChanged();
    }
    if (const QString text = hiddenPillText(); text != m_hiddenPillText) {
        m_hiddenPillText = text;
        emit hiddenPillTextChanged();
    }
}

// O timer ligado ou desligado muda os itens; desligado, o painel dele fecha.
void IslandModel::setTimerOptions(bool item, bool line)
{
    if (item == m_timerWanted && line == m_timerLine)
        return;
    const bool itemChanged = item != m_timerWanted;
    m_timerWanted = item;
    m_timerLine = line;
    if (!item && m_openPanel == QLatin1String("timer") && m_panelGroup == TimerGroup)
        closePanel();
    updateCountdown();
    updateHiddenClock();
    if (itemChanged)
        notchesChanged();
}

void IslandModel::connectTimer()
{
    // A cada segundo enquanto um corre: o tempo até o próximo e a pílula pequena.
    connect(m_timer, &TimerModel::changed, this, [this] {
        updateCountdown();
        updateHiddenClock();
    });
}

void IslandModel::shareTimer(TimerModel *timer)
{
    if (!timer || timer == m_timer)
        return;
    disconnect(m_timer, nullptr, this, nullptr);
    m_timer = timer;
    connectTimer();
    emit timerShared();
    updateCountdown();
    updateHiddenClock();
}

void IslandModel::setClickThroughKey(bool on)
{
    m_clickThroughKey = on;
    if (!on)
        setClickThrough(false);
}

void IslandModel::setClickThrough(bool on)
{
    if (on == m_clickThrough || (on && !m_clickThroughKey))
        return;
    m_clickThrough = on;
    if (on) {
        // Mod: ApplyClickThrough (linha 104548). Os painéis fecham; a linha que escondeu sozinha
        // e a Barra escondida com só o relógio voltam: sem o mouse, nada as traria de volta.
        closePanel();
        for (IslandPart *part : parts()) {
            part->hideGear();
            if (part->m_minimized && part->m_autoHidden)
                part->setMinimized(false);
        }
        if (bar() && m_barHidden && m_hideClock)
            toggleMinimized();
    }
    emit clickThroughChanged();
    // Mod: SetClickThrough (104573-104578), a bolha de texto de que os cliques passam ou voltam,
    // sem x (-1), na ilha principal e só se ela está à vista (m_visible). `this` é a ilha que o
    // atalho avisa (g_islandWnd, 102679, 104513): a principal, que com entalhes é a base, a do sino
    // (SetNotch(..., nullptr, ...), 120220; as outras são irmãs dela, 120232).
    if (!away())
        (notchCount() > 0 ? notch(notchOf(Bell)) : static_cast<IslandPart *>(this))->showTextBubble(on ? tr("Cliques passam pela pílula") : tr("A pílula volta a receber cliques"));
}

void IslandModel::setWindowStateAvailable(bool available)
{
    if (available == m_windowStateAvailable)
        return;
    m_windowStateAvailable = available;
    emit windowStateAvailableChanged();
}

void IslandModel::toggleMinimized()
{
    if (!bar()) {
        // Com entalhes, todos juntos, como o do sino.
        const QList<IslandPart *> shown = parts();
        const bool minimize = !(notchCount() ? m_notches[notchOf(Bell)] : shown.first())->minimized();
        for (IslandPart *part : shown)
            part->setMinimized(minimize);
        return;
    }
    changeShown([&] { m_barHidden = !m_barHidden; });
    emit sceneChanged(); // escondida, a barra devolve a faixa
    updateHiddenClock();
}

bool IslandModel::openToMinimize() const
{
    if (bar())
        return !m_barHidden;
    return notchCount() ? !m_notches[notchOf(Bell)]->minimized() : !parts().first()->minimized() && minimizable();
}

void IslandModel::setMinimizedAll(bool minimize)
{
    if (bar()) {
        if (m_barHidden != minimize)
            toggleMinimized();
        return;
    }
    for (IslandPart *part : parts())
        if (part->minimized() != minimize)
            part->setMinimized(minimize);
}

void IslandModel::openFromShortcut(bool control)
{
    if (bar() ? m_barHidden : (notchCount() ? m_notches[notchOf(Bell)] : parts().first())->minimized())
        toggleMinimized();
    // shortcut: afastada (tela cheia) não abre nada; o mod aperta as teclas de novo para o
    // Windows abrir o painel dele, e o Plasma não tem como receber as teclas de volta.
    if (away())
        return;
    const QString panel = control ? QStringLiteral("control") : QStringLiteral("notifications");
    const bool page = m_openPanel == QLatin1String("sound") || m_openPanel == QLatin1String("battery")
        || m_openPanel == QLatin1String("brightness") || m_openPanel == QLatin1String("wifi")
        || m_openPanel == QLatin1String("bluetooth");
    if (control && page)
        showWholeControlCenter();
    else if (m_openPanel == panel && !m_panelQuiet)
        closePanel();
    else if (double anchor; placeOf(control ? QStringLiteral("controlCenter") : QStringLiteral("bell"), &anchor))
        // Mod 104748 e 104751: do sino, e a Central do item de rede (o ícone dela).
        openPanel(panel, anchor, false);
    else
        closePanel();
}

// Mod: ShowCapsLock (110233-110247): o estado do Caps Lock na bolha de texto, "⇪  Caps Lock
// ligado" (110243), e não um aviso. Com entalhes, no do sino com dois, no do meio com um ou três
// (110236-110238: !m_notchBase, m_notch == 1); sem eles, na ilha inteira. Fora de vista (m_visible),
// nada (110239).
void IslandModel::showCapsLock(bool on)
{
    if (away())
        return;
    IslandPart *part = this;
    if (notchCount() == 2)
        part = notch(notchOf(Bell));
    else if (notchCount() > 0)
        part = notch(1);
    part->showTextBubble(QStringLiteral("⇪  ") + (on ? tr("Caps Lock ligado") : tr("Caps Lock desligado")));
}

// Mod: OnClipboardChanged (111682-111759). O Klipper dá o texto do item de cima; o mod lê três
// formatos da área de transferência, e aqui cada um se reconhece pelo texto: arquivos copiados
// (CF_HDROP, 111700) são só URLs file://; uma imagem (CF_DIB, 111737) o Klipper escreve como
// "LxAxP imagem" (shortcut: formato do Klipper de memória, não conferido na sessão real; trocar se
// o Klipper mudar).
QString IslandModel::copiedBubbleText(const QString &copied, bool content)
{
    constexpr int kChars = 32; // kClipboardChars (111676)
    const QString done = tr("Copiado");
    const QStringList words = copied.simplified().split(QLatin1Char(' '), Qt::SkipEmptyParts);
    const bool files = !words.isEmpty() && std::all_of(words.begin(), words.end(), [](const QString &w) {
        return w.startsWith(QLatin1String("file:///"));
    });
    if (files) {
        // Um arquivo, o nome (só com o conteúdo à mostra); vários, quantos (111705-111712).
        if (words.size() == 1)
            return content ? done + QStringLiteral(": ") + QUrl(words.first()).fileName() : QString();
        return done + QStringLiteral(": ") + QString::number(words.size()) + tr(" arquivos");
    }
    static const QRegularExpression picture(QStringLiteral("^\\d+x\\d+x\\d+ \\S+$"));
    if (picture.match(copied).hasMatch())
        return tr("Imagem copiada"); // (o mod cala a do Recorte, 111739: o Plasma não tem o seu)
    // Uma linha, sem sequências de espaços, até kChars e as reticências (111716-111736).
    QString line;
    for (int i = 0; i < copied.size() && copied.at(i) != QChar(0) && line.size() <= kChars; ++i) {
        const QChar c = copied.at(i).isSpace() ? QLatin1Char(' ') : copied.at(i);
        if (c != QLatin1Char(' ') || (!line.isEmpty() && !line.endsWith(QLatin1Char(' '))))
            line += c;
    }
    if (line.size() > kChars) {
        line.truncate(kChars);
        line += QChar(0x2026);
    }
    return content && !line.isEmpty() ? done + QStringLiteral(": ") + line : done;
}

// Mod: ShowsNotices (73632): a bolha sai do entalhe do sino com entalhes, ou da ilha inteira. Afastada
// (m_away, 111683), nada; a repetição do mesmo copiado em menos de 1 s também (111751-111755).
// Um texto vazio do Klipper é o histórico limpo, não uma cópia: nada.
void IslandModel::showCopied(const QString &copied, bool on, bool content, double now)
{
    if (!on || away() || copied.isEmpty())
        return;
    const QString what = copiedBubbleText(copied, content);
    if (what.isEmpty() || (what == m_copiedShown && now - m_copiedShownAt < 1))
        return;
    m_copiedShown = what;
    m_copiedShownAt = now;
    IslandPart *part = notchCount() > 0 ? notch(notchOf(Bell)) : this;
    part->showTextBubble(what);
}

void IslandModel::advanceTime(double seconds)
{
    advancePanelHover(seconds);
    m_tray.advance(seconds);
    m_media.advanceTime(seconds);
    m_lyrics.advanceTime(seconds);
    m_visualizer.advanceTime(seconds);
    m_fill.advanceTime(seconds);
    m_notifications.advance(seconds);
    m_drives.advance(seconds);
    m_privacy.advance(seconds);
    const QList<IslandPart *> shown = parts();
    for (IslandPart *part : shown)
        part->ageLine(seconds);
    if (!m_notchEach)
        shown.first()->tick(seconds); // escondem juntos: uma só espera, que olha todos
    else
        for (IslandPart *part : shown)
            part->tick(seconds);
    for (IslandPart *part : {static_cast<IslandPart *>(this), m_notches[0], m_notches[1], m_notches[2]}) {
        part->ageGear(seconds);
    }
    // Depois da bolha envelhecer: o "✓ nome" que a escolha põe nela fica os 1,6 s inteiros.
    m_sound.advanceOutputStep(seconds, m_heldModifiers & Qt::ShiftModifier);
    advanceProfileStep(seconds); // idem: o "✓ nome" dos perfis
    // Olhada de novo a cada passo, como no mod (CheckAutoHide, linha 103163): o estilo, os
    // entalhes ou o lugar podem ter mudado.
    updateHiddenClock();
    updateVisualizerSeen();
}

// Mod: UpdateVisualizerTimer (113716): as barras andam só à vista, na pílula aberta (nem
// minimizada, nem afastada) ou na linha minimizada com a música.
void IslandModel::updateVisualizerSeen()
{
    const auto open = [this](int group) {
        return !(notchCount() == 0 ? static_cast<const IslandPart *>(this) : m_notches[notchOf(group)])->minimized();
    };
    m_visualizer.setSeen(!away() && ((m_visualizer.shown() && open(Visualizer))
                                     || (m_media.musicLineShown() && !open(Media))));
}

void IslandModel::partChanged(IslandPart *part)
{
    updateHiddenClock();
    if (part != this)
        notchesChanged(); // o entalhe vazio some e volta, a seta muda de entalhe
    else if (m_style == FixedStyle)
        emit sceneChanged(); // em linha, a ilha fixa devolve a faixa
}

// Estilos, como no mod (SetAppBarPosition, linha 102938). Medidas em pixels a 100%.

namespace {
constexpr int kBarHeight = 28;
constexpr int kSideBarWidth = 46;
constexpr int kBarInnerCornerRadii[] = {0, 8, 14, 22};
}

template <typename T> void IslandModel::setSceneValue(T &member, T value)
{
    if (member == value)
        return;
    member = value;
    emit sceneChanged();
}

void IslandModel::setStyle(int style)
{
    const bool panel = style == PanelStyle;
    if (panel)
        style = BarStyle; // Gurim OS: o Painel é a Barra com o menu global
    if (style != BarStyle && style != FixedStyle)
        style = IslandStyle; // como no mod, só 1 e 2 mudam o estilo
    if (style == m_style && panel == m_panel)
        return;
    changeShown([&] {
        m_style = style;
        m_panel = panel;
        m_barHidden = false;
    });
    if (bar())
        setMinimized(false); // a barra não minimiza
    notchesChanged(); // cada estilo tem a sua escolha de entalhes
    if (m_now.isValid())
        setNow(m_now);
}

void IslandModel::setBarSide(int side)
{
    side = qBound(0, side, 2);
    if (side == m_barSide)
        return;
    m_barSide = side;
    placeMoved(true); // o lado dos painéis e o relógio em pé mudam junto
}
void IslandModel::setBarAlign(int align) { setSceneValue(m_barAlign, qBound(0, align, 3)); }
void IslandModel::setBarCorners(bool on) { setSceneValue(m_barCorners, on); }
void IslandModel::setBarFixedSides(bool on) { setSceneValue(m_barFixedSides, on); }

// Mod (106263, 106522-106545): os cantos só valem com o relógio no meio, e o põem no meio da
// tela, como o alinhamento automático.
int IslandModel::barClockPlace() const
{
    if (!bar() || !m_clockCenter || m_panel)
        return ClockWithItems;
    if (m_barFixedSides)
        return ClockKeepsSides;
    if (m_barCorners)
        return ClockItemsAtCorners;
    return m_barAlign == 0 ? ClockInTheMiddle : ClockWithItems;
}
void IslandModel::setBarInnerCorners(int choice) { setSceneValue(m_barInnerCorners, qBound(0, choice, 3)); }
void IslandModel::setBarClear(bool on) { setSceneValue(m_barClear, on); }
void IslandModel::setBarClearDesktop(bool on) { setSceneValue(m_barClearDesktop, on); }
void IslandModel::setWindowMaximized(bool maximized) { setSceneValue(m_windowMaximized, maximized); }

int IslandModel::barInnerRadius() const
{
    return bar() ? kBarInnerCornerRadii[m_barInnerCorners] : 0;
}

// Entalhes, como no mod (NotchCountWanted, NotchPlaces, NotchOfGroup, NotchRadius).

void IslandModel::notchesChanged()
{
    placeMoved(false); // a ilha inteira sai ou volta ao seu lugar; a cena muda logo abaixo
    for (IslandPart *part : m_notches) {
        // A superfície que sai da tela pode não avisar a saída do mouse.
        if (part->gone())
            part->m_pointerOnPill = part->m_pointerOnLine = false;
        emit part->notchChanged();
    }
    emit notchChanged(); // a ilha inteira também é uma parte
    emit orderChanged();
    emit sceneChanged();
}

void IslandModel::setFixedNotches(int choice)
{
    choice = qBound(0, choice, 3);
    if (choice == m_fixedNotches)
        return;
    m_fixedNotches = choice;
    notchesChanged();
}

void IslandModel::setPillNotches(int choice)
{
    choice = qBound(0, choice, 3);
    if (choice == m_pillNotches)
        return;
    m_pillNotches = choice;
    notchesChanged();
}

void IslandModel::setNotchCurve(int percent) { setSceneValue(m_notchCurve, qBound(0, percent, 200)); }

void IslandModel::setNotchEach(bool on)
{
    if (on == m_notchEach)
        return;
    m_notchEach = on;
    // Voltam a esconder juntos: todos como o entalhe do sino, que tem a seta e a espera.
    if (!on)
        m_notches[notchOf(Bell)]->setMinimized(m_notches[notchOf(Bell)]->minimized());
    notchesChanged();
}

void IslandModel::setNotchHideEmpty(bool on)
{
    if (on == m_notchHideEmpty)
        return;
    m_notchHideEmpty = on;
    notchesChanged();
}

void IslandModel::setNotchOpen(int choice)
{
    choice = qBound(0, choice, 3);
    if (choice == m_notchOpen)
        return;
    m_notchOpen = choice;
    notchesChanged();
}

void IslandModel::setNotchSides(const QString &sides)
{
    if (sides == m_notchSides)
        return;
    m_notchSides = sides;
    notchesChanged();
}

int IslandModel::notchCount() const
{
    return bar() ? 0 : m_style == FixedStyle ? m_fixedNotches : m_pillNotches;
}

QList<IslandPart *> IslandModel::notches() const
{
    switch (notchCount()) {
    case 1: return {m_notches[1]};
    case 2: return {m_notches[0], m_notches[2]};
    case 3: return {m_notches[0], m_notches[1], m_notches[2]};
    default: return {};
    }
}

int IslandModel::notchOf(int group) const
{
    // Relógio e sino ficam no meio quando nada foi guardado, a Central e o volume à direita
    // (mod: DefaultNotchSide).
    const int side = PillOrder::side(m_notchSides, group);
    // Com dois entalhes, o que é do meio vai para o da esquerda; com um, tudo fica nele.
    const int count = notchCount();
    return count <= 1 ? 1 : count == 2 ? (side == 2 ? 2 : 0) : side;
}

// Uma linha fica no entalhe do grupo antes dela (no começo, do depois), para ficar com ele.
int IslandModel::entryNotch(int index) const
{
    const QList<int> &order = currentOrder();
    if (!PillOrder::isLine(order[index]))
        return notchOf(order[index]);
    for (int i = index - 1; i >= 0; --i)
        if (!PillOrder::isLine(order[i]))
            return notchOf(order[i]);
    for (int i = index + 1; i < order.size(); ++i)
        if (!PillOrder::isLine(order[i]))
            return notchOf(order[i]);
    return notchCount() <= 1 ? 1 : 0;
}

int IslandModel::entryOf(const QString &item)
{
    if (item == QLatin1String("controlCenter"))
        return Network;
    if (item == QLatin1String("volume"))
        return Volume;
    if (item == QLatin1String("battery"))
        return Battery;
    if (item == QLatin1String("brightness"))
        return Brightness;
    if (item == QLatin1String("clock"))
        return Clock;
    if (item == QLatin1String("media"))
        return Media;
    if (item == QLatin1String("tray"))
        return Tray;
    if (item == QLatin1String("bell"))
        return Bell;
    if (item == QLatin1String("apps"))
        return Apps;
    if (item == QLatin1String("microphone"))
        return Microphone;
    if (item == QLatin1String("theme"))
        return Theme;
    if (item == QLatin1String("countdown"))
        return Countdown;
    if (item == QLatin1String("weather"))
        return Weather;
    if (item == QLatin1String("updates"))
        return Updates;
    if (item == QLatin1String("lyrics"))
        return Lyrics;
    if (item == QLatin1String("notes"))
        return Notes;
    if (item == QLatin1String("folders"))
        return Folders;
    if (item == QLatin1String("tasks"))
        return Tasks;
    if (item == QLatin1String("shortcuts"))
        return Shortcuts;
    if (item == QLatin1String("shelf"))
        return Shelf;
    if (item == QLatin1String("wallpaper"))
        return Wallpaper;
    if (item == QLatin1String("recycleBin"))
        return RecycleBin;
    if (item == QLatin1String("power"))
        return Power;
    if (item == QLatin1String("drives"))
        return Drives;
    if (item == QLatin1String("launcher"))
        return Launcher;
    if (item == QLatin1String("commands"))
        return Commands;
    if (item == QLatin1String("aiUsage"))
        return AiUsage;
    if (item == QLatin1String("desktops"))
        return Desktops;
    if (item == QLatin1String("inputMethod"))
        return InputMethod;
    if (item == QLatin1String("privacy"))
        return PrivacyGroup;
    if (item == QLatin1String("usage"))
        return UsageGroup;
    if (item == QLatin1String("netSpeed"))
        return NetSpeedGroup;
    if (item == QLatin1String("worldClocks"))
        return WorldClocks;
    if (item == QLatin1String("timer"))
        return TimerGroup;
    if (item == QLatin1String("visualizer"))
        return Visualizer;
    if (item == QLatin1String("focusedApp"))
        return FocusedApp;
    if (item == QLatin1String("tiling"))
        return TilingLayout;
    if (item.startsWith(QLatin1String("action:"))) {
        const qsizetype i = ControlCenterModel::pillActionKeys().indexOf(item.mid(7));
        return i >= 0 ? PillOrder::kActions[i] : -1;
    }
    if (item == QLatin1String("profiles"))
        return ProfilesGroup;
    if (item.startsWith(QLatin1String("line:"))) {
        bool ok = false;
        const int number = item.mid(5).toInt(&ok);
        return ok && number >= 0 && number < PillOrder::kMaxLines ? PillOrder::kGroups + number : -1;
    }
    return -1;
}

QString IslandModel::itemName(int entry)
{
    switch (entry) {
    case Network: return QStringLiteral("controlCenter");
    case Volume: return QStringLiteral("volume");
    case Battery: return QStringLiteral("battery");
    case Brightness: return QStringLiteral("brightness");
    case Clock: return QStringLiteral("clock");
    case Media: return QStringLiteral("media");
    case Tray: return QStringLiteral("tray");
    case Bell: return QStringLiteral("bell");
    case Apps: return QStringLiteral("apps");
    case ProfilesGroup: return QStringLiteral("profiles");
    case Microphone: return QStringLiteral("microphone");
    case Theme: return QStringLiteral("theme");
    case Countdown: return QStringLiteral("countdown");
    case Weather: return QStringLiteral("weather");
    case Updates: return QStringLiteral("updates");
    case Lyrics: return QStringLiteral("lyrics");
    case Notes: return QStringLiteral("notes");
    case Folders: return QStringLiteral("folders");
    case Tasks: return QStringLiteral("tasks");
    case Shortcuts: return QStringLiteral("shortcuts");
    case Shelf: return QStringLiteral("shelf");
    case Wallpaper: return QStringLiteral("wallpaper");
    case RecycleBin: return QStringLiteral("recycleBin");
    case Power: return QStringLiteral("power");
    case Drives: return QStringLiteral("drives");
    case Launcher: return QStringLiteral("launcher");
    case Commands: return QStringLiteral("commands");
    case AiUsage: return QStringLiteral("aiUsage");
    case Desktops: return QStringLiteral("desktops");
    case InputMethod: return QStringLiteral("inputMethod");
    case PrivacyGroup: return QStringLiteral("privacy");
    case UsageGroup: return QStringLiteral("usage");
    case NetSpeedGroup: return QStringLiteral("netSpeed");
    case WorldClocks: return QStringLiteral("worldClocks");
    case TimerGroup: return QStringLiteral("timer");
    case Visualizer: return QStringLiteral("visualizer");
    case FocusedApp: return QStringLiteral("focusedApp");
    case TilingLayout: return QStringLiteral("tiling");
    default:
        if (const QString key = ControlCenterModel::pillAction(entry); !key.isEmpty())
            return QStringLiteral("action:") + key;
        return QStringLiteral("line:%1").arg(entry - PillOrder::kGroups);
    }
}

// O título e os botões da música não são grupos à parte, como no mod: vão com o item Media (issue 13).
bool IslandModel::groupShown(int group) const
{
    // Escondido no app em foco: não aparece (mod: GroupWanted, 101337); ligar os que ele escolheu é nas opções
    // (options_binding.h, appPlaceOptionOverride).
    if (const AppPlace *app = appPlace(); app && app->hides(group))
        return false;
    return group == Clock || (group == Network && m_controlCenter.itemShown())
        || (group == Volume && m_sound.itemShown()) || (group == Media && m_media.itemShown())
        || (group == Tray && m_tray.itemShown())
        || (group == Bell && m_notifications.bellShown()) || (group == Apps && m_notifications.appsShown())
        || (group == Battery && m_controlCenter.batteryItemShown())
        || (group == Brightness && m_controlCenter.brightnessItemShown())
        || (group == ProfilesGroup && m_profilesWanted)
        || (group == Microphone && m_sound.microphoneShown())
        || (group == Theme && themeButtonShown())
        || (group == Countdown && m_countdownWanted && !m_countdownText.isEmpty())
        || (group == FocusedApp && m_focusWanted && !m_focusName.isEmpty())
        || (group == TilingLayout && m_tiling.shown()) // mod 101408: só com o monitor no relato do KWin
        || (group == Weather && m_weather.wanted()) // a nuvem até o clima vir (mod 105939)
        || (group == Updates && m_updatesWanted) // sempre que a opção está ligada (mod 42245)
        || (group == Lyrics && m_lyrics.itemShown()) // mod 101436
        || (group == Notes && m_notesWanted) // mod 101377
        || (group == Folders && m_foldersWanted) // mod 105789
        || (group == Tasks && m_tasksWanted)
        || (group == Shortcuts && m_shortcutsWanted) // mod 101381
        || (group == Shelf && m_shelfWanted && m_shelf.count() > 0) // mod 101449
        || (group == Wallpaper && m_wallpaperWanted) // mod 105792
        || (group == RecycleBin && m_recycleBinWanted && m_recycleBin.sizeEnough()) // mod 101423
        || (group == Power && m_power.itemShown()) // mod 101361
        || (group == Drives && m_drivesWanted && (m_drives.count() > 0 || m_openPanel == QLatin1String("drives"))) // mod 101397
        || (group == Launcher && m_launcherWanted) // mod 101451
        || (group == Commands && m_commandsWanted) // mod 101447
        || (group == AiUsage && m_aiUsageWanted) // mod 101445
        || (group == Desktops && m_desktopsWanted && m_desktops.count() > 0) // mod 105778
        || (group == InputMethod && m_keyboardWanted && !m_keyboard.text().isEmpty()) // mod 101393
        || (group == PrivacyGroup && m_privacyWanted && m_privacy.any()) // só enquanto um app usa (mod 101394)
        || (group == UsageGroup && m_usage.usageShown()) // mod 101371
        || (group == NetSpeedGroup && m_usage.netShown()) // mod 101415
        || (group == WorldClocks && m_worldClocks.wanted() && !m_worldClocks.inClock()) // mod 101417
        || (group == TimerGroup && m_timerWanted) // o ícone com nenhum correndo (mod 105926)
        || (group == Visualizer && m_visualizer.shown()) // só com algo tocando (mod 101427)
        || m_controlCenter.pillActionShown(ControlCenterModel::pillAction(group));
}

bool IslandModel::groupWanted(int group) const
{
    return group == Clock || (group == Network && m_controlCenter.itemWanted())
        || (group == Volume && m_sound.itemWanted()) || (group == Media && m_media.itemWanted())
        || (group == Tray && m_tray.itemWanted())
        || (group == Bell && m_notifications.bellWanted()) || (group == Apps && m_notifications.appsWanted())
        || (group == Battery && m_controlCenter.batteryItemWanted())
        || (group == Brightness && m_controlCenter.brightnessItemWanted())
        || (group == ProfilesGroup && m_profilesWanted)
        || (group == Microphone && m_sound.microphoneWanted())
        || (group == Theme && m_themeWanted)
        || (group == Countdown && m_countdownWanted)
        || (group == FocusedApp && m_focusWanted)
        || (group == TilingLayout && m_tiling.layoutWanted())
        || (group == Weather && m_weather.wanted())
        || (group == Updates && m_updatesWanted)
        || (group == Lyrics && m_lyrics.wanted())
        || (group == Notes && m_notesWanted)
        || (group == Folders && m_foldersWanted)
        || (group == Tasks && m_tasksWanted)
        || (group == Shortcuts && m_shortcutsWanted) // mod 101381
        || (group == Shelf && m_shelfWanted)
        || (group == Wallpaper && m_wallpaperWanted)
        || (group == RecycleBin && m_recycleBinWanted)
        || (group == Power && m_power.wanted())
        || (group == Drives && m_drivesWanted)
        || (group == Launcher && m_launcherWanted)
        || (group == Commands && m_commandsWanted)
        || (group == AiUsage && m_aiUsageWanted)
        || (group == Desktops && m_desktopsWanted)
        || (group == InputMethod && m_keyboardWanted)
        || (group == PrivacyGroup && m_privacyWanted)
        || (group == UsageGroup && m_usage.usageShown())
        || (group == NetSpeedGroup && m_usage.netShown())
        || (group == WorldClocks && m_worldClocks.wanted() && !m_worldClocks.inClock())
        || (group == TimerGroup && m_timerWanted)
        || (group == Visualizer && m_visualizer.wanted())
        || m_controlCenter.pillActionWanted(ControlCenterModel::pillAction(group));
}

void IslandModel::setOrder(const QString &text)
{
    // O mesmo texto mantém os números das linhas, que a prévia usa enquanto arrasta.
    const bool same = text == m_orderText || text == PillOrder::encode(m_order);
    m_orderText = text;
    if (same)
        return;
    m_order = PillOrder::decode(text);
    notchesChanged();
}

void IslandModel::setClockCenter(bool on)
{
    if (on == m_clockCenter)
        return;
    m_clockCenter = on;
    notchesChanged();
}

void IslandModel::setOrderDrag(bool on)
{
    if (on == m_orderDrag)
        return;
    m_orderDrag = on;
    emit orderChanged();
}

QVariantList IslandModel::orderStrip() const
{
    QList<int> places;
    for (const IslandPart *part : notches())
        places.append(part->place());
    if (places.isEmpty())
        places.append(-1);
    QVariantList strip;
    for (int place : places) {
        QStringList items;
        const QList<int> &order = currentOrder();
        for (qsizetype i = 0; i < order.size(); ++i) {
            const int entry = order[i];
            const bool line = PillOrder::isLine(entry);
            if (!line && (!groupWanted(entry) || (entry == Clock && m_clockCenter && notchCount() == 0)))
                continue;
            if (place < 0 || entryNotch(i) == place)
                items.append(itemName(entry));
        }
        strip.append(QVariantMap{{QStringLiteral("place"), place}, {QStringLiteral("items"), items}});
    }
    return strip;
}

bool IslandModel::canAddLine() const
{
    return std::count_if(m_order.begin(), m_order.end(), PillOrder::isLine) < PillOrder::kMaxLines;
}

void IslandModel::arranged()
{
    notchesChanged();
    emit arrangementChosen(PillOrder::encode(m_order), m_notchSides);
}

// Mod: DragNotchChip (89213) e Island::DropGroup (116835).
void IslandModel::moveItem(const QString &item, int place, const QString &after)
{
    const int entry = entryOf(item);
    if (entry < 0 || !m_order.contains(entry))
        return;
    const QList<int> oldOrder = m_order;
    const QString oldSides = m_notchSides;
    // Uma linha fica no entalhe do grupo antes dela: muda de entalhe pelo seu lugar na ordem.
    if (!PillOrder::isLine(entry) && place >= 0 && notchCount() > 1 && notchOf(entry) != place)
        m_notchSides = PillOrder::withSide(m_notchSides, entry, place);
    qsizetype at = m_order.indexOf(entry);
    m_order.remove(at);
    if (const qsizetype previous = m_order.indexOf(entryOf(after)); !after.isEmpty() && previous >= 0) {
        at = previous + 1;
    } else {
        // No começo do entalhe: antes do primeiro item dele na prévia (uma linha nunca abre
        // um entalhe: depois dele); entalhe vazio, onde estava.
        for (qsizetype i = 0; i < m_order.size(); ++i) {
            const int other = m_order[i];
            if ((PillOrder::isLine(other) || groupWanted(other)) && (place < 0 || entryNotch(i) == place)) {
                at = PillOrder::isLine(entry) ? i + 1 : i;
                break;
            }
        }
    }
    m_order.insert(qMin(at, m_order.size()), entry);
    if (m_order != oldOrder || m_notchSides != oldSides)
        arranged();
}

// Mod: AddOrderSeparator (89166): o menor número livre, depois do primeiro item da prévia.
void IslandModel::addLine()
{
    int number = 0;
    while (number < PillOrder::kMaxLines && m_order.contains(PillOrder::kGroups + number))
        ++number;
    if (number >= PillOrder::kMaxLines)
        return;
    qsizetype at = m_order.size();
    const QVariantList strip = orderStrip();
    for (const QVariant &part : strip) {
        const QStringList items = part.toMap().value(QStringLiteral("items")).toStringList();
        const auto first = std::find_if(items.begin(), items.end(),
                                        [](const QString &i) { return !i.startsWith(QLatin1String("line:")); });
        if (first != items.end()) {
            at = m_order.indexOf(entryOf(*first)) + 1;
            break;
        }
    }
    m_order.insert(at, PillOrder::kGroups + number);
    arranged();
}

void IslandModel::removeLine(const QString &item)
{
    const int entry = entryOf(item);
    if (!PillOrder::isLine(entry))
        return;
    if (m_order.removeAll(entry) > 0)
        arranged();
}

// A força faz 100% valer uma vez e meia um quarto da altura (mod: kNotchCurveStrength).
int IslandModel::notchRadius() const
{
    return qRound(m_look.pillHeight() / 4.0 * (m_notchCurve / 100.0 * 1.5));
}

int IslandModel::notchShoulder() const
{
    const double amount = m_notchCurve / 100.0 * 1.5;
    return qRound(m_look.pillHeight() / 4.0 * amount * amount);
}

void IslandModel::setNotchWanted(int place, double width)
{
    if (place < 0 || place > 2 || m_notchWanted[place] == width)
        return;
    m_notchWanted[place] = width;
    emit notchWantedChanged();
}

double IslandModel::notchBodyMax(int place, double screenWidth, double gap) const
{
    const double curve = notchShoulder();
    const int count = notchCount();
    if (count <= 1)
        return std::max(0.0, screenWidth - curve * 2 - gap * 2);
    if (count == 2) {
        // Esquerda e direita: o que o outro toma da sua parte sobra.
        const double both = screenWidth - curve * 2 - gap;
        const double other = m_notchWanted[place == 0 ? 2 : 0];
        return std::max(0.0, both - std::min(other, both / 2));
    }
    // Três: o do meio entre o que os lados precisam (até a parte deles); os lados, no que o
    // do meio deixa de cada metade.
    const double all = screenWidth - curve * 4 - gap * 2;
    const double share = all / 3;
    const double sides = std::max(std::min(m_notchWanted[0], share), std::min(m_notchWanted[2], share));
    const double middleMax = std::max(0.0, all - sides * 2);
    if (place == 1)
        return middleMax;
    const double middle = std::min(std::max(m_notchWanted[1], 0.0), middleMax);
    return std::max(0.0, (screenWidth - middle) / 2 - curve * 2 - gap);
}

// Posição, como no mod (CurrentPlace 74938, MinimizableAt 107684, FinishDrag 101301).

void IslandModel::placeMoved(bool scene)
{
    if (m_minimized && !minimizable())
        setMinimized(false);
    updateClock(); // em pé, o relógio é mais curto
    emit placeChanged();
    if (scene)
        emit sceneChanged();
}

void IslandModel::setPlace(int x, int y)
{
    const QPointF place(qBound(0, x, 1000) / 1000.0, qBound(0, y, 1000) / 1000.0);
    if (place == m_place)
        return;
    m_place = place;
    placeMoved();
}

void IslandModel::setEdgeGap(int pixels)
{
    pixels = qBound(0, pixels, 48);
    if (pixels == m_edgeGap)
        return;
    m_edgeGap = pixels;
    m_stripHeight = m_look.pillHeight() + 2 * m_edgeGap;
    placeMoved();
}

void IslandModel::setFreeDrag(bool on)
{
    if (on == m_freeDrag)
        return;
    m_freeDrag = on;
    emit placeChanged();
}

void IslandModel::setVerticalSides(bool on)
{
    if (on == m_verticalSides)
        return;
    m_verticalSides = on;
    placeMoved();
}

QPointF IslandModel::place() const
{
    if (m_dragging)
        return m_dragPlace;
    if (const AppPlace *app = appSpot())
        return {app->x / 1000.0, app->y / 1000.0};
    return m_place;
}

int IslandModel::edgeGap() const
{
    if (!wholeIslandPlaced())
        return 0;
    const AppPlace *app = appSpot();
    return app && app->gap() >= 0 ? app->gap() : m_edgeGap;
}

// Mod: AppPlacesStyleOf (42805): a Barra e o Fixo têm a lista deles, o estilo Ilha a sua só sem entalhes.
const AppPlace *IslandModel::appPlace() const
{
    const int style = m_style == BarStyle ? AppPlacesBar : m_style == FixedStyle ? AppPlacesFixed
        : notchCount() == 0 ? AppPlacesIsland : -1;
    if (style < 0)
        return nullptr;
    const int index = findAppPlace(m_appPlaces[style], m_foregroundApp);
    return index < 0 ? nullptr : &m_appPlaces[style].at(index);
}

// Mod: SpotPlace (74933) e AppPlaceKeepsSpot (44092): o lugar, a borda e o tamanho só no estilo Ilha.
const AppPlace *IslandModel::appSpot() const
{
    return m_style == IslandStyle ? appPlace() : nullptr;
}

const QList<int> &IslandModel::currentOrder() const
{
    const AppPlace *app = appPlace();
    if (!app || app->order().isEmpty())
        return m_order;
    if (app->order() != m_appOrderText) {
        m_appOrderText = app->order();
        m_appOrder = PillOrder::decode(m_appOrderText);
    }
    return m_appOrder;
}

void IslandModel::appPlaceChanged()
{
    updateUsageForApp();
    emit notchChanged(); // os ícones do app
    placeMoved();
    emit appPlaceSwitched();
    notchesChanged(); // os grupos escondidos no app
}

// Mod 101336-101342: o app com lugar próprio ("a") mostra os grupos que não escondeu, e o do uso, sem
// nenhum dos três escolhido, mostra os três (105700). Os outros grupos seguem o lugar pelas opções
// (options_binding.h) e por groupShown.
void IslandModel::updateUsageForApp()
{
    const AppPlace *app = appPlace();
    const bool before = m_usage.usageShown();
    m_usage.setForApp(app && app->fields.contains(QLatin1Char('a')) && !app->hides(UsageGroup));
    if (before != m_usage.usageShown())
        notchesChanged();
}

void IslandModel::setAppPlaces(const QList<AppPlace> &island, const QList<AppPlace> &fixed, const QList<AppPlace> &bar)
{
    const QList<AppPlace> places[3] = {island, fixed, bar};
    bool same = true;
    for (int style = 0; style < 3; ++style)
        same = same && encodeAppPlaces(places[style]) == encodeAppPlaces(m_appPlaces[style]);
    if (same)
        return;
    for (int style = 0; style < 3; ++style)
        m_appPlaces[style] = places[style];
    appPlaceChanged();
}

void IslandModel::setForegroundApp(const QString &appId)
{
    m_foregroundWanted = appId;
    // O painel aberto pega o teclado e ninguém fica na frente: a ilha fica no lugar do app até
    // ele fechar (mod: RecheckPlaceApp, 101281).
    if ((appId.isEmpty() && !m_openPanel.isEmpty()) || appId == m_foregroundApp)
        return;
    const AppPlace *before = appPlace();
    m_foregroundApp = appId;
    if (before || appPlace())
        appPlaceChanged();
}

static bool atEdge(double fraction) { return fraction < 0.001 || fraction > 0.999; }

bool IslandModel::upright() const
{
    const QPointF p = place();
    return wholeIslandPlaced() && m_verticalSides && atEdge(p.x()) && !atEdge(p.y());
}

int IslandModel::uprightWidth() const { return qRound(46 * m_look.pillHeight() / 30.0); }

bool IslandModel::atBottom() const { return wholeIslandPlaced() && !upright() && place().y() > 0.5; }

int IslandModel::panelSide() const
{
    using S = SurfaceScene;
    if (barSide() != BarTop)
        return barSide() == BarLeft ? S::Right : S::Left;
    if (upright())
        return place().x() < 0.5 ? S::Right : S::Left;
    return atBottom() ? S::Top : S::Bottom;
}

bool IslandModel::minimizable() const
{
    if (bar())
        return false;
    return !wholeIslandPlaced() || atEdge(place().y()) || upright();
}

int IslandModel::islandAnchors() const
{
    using S = SurfaceScene;
    if (m_dragging)
        return S::Top | S::Bottom | S::Left | S::Right;
    auto along = [](double fraction, int start, int end) {
        return fraction < 0.001 ? start : fraction > 0.999 ? end : qAbs(fraction - 0.5) < 0.001 ? 0 : start;
    };
    const QPointF p = place();
    return along(p.x(), S::Left, S::Right) | along(p.y(), S::Top, S::Bottom);
}

QPointF IslandModel::pillOrigin(const QSizeF &area, const QSizeF &pill) const
{
    const double gap = edgeGap();
    const QPointF p = place();
    return {std::round(gap + p.x() * std::max(0.0, area.width() - 2 * gap - pill.width())),
            std::round(gap + p.y() * std::max(0.0, area.height() - 2 * gap - pill.height()))};
}

QPointF IslandModel::placeFrom(const QSizeF &area, const QSizeF &pill, const QPointF &origin) const
{
    const double gap = edgeGap();
    auto fraction = [gap](double at, double room) { return room > 0 ? qBound(0.0, (at - gap) / room, 1.0) : 0.5; };
    return {fraction(origin.x(), area.width() - 2 * gap - pill.width()),
            fraction(origin.y(), area.height() - 2 * gap - pill.height())};
}

void IslandModel::dragPill(const QSizeF &area, const QSizeF &pill, const QPointF &origin)
{
    if (!canDrag())
        return;
    m_dragging = true;
    m_dragPlace = placeFrom(area, pill, origin);
    placeMoved();
}

void IslandModel::dropPill(const QSizeF &area, const QSizeF &pill, const QPointF &origin)
{
    if (!canDrag())
        return;
    QPointF chosen = placeFrom(area, pill, origin);
    // O ponto da grade mais perto, até 64 px (mod: snap = 64 × escala).
    const double gap = edgeGap();
    const QSizeF room(std::max(0.0, area.width() - 2 * gap - pill.width()),
                      std::max(0.0, area.height() - 2 * gap - pill.height()));
    double best = 64 * m_look.scale();
    const QPointF from = chosen;
    for (double x : {0.0, 0.5, 1.0}) {
        for (double y : {0.0, 0.5, 1.0}) {
            const double distance = std::hypot((from.x() - x) * room.width(), (from.y() - y) * room.height());
            if (distance < best) {
                best = distance;
                chosen = {x, y};
            }
        }
    }
    m_dragging = false;
    m_dragPlace = {};
    const int x = qRound(chosen.x() * 1000), y = qRound(chosen.y() * 1000);
    // Com o app na frente, o lugar é o dele (mod: SetIslandPlace). Sem quem grave, a pílula
    // fica onde foi solta.
    if (const AppPlace *app = appSpot()) {
        const QString appId = app->appId;
        AppPlace &own = m_appPlaces[AppPlacesIsland][findAppPlace(m_appPlaces[AppPlacesIsland], appId)];
        own.x = x;
        own.y = y;
        emit placeChosen(appId, x, y);
    } else {
        emit placeChosen(QString(), x, y);
        m_place = QPointF(x / 1000.0, y / 1000.0);
    }
    placeMoved();
}

bool IslandModel::fixedStrip() const
{
    if (m_style != FixedStyle)
        return false;
    bool strip = false;
    for (const SurfaceScene &scene : surfaces()) {
        if (scene.role == SurfaceScene::Island && scene.notch >= 0)
            return false;
        strip = strip || (scene.role == SurfaceScene::Reserve && scene.exclusiveZone > 0);
    }
    return strip;
}

QList<SurfaceScene> IslandModel::surfaces() const
{
    using S = SurfaceScene;
    QList<S> scene;
    const QList<IslandPart *> parts = notches();
    // Cada entalhe é uma superfície colada à borda de cima; os dos lados, ao canto da tela.
    for (const IslandPart *part : parts) {
        if (part->gone())
            continue;
        S notch;
        notch.notch = part->place();
        notch.anchors = S::Top | (part->place() == 0 ? S::Left : part->place() == 2 ? S::Right : 0);
        // Dentro da faixa que a superfície de reserva guarda: ignora as zonas (com 0 o KWin empurraria
        // o entalhe para baixo da própria faixa).
        notch.exclusiveZone = -1;
        notch.aboveFullscreen = m_overFullscreen;
        scene.append(notch);
    }
    S island;
    island.aboveFullscreen = m_overFullscreen;
    island.anchors = islandAnchors();
    const QPointF p = place();
    // Nas quatro aparências a reserva é uma superfície separada e a ilha fica dentro da faixa que ela
    // guarda: ignora as zonas. Com 0, o KWin a poria depois da faixa (a Barra desceria 28 px).
    island.exclusiveZone = -1;
    S reserve;
    reserve.role = S::Reserve;
    reserve.takesInput = false;
    if (!bar()) {
        // Fixo: a pílula e a distância da borda dos dois lados; nada em linha ou escondendo sozinha.
        // Com entalhes, só a altura deles, enquanto algum não é linha (mod: SetAppBarPosition);
        // o entalhe escondido por estar vazio não muda a faixa.
        // Sem entalhes, a faixa fica na borda da ilha: a de baixo na metade de baixo, a do lado
        // em pé; longe das bordas, onde a ilha não vira linha, nada (mod: linha 102962).
        const bool notched = !parts.isEmpty();
        const int edge = notched ? int(S::Top) : upright() ? (p.x() < 0.5 ? S::Left : S::Right)
            : atBottom() ? S::Bottom : S::Top;
        const bool sideways = edge == S::Left || edge == S::Right;
        const int strip = notched ? m_look.pillHeight() : sideways ? uprightWidth() + 2 * m_edgeGap : m_stripHeight;
        const bool open = notched ? std::any_of(parts.begin(), parts.end(),
                                                [](const IslandPart *part) { return !part->minimized(); })
                                  : !minimized() && minimizable();
        reserve.anchors = edge | (sideways ? S::Top | S::Bottom : S::Left | S::Right);
        reserve.exclusiveEdge = edge;
        reserve.exclusiveZone = open && !m_autoHide ? strip : 0;
        reserve.size = sideways ? QSize(strip, 0) : QSize(0, strip);
        if (notched)
            return scene << reserve;
    } else if (m_barSide == BarTop) {
        island.anchors = reserve.anchors = S::Top | S::Left | S::Right;
        island.size = QSize(0, kBarHeight + barInnerRadius());
        reserve.exclusiveEdge = S::Top;
        reserve.exclusiveZone = m_barHidden ? 0 : kBarHeight;
        reserve.size = QSize(0, kBarHeight);
    } else {
        const int side = m_barSide == BarLeft ? S::Left : S::Right;
        island.anchors = reserve.anchors = S::Top | S::Bottom | side;
        island.size = QSize(kSideBarWidth + barInnerRadius(), 0);
        reserve.exclusiveEdge = side;
        reserve.exclusiveZone = m_barHidden ? 0 : kSideBarWidth;
        reserve.size = QSize(kSideBarWidth, 0);
    }
    return {island, reserve};
}

QMargins IslandModel::desktopReserve() const
{
    if (bar()) {
        if (m_barHidden)
            return {};
        switch (barSide()) {
        case BarLeft:
            return QMargins(kSideBarWidth, 0, 0, 0);
        case BarRight:
            return QMargins(0, 0, kSideBarWidth, 0);
        default:
            return QMargins(0, kBarHeight, 0, 0);
        }
    }
    // Entalhes: colados à borda de cima, com a altura da pílula.
    if (!notches().isEmpty())
        return QMargins(0, m_look.pillHeight() + m_edgeGap, 0, 0);
    // Ilha e Fixo: a pílula fechada e a distância da borda dos dois lados, na borda em que ela está.
    if (upright()) {
        const int w = uprightWidth() + 2 * m_edgeGap;
        return place().x() < 0.5 ? QMargins(w, 0, 0, 0) : QMargins(0, 0, w, 0);
    }
    const int h = m_look.pillHeight() + 2 * m_edgeGap;
    return atBottom() ? QMargins(0, 0, 0, h) : QMargins(0, h, 0, 0);
}

void IslandModel::setClockSeconds(bool seconds)
{
    m_clock.seconds = seconds;
    updateClock();
}

void IslandModel::openSettings()
{
    hideGear();
    for (IslandPart *part : m_notches)
        part->hideGear();
    emit settingsRequested();
}

// Painéis (mod: Island::OnClick, HoverOpen e HoverCloseTick).

IslandPart *IslandModel::panelPart() const
{
    return notchCount() == 0 ? const_cast<IslandModel *>(this) : m_notches[notchOf(m_panelGroup)];
}

// O painel de cada item; os próximos painéis entram aqui.
QString IslandModel::panelOf(const QString &item) const
{
    if (item == QLatin1String("volume") && m_sound.available())
        return QStringLiteral("sound");
    if (item == QLatin1String("controlCenter"))
        return QStringLiteral("control");
    // Os botões do Wi-Fi e do Bluetooth na pílula: a página do controle, sozinha.
    if (item == QLatin1String("action:network"))
        return QStringLiteral("wifi");
    if (item == QLatin1String("action:bluetooth"))
        return QStringLiteral("bluetooth");
    // A bateria abre só a bateria e a energia; o brilho, só o brilho.
    if (item == QLatin1String("battery") && m_controlCenter.batteryItemShown())
        return QStringLiteral("battery");
    if (item == QLatin1String("brightness") && m_controlCenter.brightnessItemShown())
        return QStringLiteral("brightness");
    if (item == QLatin1String("media") && m_media.itemShown())
        return QStringLiteral("media");
    // Mod 118446: o visualizador abre o painel do que está tocando.
    if (item == QLatin1String("visualizer") && m_visualizer.shown() && m_media.present())
        return QStringLiteral("media");
    if (item == QLatin1String("bell") && m_notifications.bellShown())
        return QStringLiteral("notifications");
    if (item == QLatin1String("profiles"))
        return QStringLiteral("profiles");
    // Mod: OpenWeather (73771), também antes do clima vir: é no painel que se escolhe a cidade.
    if (item == QLatin1String("weather") && m_weather.wanted())
        return QStringLiteral("weather");
    // Mod 118512: o painel das atualizações (também pelo mouse parado, HoverPanel 118067).
    if (item == QLatin1String("updates") && m_updatesWanted)
        return QStringLiteral("updates");
    // Mod 118441: o painel das letras.
    if (item == QLatin1String("lyrics") && m_lyrics.wanted())
        return QStringLiteral("lyrics");
    // Mod: OpenListPanel (73816).
    if (item == QLatin1String("notes") && m_notesWanted)
        return QStringLiteral("notes");
    if (item == QLatin1String("tasks") && m_tasksWanted)
        return QStringLiteral("tasks");
    // Mod 118603: o painel das pastas.
    if (item == QLatin1String("folders") && m_foldersWanted)
        return QStringLiteral("folders");
    if (item == QLatin1String("shortcuts") && m_shortcutsWanted)
        return QStringLiteral("shortcuts");
    // Mod 118582: o painel da prateleira (também pelo mouse parado, HoverPanel 118074).
    if (item == QLatin1String("shelf") && m_shelfWanted)
        return QStringLiteral("shelf");
    // Mod 118606: o painel dos papéis de parede (também pelo mouse parado, HoverPanel 118077).
    if (item == QLatin1String("wallpaper") && m_wallpaperWanted)
        return QStringLiteral("wallpaper");
    // Mod 118567: o painel da lixeira (também pelo mouse parado, HoverPanel 118072).
    if (item == QLatin1String("recycleBin") && m_recycleBinWanted)
        return QStringLiteral("recycleBin");
    // Mod 118490: o menu da energia, a menos que o clique rode a única ação ligada (118091: nem pelo
    // mouse parado).
    if (item == QLatin1String("power") && m_power.itemShown() && !m_power.runsOnClick())
        return QStringLiteral("power");
    // Mod 118517: o painel dos pendrives (não abre pelo mouse parado: não está no HoverPanel, 118050).
    if (item == QLatin1String("drives") && m_drivesWanted)
        return QStringLiteral("drives");
    // Mod 118579: o painel do lançador (também fora do HoverPanel, 118050: só abre por clique).
    if (item == QLatin1String("launcher") && m_launcherWanted)
        return QStringLiteral("launcher");
    // Mod 118585: o ícone dos comandos abre o painel deles (só por clique, fora do HoverPanel); os
    // botões da pílula rodam o comando e não passam por aqui.
    if (item == QLatin1String("commands") && m_commandsWanted)
        return QStringLiteral("commands");
    // Mod 118576: o painel do uso de IA (também pelo mouse parado, HoverPanel 118073).
    if (item == QLatin1String("aiUsage") && m_aiUsageWanted)
        return QStringLiteral("aiUsage");
    // Mod 118600: o painel das áreas de trabalho (também pelo mouse parado, HoverPanel 118075).
    if (item == QLatin1String("desktops") && m_desktopsWanted)
        return QStringLiteral("desktops");
    // Mod 118609: o menu do layout (também pelo mouse parado, HoverPanel 118078); só com o item à vista.
    if (item == QLatin1String("tiling") && m_tiling.shown())
        return QStringLiteral("tiling");
    // Mod 118392: o painel dos layouts (também pelo mouse parado, HoverPanel 118062); só com o item à vista.
    if (item == QLatin1String("inputMethod") && m_keyboardWanted && !m_keyboard.text().isEmpty())
        return QStringLiteral("keyboard");
    // Mod 118534 e 118642: o painel do uso, na aba do que se clicou (também pelo mouse parado,
    // HoverPanel 118079-118082); só com o item à vista.
    if (item == QLatin1String("netSpeed") && m_usage.netShown())
        return QStringLiteral("usage");
    if (item.startsWith(QLatin1String("usage:")) && m_usage.usageShown())
        return QStringLiteral("usage");
    // Mod 118523: o painel do timer.
    if (item == QLatin1String("timer") && m_timerWanted)
        return QStringLiteral("timer");
    // Mod 118550: um alarme ou um timer, o painel deles na aba do que conta; um evento, o
    // calendário no dia dele.
    if (item == QLatin1String("countdown") && !m_countdownText.isEmpty())
        return m_countdownKind == CountdownEvent ? QStringLiteral("calendar") : QStringLiteral("timer");
    // Mod 118545: o item de um relógio de outra cidade leva a onde se adicionam (no Windows, as
    // configurações de data e hora; aqui, o editor no painel do calendário).
    if (item == QLatin1String("worldClocks") && groupShown(WorldClocks))
        return QStringLiteral("calendar");
    return item == QLatin1String("clock") ? QStringLiteral("calendar") : QString();
}

void IslandModel::openPanel(const QString &panel, double anchor, bool quiet, const QString &item)
{
    const bool countdown = item == QLatin1String("countdown");
    const bool worldClocks = item == QLatin1String("worldClocks");
    if (panel == m_openPanel && anchor == m_panelAnchor && quiet == m_panelQuiet && (m_panelGroup == Countdown) == countdown
        && (m_panelGroup == WorldClocks) == worldClocks)
        return;
    // O editor dos relógios abre com o clique no item deles e fecha com o painel.
    if (worldClocks && panel == QLatin1String("calendar"))
        m_worldClocks.setEditing(true);
    else if (panel != m_openPanel)
        m_worldClocks.setEditing(false);
    if (panel != m_openPanel && panel == QLatin1String("calendar"))
        m_calendar.showToday();
    if (countdown && panel == QLatin1String("calendar"))
        m_calendar.showDate(m_countdownDay);
    // Mod: ShowTab e ShowActivity (60936-60955), pelo tempo até o próximo ou pelo item: o tempo
    // na pílula abre as Live Activities (118524-118531), atrás delas a aba do clicado (a pílula
    // o escolhe na aba antes do clique); o ícone, o painel na aba de antes.
    if (panel == QLatin1String("timer") && countdown)
        m_timer->showTab(m_countdownKind == CountdownAlarm ? TimerModel::AlarmsTab
                         : m_countdownKind == CountdownTimer ? TimerModel::TimerTab
                                                             : TimerModel::PomodoroTab);
    else if (panel == QLatin1String("timer") && item == QLatin1String("timer") && m_timer->pillMode() >= 0)
        m_timer->showActivity(m_timer->pillTimers().contains(m_timer->tab()) ? m_timer->tab() : m_timer->pillMode());
    else if (panel == QLatin1String("timer") && item == QLatin1String("timer"))
        m_timer->showTab(-1);
    // Mod: OnClose (61014): as durações mudadas pela roda ficam guardadas ao fechar.
    if (m_openPanel == QLatin1String("timer") && panel != m_openPanel)
        m_timer->saveLengths();
    if (panel != m_openPanel && panel == QLatin1String("media"))
        m_media.collapseMixer();
    if (panel != m_openPanel && panel == QLatin1String("weather"))
        m_weather.panelOpened();
    // Mod 73755: olha de novo se já faz tempo (OpenUpdates).
    if (panel != m_openPanel && panel == QLatin1String("updates"))
        m_updates.panelOpened();
    if (panel != m_openPanel && panel == QLatin1String("notifications"))
        m_notifications.listOpened();
    // Antes de contar como aberto: tirar os que sumiram não o fecha (mod: AfterPrune, 75796).
    if (panel != m_openPanel && panel == QLatin1String("shelf"))
        m_shelf.panelOpened();
    if (panel != m_openPanel && panel == QLatin1String("wallpaper"))
        m_wallpapers.panelOpened();
    if (panel != m_openPanel && panel == QLatin1String("recycleBin"))
        m_recycleBin.panelOpened();
    else if (panel != m_openPanel && m_openPanel == QLatin1String("recycleBin"))
        m_recycleBin.panelClosed();
    if (panel != m_openPanel && panel == QLatin1String("power"))
        m_power.panelOpened();
    else if (panel != m_openPanel && m_openPanel == QLatin1String("power"))
        m_power.panelClosed();
    if (!panel.isEmpty() && panel != m_openPanel)
        m_notifications.panelOpened(panel == QLatin1String("notifications")); // saem do mesmo lugar
    IslandPart *const part = panelPart();
    if (!panel.isEmpty())
        // A Central aberta pela seta de uma página aberta sozinha fica onde estava, sob o
        // item dela.
        m_panelGroup = panel == QLatin1String("sound") ? Volume
            : panel == QLatin1String("battery") ? Battery
            : panel == QLatin1String("brightness") ? Brightness
            : item == QLatin1String("visualizer") ? Visualizer // sai do entalhe dele
            : panel == QLatin1String("media") ? Media
            : panel == QLatin1String("notifications") ? Bell
            : panel == QLatin1String("wifi") ? Group(entryOf(QStringLiteral("action:network")))
            : panel == QLatin1String("bluetooth") ? Group(entryOf(QStringLiteral("action:bluetooth")))
            : panel == QLatin1String("profiles") ? ProfilesGroup
            : panel == QLatin1String("weather") ? Weather
            : panel == QLatin1String("updates") ? Updates
            : panel == QLatin1String("lyrics") ? Lyrics
            : panel == QLatin1String("notes") ? Notes
            : panel == QLatin1String("folders") ? Folders
            : panel == QLatin1String("tasks") ? Tasks
            : panel == QLatin1String("shortcuts") ? Shortcuts
            : panel == QLatin1String("shelf") ? Shelf
            : panel == QLatin1String("wallpaper") ? Wallpaper
            : panel == QLatin1String("recycleBin") ? RecycleBin
            : panel == QLatin1String("power") ? Power
            : panel == QLatin1String("drives") ? Drives
            : panel == QLatin1String("launcher") ? Launcher
            : panel == QLatin1String("commands") ? Commands
            : panel == QLatin1String("aiUsage") ? AiUsage
            : panel == QLatin1String("desktops") ? Desktops
            : panel == QLatin1String("tiling") ? TilingLayout
            : panel == QLatin1String("mosaicControl") ? Group(entryOf(QStringLiteral("action:komorebi")))
            : panel == QLatin1String("keyboard") ? InputMethod
            : panel == QLatin1String("usage") ? (item == QLatin1String("netSpeed") || (item.isEmpty() && m_panelGroup == NetSpeedGroup) ? NetSpeedGroup : UsageGroup)
            : countdown ? Countdown
            : worldClocks && groupShown(WorldClocks) ? WorldClocks
            : panel == QLatin1String("timer") ? TimerGroup
            : panel.startsWith(QLatin1String("tray")) ? Tray
            : panel == QLatin1String("control") ? (m_openPanel == QLatin1String("sound") || m_openPanel == QLatin1String("battery")
                                                           || m_openPanel == QLatin1String("brightness")
                                                           || m_openPanel == QLatin1String("wifi")
                                                           || m_openPanel == QLatin1String("bluetooth")
                                                       ? m_panelGroup
                                                       : Network)
            : Clock;
    const bool menuClosed = m_openPanel == QLatin1String("trayMenu") && panel != m_openPanel;
    m_openPanel = panel;
    if (panel == QLatin1String("usage") && !item.isEmpty())
        m_usage.setKind(usageKindOf(item));
    m_usage.setPanelOpen(panel == QLatin1String("usage"));
    m_folders.setShown(panel == QLatin1String("folders"));
    m_drives.setOpen(panel == QLatin1String("drives"));
    m_launcher.setOpen(panel == QLatin1String("launcher"));
    m_commands.setOpen(panel == QLatin1String("commands"));
    updateDrivesShown();
    m_panelAnchor = anchor;
    m_panelQuiet = quiet;
    m_hoverSeconds = 0;
    if (panel.isEmpty()) {
        // Fechado com o mouse ainda no item: só reabre depois que ele sai e volta. A
        // superfície que sai da tela pode não avisar a saída do mouse.
        m_hoverItem.clear();
        m_pointerOnPanel = false;
    } else {
        panelPart()->hideGear(); // os dois ficam no mesmo lugar sob a pílula
    }
    if (part != panelPart())
        emit sceneChanged(); // a superfície do painel muda de entalhe
    emit panelChanged();
    if (menuClosed)
        m_tray.menuClosed();
    if (panel.isEmpty())
        setForegroundApp(m_foregroundWanted);
}

void IslandModel::showWholeControlCenter()
{
    if (!m_openPanel.isEmpty())
        openPanel(QStringLiteral("control"), m_panelAnchor, false);
}

// Mod 73778-73806: o painel sai de onde o item ficaria na pílula, ou do meio dela se ele não
// está lá (placeOf); o clique em OnClick (118192) passa o item do botão, e o do uso é o da CPU.
void IslandModel::openFromControlCenter(const QString &item)
{
    // Mod 73788 e 89817: o botão da privacidade fecha a Central e abre a página com as três coisas.
    if (item == QLatin1String("privacy")) {
        closePanel();
        m_privacy.open(QString());
        return;
    }
    // Mod 88446: o quadrado do microfone silencia a entrada e a Central fica aberta.
    if (item == QLatin1String("microphone")) {
        m_sound.toggleMicrophone();
        return;
    }
    const QString slot = item == QLatin1String("stopwatch") || item == QLatin1String("pomodoro")
            || item == QLatin1String("alarms") ? QStringLiteral("timer")
        : item == QLatin1String("usage") ? QStringLiteral("usage:cpu")
                                         : item;
    double anchor = kMiddleAnchor;
    const bool placed = placeOf(slot, &anchor);
    const auto openAt = [&](const QString &panel, const QString &on = QString()) {
        if (placed)
            openPanel(panel, anchor, false, on);
        else
            closePanel(); // o mod fecha os outros e não abre este (117970)
    };
    // Mod 73809 (OpenTimerTab): o painel do timer na aba do quadrado; aberto, só troca de aba.
    const int tab = item == QLatin1String("timer") ? TimerModel::TimerTab
        : item == QLatin1String("stopwatch") ? TimerModel::StopwatchTab
        : item == QLatin1String("pomodoro") ? TimerModel::PomodoroTab
        : item == QLatin1String("alarms") ? TimerModel::AlarmsTab
                                          : -1;
    if (tab >= 0) {
        m_timer->showTab(tab);
        if (m_openPanel != QLatin1String("timer"))
            openAt(QStringLiteral("timer"));
        return;
    }
    // Mod 73794: o tempo até o próximo, como o clique no item; sem nada por vir, o calendário.
    if (item == QLatin1String("countdown")) {
        if (m_countdownText.isEmpty())
            openAt(QStringLiteral("calendar"));
        else
            openAt(panelOf(item), item);
        return;
    }
    // O sino e o relógio abrem também fora da pílula; a mídia, com algo tocando. As anotações,
    // as tarefas e os atalhos, mesmo sem o botão deles na pílula (mod: OpenListPanel, 89761-89772).
    // Mod 118490 e 118492: como o clique no item; a única ação ligada roda sem abrir o menu.
    if (item == QLatin1String("power") && m_power.runsOnClick()) {
        closePanel();
        m_power.runOnly();
        return;
    }
    const QString panel = item == QLatin1String("bell") ? QStringLiteral("notifications")
        : item == QLatin1String("power") ? item
        : item == QLatin1String("clock") || item == QLatin1String("worldClocks") ? QStringLiteral("calendar")
        : item == QLatin1String("notes") || item == QLatin1String("tasks") || item == QLatin1String("shortcuts")
            || item == QLatin1String("folders") || item == QLatin1String("wallpaper") || item == QLatin1String("drives")
            || item == QLatin1String("desktops") || item == QLatin1String("recycleBin") || item == QLatin1String("usage")
            || item == QLatin1String("tiling") // mod 41161: o botão do layout abre o menu dele
            || item == QLatin1String("updates") // mod 89756: OpenUpdates, mesmo sem o item na pílula
            || item == QLatin1String("weather") // mod 89751: OpenWeather, também com o clima desligado
            || item == QLatin1String("profiles")
            || item == QLatin1String("trayList") ? item // mod 73783: a lista, seja qual for o estilo da bandeja
        : item == QLatin1String("media") && (m_media.present() || m_media.itemShown()) ? QStringLiteral("media")
        : item == QLatin1String("inputMethod") ? panelOf(item) // só com o texto à vista
                                                        : QString();
    if (!panel.isEmpty())
    {
        // Mod 41145: o botão do uso abre como o item da CPU (118642), na aba dela.
        if (panel == QLatin1String("usage") && m_openPanel == panel && m_usage.kind() != UsageModel::Cpu)
            m_usage.setKind(UsageModel::Cpu);
        else
            openAt(panel, item == QLatin1String("worldClocks") ? item : item == QLatin1String("usage") ? QStringLiteral("usage:cpu") : QString());
    }
}

// A aba de um item do uso: "usage:cpu", "usage:ram", "usage:gpu" ou "netSpeed".
int IslandModel::usageKindOf(const QString &item)
{
    return item == QLatin1String("netSpeed") ? UsageModel::Net
        : item == QLatin1String("usage:ram")  ? UsageModel::Ram
        : item == QLatin1String("usage:gpu")  ? UsageModel::Gpu
                                              : UsageModel::Cpu;
}

void IslandModel::setUsageOptions(bool cpu, bool ram, bool vram, bool net)
{
    const bool usageWas = m_usage.usageShown(), netWas = m_usage.netShown();
    m_usage.setOptions(cpu, ram, vram, net);
    if (usageWas != m_usage.usageShown() || netWas != m_usage.netShown())
        notchesChanged();
}

void IslandModel::clickItem(const QString &item, double anchor)
{
    // Mod 111503: o botão do mosaico abre a seção dele sozinha, sob o botão; outro clique a fecha.
    if (item == QLatin1String("action:komorebi")) {
        if (m_openPanel == QLatin1String("mosaicControl") && !m_panelQuiet)
            closePanel();
        else
            openPanel(QStringLiteral("mosaicControl"), anchor, false, item);
        return;
    }
    // Mod 118613: a bolinha de uma área de trabalho ("tilingDot:2") leva a ela.
    if (item.startsWith(QLatin1String("tilingDot:"))) {
        m_tiling.chooseDot(item.mid(10).toInt());
        return;
    }
    const QString panel = panelOf(item);
    // Mod 118651 e 118536: com o painel aberto em outra aba, o clique mostra a deste item, sem fechar.
    if (panel == QLatin1String("usage") && m_openPanel == panel && m_usage.kind() != usageKindOf(item)) {
        m_usage.setKind(usageKindOf(item));
        return;
    }
    if (panel.isEmpty()) {
        if (item.startsWith(QLatin1String("action:")))
            m_controlCenter.runPillAction(item.mid(7));
        else if (item == QLatin1String("microphone"))
            m_sound.toggleMicrophone(); // mod: 118499
        else if (item == QLatin1String("focusedApp"))
            emit focusedAppActivationRequested(); // mod: 118622; quem tem a janela a traz
        else if (item == QLatin1String("theme"))
            m_controlCenter.launch(QStringLiteral("darkMode")); // mod: 118636, o oposto do em uso
        else if (item == QLatin1String("power"))
            m_power.runOnly(); // mod 118492: só uma ação ligada, e sem perguntar
        return;
    }
    if (panel == m_openPanel && !m_panelQuiet)
        closePanel();
    else
        openPanel(panel, anchor, false, item);
}

bool IslandModel::reminderShown() const
{
    return m_notifications.banner().value(QStringLiteral("kind")) == QLatin1String("reminder");
}

void IslandModel::openReminder()
{
    const QDate day = m_calendar.reminderDate();
    m_calendar.dismissReminder();
    if (double anchor; placeOf(QStringLiteral("clock"), &anchor))
        openPanel(QStringLiteral("calendar"), anchor, false);
    else
        closePanel();
    m_calendar.showDate(day);
}

bool IslandModel::placeOf(const QString &item, double *anchor) const
{
    const auto middleOf = [this](const QString &name) -> std::optional<double> {
        for (const IslandPart *part : parts())
            if (const auto middle = part->itemMiddle(name))
                return middle;
        return std::nullopt;
    };
    if (const auto middle = middleOf(item)) {
        *anchor = *middle;
        return true;
    }
    // Mod 117951-117970: na Barra deitada, de onde cai o relógio; sem ele, nada abre.
    if (bar() && barSide() == BarTop) {
        const auto clock = middleOf(QStringLiteral("clock"));
        *anchor = clock.value_or(kMiddleAnchor);
        return clock.has_value();
    }
    *anchor = kMiddleAnchor;
    return true;
}

void IslandModel::closePanel()
{
    openPanel(QString(), m_panelAnchor, false);
}

void IslandModel::pressPanel()
{
    if (!m_openPanel.isEmpty())
        openPanel(m_openPanel, m_panelAnchor, false);
}

void IslandModel::setHoverOpens(bool on)
{
    m_hoverOpens = on;
    if (!on && m_panelQuiet)
        closePanel();
}

void IslandModel::hoverItem(const QString &item, double anchor)
{
    m_hoverItem = item;
    m_hoverAnchor = anchor;
    if (m_openPanel.isEmpty())
        m_hoverSeconds = 0;
}

void IslandModel::filesOverItem(const QString &item, double anchor)
{
    const QString over = item == QLatin1String("folders") ? item : QString();
    if (over == m_filesOnItem)
        return;
    m_filesOnItem = over;
    m_filesAnchor = anchor;
    m_filesOpenTimer.stop();
    m_filesLeftTimer.stop();
    if (!over.isEmpty() && m_openPanel != over)
        m_filesOpenTimer.start();
    // Mod 117584: saídos do item com o painel aberto, ele fecha daqui a pouco se não foram para ele.
    if (over.isEmpty() && m_openPanel == QLatin1String("folders"))
        m_filesLeftTimer.start();
    emit filesOnItemChanged();
}

// Mod: CloseIfDragLeft (69314): o painel aberto sob os arquivos (sem clique nele) fecha quando
// eles já não estão nele nem no item.
void IslandModel::closeIfDragLeft()
{
    if (m_openPanel == QLatin1String("folders") && m_panelQuiet && !m_folders.filesOverNow() && m_filesOnItem.isEmpty())
        closePanel();
}

void IslandModel::advancePanelHover(double seconds)
{
    constexpr double kOpenAfter = 0.45, kCloseAfter = 0.6, kSlack = 1e-9;
    if (m_openPanel.isEmpty()) {
        // O mouse parado não abre o editor dos relógios: o item deles não está no HoverPanel (118043).
        const QString panel = m_hoverOpens && m_hoverItem != QLatin1String("worldClocks") ? panelOf(m_hoverItem) : QString();
        if (panel.isEmpty())
            return;
        m_hoverSeconds += seconds;
        if (m_hoverSeconds >= kOpenAfter - kSlack)
            openPanel(panel, m_hoverAnchor, true, m_hoverItem);
    } else if (m_panelQuiet) {
        // Um arquivo saindo arrastado da prateleira: o ponteiro deixa o painel, que fica até o
        // soltar (mod: StaysWhenDeactivated, 68051).
        // Arquivos arrastados sobre o item das pastas ou o painel delas também: eles não movem o
        // mouse (mod: m_filesOver, 69315).
        const bool held = panelPart()->m_pointerOnPill || m_pointerOnPanel || m_shelf.dragging()
            || !m_filesOnItem.isEmpty() || m_folders.filesOverNow();
        m_hoverSeconds = held ? 0 : m_hoverSeconds + seconds;
        if (m_hoverSeconds >= kCloseAfter - kSlack)
            closePanel();
    }
}

// Perfis (mod: PillGroup::Profiles, ProfilesPanel e StepShiftChoice).

void IslandModel::setProfilesWanted(bool on)
{
    if (on == m_profilesWanted)
        return;
    m_profilesWanted = on;
    if (!on && m_openPanel == QLatin1String("profiles"))
        closePanel();
    notchesChanged();
}

void IslandModel::setNotesWanted(bool on)
{
    if (on == m_notesWanted)
        return;
    m_notesWanted = on;
    if (!on && m_openPanel == QLatin1String("notes"))
        closePanel();
    notchesChanged();
}

void IslandModel::setFoldersWanted(bool on)
{
    if (on == m_foldersWanted)
        return;
    m_foldersWanted = on;
    if (!on && m_openPanel == QLatin1String("folders"))
        closePanel();
    notchesChanged();
}

void IslandModel::setTasksWanted(bool on)
{
    if (on == m_tasksWanted)
        return;
    m_tasksWanted = on;
    if (!on && m_openPanel == QLatin1String("tasks"))
        closePanel();
    notchesChanged();
}

void IslandModel::setShortcutsWanted(bool on)
{
    if (on == m_shortcutsWanted)
        return;
    m_shortcutsWanted = on;
    if (!on && m_openPanel == QLatin1String("shortcuts"))
        closePanel();
    notchesChanged();
}

void IslandModel::setWallpaperWanted(bool on)
{
    if (on == m_wallpaperWanted)
        return;
    m_wallpaperWanted = on;
    if (!on && m_openPanel == QLatin1String("wallpaper"))
        closePanel();
    notchesChanged();
}

void IslandModel::setRecycleBinWanted(bool on)
{
    if (on == m_recycleBinWanted)
        return;
    m_recycleBinWanted = on;
    if (!on && m_openPanel == QLatin1String("recycleBin"))
        closePanel();
    notchesChanged();
}

void IslandModel::setUpdatesWanted(bool on)
{
    if (on == m_updatesWanted)
        return;
    m_updatesWanted = on;
    if (!on && m_openPanel == QLatin1String("updates"))
        closePanel();
    m_updates.setWanted(on);
    notchesChanged();
}

void IslandModel::setDrivesWanted(bool on)
{
    if (on == m_drivesWanted)
        return;
    m_drivesWanted = on;
    if (!on && m_openPanel == QLatin1String("drives"))
        closePanel();
    updateDrivesShown();
    notchesChanged();
}

void IslandModel::setLauncherWanted(bool on)
{
    if (on == m_launcherWanted)
        return;
    m_launcherWanted = on;
    if (!on && m_openPanel == QLatin1String("launcher"))
        closePanel();
    // Desligado, o que o lançador leu é esquecido (mod 101676).
    m_launcher.setWanted(on);
    notchesChanged();
}

void IslandModel::setCommandsWanted(bool on)
{
    if (on == m_commandsWanted)
        return;
    m_commandsWanted = on;
    if (!on && m_openPanel == QLatin1String("commands"))
        closePanel();
    notchesChanged();
}

void IslandModel::setAiUsageOptions(bool on, bool claude, bool codex)
{
    const bool changed = on != m_aiUsageWanted;
    m_aiUsageWanted = on;
    if (!on && m_openPanel == QLatin1String("aiUsage"))
        closePanel();
    // Desligado, a fonte para de ler (a ligação vê o que o modelo diz).
    m_aiUsage.setOptions(on, claude, codex);
    if (changed)
        notchesChanged();
}

void IslandModel::setDesktopsWanted(bool on)
{
    if (on == m_desktopsWanted)
        return;
    m_desktopsWanted = on;
    if (!on && m_openPanel == QLatin1String("desktops"))
        closePanel();
    updateDesktopsShown();
    notchesChanged();
}

void IslandModel::setKeyboardWanted(bool on)
{
    if (on == m_keyboardWanted)
        return;
    m_keyboardWanted = on;
    if (!on && m_openPanel == QLatin1String("keyboard"))
        closePanel();
    updateKeyboardShown();
    notchesChanged();
}

void IslandModel::updateKeyboardShown()
{
    const bool shown = groupShown(InputMethod);
    if (shown == m_keyboardShown)
        return;
    m_keyboardShown = shown;
    notchesChanged();
}

void IslandModel::showKeyboardBubble(const QString &text)
{
    // Uma vez só, do entalhe que fala (mod 110618: o do meio, ou com dois o do sino), com a ilha
    // minimizada e fora da Barra (110621).
    if (!m_keyboardWanted || bar())
        return;
    const int count = notchCount();
    IslandPart *const part = count == 0 ? this : count == 2 ? m_notches[notchOf(Bell)] : m_notches[1];
    if (part->minimized())
        part->showTextBubble(text);
}

void IslandModel::setWorldClocksOptions(bool on, bool inClock)
{
    m_worldClocks.setOptions(on, inClock); // o item aparece ou some por updateWorldClocksShown
}

// O item aparece ou some com as duas opções (mod 101417): os entalhes se refazem.
void IslandModel::updateWorldClocksShown()
{
    const bool shown = groupShown(WorldClocks);
    if (shown == m_worldClocksShown)
        return;
    m_worldClocksShown = shown;
    if (!shown && m_panelGroup == WorldClocks && m_openPanel == QLatin1String("calendar"))
        closePanel();
    notchesChanged();
}

void IslandModel::updateTilingShown()
{
    const bool shown = groupShown(TilingLayout);
    if (shown == m_tilingShown)
        return;
    m_tilingShown = shown;
    notchesChanged();
}

void IslandModel::updateDesktopsShown()
{
    const bool shown = groupShown(Desktops);
    if (shown == m_desktopsShown)
        return;
    m_desktopsShown = shown;
    notchesChanged();
}

void IslandModel::setPrivacyWanted(bool on)
{
    if (on == m_privacyWanted)
        return;
    m_privacyWanted = on;
    updatePrivacyShown();
    notchesChanged();
}

void IslandModel::updatePrivacyShown()
{
    const bool shown = groupShown(PrivacyGroup);
    if (shown == m_privacyShown)
        return;
    m_privacyShown = shown;
    notchesChanged();
}

void IslandModel::updateDrivesShown()
{
    const bool shown = groupShown(Drives);
    if (shown == m_drivesShown)
        return;
    m_drivesShown = shown;
    notchesChanged();
}

void IslandModel::wheelWallpaper(int step, double anchor)
{
    m_wallpaperAnchor = anchor;
    m_wallpapers.step(step);
}

void IslandModel::setShelfWanted(bool on)
{
    if (on == m_shelfWanted)
        return;
    m_shelfWanted = on;
    if (!on && m_openPanel == QLatin1String("shelf"))
        closePanel();
    notchesChanged();
}

void IslandModel::setThemeButtonWanted(bool on)
{
    if (on == m_themeWanted)
        return;
    m_themeWanted = on;
    notchesChanged();
}

// O mod o mostra sempre (101373); sem o comando que troca o esquema, não faria nada.
bool IslandModel::themeButtonShown() const
{
    return m_themeWanted && m_controlCenter.reasonOf(QStringLiteral("darkMode")) == ControlCenterModel::Usable;
}

void IslandModel::setFocusedOptions(bool app, bool title)
{
    if (app == m_focusWanted && title == m_focusTitleWanted)
        return;
    m_focusWanted = app;
    m_focusTitleWanted = title;
    emit focusedChanged();
    notchesChanged();
}

void IslandModel::setFocusedApp(const QString &name, const QString &icon, const QString &title, bool desktop)
{
    const QString shownName = desktop ? tr("Área de trabalho") : name;
    const QString shownIcon = desktop ? QString() : icon;
    const QString shownTitle = desktop ? QString() : title;
    if (shownName == m_focusName && shownIcon == m_focusIcon && shownTitle == m_focusTitle)
        return;
    const bool shownBefore = !m_focusName.isEmpty();
    m_focusName = shownName;
    m_focusIcon = shownIcon;
    m_focusTitle = shownTitle;
    emit focusedChanged();
    if (shownBefore != !shownName.isEmpty())
        notchesChanged();
}

// Mod: ReadFocusTitle (111314), sem o nome do app no fim ("Página - Navegador"); igual ao nome,
// nenhum.
QString IslandModel::focusedTitle() const
{
    if (!m_focusTitleWanted)
        return {};
    QString title = m_focusTitle;
    for (const char *between : {" - ", " — ", " – "}) {
        const QString end = QString::fromUtf8(between) + m_focusName;
        if (!m_focusName.isEmpty() && title.size() > end.size() && title.endsWith(end)) {
            title.chop(end.size());
            break;
        }
    }
    return title == m_focusName ? QString() : title;
}

// Mod: FocusedText (111342).
QString IslandModel::focusedText() const
{
    const QString title = focusedTitle();
    return title.isEmpty() ? m_focusName : m_focusName + QStringLiteral(" · ") + title;
}

void IslandModel::setCountdownOptions(bool on, bool events)
{
    if (on == m_countdownWanted && events == m_countdownEvents)
        return;
    m_countdownWanted = on;
    m_countdownEvents = events;
    updateCountdown();
    notchesChanged(); // a prévia mostra o item ligado
}

void IslandModel::setCountdownKinds(bool alarms, bool timer, bool pomodoro)
{
    m_countdownAlarms = alarms;
    m_countdownTimer = timer;
    m_countdownPomodoro = pomodoro;
    updateCountdown();
}

// Mod: UpdateExtraItems (102138), o mais perto do que foi escolhido nas próximas 12 horas (um
// evento, um alarme ligado, o fim do timer, a próxima parte do Pomodoro), e UntilText (60479).
void IslandModel::updateCountdown()
{
    constexpr int kLimit = 12 * 60;
    int best = kLimit + 1;
    QString title;
    QDate day;
    QString text;
    if (m_countdownWanted) {
        int minutes = 0;
        QString name;
        if (m_countdownEvents && m_calendar.nextTimedEvent(kLimit, &name, &minutes, &day) && minutes < best) {
            best = minutes;
            title = name;
            m_countdownKind = CountdownEvent;
        }
        if (m_countdownAlarms && m_now.isValid()) {
            const QDateTime now(m_today, m_now);
            for (const TimerModel::Alarm &alarm : m_timer->alarmList()) {
                const int until = TimerModel::minutesUntil(alarm, now);
                if (alarm.on && until < best) {
                    best = until;
                    title = alarm.name.isEmpty() ? tr("Alarme") : alarm.name;
                    m_countdownKind = CountdownAlarm;
                }
            }
        }
        // Não com o item do timer na pílula: ele já os mostra, ao segundo (mod 102170).
        for (int mode : {TimerModel::Timer, TimerModel::Pomodoro}) {
            const bool chosen = !m_timerWanted && (mode == TimerModel::Timer ? m_countdownTimer : m_countdownPomodoro);
            if (!chosen || !m_timer->running(mode))
                continue;
            const int until = int(std::ceil(m_timer->left(mode) / 60));
            if (until <= best) {
                best = until;
                title = m_timer->modeName(mode);
                m_countdownKind = mode == TimerModel::Timer ? CountdownTimer : CountdownPomodoro;
            }
        }
        if (best <= kLimit)
            text = best <= 0 ? tr("começando agora")
                : best < 60  ? tr("em %1 min").arg(best)
                : best % 60 == 0 ? tr("em %1 h").arg(best / 60)
                                 : tr("em %1 h %2 min").arg(best / 60).arg(best % 60);
        else
            title.clear();
    }
    m_countdownDay = day;
    if (title == m_countdownTitle && text == m_countdownText)
        return;
    const bool shownBefore = !m_countdownText.isEmpty();
    m_countdownTitle = title;
    m_countdownText = text;
    emit countdownChanged();
    if (shownBefore != !text.isEmpty()) {
        if (text.isEmpty() && m_panelGroup == Countdown
            && (m_openPanel == QLatin1String("calendar") || m_openPanel == QLatin1String("timer")))
            closePanel();
        notchesChanged();
    }
}

void IslandModel::setProfiles(const QStringList &names, int active, bool canAdd)
{
    if (names == m_profileNames && active == m_activeProfile && canAdd == m_canAddProfile)
        return;
    m_profileNames = names;
    m_activeProfile = active;
    m_canAddProfile = canAdd;
    if (m_stepIndex >= names.size())
        m_stepIndex = -1;
    emit profilesChanged();
}

void IslandModel::stepProfile(int direction)
{
    const int count = int(m_profileNames.size());
    if (count == 0 || direction == 0)
        return;
    const int from = m_stepIndex >= 0 ? m_stepIndex : m_activeProfile;
    m_stepIndex = from < 0 ? (direction > 0 ? 0 : count - 1) : (from + (direction > 0 ? 1 : -1) + count) % count;
    m_stepSeconds = 0;
    emit profileBubble(m_profileNames[m_stepIndex]);
}

void IslandModel::chooseProfile(int index)
{
    closePanel();
    if (index >= 0 && index < m_profileNames.size())
        emit profileChosen(index);
}

// Como no mod, o escolhido vale ao soltar o Shift (heldModifiers, do compositor). Sem o
// estado das teclas (o Shift veio só no evento da roda), vale depois de uma pausa na roda.
void IslandModel::advanceProfileStep(double seconds)
{
    if (m_stepIndex < 0)
        return;
    m_stepSeconds += seconds;
    if (m_heldModifiers & Qt::ShiftModifier) {
        m_stepShiftHeld = true;
        return;
    }
    if (m_stepShiftHeld || m_stepSeconds >= 0.8 - 1e-9) {
        m_stepShiftHeld = false;
        const int index = std::exchange(m_stepIndex, -1);
        m_stepSeconds = 0;
        if (index != m_activeProfile)
            emit profileChosen(index);
        // Depois de aplicado, o que foi escolhido, com o "✓" (111826-111831).
        emit profileBubble(QStringLiteral("✓ ") + m_profileNames.value(index));
    }
}
