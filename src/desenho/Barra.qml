// O controle deslizante do mod (DrawSlider, 83494): uma cápsula cheia até o botão redondo.
// Com `comIcone`, o desenho fica na ponta esquerda: o do volume no `nivel`, ou o ícone
// `icone`; o clique nele é `iconeClicado`. Usado no som e no brilho.
import QtQuick

Item {
    id: barra

    property real valor: 0
    property bool comIcone: false
    property int nivel: 0
    property string icone
    property color cor: "white"
    property color fundo: "black"
    // Com "luz e sombra" (LookModel.glassLightOn; mod: DrawThinSlider, 83527): uma linha fina como a do macOS 27,
    // com o ícone na frente (crescendo com o nível, o sol girando) e um maior no fim; os dois saltam um
    // instante quando o nível muda. O nível vai pelo trilho (SliderTrack, 29282), o mesmo para o mouse.
    property bool luz: false
    property bool rodaHabilitada: false
    property real passoDaRoda: 0.05
    signal mudado(real valor)
    signal iconeClicado()
    // Um toque nela: o painel aberto pelo mouse parado passa a ficar aberto.
    signal tocado()

    readonly property real botao: height
    readonly property real larguraDoIcone: comIcone ? Math.round(height * 1.2) : 0
    // Arrastando, a barra fica onde o mouse está: o valor que o sistema devolve chega atrasado
    // (o brilho por DDC/CI) e a puxaria para trás (issue 44).
    property real arrastado: 0
    readonly property real mostrado: toque.pressed && !toque.comecouNoIcone ? arrastado : valor
    readonly property real fim: botao + (width - botao) * Math.max(0, Math.min(mostrado, 1))
    readonly property bool comIcones: comIcone
    // O trilho da linha fina: do meio do botão de cada ponta (h/2), ou com ícones h × 1,25 e sem, h × 0,3.
    readonly property real folga: !luz ? height / 2 : comIcones ? height * 1.25 : height * 0.3
    readonly property real de: folga
    readonly property real ate: Math.max(folga + 1, width - folga)
    readonly property real espessura: Math.max(4, Math.round(height * 0.22))
    readonly property real preenchido: de + (ate - de) * Math.max(0, Math.min(mostrado, 1))
    readonly property bool texto_escuro: cor.r + cor.g + cor.b < 1.5
    // O salto dos ícones quando o nível muda (mod: exp(-t × 7), 83589).
    property real pulso: 0
    property real ultimo: valor
    onValorChanged: if (luz && Math.abs(valor - ultimo) > 0.001) {
        ultimo = valor
        pulsa.restart()
    }
    NumberAnimation on pulso {
        id: pulsa
        running: false
        from: 1
        to: 0
        duration: 600
        // shortcut: OutExpo em 0,6 s, uma curva parecida com a exp(-t × 7) do mod; trocar pela exata se alguém notar.
        easing.type: Easing.OutExpo
    }
    readonly property bool sol: icone === "brightness"
    Accessible.role: Accessible.Slider
    Accessible.onIncreaseAction: mudado(Math.min(1, valor + 0.02))
    Accessible.onDecreaseAction: mudado(Math.max(0, valor - 0.02))

    Rectangle {
        visible: !barra.luz
        anchors.fill: parent
        radius: height / 2
        color: Qt.alpha(barra.cor, 0.16)
    }
    Rectangle {
        visible: !barra.luz
        width: barra.fim
        height: parent.height
        radius: height / 2
        color: Qt.alpha(barra.cor, 0.92)
    }
    // A linha fina e o quanto dela está cheio (branco; escuro sobre o vidro claro).
    Rectangle {
        visible: barra.luz
        x: barra.de
        width: barra.ate - barra.de
        height: barra.espessura
        anchors.verticalCenter: parent.verticalCenter
        radius: height / 2
        color: Qt.alpha(barra.cor, 0.2)
    }
    Rectangle {
        visible: barra.luz && barra.mostrado > 0.001
        x: barra.de
        width: Math.max(barra.preenchido - barra.de, barra.espessura)
        height: barra.espessura
        anchors.verticalCenter: parent.verticalCenter
        radius: height / 2
        color: barra.texto_escuro ? Qt.alpha(barra.cor, 0.85) : Qt.rgba(1, 1, 1, 0.96)
    }
    // Na frente, menor com pouco e crescendo com o nível; no fim, o mais que ele chega, aceso perto dele.
    Icone {
        visible: barra.luz && barra.comIcone && barra.icone !== ""
        x: Math.round((barra.height * 1.25 - width) / 2)
        anchors.verticalCenter: parent.verticalCenter
        nome: barra.icone
        cor: Qt.alpha(barra.cor, toque.noIcone ? 0.98 : 0.85)
        tamanho: 15
        scale: (0.8 + 0.22 * barra.mostrado) * (1 + 0.16 * barra.pulso)
        rotation: barra.sol ? barra.mostrado * 90 : 0
    }
    IconeDeVolume {
        visible: barra.luz && barra.comIcone && barra.icone === ""
        x: Math.round((barra.height * 1.25 - width) / 2)
        anchors.verticalCenter: parent.verticalCenter
        nivel: barra.nivel
        cor: Qt.alpha(barra.cor, toque.noIcone ? 0.98 : 0.85)
        tamanho: 15
        scale: (0.8 + 0.22 * barra.mostrado) * (1 + 0.16 * barra.pulso)
    }
    Icone {
        visible: barra.luz && barra.comIcone && barra.icone !== ""
        x: barra.width - barra.height * 1.25 + Math.round((barra.height * 1.25 - width) / 2)
        anchors.verticalCenter: parent.verticalCenter
        nome: barra.icone
        cor: Qt.alpha(barra.cor, 0.4 + 0.5 * barra.mostrado)
        tamanho: 15
        scale: 1.12 * (1 + 0.08 * barra.pulso * barra.mostrado)
    }
    IconeDeVolume {
        visible: barra.luz && barra.comIcone && barra.icone === ""
        x: barra.width - barra.height * 1.25 + Math.round((barra.height * 1.25 - width) / 2)
        anchors.verticalCenter: parent.verticalCenter
        nivel: 3
        cor: Qt.alpha(barra.cor, 0.4 + 0.5 * barra.mostrado)
        tamanho: 15
        scale: 1.12 * (1 + 0.08 * barra.pulso * barra.mostrado)
    }
    Rectangle {
        visible: !barra.luz
        x: barra.fim - barra.botao + 1
        y: 1
        width: barra.botao - 2
        height: width
        radius: width / 2
        color: "white"
    }
    IconeDeVolume {
        visible: !barra.luz && barra.comIcone && barra.icone === ""
        x: Math.round((barra.larguraDoIcone - width) / 2)
        anchors.verticalCenter: parent.verticalCenter
        nivel: barra.nivel
        cor: Qt.alpha(barra.fundo, toque.noIcone ? 0.95 : 0.7)
        tamanho: 15
    }
    Icone {
        visible: !barra.luz && barra.comIcone && barra.icone !== ""
        x: Math.round((barra.larguraDoIcone - width) / 2)
        anchors.verticalCenter: parent.verticalCenter
        nome: barra.icone
        cor: Qt.alpha(barra.fundo, 0.7)
        tamanho: 15
    }
    MouseArea {
        id: toque
        anchors.fill: parent
        hoverEnabled: true
        readonly property bool noIcone: containsMouse && mouseX < barra.larguraDoIcone
        property bool comecouNoIcone: false
        function levar(x) {
            barra.arrastado = barra.luz ? Math.max(0, Math.min((x - barra.de) / (barra.ate - barra.de), 1))
                                        : Math.max(0, Math.min((x - barra.botao / 2) / (barra.width - barra.botao), 1))
            barra.mudado(barra.arrastado)
        }
        onPressed: (mouse) => {
            barra.tocado()
            comecouNoIcone = mouse.x < barra.larguraDoIcone && barra.icone === ""
            if (!comecouNoIcone)
                levar(mouse.x)
        }
        onPositionChanged: (mouse) => {
            if (pressed && !comecouNoIcone)
                levar(mouse.x)
        }
        onClicked: {
            if (comecouNoIcone)
                barra.iconeClicado()
        }
        onWheel: (roda) => {
            if (!barra.rodaHabilitada)
                return
            const delta = roda.angleDelta.y !== 0 ? roda.angleDelta.y / 120 : roda.pixelDelta.y / 40
            if (delta !== 0) {
                barra.tocado()
                barra.mudado(Math.max(0, Math.min(1, barra.valor + delta * barra.passoDaRoda)))
                roda.accepted = true
            }
        }
    }
}
