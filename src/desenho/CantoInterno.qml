// Um canto de dentro da Barra (mod: FillInnerCorner): um quadrado do tamanho do raio menos um
// quarto de círculo, cheio junto ao canto de cima à esquerda. Os espelhos o levam aos outros.
import QtQuick
import QtQuick.Shapes

Shape {
    id: canto

    property int raio: 0
    property color color: "black"
    property bool espelhadoNaLargura: false
    property bool espelhadoNaAltura: false

    width: raio
    height: raio
    preferredRendererType: Shape.CurveRenderer
    transform: Scale {
        origin.x: canto.raio / 2
        origin.y: canto.raio / 2
        xScale: canto.espelhadoNaLargura ? -1 : 1
        yScale: canto.espelhadoNaAltura ? -1 : 1
    }

    ShapePath {
        strokeColor: "transparent"
        fillColor: canto.color
        startX: 0; startY: 0
        PathLine { x: canto.raio; y: 0 }
        PathArc {
            x: 0; y: canto.raio
            radiusX: canto.raio; radiusY: canto.raio
            direction: PathArc.Counterclockwise
        }
        PathLine { x: 0; y: 0 }
    }
}
