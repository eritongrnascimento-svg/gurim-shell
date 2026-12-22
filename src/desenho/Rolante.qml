// Um texto de uma linha que, mais largo que o seu espaço e com `rolando`, rola até o fim e
// volta (mod: o título rolando, MediaTitleScrolls, e os textos longos do painel de mídia,
// DrawScrolling); sem rolar, termina em reticências. A largura natural é a do texto inteiro.
import QtQuick

Item {
    id: rolante

    property alias text: texto.text
    property alias color: texto.color
    property alias font: texto.font
    property bool rolando: false
    readonly property bool rola: rolando && texto.implicitWidth > width + 1

    implicitWidth: Math.ceil(texto.implicitWidth)
    implicitHeight: texto.implicitHeight
    clip: true

    Text {
        id: texto
        objectName: "textoRolante"
        width: rolante.rola ? implicitWidth : rolante.width
        height: rolante.height
        verticalAlignment: Text.AlignVCenter
        elide: rolante.rola ? Text.ElideNone : Text.ElideRight
    }

    // Parado um instante em cada ponta; 30 pixels por segundo.
    SequentialAnimation {
        running: rolante.rola && rolante.visible
        loops: Animation.Infinite
        onRunningChanged: if (!running) texto.x = 0
        PauseAnimation { duration: 1500 }
        NumberAnimation {
            target: texto
            property: "x"
            to: rolante.width - texto.implicitWidth
            duration: Math.max(0, texto.implicitWidth - rolante.width) / 30 * 1000
        }
        PauseAnimation { duration: 1500 }
        NumberAnimation { target: texto; property: "x"; to: 0; duration: 300 }
    }
}
