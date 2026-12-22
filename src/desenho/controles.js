// O nome e o ícone de cada controle da Central (mod: kControls, 40448), pela chave que o mod
// guarda em "controls": na Central, nas fichas do modo "Editar", na pílula e na prévia.
.pragma library

function lista() {
    return {
        "network": [qsTr("Wi-Fi / rede"), "wifi"],
        "bluetooth": ["Bluetooth", "bluetooth"],
        "dnd": [qsTr("Não incomodar"), "moon"],
        "nightLight": [qsTr("Luz noturna"), "night-light"],
        "hotspot": [qsTr("Hotspot móvel"), "hotspot"],
        "airplane": [qsTr("Modo avião"), "airplane"],
        "project": [qsTr("Projetar"), "project"],
        "cast": [qsTr("Transmitir"), "cast"],
        "captions": [qsTr("Legendas"), "captions"],
        "accessibility": [qsTr("Acessibilidade"), "accessibility"],
        "darkMode": [qsTr("Modo escuro"), "dark-mode"],
        "screenshot": [qsTr("Captura de tela"), "screenshot"],
        "lock": [qsTr("Bloquear"), "lock"],
        "emoji": [qsTr("Emojis"), "emoji"],
        "clipboard": [qsTr("Área de transferência"), "clipboard"],
        "taskManager": [qsTr("Monitor do sistema"), "task-manager"],
        "calculator": [qsTr("Calculadora"), "calculator"],
        "explorer": [qsTr("Gerenciador de arquivos"), "explorer"],
        "showDesktop": [qsTr("Mostrar área de trabalho"), "desktop"],
        "onScreenKeyboard": [qsTr("Teclado virtual"), "keyboard"],
        "touchKeyboard": [qsTr("Teclado touch"), "touch-keyboard"],
        "windowsSettings": [qsTr("Configurações do sistema"), "settings"],
        "winXMenu": [qsTr("Menu Win+X"), "more"],
        "microphone": [qsTr("Microfone"), "microphone"],
        "weather": [qsTr("Clima"), "weather"],
        "profiles": [qsTr("Perfis"), "profiles"],
        "nextEvent": [qsTr("Próximo evento"), "timer"],
        "timer": [qsTr("Timer"), "timer"],
        "stopwatch": [qsTr("Cronômetro"), "timer"],
        "pomodoro": [qsTr("Pomodoro"), "timer"],
        "alarms": [qsTr("Alarmes"), "clock"],
        "trayIcons": [qsTr("Ícones dos outros apps"), "more"],
        "komorebi": [qsTr("Mosaico do KWin"), "komorebi"],
        "komorebiLayout": [qsTr("Layout do mosaico"), "komorebi-layout"],
        "notes": [qsTr("Anotações"), "notes"],
        "folders": [qsTr("Pastas e locais"), "folders"],
        "wallpaper": [qsTr("Papel de parede"), "wallpaper"],
        "recycleBin": [qsTr("Lixeira"), "recycle-bin"],
        "keyboardLanguage": [qsTr("Idioma do teclado"), "keyboard-language"],
        "privacy": [qsTr("Privacidade"), "privacy"],
        "usage": [qsTr("Uso de CPU, RAM e VRAM"), "task-manager"],
        "drives": [qsTr("Pendrives"), "drives"],
        "desktops": [qsTr("Áreas de trabalho virtuais"), "desktops"],
        "worldClocks": [qsTr("Relógios mundiais"), "world-clocks"],
        "tasks": [qsTr("Tarefas"), "tasks"],
        "updates": [qsTr("Atualizações"), "updates"],
        "shortcuts": [qsTr("Atalhos"), "keyboard"],
        "notifications": [qsTr("Notificações"), "bell"],
        "calendar": [qsTr("Calendário"), "calendar"],
        "media": [qsTr("O que está tocando"), "music"],
        "power": [qsTr("Botão de desligar"), "power"],
        "display": [qsTr("Brilho da tela"), "brightness"],
        "sound": [qsTr("Som"), "volume"],
        "battery": [qsTr("Bateria"), "battery-8"],
        "powermode": [qsTr("Energia"), "power-mode"]
    }
}
const controles = lista()

function nome(chave) { return (controles[chave] ?? ["", ""])[0] }
function icone(chave) { return (controles[chave] ?? ["", "more"])[1] }
