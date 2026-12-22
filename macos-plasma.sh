#!/usr/bin/env bash
# Deixa o Plasma 6 com visual de macOS (WhiteSur Liquid escuro): temas, ícones, cursor, barra superior,
# dock, Launchpad, Central de Controle, Central de Notificações e popups translúcidos.
#
# Uso:  ./macos-plasma.sh [files] [apply] [panels] [root]
#   files   baixa e instala tudo dentro da sua pasta pessoal (temas, ícones, widgets, patches)
#   apply   aplica as configurações na sessão atual (cores, decoração, fontes, GTK, wallpaper...)
#   panels  APAGA os painéis atuais e recria a barra superior e o dock (faz backup antes)
#   root    passos com senha: pacotes (kvantum, appmenu-gtk-module, efeito Glass) e cópias em /usr/share
# Sem argumentos roda: files apply panels.   O passo "root" só roda se for pedido.
#
# Feito para Plasma 6.8 no CachyOS/Arch. Os patches dos widgets de terceiros valem para os commits
# fixados abaixo; em outras versões o script para com erro em vez de aplicar um patch errado.
set -euo pipefail

# ---- ajuste aqui -------------------------------------------------------------------------------
# Fonte do clima da Central de Notificações: "<provedor>|weather|<lugar>|<id>" (vazio esconde o cartão).
WEATHER_SOURCE="${WEATHER_SOURCE-}"
WALLPAPER="${WALLPAPER-Monterey-dark.jpg}"     # Monterey.jpg, Monterey-dark.jpg, WhiteSur.jpg, WhiteSur-dark.jpg
POPUP_OPACITY="0.45"                            # fundo dos popups
PANEL_COLOR="#333333"                           # cor de base da barra e do dock (a opacidade de 45% vem do tema)
HOVER_OPACITY="0.06"                            # destaque do item sob o mouse nas listas
# -------------------------------------------------------------------------------------------------

GH=https://github.com
REPOS=(
  "kde     $GH/vinceliuice/WhiteSur-kde             cf4df59ce91004f7ea39358b1b8ff917d5c329f7"
  "icons   $GH/vinceliuice/WhiteSur-icon-theme      73d8040da51a9ed74e47c7366e7e9ff437601a5c"
  "cursors $GH/vinceliuice/WhiteSur-cursors         e190baf618ed95ee217d2fd45589bd309b37672b"
  "walls   $GH/vinceliuice/WhiteSur-wallpapers      5c1d7ca20b8de0a7efe443792c19e49277262e02"
  "gtk     $GH/vinceliuice/WhiteSur-gtk-theme       d5782652d412137e26fb8ff55b55a5572e4c6995"
  "wt      $GH/dhruv8sh/plasma6-window-title-applet a6eaf5086a473919ed2fffc5d3b8d98237c2dd41"
  "drawer  $GH/p-connor/plasma-drawer               a1eec560875e9715ea3cf6e861b7a052abfd70f2"
  "cs      $GH/EliverLara/kde-control-station       bb473188a19d6cbe89a9c1bb5b08c7ddc609375d"
)

DATA="$HOME/.local/share"
CONF="$HOME/.config"
PLASMOIDS="$DATA/plasma/plasmoids"
THEME="$DATA/plasma/desktoptheme/WhiteSurLiquid-dark"
SELF="$(readlink -f "$0")"
WORK=""

say()  { printf '\n==> %s\n' "$*"; }
warn() { printf 'AVISO: %s\n' "$*" >&2; }
die()  { printf 'ERRO: %s\n' "$*" >&2; exit 1; }
# Para comandos de sessão que podem falhar sem comprometer o resto (ex.: tema já aplicado).
try()  { "$@" || warn "falhou (seguindo em frente): $*"; }
need() { local c; for c in "$@"; do command -v "$c" >/dev/null || die "comando necessário não encontrado: $c"; done; }
cleanup() { [[ -n "$WORK" && -d "$WORK" ]] && rm -rf "$WORK"; return 0; }
trap cleanup EXIT

payload() { # extrai os arquivos embutidos no fim deste script para $WORK/payload
  [[ -d "$WORK/payload" ]] && return 0
  mkdir -p "$WORK/payload"
  sed '1,/^__PAYLOAD__$/d' "$SELF" | base64 -d | tar xz -C "$WORK/payload"
}

fetch() { # nome url sha -> $WORK/src/nome no commit exato (clone raso de um SHA)
  local dir="$WORK/src/$1"
  git init -q "$dir"
  git -C "$dir" fetch -q --depth 1 "$2" "$3"
  git -C "$dir" -c advice.detachedHead=false checkout -q FETCH_HEAD
}

apply_patch() { # pasta_do_widget arquivo.diff — confere antes, para falhar sem deixar nada pela metade
  patch -p1 -s --dry-run -d "$1" < "$2" >/dev/null || die "o patch $(basename "$2") não encaixa nesta versão do widget"
  patch -p1 -s --no-backup-if-mismatch -d "$1" < "$2"
}

orig() { [[ -f "$1.orig" ]] || cp "$1" "$1.orig"; }   # guarda o original uma única vez

# =================================================================================================
step_files() {
  need git python3 patch tar base64 sed gtk-update-icon-cache
  WORK="$(mktemp -d)"; payload
  local r name url sha
  for r in "${REPOS[@]}"; do
    read -r name url sha <<<"$r"
    say "Baixando $name"
    fetch "$name" "$url" "$sha"
  done
  local K="$WORK/src/kde" I="$WORK/src/icons" PY="$WORK/payload/py" v A

  say "Temas do Plasma, cores, decoração de janela e Kvantum"
  mkdir -p "$DATA"/{color-schemes,plasma/desktoptheme,plasma/look-and-feel,aurorae/themes,icons,themes,wallpapers/macOS} \
           "$CONF/Kvantum" "$PLASMOIDS" "$HOME/.icons" "$HOME/.themes"
  cp "$K"/color-schemes/*.colors "$DATA/color-schemes/"
  rm -rf "$DATA/plasma/look-and-feel/com.github.vinceliuice.WhiteSur-dark"
  cp -r "$K/plasma/look-and-feel/com.github.vinceliuice.WhiteSur-dark" "$DATA/plasma/look-and-feel/"
  for v in WhiteSur-dark WhiteSurLiquid-dark; do
    rm -rf "$DATA/plasma/desktoptheme/$v"
    cp -r "$K/plasma/desktoptheme/$v" "$DATA/plasma/desktoptheme/"
    cp -r "$K/plasma/desktoptheme/"{icons,weather} "$DATA/plasma/desktoptheme/$v/"
    A="$DATA/aurorae/themes/$v"; rm -rf "$A"
    cp -r "$K/aurorae/main/$v" "$A"
    cp "$K"/aurorae/common/assets-dark/*.svg "$K/aurorae/metadata.desktop" "$K/aurorae/metadata.json" "$A/"
    cp "$K/aurorae/main/${v}rc" "$A/${v}rc"
    sed -i "s/WhiteSur/$v/g" "$A/metadata.desktop" "$A/metadata.json"
  done
  rm -rf "$CONF/Kvantum/WhiteSur"; cp -r "$K/Kvantum/WhiteSur" "$CONF/Kvantum/"

  say "Popups translúcidos, cor da barra/dock e destaque suave (tema WhiteSurLiquid-dark)"
  for v in dialogs/background.svgz solid/dialogs/background.svgz; do
    orig "$THEME/$v"
    python3 -I "$PY/translucent.py" "$THEME/$v.orig" "$THEME/$v" "$POPUP_OPACITY" >/dev/null
  done
  orig "$THEME/widgets/panel-background.svgz"   # só a cor: as peças do painel já têm 45% de opacidade no tema
  python3 -I "$PY/fills.py" "$THEME/widgets/panel-background.svgz.orig" south- "$WORK/pb.svgz" "$PANEL_COLOR" >/dev/null
  python3 -I "$PY/fills.py" "$WORK/pb.svgz" north- "$THEME/widgets/panel-background.svgz" "$PANEL_COLOR" >/dev/null
  orig "$THEME/widgets/viewitem.svg"
  python3 -I "$PY/hover.py" "$THEME/widgets/viewitem.svg.orig" "$THEME/widgets/viewitem.svg" "$HOVER_OPACITY" >/dev/null

  say "Cursores e wallpapers"
  rm -rf "$DATA/icons/WhiteSur-cursors"; cp -r "$WORK/src/cursors/dist" "$DATA/icons/WhiteSur-cursors"
  ln -sfn "$DATA/icons/WhiteSur-cursors" "$HOME/.icons/WhiteSur-cursors"
  cp "$WORK/src/walls/2k/"{Monterey,Monterey-dark,WhiteSur,WhiteSur-dark}.jpg "$DATA/wallpapers/macOS/"

  say "Ícones WhiteSur (base e escuro)"   # mesmos passos do install.sh do tema, com a opção -a
  local B="$DATA/icons/WhiteSur" Dk="$DATA/icons/WhiteSur-dark" d t
  rm -rf "$B" "$Dk"; mkdir -p "$B/status" "$Dk"/{apps,categories,emblems,devices,mimes,places,status}
  cp "$I/src/index.theme" "$B/"
  cp -r "$I"/src/{actions,animations,apps,categories,devices,emotes,emblems,mimes,places,preferences} "$B"
  cp -r "$I"/src/status/{16,22,24,32,symbolic} "$B/status"
  cp -r "$I"/alternative/* "$B"
  rm -f "$B"/places/scalable/user-trash{,-full}-dark.svg
  cp -r "$I"/links/{actions,apps,categories,devices,emotes,emblems,mimes,places,status,preferences} "$B"
  cp "$I/src/index.theme" "$Dk/"; sed -i "s/WhiteSur/WhiteSur-dark/g" "$Dk/index.theme"
  cp -r "$I/src/actions" "$Dk"
  cp -r "$I"/src/apps/{16,22,32,symbolic} "$Dk/apps"
  cp -r "$I"/src/categories/{22,symbolic} "$Dk/categories"
  cp -r "$I/src/emblems/symbolic" "$Dk/emblems"
  cp -r "$I/src/mimes/symbolic" "$Dk/mimes"
  cp -r "$I"/src/devices/{16,22,24,32,symbolic} "$Dk/devices"
  cp -r "$I"/src/places/{16,22,24,scalable,symbolic} "$Dk/places"
  cp -r "$I/src/status/symbolic" "$Dk/status"
  cp -r "$I"/alternative/apps/symbolic/*.svg "$Dk/apps/symbolic"
  cp -r "$I"/alternative/places/scalable/*.svg "$Dk/places/scalable"
  mv -f "$Dk/places/scalable/user-trash-dark.svg" "$Dk/places/scalable/user-trash.svg"
  mv -f "$Dk/places/scalable/user-trash-full-dark.svg" "$Dk/places/scalable/user-trash-full.svg"
  sed -i "s/#363636/#dedede/g" "$Dk"/{actions,devices,places}/{16,22,24}/*.svg "$Dk"/apps/{16,22,32}/*.svg \
    "$Dk"/categories/22/*.svg "$Dk"/{actions,devices}/32/*.svg \
    "$Dk"/{actions,apps,categories,emblems,devices,mimes,places,status}/symbolic/*.svg
  cp -r "$I"/links/actions/{16,22,24,32,symbolic} "$Dk/actions"
  cp -r "$I"/links/devices/{16,22,24,32,symbolic} "$Dk/devices"
  cp -r "$I"/links/places/{16,22,24,scalable,symbolic} "$Dk/places"
  cp -r "$I"/links/apps/{16,22,32,symbolic} "$Dk/apps"
  cp -r "$I"/links/categories/{22,symbolic} "$Dk/categories"
  cp -r "$I/links/emblems/symbolic" "$Dk/emblems"
  cp -r "$I/links/mimes/symbolic" "$Dk/mimes"
  cp -r "$I/links/status/symbolic" "$Dk/status"
  for d in animations emotes preferences; do ln -s "../WhiteSur/$d" "$Dk/$d"; done
  for d in categories/32 emblems/16 emblems/22 emblems/24 mimes/16 mimes/22 mimes/scalable apps/scalable \
           devices/scalable status/16 status/22 status/24 status/32; do ln -s "../../WhiteSur/$d" "$Dk/$d"; done
  for t in "$B" "$Dk"; do
    for d in actions animations apps categories devices emotes emblems mimes places preferences status; do ln -sfn "$d" "$t/$d@2x"; done
    gtk-update-icon-cache -q "$t" || true
  done

  say "Tema GTK WhiteSur-Dark (com CSS extraído para os apps libadwaita)"
  rm -rf "$DATA/themes/WhiteSur-Dark"
  tar xf "$WORK/src/gtk/release/WhiteSur-Dark.tar.xz" -C "$DATA/themes"
  python3 -I "$PY/extract.py" "$DATA/themes/WhiteSur-Dark/gtk-4.0/gtk.gresource" "$DATA/themes/WhiteSur-Dark/gtk-4.0/extracted"
  ln -sfn "$DATA/themes/WhiteSur-Dark" "$HOME/.themes/WhiteSur-Dark"

  say "Widgets: título da janela, Launchpad, Central de Controle e Central de Notificações"
  local W
  W="$PLASMOIDS/org.kde.windowtitle"; rm -rf "$W"; mkdir -p "$W"
  cp -r "$WORK/src/wt/contents" "$WORK/src/wt/metadata.json" "$W/"
  apply_patch "$W" "$WORK/payload/patches/windowtitle.diff"
  W="$PLASMOIDS/p-connor.plasma-drawer"; rm -rf "$W"; mkdir -p "$W"
  cp -r "$WORK/src/drawer/contents" "$WORK/src/drawer/metadata.desktop" "$W/"
  cp "$WORK/payload/drawer-metadata.json" "$W/metadata.json"   # o Plasma 6 exige metadata.json; o repositório só traz .desktop
  apply_patch "$W" "$WORK/payload/patches/drawer.diff"
  W="$PLASMOIDS/KdeControlStation"; rm -rf "$W"; mkdir -p "$W"
  cp -r "$WORK/src/cs/package/contents" "$WORK/src/cs/package/metadata.json" "$W/"
  apply_patch "$W" "$WORK/payload/patches/controlstation.diff"
  W="$PLASMOIDS/local.notificationcenter"; rm -rf "$W"
  cp -r "$WORK/payload/nc" "$W"
  NEED_RESTART=1
}

# =================================================================================================
shell_ready() { for _ in {1..30}; do qdbus6 org.kde.plasmashell /PlasmaShell >/dev/null 2>&1 && return 0; sleep 1; done; return 1; }
plasma_js()   { qdbus6 org.kde.plasmashell /PlasmaShell org.kde.PlasmaShell.evaluateScript "$1"; }

restart_shell() { # o Plasma guarda os gráficos do tema em cache pelo nome/versão do tema, não pela data do arquivo
  say "Reiniciando o plasmashell (limpando o cache do tema)"
  systemctl --user stop plasma-plasmashell.service
  rm -f "$HOME/.cache/ksvg-elements" "$HOME"/.cache/plasma_theme_WhiteSurLiquid-dark_*.kcache
  systemctl --user start plasma-plasmashell.service
  shell_ready || die "o plasmashell não voltou; rode: systemctl --user start plasma-plasmashell.service"
  NEED_RESTART=0
}

step_apply() {
  need qdbus6 kwriteconfig6 plasma-apply-colorscheme plasma-apply-desktoptheme plasma-apply-cursortheme plasma-apply-wallpaperimage
  [[ -d "$THEME" ]] || die "os temas não estão instalados; rode o passo 'files' antes"
  local k=(kwriteconfig6 --file kwinrc --group) wall="$DATA/wallpapers/macOS/$WALLPAPER" key f

  say "Cores, estilo do Plasma, ícones e cursor"
  try plasma-apply-colorscheme WhiteSurLiquidDark >/dev/null
  try plasma-apply-desktoptheme WhiteSurLiquid-dark >/dev/null
  try /usr/lib/plasma-changeicons WhiteSur-dark >/dev/null
  try plasma-apply-cursortheme WhiteSur-cursors >/dev/null

  say "Janelas: decoração, botões à esquerda e efeitos"
  "${k[@]}" org.kde.kdecoration2 --key library org.kde.kwin.aurorae
  "${k[@]}" org.kde.kdecoration2 --key theme __aurorae__svg__WhiteSurLiquid-dark
  "${k[@]}" org.kde.kdecoration2 --key ButtonsOnLeft XIA
  "${k[@]}" org.kde.kdecoration2 --key ButtonsOnRight ""
  "${k[@]}" Plugins --key magiclampEnabled true
  "${k[@]}" Plugins --key squashEnabled false
  local on=blur off=glass loaded
  [[ -e /usr/lib/qt6/plugins/kwin/effects/plugins/glass.so ]] && { on=glass; off=blur; }   # o Glass substitui o desfoque padrão
  "${k[@]}" Plugins --key "${on}Enabled" true
  "${k[@]}" Plugins --key "${off}Enabled" false
  loaded="$(qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.loadedEffects 2>/dev/null || true)"
  if ! grep -qx "$on" <<<"$loaded"; then
    try qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.unloadEffect "$off"
    try qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.loadEffect "$on" >/dev/null
  fi
  try qdbus6 org.kde.KWin /KWin reconfigure   # nunca reiniciar o kwin no Wayland: derruba a sessão

  say "Fontes (Inter)"
  if [[ -n "$(fc-list Inter 2>/dev/null)" ]]; then   # sem pipe: com pipefail, 'grep -q' derruba o fc-list e dá falso negativo
    for key in font menuFont toolBarFont; do kwriteconfig6 --file kdeglobals --group General --key "$key" "Inter,10,-1,5,400,0,0,0,0,0,0,0,0,0,0,1"; done
    kwriteconfig6 --file kdeglobals --group General --key smallestReadableFont "Inter,8,-1,5,400,0,0,0,0,0,0,0,0,0,0,1"
    kwriteconfig6 --file kdeglobals --group WM --key activeFont "Inter,10,-1,5,600,0,0,0,0,0,0,0,0,0,0,1"
  else
    warn "fonte Inter não instalada (pacote inter-font); fontes mantidas"
  fi

  say "Apps Qt (Kvantum)"
  mkdir -p "$CONF/Kvantum"   # gravado direto: 'kvantummanager --set' travou nesta máquina
  kwriteconfig6 --file "$CONF/Kvantum/kvantum.kvconfig" --group General --key theme WhiteSurLiquidDark
  if [[ -e /usr/lib/qt6/plugins/styles/libkvantum.so ]]; then
    kwriteconfig6 --file kdeglobals --group KDE --key widgetStyle kvantum --notify
  else
    warn "Kvantum não instalado: os controles dos apps continuam Breeze (rode o passo 'root')"
  fi

  say "Apps GTK e libadwaita"
  for f in "$CONF/gtk-3.0/settings.ini" "$CONF/gtk-4.0/settings.ini"; do
    [[ -f "$f" ]] && sed -i 's/^gtk-decoration-layout=.*/gtk-decoration-layout=close,minimize,maximize:/' "$f"
  done
  command -v gsettings >/dev/null && try gsettings set org.gnome.desktop.wm.preferences button-layout 'close,minimize,maximize:'
  try qdbus6 org.kde.GtkConfig /GtkConfig org.kde.GtkConfig.setGtkTheme WhiteSur-Dark
  local css="$CONF/gtk-4.0/gtk.css" imp
  imp="@import url(\"file://$DATA/themes/WhiteSur-Dark/gtk-4.0/extracted/gtk-dark.css\");"
  mkdir -p "$CONF/gtk-4.0"
  if ! grep -qsF "$imp" "$css"; then   # os apps libadwaita ignoram temas GTK; este import força o CSS do WhiteSur
    [[ -f "$css" ]] && cp -n "$css" "$css.bak-macos"
    printf '%s\n%s\n' "$imp" "@import 'colors.css';" > "$css"
  fi
  if command -v flatpak >/dev/null; then
    # '~' literal de propósito: o flatpak expande sozinho, e assim rodar de novo não duplica entradas
    try flatpak override --user '--filesystem=~/.themes:ro' --filesystem=xdg-data/themes:ro --filesystem=xdg-data/icons:ro \
      '--filesystem=~/.icons:ro' --filesystem=xdg-config/gtk-3.0:ro --filesystem=xdg-config/gtk-4.0:ro
  fi

  say "Wallpaper, tela de bloqueio e splash"
  [[ -f "$wall" ]] || die "wallpaper não encontrado: $wall"
  try plasma-apply-wallpaperimage "$wall" >/dev/null
  kwriteconfig6 --file kscreenlockerrc --group Greeter --key WallpaperPlugin org.kde.image
  kwriteconfig6 --file kscreenlockerrc --group Greeter --group Wallpaper --group org.kde.image --group General --key Image "file://$wall"
  kwriteconfig6 --file ksplashrc --group KSplash --key Theme com.github.vinceliuice.WhiteSur-dark
  kwriteconfig6 --file ksplashrc --group KSplash --key Engine KSplashQML
}

# =================================================================================================
step_panels() {
  need qdbus6 python3
  local id
  for id in org.kde.windowtitle p-connor.plasma-drawer KdeControlStation local.notificationcenter; do
    [[ -d "$PLASMOIDS/$id" ]] || die "widget $id não instalado; rode o passo 'files' antes"
  done
  shell_ready || die "o plasmashell não está respondendo"
  local bak ws js tray
  bak="$CONF/plasma-org.kde.plasma.desktop-appletsrc.bak-$(date +%Y%m%d-%H%M%S)"
  cp "$CONF/plasma-org.kde.plasma.desktop-appletsrc" "$bak"
  say "Recriando os painéis (backup do layout anterior: $bak)"
  ws="$(python3 -I -c 'import json,sys; print(json.dumps(sys.argv[1]))' "$WEATHER_SOURCE")"
  js="$(cat <<'EOF'
function cfg(w, group, values) { w.currentConfigGroup = [group]; for (var k in values) w.writeConfig(k, values[k]); w.reloadConfig(); }
panels().forEach(function (p) { p.remove(); });

var bar = new Panel;
bar.location = "top"; bar.height = 28; bar.lengthMode = "fill"; bar.hiding = "none";
bar.floating = false; bar.floatingApplets = true; bar.opacity = "translucent";
bar.addWidget("org.kde.plasma.kickoff");
cfg(bar.addWidget("org.kde.windowtitle"), "Appearance", { txt: "%a", txtSameFound: "%a", altTxt: "Área de Trabalho",
    isBold: true, noIcon: true, visible: false, fontSize: 10, firstSpace: 6, lastSpace: 6 });
bar.addWidget("org.kde.plasma.appmenu");
bar.addWidget("org.kde.plasma.panelspacer");
bar.addWidget("org.kde.plasma.systemtray");
cfg(bar.addWidget("KdeControlStation"), "Appearance", { showBorders: false });
cfg(bar.addWidget("local.notificationcenter"), "General", { weatherSource: WEATHER_SOURCE });

var dock = new Panel;
dock.location = "bottom"; dock.height = 58; dock.lengthMode = "fit"; dock.alignment = "center";
dock.floating = true; dock.hiding = "dodgewindows"; dock.opacity = "translucent";
cfg(dock.addWidget("p-connor.plasma-drawer"), "General", { icon: "view-app-grid", backgroundOpacity: 45, maxNumberColumns: 7 });
cfg(dock.addWidget("org.kde.plasma.icontasks"), "General", { launchers: ["preferred://filemanager", "preferred://browser",
    "applications:org.kde.konsole.desktop", "applications:systemsettings.desktop"] });
dock.addWidget("org.kde.plasma.marginsseparator");
dock.addWidget("org.kde.plasma.trash");
EOF
)"
  plasma_js "var WEATHER_SOURCE = $ws; $js" >/dev/null

  # A bandeja recém-criada demora um instante para listar as entradas; sem esperar, a lista sairia vazia.
  tray='var out = ""; panels().forEach(function (p) { p.widgets().forEach(function (w) { if (w.type != "org.kde.plasma.systemtray") return;
    w.currentConfigGroup = ["General"];
    var items = String(w.readConfig("extraItems")).split(",").filter(function (x) { return x; });
    if (!items.length) return;
    var drop = ["org.kde.kdeconnect", "org.kde.plasma.weather"];
    w.writeConfig("extraItems", items.filter(function (x) { return drop.indexOf(x) < 0; }));
    w.writeConfig("showAllItems", false);
    w.writeConfig("shownItems", ["org.kde.plasma.notifications", "org.kde.kscreen", "org.kde.plasma.devicenotifier"]);
    w.reloadConfig(); out = "ok"; }); }); print(out);'
  local ok=""
  for _ in {1..15}; do
    ok="$(plasma_js "$tray" 2>/dev/null || true)"
    [[ "$ok" == ok* ]] && break
    sleep 1
  done
  [[ "$ok" == ok* ]] || warn "não consegui configurar a bandeja (entradas ainda não listadas); rode o passo 'panels' de novo"
}

# =================================================================================================
step_root() {
  need sudo
  say "Pacotes (pede a sua senha)"
  sudo pacman -S --needed kvantum appmenu-gtk-module inter-font
  if command -v yay >/dev/null; then
    try yay -S --needed kwin-effects-glass-git   # efeito de vidro; compilado, pode precisar de recompilar após atualizar o KWin
  else
    warn "yay não encontrado: instale kwin-effects-glass-git do AUR se quiser o efeito Glass"
  fi
  say "Copiando temas para /usr/share (a tela de login não lê a sua pasta pessoal)"
  sudo cp -a "$DATA"/icons/{WhiteSur,WhiteSur-dark,WhiteSur-cursors} /usr/share/icons/
  sudo cp -a "$DATA/plasma/desktoptheme/WhiteSur-dark" "$DATA/plasma/desktoptheme/WhiteSurLiquid-dark" /usr/share/plasma/desktoptheme/
  sudo cp "$DATA"/color-schemes/WhiteSur*.colors /usr/share/color-schemes/
  sudo mkdir -p /usr/share/wallpapers/macOS
  sudo cp "$DATA"/wallpapers/macOS/*.jpg /usr/share/wallpapers/macOS/
  cat <<EOF

Falta um passo manual (a tela de login só é gravada pela página de configurações, com senha):
  Configurações do Sistema -> Tela de login -> "Aplicar configurações do Plasma..."
  e, na mesma página, escolha o wallpaper /usr/share/wallpapers/macOS/$WALLPAPER e clique em Aplicar.
Depois rode de novo './$(basename "$SELF") apply' para ativar o Kvantum e o efeito Glass recém-instalados.
EOF
}

# =================================================================================================
main() {
  [[ $EUID -ne 0 ]] || die "rode como o seu usuário, não como root (o passo 'root' pede a senha sozinho)"
  local steps=("$@") s
  [[ ${#steps[@]} -gt 0 ]] || steps=(files apply panels)
  for s in "${steps[@]}"; do
    case "$s" in files|apply|panels|root) ;; *) sed -n '2,13p' "$SELF" | sed 's/^# \{0,1\}//'; exit 2 ;; esac
  done
  NEED_RESTART=0
  for s in "${steps[@]}"; do
    # Arquivos de tema/QML novos só valem depois de reiniciar o shell; faça isso antes de mexer na sessão.
    if [[ "$s" != files && "$s" != root && $NEED_RESTART -eq 1 ]]; then restart_shell; fi
    "step_$s"
  done
  if [[ $NEED_RESTART -eq 1 && -n "${WAYLAND_DISPLAY:-}${DISPLAY:-}" ]] && systemctl --user is-active -q plasma-plasmashell.service; then restart_shell; fi
  say "Pronto. Apps já abertos só pegam o novo visual depois de reabertos (ou saia e entre na sessão)."
}

main "$@"
exit 0
__PAYLOAD__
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
