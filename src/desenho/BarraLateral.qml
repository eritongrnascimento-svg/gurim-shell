// A barra lateral das Configurações: uma aba por assunto, a selecionada com fundo
// #212121 e barra azul à esquerda. Abas de 34 px com 2 px entre elas, a partir de
// `topo`; a lista rola quando não cabe. Com 60 px de largura vira uma coluna só de ícones.
import QtQuick
import "gurim.js" as Gurim

Item {
    id: barra

    property var abas: [] // [{id, title}], na ordem
    property int atual: 0
    property int topo: 16

    signal escolhida(int indice)

    readonly property bool soIcones: width <= 60

    Flickable {
        anchors.fill: parent
        anchors.topMargin: barra.topo
        contentHeight: coluna.height + 16
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        Column {
            id: coluna
            x: 8
            width: barra.width - 12
            spacing: 2

            Repeater {
                model: barra.abas

                Rectangle {
                    id: aba

                    required property int index
                    required property var modelData
                    readonly property bool selecionada: index === barra.atual

                    objectName: "aba" + index
                    width: coluna.width
                    height: 34
                    radius: Gurim.raio(6, width, height)
                    color: selecionada ? Gurim.veu(0.14) : "transparent"

                    activeFocusOnTab: true
                    Accessible.role: Accessible.PageTab
                    Accessible.name: modelData.title
                    Accessible.onPressAction: barra.escolhida(index)
                    Keys.onSpacePressed: barra.escolhida(index)
                    Keys.onReturnPressed: barra.escolhida(index)

                    Rectangle {
                        visible: aba.selecionada
                        width: 3
                        height: 16
                        radius: 1.5
                        anchors.verticalCenter: parent.verticalCenter
                        color: Gurim.destaque()
                    }

                    Icone {
                        id: icone
                        x: barra.soIcones ? Math.round((parent.width - width) / 2) : 12
                        anchors.verticalCenter: parent.verticalCenter
                        tamanho: 16
                        nome: aba.modelData.glyph || ""
                        cor: aba.activeFocus ? Gurim.legivel(Gurim.destaque()) : Gurim.tinta()
                    }

                    Texto {
                        objectName: "rotuloDaAba" + aba.index
                        visible: !barra.soIcones
                        anchors.left: icone.right
                        anchors.leftMargin: 10
                        anchors.right: parent.right
                        anchors.rightMargin: 8
                        anchors.verticalCenter: parent.verticalCenter
                        text: aba.modelData.title
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: barra.escolhida(aba.index)
                    }
                }
            }
        }
    }
}
