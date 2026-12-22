// "Apps que trazem o visualizador" (aba O que está tocando): um cartão por app ouvido tocando,
// com a chave; com algum ligado, só os ligados trazem o visualizador (mod: SettingKind::LyricsApps
// com a lista 1, 87211-87340; dois por linha a partir de 400 de largura, LyricsAppsColumns 56201).
// Tudo passa pelo catálogo, que grava na chave vizApps.
// O ícone do app tem 24 e fica a 0,45 + 0,55 se ligado (mod: 87281-87297).
import QtQuick
import "gurim.js" as Gurim

Item {
    id: lista

    required property QtObject catalogo
    property bool inerte: false

    readonly property var apps: { catalogo.revision; return catalogo.vizApps() }
    readonly property int colunas: width >= 400 ? 2 : 1

    implicitHeight: apps.length === 0 ? nenhum.height + 8 : grade.height + 8

    Text {
        id: nenhum
        y: 4
        x: 10
        visible: lista.apps.length === 0
        text: qsTr("Um app aparece aqui quando tocar algo")
        color: Qt.rgba(1, 1, 1, 0.5)
        font.pixelSize: 12
    }

    Grid {
        id: grade
        y: 4
        columns: lista.colunas
        spacing: 6
        Repeater {
            model: lista.apps
            Rectangle {
                id: cartao
                required property var modelData
                required property int index
                objectName: "appDoVisualizador:" + modelData.app
                width: (lista.width - (lista.colunas - 1) * grade.spacing) / lista.colunas
                height: 46
                radius: Gurim.raio(12, width, height)
                color: modelData.on ? Qt.rgba(10 / 255, 133 / 255, 1, 0.12) : Qt.rgba(1, 1, 1, 0.06)
                border.color: modelData.on ? Qt.rgba(10 / 255, 133 / 255, 1, 0.45) : "transparent"
                border.width: 1
                IconeDoApp {
                    id: doApp
                    objectName: "iconeDoCartao"
                    x: 10
                    anchors.verticalCenter: parent.verticalCenter
                    width: 24
                    height: 24
                    fonte: cartao.modelData.app
                    soIcone: true
                    opacity: cartao.modelData.on ? 1 : 0.45
                }
                // Sem ícone, o quadrado de 24 com a nota (mod: 87289-87297).
                Rectangle {
                    visible: !doApp.comIcone
                    x: 10
                    anchors.verticalCenter: parent.verticalCenter
                    width: 24
                    height: 24
                    radius: Gurim.raio(6, width, height)
                    color: Qt.rgba(1, 1, 1, 0.12)
                    Icone {
                        anchors.centerIn: parent
                        nome: "music"
                        cor: Qt.rgba(1, 1, 1, cartao.modelData.on ? 0.8 : 0.4)
                        tamanho: 18
                    }
                }
                Column {
                    x: 40
                    width: parent.width - 40 - chave.width - 20
                    anchors.verticalCenter: parent.verticalCenter
                    Texto {
                        width: parent.width
                        text: cartao.modelData.app
                        elide: Text.ElideRight
                        font.pixelSize: 12
                    }
                    Texto {
                        width: parent.width
                        text: cartao.modelData.on ? qsTr("Traz o visualizador") : qsTr("Não escolhido")
                        elide: Text.ElideRight
                        opacity: 0.6
                        font.pixelSize: 11
                    }
                }
                Chave {
                    id: chave
                    objectName: "chaveDoVisualizador:" + cartao.modelData.app
                    x: parent.width - width - 10
                    anchors.verticalCenter: parent.verticalCenter
                    nome: cartao.modelData.app
                    ligada: cartao.modelData.on
                    onAlternada: if (!lista.inerte) lista.catalogo.setVizAppOn(cartao.index, !ligada)
                }
            }
        }
    }
}
