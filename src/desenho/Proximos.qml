// "Próximos eventos" (os das agendas) ou "Próximos feriados": a data na cor da agenda (verde
// nos feriados) e o texto; o clique leva ao dia (mod: DrawUpcoming, 39697). Linhas de 22 px.
import QtQuick
import "gurim.js" as Gurim

Column {
    id: proximos

    required property QtObject dados
    property string titulo
    property var linhas: []
    property int limite: 4
    property color cor: "white"
    property string fonte

    readonly property var mostradas: linhas.slice(0, limite)
    // A coluna da data: 58 px, ou a data mais larga ("1 jan. 2027", de outro ano).
    readonly property real larguraDaData: Math.max(58, ...mostradas.map(l => Math.ceil(medida.advanceWidth(l.date)) + 6))
    visible: mostradas.length > 0
    width: parent ? parent.width : 252

    FontMetrics {
        id: medida
        font.family: proximos.fonte
        font.pixelSize: 12
        font.weight: Font.DemiBold
    }

    component Escrito: Text {
        color: proximos.cor
        font.family: proximos.fonte
        font.pixelSize: 12 // 12,5 no mod; o Qt só aceita px inteiros
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    Escrito {
        width: parent.width
        height: 28
        text: proximos.titulo
        opacity: 0.75
        font.pixelSize: 11 // 11,5 no mod
        font.weight: Font.DemiBold
    }
    Repeater {
        model: proximos.mostradas
        Item {
            id: linha
            required property var modelData
            width: proximos.width
            height: 22
            Accessible.role: Accessible.Button
            Accessible.name: modelData.date + " " + modelData.text
            Accessible.onPressAction: proximos.dados.goToDay(modelData.day)
            TapHandler {
                onTapped: proximos.dados.goToDay(linha.modelData.day)
            }
            Escrito {
                id: data
                objectName: "dataProxima-" + linha.modelData.day
                width: proximos.larguraDaData
                height: parent.height
                text: linha.modelData.date
                color: Gurim.legivel(linha.modelData.color)
                font.weight: Font.DemiBold
            }
            Escrito {
                x: data.width
                width: parent.width - x
                height: parent.height
                text: linha.modelData.text
                opacity: 0.9
            }
        }
    }
}
