// A pílula enchendo como uma barra de carregamento (mod: Island::DrawFill, 113349-113615): a cor do
// tipo a 35% até onde chegou, uma linha forte na borda de baixo (de lado, a que olha a tela), e o
// estilo da animação (islandFillStyle): simples (uma faixa de luz que passa), onda líquida (a frente
// ondulando e bolhas subindo) ou brilho e partículas (uma luz na frente e pontos que ficam para
// trás). Pausado respira, erro treme, feito pisca e desenha um visto, cancelado escorre de volta.
// A decisão (o que, quanto, a cor, o fim) é do FillModel; aqui só o desenho, com o tempo que o relógio
// de quadros dá em `avancar` (nada depende da hora da parede). O recorte à forma da pílula (o mod
// usa uma camada com a forma, 113371) é o de dois retângulos: o recorte do trecho cheio sobre a
// forma arredondada inteira, sem sombreadores.
// Num entalhe o mod preenche também os ombros dele (113398-113417: o trecho que chega a uma ponta
// vai até a ponta da forma inteira, `bounds`) e recorta tudo, a linha forte, as bolhas e as partículas
// também, pela forma do entalhe (a camada de 113371): aqui os ombros são desenhados pelo Entalhe, com as
// camadas que chegam a eles (`ombroDoFundo`, `ombroDaLinha`, `ombroDasPintas`, `ombroDaLinhaDaFaixa`,
// `ombroDaFaixa`, `ombroDoClarao`, na ordem do mod), e o corpo é recortado pelos cantos do entalhe
// (`raioCE`, `raioCD`, `raioBD`, `raioBE`).
import QtQuick
import QtQuick.Shapes
import Ilha

Item {
    id: preen

    required property QtObject fill   // o FillModel desta ilha
    property real escala: 1
    property bool emPe: false
    property bool aEsquerda: true
    property real raio: 0
    // Os cantos da forma que recorta o corpo (cima-esquerda, cima-direita, baixo-direita, baixo-esquerda);
    // sem eles, o `raio` nos quatro. Num entalhe, os de cima são retos (os ombros saem deles).
    property real raioCE: -1
    property real raioCD: -1
    property real raioBD: -1
    property real raioBE: -1
    // Quanto a forma do entalhe passa do corpo de cada lado (os ombros: `bounds`, 113388); 0 sem entalhe
    // ou na borda da tela.
    property real ombroEsq: 0
    property real ombroDir: 0
    property int nivel: 0
    // Em entalhes, a barra é uma só ao longo de todos: quanto vem antes deste e o comprimento
    // somado (mod: NotchBarPlace, 113236); 0 no total: só esta pílula.
    property real antes: 0
    property real total: 0
    // O quanto a pílula aparece (não é a linha): a opacidade do preenchimento e dos ombros.
    property real aparece: 1

    readonly property real comprido: emPe ? height : width
    readonly property real cruzado: emPe ? width : height
    readonly property real inteiro: total > 0 ? total : comprido
    readonly property real cheio: inteiro * Math.max(0, Math.min(mostrado.value, 1))
    // Até onde este trecho chega (mod: span(0, filled), 113403).
    readonly property real ate: Math.max(0, Math.min(cheio - antes, comprido))
    readonly property real fim: ate
    // O trecho como o mod o desenha, `part` (113403-113417): do começo da forma inteira, os ombros, até o
    // fim dela se chega à ponta.
    readonly property real esq: ate > 0.01 ? -ombroEsq : 0
    readonly property real dir: ate > 0.01 && ate >= comprido - 0.5 ? comprido + ombroDir : ate
    // Até onde ele chega, a frente, neste (113451: `frontHere`).
    readonly property bool frente: !emPe && ate > 0.01 && ate - esq > 0.5 && ate < comprido - 0.5
    // Os cantos que recortam o corpo.
    readonly property real cCE: Math.min(raioCE >= 0 ? raioCE : raio, width / 2, height / 2)
    readonly property real cCD: Math.min(raioCD >= 0 ? raioCD : raio, width / 2, height / 2)
    readonly property real cBD: Math.min(raioBD >= 0 ? raioBD : raio, width / 2, height / 2)
    readonly property real cBE: Math.min(raioBE >= 0 ? raioBE : raio, width / 2, height / 2)
    // A linha forte da borda (113476): a espessura.
    readonly property real espessuraDaLinha: Math.max(2, Math.round(3 * escala))

    property real fase: 0
    property real desdeEstado: 100
    property real desdeFim: 100
    // Com o aviso saindo da pílula, o preenchimento some: `1 - aviso * 3` (mod: 108527, 108784).
    readonly property real quanto: Math.min(quantidade.value, 1) * fill.bannerLeft
    readonly property bool ativo: quanto > 0.01
    readonly property bool animando: quantidade.moving || mostrado.moving || (ativo && fill.moving)
    visible: ativo
    opacity: quanto * aparece

    function avancar(segundos) {
        quantidade.advance(segundos)
        mostrado.advance(segundos)
        fase += segundos
        desdeEstado += segundos
        desdeFim += segundos
        // O fim acaba no tempo dos quadros, como no mod (112288, 113194), e não do relógio de um décimo.
        if (viuOFim && fill.end !== 0)
            fill.endElapsed(desdeFim)
    }

    // Mod: SpringTowards(m_fillAmount, ..., kOpenSeconds) e (m_fillShown, ..., kOpenSeconds * 1.4),
    // 112279-112286.
    Mola {
        id: quantidade
        target: preen.fill.wanted ? 1 : 0
        seconds: 0.42
        level: preen.nivel
    }
    Mola {
        id: mostrado
        target: preen.fill.target
        seconds: 0.42 * 1.4
        level: preen.nivel
    }
    // O tempo desde que o estado e o fim mudaram (o tremor do erro, o clarão e o visto do feito).
    readonly property int estadoVisto: fill.state
    onEstadoVistoChanged: desdeEstado = 0
    readonly property int fimVisto: fill.end
    onFimVistoChanged: {
        desdeFim = 0
        viuOFim = true
    }
    // Só conta o fim que este desenho viu começar (um criado no meio dele não sabe há quanto).
    property bool viuOFim: false

    readonly property color cor: fill.color
    // Mais clara, para as bolhas, o brilho e a faixa (mod: `light`, 113440).
    readonly property color clara: Qt.rgba(cor.r + (1 - cor.r) * 0.6, cor.g + (1 - cor.g) * 0.6, cor.b + (1 - cor.b) * 0.6, 1)
    // Pausado respira (113433-113436); em erro, treme ao chegar (113425-113431).
    readonly property real respiro: fill.state === 8 && fill.end === 0 ? 0.65 + 0.35 * (0.5 + 0.5 * Math.cos(fase * 3.2)) : 1
    readonly property real tremor: fill.state === 4 && desdeEstado < 0.6
        ? Math.sin(desdeEstado * 55) * (1 - desdeEstado / 0.6) * Math.round(4 * escala) : 0
    readonly property int estilo: fill.style
    readonly property real alta: cruzado

    // As camadas que chegam aos ombros do entalhe (mod: 113409-113415), na ordem em que o mod as
    // desenha: o trecho que começa na ponta esquerda vai até a ponta esquerda da forma, o que acaba na
    // direita vai até a direita. Cada uma: a cor (com a opacidade toda) e de que lados.
    readonly property bool temFundo: ate > 0.01
    readonly property bool chegaAoFim: temFundo && ate >= comprido - 0.5
    readonly property var ombroDoFundo: ({cor: Qt.rgba(cor.r, cor.g, cor.b, 0.35 * respiro * opacity),
                                          esquerda: temFundo, direita: chegaAoFim})
    // A linha forte, a faixa da borda de baixo que o ombro alcança (só um ombro mais alto que a pílula
    // menos a espessura): `espessura` diz que é a faixa.
    readonly property var ombroDaLinha: ({cor: Qt.rgba(cor.r, cor.g, cor.b, 0.95 * respiro * opacity),
                                          espessura: espessuraDaLinha,
                                          esquerda: temFundo && !fill.unknown, direita: chegaAoFim && !fill.unknown})
    // As bolhas e as partículas, círculos {x, y, r, a}, com a cor clara.
    readonly property var ombroDasPintas: ({cor: clara, opacidade: opacity, pintas: pintas,
                                            esquerda: temFundo, direita: chegaAoFim})
    readonly property bool faixaAqui: luzCorrendo.visible && luzCorrendo.ateAqui > luzCorrendo.de
    readonly property var ombroDaLinhaDaFaixa: ({cor: Qt.rgba(cor.r, cor.g, cor.b, 0.95 * opacity), espessura: espessuraDaLinha,
                                                 esquerda: fill.unknown && faixaAqui && luzCorrendo.de <= 0.5,
                                                 direita: fill.unknown && faixaAqui && luzCorrendo.ateAqui >= comprido - 0.5})
    readonly property var ombroDaFaixa: ({cor: Qt.rgba(clara.r, clara.g, clara.b, 0.3 * opacity),
                                          esquerda: faixaAqui && luzCorrendo.de <= 0.5,
                                          direita: faixaAqui && luzCorrendo.ateAqui >= comprido - 0.5})
    readonly property bool clarao: fill.end === 1 && desdeFim < 0.45
    readonly property var ombroDoClarao: ({cor: Qt.rgba(clara.r, clara.g, clara.b, 0.55 * Math.max(0, 1 - desdeFim / 0.45) * opacity),
                                           esquerda: clarao, direita: clarao})

    // As bolhas da onda líquida (113493-113511) e as partículas do brilho (113546-113557), no que está
    // cheio, de uma ponta a outra do trecho (os ombros também): círculos com o centro em x e y da pílula
    // (a alfa sem a opacidade de tudo).
    readonly property var pintas: {
        const saida = []
        if (emPe || !temFundo)
            return saida
        if (estilo === 1 && dir - esq > Math.round(12 * escala)) {
            for (let k = 0; k < 6; ++k) {
                const semente = k * 0.618
                const passo = (fase / (2.2 + k * 0.37) + semente) % 1
                saida.push({x: esq + ((semente * 7.3 + 0.13) % 1) * (dir - esq), y: alta - alta * passo,
                            r: (1.2 + ((semente * 3.1) % 1) * 1.3) * escala, a: 0.45 * (1 - passo) * respiro})
            }
        } else if (estilo === 2 && frente) {
            for (let k = 0; k < 7; ++k) {
                const passo = (fase / 1.1 + k * 0.143) % 1
                const x = ate - passo * alta * 2.2
                if (x <= esq)
                    continue
                saida.push({x: x, y: alta / 2 + Math.sin(k * 2.1 + fase * 2) * alta * 0.25,
                            r: 1.4 * escala, a: 0.6 * (1 - passo) * respiro})
            }
        }
        return saida
    }

    // O polígono da frente da onda líquida (113457-113472): treze pontos, de cima a baixo, a frente
    // ondulando, e os lados do trecho; recortado aqui pelos cantos do corpo (a camada de 113371), a
    // cada 1/96 da altura.
    function polilinhaDaOnda() {
        const amplitude = Math.min(Math.round(3 * escala), (ate - esq) / 2)
        const ponta = []
        for (let k = 0; k <= 12; ++k)
            ponta.push(ate - amplitude + amplitude * Math.sin(k * 6.2832 / 12 * 0.9 + fase * 3.5))
        const canto = (y, em, para) => {
            if (y < em)
                return em - Math.sqrt(Math.max(0, em * em - (em - y) * (em - y)))
            if (y > alta - para)
                return para - Math.sqrt(Math.max(0, para * para - (y - alta + para) * (y - alta + para)))
            return 0
        }
        const esquerdos = []
        const direitos = []
        for (let i = 0; i <= 96; ++i) {
            const y = alta * i / 96
            const k = Math.min(Math.floor(y / alta * 12), 11)
            const xe = canto(y, cCE, cBE)
            const x = ponta[k] + (ponta[k + 1] - ponta[k]) * (y / alta * 12 - k)
            esquerdos.push(Qt.point(xe, y))
            direitos.push(Qt.point(Math.max(xe, Math.min(x, comprido - canto(y, cCD, cBD))), y))
        }
        return esquerdos.concat(direitos.reverse())
    }

    // Um círculo recortado pelo corpo: os pontos dele, os de fora da forma levados à borda dela.
    function poligonoDaPinta(p) {
        const pontos = []
        const cantos = [[cCE, cCE, cCE, -1, -1], [comprido - cCD, cCD, cCD, 1, -1],
                        [comprido - cBD, alta - cBD, cBD, 1, 1], [cBE, alta - cBE, cBE, -1, 1]]
        for (let i = 0; i < 16; ++i) {
            let x = Math.max(0, Math.min(comprido, p.x + p.r * Math.cos(i * Math.PI / 8)))
            let y = Math.max(0, Math.min(alta, p.y + p.r * Math.sin(i * Math.PI / 8)))
            for (const [cx, cy, r, sx, sy] of cantos) {
                const dx = x - cx
                const dy = y - cy
                const longe = Math.hypot(dx, dy)
                if (r > 0 && dx * sx > 0 && dy * sy > 0 && longe > r) {
                    x = cx + dx * r / longe
                    y = cy + dy * r / longe
                }
            }
            pontos.push(Qt.point(x, y))
        }
        return pontos
    }

    // Um trecho da pílula, recortado da forma inteira: ao longo de `de` a `ate`, e de `c0` a `c1`
    // no outro sentido.
    component Recorte: Item {
        property real de: 0
        property real ateAqui: 0
        property real c0: 0
        property real c1: preen.cruzado
        property color corDele: "transparent"
        clip: true
        x: preen.emPe ? c0 : de
        y: preen.emPe ? de : c0
        width: preen.emPe ? Math.max(0, c1 - c0) : Math.max(0, ateAqui - de)
        height: preen.emPe ? Math.max(0, ateAqui - de) : Math.max(0, c1 - c0)
        visible: width > 0.01 && height > 0.01
        Rectangle {
            x: -parent.x
            y: -parent.y
            width: preen.width
            height: preen.height
            topLeftRadius: preen.cCE
            topRightRadius: preen.cCD
            bottomRightRadius: preen.cBD
            bottomLeftRadius: preen.cBE
            color: parent.corDele
        }
    }

    Item {
        id: mexe
        width: preen.width
        height: preen.height
        x: preen.tremor

        // O preenchimento: com a onda líquida, a frente é o polígono do mod (113451-113472).
        Shape {
            visible: preen.estilo === 1 && preen.frente
            preferredRendererType: Shape.CurveRenderer
            ShapePath {
                strokeColor: "transparent"
                fillColor: Qt.rgba(preen.cor.r, preen.cor.g, preen.cor.b, 0.35 * preen.respiro)
                PathPolyline { path: preen.estilo === 1 && preen.frente ? preen.polilinhaDaOnda() : [] }
            }
        }
        Recorte {
            visible: !(preen.estilo === 1 && preen.frente) && width > 0.01
            de: 0
            ateAqui: preen.fim
            corDele: Qt.rgba(preen.cor.r, preen.cor.g, preen.cor.b, 0.35 * preen.respiro)
        }

        // A linha forte na borda (113476-113492); sem saber até onde vai, não há linha.
        Recorte {
            readonly property real espessura: preen.espessuraDaLinha
            visible: !preen.fill.unknown && width > 0.01
            de: 0
            ateAqui: preen.fim
            c0: !preen.emPe ? preen.height - espessura : preen.aEsquerda ? preen.width - espessura : 0
            c1: c0 + espessura
            corDele: Qt.rgba(preen.cor.r, preen.cor.g, preen.cor.b, 0.95 * preen.respiro)
        }

        // Brilho e partículas: uma luz na frente e sete pontos que ficam para trás (113512-113558).
        // A luz é um gradiente radial de `alta * 0,9` por `alta * 0,7` de raio, da cor clara a 60% no
        // centro a nada na borda (113520-113545): um círculo com o gradiente, achatado na altura.
        // shortcut: sem o desenho por GPU (os testes usam o software) o gradiente é desenhado do mesmo
        // jeito pelo QPainter; se algum dia não for, vira as seis elipses de antes. Roteiro manual 59.
        Shape {
            id: luz
            readonly property real raio: preen.alta * 0.9
            visible: preen.estilo === 2 && preen.frente
            x: preen.fim - raio
            y: preen.height / 2 - raio
            width: 2 * raio
            height: 2 * raio
            transform: Scale { origin.y: luz.raio; yScale: 0.7 / 0.9 }
            ShapePath {
                strokeColor: "transparent"
                fillGradient: RadialGradient {
                    centerX: luz.raio
                    centerY: luz.raio
                    centerRadius: luz.raio
                    focalX: luz.raio
                    focalY: luz.raio
                    GradientStop { position: 0; color: Qt.rgba(preen.clara.r, preen.clara.g, preen.clara.b, 0.6 * preen.respiro) }
                    GradientStop { position: 1; color: Qt.rgba(preen.clara.r, preen.clara.g, preen.clara.b, 0) }
                }
                startX: 2 * luz.raio
                startY: luz.raio
                PathArc { x: 0; y: luz.raio; radiusX: luz.raio; radiusY: luz.raio }
                PathArc { x: 2 * luz.raio; y: luz.raio; radiusX: luz.raio; radiusY: luz.raio }
            }
        }
        // As bolhas subindo no que está cheio (113493-113511) e as partículas que ficam para trás da luz
        // (113546-113557): círculos recortados pela forma (os dos ombros, pelo Entalhe).
        Repeater {
            model: preen.pintas.length
            Shape {
                id: pinta
                required property int index
                readonly property var p: preen.pintas[index]
                visible: p !== undefined && p.x + p.r > 0 && p.x - p.r < preen.comprido
                preferredRendererType: Shape.CurveRenderer
                ShapePath {
                    strokeColor: "transparent"
                    fillColor: pinta.p ? Qt.rgba(preen.clara.r, preen.clara.g, preen.clara.b, pinta.p.a) : "transparent"
                    PathPolyline { path: pinta.visible ? preen.poligonoDaPinta(pinta.p) : [] }
                }
            }
        }

        // Uma faixa de luz da cor correndo pelo que está cheio, a cada 1,6 s: no estilo simples, ou sem
        // saber até onde vai (aí a linha vai junto) (113559-113576).
        Item {
            id: luzCorrendo
            readonly property real fasePasso: (preen.fase / 1.6) % 1
            readonly property real faixa: Math.max(preen.cheio * 0.3, Math.round(24 * preen.escala))
            readonly property real em: -faixa + (preen.cheio + faixa) * fasePasso
            readonly property real de: Math.max(Math.min(em, preen.cheio) - preen.antes, 0)
            readonly property real ateAqui: Math.max(Math.min(Math.min(em + faixa, preen.cheio) - preen.antes, preen.comprido), 0)
            visible: preen.fill.end === 0 && (preen.fill.unknown || (preen.estilo === 0 && preen.fill.state === 2))
            // A linha primeiro e a luz por cima, como o mod (113566-113571).
            Recorte {
                readonly property real espessura: preen.espessuraDaLinha
                visible: preen.fill.unknown && width > 0.01
                de: parent.de
                ateAqui: parent.ateAqui
                c0: !preen.emPe ? preen.height - espessura : preen.aEsquerda ? preen.width - espessura : 0
                c1: c0 + espessura
                corDele: Qt.rgba(preen.cor.r, preen.cor.g, preen.cor.b, 0.95)
            }
            Recorte {
                de: parent.de
                ateAqui: parent.ateAqui
                corDele: Qt.rgba(preen.clara.r, preen.clara.g, preen.clara.b, 0.3)
            }
        }

        // Feito: um clarão sobre tudo e um visto no meio de tudo (113577-113612).
        Recorte {
            visible: preen.fill.end === 1 && preen.desdeFim < 0.45
            de: 0
            ateAqui: preen.comprido
            corDele: Qt.rgba(preen.clara.r, preen.clara.g, preen.clara.b, 0.55 * Math.max(0, 1 - preen.desdeFim / 0.45))
        }
        Item {
            id: visto
            readonly property real meio: preen.inteiro / 2 - preen.antes
            readonly property real desenhado: Math.max(0, Math.min(preen.desdeFim / 0.35, 1))
            readonly property real esmaece: preen.desdeFim < 0.8 ? 1 : Math.max(0, 1 - (preen.desdeFim - 0.8) / 0.5)
            readonly property real largura: Math.max(2, Math.round(2.5 * preen.escala))
            readonly property real primeiro: Math.min(desenhado * 2, 1)
            readonly property real segundo: Math.max(desenhado * 2 - 1, 0)
            readonly property real sc: preen.escala
            // O centro: o meio de tudo, se cair aqui; em pé, o meio da pílula.
            readonly property real cx: preen.emPe ? preen.width / 2 : meio
            readonly property real cy: preen.emPe ? meio : preen.height / 2
            visible: preen.fill.end === 1 && (preen.emPe ? meio > 0 && meio < preen.comprido : meio > 0 && meio < preen.comprido)
            // Dois traços: de (-6, 0) a (-2, 4) e de (-2, 4) a (6, -5), em unidades de escala.
            Rectangle {
                readonly property real dx: 4 * visto.sc
                readonly property real dy: 4 * visto.sc
                x: visto.cx - 6 * visto.sc
                y: visto.cy - visto.largura / 2
                width: Math.sqrt(dx * dx + dy * dy) * visto.primeiro
                height: visto.largura
                radius: height / 2
                transformOrigin: Item.Left
                rotation: Math.atan2(dy, dx) * 180 / Math.PI
                color: Qt.rgba(1, 1, 1, visto.esmaece)
            }
            Rectangle {
                readonly property real dx: 8 * visto.sc
                readonly property real dy: -9 * visto.sc
                visible: visto.segundo > 0
                x: visto.cx - 2 * visto.sc
                y: visto.cy + 4 * visto.sc - visto.largura / 2
                width: Math.sqrt(dx * dx + dy * dy) * visto.segundo
                height: visto.largura
                radius: height / 2
                transformOrigin: Item.Left
                rotation: Math.atan2(dy, dx) * 180 / Math.PI
                color: Qt.rgba(1, 1, 1, visto.esmaece)
            }
        }
    }
}
