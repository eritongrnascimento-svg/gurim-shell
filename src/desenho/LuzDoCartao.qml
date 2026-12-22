// A luz de vidro sobre o cartão de um painel, com "luz e sombra" (islandGlassLight; mod: GlassFill e
// GlassCardLight, 29313-29418): um brilho sobre a parte de cima e a borda chanfrada, que pega a luz no
// canto de cima e à esquerda. Os cartões são os preenchimentos claros dos painéis (a cor do texto a 3 a
// 32%), grandes o bastante para a luz aparecer; o destaque, os fundos e as pintas ficam como eram.
// Vai como primeiro filho do cartão (sobre o preenchimento, sob o resto): lê dele a cor e o raio, e da
// aparência da ilha (aparenciaDaIlha, posta em cada superfície) se a luz está ligada.
import QtQuick
import QtQuick.Shapes
import "vidro.js" as Luz

Item {
    id: luz

    readonly property QtObject aparencia: typeof aparenciaDaIlha !== "undefined" ? aparenciaDaIlha : null
    readonly property real quantidade: parent && parent.color !== undefined ? parent.color.a : 0
    readonly property real raio: parent && parent.radius !== undefined ? parent.radius : 0
    readonly property bool claro: aparencia !== null && aparencia.lightness > 0.5

    anchors.fill: parent
    // Mod: GlassCardAmount (29371-29380): a luz ligada, o preenchimento de 3 a 32% da cor do texto (a menos de
    // 0,08 dela: o destaque e as outras cores ficam como eram) e o cartão de 16 para cima.
    readonly property color corDoCartao: parent && parent.color !== undefined ? parent.color : "transparent"
    readonly property bool dacorDoTexto: aparencia !== null
        && Math.abs(corDoCartao.r - aparencia.text.r) + Math.abs(corDoCartao.g - aparencia.text.g) + Math.abs(corDoCartao.b - aparencia.text.b) < 0.08
    readonly property bool acesa: aparencia !== null && aparencia.glassLightOn && aparencia.glassRimOn && quantidade >= 0.03 && quantidade <= 0.32
        && dacorDoTexto && width >= 16 && height >= 16
    readonly property bool aroEscuro: aparencia !== null && aparencia.glassOn && !aparencia.glassRimOn
    visible: acesa || aroEscuro

    // Os cartões mais claros (sob o mouse, escolhidos) pegam mais luz; os pequenos, menos (29394-29396).
    readonly property real forca: Math.max(0.6, Math.min(quantidade / 0.09, 1.4)) / 1.4
        * Math.max(0.35, Math.min((Math.min(width, height) - 16) / 48, 1))
    readonly property real brilhoAte: height > 0 ? Math.min(0.98, Math.min(height * 0.5, 28) / height) : 0.5

    Rectangle {
        anchors.fill: parent
        radius: luz.raio
        visible: luz.aroEscuro
        color: "transparent"
        border.width: 1
        border.color: Qt.rgba(0, 0, 0, 0.14 * luz.aparencia.edgeAmount)
    }

    Loader {
        anchors.fill: parent
        active: luz.acesa
        sourceComponent: Item {
            opacity: luz.forca
            Rectangle {
                anchors.fill: parent
                radius: luz.raio
                gradient: Gradient {
                    GradientStop { position: 0; color: Qt.rgba(1, 1, 1, (luz.claro ? 0.30 : 0.11) * 1.4) }
                    GradientStop { position: luz.brilhoAte * 0.5; color: Qt.rgba(1, 1, 1, (luz.claro ? 0.10 : 0.035) * 1.4) }
                    GradientStop { position: luz.brilhoAte; color: Qt.rgba(1, 1, 1, 0) }
                    GradientStop { position: 1; color: Qt.rgba(1, 1, 1, 0) }
                }
            }
            Shape {
                anchors.fill: parent
                preferredRendererType: Shape.CurveRenderer
                ShapePath {
                    fillRule: ShapePath.OddEvenFill
                    strokeColor: "transparent"
                    fillGradient: LinearGradient {
                        id: gradiente
                        readonly property real lado: Math.min(luz.width, luz.height)
                        readonly property color tinta: luz.claro ? Qt.rgba(0.45, 0.47, 0.52, 1) : "white"
                        x1: 0
                        y1: 0
                        x2: lado * 1.4
                        y2: lado
                        GradientStop { position: 0; color: Qt.alpha(gradiente.tinta, (luz.claro ? 0.55 : 0.45) * 1.4) }
                        GradientStop { position: 0.3; color: Qt.alpha(gradiente.tinta, 0.12 * 1.4) }
                        GradientStop { position: 0.6; color: Qt.alpha(gradiente.tinta, 0.06 * 1.4) }
                        GradientStop { position: 1; color: Qt.alpha(gradiente.tinta, (luz.claro ? 0.30 : 0.22) * 1.4) }
                    }
                    PathSvg {
                        path: Luz.contorno(0, 0, luz.width, luz.height, luz.raio)
                            + Luz.contorno(1, 1, luz.width - 2, luz.height - 2, luz.raio - 1)
                    }
                }
            }
        }
    }
}
