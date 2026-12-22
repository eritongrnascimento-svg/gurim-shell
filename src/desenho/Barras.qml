// As barras do visualizador de áudio (mod: o desenho em 109273 e na linha com a música, 103419):
// sete barras redondas a partir do meio, tão altas quanto o som, na cor escolhida; o tamanho
// delas segue a altura, a largura e o espaço escolhidos (VizLook, 27924), sem passar de
// `alturaMaxima`. O arco-íris dá a cada barra o seu matiz, girando devagar.
import QtQuick

Item {
    id: barras

    // O visualizador do modelo (VisualizerModel).
    required property QtObject dados
    property real escala: 1
    property real alturaMaxima: 1e9
    property color corDosIcones: "white"
    property color destaque: "#0a84ff"
    // A capa do que está tocando ("" sem capa), para a cor da capa.
    property string capa: ""

    readonly property int barra: Math.max(2, Math.round(2.5 * escala * dados.widthScale))
    readonly property int espaco: Math.max(1, Math.round(1.5 * escala * dados.spacingScale))
    readonly property real maisAlta: Math.max(barra, Math.min(Math.round(15 * escala * dados.heightScale), alturaMaxima))
    readonly property real maisBaixa: Math.min(barra, maisAlta)
    implicitWidth: 7 * barra + 6 * espaco
    implicitHeight: maisAlta

    // A cor da capa, o mais clara que dá sem mudar o matiz (mod: 100704-100712): a média dela.
    property color corDaCapa: "transparent"
    readonly property color cor: dados.color === 1 ? destaque
        : dados.color === 3 ? dados.ownColor
        : dados.color === 4 && corDaCapa.a > 0 ? corDaCapa : corDosIcones
    readonly property real alfa: 0.95 * corDosIcones.a

    // (Escondida num lugar de largura zero: invisível, ela não seria pintada.)
    Item {
        width: 0
        height: 0
        clip: true
    Canvas {
        id: amostra
        visible: barras.dados.color === 4
        width: 8
        height: 8
        readonly property string fonte: visible ? barras.capa : ""
        onFonteChanged: {
            barras.corDaCapa = "transparent"
            if (fonte !== "")
                loadImage(fonte)
            requestPaint()
        }
        onImageLoaded: requestPaint()
        onPaint: {
            const c = getContext("2d")
            c.clearRect(0, 0, 8, 8)
            if (fonte === "" || !isImageLoaded(fonte))
                return
            c.drawImage(fonte, 0, 0, 8, 8)
            const d = c.getImageData(0, 0, 8, 8).data
            let r = 0, g = 0, b = 0, n = 0
            for (let i = 0; i < d.length; i += 4) {
                if (d[i + 3] < 128)
                    continue
                r += d[i]; g += d[i + 1]; b += d[i + 2]; ++n
            }
            const mais = Math.max(r, g, b)
            if (n > 0 && mais / n / 255 > 0.02)
                barras.corDaCapa = Qt.rgba(r / mais, g / mais, b / mais, 1)
        }
    }
    }

    Repeater {
        model: 7
        Rectangle {
            required property int index
            objectName: "barra" + index
            readonly property real nivel: barras.dados.levels[index] || 0
            x: index * (barras.barra + barras.espaco)
            width: barras.barra
            height: barras.maisBaixa + (barras.maisAlta - barras.maisBaixa) * nivel
            y: (barras.height - height) / 2
            radius: barras.barra / 2
            antialiasing: true
            color: barras.dados.color === 2
                ? Qt.hsva((barras.dados.rainbowTurn + index / 7) % 1, 1, 1, barras.alfa)
                : Qt.alpha(barras.cor, barras.alfa)
        }
    }
}
