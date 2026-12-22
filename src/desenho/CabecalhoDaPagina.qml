// O cabeçalho de uma página da Central de controle ou de uma vista do som: a seta de volta,
// o título e, nos rádios, a chave (mod: ControlPanel::DrawHeader, 83680).
import QtQuick
import "gurim.js" as Gurim

Item {
    id: cabecalho

    property string titulo
    property bool comChave: false
    property bool ligada: false
    property color cor: "white"
    property color destaque: "#0A85FF"
    signal voltou()
    signal alternada()
    // Um toque em um controle (o painel aberto pelo mouse parado passa a ficar aberto).
    signal tocado()

    height: 36

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    Rectangle {
        objectName: "volta"
        width: 36
        height: 36
        radius: Gurim.raio(18, width, height)
        color: Qt.alpha(cabecalho.cor, sobAVolta.hovered ? 0.14 : 0)

        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Voltar")
        Accessible.onPressAction: cabecalho.voltou()

        Icone {
            anchors.centerIn: parent
            nome: "back"
            cor: cabecalho.cor
            tamanho: 16
        }
        HoverHandler {
            id: sobAVolta
        }
        MouseArea {
            anchors.fill: parent
            onPressed: cabecalho.tocado()
            onClicked: cabecalho.voltou()
        }
    }
    Text {
        objectName: "tituloDaPagina"
        x: 40
        width: parent.width - x - (cabecalho.comChave ? 48 : 0)
        height: parent.height
        text: cabecalho.titulo
        color: cabecalho.cor
        font.family: inter.font.family
        font.pixelSize: 14
        font.weight: Font.DemiBold
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    Chave {
        objectName: "chave"
        visible: cabecalho.comChave
        anchors.right: parent.right
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        ligada: cabecalho.ligada
        nome: cabecalho.titulo
        destaque: cabecalho.destaque
        onAlternada: {
            cabecalho.tocado()
            cabecalho.alternada()
        }
    }
}
