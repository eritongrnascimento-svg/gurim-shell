// O controle segmentado em pílula das escolhas: um trilho arredondado com um botão
// por valor, o escolhido em azul. Os botões se repartem em linhas quando não cabem
// em uma (36 px por linha a mais, como no mod); com `lista`, ficam um por linha.
// Não guarda o valor: mostra `valor` e avisa o clique com `escolhido`.
import QtQuick
import "ajuste.js" as Ajuste
import "gurim.js" as Gurim

Item {
    id: segmentado

    property var opcoes: [] // [{value, text, disabled, aviso}]
    property var valor
    property bool lista: false
    property bool inerte: false // opção esmaecida: não responde ao clique
    property string nome

    signal escolhido(int valor)

    readonly property real maisLargo: {
        var largura = 0
        for (var i = 0; i < opcoes.length; i++)
            largura = Math.max(largura, medida.advanceWidth(opcoes[i].text))
        return largura
    }
    readonly property var reparte: lista
        ? {porLinha: 1, linhas: opcoes.length, largura: Math.min(480, Math.max(1, width - 8))}
        : Ajuste.reparte(maisLargo, opcoes.length, width)

    implicitHeight: 40 + 36 * (reparte.linhas - 1)
    height: implicitHeight

    Accessible.role: Accessible.Grouping
    Accessible.name: nome

    Texto { id: modelo; visible: false }
    FontMetrics { id: medida; font: modelo.font }

    Rectangle {
        objectName: "trilho"
        width: segmentado.reparte.porLinha * segmentado.reparte.largura + 8
        height: parent.height
        radius: Gurim.raio(20, width, height)
        color: Gurim.veu(0.08)

        Repeater {
            model: segmentado.opcoes

            Rectangle {
                id: botao

                required property int index
                required property var modelData
                readonly property bool escolhido: modelData.value === segmentado.valor
                readonly property bool parado: segmentado.inerte || modelData.disabled

                objectName: "segmento" + index
                x: 4 + (index % segmentado.reparte.porLinha) * segmentado.reparte.largura
                y: 4 + Math.floor(index / segmentado.reparte.porLinha) * 36
                width: segmentado.reparte.largura
                height: 32
                radius: Gurim.raio(16, width, height)
                color: escolhido ? Gurim.destaque() : "transparent"

                activeFocusOnTab: !parado
                Accessible.role: Accessible.RadioButton
                Accessible.name: modelData.text
                Accessible.checkable: true
                Accessible.checked: escolhido
                Accessible.onPressAction: if (!parado) segmentado.escolhido(modelData.value)
                Keys.onSpacePressed: if (!parado) segmentado.escolhido(modelData.value)

                Texto {
                    anchors.fill: parent
                    anchors.leftMargin: 6
                    anchors.rightMargin: 6
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    text: botao.modelData.text
                    color: botao.escolhido ? Gurim.sobre(Gurim.destaque()) : Gurim.tinta()
                    opacity: botao.modelData.disabled ? 0.6 : 1
                }

                // Com `aviso`, um anel laranja (mod: cores próprias difíceis de ler, 86989-87003).
                Rectangle {
                    anchors.fill: parent
                    anchors.margins: 2
                    radius: height / 2
                    color: "transparent"
                    border.color: Qt.rgba(1, 0.62, 0.04, 1)
                    border.width: 2
                    visible: !!botao.modelData.aviso
                }

                // Foco pelo teclado.
                Rectangle {
                    anchors.fill: parent
                    radius: parent.radius
                    color: "transparent"
                    border.color: Gurim.tinta()
                    border.width: 1
                    visible: botao.activeFocus
                }

                MouseArea {
                    anchors.fill: parent
                    enabled: !botao.parado
                    onClicked: segmentado.escolhido(botao.modelData.value)
                }
            }
        }
    }
}
