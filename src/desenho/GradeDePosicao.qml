// A grade da aba Posição: nove pontos, um por lugar pronto da pílula (os cantos e o meio
// de cada borda, e o meio da tela). O ponto em uso fica azul; um lugar solto, vindo do
// arrastar, ganha o seu ponto azul (mod: ControlPanel::DrawPlaceGrid, 83987).
import QtQuick
import "gurim.js" as Gurim

Rectangle {
    id: grade

    // O lugar em uso, de 0 a 1 em cada eixo.
    property point lugar: Qt.point(0.5, 0)
    property bool inerte: false
    property string nome: ""
    signal escolhido(int ponto)

    readonly property int margem: 6
    readonly property color azul: Gurim.destaque()

    width: 54
    height: 32
    radius: 5
    color: Gurim.veu(0.1)
    border.color: Gurim.veu(0.25)
    border.width: 1

    function noLugar(fx, fy) {
        return Qt.point(margem + fx * (width - 2 * margem), margem + fy * (height - 2 * margem))
    }
    readonly property bool lugarPronto: {
        for (let i = 0; i < 9; i++)
            if (Math.abs(i % 3 / 2 - lugar.x) < 0.01 && Math.abs(Math.floor(i / 3) / 2 - lugar.y) < 0.01)
                return true
        return false
    }

    Repeater {
        model: 9
        Rectangle {
            id: ponto
            required property int index
            readonly property real fx: index % 3 / 2
            readonly property real fy: Math.floor(index / 3) / 2
            readonly property bool emUso: Math.abs(fx - grade.lugar.x) < 0.01 && Math.abs(fy - grade.lugar.y) < 0.01
            readonly property bool sobOMouse: area.containsMouse && !grade.inerte
            readonly property point centro: grade.noLugar(fx, fy)
            readonly property real raio: (emUso ? 3.2 : 2.2) * (sobOMouse ? 1.35 : 1)

            objectName: "ponto:" + index
            x: centro.x - raio
            y: centro.y - raio
            width: 2 * raio
            height: 2 * raio
            radius: raio
            color: emUso ? grade.azul : Gurim.veu(sobOMouse ? 0.8 : 0.4)

            // A área de clique é a terça parte da grade em volta do ponto (mod: PlaceDotAt).
            MouseArea {
                id: area
                x: -ponto.x + ponto.fx * 2 * grade.width / 3
                y: -ponto.y + ponto.fy * 2 * grade.height / 3
                width: grade.width / 3
                height: grade.height / 3
                hoverEnabled: true
                enabled: !grade.inerte
                onClicked: grade.escolhido(ponto.index)
            }
        }
    }

    // Um lugar solto, fora dos nove.
    Rectangle {
        visible: !grade.lugarPronto
        readonly property point centro: grade.noLugar(grade.lugar.x, grade.lugar.y)
        x: centro.x - 3.2
        y: centro.y - 3.2
        width: 6.4
        height: 6.4
        radius: 3.2
        color: grade.azul
    }

    Accessible.role: Accessible.Grouping
    Accessible.name: nome
}
