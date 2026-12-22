// A forma de um entalhe (mod: NotchGeometry, linha 14811): o corpo pendurado na borda de
// cima da tela, cantos redondos embaixo e, entre cada lado e a borda, uma curva para o
// outro lado, com `ombro` de largura. No canto da tela a curva desce pela lateral, sob o corpo.
import QtQuick
import QtQuick.Shapes
import QtQml.Models
import "vidro.js" as Luz

Shape {
    id: entalhe

    // O corpo, em coordenadas deste item.
    property rect corpo
    property real raio: 0
    property real ombro: 0
    property bool naBordaEsquerda: false
    property bool naBordaDireita: false
    property color color: "black"
    property color corDaBorda: "transparent"

    // O vidro (decisão 0006): a luz sobre a tinta do entalhe (mod: GlassLayer, 30018-30247), que é `color`;
    // `quanto` é quanto dele aparece. Como todo vidro pequeno, o entalhe tem o brilho do alto e a borda macia
    // com a luz; a luz de baixo e a faixa da espessura são do vidro grande, e dele valem zero (30210-30237).
    property bool vidro: false
    property QtObject aparencia: null
    property real quanto: 1
    readonly property bool luz: aparencia !== null && aparencia.glassLightOn
    readonly property real alturaDoBrilho: luz ? Math.max(1, Math.min((corpo.bottom - corpo.top) * 0.42, 34))
                                               : (corpo.bottom - corpo.top) / 2

    // O preenchimento da pílula nos ombros (mod: DrawFill, 113398-113417): as camadas, cada uma
    // {cor, esquerda, direita} (nulo: nada), na ordem em que o mod as desenha; `deslocamento` é o tremor.
    // A linha forte e a da faixa têm também `espessura`: só a faixa da borda de baixo. As pintas
    // (bolhas e partículas) são {cor, opacidade, pintas: [{x, y, r, a}], esquerda, direita}, com x e y
    // na pílula; o mod as recorta pela forma do entalhe (113371).
    property var camadaDeBaixo: null
    property var camadaDaLinha: null
    property var camadaDasPintas: null
    property var camadaDaLinhaDaFaixa: null
    property var camadaDaFaixa: null
    property var camadaDoClarao: null
    property real deslocamento: 0

    preferredRendererType: Shape.CurveRenderer

    // `cheia`: a forma inteira; senão só o contorno longe das bordas da tela, para a borda.
    function caminho(esquerda, topo, direita, base, raio, ombro, cheia) {
        return tracado(esquerda, topo, direita, base, raio, ombro, cheia).d
    }

    // O mesmo caminho com o comprimento dele, que o anel da bateria usa para a parte da carga
    // (mod: ComputeLength, 113322).
    function tracado(esquerda, topo, direita, base, raio, ombro, cheia) {
        const r = Math.max(0, Math.min(raio, (direita - esquerda) / 2, base - topo))
        const s = Math.max(0, ombro)
        // Ao longo da borda a curva tem `s`; para baixo, só até onde o canto começa.
        const d = Math.min(s, Math.max(0, base - topo - r))
        const pelaLateral = Math.min(s, Math.max(0, (direita - esquerda) / 3))
        let comprimento = 0
        let ax = 0
        let ay = 0
        const reta = (x, y) => {
            comprimento += Math.hypot(x - ax, y - ay)
            ax = x
            ay = y
            return `L ${x} ${y} `
        }
        // Um arco sem tamanho vira uma reta, como no mod; um quarto de elipse mede o de Ramanujan.
        const arco = (x, y, largura, altura, horario) => {
            if (!(largura > 0.01 && altura > 0.01))
                return reta(x, y)
            comprimento += Math.PI / 4 * (3 * (largura + altura) - Math.sqrt((3 * largura + altura) * (largura + 3 * altura)))
            ax = x
            ay = y
            return `A ${largura} ${altura} 0 0 ${horario ? 1 : 0} ${x} ${y} `
        }
        ax = naBordaEsquerda ? esquerda : esquerda - s
        ay = naBordaEsquerda ? base + s : topo
        let p = `M ${ax} ${ay} `
        if (naBordaEsquerda)
            p += arco(esquerda + pelaLateral, base, pelaLateral, s, true)
        else
            p += arco(esquerda, topo + d, s, d, true) + reta(esquerda, base - r)
               + arco(esquerda + r, base, r, r, false)
        if (naBordaDireita)
            p += reta(direita - pelaLateral, base) + arco(direita, base + s, pelaLateral, s, true)
        else
            p += reta(direita - r, base) + arco(direita, base - r, r, r, false)
               + reta(direita, topo + d) + arco(direita + s, topo, s, d, true)
        if (cheia) {
            if (naBordaDireita)
                p += `L ${direita} ${topo} `
            p += naBordaEsquerda ? `L ${esquerda} ${topo} Z` : "Z"
        }
        return {d: p, comprimento: comprimento}
    }

    // O ombro de um lado, como região fechada: a curva e a quina da borda de cima (a da NotchGeometry);
    // com `espessura`, só a faixa dele que está nessa altura acima da borda de baixo do corpo.
    function ombroDe(direita, espessura = 0) {
        const s = Math.max(0, ombro)
        const x = deslocamento
        const d = Math.min(s, Math.max(0, corpo.bottom - corpo.top - Math.max(0, Math.min(raio, corpo.width / 2, corpo.bottom - corpo.top))))
        if (s < 0.01 || d < 0.01)
            return ""
        const y0 = espessura > 0 ? Math.max(corpo.top, corpo.bottom - espessura) : corpo.top
        const y1 = corpo.top + d
        if (y1 - y0 < 0.01)
            return ""
        // O quanto a curva (um quarto de elipse de s por d, de centro em y1) entra pela altura y.
        const entra = y => s * Math.sqrt(Math.max(0, 1 - ((y - y1) / d) * ((y - y1) / d)))
        if (!direita) {
            const c = corpo.left - s + x
            return `M ${c + entra(y0)} ${y0} A ${s} ${d} 0 0 1 ${c + entra(y1)} ${y1} L ${corpo.left + x} ${y1} L ${corpo.left + x} ${y0} Z`
        }
        const c = corpo.right + s + x
        return `M ${c - entra(y1)} ${y1} A ${s} ${d} 0 0 1 ${c - entra(y0)} ${y0} L ${corpo.right + x} ${y0} L ${corpo.right + x} ${y1} Z`
    }

    // Um círculo da pílula recortado pelo ombro de um lado: os pontos dele levados para dentro da região
    // (a caixa do ombro, menos o quarto de elipse da curva).
    function poligonoDaPinta(direita, pinta) {
        const s = Math.max(0, ombro)
        const d = Math.min(s, Math.max(0, corpo.bottom - corpo.top - Math.max(0, Math.min(raio, corpo.width / 2, corpo.bottom - corpo.top))))
        const pontos = []
        if (s < 0.01 || d < 0.01)
            return pontos
        const cx = direita ? corpo.right + s + deslocamento : corpo.left - s + deslocamento
        const cy = corpo.top + d
        const lado = direita ? 1 : -1
        for (let i = 0; i < 16; ++i) {
            let x = corpo.left + deslocamento + pinta.x + pinta.r * Math.cos(i * Math.PI / 8)
            let y = corpo.top + pinta.y + pinta.r * Math.sin(i * Math.PI / 8)
            x = direita ? Math.max(cx - s, Math.min(cx, x)) : Math.max(cx, Math.min(cx + s, x))
            y = Math.max(corpo.top, Math.min(cy, y))
            const t = Math.hypot((x - cx) / s, (y - cy) / d)
            if (t < 1) {
                x = t < 1e-6 ? cx - lado * s : cx + (x - cx) / t
                y = t < 1e-6 ? cy : cy + (y - cy) / t
            }
            pontos.push(Qt.point(x, y))
        }
        return pontos
    }

    // Um ombro de uma camada: só se a camada o alcança e esse lado não é a borda da tela.
    component OmbroDaCamada: ShapePath {
        id: omb
        required property var camada
        required property bool direita
        readonly property bool pinta: camada !== null && camada.cor.a > 0.003 && (direita ? camada.direita : camada.esquerda)
            && !(direita ? entalhe.naBordaDireita : entalhe.naBordaEsquerda)
        strokeColor: "transparent"
        fillColor: pinta ? camada.cor : "transparent"
        PathSvg { path: omb.pinta ? entalhe.ombroDe(omb.direita, camada.espessura ?? 0) : "" }
    }

    ShapePath {
        strokeColor: "transparent"
        fillColor: entalhe.color
        PathSvg {
            path: entalhe.caminho(entalhe.corpo.left, entalhe.corpo.top, entalhe.corpo.right,
                                  entalhe.corpo.bottom, entalhe.raio, entalhe.ombro, true)
        }
    }

    // O brilho do alto (mod: 30036-30048; com a luz, 30199-30201 e 30220).
    ShapePath {
        strokeColor: "transparent"
        fillGradient: LinearGradient {
            x1: 0
            y1: entalhe.corpo.top
            x2: 0
            y2: entalhe.corpo.top + Math.max(1, entalhe.alturaDoBrilho)
            GradientStop { position: 0; color: Qt.rgba(1, 1, 1, (entalhe.luz ? 0x2E / 255 * 0.35 : 0x1A / 255) * entalhe.quanto) }
            GradientStop { position: entalhe.luz ? 0.45 : 1; color: Qt.rgba(1, 1, 1, entalhe.luz ? 0x0D / 255 * 0.35 * entalhe.quanto : 0) }
            GradientStop { position: 1; color: Qt.rgba(1, 1, 1, 0) }
        }
        PathSvg {
            path: entalhe.vidro ? entalhe.caminho(entalhe.corpo.left, entalhe.corpo.top, entalhe.corpo.right,
                                                  entalhe.corpo.bottom, entalhe.raio, entalhe.ombro, true) : ""
        }
    }

    // A borda de luz: o Qt Quick não traça com gradiente, então o contorno vai em faixas de altura, cada uma
    // com o tom que a borda tem ali (mod: 30051-30075, 30115-30125; abaixo, a opção "borda").
    Item {
        visible: entalhe.vidro
        opacity: entalhe.aparencia ? entalhe.aparencia.edgeAmount * entalhe.quanto : 0
        Repeater {
            model: entalhe.vidro ? 8 : 0
            Item {
                id: faixa
                required property int index
                readonly property real total: Math.max(1, entalhe.corpo.bottom - entalhe.corpo.top + Math.max(0, entalhe.ombro))
                readonly property real alto: entalhe.corpo.top + index * total / 8
                readonly property var tom: Luz.emAltura(entalhe.luz, true, (index + 0.5) / 8)
                x: 0
                y: alto
                width: entalhe.width
                height: total / 8 + (index === 7 ? 4 : 0)
                clip: true
                Shape {
                    y: -faixa.alto
                    width: entalhe.width
                    height: entalhe.height
                    preferredRendererType: Shape.CurveRenderer
                    ShapePath {
                        strokeColor: Qt.rgba(faixa.tom.cinza, faixa.tom.cinza, faixa.tom.cinza, faixa.tom.alfa)
                        strokeWidth: 1
                        fillColor: "transparent"
                        capStyle: ShapePath.FlatCap
                        PathSvg {
                            path: entalhe.caminho(entalhe.corpo.left + (entalhe.naBordaEsquerda ? 0 : 0.5), entalhe.corpo.top,
                                                  entalhe.corpo.right - (entalhe.naBordaDireita ? 0 : 0.5),
                                                  entalhe.corpo.bottom - 0.5, Math.max(0, entalhe.raio - 0.5),
                                                  entalhe.ombro > 0 ? entalhe.ombro + 0.5 : 0, false)
                        }
                    }
                }
            }
        }
    }

    // Borda: traço de 1 px por dentro do contorno, meio pixel para dentro da forma.
    ShapePath {
        strokeColor: entalhe.corDaBorda
        strokeWidth: 1
        fillColor: "transparent"
        capStyle: ShapePath.FlatCap
        PathSvg {
            path: entalhe.caminho(entalhe.corpo.left + (entalhe.naBordaEsquerda ? 0 : 0.5), entalhe.corpo.top,
                                  entalhe.corpo.right - (entalhe.naBordaDireita ? 0 : 0.5),
                                  entalhe.corpo.bottom - 0.5, Math.max(0, entalhe.raio - 0.5),
                                  entalhe.ombro > 0 ? entalhe.ombro + 0.5 : 0, false)
        }
    }

    // Por cima da borda, como o mod desenha o preenchimento depois dela.
    OmbroDaCamada { camada: entalhe.camadaDeBaixo; direita: false }
    OmbroDaCamada { camada: entalhe.camadaDeBaixo; direita: true }
    OmbroDaCamada { camada: entalhe.camadaDaLinha; direita: false }
    OmbroDaCamada { camada: entalhe.camadaDaLinha; direita: true }
    // As bolhas e as partículas: um círculo de cada vez, de cada lado.
    Instantiator {
        model: 14 // sete círculos, dois lados; os que não há ficam sem cor
        delegate: ShapePath {
            required property int index
            readonly property bool direita: index % 2 === 1
            readonly property var camada: entalhe.camadaDasPintas
            readonly property var circulo: camada ? camada.pintas[index >> 1] : undefined
            readonly property bool visivel: circulo !== undefined && (direita ? camada.direita : camada.esquerda)
                && !(direita ? entalhe.naBordaDireita : entalhe.naBordaEsquerda)
            strokeColor: "transparent"
            fillColor: visivel ? Qt.rgba(camada.cor.r, camada.cor.g, camada.cor.b, circulo.a * camada.opacidade) : "transparent"
            PathPolyline { path: visivel ? entalhe.poligonoDaPinta(direita, circulo) : [] }
        }
        onObjectAdded: (i, objeto) => entalhe.data.push(objeto)
    }
    OmbroDaCamada { camada: entalhe.camadaDaLinhaDaFaixa; direita: false }
    OmbroDaCamada { camada: entalhe.camadaDaLinhaDaFaixa; direita: true }
    OmbroDaCamada { camada: entalhe.camadaDaFaixa; direita: false }
    OmbroDaCamada { camada: entalhe.camadaDaFaixa; direita: true }
    OmbroDaCamada { camada: entalhe.camadaDoClarao; direita: false }
    OmbroDaCamada { camada: entalhe.camadaDoClarao; direita: true }
}
