// Um painel: a forma preta que cresce de trás da pílula até ficar sob ela, sob o item
// clicado, e o conteúdo que aparece quando ela já desceu (mod: Panel::Render, linha 31462).
// Serve a todo painel da ilha: quem o usa dá a origem, a âncora e o conteúdo.
// Medidas da tabela "Valores visuais" da especificação, em pixels a 100%.
import QtQuick
import Ilha

Item {
    id: painel

    // A parte da ilha de onde ele sai (a pílula) e o meio do item clicado.
    property rect origem
    property real ancora: 0
    // A borda da origem de onde ele sai, como SurfaceScene::Edge: 2 para baixo (o comum),
    // 1 para cima (na metade de baixo da tela), 8 e 4 para o lado (a pílula em pé).
    property int lado: 2
    property bool aberto: false
    // O nível das animações (molas::Level).
    property int nivel: 0
    // O conteúdo; o painel tem o tamanho que ele pede (implicitWidth e implicitHeight).
    property Component conteudo
    signal pressionado()
    readonly property alias mouseNele: mouse.hovered
    // O conteúdo criado, ou nulo.
    readonly property alias item: caixa.item

    readonly property int distanciaDaOrigem: 8
    property int espacoInterno: 16
    // Um lugar fixo (o aviso num ponto da tela), em vez de sob a origem; e o raio dos cantos
    // na origem (o meio da altura dela: a pílula).
    property var lugar: null
    // O lugar fixo é colado à origem (o aviso logo sob a ilha): sai dela e volta para ela.
    property bool lugarNaOrigem: false
    // A origem é uma ilha encostada na borda da tela (um entalhe, a Barra).
    property bool origemNaBorda: false
    property real raioInicial: origem.height / 2
    // 26 saindo de trás da pílula; 16 caindo de um item da Barra.
    property int raio: 26
    property color cor: "black"
    property color borda: Qt.rgba(1, 1, 1, 0.1)
    // O vidro (decisão 0006): `cor` passa a ser a tinta sobre o desfoque, sem a borda de um traço, e a luz
    // vem de Vidro. Sem aparência, nada disso.
    property QtObject aparencia: null
    readonly property bool vidro: aparencia !== null && aparencia.glassOn
    // A forma que o KWin desfoca: a que está desenhada agora, ou nulo (mod: Panel::Render, 31642-31648).
    // Só o que o recorte deixa ver: o desfoque por cima da ilha borrava o que ela mostra.
    readonly property var formaDoVidro: {
        if (!vidro || !forma.visible)
            return null
        const corta = cortado
        const x = corta ? Math.max(forma.x, recorte.x) : forma.x, y = corta ? Math.max(forma.y, recorte.y) : forma.y
        const largura = (corta ? Math.min(forma.x + forma.width, recorte.x + recorte.width) : forma.x + forma.width) - x
        const altura = (corta ? Math.min(forma.y + forma.height, recorte.y + recorte.height) : forma.y + forma.height) - y
        if (largura <= 0 || altura <= 0)
            return null
        return {x: x, y: y, largura: largura, altura: altura, raio: corta ? Math.min(forma.radius, largura / 2, altura / 2) : forma.radius, ombro: -1,
                esquerda: false, direita: false, opacidade: 1}
    }
    // O desfoque dos dois flancos (o que o painel mostra ao lado da pílula enquanto abre para os lados).
    readonly property var flancosDoVidro: {
        if (!vidro || !forma.visible || !emVolta)
            return []
        const partes = []
        for (const f of [flanco(true), flanco(false)]) {
            const x = Math.max(forma.x, f.x), y = Math.max(forma.y, f.y)
            const largura = Math.min(forma.x + forma.width, f.x + f.width) - x
            const altura = Math.min(forma.y + forma.height, f.y + f.height) - y
            if (largura > 0 && altura > 0)
                partes.push({x: x, y: y, largura: largura, altura: altura, raio: Math.min(forma.radius, largura / 2, altura / 2),
                             ombro: -1, esquerda: false, direita: false, opacidade: 1})
        }
        return partes
    }
    // O tamanho do painel inteiro: o conteúdo, o espaço interno e o raio, medidos a 100%,
    // crescem juntos (mod: Panel::Prepare(scale), 31211; o raio, 31563).
    property real escala: 1
    // Pelo menos desta largura, com o conteúdo no meio (painéis na largura da ilha; mod:
    // m_minWidth, 31197, e o conteúdo centrado, 31606).
    property real larguraMinima: 0

    // Onde ele fica aberto: sob o item, sem passar das pontas da pílula; no meio dela
    // quando é mais largo que ela (mod: Panel::CenterWanted).
    // O tamanho que o conteúdo pede, com as margens.
    readonly property real margem: espacoInterno * escala
    readonly property size conteudoAMostra: Qt.size((caixa.item ? caixa.item.implicitWidth : 0) * escala,
                                                    (caixa.item ? caixa.item.implicitHeight : 0) * escala)
    readonly property size tamanho: Qt.size(Math.max(Math.round(conteudoAMostra.width + 2 * margem), Math.round(larguraMinima)),
                                            Math.round(conteudoAMostra.height + 2 * margem))
    readonly property rect alvo: {
        if (lugar)
            return lugar
        const largura = tamanho.width
        const altura = tamanho.height
        const de = origem.x + largura / 2
        const ate = origem.x + origem.width - largura / 2
        const meio = de <= ate ? Math.max(de, Math.min(ancora, ate)) : origem.x + origem.width / 2
        // Menus e painéis mantêm uma pequena folga da moldura do monitor, mesmo quando a origem
        // está colada a uma borda (o menu rápido do KRunner/Plasma não deve tocar o vidro da tela).
        const folgaDaTela = 10
        const xMin = Math.min(folgaDaTela, Math.max(0, width - largura))
        const yMin = Math.min(folgaDaTela, Math.max(0, height - altura))
        const xMax = Math.max(xMin, width - largura - folgaDaTela)
        const yMax = Math.max(yMin, height - altura - folgaDaTela)
        // Para o lado, ao lado da origem e no meio da altura dela (mod: AnchorPanel, 117909).
        if (lado === 8 || lado === 4) {
            const desejadoX = lado === 8 ? origem.x + origem.width + distanciaDaOrigem
                                          : origem.x - distanciaDaOrigem - largura
            return Qt.rect(Math.max(xMin, Math.min(desejadoX, xMax)),
                           Math.max(yMin, Math.min(Math.round(origem.y + (origem.height - altura) / 2), yMax)),
                           largura, altura)
        }
        const x = Math.max(xMin, Math.min(Math.round(meio - largura / 2), xMax))
        const desejadoY = lado === 1 ? origem.y - distanciaDaOrigem - altura
                                     : origem.y + origem.height + distanciaDaOrigem
        return Qt.rect(x, Math.max(yMin, Math.min(desejadoY, yMax)), largura, altura)
    }

    // Para os lados logo; para baixo um instante depois, um pouco mais devagar; sem passar
    // do tamanho. Ao fechar, primeiro para cima e, sumido o conteúdo, para dentro.
    Mola {
        id: lados
        target: painel.aberto ? 1 : 0
        seconds: painel.aberto ? panelWidthSeconds * 0.9 : panelCloseSeconds
        level: painel.nivel
    }
    Mola {
        id: baixo
        target: painel.aberto ? 1 : 0
        seconds: painel.aberto ? panelHeightSeconds * 0.9 : panelCloseSeconds
        level: painel.nivel
    }
    property real espera: 0
    onAbertoChanged: {
        // Sem animações não espera: desce junto (mod: 31355-31358).
        if (aberto && nivel < 2 && lados.value <= 0.01 && baixo.value <= 0.01)
            espera = baixo.panelHeightDelay
    }
    readonly property bool emMovimento: lados.moving || baixo.moving
    // Quanto já saiu da origem (a mola dos lados), de -0,05 a 1,08: o `aviso` do mod, BannerMorph (75456).
    readonly property real saida: Math.max(-0.05, Math.min(lados.value, 1.08))

    function avancar(segundos) {
        if (aberto) {
            lados.advance(segundos)
            const depoisDaEspera = segundos - espera
            espera = Math.max(0, -depoisDaEspera)
            if (depoisDaEspera > 0)
                baixo.advance(depoisDaEspera)
        } else {
            baixo.advance(segundos)
            if (baixo.value <= baixo.panelContentsFrom)
                lados.advance(segundos)
        }
    }

    // O painel entra e sai pela borda da ilha, sem passar por cima dela: a forma é cortada nessa borda. A
    // ilha é outra janela, por baixo desta, e sem o corte a forma (e o desfoque dela) cobria o que a ilha
    // mostra enquanto abria e fechava. Vale sempre com a ilha encostada na borda da tela (os entalhes e a
    // Barra) e, na pílula solta, para o painel que cabe na largura dela.
    readonly property bool dentroDaOrigem: (!lugar || lugarNaOrigem) && (origemNaBorda || (lado === 8 || lado === 4
        ? alvo.y >= origem.y - 1 && alvo.y + alvo.height <= origem.y + origem.height + 1
        : alvo.x >= origem.x - 1 && alvo.x + alvo.width <= origem.x + origem.width + 1)) // 1 px: os arredondamentos
    // O painel maior que a pílula solta (issue 142): cortado na mesma borda, e o que ele mostra ao lado da
    // pílula enquanto abre para os lados (mod: Panel::Render, os lados antes de descer) vai em dois flancos, um de
    // cada lado dela. Por cima da pílula, nada.
    // shortcut: o buraco é o retângulo da pílula, não a forma redonda dela, e o desfoque de cada flanco tem os
    // quatro cantos redondos: nas pontas da pílula ficam cantos de poucos pixels sem painel ou sem desfoque, por
    // um ou dois décimos de segundo. Uma máscara com a forma dela só existe na GPU (e os testes são por software).
    readonly property bool emVolta: (!lugar || lugarNaOrigem) && !dentroDaOrigem
    readonly property bool cortado: dentroDaOrigem || emVolta
    // O lugar de um flanco: a faixa da pílula (da borda da origem para o lado dela), antes ou depois dela.
    function flanco(primeiro) {
        const o = origem
        let x0, x1, y0, y1
        if (lado === 2 || lado === 1) {
            y0 = lado === 2 ? 0 : o.y
            y1 = lado === 2 ? o.y + o.height : height
            x0 = primeiro ? 0 : o.x + o.width
            x1 = primeiro ? o.x : width
        } else {
            x0 = lado === 8 ? 0 : o.x
            x1 = lado === 8 ? o.x + o.width : width
            y0 = primeiro ? 0 : o.y + o.height
            y1 = primeiro ? o.y : height
        }
        return Qt.rect(x0, y0, Math.max(0, x1 - x0), Math.max(0, y1 - y0))
    }
    component Flanco: Item {
        id: flanco
        property bool primeiro: false
        readonly property rect lugar: painel.flanco(primeiro)
        clip: true
        visible: painel.emVolta && forma.visible
        x: lugar.x
        y: lugar.y
        width: lugar.width
        height: lugar.height
        Rectangle {
            // A forma do painel, sem o conteúdo (que só existe além da borda) nem a luz do vidro (um décimo de
            // segundo não a mostra), nas coordenadas do painel.
            x: forma.x - flanco.x
            y: forma.y - flanco.y
            width: forma.width
            height: forma.height
            radius: forma.radius
            color: painel.cor
            Rectangle {
                anchors.fill: parent
                radius: parent.radius
                color: "transparent"
                border.width: 1
                border.color: painel.borda
            }
        }
    }
    Flanco {
        objectName: "flancoAntes"
        primeiro: true
    }
    Flanco {
        objectName: "flancoDepois"
    }
    Item {
        id: recorte
        objectName: "recorteDoPainel"
        clip: painel.cortado
        // Só a borda da origem corta; dos outros lados, bem além da tela (quem corta ali é a janela).
        readonly property int longe: 2 * Math.max(painel.width, painel.height, 1)
        x: painel.lado === 8 ? painel.origem.x + painel.origem.width : -longe
        y: painel.lado === 2 ? painel.origem.y + painel.origem.height : -longe
        width: (painel.lado === 4 ? painel.origem.x : longe) - x
        height: (painel.lado === 1 ? painel.origem.y : longe) - y

        Item {
            // Os filhos seguem nas coordenadas do painel.
            x: -recorte.x
            y: -recorte.y
            width: painel.width
            height: painel.height

            SombraDoVidro {
                objectName: "sombraDoPainel"
                visible: painel.vidro && painel.aparencia.glassLightOn && painel.aparencia.glassRimOn && forma.visible && forma.aMostra
                forma: Qt.rect(forma.x, forma.y, forma.width, forma.height)
                raio: forma.radius
            }

            Rectangle {
                id: forma
                objectName: "formaDoPainel"

                readonly property real tx: Math.max(-0.05, Math.min(lados.value, 1.08))
                readonly property real ty: Math.max(-0.05, Math.min(baixo.value, 1.08))
                readonly property real descida: Math.max(0, Math.min(ty, 1))
                readonly property real raioDaOrigem: painel.raioInicial
                // Algum pedaço da forma além do corte. Toda atrás da ilha, a luz do vidro nem é desenhada (o desenho
                // por software não a corta e deixava o contorno dela sobre a pílula).
                readonly property bool aMostra: !painel.cortado || (x + width > recorte.x && x < recorte.x + recorte.width
                                                                     && y + height > recorte.y && y < recorte.y + recorte.height)

                visible: painel.aberto || painel.emMovimento
                x: painel.origem.x + (painel.alvo.x - painel.origem.x) * tx
                y: painel.origem.y + (painel.alvo.y - painel.origem.y) * ty
                width: painel.origem.width + (painel.alvo.width - painel.origem.width) * tx
                height: painel.origem.height + (painel.alvo.height - painel.origem.height) * ty
                radius: Math.max(0, Math.min(raioDaOrigem + (painel.raio * painel.escala - raioDaOrigem) * descida,
                                             Math.min(width, height) / 2))
                color: painel.cor
                clip: true

                HoverHandler {
                    id: mouse
                }
                // A luz do vidro, por baixo do conteúdo.
                Vidro {
                    objectName: "vidroDoPainel"
                    anchors.fill: parent
                    visible: painel.vidro && forma.aMostra
                    aparencia: painel.aparencia
                    raio: forma.radius
                    luz: painel.aparencia.glassLightOn && painel.aparencia.glassRimOn
                    brilhoDoTopo: painel.aparencia.glassRimOn
                    aro: true
                    aroEscuro: !painel.aparencia.glassRimOn
                }

                // Fica com os cliques do painel: o de fora, que o fecha, é o que não chega aqui.
                MouseArea {
                    anchors.fill: parent
                    acceptedButtons: Qt.AllButtons
                    onPressed: painel.pressionado()
                }

                // Do tamanho do painel aberto, no lugar dele: a forma, ao crescer, o descobre.
                Loader {
                    id: caixa
                    x: painel.alvo.x + Math.round((painel.alvo.width - painel.conteudoAMostra.width) / 2) - forma.x
                    y: painel.alvo.y + Math.round(painel.margem) - forma.y
                    scale: painel.escala
                    transformOrigin: Item.TopLeft
                    sourceComponent: painel.conteudo
                    opacity: Math.max(0, Math.min((forma.descida - baixo.panelContentsFrom)
                                                  / (1 - baixo.panelContentsFrom), 1))
                    enabled: painel.aberto
                }

                // Borda interna de 1 px: a cor do texto a 10%.
                Rectangle {
                    anchors.fill: parent
                    radius: parent.radius
                    color: "transparent"
                    border.width: 1
                    border.color: painel.borda
                }
            }
        }
    }
}
