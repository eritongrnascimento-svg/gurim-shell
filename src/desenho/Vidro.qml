// A luz do vidro sobre uma forma de cantos redondos, por cima da tinta e por baixo dos itens (mod:
// GlassLayer::UpdateBlurredShape, 30018-30247): o brilho no alto, a borda de luz e, com "luz e
// sombra" (islandGlassLight), a luz que volta pela base, a faixa da espessura e a borda macia da
// forma pequena. O desfoque de trás é do KWin (decisão 0006); a tinta é a cor da forma.
// Preenche a forma e usa o raio dela. A sombra de fora é de SombraDoVidro.
import QtQuick
import QtQuick.Shapes
import "vidro.js" as Luz

Item {
    id: vidro

    required property QtObject aparencia
    property real raio: 0
    // Quanto do vidro aparece (esmaecendo com a forma): 0 a 1.
    property real quanto: 1

    // Da ilha, as opções dela; a dock os fixa (o vidro dela é sempre o mesmo).
    property bool luz: aparencia.glassLightOn
    property real borda: aparencia.edgeAmount
    property bool aro: true
    property bool aroEscuro: false
    // Em alguns consumidores (Ilha Suave), o reflexo do topo é desligado junto ao aro.
    property bool brilhoDoTopo: true
    readonly property real menorLado: Math.min(width, height)
    // A luz em escala com o vidro: o pequeno (a ilha, um chip) tem a borda macia, menos brilho e
    // nada de luz de baixo; a óptica inteira, do tamanho de um painel para cima (30209-30221).
    // A dock, baixa como é, fixa a óptica inteira: senão o vidro dela seria só uma tinta.
    property real grande: Math.max(0, Math.min((menorLado - 40) / 160, 1))
    property bool pequeno: menorLado < 120
    readonly property real raioEfetivo: Math.max(0, Math.min(raio, menorLado / 2))
    // O brilho do alto: até a metade (30240), ou, com a luz, até 42% da altura, no máximo 34 (30199-30201).
    readonly property real alturaDoBrilho: luz ? Math.max(1, Math.min(height * 0.42, 34)) : height / 2
    readonly property real brilhoAte: height > 0 ? Math.min(0.98, alturaDoBrilho / height) : 0.5
    readonly property real alturaDoReflexo: Math.max(1, Math.min(height * 0.30, 22))
    readonly property real reflexoDe: height > 0 ? Math.max(0.02, 1 - alturaDoReflexo / height) : 0.7
    readonly property real espessuraDaBorda: luz ? (pequeno ? 1 : 1.1) : 1

    opacity: quanto
    visible: quanto > 0.001 && width > 0 && height > 0

    function contorno(x, y, w, h, r) { return Luz.contorno(x, y, w, h, r) }

    // O brilho sobre a parte de cima.
    Rectangle {
        anchors.fill: parent
        radius: vidro.raioEfetivo
        visible: vidro.brilhoDoTopo
        opacity: vidro.luz ? 0.35 + 0.65 * vidro.grande : 1
        gradient: Gradient {
            GradientStop { position: 0; color: Qt.rgba(1, 1, 1, (vidro.luz ? 0x2E : 0x1A) / 255) }
            GradientStop { position: vidro.luz ? vidro.brilhoAte * 0.45 : vidro.brilhoAte; color: Qt.rgba(1, 1, 1, vidro.luz ? 0x0D / 255 : 0) }
            GradientStop { position: vidro.brilhoAte; color: Qt.rgba(1, 1, 1, 0) }
            GradientStop { position: 1; color: Qt.rgba(1, 1, 1, 0) }
        }
    }

    // A luz que volta pela base, um pouco fria (30086-30097).
    Rectangle {
        anchors.fill: parent
        radius: vidro.raioEfetivo
        visible: vidro.luz
        opacity: vidro.grande
        gradient: Gradient {
            GradientStop { position: 0; color: Qt.rgba(217 / 255, 224 / 255, 1, 0) }
            GradientStop { position: vidro.reflexoDe; color: Qt.rgba(217 / 255, 224 / 255, 1, 0) }
            GradientStop { position: 1; color: Qt.rgba(217 / 255, 224 / 255, 1, 0x17 / 255) }
        }
    }

    // A espessura do vidro: uma faixa clara de 3,5 a 1,2 dentro da borda (30222-30237), nas formas
    // redondas grandes; o entalhe não tem.
    Rectangle {
        readonly property real dentro: 1.2
        x: dentro
        y: dentro
        width: vidro.width - 2 * dentro
        height: vidro.height - 2 * dentro
        radius: Math.max(0, vidro.raioEfetivo - dentro)
        visible: vidro.aro && !vidro.aroEscuro && vidro.luz && vidro.grande > 0.3 && width > 7 && height > 7
        color: "transparent"
        border.width: 3.5
        border.color: Qt.rgba(1, 1, 1, 0x17 / 255)
    }

    Rectangle {
        anchors.fill: parent
        radius: vidro.raioEfetivo
        visible: vidro.aro && vidro.aroEscuro && vidro.borda > 0
        color: "transparent"
        border.width: Math.max(1, Math.round(vidro.aparencia.scale))
        border.color: Qt.rgba(0, 0, 0, 0.14 * vidro.borda)
    }

    // A borda de luz: forte no alto, fraca nos lados, um pouco de novo embaixo; com a luz, a de um
    // chanfro vindo do canto de cima e à esquerda, e a macia na forma pequena (30051-30075, 30205-30219).
    Shape {
        anchors.fill: parent
        opacity: vidro.aro && !vidro.aroEscuro ? vidro.borda : 0
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            fillRule: ShapePath.OddEvenFill
            strokeColor: "transparent"
            fillGradient: LinearGradient {
                x1: 0
                y1: 0
                x2: vidro.luz && !vidro.pequeno ? Math.max(1, vidro.menorLado) * 1.5 : 0
                y2: vidro.luz && !vidro.pequeno ? Math.max(1, vidro.menorLado) : vidro.height
                GradientStop { position: vidro.parada(0).posicao; color: Qt.rgba(vidro.parada(0).cinza, vidro.parada(0).cinza, vidro.parada(0).cinza, vidro.parada(0).alfa) }
                GradientStop { position: vidro.parada(1).posicao; color: Qt.rgba(vidro.parada(1).cinza, vidro.parada(1).cinza, vidro.parada(1).cinza, vidro.parada(1).alfa) }
                GradientStop { position: vidro.parada(2).posicao; color: Qt.rgba(vidro.parada(2).cinza, vidro.parada(2).cinza, vidro.parada(2).cinza, vidro.parada(2).alfa) }
                GradientStop { position: vidro.parada(3).posicao; color: Qt.rgba(vidro.parada(3).cinza, vidro.parada(3).cinza, vidro.parada(3).cinza, vidro.parada(3).alfa) }
                GradientStop { position: vidro.parada(4).posicao; color: Qt.rgba(vidro.parada(4).cinza, vidro.parada(4).cinza, vidro.parada(4).cinza, vidro.parada(4).alfa) }
                GradientStop { position: vidro.parada(5).posicao; color: Qt.rgba(vidro.parada(5).cinza, vidro.parada(5).cinza, vidro.parada(5).cinza, vidro.parada(5).alfa) }
                GradientStop { position: vidro.parada(6).posicao; color: Qt.rgba(vidro.parada(6).cinza, vidro.parada(6).cinza, vidro.parada(6).cinza, vidro.parada(6).alfa) }
            }
            PathSvg {
                path: vidro.contorno(0, 0, vidro.width, vidro.height, vidro.raioEfetivo)
                    + vidro.contorno(vidro.espessuraDaBorda, vidro.espessuraDaBorda, vidro.width - 2 * vidro.espessuraDaBorda,
                                     vidro.height - 2 * vidro.espessuraDaBorda, vidro.raioEfetivo - vidro.espessuraDaBorda)
            }
        }
    }

    // A parada i da borda (as que faltam repetem a última, na ponta).
    function parada(i) { return Luz.parada(luz, pequeno, i) }
}
