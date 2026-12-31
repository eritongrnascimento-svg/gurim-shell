// O controle deslizante das Configurações: trilho fino com a parte percorrida em azul,
// botão branco, o valor com a unidade e, fora do padrão, o botão de restaurar o valor.
// Não guarda o valor: mostra `valor` e avisa com `movido`.
import QtQuick
import "gurim.js" as Gurim

Item {
    id: deslizante

    property int minimo: 0
    property int maximo: 100
    property int passo: 1
    property int padrao: 0
    property int valor: 0
    property string unidade
    property bool decimos // guardado em décimos, mostrado em segundos com uma casa (mod, 79004)
    property string nome

    signal movido(int valor)

    readonly property real fracao: maximo > minimo
        ? Math.max(0, Math.min(1, (valor - minimo) / (maximo - minimo))) : 0

    function noPonto(x) {
        var f = Math.max(0, Math.min(1, (x - 8) / (trilho.width - 16)))
        var v = minimo + Math.round(f * (maximo - minimo) / passo) * passo
        return Math.max(minimo, Math.min(maximo, v))
    }
    function passa(sentido) {
        var v = Math.max(minimo, Math.min(maximo, valor + sentido * passo))
        if (v !== valor)
            movido(v)
    }

    implicitHeight: 40
    height: implicitHeight

    activeFocusOnTab: true
    Accessible.role: Accessible.Slider
    Accessible.name: nome
    Accessible.onIncreaseAction: passa(1)
    Accessible.onDecreaseAction: passa(-1)
    Keys.onRightPressed: passa(1)
    Keys.onLeftPressed: passa(-1)

    Item {
        id: trilho
        objectName: "trilho"
        anchors.left: parent.left
        anchors.right: rotulo.left
        anchors.rightMargin: 8
        height: parent.height

        Rectangle {
            x: 8
            width: parent.width - 16
            height: 4
            radius: 2
            anchors.verticalCenter: parent.verticalCenter
            color: Gurim.veu(0.16)

            Rectangle {
                width: parent.width * deslizante.fracao
                height: parent.height
                radius: 2
                color: Gurim.destaque()
            }
        }

        Rectangle {
            objectName: "botao"
            width: 16
            height: 16
            radius: Gurim.raio(8, width, height)
            x: (parent.width - 16) * deslizante.fracao
            anchors.verticalCenter: parent.verticalCenter
            color: "white"
            border.color: deslizante.activeFocus ? Gurim.legivel(Gurim.destaque()) : "white"
            border.width: 2
        }

        MouseArea {
            anchors.fill: parent
            preventStealing: true // a página rolável não toma o arrasto
            function leva(x) {
                var v = deslizante.noPonto(x)
                if (v !== deslizante.valor)
                    deslizante.movido(v)
            }
            onPressed: mouse => leva(mouse.x)
            onPositionChanged: mouse => leva(mouse.x)
        }
    }

    Texto {
        id: rotulo
        objectName: "valor"
        anchors.right: restaurar.left
        anchors.rightMargin: 6
        anchors.verticalCenter: parent.verticalCenter
        width: 52
        horizontalAlignment: Text.AlignRight
        text: deslizante.decimos
            ? Number(deslizante.valor / 10).toLocaleString(Qt.locale(), "f", 1) + " " + deslizante.unidade
            : deslizante.valor + deslizante.unidade
    }

    // Restaurar o valor padrão; só aparece fora dele.
    Rectangle {
        id: restaurar
        objectName: "restaurar"
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        width: 24
        height: 24
        radius: Gurim.raio(12, width, height)
        color: Gurim.veu(0.1)
        visible: deslizante.valor !== deslizante.padrao

        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Restaurar o valor de %1").arg(deslizante.nome)
        Accessible.onPressAction: deslizante.movido(deslizante.padrao)

        // Seta de voltar: um arco aberto com a ponta.
        Canvas {
            anchors.fill: parent
            onPaint: {
                var c = getContext("2d")
                c.reset()
                c.strokeStyle = Gurim.tinta()
                c.lineWidth = 1.5
                c.beginPath()
                c.arc(12, 12, 5.5, -Math.PI * 0.75, Math.PI * 0.85)
                c.stroke()
                c.beginPath()
                c.moveTo(5.2, 4.8)
                c.lineTo(8.3, 8.1)
                c.lineTo(4.2, 9.2)
                c.stroke()
            }
        }

        MouseArea {
            anchors.fill: parent
            onClicked: deslizante.movido(deslizante.padrao)
        }
    }
}
