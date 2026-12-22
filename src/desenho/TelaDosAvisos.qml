// Onde os avisos aparecem (islandBannerPlace): o botão "Seguindo o sino" e uma tela pequena
// com um aviso em cada um dos nove pontos; o escolhido fica azul e o nome dele vai embaixo
// (mod: o desenho de kChoiceBannerPlace, 81174 e 81242).
import QtQuick
import "gurim.js" as Gurim

Item {
    id: tela

    // As opções da escolha ({value, text}) e o valor em uso: 0 seguindo o sino, 1 a 9 os pontos.
    property var opcoes: []
    property int valor: 0
    property bool inerte: false
    property string nome: ""
    signal escolhido(int valor)

    readonly property color azul: "#0A85FF"
    readonly property int largura: 168
    readonly property int altura: 96
    function texto(v) {
        for (const o of opcoes)
            if (o.value === v)
                return o.text
        return ""
    }

    implicitWidth: sino.width + 16 + largura + 10
    implicitHeight: Math.max(sino.height, altura + 10 + nomeDoPonto.height + 4)

    Rectangle {
        id: sino
        objectName: "ponto:0"
        width: 150
        height: 28
        radius: Gurim.raio(8, width, height)
        color: Qt.rgba(1, 1, 1, tela.valor === 0 ? 0.16 : areaDoSino.containsMouse && !tela.inerte ? 0.1 : 0.05)
        border.color: tela.valor === 0 ? tela.azul : "transparent"
        Accessible.role: Accessible.RadioButton
        Accessible.name: tela.texto(0)
        Accessible.checked: tela.valor === 0
        Accessible.onPressAction: if (!tela.inerte) tela.escolhido(0)
        Icone {
            id: iconeDoSino
            x: 8
            anchors.verticalCenter: parent.verticalCenter
            nome: "bell"
            tamanho: 14
            opacity: tela.valor === 0 ? 0.95 : 0.7
        }
        Text {
            x: iconeDoSino.x + iconeDoSino.width + 6
            width: parent.width - x - 8
            height: parent.height
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
            color: "white"
            opacity: tela.valor === 0 ? 0.95 : 0.7
            font.pixelSize: 12
            text: tela.texto(0)
        }
        MouseArea {
            id: areaDoSino
            anchors.fill: parent
            hoverEnabled: true
            enabled: !tela.inerte
            onClicked: tela.escolhido(0)
        }
    }

    Rectangle {
        id: miniatura
        x: sino.width + 16
        width: tela.largura + 10
        height: tela.altura + 10
        radius: Gurim.raio(8, width, height)
        color: Qt.rgba(1, 1, 1, 0.05)
        border.color: Qt.rgba(1, 1, 1, 0.3)

        Grid {
            x: 5
            y: 5
            columns: 3
            Repeater {
                model: 9
                Item {
                    id: celula
                    required property int index
                    readonly property int coluna: index % 3
                    readonly property int linha: Math.floor(index / 3)
                    readonly property bool emUso: tela.valor === index + 1
                    objectName: "ponto:" + (index + 1)
                    width: tela.largura / 3
                    height: tela.altura / 3
                    Accessible.role: Accessible.RadioButton
                    Accessible.name: tela.texto(index + 1)
                    Accessible.checked: emUso
                    Accessible.onPressAction: if (!tela.inerte) tela.escolhido(index + 1)
                    // Um aviso pequeno no canto, na borda ou no meio da célula.
                    Rectangle {
                        width: parent.width * 0.62
                        height: parent.height * 0.5
                        radius: height / 2
                        x: celula.coluna === 0 ? 2 : celula.coluna === 2 ? parent.width - 2 - width : (parent.width - width) / 2
                        y: celula.linha === 0 ? 2 : celula.linha === 2 ? parent.height - 2 - height : (parent.height - height) / 2
                        color: celula.emUso ? tela.azul : Qt.rgba(1, 1, 1, areaDaCelula.containsMouse && !tela.inerte ? 0.5 : 0.2)
                    }
                    MouseArea {
                        id: areaDaCelula
                        anchors.fill: parent
                        hoverEnabled: true
                        enabled: !tela.inerte
                        onClicked: tela.escolhido(celula.index + 1)
                    }
                }
            }
        }
    }
    Text {
        id: nomeDoPonto
        objectName: "nomeDoPonto"
        x: miniatura.x
        y: miniatura.height + 4
        width: miniatura.width
        horizontalAlignment: Text.AlignHCenter
        color: "white"
        opacity: 0.7
        font.pixelSize: 11
        text: tela.valor > 0 ? tela.texto(tela.valor) : ""
    }
}
