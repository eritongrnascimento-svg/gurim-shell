// O ícone de um layout do mosaico (mod: DrawKomorebiIcon, 64817-64927): uma telinha dividida como o
// layout põe as janelas (como a do yasb), na cor dada. `qual` é o da lista do mod (TilingModel::Icon):
// 0 a 7 os layouts, 8 a rolagem (colunas passando pelos lados, sem os lados), 9 o mosaico ligado, 10 o
// monocle, 11 a pausa e 12 o mosaico desligado (flutuante). Medidas do mod: 16 por 12, traço de 1,2.
import QtQuick

Item {
    id: icone

    property int qual: -1
    property color cor: "white"
    property real escala: 1

    readonly property real traco: Math.max(1, 1.2 * escala)
    readonly property real raio: 2 * escala
    // Os traços de cada layout: {v: vertical?, em, de, ate}, em frações da telinha (mod: 64868-64902).
    readonly property var tracos: {
        switch (qual) {
        case 0: return [{ v: true, em: 1 / 3 }, { v: true, em: 2 / 3 }]
        case 1: return [{ v: false, em: 1 / 3 }, { v: false, em: 2 / 3 }]
        case 2: return [{ v: true, em: 0.5 }, { v: false, em: 0.5 }]
        case 3: return [{ v: true, em: 0.5 }, { v: false, em: 0.5, de: 0.5 }, { v: true, em: 0.75, de: 0.5 }]
        case 4: return [{ v: true, em: 0.5 }, { v: false, em: 0.5, de: 0.5 }]
        case 5: return [{ v: false, em: 0.5 }, { v: true, em: 0.5, de: 0.5 }]
        case 6: return [{ v: true, em: 0.25 }, { v: true, em: 0.75 }, { v: false, em: 0.5, de: 0.75 }]
        case 7: return [{ v: true, em: 0.5 }, { v: false, em: 0.5, ate: 0.5 }]
        case 8: return [{ v: false, em: 0, semFrame: true }, { v: false, em: 1 }, { v: true, em: 0.18 }, { v: true, em: 0.82 }]
        case 9: return [{ v: true, em: 0.5 }, { v: false, em: 0.5, de: 0.5 }]
        default: return []
        }
    }
    readonly property bool comMoldura: qual >= 0 && qual !== 8 && qual < 11

    implicitWidth: Math.round(16 * escala)
    implicitHeight: Math.round(12 * escala)
    width: implicitWidth
    height: implicitHeight

    // Pausa (mod: 64839): duas barras.
    Repeater {
        model: icone.qual === 11 ? 2 : 0
        Rectangle {
            required property int index
            readonly property real barra: Math.round(3 * icone.escala)
            x: icone.width / 2 + (index === 0 ? -barra - barra / 2 : barra / 2)
            width: barra
            height: icone.height
            color: icone.cor
        }
    }
    // Flutuante (mod: 64851): duas janelas, uma sobre a outra, soltas.
    Rectangle {
        visible: icone.qual === 12
        width: icone.width * 0.7
        height: icone.height * 0.7
        radius: icone.raio
        color: "transparent"
        border.color: icone.cor
        border.width: icone.traco
    }
    Rectangle {
        visible: icone.qual === 12
        x: icone.width * 0.3
        y: icone.height * 0.3
        width: icone.width * 0.7
        height: icone.height * 0.7
        radius: icone.raio
        color: icone.cor
    }
    // A moldura da telinha.
    Rectangle {
        visible: icone.comMoldura
        anchors.fill: parent
        radius: icone.raio
        color: "transparent"
        border.color: icone.cor
        border.width: icone.traco
    }
    Repeater {
        model: icone.tracos
        Rectangle {
            required property var modelData
            readonly property real de: modelData.de ?? 0
            readonly property real ate: modelData.ate ?? 1
            color: icone.cor
            x: modelData.v ? modelData.em * icone.width - icone.traco / 2 : de * icone.width
            y: modelData.v ? de * icone.height : modelData.em * icone.height - icone.traco / 2
            width: modelData.v ? icone.traco : (ate - de) * icone.width
            height: modelData.v ? (ate - de) * icone.height : icone.traco
        }
    }
    // Ladrilhado (mod: 64903): a metade da esquerda cheia.
    Rectangle {
        visible: icone.qual === 9
        x: icone.traco * 1.5
        y: icone.traco * 1.5
        width: icone.width / 2 - icone.traco * 3
        height: icone.height - icone.traco * 3
        color: icone.cor
    }
    // Monocle (mod: 64913): uma janela ocupando a tela.
    Rectangle {
        visible: icone.qual === 10
        anchors.fill: parent
        anchors.margins: Math.round(2.5 * icone.escala)
        radius: icone.raio / 2
        color: icone.cor
    }
}
