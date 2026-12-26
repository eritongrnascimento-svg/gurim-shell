#!/usr/bin/env bash
# Compila e instala a Ilha na pasta pessoal. Veja o README.
set -euo pipefail

QT_MINIMO=6.10
KF_MINIMO=6.24

raiz=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
prefixo="$HOME/.local"
dir_compilacao="${ILHA_DIR_COMPILACAO:-$raiz/build/instalacao}"
os_release="${ILHA_OS_RELEASE:-/etc/os-release}"
acao=instalar

# As mensagens em português do Brasil quando o idioma do sistema é português; senão, em inglês.
case "${LC_ALL:-${LC_MESSAGES:-${LANG:-}}}" in
    pt*) portugues=sim ;;
    *) portugues=nao ;;
esac
# Imprime o texto no idioma das mensagens: t "em português" "in English".
t() {
    if [ "$portugues" = sim ]; then printf '%s' "$1"; else printf '%s' "$2"; fi
}

uso() {
    if [ "$portugues" = sim ]; then
        cat <<EOF
Uso: ./instalar.sh [opções]

  (sem opções)        instala as dependências que faltam, compila e instala a Ilha
  --desinstalar       remove tudo o que foi instalado
  --so-dependencias   só confere e instala as dependências
  --prefixo DIR       instala em DIR em vez de ~/.local
  --ajuda             mostra esta mensagem
EOF
    else
        cat <<EOF
Usage: ./instalar.sh [options]

  (no options)        installs the missing dependencies, builds and installs Ilha
  --desinstalar       removes everything that was installed
  --so-dependencias   only checks and installs the dependencies
  --prefixo DIR       installs in DIR instead of ~/.local
  --ajuda             shows this message
EOF
    fi
}

erro() {
    echo "$(t Erro Error): $*" >&2
    exit 1
}

while [ $# -gt 0 ]; do
    case "$1" in
        --desinstalar) acao=desinstalar ;;
        --so-dependencias) acao=dependencias ;;
        --prefixo)
            [ $# -ge 2 ] || erro "$(t "--prefixo precisa de um diretório." "--prefixo needs a folder.")"
            prefixo=$2
            shift
            ;;
        --ajuda | -h)
            uso
            exit 0
            ;;
        *)
            uso >&2
            erro "$(t "opção desconhecida" "unknown option"): $1"
            ;;
    esac
    shift
done

[ "$(id -u)" -ne 0 ] || erro "$(t "não rode este script como root. A Ilha é instalada na pasta pessoal; o sudo só é pedido para instalar pacotes." \
    "do not run this script as root. Ilha is installed in your home folder; sudo is only asked for to install packages.")"
case "$prefixo" in
    /*) ;;
    *) prefixo="$PWD/$prefixo" ;;
esac
prefixo=${prefixo%/}
manifesto="$prefixo/share/ilha/install_manifest.txt"

# --- Distribuição e pacotes -------------------------------------------------

# Imprime a família: arch, fedora, opensuse ou debian.
detectar_familia() {
    [ -r "$os_release" ] || erro "$(t "não encontrei $os_release para identificar a distribuição." "$os_release not found, so the distribution is unknown.")"
    local id id_like
    # shellcheck source=/dev/null
    id=$(. "$os_release" && echo "${ID:-}")
    # shellcheck source=/dev/null
    id_like=$(. "$os_release" && echo "${ID_LIKE:-}")
    local nome
    for nome in $id $id_like; do
        case "$nome" in
            arch) echo arch && return ;;
            fedora) echo fedora && return ;;
            opensuse* | suse) echo opensuse && return ;;
            debian | ubuntu | neon) echo debian && return ;;
        esac
    done
    erro "$(t "distribuição não reconhecida ($id). São atendidas: Arch e derivadas, Fedora, openSUSE, Debian, Ubuntu e KDE neon. Instale as dependências do README à mão e compile com o CMake." \
        "distribution not recognized ($id). Supported: Arch and derivatives, Fedora, openSUSE, Debian, Ubuntu and KDE neon. Install the dependencies in the README by hand and build with CMake.")"
}

# Tabela da especificação. O primeiro pacote de cada família é o Qt base e o
# segundo é o CoreAddons: é deles que sai a versão do Qt e do KDE Frameworks.
# "?pacote": só é pedido se existir nos repositórios (a biblioteca de cliente
# Wayland do Qt fica no pacote base em algumas versões e separada em outras).
pacotes_da_familia() {
    case "$1" in
        arch) echo "qt6-base kcoreaddons qt6-declarative qt6-svg qt6-multimedia ?qt6-wayland extra-cmake-modules layer-shell-qt kconfig ki18n kglobalaccel networkmanager-qt bluez-qt pulseaudio-qt solid kcalendarcore kholidays geoclue ?kimageformats ?libheif kguiaddons kwindowsystem kio libpulse libpipewire libxcb qt6-imageformats qqc2-desktop-style ?libavif ?kio-extras qt6-tools pkgconf cmake gcc make" ;;
        fedora) echo "qt6-qtbase-devel kf6-kcoreaddons-devel qt6-qtdeclarative-devel qt6-qtsvg-devel qt6-qtmultimedia-devel ?qt6-qtwayland-devel extra-cmake-modules layer-shell-qt-devel kf6-kconfig-devel kf6-ki18n-devel kf6-kglobalaccel-devel kf6-networkmanager-qt-devel kf6-bluez-qt-devel pulseaudio-qt-qt6-devel kf6-solid-devel kf6-kcalendarcore-devel kf6-kholidays-devel geoclue2 ?kf6-kimageformats ?libheif kf6-kguiaddons-devel kf6-kwindowsystem-devel kf6-kio-devel pipewire-devel libxcb-devel ?pulseaudio-libs-devel qt6-qtimageformats ?kf6-qqc2-desktop-style ?kio-extras qt6-qttools-devel qt6-linguist cmake gcc-c++ make" ;;
        opensuse) echo "qt6-base-devel kf6-kcoreaddons-devel qt6-declarative-devel qt6-svg-devel qt6-multimedia-devel ?qt6-wayland-devel kf6-extra-cmake-modules layer-shell-qt6-devel kf6-kconfig-devel kf6-ki18n-devel kf6-kglobalaccel-devel kf6-networkmanager-qt-devel kf6-bluez-qt-devel pulseaudio-qt6-devel kf6-solid-devel kf6-kcalendarcore-devel kf6-kholidays-devel geoclue2 ?kf6-kimageformats ?libheif1 kf6-kguiaddons-devel kf6-kwindowsystem-devel kf6-kio-devel libpulse-devel pipewire-devel libxcb-devel ?qt6-imageformats ?kf6-qqc2-desktop-style ?kio-extras qt6-linguist-devel qt6-tools-linguist cmake gcc-c++ make" ;;
        debian) echo "qt6-base-dev libkf6coreaddons-dev qt6-declarative-dev qt6-svg-dev qt6-multimedia-dev ?qt6-wayland-dev extra-cmake-modules liblayershellqtinterface-dev libkf6config-dev libkf6i18n-dev libkf6globalaccel-dev libkf6networkmanagerqt-dev libkf6bluezqt-dev libkf6pulseaudioqt-dev libkf6solid-dev libkf6calendarcore-dev libkf6holidays-dev geoclue-2.0 ?kimageformat6-plugins ?libheif1 ?libheif-plugin-libde265 libkf6guiaddons-dev libkf6windowsystem-dev libkf6kio-dev libpulse-dev libpipewire-0.3-dev libxcb1-dev qt6-image-formats-plugins ?qml6-module-org-kde-desktop ?kio-extras qt6-tools-dev qt6-l10n-tools cmake g++ make" ;;
    esac
}

comando_de_instalacao() {
    case "$1" in
        arch) echo "pacman -S --needed" ;;
        fedora) echo "dnf install" ;;
        opensuse) echo "zypper install" ;;
        debian) echo "apt-get install" ;;
    esac
}

esta_instalado() { # família pacote
    case "$1" in
        arch) pacman -Q "$2" >/dev/null 2>&1 ;;
        fedora | opensuse) rpm -q "$2" >/dev/null 2>&1 ;;
        debian) dpkg-query -W -f '${Status}' "$2" 2>/dev/null | grep -q "ok installed" ;;
    esac
}

existe_no_repositorio() { # família pacote
    case "$1" in
        arch) pacman -Si "$2" >/dev/null 2>&1 ;;
        fedora) dnf -q info "$2" >/dev/null 2>&1 ;;
        opensuse) zypper -n search -x "$2" >/dev/null 2>&1 ;;
        debian) apt-cache show "$2" >/dev/null 2>&1 ;;
    esac
}

# Imprime só os números da versão: "1:6.9.2+dfsg-1" vira "6.9.2".
versao_do_pacote() { # família pacote
    local bruta
    case "$1" in
        arch) bruta=$(pacman -Q "$2" | cut -d' ' -f2) ;;
        fedora | opensuse) bruta=$(rpm -q --qf '%{VERSION}' "$2") ;;
        debian) bruta=$(dpkg-query -W -f '${Version}' "$2") ;;
    esac
    bruta=${bruta#*:}
    echo "$bruta" | grep -oE '^[0-9]+(\.[0-9]+)*'
}

exigir_versao() { # nome encontrada mínima
    if [ "$(printf '%s\n%s\n' "$3" "$2" | sort -V | head -n1)" != "$3" ]; then
        erro "$(t "$1 $2 encontrado; a Ilha precisa do $1 $3 ou mais novo (Plasma 6.6: Qt $QT_MINIMO e KDE Frameworks $KF_MINIMO). Atualize o sistema e rode o script de novo." \
            "$1 $2 found; Ilha needs $1 $3 or newer (Plasma 6.6: Qt $QT_MINIMO and KDE Frameworks $KF_MINIMO). Update the system and run the script again.")"
    fi
}

# Imprime os pacotes que faltam, cada um com um espaço na frente.
pacotes_que_faltam() { # família
    local faltam="" pacote opcional
    for pacote in $(pacotes_da_familia "$1"); do
        opcional=no
        case "$pacote" in
            \?*)
                opcional=sim
                pacote=${pacote#\?}
                ;;
        esac
        esta_instalado "$1" "$pacote" && continue
        if [ "$opcional" = sim ] && ! existe_no_repositorio "$1" "$pacote"; then
            continue
        fi
        faltam="$faltam $pacote"
    done
    echo "$faltam"
}

conferir_dependencias() {
    local familia pacotes faltam pacote
    familia=$(detectar_familia)
    pacotes=$(pacotes_da_familia "$familia")
    faltam=$(pacotes_que_faltam "$familia")

    if [ -n "$faltam" ]; then
        local comando
        comando="sudo $(comando_de_instalacao "$familia")$faltam"
        t "Pacotes que faltam:" "Missing packages:"
        echo
        for pacote in $faltam; do echo "  $pacote"; done
        [ "$familia" != debian ] || echo "$(t Comando Command): sudo apt-get update"
        echo "$(t Comando Command): $comando"
        printf '%s ' "$(t "Instalar agora com sudo? [s/N]" "Install them now with sudo? [y/N]")"
        local resposta=""
        read -r resposta || true
        case "$resposta" in
            s | S | sim | Sim | SIM | y | Y | yes | Yes | YES) ;;
            *) erro "$(t "instalação cancelada. Nenhum pacote foi instalado." "installation cancelled. No package was installed.")" ;;
        esac
        if [ "$familia" = debian ]; then
            # Um sistema recém-instalado vem sem as listas do apt, e sem elas os opcionais parecem não existir.
            # Um repositório de terceiros fora do ar não impede a instalação.
            sudo apt-get update || true
            comando="sudo $(comando_de_instalacao "$familia")$(pacotes_que_faltam "$familia")"
        fi
        # shellcheck disable=SC2086 # a lista de pacotes é separada por espaços de propósito
        $comando
    else
        t "Todas as dependências já estão instaladas." "Every dependency is already installed."
        echo
    fi

    # shellcheck disable=SC2086
    set -- $pacotes
    exigir_versao "Qt" "$(versao_do_pacote "$familia" "$1")" "$QT_MINIMO"
    exigir_versao "KDE Frameworks" "$(versao_do_pacote "$familia" "$2")" "$KF_MINIMO"
}

# --- Instalar e desinstalar -------------------------------------------------

# O systemd do usuário só enxerga a unidade quando o prefixo é a pasta de dados pessoal.
prefixo_visto_pelo_systemd() {
    [ "$prefixo/share" = "${XDG_DATA_HOME:-$HOME/.local/share}" ]
}

# Uma tarefa por núcleo, e no máximo uma por GB de memória disponível. O "--parallel" sem número
# vira "make -j" sem limite, que esgota a memória e trava a máquina.
tarefas_de_compilacao() {
    local nucleos memoria
    nucleos=$(nproc)
    memoria=$(awk '/^MemAvailable:/ { print int($2 / 1048576) }' /proc/meminfo)
    [ "$memoria" -ge 1 ] || memoria=1
    echo $((nucleos < memoria ? nucleos : memoria))
}

instalar() {
    # O CMake recusa o cache feito em outro caminho (pasta do projeto movida ou copiada): recomeça do zero.
    local origem do_zero=() limpa=()
    if [ -f "$dir_compilacao/CMakeCache.txt" ]; then
        origem=$(sed -n 's/^CMAKE_HOME_DIRECTORY:INTERNAL=//p' "$dir_compilacao/CMakeCache.txt")
        [ "$origem" -ef "$raiz" ] || { do_zero=(--fresh) limpa=(--clean-first); }
    fi
    cmake "${do_zero[@]}" -S "$raiz" -B "$dir_compilacao" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF \
        -DCMAKE_INSTALL_PREFIX="$prefixo"
    cmake --build "$dir_compilacao" --parallel "$(tarefas_de_compilacao)" "${limpa[@]}"
    cmake --install "$dir_compilacao"
    # A lista do que foi instalado fica junto, para a desinstalação.
    mkdir -p "$(dirname "$manifesto")"
    cp "$dir_compilacao/install_manifest.txt" "$manifesto"

    if prefixo_visto_pelo_systemd; then
        systemctl --user daemon-reload || true
        # Uma Ilha já rodando continuaria sendo a antiga: o "enable --now" não a reinicia.
        ja_rodava=nao
        systemctl --user is-active --quiet ilha.service && ja_rodava=sim
        [ "$ja_rodava" = nao ] || systemctl --user try-restart ilha.service || true
        systemctl --user enable --now ilha.service ||
            echo "$(t "Aviso: não consegui ligar o início automático. Rode" "Warning: could not turn on the start with the session. Run"): systemctl --user enable --now ilha.service" >&2
        t "A Ilha foi instalada em $prefixo e inicia com a sessão." "Ilha was installed in $prefixo and starts with the session."
        echo
    else
        t "A Ilha foi instalada em $prefixo." "Ilha was installed in $prefixo."
        echo
        t "O início automático não foi ligado: ele só funciona com o prefixo padrão (~/.local)." \
            "The start with the session was not turned on: it only works with the default prefix (~/.local)."
        echo
    fi
    echo "$(t "Para desinstalar" "To uninstall"): ./instalar.sh --desinstalar"
}

# O plasmashell não retoma sozinho o serviço de notificações que a Ilha tinha (decisão 0007):
# parada a Ilha, se o nome ficou sem dono e o plasmashell está rodando, ele é reiniciado para pedi-lo.
tem_dono() { # nome no barramento da sessão
    busctl --user call org.freedesktop.DBus /org/freedesktop/DBus org.freedesktop.DBus NameHasOwner s "$1" 2>/dev/null |
        grep -q true
}

# Antes do reinício, garante Notificações na bandeja do sistema com o mesmo script que a Ilha usa
# (instalado junto). Falhar não impede o reinício: só pede para recolocar à mão.
recolocar_miniaplicativo() {
    local resultado
    resultado=$(busctl --user call org.kde.plasmashell /PlasmaShell org.kde.PlasmaShell evaluateScript s \
        "$(cat "$prefixo/share/ilha/recolocar-notificacoes.js")" 2>/dev/null) || resultado=
    case "$resultado" in
        *'"ja'* | *'"posto'*) ;;
        *)
            t "Aviso: não consegui conferir o miniaplicativo Notificações na bandeja do sistema; recoloque-o à mão se faltar." \
                "Warning: could not check the Notifications widget in the system tray; add it back by hand if it is missing." >&2
            echo >&2
            ;;
    esac
}

devolver_notificacoes() {
    tem_dono org.kde.plasmashell || return 0
    tem_dono org.freedesktop.Notifications && return 0
    t "Devolvendo as notificações ao Plasma: reiniciando o plasmashell (os painéis somem por alguns segundos)." \
        "Giving the notifications back to Plasma: restarting plasmashell (the panels disappear for a few seconds)."
    echo
    recolocar_miniaplicativo
    if systemctl --user is-active --quiet plasma-plasmashell.service; then
        systemctl --user restart plasma-plasmashell.service || true
    else
        kquitapp6 plasmashell || true
        sleep "${ILHA_ESPERA_PLASMASHELL:-2}"
        kstart plasmashell >/dev/null 2>&1 || true
    fi
}

desinstalar() {
    [ -f "$manifesto" ] || erro "$(t "a Ilha não está instalada em $prefixo (não encontrei $manifesto)." "Ilha is not installed in $prefixo ($manifesto not found).")"
    if prefixo_visto_pelo_systemd; then
        systemctl --user disable --now ilha.service || true
        # O painel do Plasma que a dock tirou volta (decisão 0009), e o efeito de minimizar do KWin que a
        # opção da Lâmpada Mágica trocou; sem nada guardado, não faz nada.
        "$prefixo/bin/ilha" --restaurar-painel || true
        # A Ilha carrega o script das janelas no KWin ao iniciar; aqui ele sai do KWin em uso.
        busctl --user call org.kde.KWin /Scripting org.kde.kwin.Scripting unloadScript s ilha-janelas-em-uso \
            >/dev/null 2>&1 || true
        devolver_notificacoes
    fi
    local arquivo dir
    while IFS= read -r arquivo || [ -n "$arquivo" ]; do
        # Só apaga o que está dentro do prefixo.
        case "$arquivo" in
            "$prefixo"/*) ;;
            *) continue ;;
        esac
        rm -f -- "$arquivo"
        # Remove as pastas que ficaram vazias, sem passar do prefixo.
        dir=$(dirname "$arquivo")
        while [ "$dir" != "$prefixo" ] && rmdir -- "$dir" 2>/dev/null; do
            dir=$(dirname "$dir")
        done
    done <"$manifesto"
    rm -f -- "$manifesto"
    dir=$(dirname "$manifesto")
    while [ "$dir" != "$prefixo" ] && rmdir -- "$dir" 2>/dev/null; do
        dir=$(dirname "$dir")
    done
    if prefixo_visto_pelo_systemd; then
        systemctl --user daemon-reload || true
    fi
    t "A Ilha foi removida de $prefixo." "Ilha was removed from $prefixo."
    echo
}

case "$acao" in
    dependencias) conferir_dependencias ;;
    instalar)
        conferir_dependencias
        instalar
        ;;
    desinstalar) desinstalar ;;
esac
