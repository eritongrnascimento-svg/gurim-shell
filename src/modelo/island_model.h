// Modelo da ilha: recebe as opções e o estado do sistema e descreve a cena.
// Não desenha nem fala com o sistema.
#pragma once

#include "armazenamento/app_places.h"
#include <QMargins>
#include "calendar_model.h"
#include "clock_text.h"
#include "control_center_model.h"
#include "island_part.h"
#include "look_model.h"
#include "lyrics_model.h"
#include "media_model.h"
#include "tray_model.h"
#include "notifications_model.h"
#include "pill_order.h"
#include "sound_model.h"
#include "status_notices.h"
#include "timer_model.h"
#include "fill_model.h"
#include "visualizer_model.h"
#include "weather_model.h"
#include "folders_model.h"
#include "notes_model.h"
#include "tasks_model.h"
#include "shortcuts_model.h"
#include "shelf_model.h"
#include "wallpapers_model.h"
#include "desktops_model.h"
#include "tiling_model.h"
#include "keyboard_model.h"
#include "world_clocks_model.h"
#include "drives_model.h"
#include "updates_model.h"
#include "launcher_model.h"
#include "commands_model.h"
#include "ai_usage_model.h"
#include "privacy_model.h"
#include "usage_model.h"
#include "power_model.h"
#include "recycle_bin_model.h"

#include <QList>
#include <QObject>
#include <QPointF>
#include <QSize>
#include <QSizeF>
#include <QString>
#include <QTime>
#include <QVariantList>

// Uma superfície layer-shell da cena. Quem a cria é o aplicativo.
struct SurfaceScene {
    // Os mesmos valores das âncoras do layer-shell.
    enum Edge { Top = 1, Bottom = 2, Left = 4, Right = 8 };
    // A ilha, ou a superfície invisível que reserva a faixa nos estilos Fixo e Barra.
    enum Role { Island, Reserve };

    Role role = Island;
    int anchors = Top;
    // 0: fica fora das faixas reservadas e não reserva nada; -1: ignora as faixas.
    int exclusiveZone = 0;
    int exclusiveEdge = 0; // a borda da zona; 0 quando não reserva
    // 0 em uma dimensão: a do desenho (ilha) ou a que as âncoras esticam (reserva).
    QSize size;
    bool takesInput = true;
    // O entalhe desta superfície: -1 a ilha inteira, 0 esquerda, 1 meio, 2 direita.
    int notch = -1;
    // Fica sobre aplicativos em tela cheia (islandOverFullscreen): a camada de cima de todas.
    bool aboveFullscreen = false;
};

// A ilha inteira é também uma parte: a que vale quando não há entalhes.
class IslandModel : public IslandPart {
    Q_OBJECT
    Q_PROPERTY(QString clockText READ clockText NOTIFY clockTextChanged)
    Q_PROPERTY(LookModel *look READ look CONSTANT)
    // Afastada: há um aplicativo em tela cheia, ou a Barra foi escondida pelo atalho.
    Q_PROPERTY(bool away READ away NOTIFY awayChanged)
    // A largura da faixa que traz a linha de volta.
    Q_PROPERTY(int activationWidth READ activationWidth NOTIFY activationWidthChanged)
    // A faixa tão larga quanto a pílula aberta, se ela for maior (islandZoneAsPill).
    Q_PROPERTY(bool zoneAsPill READ zoneAsPill NOTIFY activationWidthChanged)
    // Só o relógio ao esconder (islandHideClock): a linha, ou a Barra escondida pelo atalho, vira
    // a pílula pequena com a hora; colada na borda da tela com islandHideClockEdge.
    Q_PROPERTY(bool hiddenClock READ hiddenClock NOTIFY hiddenClockChanged)
    Q_PROPERTY(bool hideClockEdge READ hideClockEdge NOTIFY hiddenClockChanged)
    Q_PROPERTY(QString hiddenClockText READ hiddenClockText NOTIFY clockTextChanged)
    // Um timer correndo com a ilha minimizada (islandTimerLine): a mesma pílula pequena com o
    // anel e o tempo, ao lado da hora ou sozinho (mod: TimerLineWanted e HiddenPillText, 103237
    // e 103274). O texto inteiro da pílula pequena: a hora, o do timer ou os dois.
    Q_PROPERTY(bool timerLine READ timerLine NOTIFY hiddenClockChanged)
    Q_PROPERTY(QString hiddenPillText READ hiddenPillText NOTIFY hiddenPillTextChanged)
    // Em pé (a Barra de lado e a pílula em pé), o dia e o mês sob a hora; deitada, vazio.
    Q_PROPERTY(QString uprightDate READ uprightDate NOTIFY clockTextChanged)
    // O atalho de deixar os cliques passarem está ligado: a ilha não recebe o mouse.
    Q_PROPERTY(bool clickThrough READ clickThrough NOTIFY clickThroughChanged)
    // As animações em uso: o nível (molas::Level; desligadas, nenhuma), a velocidade em
    // porcentagem e o limite de quadros por segundo (0, o da tela).
    Q_PROPERTY(int animationLevel READ animationLevel NOTIFY animationsChanged)
    Q_PROPERTY(int animationSpeed READ animationSpeed NOTIFY animationsChanged)
    Q_PROPERTY(int frameLimit READ frameLimit NOTIFY animationsChanged)
    // Falso: as opções que dependem do estado das janelas ficam esmaecidas com o motivo.
    Q_PROPERTY(bool windowStateAvailable READ windowStateAvailable NOTIFY windowStateAvailableChanged)
    // O estilo Barra, para o desenho.
    Q_PROPERTY(bool bar READ bar NOTIFY sceneChanged)
    // Gurim OS: o estilo Painel (islandBar 3): a Barra no topo com o menu do Gurim, o nome do app e
    // o menu global à esquerda, os itens no fim (como a barra de menus do macOS).
    Q_PROPERTY(bool panelMode READ panelMode NOTIFY sceneChanged)
    Q_PROPERTY(int barSide READ barSide NOTIFY sceneChanged)
    Q_PROPERTY(int barAlign READ barAlign NOTIFY sceneChanged)
    Q_PROPERTY(int barClockPlace READ barClockPlace NOTIFY sceneChanged)
    Q_PROPERTY(int barInnerRadius READ barInnerRadius NOTIFY sceneChanged)
    Q_PROPERTY(bool barTransparent READ barTransparent NOTIFY sceneChanged)
    // O estilo Fixa reservando a faixa, sem entalhes: onde o vidro fosco se estende (mod: UpdateGlass, 110401).
    Q_PROPERTY(bool fixedStrip READ fixedStrip NOTIFY sceneChanged)
    // As curvas dos entalhes, em pixels.
    Q_PROPERTY(int notchRadius READ notchRadius NOTIFY sceneChanged)
    Q_PROPERTY(int notchShoulder READ notchShoulder NOTIFY sceneChanged)
    Q_PROPERTY(QVariantList notchWanted READ notchWanted NOTIFY notchWantedChanged)
    // O painel aberto ("" nenhum) e o meio do item de onde ele saiu, a partir da ponta
    // esquerda da pílula.
    Q_PROPERTY(QString openPanel READ openPanel NOTIFY panelChanged)
    Q_PROPERTY(double panelAnchor READ panelAnchor NOTIFY panelChanged)
    Q_PROPERTY(bool panelQuiet READ panelQuiet NOTIFY panelChanged)
    Q_PROPERTY(bool pointerOnPanel MEMBER m_pointerOnPanel)
    // O item sob arquivos arrastados, aceso enquanto estão nele (mod: m_dropOnFolders, 74506).
    Q_PROPERTY(QString filesOnItem READ filesOnItem NOTIFY filesOnItemChanged)
    // As teclas modificadoras seguras, como o compositor as vê (KModifierKeyInfo): no Wayland o
    // clique e a roda chegam sem elas a uma superfície sem foco de teclado (Qt::KeyboardModifiers).
    Q_PROPERTY(int heldModifiers MEMBER m_heldModifiers NOTIFY heldModifiersChanged)
    // A posição (aba Posição): o lugar em uso, de 0 a 1 em cada eixo, a distância da borda,
    // em pé numa lateral, na metade de baixo, a borda da pílula de onde o painel sai.
    Q_PROPERTY(double placeX READ placeX NOTIFY placeChanged)
    Q_PROPERTY(double placeY READ placeY NOTIFY placeChanged)
    Q_PROPERTY(int edgeGap READ edgeGap NOTIFY placeChanged)
    Q_PROPERTY(bool upright READ upright NOTIFY placeChanged)
    Q_PROPERTY(int uprightWidth READ uprightWidth NOTIFY placeChanged)
    Q_PROPERTY(bool atBottom READ atBottom NOTIFY placeChanged)
    Q_PROPERTY(int panelSide READ panelSide NOTIFY placeChanged)
    Q_PROPERTY(bool canDrag READ canDrag NOTIFY placeChanged)
    Q_PROPERTY(bool dragging READ dragging NOTIFY placeChanged)
    Q_PROPERTY(int islandAnchors READ islandAnchors NOTIFY placeChanged)
    Q_PROPERTY(CalendarModel *calendar READ calendar CONSTANT)
    // O lembrete de um evento à mostra, como aviso.
    Q_PROPERTY(bool reminderShown READ reminderShown NOTIFY reminderShownChanged)
    Q_PROPERTY(SoundModel *sound READ sound CONSTANT)
    Q_PROPERTY(ControlCenterModel *controlCenter READ controlCenter CONSTANT)
    Q_PROPERTY(MediaModel *media READ media CONSTANT)
    Q_PROPERTY(WeatherModel *weather READ weather CONSTANT)
    Q_PROPERTY(LyricsModel *lyrics READ lyrics CONSTANT)
    Q_PROPERTY(NotesModel *notes READ notes CONSTANT)
    Q_PROPERTY(FoldersModel *folders READ folders CONSTANT)
    Q_PROPERTY(TasksModel *tasks READ tasks CONSTANT)
    Q_PROPERTY(ShortcutsModel *shortcuts READ shortcuts CONSTANT)
    Q_PROPERTY(ShelfModel *shelf READ shelf CONSTANT)
    Q_PROPERTY(bool shelfWanted READ shelfWanted NOTIFY orderChanged)
    Q_PROPERTY(bool commandsWanted READ commandsWanted NOTIFY orderChanged)
    Q_PROPERTY(WallpapersModel *wallpapers READ wallpapers CONSTANT)
    Q_PROPERTY(DrivesModel *drives READ drives CONSTANT)
    Q_PROPERTY(UpdatesModel *updates READ updates CONSTANT)
    Q_PROPERTY(LauncherModel *launcher READ launcher CONSTANT)
    Q_PROPERTY(CommandsModel *commands READ commands CONSTANT)
    Q_PROPERTY(AiUsageModel *aiUsage READ aiUsage CONSTANT)
    Q_PROPERTY(PrivacyModel *privacy READ privacy CONSTANT)
    Q_PROPERTY(UsageModel *usage READ usage CONSTANT)
    Q_PROPERTY(RecycleBinModel *recycleBin READ recycleBin CONSTANT)
    Q_PROPERTY(PowerModel *power READ power CONSTANT)
    Q_PROPERTY(DesktopsModel *desktops READ desktops CONSTANT)
    // O mosaico do KWin: o layout e as áreas na pílula, o menu e a seção da Central (issue 86).
    Q_PROPERTY(TilingModel *tiling READ tiling CONSTANT)
    Q_PROPERTY(KeyboardModel *keyboard READ keyboard CONSTANT)
    Q_PROPERTY(WorldClocksModel *worldClocks READ worldClocks CONSTANT)
    Q_PROPERTY(TimerModel *timer READ timer NOTIFY timerShared)
    Q_PROPERTY(VisualizerModel *visualizer READ visualizer CONSTANT)
    Q_PROPERTY(FillModel *fill READ fill CONSTANT)
    Q_PROPERTY(TrayModel *tray READ tray CONSTANT)
    Q_PROPERTY(NotificationsModel *notifications READ notifications CONSTANT)
    // A ordem dos itens: a prévia das Configurações e Ctrl + arrastar na ilha.
    Q_PROPERTY(QVariantList orderStrip READ orderStrip NOTIFY orderChanged)
    Q_PROPERTY(bool canAddLine READ canAddLine NOTIFY orderChanged)
    Q_PROPERTY(bool clockCenter READ clockCenter NOTIFY orderChanged)
    Q_PROPERTY(bool orderDrag READ orderDrag NOTIFY orderChanged)
    Q_PROPERTY(int notchCurve READ notchCurve NOTIFY sceneChanged)
    // O botão de perfis (islandProfiles) e o painel dele: os nomes, o em uso (-1 nenhum) e
    // o nome que Shift e a roda mostram enquanto passam pelos perfis ("✓ nome" depois).
    Q_PROPERTY(QStringList profileNames READ profileNames NOTIFY profilesChanged)
    Q_PROPERTY(int activeProfile READ activeProfile NOTIFY profilesChanged)
    Q_PROPERTY(bool canAddProfile READ canAddProfile NOTIFY profilesChanged)
    // O tempo até o próximo (islandCountdown, mod: PillGroup::Countdown): o nome do que vem e
    // quanto falta ("em 25 min"); vazios sem nada nas próximas 12 horas.
    // O app em foco neste monitor (islandFocusedApp, mod: PillGroup::FocusedApp): o nome, com o
    // título da janela se escolhido (islandFocusedTitle), e o ícone (nome do tema ou caminho;
    // vazio na área de trabalho).
    Q_PROPERTY(QString focusedText READ focusedText NOTIFY focusedChanged)
    Q_PROPERTY(QString focusedIcon READ focusedIcon NOTIFY focusedChanged)
    Q_PROPERTY(bool focusedTitled READ focusedTitled NOTIFY focusedChanged)
    Q_PROPERTY(QString countdownTitle READ countdownTitle NOTIFY countdownChanged)
    Q_PROPERTY(QString countdownText READ countdownText NOTIFY countdownChanged)
public:
    explicit IslandModel(QObject *parent = nullptr);

    // Cores, medidas e fontes: a aba Aparência.
    LookModel *look() { return &m_look; }

    // Painéis. Cada item que abre um painel tem o seu em panelOf.
    QString openPanel() const { return m_openPanel; }
    double panelAnchor() const { return m_panelAnchor; }
    // A âncora de um painel aberto por atalho: o meio da pílula.
    static constexpr double kMiddleAnchor = -1;
    // Aberto pelo mouse parado no item e ainda sem clique nele: não toma os cliques de
    // fora e fecha quando o mouse sai (mod: Island::HoverOpen e HoverCloseTick).
    bool panelQuiet() const { return m_panelQuiet; }
    void setHoverOpens(bool on); // islandHoverOpen
    Q_INVOKABLE void clickItem(const QString &item, double anchor);
    Q_INVOKABLE void hoverItem(const QString &item, double anchor);
    // Arquivos arrastados sobre o item `item` da pílula ("" saíram): parados no das pastas, o
    // painel delas abre, sem tomar os cliques, para soltá-los numa pasta (mod: Island::DragOverAt
    // e DragGone, 117508-117599). Nada cai no próprio item.
    Q_INVOKABLE void filesOverItem(const QString &item, double anchor);
    QString filesOnItem() const { return m_filesOnItem; }
    Q_INVOKABLE void pressPanel();
    Q_INVOKABLE void closePanel();
    // A parte de onde o painel sai: a ilha inteira, ou o entalhe do item do painel.
    IslandPart *panelPart() const;
    // O conteúdo do painel do calendário.
    CalendarModel *calendar() { return &m_calendar; }
    bool reminderShown() const;
    Q_INVOKABLE void dismissReminder() { m_calendar.dismissReminder(); }
    // O clique no lembrete: o calendário no dia do evento, saindo do relógio.
    Q_INVOKABLE void openReminder();
    // De onde sai o painel aberto para `item` sem clique nele (Central, atalho, lembrete): o meio
    // do item na pílula; fora dela, o meio da pílula, e na Barra deitada o do relógio (falso se
    // ele também não está: o painel não abre). Mod: PanelPlace, 117885-117979.
    bool placeOf(const QString &item, double *anchor) const;
    // O item de volume e o conteúdo do painel de som.
    SoundModel *sound() { return &m_sound; }
    // O ícone da Central de controle e o conteúdo dela.
    ControlCenterModel *controlCenter() { return &m_controlCenter; }
    // A seta de volta de uma página aberta sozinha (a de som): a Central inteira, no mesmo lugar.
    Q_INVOKABLE void showWholeControlCenter();
    // Um botão da Central que é item da pílula: o painel do item, no lugar da Central, mesmo
    // com o item fora da pílula (mod: OpenFromControlCenter, 73781).
    void openFromControlCenter(const QString &item);
    // O item "o que está tocando" e o conteúdo do seu painel.
    MediaModel *media() { return &m_media; }
    // O clima na pílula e o seu painel (islandWeather).
    WeatherModel *weather() { return &m_weather; }
    // As letras das músicas na pílula e o seu painel (islandLyrics).
    LyricsModel *lyrics() { return &m_lyrics; }
    // As anotações e o seu painel (islandNotes).
    NotesModel *notes() { return &m_notes; }
    void setNotesWanted(bool on);
    // As pastas e lugares e o seu painel (islandFolders).
    FoldersModel *folders() { return &m_folders; }
    void setFoldersWanted(bool on);
    // As tarefas e o seu painel (islandTasks).
    TasksModel *tasks() { return &m_tasks; }
    void setTasksWanted(bool on);
    // Os atalhos para lembrar e o seu painel (islandShortcuts).
    ShortcutsModel *shortcuts() { return &m_shortcuts; }
    void setShortcutsWanted(bool on);
    // A prateleira e o seu painel (islandShelf): o item só com arquivos nela (mod 101449).
    ShelfModel *shelf() { return &m_shelf; }
    void setShelfWanted(bool on);
    bool shelfWanted() const { return m_shelfWanted; }
    // Os papéis de parede e o seu painel (islandWallpaper; mod 105792 e 118606).
    WallpapersModel *wallpapers() { return &m_wallpapers; }
    void setWallpaperWanted(bool on);
    // A roda no item: a próxima (1) ou a anterior (-1); sem imagens, o painel sai de `anchor`
    // (mod: StepWallpaper, 119970).
    Q_INVOKABLE void wheelWallpaper(int step, double anchor);
    // Os pendrives e o seu painel (islandUsbDrives; mod 105797 e 118517): o ícone só com algum
    // conectado, ou com a lista aberta.
    DrivesModel *drives() { return &m_drives; }
    void setDrivesWanted(bool on);
    // As atualizações (islandUpdates; mod 105741 e 118511): o ícone e o painel sempre que a opção
    // está ligada, mesmo sem nenhuma à espera (mod 42245).
    UpdatesModel *updates() { return &m_updates; }
    void setUpdatesWanted(bool on);
    // O lançador de apps e o seu painel (islandLauncher; mod 105892 e 118579): o ícone sempre que
    // a opção está ligada.
    LauncherModel *launcher() { return &m_launcher; }
    void setLauncherWanted(bool on);
    // Os comandos do usuário e o painel deles (islandCommands; mod 105868 e 118585): o ícone sempre
    // que a opção está ligada, e um botão para cada comando escolhido.
    CommandsModel *commands() { return &m_commands; }
    void setCommandsWanted(bool on);
    bool commandsWanted() const { return m_commandsWanted; }
    // O uso de IA (islandAiUsage, islandAiClaude e islandAiCodex; mod 105834 e 118576): o item e o
    // painel sempre que a opção está ligada, mesmo sem nenhum limite lido (então só o robô).
    AiUsageModel *aiUsage() { return &m_aiUsage; }
    void setAiUsageOptions(bool on, bool claude, bool codex);
    // Os indicadores de privacidade (islandPrivacy; mod 105761 e 101394): um ícone por coisa em uso,
    // sem painel; o clique abre a página dela nas Configurações do Sistema (118403).
    PrivacyModel *privacy() { return &m_privacy; }
    void setPrivacyWanted(bool on);
    // O uso do processador, da memória e da memória de vídeo e a velocidade da rede (usageCpu, usageRam,
    // usageVram e islandNetSpeed; mod 105697, 105802 e 118534-118657): dois itens, um painel com uma aba
    // para cada um.
    UsageModel *usage() { return &m_usage; }
    void setUsageOptions(bool cpu, bool ram, bool vram, bool net);
    static int usageKindOf(const QString &item);
    // A lixeira e o seu painel (islandRecycleBin; mod 105931 e 118567): o item da pílula com a
    // contagem, só a partir do tamanho escolhido nela (RecycleBinShown, 60511).
    RecycleBinModel *recycleBin() { return &m_recycleBin; }
    void setRecycleBinWanted(bool on);
    // O botão de energia e o seu menu (islandPower; mod 105694, 118091 e 118490): o item da pílula,
    // que roda a única ação ligada sem abrir o menu (clickItem) ou abre o menu (PowerModel).
    PowerModel *power() { return &m_power; }
    // As áreas de trabalho virtuais e o painel delas (islandDesktops; mod 105776 e 118600): os
    // pontos só com o KWin respondendo e alguma área.
    DesktopsModel *desktops() { return &m_desktops; }
    // O mosaico do KWin no lugar do komorebi (islandKomorebiLayout; mod: PillGroup::KomorebiLayout,
    // 105986): o layout do monitor e as áreas dele na pílula, só com o relato do KWin e a opção.
    TilingModel *tiling() { return &m_tiling; }
    void setDesktopsWanted(bool on);
    // O idioma do teclado e o painel dele (islandInputMethod; mod 105752 e 118392): o texto só com
    // mais de um layout. A troca de layout com a ilha minimizada é dita na bolha da linha, do
    // entalhe que fala (mod: OnInputMethod, 110618-110633).
    KeyboardModel *keyboard() { return &m_keyboard; }
    void setKeyboardWanted(bool on);
    void showKeyboardBubble(const QString &text);
    // O que foi copiado, na bolha de texto (mod: OnClipboardChanged, 111682): `copied` é o texto do
    // item de cima do Klipper; `on` é islandClipboard e `content`, notificationContent.
    // `now` é o relógio em segundos (os testes passam o deles).
    void showCopied(const QString &copied, bool on, bool content, double now);
    // O texto do balão para o que o Klipper tem de cima, ou vazio se não há o que mostrar.
    static QString copiedBubbleText(const QString &copied, bool content);
    // Os relógios de outras cidades (islandWorldClocks e islandWorldClocksInClock; mod 105813 e
    // 110746): os da pílula, ou só na dica do relógio, e o editor deles no painel do calendário.
    WorldClocksModel *worldClocks() { return &m_worldClocks; }
    void setWorldClocksOptions(bool on, bool inClock);
    // O timer, o cronômetro, o Pomodoro e os alarmes (islandTimer): um só para todas as ilhas;
    // as outras telas usam o da principal (shareTimer).
    TimerModel *timer() { return m_timer; }
    void shareTimer(TimerModel *timer);
    // O visualizador de áudio (islandVisualizer): as barras que seguem o som.
    VisualizerModel *visualizer() { return &m_visualizer; }
    // A pílula como barra de progresso (islandDownloadFill, islandChargeFill).
    FillModel *fill() { return &m_fill; }
    // Os ícones da bandeja na pílula.
    TrayModel *tray() { return &m_tray; }
    // Os aplicativos com notificações, o sino, o aviso e a lista do sino.
    NotificationsModel *notifications() { return &m_notifications; }
    // Os avisos de estado e o do Caps Lock, que vão para a fila dos avisos.
    StatusNotices *statusNotices() { return &m_statusNotices; }

    QString clockText() const { return m_clockText; }
    void setNow(const QTime &now);
    void setClockSeconds(bool seconds);
    // Com a data, o relógio mostra as partes dela que as opções pedem. `monotonic` conta o timer
    // (TimerModel::monotonicSeconds); sem ele (os testes), a própria hora.
    void setNow(const QDateTime &now) { setNow(now, now.toMSecsSinceEpoch() / 1000.0); }
    void setNow(const QDateTime &now, double monotonic);
    void setClockOptions(const ClockOptions &options);
    // O idioma das datas (opção de idioma da ilha).
    void setLocale(const QLocale &locale);

    // Esconde as engrenagens e pede a janela de Configurações.
    Q_INVOKABLE void openSettings();
    // Um link das Configurações (o Sobre): quem abre é o aplicativo.
    Q_INVOKABLE void openLink(const QString &url) { emit linkRequested(QUrl(url)); }

    // Opções da linha, com o valor padrão do mod.
    void setAutoHide(bool on);            // islandAutoHide: esconder como linha
    void setHideDelay(int tenths) { m_hideDelay = tenths; } // islandAutoHideDelay
    void setLineOpensOnClick(bool on) { m_lineOpensOnClick = on; } // islandLineClick
    void setArrowKeepsOpen(bool on);      // islandArrowPins
    // islandHideWhen: 0 com o mouse longe, 1 só com uma janela maximizada no monitor da
    // ilha, 2 só com uma janela sobre ela. 1 e 2 valem no estilo Ilha e com o estado das
    // janelas disponível; fora disso, vale 0.
    void setHideWhen(int when) { m_hideWhen = qBound(0, when, 2); }
    void setLineFade(int choice);         // islandLineFade: nunca, 30 s, 2 min, 10 min
    void setLineOpacity(int percent);     // islandLineOpacity
    void setActivationWidth(int pixels);  // islandActivationWidth
    void setOverFullscreen(bool on);      // islandOverFullscreen
    void setZoneAsPill(bool on);          // islandZoneAsPill
    void setMinimizeButton(bool on);      // islandMinimizeButton: a seta no fim da pílula
    void setHideClock(bool on);           // islandHideClock
    void setHideClockEdge(bool on);       // islandHideClockEdge
    // islandClickThroughKey: desligada, os cliques voltam (mod: linha 101666).
    void setClickThroughKey(bool on);
    // Deixar os cliques passarem pela ilha (mod: SetClickThrough, linha 104567).
    void setClickThrough(bool on);
    // Aba Monitores: esta ilha mostra os avisos das notificações (mod: ShowsNotifications). Os
    // avisos da própria ilha (os de estado, os lembretes) saem só da principal (`main`).
    void setShowsNotifications(bool on, bool main = true) { m_notifications.setBannerScope(on, main); }
    // animationsIsland. `rate`: 0 o da tela, 1 90, 2 60, 3 30 quadros por segundo.
    void setAnimations(bool on, int level, int speed, int rate);
    int animationLevel() const { return m_animationLevel; }
    int animationSpeed() const { return m_animationSpeed; }
    int frameLimit() const { return m_frameLimit; }

    // A Barra escondida com só o relógio fica, salvo com uma janela embaixo (mod: linha 112959).
    bool away() const { return (m_fullscreen && !m_overFullscreen) || (bar() && m_barHidden && !hiddenClock()); }
    int activationWidth() const { return m_activationWidth; }
    bool zoneAsPill() const { return m_zoneAsPill; }
    bool hiddenClock() const;
    bool hiddenTime() const; // só a hora (islandHideClock), sem o timer
    bool hideClockEdge() const { return m_hideClockEdge; }
    QString hiddenClockText() const { return m_hiddenClockText; }
    bool timerLine() const;
    QString hiddenPillText() const;
    QString uprightDate() const { return m_uprightDate; }
    bool clickThrough() const { return m_clickThrough; }
    bool windowStateAvailable() const { return m_windowStateAvailable; }

    // O estilo (islandBar, com os valores do mod) e as opções da Barra.
    enum Style { IslandStyle = 0, BarStyle = 1, FixedStyle = 2, PanelStyle = 3 };
    enum BarSide { BarTop = 0, BarLeft = 1, BarRight = 2 };
    enum BarAlign { AlignStart = 1, AlignCenter = 2, AlignEnd = 3 };
    void setStyle(int style);                 // islandBar
    void setBarSide(int side);                // islandBarSide
    void setBarAlign(int align);              // islandBarAlign: 0 automático
    void setBarCorners(bool on);              // islandBarCorners
    void setBarFixedSides(bool on);           // islandBarFixedSides
    void setBarInnerCorners(int choice);      // islandBarInnerCorners
    void setBarClear(bool on);                // islandBarClear
    void setBarClearDesktop(bool on);         // islandBarClearDesktop
    // Estado do sistema, no monitor da ilha: o script do KWin respondeu; há uma janela
    // maximizada; há uma janela sobre o lugar da pílula aberta; há uma em tela cheia.
    void setWindowStateAvailable(bool available);
    void setWindowMaximized(bool maximized);
    void setWindowOverIsland(bool over);
    // Há uma sobre o lugar da pílula pequena de só o relógio (mod: HiddenClockCovered, 103515).
    void setWindowOverHiddenClock(bool over);
    void setFullscreen(bool fullscreen);

    bool bar() const { return m_style == BarStyle; }
    // O Painel é a Barra (m_style BarStyle) com a faixa do menu à esquerda.
    bool panelMode() const { return bar() && m_panel; }
    bool fixedStrip() const;
    int barSide() const { return bar() && !m_panel ? m_barSide : int(BarTop); }
    // "Automático" é o fim; com o relógio no meio, barClockPlace diz onde ele fica.
    int barAlign() const { return m_panel || m_barAlign == 0 ? int(AlignEnd) : m_barAlign; }
    // Na Barra com o relógio no meio (islandClockCenter): os itens juntos, onde o alinhamento
    // os põe; o relógio no meio da tela com os itens em volta (o automático); os itens antes
    // dele no canto do começo e os depois no do fim (islandBarCorners); e nos cantos, cada um
    // do seu lado do relógio como na ordem, entre itens que vêm e vão (islandBarFixedSides).
    enum BarClockPlace { ClockWithItems = 0, ClockInTheMiddle = 1, ClockItemsAtCorners = 2, ClockKeepsSides = 3 };
    int barClockPlace() const;
    int barInnerRadius() const;
    bool barTransparent() const
    {
        return bar() && m_barClear && !(m_barClearDesktop && m_windowMaximized);
    }

    // Os entalhes (mod: NotchCountWanted, NotchPlaces, NotchOfGroup). A escolha é 0 nenhum,
    // 1 no meio, 2 nos cantos, 3 três; os estilos Fixo e Ilha guardam cada um a sua.
    void setFixedNotches(int choice);         // islandNotches
    void setPillNotches(int choice);          // islandPillNotches
    void setNotchCurve(int percent);          // islandNotchCurve, 0 a 200
    void setNotchEach(bool on);               // islandNotchEach: cada um esconde sozinho
    void setNotchHideEmpty(bool on);          // islandNotchHideEmpty
    void setNotchOpen(int choice);            // islandNotchOpen: 0 todas, 1 a 3 o entalhe
    // Um algarismo por grupo de itens, na ordem do mod: 0 esquerda, 1 meio, 2 direita.
    void setNotchSides(const QString &sides); // islandNotchSides
    // Os grupos do mod (PillGroup) que a Ilha já conhece. O entalhe do sino é a base: tem
    // a seta dos que escondem juntos.
    enum Group { Apps = 0, Tray = 1, Network = 2, Volume = 3, Battery = 4, Clock = 5, Bell = 6, Media = 7, Power = 8,
                 Theme = 10, Microphone = 11, Notes = 12, Tasks = 13, Shortcuts = 14, Weather = 15, Updates = 16, Folders = 24, Wallpaper = 25, Drives = 21,
                 AiUsage = 55, Launcher = 61, Commands = 56, RecycleBin = 48, Desktops = 22, TilingLayout = 42, WorldClocks = 46, ProfilesGroup = 17, Brightness = 18, InputMethod = 19, PrivacyGroup = 20, UsageGroup = 9, NetSpeedGroup = 45, FocusedApp = 43, Countdown = 47,
                 TimerGroup = 50, Visualizer = 51, Lyrics = 54, Shelf = 57 };

    // A ordem dos itens (islandOrder, texto do mod), o relógio mantido no meio
    // (islandClockCenter) e Ctrl + arrastar na ilha (islandOrderDrag).
    void setOrder(const QString &text);
    void setClockCenter(bool on);
    void setOrderDrag(bool on);
    bool clockCenter() const { return m_clockCenter; }
    bool orderDrag() const { return m_orderDrag; }
    int notchCurve() const { return m_notchCurve; }
    // A prévia: um trecho por entalhe em uso, da esquerda para a direita (um só, lugar -1,
    // sem entalhes), cada um {place, items} com os itens ligados nas opções e as linhas.
    // Sem entalhes, o relógio mantido no meio fica fora: ele vai para lá (mod: LayoutOrderChips).
    QVariantList orderStrip() const;
    bool canAddLine() const;
    // Mudanças da prévia e de Ctrl + arrastar: o item vai para o entalhe `place` logo depois
    // de `after` ("" no começo do entalhe); "+ Linha" põe uma linha depois do primeiro item;
    // o clique numa linha a tira. Valem na hora e saem em arrangementChosen, para gravar.
    Q_INVOKABLE void moveItem(const QString &item, int place, const QString &after);
    Q_INVOKABLE void addLine();
    Q_INVOKABLE void removeLine(const QString &item);

    int notchCount() const;
    // Os entalhes em uso, da esquerda para a direita, e o de um lugar (0 a 2).
    QList<IslandPart *> notches() const;
    IslandPart *notch(int place) const { return m_notches[place]; }
    // O entalhe de um grupo do mod, ou de uma linha da ordem (mod: NotchOfGroup, PillEntryNotch).
    int notchOf(int group) const;
    int entryNotch(int index) const;
    // Mod: NotchRadius e NotchShoulder. O canto de baixo e a curva ao lado, junto à borda.
    int notchRadius() const;
    int notchShoulder() const;
    // O quanto cada entalhe quer de corpo, com todos os itens (mod: m_notchWanted, 106463): cada
    // superfície conta o seu; vale por inteiro, também com o entalhe rolando.
    QVariantList notchWanted() const { return {m_notchWanted[0], m_notchWanted[1], m_notchWanted[2]}; }
    Q_INVOKABLE void setNotchWanted(int place, double width);
    // O corpo mais longo do entalhe `place` numa tela de `screenWidth`, a `gap` dos vizinhos (mod:
    // Island::NotchBodyMax, 106799): o que os itens pedem, até quase tocar o vizinho; quando todos
    // querem mais, cada um fica com a sua parte da tela, e o do meio, com o meio.
    Q_INVOKABLE double notchBodyMax(int place, double screenWidth, double gap) const;

    // Posição, como no mod (CurrentPlace, LoadPlaces, FinishDrag). O lugar vem em milésimos.
    void setPlace(int x, int y);              // placeX, placeY
    void setEdgeGap(int pixels);              // islandGap, 0 a 48
    void setFreeDrag(bool on);                // islandFreeDrag
    void setVerticalSides(bool on);           // islandVerticalSides
    double placeX() const { return place().x(); }
    double placeY() const { return place().y(); }
    // A distância das bordas (0 com entalhes e na Barra, que encostam na borda).
    int edgeGap() const;
    // Em pé: numa lateral, fora dos cantos (mod: linha 105104). Só a ilha inteira.
    bool upright() const;
    // A largura da pílula em pé (mod: kVerticalPillWidth), com a altura da pílula escolhida.
    int uprightWidth() const;
    // Na metade de baixo: a pílula fica no fundo da superfície e os painéis abrem para cima.
    bool atBottom() const;
    // A borda da pílula de onde o painel sai (SurfaceScene::Edge): Bottom abre para baixo,
    // Top para cima, Right e Left para o lado, em pé (mod: AnchorPanel, 117909).
    int panelSide() const;
    // Pode virar linha: junto à borda de cima ou de baixo, ou em pé (mod: MinimizableAt).
    bool minimizable() const;
    bool canDrag() const { return m_freeDrag && wholeIslandPlaced(); }
    // Arrastando, a superfície da ilha cobre a tela: o mouse chega em coordenadas dela.
    bool dragging() const { return m_dragging; }
    // As âncoras da superfície da ilha inteira: na borda do 0 ou do 1, sem âncora no meio (o
    // compositor a centra), com margens no resto (o aplicativo as mede); arrastando, todas.
    int islandAnchors() const;
    // Onde fica o canto de cima, à esquerda, da pílula aberta, em uma área do tamanho dado.
    Q_INVOKABLE QPointF pillOrigin(const QSizeF &area, const QSizeF &pill) const;
    // Arrastando: a pílula vai para esse canto; ao soltar, encaixa no ponto da grade mais
    // perto (até 64 px, mod: FinishDrag) e o lugar escolhido sai por placeChosen.
    Q_INVOKABLE void dragPill(const QSizeF &area, const QSizeF &pill, const QPointF &origin);
    Q_INVOKABLE void dropPill(const QSizeF &area, const QSizeF &pill, const QPointF &origin);
    // Posição e ícones por app (appPlaces, appPlacesFixed e appPlacesBar, no formato do mod): o app
    // em primeiro plano pode ter ícones, relógio, mídia e ordem próprios na lista do estilo, e no estilo
    // Ilha sem entalhes também o lugar, a distância das bordas e o tamanho (mod: AppPlacesStyleOf, 42805).
    void setAppPlaces(const QList<AppPlace> &island, const QList<AppPlace> &fixed, const QList<AppPlace> &bar);
    void setForegroundApp(const QString &appId);
    // O app em primeiro plano na lista do estilo, ou nulo.
    const AppPlace *appPlace() const;
    // O mesmo app só quando o estilo guarda o lugar dele (mod: SpotPlace, 74933).
    const AppPlace *appSpot() const;
    // A ordem dos itens agora: a do app em primeiro plano, ou a de todos.
    const QList<int> &currentOrder() const;

    // As superfícies do estilo em uso.
    QList<SurfaceScene> surfaces() const;
    // Gurim OS: o que a ilha ocupa em cada borda da tela no estilo em uso, para os atalhos da área de
    // trabalho ficarem fora (DesktopMargins). Vale com ou sem reserva para as janelas: a barra e o
    // painel, a pílula fechada da Ilha e do Fixo (com a distância da borda), os entalhes.
    QMargins desktopReserve() const;

    // O tempo que passou desde a última chamada, para a espera de esconder.
    void advanceTime(double seconds);

    // Os perfis, dados por quem os guarda (profiles_binding.h).
    void setProfilesWanted(bool on); // islandProfiles
    // O botão de claro e escuro (islandThemeButton, mod: PillGroup::Theme).
    void setThemeButtonWanted(bool on);
    void setFocusedOptions(bool app, bool title);
    // O app em foco neste monitor, dado pela ligação com as janelas: nome vazio, nenhum;
    // `desktop`, a área de trabalho.
    void setFocusedApp(const QString &name, const QString &icon, const QString &title, bool desktop);
    QString focusedText() const;
    QString focusedIcon() const { return m_focusIcon; }
    bool focusedTitled() const { return !focusedTitle().isEmpty(); }
    // O tempo até o próximo e o que ele conta: islandCountdown e islandCountdownEvents.
    void setCountdownOptions(bool on, bool events);
    // O que ele conta além dos eventos: islandCountdownAlarms, islandCountdownTimer e
    // islandCountdownPomodoro.
    void setCountdownKinds(bool alarms, bool timer, bool pomodoro);
    // O item do timer (islandTimer) e a linha com o timer (islandTimerLine).
    void setTimerOptions(bool item, bool line);
    QString countdownTitle() const { return m_countdownTitle; }
    QString countdownText() const { return m_countdownText; }
    void setProfiles(const QStringList &names, int active, bool canAdd);
    QStringList profileNames() const { return m_profileNames; }
    int activeProfile() const { return m_activeProfile; }
    bool canAddProfile() const { return m_canAddProfile; }
    // Shift e a roda no botão: o próximo (1) ou o anterior (-1), mostrado na bolha de texto
    // (profileBubble); vale depois de uma pausa (mod: ApplyShiftChoice ao soltar o Shift).
    Q_INVOKABLE void stepProfile(int direction);
    // O painel dos perfis: um clique aplica e fecha; "+" salva o atual.
    Q_INVOKABLE void chooseProfile(int index);
    Q_INVOKABLE void addProfile() { emit profileAddRequested(); }

public slots:
    // O atalho de teclado: minimiza e restaura; a Barra esconde por inteiro.
    void toggleMinimized();
    // O atalho com várias ilhas (mod: WM_APP_SHORTCUT 2, 118683): se alguma está aberta, todas vão
    // para a linha; senão todas voltam. Aberta: a Barra à vista, ou a ilha que pode virar linha e
    // não virou. `setMinimizedAll` leva esta ilha a um lado ou ao outro, sem virar o que já está.
    bool openToMinimize() const;
    void setMinimizedAll(bool minimize);
    // Meta+N (`control` falso) e Meta+A (mod: Island::OpenFromShortcut, 104736): a ilha
    // minimizada volta; Meta+N abre ou fecha as notificações; Meta+A abre ou fecha a Central,
    // e uma página dela aberta sozinha vira a Central inteira. Afastada, nada.
    void openFromShortcut(bool control);
    // O atalho de deixar os cliques passarem: liga e desliga.
    void toggleClickThrough() { setClickThrough(!m_clickThrough); }

signals:
    void notchWantedChanged();
    void heldModifiersChanged();
    void filesOnItemChanged();
    void clockTextChanged();
    void settingsRequested();
    void linkRequested(const QUrl &url);
    void awayChanged();
    void activationWidthChanged();
    void hiddenClockChanged();
    void hiddenPillTextChanged();
    void timerShared();
    void clickThroughChanged();
    void animationsChanged();
    void windowStateAvailableChanged();
    void panelChanged();
    void reminderShownChanged();
    // Mudou o estilo, uma opção da Barra ou a faixa reservada.
    void sceneChanged();
    // Mudou o que a prévia mostra.
    void orderChanged();
    // A ordem e os entalhes escolhidos na prévia ou na ilha, para gravar (islandOrder e
    // islandNotchSides).
    void arrangementChosen(const QString &order, const QString &sides);
    void placeChanged();
    // A pílula foi solta em um lugar (milésimos): o da ilha ou, com `appId`, o do app.
    void placeChosen(const QString &appId, int x, int y);
    // O lugar próprio do app em foco mudou (outro app, ou a lista): as opções que ele liga e desliga valem de novo.
    void appPlaceSwitched();
    void profilesChanged();
    // O texto da bolha de texto sob o botão de perfis (mod: ShowTextBubble, 111797 e 111827): o
    // nome a cada passo e "✓ nome" na escolha. Quem a mostra e por quanto tempo é a bolha.
    void profileBubble(const QString &text);
    void profileChosen(int index);
    void profileAddRequested();
    void countdownChanged();
    void focusedChanged();
    void focusedAppActivationRequested(); // o clique no item do app em foco

private:
    template <typename T> void setSceneValue(T &member, T value);

    QPointF place() const;
    // A ilha inteira à mostra, no lugar escolhido: nem Barra nem entalhes.
    bool wholeIslandPlaced() const { return !bar() && notchCount() == 0; }
    QPointF placeFrom(const QSizeF &area, const QSizeF &pill, const QPointF &origin) const;
    // Avisa do lugar que mudou; longe das bordas, a linha volta a ser pílula.
    void placeMoved(bool scene = true);
    void appPlaceChanged();
    QList<AppPlace> m_appPlaces[3]; // por estilo (AppPlacesStyle)
    mutable QString m_appOrderText;
    mutable QList<int> m_appOrder;
    QString m_foregroundApp;
    QString m_foregroundWanted; // o que o sistema diz; vazio espera o painel fechar
    QPointF m_place{0.5, 0};
    int m_edgeGap = 6;
    bool m_freeDrag = false;
    bool m_verticalSides = true;
    bool m_dragging = false;
    QPointF m_dragPlace;

    int m_style = IslandStyle;
    bool m_panel = false; // Gurim OS: estilo Painel (guardado como Barra)
    int m_barSide = BarTop;
    int m_barAlign = 0;
    bool m_barCorners = false;
    bool m_barFixedSides = false;
    int m_barInnerCorners = 0;
    bool m_barClear = false;
    bool m_barClearDesktop = false;
    bool m_windowMaximized = false;

    friend class IslandPart;
    // Uma parte virou linha ou pílula, ou mostrou a engrenagem.
    void partChanged(IslandPart *part);
    void notchesChanged();

    IslandPart *m_notches[3];
    double m_notchWanted[3] = {0, 0, 0};
    int m_fixedNotches = 0;
    int m_pillNotches = 0;
    int m_notchCurve = 75;
    bool m_notchEach = false;
    bool m_notchHideEmpty = false;
    int m_notchOpen = 0;
    QString m_notchSides;
    int m_stripHeight = 0;
    QList<int> m_order = PillOrder::decode(QString());
    QString m_orderText;
    bool m_clockCenter = false;
    bool m_orderDrag = true;
    // O item (grupo ou linha) pelo nome usado no desenho: "volume", "line:0"...; -1 se nenhum.
    static int entryOf(const QString &item);
    static QString itemName(int entry);
    // O grupo à mostra nesta ilha agora, e o ligado nas opções (a prévia).
    bool groupShown(int group) const;
    bool groupWanted(int group) const;
    // A ordem ou os entalhes mudaram por um gesto: a cena muda e a escolha sai para gravar.
    void arranged();

    LookModel m_look;
    QString m_clockText;
    QString m_hiddenClockText;
    QString m_uprightDate;
    QTime m_now;
    QDate m_today;
    ClockOptions m_clock;
    QLocale m_locale;
    void updateClock();

    bool m_autoHide = false;
    int m_hideDelay = 8;
    bool m_lineOpensOnClick = false;
    bool m_arrowKeepsOpen = false;

    // Muda algo que afasta a ilha ou apaga a linha, e avisa do que mudou.
    template <typename Change> void changeShown(Change change);
    // Não com os entalhes: cada um fica no seu lugar (catálogo: "Não com os entalhes").
    bool smartHide() const
    {
        return m_hideWhen > 0 && m_style == IslandStyle && m_windowStateAvailable && notchCount() == 0;
    }
    // Uma janela atrapalha a ilha, pela regra escolhida em islandHideWhen.
    bool windowInTheWay() const { return m_hideWhen == 1 ? m_windowMaximized : m_windowOver; }
    // As partes à mostra: os entalhes, ou a ilha inteira.
    QList<IslandPart *> parts() const;

    int m_hideWhen = 0;
    int m_lineFade = 0;
    int m_lineOpacity = 100;
    int m_activationWidth = 120;
    bool m_zoneAsPill = false;
    bool m_minimizeButton = true;
    bool m_hideClock = false;
    bool m_hideClockEdge = false;
    bool m_hiddenClockShown = false; // o último avisado
    bool m_clickThroughKey = false;
    bool m_clickThrough = false;
    // Avisa quando a pílula pequena com a hora entra ou sai (mod: CheckAutoHide, linha 103163).
    void updateHiddenClock();
    void updateUsageForApp();
    int m_animationLevel = 0;
    int m_animationSpeed = 125;
    int m_frameLimit = 0;
    bool m_overFullscreen = false;
    bool m_windowStateAvailable = false;
    bool m_windowOver = false;
    bool m_windowOverHiddenClock = false;
    bool m_fullscreen = false;
    bool m_barHidden = false;

    QString panelOf(const QString &item) const;
    // `item`: o item que abriu o painel, quando não é o dono dele (o tempo até o próximo abre
    // o calendário).
    void openPanel(const QString &panel, double anchor, bool quiet, const QString &item = {});
    void advancePanelHover(double seconds);
    CalendarModel m_calendar;
    SoundModel m_sound;
    ControlCenterModel m_controlCenter;
    MediaModel m_media;
    WeatherModel m_weather;
    LyricsModel m_lyrics{&m_media};
    NotesModel m_notes;
    FoldersModel m_folders;
    TasksModel m_tasks;
    ShortcutsModel m_shortcuts;
    ShelfModel m_shelf;
    WallpapersModel m_wallpapers;
    DrivesModel m_drives;
    LauncherModel m_launcher;
    CommandsModel m_commands;
    AiUsageModel m_aiUsage;
    UpdatesModel m_updates;
    PrivacyModel m_privacy;
    UsageModel m_usage;
    RecycleBinModel m_recycleBin;
    PowerModel m_power;
    DesktopsModel m_desktops;
    TilingModel m_tiling;
    KeyboardModel m_keyboard;
    WorldClocksModel m_worldClocks;
    bool m_worldClocksShown = false;
    void updateWorldClocksShown();
    TrayModel m_tray;
    NotificationsModel m_notifications;
    StatusNotices m_statusNotices{&m_notifications};
    bool m_reminderShown = false;
    QString m_openPanel;
    double m_panelAnchor = 0;
    bool m_panelQuiet = false;
    // O grupo do item que abriu o painel: ele sai do entalhe desse item, também ao fechar.
    Group m_panelGroup = Clock;
    bool m_profilesWanted = false;
    bool m_themeWanted = false;
    bool m_notesWanted = false;
    bool m_foldersWanted = false;
    bool m_tasksWanted = false;
    bool m_shortcutsWanted = false;
    bool m_shelfWanted = false;
    bool m_shelfFilled = false;
    bool m_wallpaperWanted = false;
    bool m_recycleBinWanted = false;
    double m_wallpaperAnchor = 0;
    bool m_drivesWanted = false;
    bool m_updatesWanted = false;
    bool m_launcherWanted = false;
    bool m_commandsWanted = false;
    bool m_aiUsageWanted = false;
    bool m_drivesShown = false;
    bool m_privacyWanted = false;
    bool m_privacyShown = false;
    bool m_desktopsWanted = false;
    bool m_desktopsShown = false;
    bool m_tilingShown = false;
    bool m_keyboardWanted = false;
    bool m_keyboardShown = false;
    // O texto aparece ou some (mod 101393): os entalhes se refazem.
    void updateKeyboardShown();
    // Os pontos aparecem ou somem (mod 105778: só com alguma área): os entalhes se refazem.
    void updateDesktopsShown();
    // O layout aparece ou some (mod 101408): os entalhes se refazem.
    void updateTilingShown();
    // O ícone dos pendrives aparece ou some (mod 101397): os entalhes se refazem.
    void updateDrivesShown();
    // Os ícones aparecem com o primeiro em uso e somem com o último (mod 101394).
    void updatePrivacyShown();
    bool m_focusWanted = false;
    bool m_focusTitleWanted = false;
    QString m_focusName;
    QString m_focusIcon;
    QString m_focusTitle; // como a janela o dá
    QString focusedTitle() const;
    bool m_countdownWanted = false;
    bool m_countdownEvents = true;
    QString m_countdownTitle;
    QString m_countdownText;
    QDate m_countdownDay; // o dia do evento, que o clique abre no calendário
    // O que ele conta (mod: kCountdownEvent a kCountdownPomodoro, 73516): o clique abre o
    // calendário no dia do evento, ou o painel do timer na aba do que conta.
    enum CountdownKind { CountdownEvent, CountdownAlarm, CountdownTimer, CountdownPomodoro };
    int m_countdownKind = CountdownEvent;
    bool m_countdownAlarms = true;
    bool m_countdownTimer = true;
    bool m_countdownPomodoro = true;
    VisualizerModel m_visualizer;
    FillModel m_fill;
    bool m_visualizerShown = false;
    // As barras à vista nesta ilha: o item numa pílula aberta, ou a linha com a música.
    void updateVisualizerSeen();
    TimerModel m_ownTimer;
    TimerModel *m_timer = &m_ownTimer;
    void connectTimer();
    bool m_timerWanted = false;
    bool m_timerLine = true;
    QString m_hiddenPillText;
    void updateCountdown();
    bool themeButtonShown() const;
    QStringList m_profileNames;
    int m_activeProfile = -1;
    bool m_canAddProfile = true;
    int m_stepIndex = -1;
    double m_stepSeconds = 0; // desde o último passo da roda, ou desde o "✓"
    bool m_stepShiftHeld = false; // o Shift esteve seguro (heldModifiers) durante os passos
    void advanceProfileStep(double seconds);
    void showCapsLock(bool on);
    QString m_copiedShown; // o último balão do copiado, para o mesmo copiado de novo logo em seguida (mod: m_clipboardShown, 74254)
    double m_copiedShownAt = 0;
    bool m_volumeShown = false;
    bool m_microphoneShown = false;
    bool m_weatherWanted = false;
    int m_lyricsItem = 0; // o item das letras: querido (1) e à mostra (2)
    quint64 m_controlCenterShown = 0; // os ícones da Central, da bateria, do brilho e os botões, um bit por grupo
    bool m_mediaShown = false;
    bool m_trayShown = false;
    int m_notificationItems = 0b1100; // o sino e os aplicativos à mostra e desejados, em bits
    bool m_hoverOpens = false;
    bool m_pointerOnPanel = false;
    int m_heldModifiers = 0;
    QString m_hoverItem;
    double m_hoverAnchor = 0;
    QString m_filesOnItem;
    double m_filesAnchor = 0;
    QTimer m_filesOpenTimer, m_filesLeftTimer;
    void closeIfDragLeft();
    double m_hoverSeconds = 0; // parado no item, ou longe da pílula e do painel
};
