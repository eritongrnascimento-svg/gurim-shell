// A chave das Configurações: 36 × 20, trilho de cinza a azul, botão branco.
// Medidas e cores de ControlPanel::DrawToggle no mod (linhas 83616 e 84862).
// Não guarda o valor: mostra `ligada` e avisa o clique com `alternada`.
import QtQuick
import "gurim.js" as Gurim

Rectangle {
    id: chave

    property bool ligada: false
    property string nome
    // O trilho ligado: o azul das Configurações; na Central, a cor de destaque.
    property color destaque: Gurim.destaque()

    signal alternada()

    width: 36
    height: 20
    radius: height / 2
    color: ligada ? destaque : Gurim.veu(0.22)

    activeFocusOnTab: true
    Accessible.role: Accessible.CheckBox
    Accessible.name: nome
    Accessible.checkable: true
    Accessible.checked: ligada
    Accessible.onToggleAction: chave.alternada()
    Accessible.onPressAction: chave.alternada()
    Keys.onSpacePressed: chave.alternada()

    Rectangle {
        // Raio do botão: o do trilho menos 2.
        width: 16
        height: 16
        radius: Gurim.raio(8, width, height)
        x: chave.ligada ? chave.width - width - 2 : 2
        y: 2
        color: "white"
    }

    // Foco pelo teclado.
    Rectangle {
        anchors.fill: parent
        anchors.margins: -3
        radius: height / 2
        color: "transparent"
        border.color: Gurim.tinta()
        border.width: 1
        visible: chave.activeFocus
    }

    MouseArea {
        anchors.fill: parent
        onClicked: chave.alternada()
    }
}
