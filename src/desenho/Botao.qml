// Botão em pílula das Configurações; o principal em azul (mod: DrawButton, 86158).
import QtQuick
import "gurim.js" as Gurim

Rectangle {
    id: botao

    property string texto
    property bool principal: false

    signal acionado()

    height: 32
    radius: Gurim.raio(16, width, height)
    color: principal ? Gurim.destaque() : Gurim.veu(area.containsMouse ? 0.18 : 0.1)

    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: texto
    Accessible.onPressAction: botao.acionado()
    Keys.onSpacePressed: botao.acionado()
    Keys.onReturnPressed: botao.acionado()

    Texto {
        anchors.centerIn: parent
        text: botao.texto
        color: botao.principal ? Gurim.sobre(Gurim.destaque()) : Gurim.tinta()
    }
    // Foco pelo teclado.
    Rectangle {
        anchors.fill: parent
        anchors.margins: -3
        radius: height / 2
        color: "transparent"
        border.color: Gurim.tinta()
        border.width: 1
        visible: botao.activeFocus
    }
    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        onClicked: botao.acionado()
    }
}
