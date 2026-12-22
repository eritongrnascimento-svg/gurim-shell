// O anel com a carga da bateria (mod: Island::DrawBatteryRing, 113296-113347): um traço redondo de
// 2 px (no mínimo 1,5) sobre a borda da pílula ou do entalhe, tão comprido quanto a parte da carga
// no comprimento da borda, verde acima de 40%, amarelo até 20% e vermelho abaixo (113339-113343).
// O mod faz o traço com um tracejado de dois valores (o da carga e o resto): aqui é o mesmo.
import QtQuick
import QtQuick.Shapes

Shape {
    id: anel

    property string caminho
    property real comprimento: 0
    property int carga: -1       // por cento inteiro, de 0 a 100 (-1: sem bateria)
    property real escala: 1
    property real quantidade: 1  // a opacidade do mod (`amount`)

    readonly property real espessura: Math.max(1.5, 2 * escala)
    readonly property color cor: carga > 40 ? Qt.rgba(0.19, 0.82, 0.35, quantidade)
        : carga >= 20 ? Qt.rgba(1, 0.84, 0.04, quantidade) : Qt.rgba(1, 0.27, 0.23, quantidade)

    // A pílula (mod: RingGeometry, 113259): a borda um pouco para dentro, do meio do topo para a
    // direita; devolve {d, comprimento}.
    function daPilula(largura, altura, raio, espessura) {
        const i = espessura / 2
        const l = largura - 2 * i
        const a = altura - 2 * i
        const r = Math.max(0, Math.min(raio - i, l / 2, a / 2))
        const canto = (x, y) => r > 0.01 ? `A ${r} ${r} 0 0 1 ${x} ${y} ` : `L ${x} ${y} `
        const meio = i + l / 2
        const d = `M ${meio} ${i} L ${i + l - r} ${i} ` + canto(i + l, i + r)
            + `L ${i + l} ${i + a - r} ` + canto(i + l - r, i + a)
            + `L ${i + r} ${i + a} ` + canto(i, i + a - r)
            + `L ${i} ${i + r} ` + canto(i + r, i) + `L ${meio} ${i}`
        return {d: d, comprimento: 2 * (l - 2 * r) + 2 * (a - 2 * r) + 2 * Math.PI * r}
    }

    visible: carga >= 0 && comprimento > 0 && quantidade > 0.01
    preferredRendererType: Shape.CurveRenderer

    ShapePath {
        strokeColor: anel.cor
        strokeWidth: anel.espessura
        fillColor: "transparent"
        capStyle: ShapePath.RoundCap
        joinStyle: ShapePath.RoundJoin
        strokeStyle: ShapePath.DashLine
        // Em larguras do traço; o resto é maior que a borda, então o traço não se repete.
        dashPattern: [Math.max(0.01, anel.comprimento * Math.max(anel.carga, 0) / 100 / anel.espessura),
                      anel.comprimento / anel.espessura + 1]
        PathSvg { path: anel.caminho }
    }
}
