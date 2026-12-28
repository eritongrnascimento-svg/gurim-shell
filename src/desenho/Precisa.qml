// O quadro que abre sob uma opção esmaecida: tudo de que ela precisa, com "Sim, mudar"
// para mudar de uma vez. Medidas e textos de ControlPanel::DrawNeeds no mod (86061).
import QtQuick
import "gurim.js" as Gurim

Rectangle {
    id: quadro

    // {title, changes, complete, canChange}, de OptionsCatalog::needs.
    property var dados: ({title: "", changes: [], complete: true, canChange: false})

    signal sim()
    signal fechar()

    readonly property var linhas: {
        var l = [dados.title]
        if (!dados.canChange)
            return l
        l = l.concat(dados.changes)
        if (!dados.complete)
            l.push(qsTr("…e depois o que mais ela disser que precisa"))
        l.push(qsTr("“Restaurar o que mudou”, nesta opção, desfaz depois"))
        return l
    }

    height: coluna.height + 28
    radius: Gurim.raio(12, width, height)
    color: Gurim.aparencia() ? Qt.alpha(Gurim.aparencia().panelTint, 1) : "#0E0E0E"
    border.color: Qt.alpha(Gurim.destaque(), 0.9)
    border.width: 1.5

    Accessible.role: Accessible.Dialog
    Accessible.name: dados.title

    // Engole os cliques: o que está sob o quadro não responde.
    MouseArea { anchors.fill: parent }

    Column {
        id: coluna
        x: 14
        y: 14
        width: parent.width - 28

        Repeater {
            model: quadro.linhas

            Texto {
                required property int index
                required property string modelData

                objectName: "precisa" + index
                width: coluna.width
                height: Math.max(20, implicitHeight)
                verticalAlignment: Text.AlignVCenter
                wrapMode: Text.WordWrap
                elide: Text.ElideNone
                text: modelData
                font.pixelSize: index === 0 ? 13 : 12
                opacity: index === 0 ? 0.95
                    : quadro.dados.canChange && index === quadro.linhas.length - 1 ? 0.5 : 0.8
            }
        }

        Item { width: 1; height: 10 }

        Row {
            spacing: 8

            Botao {
                objectName: "simMudar"
                visible: quadro.dados.canChange
                width: 150
                principal: true
                texto: qsTr("Sim, mudar")
                onAcionado: quadro.sim()
            }
            Botao {
                objectName: "cancelar"
                width: 110
                texto: quadro.dados.canChange ? qsTr("Cancelar") : qsTr("Fechar")
                onAcionado: quadro.fechar()
            }
        }
    }
}
