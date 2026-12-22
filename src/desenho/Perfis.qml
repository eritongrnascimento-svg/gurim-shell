// O painel do botão de perfis (mod: ProfilesPanel, 49695): os perfis, o em uso marcado; um
// clique aplica e fecha. Abaixo, "Salvar as configurações atuais" (até 10) e "Gerenciar
// perfis", que abre as Configurações. Medidas do mod: 236 de largura, linhas de 36, espaço 6.
import QtQuick
import "gurim.js" as Gurim

Item {
    id: perfis

    // IslandModel: profileNames, activeProfile, canAddProfile e os pedidos.
    required property QtObject dados
    property color cor: "white"
    signal tocado()
    signal gerenciar()

    readonly property int linha: 36
    implicitWidth: 236 - 2 * 6
    implicitHeight: coluna.height

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    component Linha: Rectangle {
        id: botao
        property string texto
        property string icone
        property bool marcada: false
        signal clicado()
        width: perfis.width
        height: perfis.linha
        radius: Gurim.raio(8, width, height)
        color: toque.containsMouse ? Qt.rgba(1, 1, 1, 0.08) : "transparent"
        Accessible.role: Accessible.Button
        Accessible.name: texto
        Accessible.onPressAction: botao.clicado()
        Icone {
            x: 10
            anchors.verticalCenter: parent.verticalCenter
            nome: botao.icone
            cor: perfis.cor
            tamanho: 15
        }
        Text {
            x: 34
            width: parent.width - x - 10
            anchors.verticalCenter: parent.verticalCenter
            text: botao.texto
            color: perfis.cor
            font.family: inter.font.family
            font.pixelSize: 13
            font.weight: botao.marcada ? Font.DemiBold : Font.Normal
            elide: Text.ElideRight
        }
        MouseArea {
            id: toque
            anchors.fill: parent
            hoverEnabled: true
            onClicked: {
                perfis.tocado()
                botao.clicado()
            }
        }
    }

    Column {
        id: coluna
        width: perfis.width

        Repeater {
            model: perfis.dados.profileNames
            Linha {
                required property string modelData
                required property int index
                objectName: "perfil:" + index
                texto: modelData
                icone: index === perfis.dados.activeProfile ? "check" : "profiles"
                marcada: index === perfis.dados.activeProfile
                onClicado: perfis.dados.chooseProfile(index)
            }
        }
        Text {
            visible: perfis.dados.profileNames.length === 0
            width: perfis.width
            height: perfis.linha
            leftPadding: 10
            verticalAlignment: Text.AlignVCenter
            text: qsTr("Nenhum perfil ainda")
            color: Qt.rgba(perfis.cor.r, perfis.cor.g, perfis.cor.b, 0.55)
            font.family: inter.font.family
            font.pixelSize: 13
        }
        Item {
            width: perfis.width
            height: 9
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width
                height: 1
                color: Qt.rgba(perfis.cor.r, perfis.cor.g, perfis.cor.b, 0.12)
            }
        }
        Linha {
            objectName: "salvarPerfil"
            visible: perfis.dados.canAddProfile
            texto: qsTr("Salvar as configurações atuais")
            icone: "add"
            onClicado: perfis.dados.addProfile()
        }
        Linha {
            objectName: "gerenciarPerfis"
            texto: qsTr("Gerenciar perfis")
            icone: "settings"
            onClicado: perfis.gerenciar()
        }
    }
}
