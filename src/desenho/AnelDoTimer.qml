// O anel do timer (mod: DrawHiddenPillContents, 103327, e TimerPanel::DrawRing, 61785): o
// trilho apagado e, na cor, o que falta, do topo em sentido horário.
import QtQuick
import QtQuick.Shapes

Shape {
    id: anel

    property real parte: 1
    property real grossura: 2
    property color trilho: Qt.rgba(1, 1, 1, 0.22)
    property color cor: Qt.rgba(1, 0.62, 0.04, 1)
    property bool pontasRedondas: false
    readonly property real raio: Math.max(0, width / 2 - grossura / 2)

    preferredRendererType: Shape.CurveRenderer

    ShapePath {
        strokeColor: anel.trilho
        strokeWidth: anel.grossura
        fillColor: "transparent"
        PathAngleArc {
            centerX: anel.width / 2
            centerY: anel.height / 2
            radiusX: anel.raio
            radiusY: anel.raio
            startAngle: 0
            sweepAngle: 360
        }
    }
    ShapePath {
        strokeColor: anel.parte > 0.001 ? anel.cor : "transparent"
        strokeWidth: anel.grossura
        fillColor: "transparent"
        capStyle: anel.pontasRedondas && anel.parte < 0.999 ? ShapePath.RoundCap : ShapePath.FlatCap
        PathAngleArc {
            centerX: anel.width / 2
            centerY: anel.height / 2
            radiusX: anel.raio
            radiusY: anel.raio
            startAngle: -90
            sweepAngle: 360 * Math.max(0, Math.min(anel.parte, 1))
        }
    }
}
