// O cartão da aba Monitores (mod: ControlPanel::LayoutMonitors, 84651-84830): onde a ilha
// aparece (três botões, cada um dizendo o que faz), as telas como um mapa do arranjo real
// (números grandes, as ilhas marcadas; um clique escolhe a tela da ilha principal) e, com uma
// ilha em cada tela, um cartão por ilha: as notificações e, nas outras, o perfil.
import QtQuick
import "gurim.js" as Gurim

Column {
    id: cartao

    required property QtObject monitores // Monitors, ou nada
    property QtObject perfis: null       // Profiles, para os nomes dos perfis
    readonly property int modo: monitores ? monitores.mode : 0
    readonly property var telas: monitores ? monitores.screens : []
    readonly property var cartoes: monitores ? monitores.cards : []

    spacing: 8
    topPadding: 4

    component Titulo: Texto {
        font.pixelSize: 14
        font.weight: Font.DemiBold
    }

    Titulo { text: qsTr("Onde a ilha aparece") }

    Row {
        spacing: 8
        Repeater {
            model: [[qsTr("Num monitor"), qsTr("A tela escolhida no mapa")],
                    [qsTr("Em todos os monitores"), qsTr("Cada tela tem a sua ilha")],
                    [qsTr("Segue o mouse"), qsTr("Vai para a tela onde está o mouse")]]
            Rectangle {
                id: botao
                required property int index
                required property var modelData
                readonly property bool inerte: index === 2 && cartao.monitores !== null && cartao.monitores.followMissing !== ""
                objectName: "modoDosMonitores" + index
                width: (cartao.width - 16) / 3
                height: 58
                radius: Gurim.raio(10, width, height)
                color: cartao.modo === index ? Gurim.destaque() : Gurim.veu(toque.containsMouse && !inerte ? 0.14 : 0.08)
                opacity: inerte ? 0.4 : 1
                Column {
                    anchors.verticalCenter: parent.verticalCenter
                    x: 10
                    width: parent.width - 20
                    spacing: 2
                    Texto { text: botao.modelData[0]; color: cartao.modo === index ? Gurim.sobre(Gurim.destaque()) : Gurim.tinta(); font.pixelSize: 13; font.weight: Font.DemiBold; width: parent.width; elide: Text.ElideRight }
                    Texto { text: botao.modelData[1]; font.pixelSize: 11; opacity: 0.85; color: cartao.modo === index ? Gurim.sobre(Gurim.destaque()) : Gurim.tinta(); width: parent.width; elide: Text.ElideRight }
                }
                MouseArea {
                    id: toque
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: if (!botao.inerte) cartao.monitores.setMode(botao.index)
                }
                Accessible.role: Accessible.RadioButton
                Accessible.name: modelData[0]
                Accessible.checked: cartao.modo === index
                Accessible.onPressAction: if (!inerte) cartao.monitores.setMode(index)
            }
        }
    }

    Titulo { text: qsTr("Telas") }

    // O arranjo cabe em 180 de altura, centrado (mod: a escala do mapa).
    Item {
        id: mapa
        objectName: "mapaDasTelas"
        width: cartao.width
        height: 180
        readonly property rect limites: {
            let l = Qt.rect(0, 0, 0, 0)
            for (let i = 0; i < cartao.telas.length; ++i) {
                const g = cartao.telas[i].geometry
                if (i === 0) { l = Qt.rect(g.x, g.y, g.width, g.height); continue }
                const x = Math.min(l.x, g.x), y = Math.min(l.y, g.y)
                l = Qt.rect(x, y, Math.max(l.x + l.width, g.x + g.width) - x, Math.max(l.y + l.height, g.y + g.height) - y)
            }
            return l
        }
        readonly property real escala: Math.min(width / Math.max(1, limites.width), height / Math.max(1, limites.height))
        readonly property real esquerda: (width - limites.width * escala) / 2
        readonly property real topo: (height - limites.height * escala) / 2

        Repeater {
            model: cartao.telas
            Rectangle {
                id: tela
                required property var modelData
                objectName: "tela:" + modelData.name
                readonly property bool comIlha: modelData.island !== ""
                x: mapa.esquerda + (modelData.geometry.x - mapa.limites.x) * mapa.escala + 3
                y: mapa.topo + (modelData.geometry.y - mapa.limites.y) * mapa.escala + 3
                width: modelData.geometry.width * mapa.escala - 6
                height: modelData.geometry.height * mapa.escala - 6
                radius: Gurim.raio(8, width, height)
                color: comIlha ? Qt.alpha(Gurim.destaque(), 0.35) : Gurim.veu(toqueNaTela.containsMouse ? 0.14 : 0.08)
                border.width: modelData.island === "Ilha principal" ? 2 : 0
                border.color: Gurim.destaque()
                Texto {
                    anchors.centerIn: parent
                    text: tela.modelData.number
                    font.pixelSize: Math.max(14, Math.min(48, tela.height * 0.4))
                    font.weight: Font.DemiBold
                }
                Texto {
                    objectName: "ilhaNaTela:" + tela.modelData.name
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 6
                    text: tela.modelData.island === "Ilha principal" ? qsTr("Ilha principal")
                        : tela.modelData.island === "Ilha" ? qsTr("Ilha") : ""
                    font.pixelSize: 11
                }
                MouseArea {
                    id: toqueNaTela
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: cartao.monitores.choose(tela.modelData.name)
                }
                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Monitor %1").arg(modelData.number)
                Accessible.onPressAction: cartao.monitores.choose(modelData.name)
            }
        }
    }

    Texto {
        objectName: "dicaDosMonitores"
        width: cartao.width
        wrapMode: Text.Wrap
        opacity: 0.75
        font.pixelSize: 12
        text: cartao.modo === 1 ? qsTr("Clique numa tela para pôr a ilha principal nela (avisos e bandeja).")
            : cartao.modo === 2 ? qsTr("A ilha segue o mouse entre as telas.")
            : qsTr("Clique numa tela para escolher onde a ilha aparece.")
    }
    Texto {
        objectName: "seguirIndisponivel"
        visible: text !== ""
        width: cartao.width
        wrapMode: Text.Wrap
        opacity: 0.75
        font.pixelSize: 12
        text: cartao.monitores ? cartao.monitores.followMissing : ""
    }

    Repeater {
        model: cartao.cartoes
        Rectangle {
            id: ilha
            required property var modelData
            objectName: "cartaoDaIlha:" + modelData.name
            width: cartao.width
            height: conteudo.height + 24
            radius: Gurim.raio(10, width, height)
            color: Gurim.veu(0.05)
            Column {
                id: conteudo
                x: 12
                y: 12
                width: parent.width - 24
                spacing: 8
                Texto {
                    text: ilha.modelData.title
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                }
                Item {
                    width: parent.width
                    height: 24
                    Texto {
                        anchors.verticalCenter: parent.verticalCenter
                        text: qsTr("Mostra as notificações")
                        font.pixelSize: 13
                    }
                    Chave {
                        objectName: "notificacoesDaIlha:" + ilha.modelData.name
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        nome: qsTr("Mostra as notificações")
                        ligada: ilha.modelData.notifies
                        onAlternada: cartao.monitores.setNotifies(ilha.modelData.name, !ligada)
                    }
                }
                Texto {
                    visible: !ilha.modelData.main
                    text: qsTr("A aparência dela (perfil):")
                    font.pixelSize: 12
                    opacity: 0.75
                }
                Flow {
                    visible: !ilha.modelData.main
                    width: parent.width
                    spacing: 6
                    Repeater {
                        model: [{id: -1, name: qsTr("Igual à principal")}].concat(cartao.perfis ? cartao.perfis.list : [])
                        Rectangle {
                            id: ficha
                            required property var modelData
                            readonly property bool ligada: ficha.modelData.id === ilha.modelData.profile
                            objectName: "perfilDaIlha:" + ilha.modelData.name + ":" + modelData.id
                            width: nomeDoPerfil.implicitWidth + 20
                            height: 26
                            radius: Gurim.raio(13, width, height)
                            color: ligada ? Gurim.destaque() : Gurim.veu(toqueNoPerfil.containsMouse ? 0.14 : 0.08)
                            Texto {
                                id: nomeDoPerfil
                                anchors.centerIn: parent
                                text: ficha.modelData.name
                                color: ficha.ligada ? Gurim.sobre(Gurim.destaque()) : Gurim.tinta()
                                font.pixelSize: 12
                            }
                            MouseArea {
                                id: toqueNoPerfil
                                anchors.fill: parent
                                hoverEnabled: true
                                onClicked: cartao.monitores.setProfile(ilha.modelData.name, ficha.modelData.id)
                            }
                            Accessible.role: Accessible.RadioButton
                            Accessible.name: modelData.name
                            Accessible.checked: ligada
                            Accessible.onPressAction: cartao.monitores.setProfile(ilha.modelData.name, modelData.id)
                        }
                    }
                }
            }
        }
    }
}
