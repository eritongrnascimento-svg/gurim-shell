#!/usr/bin/env bash
# Testa instalar.sh sem tocar a máquina: pasta pessoal temporária, e sudo,
# systemctl e gerenciadores de pacotes trocados por tests/instalador/stub.sh.
# Uso: teste_instalador.sh <raiz do projeto> <pasta de trabalho>
set -uo pipefail

raiz=$1
trabalho=$2
aqui="$raiz/tests/instalador"
falhas=0

rm -rf "${trabalho:?}/home" "${trabalho:?}/stubs"
mkdir -p "$trabalho/home" "$trabalho/stubs" "$trabalho/os"
stubs="pacman rpm dpkg-query dnf zypper apt-cache apt-get sudo systemctl busctl kquitapp6 kstart"
for nome in $stubs; do ln -s "$aqui/stub.sh" "$trabalho/stubs/$nome"; done

export PATH="$trabalho/stubs:$PATH"
export HOME="$trabalho/home"
export XDG_CONFIG_HOME="$HOME/.config" XDG_DATA_HOME="$HOME/.local/share"
export STUB_LOG="$trabalho/chamadas.log"
export ILHA_DIR_COMPILACAO="$trabalho/compilacao"
export ILHA_ESPERA_PLASMASHELL=0
# As mensagens em português; o inglês é conferido à parte, mais abaixo.
unset LC_ALL LC_MESSAGES
export LANG=pt_BR.UTF-8
# O binário instalado só roda fora da tela.
export QT_QPA_PLATFORM=offscreen

# Sem os substitutos na frente do PATH o teste mexeria no sistema: para aqui.
for nome in $stubs; do
    if [ "$(command -v "$nome")" != "$trabalho/stubs/$nome" ]; then
        echo "FALHA: $nome não está substituído; o teste não vai rodar." >&2
        exit 1
    fi
done

os_release() { # nome ID ID_LIKE
    printf 'ID=%s\nID_LIKE="%s"\n' "$2" "$3" >"$trabalho/os/$1"
    export ILHA_OS_RELEASE="$trabalho/os/$1"
}

# Roda o script; guarda a saída em $saida e o código em $codigo.
rodar() { # resposta, argumentos...
    local resposta=$1
    shift
    : >"$STUB_LOG"
    saida=$(printf '%s\n' "$resposta" | bash "$raiz/instalar.sh" "$@" 2>&1)
    codigo=$?
}

confere() { # descrição, comando...
    local descricao=$1
    shift
    if "$@"; then
        echo "ok: $descricao"
    else
        echo "FALHA: $descricao"
        echo "--- saída ---"
        echo "$saida"
        echo "--- chamadas ---"
        cat "$STUB_LOG"
        falhas=$((falhas + 1))
    fi
}
saida_tem() { grep -qF -- "$1" <<<"$saida"; }
sem_saida() { ! saida_tem "$1"; }
chamou() { grep -qxF -- "$1" "$STUB_LOG"; }
nao_chamou() { ! grep -q -- "^$1" "$STUB_LOG"; }
saiu_com_erro() { [ "$codigo" -ne 0 ]; }
saiu_bem() { [ "$codigo" -eq 0 ]; }

export STUB_VERSAO=6.12.1 STUB_VERSAO_KF=6.32.0 STUB_INDISPONIVEIS=""

# --- Dependências: uma distribuição por família, mais as derivadas ----------

todos() { # família -> todos os pacotes menos um
    case "$1" in
        arch) echo "qt6-base kcoreaddons qt6-declarative qt6-svg qt6-multimedia qt6-wayland extra-cmake-modules layer-shell-qt kconfig ki18n kglobalaccel networkmanager-qt pulseaudio-qt solid kcalendarcore kholidays geoclue kimageformats libheif kguiaddons kwindowsystem kio libpulse libpipewire qt6-imageformats qqc2-desktop-style libavif kio-extras qt6-tools pkgconf cmake gcc make" ;;
        fedora) echo "qt6-qtbase-devel kf6-kcoreaddons-devel qt6-qtdeclarative-devel qt6-qtsvg-devel qt6-qtmultimedia-devel qt6-qtwayland-devel extra-cmake-modules layer-shell-qt-devel kf6-kconfig-devel kf6-ki18n-devel kf6-kglobalaccel-devel kf6-networkmanager-qt-devel pulseaudio-qt-qt6-devel kf6-solid-devel kf6-kcalendarcore-devel kf6-kholidays-devel geoclue2 kf6-kimageformats libheif kf6-kguiaddons-devel kf6-kwindowsystem-devel kf6-kio-devel pipewire-devel pulseaudio-libs-devel qt6-qtimageformats kf6-qqc2-desktop-style kio-extras qt6-qttools-devel qt6-linguist cmake gcc-c++ make" ;;
        opensuse) echo "qt6-base-devel kf6-kcoreaddons-devel qt6-declarative-devel qt6-svg-devel qt6-multimedia-devel qt6-wayland-devel kf6-extra-cmake-modules layer-shell-qt6-devel kf6-kconfig-devel kf6-ki18n-devel kf6-kglobalaccel-devel kf6-networkmanager-qt-devel pulseaudio-qt6-devel kf6-solid-devel kf6-kcalendarcore-devel kf6-kholidays-devel geoclue2 kf6-kimageformats libheif1 kf6-kguiaddons-devel kf6-kwindowsystem-devel kf6-kio-devel libpulse-devel pipewire-devel qt6-imageformats kf6-qqc2-desktop-style kio-extras qt6-linguist-devel qt6-tools-linguist cmake gcc-c++ make" ;;
        debian) echo "qt6-base-dev libkf6coreaddons-dev qt6-declarative-dev qt6-svg-dev qt6-multimedia-dev qt6-wayland-dev extra-cmake-modules liblayershellqtinterface-dev libkf6config-dev libkf6i18n-dev libkf6globalaccel-dev libkf6networkmanagerqt-dev libkf6pulseaudioqt-dev libkf6solid-dev libkf6calendarcore-dev libkf6holidays-dev geoclue-2.0 kimageformat6-plugins libheif1 libheif-plugin-libde265 libkf6guiaddons-dev libkf6windowsystem-dev libkf6kio-dev libpulse-dev libpipewire-0.3-dev qt6-image-formats-plugins qml6-module-org-kde-desktop kio-extras qt6-tools-dev qt6-l10n-tools cmake g++ make" ;;
    esac
}

# distribuição | ID | ID_LIKE | família | pacote que falta | comando esperado
while IFS='|' read -r distro id id_like familia falta comando; do
    os_release "$distro" "$id" "$id_like"
    STUB_INSTALADOS=$(todos "$familia")
    export STUB_INSTALADOS

    rodar n --so-dependencias
    confere "$distro: lista o pacote que falta" saida_tem "  $falta"
    confere "$distro: sem confirmação, não usa sudo" nao_chamou sudo
    confere "$distro: sem confirmação, para com erro" saiu_com_erro

    rodar s --so-dependencias
    confere "$distro: mostra o comando antes de perguntar" saida_tem "Comando: sudo $comando $falta"
    confere "$distro: com confirmação, instala pelo gerenciador de pacotes" chamou "sudo $comando $falta"
done <<'EOF'
Arch|arch||arch|bluez-qt|pacman -S --needed
CachyOS|cachyos|arch|arch|bluez-qt|pacman -S --needed
Fedora|fedora||fedora|kf6-bluez-qt-devel|dnf install
openSUSE Tumbleweed|opensuse-tumbleweed|suse opensuse|opensuse|kf6-bluez-qt-devel|zypper install
Debian|debian||debian|libkf6bluezqt-dev|apt-get install
Ubuntu|ubuntu|debian|debian|libkf6bluezqt-dev|apt-get install
KDE neon|neon|ubuntu debian|debian|libkf6bluezqt-dev|apt-get install
EOF

os_release debian debian ""
STUB_INSTALADOS=$(todos debian)
rodar n --so-dependencias
confere "debian: mostra a atualização das listas antes de perguntar" saida_tem "Comando: sudo apt-get update"
rodar s --so-dependencias
confere "debian: atualiza as listas do apt antes de instalar" \
    test "$(grep '^sudo' "$STUB_LOG" | head -n1)" = "sudo apt-get update"

os_release arch arch ""
export STUB_INSTALADOS="*"
rodar "" --so-dependencias
confere "nada falta: não usa sudo" nao_chamou sudo
confere "nada falta: termina bem" saiu_bem

STUB_INSTALADOS="$(todos arch) bluez-qt"
STUB_INSTALADOS=${STUB_INSTALADOS/qt6-wayland /}
STUB_INDISPONIVEIS=qt6-wayland rodar "" --so-dependencias
confere "pacote Wayland do Qt fora dos repositórios: não é pedido" nao_chamou sudo
confere "pacote Wayland do Qt fora dos repositórios: termina bem" saiu_bem
rodar n --so-dependencias
confere "pacote Wayland do Qt nos repositórios e não instalado: é pedido" saida_tem "  qt6-wayland"

os_release gentoo gentoo ""
rodar "" --so-dependencias
confere "distribuição desconhecida: para com erro" saiu_com_erro
confere "distribuição desconhecida: diz quais são atendidas" saida_tem "KDE neon"
confere "distribuição desconhecida: não usa sudo" nao_chamou sudo

# --- Piso de versões ---------------------------------------------------------

export STUB_INSTALADOS="*"
for distro in arch fedora debian; do
    os_release "$distro" "$distro" ""
    STUB_VERSAO=6.9.2 rodar "" --so-dependencias
    confere "$distro, Qt antigo: para com erro" saiu_com_erro
    confere "$distro, Qt antigo: diz a versão encontrada" saida_tem "Qt 6.9.2 encontrado"
    confere "$distro, Qt antigo: diz a mínima" saida_tem "Qt 6.10 ou mais novo"

    STUB_VERSAO_KF=6.23.0 rodar "" --so-dependencias
    confere "$distro, Frameworks antigo: para com erro" saiu_com_erro
    confere "$distro, Frameworks antigo: diz a encontrada e a mínima" \
        saida_tem "KDE Frameworks 6.23.0 encontrado; a Ilha precisa do KDE Frameworks 6.24 ou mais novo"

    STUB_VERSAO=6.10.0 STUB_VERSAO_KF=6.24.0 rodar "" --so-dependencias
    confere "$distro, exatamente no piso: aceita" saiu_bem
done

# --- Em inglês, fora de um sistema em português ------------------------------

os_release arch arch ""
STUB_INSTALADOS=$(todos arch)
LANG=C.UTF-8 rodar n --so-dependencias
confere "em inglês: lista o que falta" saida_tem "Missing packages:"
confere "em inglês: pergunta com y/N" saida_tem "Install them now with sudo? [y/N]"
LANG=C.UTF-8 rodar y --so-dependencias
confere "em inglês: y confirma" chamou "sudo pacman -S --needed bluez-qt"
STUB_INSTALADOS="*"
LANG=en_US.UTF-8 STUB_VERSAO=6.9.2 rodar "" --so-dependencias
confere "em inglês, Qt antigo: diz a encontrada e a mínima" saida_tem "Qt 6.9.2 found; Ilha needs Qt 6.10 or newer"

# --- Tarefas da compilação ----------------------------------------------------

# O cmake daqui só registra a chamada e para antes de instalar.
mkdir -p "$trabalho/stubs-cmake"
# shellcheck disable=SC2016 # as variáveis são do substituto, não daqui
printf '#!/bin/sh\necho "cmake $*" >>"$STUB_LOG"\n[ "$1" != --build ]\n' >"$trabalho/stubs-cmake/cmake"
# shellcheck disable=SC2016
printf '#!/bin/sh\necho "$STUB_NUCLEOS"\n' >"$trabalho/stubs-cmake/nproc"
chmod +x "$trabalho/stubs-cmake/cmake" "$trabalho/stubs-cmake/nproc"
os_release arch arch ""
PATH="$trabalho/stubs-cmake:$PATH" STUB_NUCLEOS=1 rodar ""
confere "compilar: uma tarefa por núcleo" grep -qE -- '^cmake --build .* --parallel 1( |$)' "$STUB_LOG"
PATH="$trabalho/stubs-cmake:$PATH" STUB_NUCLEOS=100000 rodar ""
confere "compilar: a memória limita as tarefas" grep -qE -- '^cmake --build .* --parallel [1-9][0-9]{0,3}( |$)' "$STUB_LOG"

# --- Instalar e desinstalar em uma pasta pessoal temporária -------------------

os_release arch arch ""
prefixo="$HOME/.local"
mkdir -p "$prefixo/bin" "$prefixo/share/systemd/user"
echo "não é da Ilha" >"$prefixo/bin/outro-programa"
echo "não é da Ilha" >"$prefixo/share/systemd/user/outro.service"

rodar ""
confere "instalar: termina bem" saiu_bem
confere "instalar: não usa sudo" nao_chamou sudo
confere "instalar: o executável está na pasta pessoal" test -x "$prefixo/bin/ilha"
confere "instalar: a unidade de início automático aponta para o executável" \
    grep -qxF "ExecStart=$prefixo/bin/ilha" "$prefixo/share/systemd/user/ilha.service"
confere "instalar: a unidade reinicia a Ilha se ela travar" \
    grep -qxF "Restart=on-failure" "$prefixo/share/systemd/user/ilha.service"
confere "instalar: o script do KWin está no prefixo" \
    test -f "$prefixo/share/kwin/scripts/ilha-janelas/contents/code/main.js" -a \
    -f "$prefixo/share/kwin/scripts/ilha-janelas/metadata.json"
confere "instalar: não mexe no KWin" nao_chamou busctl
confere "instalar: a unidade vem antes do plasmashell, sem ciclo de ordem" \
    grep -qxF "Before=plasma-plasmashell.service" "$prefixo/share/systemd/user/ilha.service"
confere "instalar: não reinicia o plasmashell" nao_chamou "systemctl --user restart"
confere "instalar: liga o início automático" chamou "systemctl --user enable --now ilha.service"
confere "instalar: a Ilha que já rodava reinicia, para ser a nova" chamou "systemctl --user try-restart ilha.service"
confere "instalar: nada foi escrito fora do prefixo" \
    test -z "$(find "$HOME" -mindepth 1 -not -path "$prefixo" -not -path "$prefixo/*" -print -quit)"

"$prefixo/bin/ilha" 2>/dev/null
confere "o executável instalado roda (e recusa a plataforma fora da tela)" test $? -eq 2

rodar "" --desinstalar
confere "desinstalar: termina bem" saiu_bem
confere "desinstalar: desliga o início automático" chamou "systemctl --user disable --now ilha.service"
confere "desinstalar: tira o script das janelas do KWin" \
    chamou "busctl --user call org.kde.KWin /Scripting org.kde.kwin.Scripting unloadScript s ilha-janelas-em-uso"
confere "desinstalar: o nome sem dono, reinicia o plasmashell depois de parar a Ilha" \
    chamou "systemctl --user restart plasma-plasmashell.service"
confere "desinstalar: confere a bandeja pelo script do plasmashell, antes do reinício" \
    test "$(grep -n -m1 'org.kde.PlasmaShell evaluateScript' "$STUB_LOG" | cut -d: -f1)" -lt "$(grep -n -m1 'restart plasma-plasmashell' "$STUB_LOG" | cut -d: -f1)"
confere "desinstalar: o script enviado é o instalado" grep -qF "org.kde.plasma.notifications" "$STUB_LOG"
confere "desinstalar: a bandeja em ordem, sem aviso" sem_saida "Aviso: não consegui conferir"
confere "desinstalar: o reinício vem depois de parar a Ilha" test "$(grep -n -m1 'disable --now ilha.service' "$STUB_LOG" | cut -d: -f1)" -lt "$(grep -n -m1 'restart plasma-plasmashell' "$STUB_LOG" | cut -d: -f1)"
confere "desinstalar: só sobraram os arquivos que não eram da Ilha" \
    test "$(cd "$prefixo" && find . -type f | sort | tr '\n' ' ')" = "./bin/outro-programa ./share/systemd/user/outro.service "
confere "desinstalar: não sobrou pasta vazia" test -z "$(find "$prefixo" -type d -empty -print -quit)"

rodar "" --desinstalar
confere "desinstalar de novo: avisa que não está instalada" saida_tem "não está instalada"
confere "desinstalar de novo: para com erro" saiu_com_erro

# Projeto movido ou copiado com a pasta build: o cache aponta para o caminho antigo.
sed -i -E 's#^(CMAKE_HOME_DIRECTORY|CMAKE_CACHEFILE_DIR):INTERNAL=.*#\1:INTERNAL=/outro/lugar#' \
    "$ILHA_DIR_COMPILACAO/CMakeCache.txt"
rodar ""
confere "instalar com o cache de outro caminho: termina bem" saiu_bem
rodar "" --desinstalar

# A devolução das notificações em cada situação: instala de novo e desinstala.
desinstala_com() { # variáveis do substituto...
    rodar "" >/dev/null
    env "$@" bash "$raiz/instalar.sh" --desinstalar >/dev/null 2>&1 </dev/null
}
: >"$STUB_LOG"
desinstala_com STUB_NOTIFICACOES_DONO=sim
confere "desinstalar com o nome já de alguém: não reinicia o plasmashell" nao_chamou "systemctl --user restart"
: >"$STUB_LOG"
desinstala_com STUB_PLASMASHELL=nao
confere "desinstalar sem plasmashell no barramento: não o reinicia" nao_chamou "systemctl --user restart"
confere "desinstalar sem plasmashell no barramento: não usa o kstart" nao_chamou kstart
: >"$STUB_LOG"
desinstala_com STUB_UNIDADE_ATIVA=nao
confere "desinstalar sem a unidade ativa: kquitapp6 e depois kstart" \
    test "$(grep -E '^(kquitapp6|kstart) ' "$STUB_LOG" | tr '\n' '|')" = "kquitapp6 plasmashell|kstart plasmashell|"
confere "desinstalar sem a unidade ativa: não usa o restart do systemd" nao_chamou "systemctl --user restart"

# O script da bandeja falhando, ou sem bandeja no painel: o reinício segue e o aviso diz o que fazer.
for situacao in falha sem-bandeja; do
    rodar "" >/dev/null
    STUB_BANDEJA=$situacao rodar "" --desinstalar
    confere "desinstalar com a bandeja '$situacao': termina bem" saiu_bem
    confere "desinstalar com a bandeja '$situacao': reinicia o plasmashell mesmo assim" chamou "systemctl --user restart plasma-plasmashell.service"
    confere "desinstalar com a bandeja '$situacao': manda recolocar à mão" saida_tem "recoloque-o à mão"
done
rodar "" >/dev/null
STUB_BANDEJA=posto rodar "" --desinstalar
confere "desinstalar com o miniaplicativo recolocado: sem aviso" sem_saida "Aviso: não consegui conferir"

rodar "" --prefixo "$trabalho/home/outro-prefixo"
confere "outro prefixo: instala" test -x "$trabalho/home/outro-prefixo/bin/ilha"
confere "outro prefixo: não liga o início automático" nao_chamou systemctl
rodar "" --prefixo "$trabalho/home/outro-prefixo" --desinstalar
confere "outro prefixo: não mexe no KWin" nao_chamou busctl
confere "outro prefixo: não reinicia o plasmashell" nao_chamou "systemctl --user restart"
confere "outro prefixo: desinstala tudo" test -z "$(find "$trabalho/home/outro-prefixo" -type f -print -quit)"

if [ "$falhas" -gt 0 ]; then
    echo "$falhas falha(s)"
    exit 1
fi
echo "instalador: tudo certo"
