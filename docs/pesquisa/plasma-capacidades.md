# Capacidades do Plasma para a Ilha

Levantado em 2026-11-28 no CachyOS, Plasma 6.8.3, Qt 6.12.1, KDE Frameworks 6.32.0. Marcas: **[aqui]** verificado nesta máquina; **[fonte]** lido no código do Plasma nas tags v6.7.0 e v6.8.0; **[memória]** não verificado. Níveis: **A** público e estável (Qt, KF6, freedesktop); **B** biblioteca do Plasma com cabeçalhos, sem promessa de estabilidade; **C** privado ou D-Bus interno do Plasma.

## Sessão
- Plasma 6.8 é só Wayland; o 6.7 ainda oferece sessão X11 [fonte].

## Superfícies: LayerShellQt (nível B, o mais estável deles)
- Cabeçalhos `LayerShellQt/window.h` e `shell.h`, pacote CMake `LayerShellQt`, módulo QML `org.kde.layershell` [aqui]. `window.h` é idêntico entre v6.7.0 e v6.8.0 [fonte].
- Tem: âncoras (Top=1, Bottom=2, Left=4, Right=8), `setExclusiveZone`, `setExclusiveEdge`, margens, camada (Background/Bottom/Top/Overlay), interatividade de teclado (None/Exclusive/OnDemand), `setScreen(QScreen*)`, `setDesiredSize`, `activateOnShow`, `closeOnDismissed`, `scope` [aqui].
- O tipo anexado do QML não expõe `exclusiveEdge` nem `desiredSize`: só em C++ [aqui].
- Região de entrada: não está na LayerShellQt. `QWindow::setMask()` chega ao compositor como `wl_surface.set_input_region` (provado no protótipo).
- O KWin anuncia `zwlr_layer_shell_v1` v5; nenhum protocolo próprio do KWin é necessário para posicionar [aqui].

### Medido no protótipo (`prototipo/`, Plasma 6.8.3)
- Superfície ancorada só no topo, zona 36: a área de maximização passou de y=0 h=1410 para y=36 h=1374, e voltou ao fechar.
- Superfície ancorada em topo+esquerda, zona 36, **sem** `setExclusiveEdge`: zona ignorada. **Com** `setExclusiveEdge(AnchorTop)`: respeitada.
- Três superfícies com zona 36 cada: reservaram 108. As zonas se somam.
- A área foi lida com um script do KWin: `workspace.clientArea(KWin.MaximizeArea, workspace.activeScreen, workspace.currentDesktop)`, carregado por `qdbus6 org.kde.KWin /Scripting loadScript <arquivo> <nome>`, depois `/Scripting/Script<id> run`; a saída de `print()` vai para o journal do usuário.

## Notificações
- `org.freedesktop.Notifications` é do plasmashell. Capacidades incluem `inline-reply`, `actions`, `persistence`, `inhibitions` [aqui].
- **Assumir o nome** (nível A): o plasmashell registra com `DontQueueService` + `AllowReplacement` [fonte]. Só há um dono; os avisos do Plasma param.
- **Observar** (nível C): interface `org.kde.NotificationManager` em `/org/freedesktop/Notifications` tem `RegisterWatcher`, `UnRegisterWatcher`, `InvokeAction(u id, s action_key)` [aqui]. O servidor então chama `Notify` e `CloseNotification` no objeto `/NotificationWatcher` do observador, interface `org.kde.NotificationWatcher` [fonte]. Não há método de resposta.
  - Provado no protótipo: `Notify(u id, s app_name, u replaces_id, s app_icon, s summary, s body, as actions, a{sv} hints, i timeout)` e `CloseNotification(u id)`; `RegisterWatcher` sem argumentos.
- `LibNotificationManager` (nível B): cabeçalhos em `notificationmanager/`, do pacote plasma-workspace. Não usar (decisão 0002).
- "Não incomodar": métodos `Inhibit`/`UnInhibit` e propriedade `Inhibited` em `org.freedesktop.Notifications` (extensão do KDE, nível C) [aqui].

## Bandeja
- Lado do item: `KF6StatusNotifierItem` (nível A).
- Lado hospedeiro: não há biblioteca. `org.kde.StatusNotifierWatcher` é do kded6. O protocolo D-Bus é estável: `RegisterStatusNotifierHost`, `RegisteredStatusNotifierItems`, sinais de item registrado e removido. XML em `/usr/share/dbus-1/interfaces/kf6_org.kde.StatusNotifier{Watcher,Item}.xml` (pacote kstatusnotifieritem) [aqui].
- O hospedeiro do Plasma é o plugin QML privado `org.kde.plasma.private.systemtray` (nível C).
- Menus: `com.canonical.dbusmenu`. Não há pacote dbusmenu para Qt6: o importador de menus é escrito do zero.

## Mídia e som
- MPRIS: D-Bus `org.mpris.MediaPlayer2.*` (nível A). A biblioteca do Plasma (`libkmpris`) não tem cabeçalhos.
- Volume por aplicativo: `KF6PulseAudioQt` 1.9.0 (pacote pulseaudio-qt, lançado fora do Frameworks), com `sinkinput.h`, `streamrestore.h` (nível A). O servidor é PulseAudio sobre PipeWire.
- Níveis para visualizador: PulseAudioQt não tem; só `Sink::monitorIndex()`.

## Janelas
- `KF6WindowSystem` não serve para acompanhar janelas no Wayland.
- `org_kde_plasma_window_management`: a política de acesso do KWin mudou entre 6.7 e 6.8 [fonte]. No 6.7 só recebe o global quem tem um `.desktop` com `X-KDE-Wayland-Interfaces=org_kde_plasma_window_management` cujo `Exec` bate com o executável.
- `LibTaskManager` quebrou entre 6.7 e 6.8 (papéis removidos e inseridos no meio da enumeração) [fonte].
- D-Bus do KWin (nível C): `/VirtualDesktopManager` (`current`, `desktops`, `count`, sinais; XML instalado), `/KWin` (`getWindowInfo`, `queryWindowInfo`, `currentDesktop`, `activeOutputName`), `/Scripting` (`loadScript`, `loadDeclarativeScript`, `start`). Não há sinal de janela ativa no D-Bus: a saída usual é um script do KWin que chama de volta por D-Bus [memória].

## Dados da Central de controle
- Wi-Fi: `KF6NetworkManagerQt` (nível A). Bluetooth: `KF6BluezQt` (nível A).
- Brilho: `org.kde.ScreenBrightness` (powerdevil): `/org/kde/ScreenBrightness` com `DisplaysDBusNames`, `AdjustBrightnessRatio/Step`; um objeto por tela com `SetBrightness(i,u)`, `Brightness`, `MaxBrightness`, `Label`, `IsInternal`. Nível C, sem XML instalado.
- Luz noturna: `org.kde.KWin.NightLight` em `/org/kde/KWin/NightLight` (`inhibit`, `uninhibit`, `preview`, `enabled`, `running`, `currentTemperature`). Nível C. Ligar e desligar de forma persistente passa por gravar o kwinrc [memória].
- Bateria: `org.freedesktop.UPower` `DisplayDevice` ou `KF6Solid` (nível A).
- Perfis de energia: `org.freedesktop.UPower.PowerProfiles` e o antigo `net.hadess.PowerProfiles`, no barramento do sistema (`ActiveProfile`, `Profiles`, `HoldProfile`). Nível A.
- Layout do teclado: `org.kde.keyboard` `/Layouts` `org.kde.KeyboardLayouts` (`getLayout`, `getLayoutsList`, `setLayout`, `layoutChanged`). Nível C.
- Claro/escuro: ler pelo portal `org.freedesktop.portal.Settings`, `org.freedesktop.appearance color-scheme` (nível A). Trocar com `plasma-apply-colorscheme` ou `plasma-apply-lookandfeel`.

## Atalhos e configuração
- `KF6GlobalAccel` (nível A); `org.kde.kglobalaccel` é servido pelo kwin_wayland.
- `KF6Config` com `KConfigWatcher` (nível A).
- Calendário: `KF6Holidays` e `KF6CalendarCore` instalados (6.32.0).

## Desenho
- Qt Quick 6.12.1 com `QtQuick.Shapes`, `Effects`, `VectorImage`; `Qt6QuickShapes`, `Qt6ShaderTools`, `Qt6Svg` presentes.

## Versões mínimas
| | Plasma 6.7.0 | Plasma 6.8.0 |
|---|---|---|
| Qt | 6.10.0 | 6.11.0 |
| KF6 | 6.26.0 | 6.30.0 |
| PlasmaWaylandProtocols | 1.21.0 | 1.22.0 |

- `Qt6WaylandClient` é do pacote qt6-base nesta máquina; em Qt mais antigo fica no pacote qtwayland.
- `KF6PulseAudioQt`: versão mínima não levantada.

## Não testado
- LibNotificationManager em segundo processo; máscara de entrada mudando a cada quadro; nada no Plasma 6.7.
