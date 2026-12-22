// O menu de um aplicativo da bandeja (com.canonical.dbusmenu), desenhado pela ilha: uma
// linha por item, com a marca ou o rádio, esmaecida se desativada, e a seta de um submenu,
// que abre no lugar, com a volta no título. Linhas de 30 px, como as listas do painel.
import QtQuick
import Ilha
import "gurim.js" as Gurim

Column {
    id: menu

    required property QtObject dados // TrayModel
    property color cor: "white"
    signal tocado()

    width: 240

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    // O título: o nome do aplicativo, ou o do submenu com a seta de volta.
    Item {
        objectName: "tituloDoMenu"
        width: menu.width
        height: 30
        Accessible.role: menu.dados.menuDepth > 0 ? Accessible.Button : Accessible.StaticText
        Accessible.name: menu.dados.menuTitle
        Accessible.onPressAction: menu.dados.menuBack()
        Icone {
            id: volta
            visible: menu.dados.menuDepth > 0
            anchors.verticalCenter: parent.verticalCenter
            tamanho: 14
            cor: menu.cor
            nome: "back"
        }
        Text {
            x: volta.visible ? volta.width + 8 : 0
            width: parent.width - x
            anchors.verticalCenter: parent.verticalCenter
            color: menu.cor
            opacity: 0.6
            font.family: inter.font.family
            font.pixelSize: 12
            font.weight: Font.DemiBold
            elide: Text.ElideRight
            text: menu.dados.menuTitle
        }
        TapHandler {
            enabled: menu.dados.menuDepth > 0
            onTapped: {
                menu.tocado()
                menu.dados.menuBack()
            }
        }
    }

    Repeater {
        model: menu.dados.menu
        Item {
            id: linha
            required property var modelData
            objectName: modelData.separator ? "separadorDoMenu" : "linhaDoMenu"
            readonly property string rotulo: modelData.label
            width: menu.width
            height: modelData.separator ? 9 : 30
            Accessible.role: modelData.separator ? Accessible.Separator : Accessible.MenuItem
            Accessible.name: modelData.label
            Accessible.checkable: modelData.toggle !== 0
            Accessible.checked: modelData.checked
            Accessible.onPressAction: menu.dados.clickMenuEntry(modelData.id)

            Rectangle {
                visible: linha.modelData.separator
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width
                height: 1
                color: Qt.alpha(menu.cor, 0.15)
            }
            Rectangle {
                LuzDoCartao {}
                visible: !linha.modelData.separator && linha.modelData.enabled && sobOMouse.hovered
                anchors.fill: parent
                anchors.leftMargin: -6
                anchors.rightMargin: -6
                radius: Gurim.raio(6, width, height)
                color: Qt.alpha(menu.cor, 0.1)
            }
            Item {
                visible: !linha.modelData.separator
                anchors.fill: parent
                opacity: linha.modelData.enabled ? 1 : 0.35
                // A marca de um item que liga e desliga, ou o ponto do rádio.
                Icone {
                    objectName: "marcaDoMenu"
                    visible: linha.modelData.toggle === 1 && linha.modelData.checked
                    anchors.verticalCenter: parent.verticalCenter
                    tamanho: 14
                    cor: menu.cor
                    nome: "check"
                }
                Rectangle {
                    objectName: "radioDoMenu"
                    visible: linha.modelData.toggle === 2
                    anchors.verticalCenter: parent.verticalCenter
                    x: 2
                    width: 10
                    height: 10
                    radius: 5
                    color: linha.modelData.checked ? menu.cor : "transparent"
                    border.color: menu.cor
                    border.width: 1
                }
                Text {
                    x: 22
                    width: parent.width - x - (seta.visible ? seta.width + 4 : 0)
                    anchors.verticalCenter: parent.verticalCenter
                    color: menu.cor
                    font.family: inter.font.family
                    font.pixelSize: 13
                    elide: Text.ElideRight
                    text: linha.modelData.label
                }
                Icone {
                    id: seta
                    visible: linha.modelData.submenu
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    tamanho: 12
                    cor: menu.cor
                    nome: "chevron-right"
                }
            }
            HoverHandler {
                id: sobOMouse
            }
            TapHandler {
                onTapped: {
                    menu.tocado()
                    menu.dados.clickMenuEntry(linha.modelData.id)
                }
            }
        }
    }
}
