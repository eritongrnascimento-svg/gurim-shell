// A sombra do vidro com "luz e sombra" (islandGlassLight; mod: GlassLayer::UpdateShadow, 30257-30322,
// de Siri Plus Launchpad): camadas da forma, cada uma crescendo para fora e um pouco para baixo e
// mais fraca que a de baixo, para o vidro ficar sobre o papel de parede. Em escala: quanto menor o
// vidro, mais perto e mais leve a sombra. Só aparece fora da forma: no mod o desfoque enche o vidro e
// esconde a sombra de dentro, e aqui cada camada é um anel com a forma de buraco.
import QtQuick
import QtQuick.Shapes
import "vidro.js" as Luz

Item {
    id: sombra

    // A forma, em coordenadas do pai, o raio dos cantos e quanto dela aparece (0 a 1).
    property rect forma
    property real raio: 0
    property real quanto: 1

    // Mod: kGlassShadowLayers, kGlassShadowStrength, kGlassShadowSpread e kGlassShadowDrop (29071-29074).
    readonly property int camadas: 6
    readonly property real tamanho: Math.max(0, Math.min(Math.min(forma.width, forma.height) / 140, 1))
    readonly property real espalha: 4 + (9.5 - 4) * tamanho
    readonly property real cai: 1.5 + (2.5 - 1.5) * tamanho
    readonly property real forca: 0.11 * (0.35 + 0.65 * tamanho) * Math.max(0, Math.min(quanto, 1))
    // A sombra que sai da forma de cada lado e para baixo: o que a janela precisa deixar de folga.
    readonly property real alcance: Math.ceil(9.5 + 2.5)

    visible: forca > 0.001 && forma.width > 0 && forma.height > 0

    // Uma camada: o anel entre a forma crescida de `crescimento` e a forma, em coordenadas do Shape.
    component Camada: ShapePath {
        required property int camada
        readonly property real cresceu: sombra.espalha * camada / sombra.camadas
        // Cada camada mais fraca para fora, num declive sem borda à vista; os pesos somam 1.
        readonly property real peso: 2 * (sombra.camadas + 1 - camada) / (sombra.camadas * (sombra.camadas + 1))
        fillRule: ShapePath.OddEvenFill
        strokeColor: "transparent"
        fillColor: Qt.rgba(0, 0, 0, sombra.forca * peso)
        PathSvg {
            path: Luz.contorno(sombra.alcance - cresceu, sombra.alcance - cresceu + sombra.cai, sombra.forma.width + 2 * cresceu,
                               sombra.forma.height + 2 * cresceu, sombra.raio + cresceu)
                + Luz.contorno(sombra.alcance, sombra.alcance, sombra.forma.width, sombra.forma.height, sombra.raio)
        }
    }

    Shape {
        x: sombra.forma.x - sombra.alcance
        y: sombra.forma.y - sombra.alcance
        width: sombra.forma.width + 2 * sombra.alcance
        height: sombra.forma.height + 2 * sombra.alcance
        preferredRendererType: Shape.CurveRenderer
        Camada { camada: 1 }
        Camada { camada: 2 }
        Camada { camada: 3 }
        Camada { camada: 4 }
        Camada { camada: 5 }
        Camada { camada: 6 }
    }
}
