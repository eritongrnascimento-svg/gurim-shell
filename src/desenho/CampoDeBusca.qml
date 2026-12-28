// O campo de busca das Configurações: 32 px de altura, com o botão de limpar.
import QtQuick
import "gurim.js" as Gurim

Rectangle {
    id: campo

    property alias texto: entrada.text

    height: 32
    radius: Gurim.raio(6, width, height)
    color: Gurim.veu(0.07)
    border.color: entrada.activeFocus ? Gurim.destaque() : Gurim.veu(0.08)
    border.width: 1

    Texto { id: modeloDeTexto; visible: false }

    Texto {
        anchors.fill: entrada
        verticalAlignment: Text.AlignVCenter
        text: qsTr("Buscar")
        opacity: 0.75
        visible: entrada.text.length === 0
    }

    TextInput {
        id: entrada
        objectName: "entradaDaBusca"
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.rightMargin: 32
        verticalAlignment: TextInput.AlignVCenter
        clip: true
        color: Gurim.tinta()
        selectionColor: Gurim.destaque()
        font: modeloDeTexto.font
        activeFocusOnTab: true
        Accessible.role: Accessible.EditableText
        Accessible.name: qsTr("Buscar")
        Accessible.searchEdit: true
        Keys.onEscapePressed: entrada.text = ""
        // Gurim OS: o cursor de texto sobre o campo (o clique segue para o campo).
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.NoButton
            cursorShape: Qt.IBeamCursor
        }
    }

    Texto {
        objectName: "limparBusca"
        anchors.right: parent.right
        width: 32
        height: parent.height
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        text: "×"
        font.pixelSize: 16
        opacity: 0.75
        visible: entrada.text.length > 0

        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Limpar a busca")
        Accessible.onPressAction: entrada.text = ""

        MouseArea {
            anchors.fill: parent
            onClicked: entrada.text = ""
        }
    }
}
