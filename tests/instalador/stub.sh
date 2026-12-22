#!/usr/bin/env bash
# Substituto de sudo, systemctl e dos gerenciadores de pacotes nos testes do
# instalador. Registra cada chamada em $STUB_LOG e nunca toca o sistema.
#   STUB_INSTALADOS      "*" ou a lista dos pacotes instalados
#   STUB_INDISPONIVEIS   pacotes que não existem nos repositórios
#   STUB_VERSAO          versão informada para os pacotes
#   STUB_VERSAO_KF       versão informada para o pacote do CoreAddons
#   STUB_NOTIFICACOES_DONO  "sim": o nome org.freedesktop.Notifications tem dono (padrão: não)
#   STUB_PLASMASHELL     "nao": o plasmashell não está no barramento (padrão: sim)
#   STUB_BANDEJA         resposta do script da bandeja: "ja" (padrão), "posto", "sem-bandeja" ou "falha" (erro)
#   STUB_UNIDADE_ATIVA  "nao": plasma-plasmashell.service não está ativa (padrão: sim)
nome=$(basename "$0")
echo "$nome $*" >>"$STUB_LOG"
pacote="${*: -1}"

instalado() {
    [ "$STUB_INSTALADOS" = "*" ] || [[ " $STUB_INSTALADOS " == *" $pacote "* ]]
}
disponivel() {
    [[ " ${STUB_INDISPONIVEIS:-} " != *" $pacote "* ]]
}
versao() {
    case "$pacote" in
        *coreaddons*) echo "${STUB_VERSAO_KF:-$STUB_VERSAO}" ;;
        *) echo "$STUB_VERSAO" ;;
    esac
}

case "$nome" in
    pacman)
        case "$1" in
            -Q) instalado && echo "$pacote $(versao)-1.1" ;;
            -Si) disponivel ;;
            *) exit 1 ;;
        esac
        ;;
    rpm)
        # O pkg-config do Fedora pergunta a arquitetura ao rpm de verdade (rpm --eval); sem ela o cmake não acha nada.
        [ "$1" != --eval ] || { [ ! -x /usr/bin/rpm ] || exec /usr/bin/rpm "$@"; exit 0; }
        instalado || exit 1
        if [ "$2" = "--qf" ]; then printf '%s' "$(versao)"; else echo "$pacote-$(versao)-1"; fi
        ;;
    dpkg-query)
        instalado || exit 1
        case "$3" in
            *Status*) printf 'install ok installed' ;;
            *) printf '1:%s+dfsg-2' "$(versao)" ;;
        esac
        ;;
    dnf | zypper | apt-cache) disponivel ;;
    systemctl)
        [[ "$*" != *is-active* ]] || [ "${STUB_UNIDADE_ATIVA:-sim}" = sim ]
        ;;
    busctl)
        case "$*" in
            *"NameHasOwner s org.freedesktop.Notifications"*) [ "${STUB_NOTIFICACOES_DONO:-nao}" = sim ] && echo "b true" || echo "b false" ;;
            *"org.kde.PlasmaShell evaluateScript"*)
                [ "${STUB_BANDEJA:-ja}" != falha ] || exit 1
                printf 's "%s\\n"\n' "${STUB_BANDEJA:-ja}"
                ;;
            *"NameHasOwner s org.kde.plasmashell"*) [ "${STUB_PLASMASHELL:-sim}" = sim ] && echo "b true" || echo "b false" ;;
        esac
        ;;
    sudo | apt-get | kquitapp6 | kstart) exit 0 ;;
esac
