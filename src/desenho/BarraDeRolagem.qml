// Barra de rolagem fina para um Flickable (Gurim OS): só aparece quando há o que rolar,
// fica mais visível com o mouse em cima e dá para arrastar ou clicar no trilho.
// Sem QtQuick.Controls, como o resto da Ilha.
import QtQuick
import "gurim.js" as Gurim

Item {
    id: barra

    required property Flickable alvo
    readonly property bool precisa: alvo.contentHeight > alvo.height + 1
    readonly property real proporcao: precisa ? alvo.height / alvo.contentHeight : 1
    readonly property real alturaDoPegador: Math.max(28, height * proporcao)
    readonly property real folga: Math.max(1, alvo.contentHeight - alvo.height)

    width: 10
    visible: precisa
    opacity: arrasto.pressed || area.containsMouse || alvo.moving ? 1 : 0.7
    Behavior on opacity { NumberAnimation { duration: 150 } }

    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        // Clique no trilho: pula uma página para o lado do clique.
        onPressed: mouse => {
            if (mouse.y < pegador.y)
                barra.alvo.contentY = Math.max(0, barra.alvo.contentY - barra.alvo.height)
            else if (mouse.y > pegador.y + pegador.height)
                barra.alvo.contentY = Math.min(barra.folga, barra.alvo.contentY + barra.alvo.height)
        }
    }

    Rectangle {
        id: pegador
        objectName: "pegadorDaRolagem"
        x: (barra.width - width) / 2
        width: area.containsMouse || arrasto.pressed ? 6 : 4
        height: barra.alturaDoPegador
        y: (barra.height - height) * Math.min(1, Math.max(0, barra.alvo.contentY / barra.folga))
        radius: 2
        color: Gurim.veu(arrasto.pressed ? 0.55 : 0.35)
        Behavior on width { NumberAnimation { duration: 120 } }

        MouseArea {
            id: arrasto
            anchors.fill: parent
            anchors.margins: -3
            property real inicioY: 0
            property real inicioConteudo: 0
            onPressed: mouse => {
                inicioY = mapToItem(barra, 0, mouse.y).y
                inicioConteudo = barra.alvo.contentY
            }
            onPositionChanged: mouse => {
                if (!pressed)
                    return
                var andou = mapToItem(barra, 0, mouse.y).y - inicioY
                var curso = Math.max(1, barra.height - pegador.height)
                barra.alvo.contentY = Math.min(barra.folga, Math.max(0, inicioConteudo + andou * barra.folga / curso))
            }
        }
    }
}
