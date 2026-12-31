// A superfície de uma ilha: a forma que vai da pílula à linha, a folga até a
// borda da tela e a folga para a pílula passar um pouco do tamanho ao abrir.
// Medidas da tabela "Valores visuais" da especificação, em pixels a 100%.
import QtQuick
import Ilha

Item {
    id: superficie

    required property QtObject modelo
    // As opções da aba Animações. A velocidade multiplica o passo de tempo.
    readonly property real velocidade: modelo.animationSpeed / 100
    readonly property int nivel: modelo.animationLevel
    // A duração de uma animação por tempo na velocidade escolhida.
    function duracao(ms) { return ms / velocidade }
    // Um ícone da bandeja arrastado da lista do painel e solto em (x, y) da pílula: fixado lá.
    function soltaNaBandeja(id, x, y) { return pilula.soltaNaPilula(id, x, y) }

    // O entalhe desta superfície (mod: uma Island por entalhe); nulo: a ilha inteira. O estado
    // de pílula e linha é da parte; as opções e a aparência são sempre da ilha.
    property QtObject entalhe: null
    readonly property QtObject parte: entalhe ?? modelo
    readonly property bool emEntalhe: entalhe !== null
    // 0 esquerda, 1 meio, 2 direita: os dos lados encostam no canto da tela.
    readonly property int lugar: entalhe ? entalhe.place : 1
    // Mod: kNotchMinWidth, a largura do entalhe sem itens.
    readonly property int larguraMinimaDoEntalhe: Math.round(56 * aparencia.scale)
    // O corpo cresce com os itens até quase tocar o vizinho (NotchBodyMax, 106799): o resto rola
    // (Pilula.larguraMaximaDoConteudo).
    readonly property int larguraDoCorpo: emEntalhe ? Math.max(pilula.larguraAberta, larguraMinimaDoEntalhe)
                                                    : pilula.larguraAberta
    // A curva ao lado do entalhe, junto à borda da tela.
    readonly property int ombro: emEntalhe ? modelo.notchShoulder : 0
    readonly property real meioDoCorpo: pilulaAberta.x + pilulaAberta.width / 2
    readonly property real meioDaAltura: pilulaAberta.y + pilulaAberta.height / 2

    readonly property QtObject aparencia: modelo.look
    readonly property int larguraDaLinha: 72
    readonly property int larguraDaLinhaSobOMouse: 96
    readonly property int alturaDaLinha: 5
    readonly property int crescimentoDaLinha: 3
    // O que está tocando na linha minimizada (islandMusicLine; mod: MusicLineWanted, 103268,
    // e MusicLineRect, 27964): enquanto toca, a linha vira uma pílula fina de 18 com a capa
    // de 12 e as barras do visualizador a 3/4 do tamanho delas ao lado (kMusicLineBarsScale,
    // 27943; MusicLineContent, 27956), encostada na borda, com a cor da pílula. Nem nos
    // entalhes, na Barra e em pé (o mod também não).
    // Sem olhar se está minimizada: a forma já pesa linha e pílula pela abertura, e assim a
    // pílula fina cresce até a pílula (e volta) sem virar a linha cinza no caminho.
    // A música quer aparecer (mod: MusicLineWanted, 103253): na linha da ilha, ou, na Barra, junto
    // da hora da pílula pequena. Sozinha, é a pílula fina; com a hora ou um timer (a pílula
    // pequena de relogioEscondido), a capa e as barras vão antes dele (103485-103495).
    readonly property bool querMusica: !emEntalhe && !emPe && !barraEmPe && modelo.media.musicLineShown
                                       && (barra ? relogioEscondido : parte.hasMedia && parte.lineOpens)
    readonly property bool musicaNaLinha: querMusica && !relogioEscondido
    readonly property bool musicaNoRelogio: querMusica && relogioEscondido
    readonly property int espessuraDaMusica: Math.round(18 * aparencia.scale)
    readonly property int ladoDaCapaNaLinha: Math.round(12 * aparencia.scale)
    // A capa e as barras antes da hora, e o espaço entre eles e o que vem depois (mod: 103489-103491).
    readonly property real espacoDaMusica: querMusica ? Math.round(18 * aparencia.scale) + barrasNaLinha.implicitWidth
                                                             + Math.round(8 * aparencia.scale) : 0
    readonly property int larguraDaMusica: Math.round(18 * aparencia.scale) + barrasNaLinha.implicitWidth + Math.round(20 * aparencia.scale)
    // A faixa junto à borda que traz a ilha de volta (opção "largura da área que traz de volta");
    // com islandZoneAsPill, ao menos do comprimento da pílula aberta (mod: ActivationLength, 74343).
    readonly property int larguraDaFaixa: modelo.zoneAsPill
        ? Math.max(modelo.activationWidth, emPe ? tamanhoAberto.height : larguraDoCorpo) : modelo.activationWidth

    // Só o relógio ao esconder (islandHideClock; mod: HiddenClockRect, 103446): a linha, ou a
    // Barra escondida pelo atalho, vira uma pílula pequena com a hora, da altura da pílula, larga
    // como a hora e as pontas redondas, no meio dela. Colada na borda (islandHideClockEdge, 103496):
    // fina como o texto, e passando da borda o quanto é fina, para só os cantos de longe aparecerem
    // redondos. Volta com o mouse, como a linha. Na Barra em pé, larga como ela e no meio da
    // lateral (103468); a largura do relógio é então ao longo da barra.
    readonly property bool relogioEscondido: !emEntalhe && modelo.hiddenClock
    readonly property bool relogioEmPe: relogioEscondido && barraEmPe
    readonly property bool fechada: parte.minimized || relogioEscondido
    // Junto à borda (islandHideClockEdge); o lugar da pílula pequena vale também com ela escondida.
    readonly property bool bordaDoRelogio: modelo.hideClockEdge && !barraEmPe
    readonly property bool relogioNaBorda: relogioEscondido && bordaDoRelogio
    // Um timer correndo minimizada (islandTimerLine; mod: TimerLineWanted, 103237): o anel antes
    // do tempo, laranja como o do painel (HiddenRingSize, 74138, e 103479).
    readonly property int anelDoTimer: modelo.timerLine
        ? Math.round(Math.min(Math.max(pilulaAberta.height - 10 * aparencia.scale, 10 * aparencia.scale), 18 * aparencia.scale)) : 0
    readonly property int espacoDoAnel: modelo.timerLine ? Math.round(6 * aparencia.scale) : 0
    readonly property real larguraDoRelogio: relogioEmPe
        ? Math.max(Math.ceil(horaEscondida.implicitHeight) + 16 * aparencia.scale, pilulaAberta.width * 0.75)
        : Math.min(Math.ceil(horaEscondida.implicitWidth) + anelDoTimer + espacoDoAnel + espacoDaMusica
                   + Math.max(pilulaAberta.height, 24 * aparencia.scale), pilulaAberta.width)
    readonly property real alturaDoRelogio: relogioEmPe ? pilulaAberta.width
        : bordaDoRelogio ? Math.min(pilulaAberta.height, Math.max(Math.ceil(horaEscondida.implicitHeight) + 6 * aparencia.scale,
                                                                  anelDoTimer, querMusica ? espessuraDaMusica : 0))
        : pilulaAberta.height
    // O que aparece dela: junto à borda, ou no lugar da pílula.
    readonly property real yDoRelogio: !bordaDoRelogio ? pilulaAberta.y : emBaixo ? height - alturaDoRelogio : 0
    // Onde a pílula pequena fica, ou ficaria: o que o estado das janelas olha para saber se há uma
    // janela sobre ela (mod: HiddenClockCovered, 103515; m_hiddenClockScreen). Só na ilha.
    readonly property rect lugarDoRelogio: barra || barraEmPe ? pilulaAberta
        : Qt.rect(Math.round(meioDoCorpo - larguraDoRelogio / 2), yDoRelogio, larguraDoRelogio, alturaDoRelogio)

    // Afastada (tela cheia, ou a Barra escondida pelo atalho): some e não recebe o mouse.
    opacity: modelo.away ? 0 : 1
    Behavior on opacity { enabled: superficie.nivel < 2; NumberAnimation { duration: superficie.duracao(200) } }
    // A opacidade da linha (opção), que vai a zero devagar quando a linha apaga e volta logo.
    property real opacidadeDaLinha: parte.lineOpacity
    Behavior on opacidadeDaLinha {
        enabled: superficie.nivel < 2
        NumberAnimation { duration: superficie.duracao(superficie.parte.lineFaded ? 2000 : 150) }
    }

    // Onde a pílula fica aberta. A forma desenhada passa disso em até 10% ao abrir.
    readonly property rect pilulaAberta: barra ? areaDaBarra
        : emEntalhe ? Qt.rect(lugar === 0 ? 0 : lugar === 2 ? width - larguraDoCorpo : (width - larguraDoCorpo) / 2,
                              0, larguraDoCorpo, pilula.alturaAberta)
        : Qt.rect(dentro.x, dentro.y, tamanhoAberto.width, tamanhoAberto.height)

    // A ilha inteira, solta no seu lugar da tela (aba Posição): em pé numa lateral, ou com a
    // pílula no fundo da superfície na metade de baixo (a linha fica na borda de baixo).
    // O anel com a carga da bateria vale na pílula e no entalhe da bateria (ou em todos), não na Barra
    // nem com só o relógio (mod: BatteryRingHere, 75088, e 108791).
    readonly property bool anelDaBateria: modelo.fill.ring > 0 && !barra && modelo.fill.ringPercent >= 0
        && (modelo.fill.ring === 2 || parte.inBatteryNotch) && !relogioEscondido
    readonly property bool solta: !barra && !emEntalhe
    readonly property bool emPe: solta && modelo.upright
    readonly property bool emBaixo: solta && modelo.atBottom
    readonly property bool aEsquerda: modelo.placeX < 0.5
    // De lado: a pílula em pé ou a Barra em pé, e em qual lateral.
    readonly property bool deLado: emPe || barraEmPe
    readonly property bool deLadoAEsquerda: barraEmPe ? modelo.barSide === 1 : aEsquerda
    // A distância das bordas da tela (opção), entre a pílula e a borda da superfície.
    readonly property int margem: solta ? modelo.edgeGap : 0
    // Em pé (mod: kVerticalPillWidth, 106617): 46 de largura e, ao longo, os itens e as pontas.
    readonly property size tamanhoAberto: emPe
        ? Qt.size(modelo.uprightWidth, pilula.larguraAberta)
        : Qt.size(pilula.larguraAberta, pilula.alturaAberta)
    // O canto da pílula aberta na tela, e o da superfície, que o aplicativo leva às margens.
    readonly property point naTela: {
        modelo.placeX; modelo.placeY; modelo.edgeGap
        return modelo.pillOrigin(tela, tamanhoAberto)
    }
    readonly property point preferido: Qt.point(
        emPe ? (aEsquerda ? margem : width - margem - tamanhoAberto.width) : (width - tamanhoAberto.width) / 2,
        emPe ? (height - tamanhoAberto.height) / 2 : emBaixo ? height - margem - tamanhoAberto.height : margem)
    // Arrastando, a superfície cobre a tela e a pílula vai aonde o mouse a leva.
    readonly property bool arrastando: solta && modelo.dragging
    // Chegando de outra tela (aba Monitores; mod: m_monitorMove, 108225): a pílula entra a
    // `vindoDe` do seu lugar e desliza até ele (mod: kOpenSeconds × 1,6), cobrindo a tela.
    property point vindoDe: Qt.point(0, 0)
    readonly property bool deslizando: solta && deslize.value > 0.001
    function chegaDe(desvio) {
        vindoDe = desvio
        deslize.value = 1
    }
    readonly property bool cobreATela: arrastando || deslizando
    readonly property point origem: cobreATela || !solta ? Qt.point(0, 0)
        : Qt.point(noEixo(modelo.placeX, naTela.x, preferido.x, width, tela.width),
                   noEixo(modelo.placeY, naTela.y, preferido.y, height, tela.height))
    readonly property point dentro: arrastando ? naTela
        : deslizando ? Qt.point(Math.round(naTela.x + vindoDe.x * deslize.value),
                                Math.round(naTela.y + vindoDe.y * deslize.value))
        : Qt.point(Math.abs(modelo.placeX - 0.5) < 0.001 ? preferido.x : naTela.x - origem.x,
                   Math.abs(modelo.placeY - 0.5) < 0.001 ? preferido.y : naTela.y - origem.y)
    // No meio de um eixo o compositor centra a superfície; fora dele, ela vai até onde a
    // pílula pede, sem sair da tela.
    function noEixo(fracao, pilulaNaTela, pilulaDentro, tamanho, total) {
        if (Math.abs(fracao - 0.5) < 0.001)
            return Math.floor((total - tamanho) / 2)
        return Math.max(0, Math.min(Math.round(pilulaNaTela - pilulaDentro), total - tamanho))
    }

    // O estilo Barra (mod: kBarHeight, kVerticalPillWidth): a tela de ponta a ponta, com 28 de
    // altura no topo ou 46 de largura em pé em uma lateral, sem distância da borda.
    property size tela: Qt.size(1920, 1080)
    readonly property bool barra: modelo.bar
    // modelo.barSide: 0 topo, 1 esquerda, 2 direita. modelo.barAlign: 1 começo, 2 meio, 3 fim.
    readonly property bool barraEmPe: barra && modelo.barSide !== 0
    readonly property int alturaDaBarra: 28
    readonly property int larguraDaBarraEmPe: 46
    readonly property rect areaDaBarra: !barraEmPe ? Qt.rect(0, 0, tela.width, alturaDaBarra)
        : Qt.rect(modelo.barSide === 2 ? width - larguraDaBarraEmPe : 0, 0,
                  larguraDaBarraEmPe, tela.height)
    // Os cantos de dentro, onde a barra encontra a tela. A barra transparente não os desenha.
    readonly property int raioDeDentro: modelo.barInnerRadius
    readonly property bool barraCheia: barra && !modelo.barTransparent
    // Quanto o meio do conteúdo sai do meio da barra, ao longo dela (mod: linha 106522). Com o
    // relógio no meio da tela, o conteúdo já vai de ponta a ponta (Pilula.disposicao); rolando,
    // ele é o que cabe entre as pontas, no meio (mod: 106556).
    readonly property real comprimentoDaBarra: barraEmPe ? tela.height : tela.width
    readonly property real desvioNaBarra: {
        if (pilula.rolando)
            return 0
        const comprimento = comprimentoDaBarra
        const conteudo = pilula.larguraAberta - 2 * pilula.espacoNasPontas
        const ponta = pilula.espacoNasPontas
        const comeco = modelo.barAlign === 1 ? ponta
            : modelo.barAlign === 2 ? Math.max(ponta, Math.round((comprimento - conteudo) / 2))
            : comprimento - ponta - conteudo
        return comeco + conteudo / 2 - comprimento / 2
    }
    // Gurim OS: onde começam os itens da barra deitada; rolando, eles a ocupam inteira.
    readonly property real inicioDosItens: pilula.rolando ? comprimentoDaBarra / 2
        : comprimentoDaBarra / 2 + desvioNaBarra - (pilula.larguraAberta - 2 * pilula.espacoNasPontas) / 2
    // O espaço que os itens têm antes de rolar (mod: `room`, 106457, 106472 e 106503): a pílula solta
    // para antes das bordas da tela (a folga delas e mais 24, 106458); o entalhe, antes do vizinho
    // (kNotchTouchGap, 14804); a Barra, entre as suas pontas redondas.
    readonly property real larguraMaximaDosItens: {
        if (barra)
            return Math.max(0, comprimentoDaBarra - pilula.espessura)
        const pontas = 2 * (pilula.pontasDaRolagem + pilula.espacoNasPontas)
        if (emEntalhe) {
            modelo.notchWanted
            return Math.max(0, modelo.notchBodyMax(lugar, tela.width, Math.round(8 * aparencia.scale)) - pontas)
        }
        // (Com a sombra do vidro, a folga dela dos dois lados, se for maior que os 24.)
        return Math.max(0, (deLado ? tela.height : tela.width) - 2 * margem - Math.max(Math.round(24 * aparencia.scale), 2 * folgaDaSombra) - pontas)
    }
    // O quanto o entalhe quer de corpo com todos os itens (m_notchWanted, 106463): os vizinhos o usam
    // para saber o que sobra.
    readonly property real corpoQueOEntalheQuer: emEntalhe
        ? Math.max(Math.round(pilula.itensPostos.largura) + 2 * pilula.espacoNasPontas, larguraMinimaDoEntalhe) : 0
    onCorpoQueOEntalheQuerChanged: contaOEntalhe()
    // A sombra do vidro com "luz e sombra" sai da forma até aqui (SombraDoVidro): a janela deixa a folga.
    readonly property int folgaDaSombra: aparencia.glassLightOn ? 12 : 0
    readonly property int folgaDosLados: Math.max(Math.ceil(0.05 * Math.abs(pilula.larguraAberta - larguraDaLinha)), folgaDaSombra)
    readonly property int folgaDeBaixo: Math.max(4, folgaDaSombra)

    // Região de entrada: a pílula aberta, ou a faixa da linha. O resto deixa os cliques passarem.
    // A faixa continua valendo enquanto o mouse que abriu a ilha não sai dela; o mouse que
    // chega nela com a ilha já aberta não a traz de volta (a folga de 6 px deixa clicar).
    property bool mouseAbriuPelaFaixa: false
    Connections {
        target: superficie.parte
        function onMinimizedChanged() {
            superficie.mouseAbriuPelaFaixa = !superficie.parte.minimized && mouseNaFaixa.hovered
        }
    }
    // Deixando os cliques passarem (islandClickThroughKey; mod: ApplyClickThrough, 104548), nada.
    readonly property bool semEntrada: modelo.away || modelo.clickThrough
    readonly property rect areaDaPilula: fechada || semEntrada ? Qt.rect(0, 0, 0, 0) : pilulaAberta
    // Gurim OS: o estilo Painel, com a faixa do menu global à esquerda (FaixaDoMenu). O menuGlobal vem
    // do aplicativo (contexto); nos testes, sem ele, a faixa não aparece.
    readonly property QtObject menuGlobal: typeof menuGlobalDaIlha !== "undefined" ? menuGlobalDaIlha : null
    readonly property bool comMenuGlobal: modelo.panelMode && !barraEmPe && menuGlobal !== null && entalhe === null
    // O menu do logo: um widget independente do menu global (BotaoDoSistema), com fonte (SystemMenu),
    // superfície do menu aberto e área de clique próprias. Existe no Painel mesmo sem o menu global
    // (serviço do menu de outro dono, app sem menu, menu global que falhou ao carregar).
    readonly property QtObject menuDoSistema: typeof menuDoSistemaDaIlha !== "undefined" ? menuDoSistemaDaIlha : null
    readonly property bool comMenuDoSistema: modelo.panelMode && !barraEmPe && entalhe === null && menuDoSistema !== null
    // Onde o logo recebe cliques: o botão inteiro, do canto da tela (x = 0) à divisão, sempre que ele
    // existe, sem depender da faixa do menu do app.
    readonly property rect areaDoBotaoDoSistema: comMenuDoSistema
        ? Qt.rect(botaoDoSistemaCarga.x, 0, botaoDoSistema.width, botaoDoSistema.height)
        : Qt.rect(0, 0, 0, 0)
    // Onde a faixa do menu do app em foco recebe cliques (só quando ela está à mostra).
    readonly property rect areaDoMenuGlobal: comMenuGlobal && faixaDoMenu.visible
        ? Qt.rect(faixaDoMenuCarga.x, 0, faixaDoMenu.width, faixaDoMenu.height)
        : Qt.rect(0, 0, 0, 0)
    readonly property rect areaDaLinha: ((parte.minimized && parte.lineOpens) || mouseAbriuPelaFaixa || relogioEscondido)
                                        && !semEntrada
                                        ? Qt.rect(faixa.x, faixa.y, faixa.width, faixa.height)
                                        : Qt.rect(0, 0, 0, 0)

    // Largura com a mesma paridade da pílula, para ela cair em pixels inteiros.
    width: {
        if (cobreATela)
            return tela.width
        // Em pé, ao lado: a engrenagem, a dica e a bolha da saída (mod: 117031). A largura da
        // maior dica e do maior nome de saída fica reservada, como deitada: crescer com o
        // mouse em cima mudaria o que está sob ele.
        const aoLado = Math.max(engrenagem.visible ? alcanceDaEngrenagem(engrenagem.width) : 0,
                                (aparencia.tips && pilula.maiorDica !== "" || dica.visible) ? folgaDaEngrenagem + Math.max(medidaDaDica.width, dica.visible ? dica.width : 0) : 0,
                                larguraDaBolhaDeTexto > 0 ? alcanceDaEngrenagem(larguraDaBolhaDeTexto) : 0)
        if (emPe)
            return margem + tamanhoAberto.width + Math.max(folgaDeBaixo, aoLado)
        if (barra)
            return !barraEmPe ? tela.width : larguraDaBarraEmPe + Math.max(raioDeDentro, folgaDaSombra, aoLado)
        if (emEntalhe) {
            // O corpo, a curva de cada lado livre, e o que sai dele: a faixa, a dica, a engrenagem.
            const lados = lugar === 1 ? 2 : 1
            const largura = Math.max(larguraDoCorpo + lados * Math.max(ombro, folgaDosLados), larguraDaFaixa,
                                     Math.ceil((lados - 1) * 2 * pilula.afastamentoDaMaiorDica + medidaDaDica.width),
                                     engrenagem.visible ? larguraComFolga(engrenagem.width) : 0, larguraComFolga(larguraDaBolhaDeTexto))
            // Nunca mais larga que a tela: o corpo no limite (NotchBodyMax) deixa só a curva e a distância do vizinho.
            const par = lugar === 1 ? largura + (largura - larguraDoCorpo) % 2 : largura
            return Math.max(larguraDoCorpo + lados * ombro, Math.min(par, lugar === 1 ? tela.width - (tela.width - larguraDoCorpo) % 2 : tela.width))
        }
        // Fora do meio da tela, cabe também a distância das bordas dos dois lados.
        const largura = Math.max(pilula.larguraAberta + 2 * folgaDosLados, larguraDaFaixa,
                                 Math.ceil(2 * pilula.afastamentoDaMaiorDica + medidaDaDica.width),
                                 engrenagem.visible ? larguraComFolga(engrenagem.width) : 0, larguraComFolga(larguraDaBolhaDeTexto),
                                 Math.abs(modelo.placeX - 0.5) < 0.001 ? 0 : pilula.larguraAberta + 2 * margem)
        // Nunca mais larga que a tela: a pílula no limite (Pilula.larguraMaximaDoConteudo) deixa só 24 de folga.
        return Math.max(pilula.larguraAberta, Math.min(largura + (largura - pilula.larguraAberta) % 2,
                                                       tela.width - (tela.width - pilula.larguraAberta) % 2))
    }
    height: cobreATela ? tela.height
        : barraEmPe ? tela.height
        : emPe ? Math.max(tamanhoAberto.height, Math.min(tela.height,
                          Math.max(tamanhoAberto.height + 2 * Math.ceil(0.05 * Math.abs(tamanhoAberto.height - larguraDaLinha)),
                                   larguraDaFaixa, engrenagem.visible ? larguraComFolga(engrenagem.height) : 0,
                                   bolhaDeTexto.visible ? larguraComFolga(bolhaDeTexto.height) : 0)))
        : Math.max(alturaDoCorpo + Math.max(barra ? Math.max(raioDeDentro, folgaDaSombra) : emEntalhe && lugar !== 1 ? Math.max(ombro, folgaDeBaixo) : folgaDeBaixo,
                                            (engrenagem.visible || bolhaDeTexto.visible) && !fechada || emBaixo ? alcanceDaEngrenagem(engrenagem.height) : 0,
                                            dica.visible || emBaixo ? folgaDaEngrenagem + Math.max(medidaDaDica.height, medidaDaAltura.height) : 0),
                   // Minimizada, só o que sai por cima da linha: toda ela, também sobre uma pílula baixa
                   // (106733-106738, no lugar da folga sob a pílula).
                   fechada && (engrenagem.visible || bolhaDeTexto.visible) ? topoDaPilulaNaLinha + Math.ceil(engrenagem.height * 1.1) + 2 : 0)
    readonly property real alturaDoCorpo: barra || emEntalhe ? pilulaAberta.y + pilulaAberta.height : margem + tamanhoAberto.height
    // A folga de 10% para a engrenagem e a bolha quicarem (mod: 106726-106732, 106646-106653,
    // 106722-106725): a mola passa do tamanho e nada é cortado. O que sai da pílula, com a folga
    // da pílula, e o que ocupa a janela, por inteiro.
    function alcanceDaEngrenagem(tamanho) { return Math.ceil((folgaDaEngrenagem + tamanho) * 1.1) + 2 }
    // A largura da janela (106724; num entalhe, sem o arredondar para par, 106949).
    function larguraComFolga(tamanho) {
        return tamanho <= 0 ? 0 : emEntalhe ? Math.ceil(tamanho * 1.1) + 2 : Math.ceil(tamanho * 1.1 / 2) * 2 + 2
    }
    // Minimizada, a janela fica na borda da tela e a pílula, onde ela estaria (m_pill.top, 106700 e
    // 106752), a kPillTopGap da borda; é aí que a engrenagem sai (GearBubbleRect, 111908 e 111922).
    readonly property int topoDaPilulaNaLinha: Math.round(6 * aparencia.scale)
    // Embaixo, a dica e a engrenagem saem para cima: a superfície já tem a altura delas. Crescendo
    // com o mouse em cima, a pílula descia dentro dela e a região de entrada chegava ao KWin
    // depois, ainda no lugar antigo: a seta perdia o clique (issue 39).

    // A engrenagem (mod: kGearBubbleGap): 6 abaixo da pílula. Quanto tempo fica, o modelo conta.
    readonly property int folgaDaEngrenagem: Math.round(6 * aparencia.scale)
    readonly property rect areaDaEngrenagem: parte.gearClickable && !modelo.clickThrough
        ? Qt.rect(engrenagem.x, engrenagem.y, engrenagem.width, engrenagem.height)
        : Qt.rect(0, 0, 0, 0)
    // Entrando e saindo (mod: GearAmount, 111930-111945), no relógio de quadros: os segundos, na
    // velocidade escolhida, desde que ela apareceu e desde que começou a sair (-1: não saiu).
    // Mostrada de novo enquanto saía, entra do começo (ShowGearBubble, 111838-111841).
    property real entradaDaEngrenagem: 0
    property real saidaDaEngrenagem: -1
    readonly property bool engrenagemAMostra: parte.gearVisible
    onEngrenagemAMostraChanged: {
        if (engrenagemAMostra)
            entradaDaEngrenagem = 0
        saidaDaEngrenagem = engrenagemAMostra ? -1 : 0
    }

    Engrenagem {
        id: engrenagem
        objectName: "engrenagem"
        // Sob a pílula (sobre ela, na metade de baixo); com a pílula em pé, ao lado dela, para o
        // meio da tela. Minimizada, sai por cima da linha, onde a pílula estaria (GearBubbleRect,
        // 111908 e 111922). Na Barra não há engrenagem: o botão direito abre as Configurações.
        // Por cima da faixa da linha e do que a linha mostra: o mod a desenha por último e vê a
        // engrenagem primeiro (HitTest, 117750).
        z: 3
        x: superficie.emPe ? (superficie.fechada ? (superficie.aEsquerda ? superficie.topoDaPilulaNaLinha
                                                                         : parent.width - superficie.topoDaPilulaNaLinha - width)
                              : superficie.aEsquerda ? superficie.pilulaAberta.x + superficie.pilulaAberta.width + superficie.folgaDaEngrenagem
                                                     : superficie.pilulaAberta.x - superficie.folgaDaEngrenagem - width)
           : Math.max(0, Math.min(Math.round(superficie.meioDoCorpo - width / 2), parent.width - width))
        y: superficie.emPe ? Math.max(0, Math.round(superficie.meioDaAltura - height / 2))
           : superficie.fechada ? (superficie.emBaixo ? parent.height - superficie.topoDaPilulaNaLinha - height
                                   : superficie.topoDaPilulaNaLinha)
           : superficie.emBaixo ? superficie.pilulaAberta.y - superficie.folgaDaEngrenagem - height
           : superficie.pilulaAberta.y + superficie.pilulaAberta.height + superficie.folgaDaEngrenagem
        // Saindo, ainda desenhada; o clique e o mouse, só com mais da metade à mostra (o modelo
        // conta no relógio da ilha, HitTest, 117750).
        visible: (superficie.parte.gearVisible || superficie.parte.gearLeaving) && superficie.parte.textBubble === ""
        enabled: superficie.parte.gearClickable
        aparencia: superficie.aparencia
        quanto: { superficie.nivel; return superficie.parte.gearAmount(superficie.entradaDaEngrenagem, superficie.saidaDaEngrenagem) }
        // Cresce da borda junto à pílula ou à barra (mod: 108821-108827).
        origem: superficie.emPe ? (superficie.aEsquerda ? Item.Left : Item.Right)
            : superficie.emBaixo ? Item.Bottom : Item.Top
        // Entrando (kGearBubbleIn, 0,4 s, 27730) ou saindo, o relógio de quadros anda.
        readonly property bool animando: visible && (superficie.saidaDaEngrenagem >= 0 ? quanto > 0
                                                     : superficie.entradaDaEngrenagem < 0.4)
        onClicada: superficie.modelo.openSettings()
        sobOMouse: gearHover.hovered && superficie.parte.gearClickable
        HoverHandler {
            id: gearHover
            onHoveredChanged: superficie.parte.pointerOnGear = hovered
        }
    }

    // Uma bolha de texto no lugar da engrenagem (mod: ShowTextBubble, 110250, e o desenho em
    // 108817-108863): é a mesma bolha dela (Engrenagem, com o texto no lugar do ícone), larga como o
    // texto mais 28, no fundo sem a opacidade escolhida, com a borda sobre o fundo (108847-108853).
    // Cresce da borda junto à pílula com a mola da engrenagem (GearAmount, 111930-111945: o mesmo
    // relógio, a mesma mola e a mesma saída da engrenagem); sai esmaecendo em 0,25 s. Na prateleira
    // e na saída de som a largura do texto mais longo fica reservada: mudar de largura com os
    // arquivos sobre a pílula, ou o mouse sobre o volume, mexeria no que está sob eles.
    readonly property real larguraDaBolhaDeTexto: Math.max(
        modelo.shelfWanted ? Math.ceil(medidaDaBolhaDeTexto.implicitWidth) + Math.round(28 * aparencia.scale) : 0,
        comBolhaDaSaida ? Math.ceil(medidaDaSaida.implicitWidth) + Math.round(28 * aparencia.scale) : 0,
        // O brilho ("Brilho 100%") e o volume ("150%") reservam a largura como o nome da saída: a
        // bolha deles não faz a superfície crescer (e mexer no que está sob o mouse).
        pilula.comBrilhoAVista ? Math.ceil(medidaDoBrilho.implicitWidth) + Math.round(28 * aparencia.scale) : 0,
        comBolhaDaSaida ? Math.ceil(medidaDoVolume.implicitWidth) + Math.round(28 * aparencia.scale) : 0,
        bolhaDeTexto.visible ? bolhaDeTexto.width : 0)
    Text {
        id: medidaDaBolhaDeTexto
        visible: false
        text: soltar.pedido
        font: bolhaDeTexto.fonte
    }
    // Shift e a roda sobre o volume: o nome da saída e depois "✓ nome" na bolha de texto sob o item
    // (mod: ShowTextBubble(nome, SlotMiddle(Volume)), 111797 e 111827), no relógio da bolha.
    readonly property bool comBolhaDaSaida: pilula.comVolumeAVista
    Text {
        id: medidaDaSaida
        visible: false
        text: "✓ " + superficie.modelo.sound.outputs.reduce((maior, saida) => saida.name.length > maior.length ? saida.name : maior, "")
        font: bolhaDeTexto.fonte
    }
    Text {
        id: medidaDoBrilho
        visible: false
        text: superficie.modelo.controlCenter.brightnessBubbleText(100)
        font: bolhaDeTexto.fonte
    }
    Text {
        id: medidaDoVolume
        visible: false
        text: "150%"
        font: bolhaDeTexto.fonte
    }
    function bolhaSobOItem(texto, afastamento) {
        parte.showTextBubble(texto, pilulaAberta.x + pilula.larguraAberta / 2 + afastamento)
    }
    Connections {
        target: superficie.modelo.sound
        function onOutputBubble(texto) {
            if (superficie.comBolhaDaSaida)
                superficie.bolhaSobOItem(texto, pilula.afastamentoDoVolume)
        }
        // A roda sem a porcentagem ao lado: o volume sob o item (mod: 120033).
        function onVolumeBubble(texto) {
            if (superficie.comBolhaDaSaida)
                superficie.bolhaSobOItem(texto, pilula.afastamentoDoVolume)
        }
    }
    // A roda no brilho (mod: 104845) e Shift com a roda nos perfis (111797 e 111827), sob o item.
    Connections {
        target: superficie.modelo.controlCenter
        function onBrightnessBubble(texto) {
            if (pilula.comBrilhoAVista)
                superficie.bolhaSobOItem(texto, pilula.afastamentoDoBrilho)
        }
    }
    Connections {
        target: superficie.modelo
        function onProfileBubble(texto) {
            if (pilula.comPerfisAVista)
                superficie.bolhaSobOItem(texto, pilula.afastamentoDosPerfis)
        }
    }
    Engrenagem {
        id: bolhaDeTexto
        objectName: "bolhaDeTexto"
        nomeDaBolha: "bolhaDesenhadaDoTexto"
        aparencia: superficie.aparencia
        texto: superficie.parte.textBubble
        visible: texto !== "" && (superficie.parte.gearVisible || superficie.parte.gearLeaving)
        // Só a engrenagem sem texto recebe o mouse (HitTest, 117750).
        enabled: false
        // Minimizada, por cima da linha, como a engrenagem (a mesma bolha no mod, 111922).
        // Na Barra em pé, ao lado dela, no meio dela, como a engrenagem (GearBubbleRect, 111901-111910).
        // Sob o item de quem a pediu, dentro da janela (111915-111920).
        x: superficie.deLado ? (superficie.fechada && superficie.emPe ? (superficie.aEsquerda ? superficie.topoDaPilulaNaLinha
                                                                                      : parent.width - superficie.topoDaPilulaNaLinha - width)
                                : superficie.deLadoAEsquerda ? superficie.pilulaAberta.x + superficie.pilulaAberta.width + superficie.folgaDaEngrenagem
                                                             : superficie.pilulaAberta.x - superficie.folgaDaEngrenagem - width)
           : Math.max(0, Math.min(Math.round((superficie.parte.textBubbleX >= 0 ? superficie.parte.textBubbleX : superficie.meioDoCorpo) - width / 2),
                                  parent.width - width))
        y: superficie.deLado ? Math.max(0, Math.round(superficie.meioDaAltura - height / 2))
           : superficie.fechada && !superficie.barra ? (superficie.emBaixo ? parent.height - superficie.topoDaPilulaNaLinha - height
                                                                           : superficie.topoDaPilulaNaLinha)
           : superficie.emBaixo ? superficie.pilulaAberta.y - superficie.folgaDaEngrenagem - height
           : superficie.pilulaAberta.y + superficie.pilulaAberta.height + superficie.folgaDaEngrenagem
        z: 3
        // Cresce do lado da pílula (mod 108821-108832). Na Barra, a janela da bolha cresce sempre
        // do alto, de cima para baixo e do meio (RenderBarBubble, 110332-110334: bubble.top = 0).
        origem: superficie.barra ? Item.Top
                : superficie.deLado ? (superficie.deLadoAEsquerda ? Item.Left : Item.Right)
                : superficie.emBaixo ? Item.Bottom : Item.Top
        // O relógio é o da engrenagem (m_gearShownAt, uma só para as duas): os segundos desde que
        // a bolha entrou e desde que começou a sair, no relógio de quadros.
        quanto: { superficie.nivel; return Math.max(0, Math.min(superficie.parte.gearAmount(superficie.entradaDaEngrenagem, superficie.saidaDaEngrenagem), 1.1)) }
        readonly property bool animando: visible && (superficie.saidaDaEngrenagem >= 0 ? quanto > 0
                                                     : superficie.entradaDaEngrenagem < 0.4)
    }

    // A espera da dica (mod: 119737-119740). Ao chegar a um item com dica, ela espera o tempo de clique
    // duplo do sistema (GetDoubleClickTime; aqui o do Qt, o `DoubleClickInterval` do kdeglobals), no
    // relógio da ilha (`avancar`), não de parede; com outra dica à mostra (`m_tooltipKey` não vazio,
    // 119735), a troca é na hora. Sem item com dica, ou com a bolha de texto (110252), some e a
    // seguinte espera de novo; o mod não a refaz ao fim da bolha com o mouse parado.
    property real esperaDasDicas: Qt.styleHints.mouseDoubleClickInterval / 1000
    property Item itemDaDica: null
    property real esperaDaDica: -1
    function reavaliarDica() {
        const item = pilula.itemSobOMouse
        if (pilula.dica === "" || bolhaDeTexto.visible) {
            itemDaDica = null
            esperaDaDica = -1
        } else if (itemDaDica !== null) {
            itemDaDica = item
        } else {
            esperaDaDica = 0
        }
    }
    Connections {
        target: pilula
        function onItemSobOMouseChanged() { superficie.reavaliarDica() }
        function onDicaChanged() { if (pilula.dica === "") superficie.reavaliarDica() }
    }
    Connections {
        target: bolhaDeTexto
        function onVisibleChanged() { if (bolhaDeTexto.visible) superficie.reavaliarDica() }
    }

    // O nome do ícone sob o mouse, no lugar da engrenagem quando ela não está à mostra.
    readonly property bool dicaAMostra: (aparencia.tips || pilula.dicaDoRelogio) && pilula.dica !== "" && itemDaDica !== null
                                        && itemDaDica === pilula.itemSobOMouse && !engrenagem.visible && !bolhaDeTexto.visible
    // Entrando e saindo (mod: TipAmount, 117064), no relógio de quadros, como a engrenagem: os segundos
    // desde que entrou e desde que começou a sair (-1: não saiu). Saindo, a dica fica como estava
    // (o texto e o lugar vêm do que ela mostrava, não do que está sob o mouse agora).
    // Mostrada de novo enquanto saía com menos de metade à mostra, entra do começo (117049).
    property real entradaDaDica: 0
    property real saidaDaDica: -1
    property string textoDaDica: ""
    property real centroDaDica: 0
    Binding {
        target: superficie
        property: "textoDaDica"
        value: pilula.dica
        when: superficie.dicaAMostra
        restoreMode: Binding.RestoreNone
    }
    Binding {
        target: superficie
        property: "centroDaDica"
        value: pilula.centroDoItemSobOMouse
        when: superficie.dicaAMostra
        restoreMode: Binding.RestoreNone
    }
    onDicaAMostraChanged: {
        if (dicaAMostra) {
            if (dica.quanto < 0.5)
                entradaDaDica = 0
            saidaDaDica = -1
        } else {
            saidaDaDica = 0
        }
    }
    Dica {
        id: dica
        objectName: "dica"
        aparencia: superficie.aparencia
        somenteTexto: true
        text: superficie.textoDaDica
        visible: superficie.dicaAMostra || (superficie.saidaDaDica >= 0 && quanto > 0)
        quanto: { superficie.nivel; return superficie.parte.tipAmount(superficie.entradaDaDica, superficie.saidaDaDica) }
        // Cresce da borda junto à pílula (mod: 117121-117140).
        origem: superficie.deLado ? (superficie.deLadoAEsquerda ? Item.Left : Item.Right)
                                  : superficie.emBaixo ? Item.Bottom : Item.Top
        readonly property bool animando: visible && (superficie.saidaDaDica >= 0 ? quanto > 0 : superficie.entradaDaDica < 0.3)
        // Em pé, ao lado da pílula, na altura do item (mod: 117031).
        x: !superficie.deLado ? Math.max(0, Math.min(Math.round(superficie.pilulaAberta.x + superficie.centroDaDica - width / 2),
                                                     superficie.width - width))
           : superficie.deLadoAEsquerda ? superficie.pilulaAberta.x + superficie.pilulaAberta.width + superficie.folgaDaEngrenagem
           : superficie.pilulaAberta.x - superficie.folgaDaEngrenagem - width
        y: superficie.deLado ? Math.max(0, Math.min(Math.round(superficie.pilulaAberta.y + superficie.centroDaDica - height / 2),
                                                    superficie.height - height))
           : superficie.emBaixo ? superficie.pilulaAberta.y - superficie.folgaDaEngrenagem - height : engrenagem.y
    }

    // A superfície já tem a largura para a dica caber centrada no ícone: mudar de largura
    // com o mouse em cima mudaria o que está sob ele.
    // shortcut: vale para o único item com nome de hoje; com mais itens na pílula a
    // dica pede uma superfície própria, como a janela da dica no mod (117093).
    Dica {
        id: medidaDaDica
        objectName: "medidaDaDica"
        visible: false
        aparencia: superficie.aparencia
        text: pilula.maiorDica
    }

    // E a altura da dica de mais linhas (a dos relógios, de duas ou mais), que também cabe.
    Dica {
        id: medidaDaAltura
        objectName: "medidaDaAltura"
        visible: false
        aparencia: superficie.aparencia
        text: pilula.dicaMaisAlta
    }

    // 0 linha, 1 pílula. Abrir quica; minimizar não.
    Mola {
        id: abertura
        value: 1
        target: superficie.fechada ? 0 : 1
        seconds: superficie.fechada ? closeSeconds * 1.3 : openSeconds
        damping: superficie.fechada ? 1 : bounceDamping
        level: superficie.nivel
    }
    // A linha sob o mouse.
    Mola {
        id: crescimento
        target: superficie.parte.lineGrown ? 1 : 0
        seconds: openSeconds * 0.8
        damping: bounceDamping
        level: superficie.nivel
    }

    Mola {
        id: deslize
        target: 0
        seconds: openSeconds * 1.6
        damping: 1
        level: superficie.nivel
    }

    // A largura deste entalhe, para a barra do preenchimento (que corre por todos).
    function contaOEntalhe() {
        if (!emEntalhe)
            return
        modelo.fill.setNotchWidth(lugar, pilula.width)
        modelo.setNotchWanted(lugar, corpoQueOEntalheQuer)
    }

    function avancar(segundos) {
        deslize.advance(segundos * velocidade)
        abertura.advance(segundos * velocidade)
        crescimento.advance(segundos * velocidade)
        pilula.avancar(segundos * velocidade)
        if (dica.visible) {
            entradaDaDica += segundos * velocidade
            if (saidaDaDica >= 0)
                saidaDaDica += segundos * velocidade
        }
        if (esperaDaDica >= 0) {
            esperaDaDica += segundos
            if (esperaDaDica >= esperaDasDicas) {
                esperaDaDica = -1
                itemDaDica = pilula.itemSobOMouse
            }
        }
        if (engrenagem.visible || bolhaDeTexto.visible) {
            entradaDaEngrenagem += segundos * velocidade
            if (saidaDaEngrenagem >= 0)
                saidaDaEngrenagem += segundos * velocidade
        }
    }

    // A troca de cores é por tempo, não por mola: 0,45 s na velocidade de 100%.
    // No ritmo da tela, a FrameAnimation; com um limite de quadros, o próprio relógio.
    RelogioDeQuadros {
        id: quadrosDasCores
        limit: superficie.modelo.frameLimit
        running: superficie.aparencia.changing
        onFrame: segundos => superficie.aparencia.advance(segundos * superficie.velocidade)
    }
    FrameAnimation {
        id: telaDasCores
        function acerta() { running = quadrosDasCores.running && quadrosDasCores.limit === 0 } // ver telaDosQuadros
        Component.onCompleted: acerta()
        onTriggered: superficie.aparencia.advance(quadrosDasCores.tick(frameTime) * superficie.velocidade)
    }
    Connections {
        target: quadrosDasCores
        function onChanged() { Qt.callLater(telaDasCores.acerta) }
    }

    RelogioDeQuadros {
        id: quadros
        limit: superficie.modelo.frameLimit
        running: abertura.moving || crescimento.moving || deslize.moving || pilula.animando
                 || engrenagem.animando || bolhaDeTexto.animando || dica.animando || esperaDaDica >= 0
        onFrame: segundos => superficie.avancar(segundos)
    }
    FrameAnimation {
        id: telaDosQuadros
        // Ligada e desligada um instante depois do relógio, por atribuição: como ligação, um disparo
        // de dentro do próprio "running" mudava o relógio e o Qt avisava de laço a cada partida.
        function acerta() { running = quadros.running && quadros.limit === 0 }
        Component.onCompleted: acerta()
        onTriggered: superficie.avancar(quadros.tick(frameTime))
    }
    Connections {
        target: quadros
        function onChanged() { Qt.callLater(telaDosQuadros.acerta) }
    }

    Item {
        id: faixa
        // Por cima da forma: entre itens irmãos, só o de cima sabe do mouse.
        z: 1
        // No meio da pílula, até onde a superfície deixa, junto à borda da tela em que a ilha
        // está: a de cima, a de baixo ou, em pé, a do lado. Com a música na linha, do tamanho
        // da pílula fina.
        readonly property bool comMusica: superficie.musicaNaLinha && superficie.parte.minimized
        // Com a pílula pequena de só o relógio, até o fim dela.
        readonly property int espessura: superficie.relogioEscondido
            ? Math.ceil(superficie.relogioNaBorda || superficie.relogioEmPe ? superficie.alturaDoRelogio
                        : superficie.emBaixo ? superficie.height - superficie.pilulaAberta.y
                        : superficie.pilulaAberta.y + superficie.pilulaAberta.height)
            : Math.max(superficie.alturaDaLinha + superficie.crescimentoDaLinha,
                       comMusica ? superficie.espessuraDaMusica : 0)
        readonly property bool deLado: superficie.emPe || superficie.relogioEmPe
        readonly property int comprimento: Math.max(superficie.larguraDaFaixa, comMusica ? superficie.larguraDaMusica : 0,
                                                    superficie.relogioEscondido ? Math.ceil(superficie.larguraDoRelogio) : 0)
        x: deLado ? (superficie.deLadoAEsquerda ? 0 : superficie.width - width)
           : Math.max(0, Math.min(Math.floor(superficie.meioDoCorpo - width / 2), superficie.width - width))
        y: deLado ? Math.max(0, Math.min(Math.floor(superficie.meioDaAltura - height / 2), superficie.height - height))
           : superficie.emBaixo ? superficie.height - height : 0
        width: deLado ? espessura : comprimento
        height: deLado ? comprimento : espessura

        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Abrir a ilha")
        Accessible.ignored: !superficie.fechada
        Accessible.onPressAction: superficie.parte.clickLine()

        HoverHandler {
            id: mouseNaFaixa
            onHoveredChanged: {
                superficie.parte.pointerOnLine = hovered
                if (!hovered)
                    superficie.mouseAbriuPelaFaixa = false
            }
        }
        TapHandler {
            enabled: superficie.fechada
            onTapped: superficie.parte.clickLine()
        }
    }

    // A hora na pílula pequena de só o relógio, na fonte do relógio, no meio do que aparece
    // dela (mod: DrawHiddenPillContents, 103288); some no começo da abertura, como a cor da linha.
    Text {
        id: horaEscondida
        objectName: "horaEscondida"
        z: 2
        visible: superficie.relogioEscondido
        opacity: Math.max(0, 1 - pilula.e * 2.5)
        text: superficie.modelo.hiddenPillText
        color: superficie.aparencia.glassText
        font: pilula.fonteDaHora
        x: Math.round(superficie.meioDoCorpo - (implicitWidth - superficie.anelDoTimer - superficie.espacoDoAnel
                                                - superficie.espacoDaMusica) / 2)
        y: superficie.relogioEmPe ? Math.round(superficie.meioDaAltura - implicitHeight / 2)
            : Math.round(superficie.yDoRelogio + (superficie.alturaDoRelogio - implicitHeight) / 2)
    }

    // O anel do timer antes do tempo (mod: 103327): o trilho apagado e o que falta.
    AnelDoTimer {
        objectName: "anelNaLinha"
        z: 2
        visible: superficie.relogioEscondido && superficie.modelo.timerLine
        opacity: horaEscondida.opacity
        width: superficie.anelDoTimer
        height: width
        x: horaEscondida.x - superficie.espacoDoAnel - width
        y: Math.round(superficie.yDoRelogio + (superficie.alturaDoRelogio - height) / 2)
        parte: superficie.modelo.timer.pillShare
        grossura: Math.max(1.5, 2 * superficie.aparencia.scale)
        trilho: Qt.alpha(superficie.aparencia.glassText, 0.22)
    }

    // A capa na pílula fina da música, a 10 da ponta, no meio do que aparece (mod:
    // DrawHiddenMusic, 103378); some no começo da abertura, como a cor da linha.
    Rectangle {
        id: capaNaLinha
        objectName: "capaNaLinha"
        z: 2
        visible: superficie.musicaNaLinha || superficie.musicaNoRelogio
        opacity: Math.max(0, 1 - pilula.e * 2.5)
        // Na pílula pequena, antes do anel do timer e da hora, no meio do que aparece dela.
        x: superficie.musicaNoRelogio ? horaEscondida.x - superficie.anelDoTimer - superficie.espacoDoAnel - superficie.espacoDaMusica
                                      : pilula.x + Math.round(10 * superficie.aparencia.scale)
        y: superficie.musicaNoRelogio ? superficie.yDoRelogio + (superficie.alturaDoRelogio - height) / 2
            : pilula.y + (superficie.emBaixo ? 0 : superficie.espessuraDaMusica) + (superficie.espessuraDaMusica - height) / 2
        width: superficie.ladoDaCapaNaLinha
        height: superficie.ladoDaCapaNaLinha
        radius: Math.round(3 * superficie.aparencia.scale)
        color: imagemNaLinha.pronta ? "transparent" : Qt.alpha(superficie.aparencia.icon, 0.25)
        Capa {
            id: imagemNaLinha
            anchors.fill: parent
            fonte: capaNaLinha.visible ? superficie.modelo.media.artUrl : ""
            raio: capaNaLinha.radius
        }
    }

    // As barras ao lado da capa, a 6 dela, no meio do que aparece (mod: DrawHiddenMusic, 103419).
    Barras {
        id: barrasNaLinha
        objectName: "barrasNaLinha"
        z: 2
        visible: superficie.musicaNaLinha || superficie.musicaNoRelogio
        opacity: capaNaLinha.opacity
        dados: superficie.modelo.visualizer
        escala: superficie.aparencia.scale * 0.75
        alturaMaxima: (superficie.musicaNoRelogio ? superficie.alturaDoRelogio : superficie.espessuraDaMusica)
                      - Math.round(6 * superficie.aparencia.scale)
        corDosIcones: superficie.aparencia.icon
        destaque: superficie.aparencia.accentColor
        capa: visible ? superficie.modelo.media.artUrl : ""
        x: capaNaLinha.x + capaNaLinha.width + Math.round(6 * superficie.aparencia.scale)
        y: capaNaLinha.y + (capaNaLinha.height - height) / 2
        width: implicitWidth
        height: implicitHeight
    }

    // O que o KWin desfoca (decisão 0006): a forma desenhada da pílula, da Barra, do relógio pequeno ou
    // do entalhe, enquanto o vidro (ou o vidro fosco, na Barra) a cobre; some com a ilha afastada e com a
    // pílula virando linha (mod: m_liquidShapes, 108417-108426 e 108738-108751; UpdateGlass, 110390-110403).
    // Cada forma: x, y, largura, altura, raio, ombro (-1: sem), esquerda e direita (o entalhe na borda da
    // tela) e opacidade. shortcut: o KWin desfoca tudo ou nada; a região vale a partir de metade da
    // opacidade (SuperficiePainel e FaixaDoVidro do mesmo jeito), onde o mod esmaece o desfoque com a forma.
    readonly property real quantoAberta: Math.max(0, Math.min(pilula.e, 1))
    readonly property var formasDoVidro: {
        if (modelo.away || (!aparencia.glassOn && !pilula.vidroFosco))
            return []
        const quanto = aparencia.glassOn ? 1 - pilula.cinza : 1
        if (emEntalhe)
            return [{x: pilula.x, y: pilula.y, largura: pilula.width, altura: pilula.height, raio: formaDoEntalhe.raio,
                     ombro: formaDoEntalhe.ombro, esquerda: formaDoEntalhe.naBordaEsquerda, direita: formaDoEntalhe.naBordaDireita,
                     opacidade: quanto}]
        return [{x: pilula.x, y: pilula.y, largura: pilula.width, altura: pilula.height, raio: pilula.radius, ombro: -1,
                 esquerda: false, direita: false, opacidade: quanto}]
    }

    SombraDoVidro {
        objectName: "sombraDoVidro"
        visible: superficie.aparencia.glassLightOn && superficie.aparencia.glassRimOn && !superficie.modelo.away
        forma: Qt.rect(pilula.x, pilula.y, pilula.width, pilula.height)
        // O entalhe tem a sombra do retângulo dele, redondo embaixo (o mod usa o retângulo e o raio, 30294-30311).
        raio: superficie.emEntalhe ? formaDoEntalhe.raio : pilula.radius
        quanto: (1 - pilula.cinza) * superficie.opacity
    }

    Pilula {
        id: pilula
        objectName: "pilula"

        readonly property real e: Math.max(0, Math.min(abertura.value, 1.1))
        readonly property real sobOMouse: Math.max(0, Math.min(crescimento.value, 1.2))
        readonly property real larguraLinha: superficie.relogioEscondido ? superficie.larguraDoRelogio
            : superficie.musicaNaLinha ? superficie.larguraDaMusica
            : superficie.larguraDaLinha + (superficie.larguraDaLinhaSobOMouse - superficie.larguraDaLinha) * sobOMouse
        // A pílula fina da música, e a de só o relógio colada na borda, passam da borda o quanto
        // são grossas: só os cantos de longe da borda aparecem redondos.
        readonly property real alturaLinha: superficie.relogioEscondido
            ? superficie.alturaDoRelogio * (superficie.relogioNaBorda ? 2 : 1)
            : superficie.musicaNaLinha ? 2 * superficie.espessuraDaMusica
            : superficie.alturaDaLinha + superficie.crescimentoDaLinha * sobOMouse
        // A linha, deitada no meio da pílula e junto à borda; em pé, junto à lateral.
        readonly property real xLinha: superficie.emPe
            ? (superficie.aEsquerda ? 0 : superficie.width - alturaLinha)
            : superficie.relogioEmPe ? superficie.pilulaAberta.x
            : Math.max(0, Math.min(Math.floor(superficie.meioDoCorpo - superficie.larguraDaLinha / 2),
                                   superficie.width - superficie.larguraDaLinha))
              - (larguraLinha - superficie.larguraDaLinha) / 2
        readonly property real yLinha: superficie.emPe
            ? Math.max(0, Math.min(Math.floor(superficie.meioDaAltura - superficie.larguraDaLinha / 2),
                                   superficie.height - superficie.larguraDaLinha))
              - (larguraLinha - superficie.larguraDaLinha) / 2
            : superficie.relogioEmPe ? Math.round(superficie.meioDaAltura - larguraLinha / 2)
            : superficie.relogioEscondido && !superficie.relogioNaBorda ? superficie.pilulaAberta.y
            : (superficie.emBaixo ? superficie.height - alturaLinha : 0)
              + (superficie.musicaNaLinha ? (superficie.emBaixo ? 1 : -1) * superficie.espessuraDaMusica : 0)
              + (superficie.relogioNaBorda ? (superficie.emBaixo ? 1 : -1) * superficie.alturaDoRelogio : 0)
        readonly property real larguraDaLinhaAqui: superficie.emPe || superficie.relogioEmPe ? alturaLinha : larguraLinha
        readonly property real alturaDaLinhaAqui: superficie.emPe || superficie.relogioEmPe ? larguraLinha : alturaLinha
        // A cor vai do cinza da linha ao fundo da pílula no começo da abertura.
        linha: 1 - Math.min(e * 2.5, 1)
        // O vidro dá a tinta sobre o desfoque; o vidro fosco da Barra, a cor a 45% (ou a 20% disso com a Barra
        // transparente); a Barra fechando na pílula do relógio volta à cor comum (mod: m_barBlurred, 110394).
        readonly property bool vidroFosco: superficie.aparencia.frostedOn && superficie.barra && relogioFechando <= 0.001
        readonly property color fundo: superficie.aparencia.glassOn ? superficie.aparencia.islandTint
            : vidroFosco ? (superficie.modelo.barTransparent ? superficie.aparencia.frostedClearFill : superficie.aparencia.frostedFill)
            : superficie.aparencia.background
        comVidro: superficie.aparencia.glassOn && !superficie.emEntalhe
        quantoDoVidro: 1 - cinza
        aparencia: superficie.aparencia
        espessura: superficie.barra ? (superficie.barraEmPe ? superficie.larguraDaBarraEmPe : superficie.alturaDaBarra)
                   : superficie.emPe ? superficie.modelo.uprightWidth : alturaAberta
        larguraMaximaDoConteudo: superficie.larguraMaximaDosItens
        corDoEsmaecer: fundo
        // O preenchimento corre pelos entalhes como uma barra só (mod: NotchBarPlace, 113236): cada
        // um conta a sua largura ao modelo e fica com a parte dele, da esquerda para a direita.
        readonly property var largurasDosEntalhes: superficie.modelo.fill.notchWidths
        preenchimentoAntes: superficie.emEntalhe && !superficie.deLado
            ? largurasDosEntalhes.slice(0, superficie.lugar).reduce((a, b) => a + b, 0) : 0
        preenchimentoTotal: superficie.emEntalhe && !superficie.deLado ? largurasDosEntalhes.reduce((a, b) => a + b, 0) : 0
        // O preenchimento é recortado pela forma do entalhe (mod: 113371, 113388): de cima retos, de baixo
        // com o raio dele (na borda da tela, retos), e os ombros passam do corpo.
        preenchimentoRaios: superficie.emEntalhe
            ? [0, 0, superficie.lugar === 2 ? 0 : formaDoEntalhe.raio, superficie.lugar === 0 ? 0 : formaDoEntalhe.raio]
            : [-1, -1, -1, -1]
        preenchimentoOmbroEsq: superficie.emEntalhe && !superficie.deLado && superficie.lugar !== 0 ? Math.max(0, formaDoEntalhe.ombro) : 0
        preenchimentoOmbroDir: superficie.emEntalhe && !superficie.deLado && superficie.lugar !== 2 ? Math.max(0, formaDoEntalhe.ombro) : 0
        // A Barra fechando na pílula pequena do relógio (mod: m_hiddenClock vezes `1 - e`, 108432).
        relogioFechando: superficie.barra && superficie.relogioEscondido ? Math.max(0, Math.min(1 - e, 1)) : 0
        onWidthChanged: superficie.contaOEntalhe()
        Component.onCompleted: {
            superficie.contaOEntalhe()
            superficie.parte.setItemMiddles(meios)
        }
        Component.onDestruction: if (superficie.emEntalhe) {
            superficie.modelo.fill.setNotchWidth(superficie.lugar, 0)
            superficie.modelo.setNotchWanted(superficie.lugar, 0)
        }

        x: xLinha + (superficie.pilulaAberta.x - xLinha) * e
        y: yLinha + (superficie.pilulaAberta.y - yLinha) * e
        width: larguraDaLinhaAqui + (superficie.pilulaAberta.width - larguraDaLinhaAqui) * e
        height: alturaDaLinhaAqui + (superficie.pilulaAberta.height - alturaDaLinhaAqui) * e
        // Em um entalhe quem pinta é a forma dele, por baixo; a pílula fica só com os itens.
        color: superficie.emEntalhe ? "transparent" : corDaForma
        // A pílula fina da música e a de só o relógio têm a cor da pílula, não o cinza da linha;
        // a da Barra transparente também (mod: linha 108462).
        readonly property real cinza: superficie.musicaNaLinha || superficie.relogioEscondido ? 0 : linha
        readonly property color corDaForma: superficie.modelo.barTransparent && !superficie.relogioEscondido && !vidroFosco ? "transparent"
             : Qt.rgba(fundo.r + (0.55 - fundo.r) * cinza, fundo.g + (0.55 - fundo.g) * cinza,
                       fundo.b + (0.55 - fundo.b) * cinza, fundo.a + (0.74 - fundo.a) * cinza)
        opacidadeDoConteudo: Math.max(0, Math.min((e - 0.6) / 0.4, 1))
        // Mod (108752): a linha que não abre a ilha não aparece.
        opacity: 1 - cinza * (1 - (superficie.parte.lineOpens ? superficie.opacidadeDaLinha : 0))

        // A Barra é reta e tem a sua própria linha de borda; a opção "cantos" é só da pílula. Ao
        // fechar na pílula pequena de só o relógio, arredonda (mod: linha 108455).
        radius: superficie.barra ? Math.min(width, height) / 2 * linha
            : Math.min(width, height) / 2 * (aparencia.cornerShare + (1 - aparencia.cornerShare) * linha)
        comBorda: !superficie.barra && !superficie.emEntalhe && !superficie.aparencia.glassOn
        comAnel: superficie.anelDaBateria && !superficie.emEntalhe
        comSeta: !superficie.barra && superficie.parte.hasArrow
        comHora: superficie.parte.hasClock
        som: superficie.modelo.sound
        comVolume: superficie.parte.hasVolume
        central: superficie.modelo.controlCenter
        comCentral: superficie.parte.hasControlCenter
        tocando: superficie.modelo.media
        nivel: superficie.nivel
        comMidia: superficie.parte.hasMedia
        perfis: superficie.modelo
        ilha: superficie.modelo
        bandeja: superficie.modelo.tray
        comBandeja: superficie.parte.hasTray
        itens: superficie.parte.items
        notificacoes: superficie.modelo.notifications
        relogioNoMeio: superficie.modelo.clockCenter
        emPe: superficie.deLado
        aEsquerda: superficie.deLadoAEsquerda
        dataEmPe: superficie.modelo.uprightDate
        comprimentoDaBarra: superficie.barra ? superficie.comprimentoDaBarra : 0
        relogioNaBarra: superficie.modelo.barClockPlace
        arrastaComCtrl: superficie.modelo.orderDrag
        teclasSeguras: superficie.modelo.heldModifiers
        onArrastoComecou: superficie.modelo.closePanel()
        // Além da ponta de um entalhe: o vizinho daquele lado, no fim dele (pela esquerda)
        // ou no começo (pela direita); sem vizinho, nesta ponta.
        onItemArrastado: (nome, depois, lado) => {
            const trechos = superficie.modelo.orderStrip
            const aqui = trechos.findIndex(t => t.place === superficie.parte.place)
            const outro = lado === 0 || aqui < 0 ? null : trechos[aqui + lado]
            if (outro)
                superficie.modelo.moveItem(nome, outro.place, lado < 0 ? outro.items[outro.items.length - 1] || "" : "")
            else
                superficie.modelo.moveItem(nome, superficie.parte.place,
                                           lado < 0 ? "" : lado > 0 ? pilula.disposicao.ordem.filter(n => n !== nome).pop() || "" : depois)
        }
        desvioX: superficie.barra && !superficie.barraEmPe ? superficie.desvioNaBarra : 0
        desvioY: superficie.barraEmPe ? superficie.desvioNaBarra : 0

        text: superficie.modelo.clockText
        setaMantem: superficie.parte.arrowKeepsOpen
        mantida: superficie.parte.keptOpen
        onSetaClicada: superficie.parte.clickArrow()
        itemComArquivos: superficie.modelo.filesOnItem
        onMeiosChanged: superficie.parte.setItemMiddles(meios)
        onItemClicado: (nome, meio) => superficie.modelo.clickItem(nome, meio)
        onMouseNoItem: (nome, meio) => superficie.modelo.hoverItem(nome, meio)

        HoverHandler {
            id: mouseNaPilula
            onHoveredChanged: superficie.parte.pointerOnPill = hovered || soltar.containsDrag
        }

        // Arquivos arrastados sobre a pílula (mod: Island::DragOverAt, DragGone e DropAt,
        // 117508-117636): com a prateleira ligada, ela os guarda ao soltar, e uma bolha diz isso
        // ao chegarem (1,6 s; some quando saem). Só o caminho fica: ao app de onde vieram, eles
        // foram copiados, ou ligados se só isso é permitido; nunca movidos (ShelfDropEffect,
        // 117442). Sobre o item das pastas, não (117517 e 117547: lá é o painel delas que abre).
        // Os comandos (islandCommands) tomam arquivos, pastas, atalhos e links da web sobre o ícone
        // deles ou o botão de um comando, ou sobre o resto da pílula quando a prateleira não os
        // toma (117541-117547, o que a issue 71 deixou): a bolha pede para soltar, e solto cada um
        // vira um comando com botão na pílula (AddDroppedCommands, 117465). Com eles em cima, a
        // pílula conta como com o mouse nela. Parados no item das pastas, o painel delas abre, para
        // soltá-los numa pasta (IslandModel::filesOverItem); com ou sem a prateleira.
        // shortcut: só aberta; a linha minimizada não recebe o soltar (o mod também não a abre
        // pelo arrasto). Trocar se alguém sentir falta.
        DropArea {
            id: soltar
            objectName: "soltarNaPilula"
            anchors.fill: parent
            readonly property bool comComandos: superficie.modelo.commandsWanted && pilula.itens.indexOf("commands") >= 0
            enabled: !superficie.fechada && (superficie.modelo.shelfWanted || pilula.itens.indexOf("folders") >= 0 || comComandos)
            keys: ["text/uri-list"]
            readonly property string pedido: qsTr("Solte para pôr na prateleira")
            readonly property string pedidoDosComandos: qsTr("Solte para adicionar aos seus comandos")
            function acao(permitidas) {
                return (permitidas & Qt.CopyAction) ? Qt.CopyAction : (permitidas & Qt.LinkAction) ? Qt.LinkAction : 0
            }
            // Mod: CommandDropEffect (117450): ligados (só o caminho fica), ou copiados se só isso é permitido.
            function acaoDosComandos(permitidas) {
                return (permitidas & Qt.LinkAction) ? Qt.LinkAction : (permitidas & Qt.CopyAction) ? Qt.CopyAction : 0
            }
            // Mod: DragHasFiles (67895): arquivos do próprio computador.
            function comArquivos(urls) {
                for (const u of urls)
                    if (u.toString().startsWith("file:"))
                        return true
                return false
            }
            // Mod: DragHasLink (67908): um link da web (só http e https).
            function comLink(urls) {
                for (const u of urls)
                    if (u.toString().startsWith("http://") || u.toString().startsWith("https://"))
                        return true
                return false
            }
            onContainsDragChanged: superficie.parte.pointerOnPill = mouseNaPilula.hovered || containsDrag
            // Quem os toma onde estão ("shelf", "commands" ou nada); a bolha vem quando passa a
            // tomar e vai quando deixa (mod: m_dropOnShelf e m_dropOnCommands, 117548).
            property string toma: ""
            function bolhaDe(quem) {
                return quem === "shelf" ? pedido : quem === "commands" ? pedidoDosComandos : ""
            }
            function muda(quem) {
                if (quem === toma)
                    return
                if (toma !== "")
                    superficie.parte.hideTextBubble(bolhaDe(toma))
                toma = quem
                if (quem !== "")
                    superficie.parte.showTextBubble(bolhaDe(quem))
            }
            function confere(drag) {
                const a = acao(drag.supportedActions)
                const c = acaoDosComandos(drag.supportedActions)
                const grupo = pilula.grupoEm(drag.x)
                superficie.modelo.filesOverItem(grupo, pilula.meioEm(drag.x))
                const arquivos = comArquivos(drag.urls)
                const daPrateleira = superficie.modelo.shelfWanted && a !== 0 && arquivos && grupo !== "folders"
                const dosComandos = comComandos && c !== 0 && (arquivos || comLink(drag.urls)) && grupo !== "folders"
                                    && (grupo === "commands" || !daPrateleira)
                const quem = dosComandos ? "commands" : daPrateleira ? "shelf" : ""
                if (quem !== "")
                    drag.accept(quem === "commands" ? c : a)
                else
                    drag.accepted = false
                muda(quem)
            }
            // A chegada de arquivos é sempre aceita, para os movimentos seguintes chegarem aqui (o
            // Qt manda um movimento logo depois, e é ele que diz se a pílula os toma ali).
            onEntered: drag => {
                if (!comArquivos(drag.urls) && !(comComandos && comLink(drag.urls))) {
                    drag.accepted = false
                    return
                }
                confere(drag)
                // Se nada os toma ainda, a chegada fica aceita assim mesmo; tomados, a ação escolhida
                // fica (aceitar de novo a trocaria pela proposta).
                if (toma === "")
                    drag.accepted = true
            }
            onPositionChanged: drag => confere(drag)
            onExited: {
                superficie.modelo.filesOverItem("", 0)
                muda("")
            }
            onDropped: drop => {
                superficie.modelo.filesOverItem("", 0)
                const quem = toma
                muda("")
                if (quem === "commands") {
                    const c = acaoDosComandos(drop.supportedActions)
                    const entraram = c === 0 ? 0 : superficie.modelo.commands.addDropped(drop.urls)
                    if (entraram === 0) {
                        drop.accepted = false
                        return
                    }
                    drop.accept(c)
                    superficie.parte.showTextBubble(qsTr("Adicionado aos seus comandos: %1").arg(entraram))
                    return
                }
                const a = acao(drop.supportedActions)
                if (quem !== "shelf" || a === 0 || superficie.modelo.shelf.add(drop.urls) === 0) {
                    drop.accepted = false
                    return
                }
                drop.accept(a)
                superficie.parte.showTextBubble(qsTr("Na prateleira: %1").arg(superficie.modelo.shelf.count))
            }
        }

        // Mover a pílula arrastando (mod: 119664): passado o limiar, ela segue o mouse; solta,
        // encaixa nas bordas e nos cantos. Um clique continua sendo um clique.
        DragHandler {
            id: arrasto
            objectName: "arrasto"
            target: null
            enabled: superficie.solta && superficie.modelo.canDrag && !superficie.parte.minimized
                     && !(superficie.modelo.orderDrag && (superficie.modelo.heldModifiers & Qt.ControlModifier))
            // Com Ctrl, o arrastar é o de um item (islandOrderDrag; mod: 119794).
            acceptedModifiers: superficie.modelo.orderDrag ? Qt.NoModifier : Qt.KeyboardModifierMask
            dragThreshold: Math.round(6 * superficie.aparencia.scale)
            property point agarre
            property point ultimo
            function seguir() {
                // A superfície ainda não cobre a tela no primeiro movimento: conta do seu canto.
                ultimo = Qt.point(superficie.origem.x + centroid.scenePosition.x - agarre.x,
                                  superficie.origem.y + centroid.scenePosition.y - agarre.y)
                superficie.modelo.dragPill(superficie.tela, superficie.tamanhoAberto, ultimo)
            }
            onActiveChanged: {
                if (active) {
                    superficie.modelo.closePanel()
                    agarre = Qt.point(centroid.pressPosition.x, centroid.pressPosition.y)
                    seguir()
                } else {
                    superficie.modelo.dropPill(superficie.tela, superficie.tamanhoAberto, ultimo)
                }
            }
            onCentroidChanged: if (active) seguir()
        }

        MouseArea {
            anchors.fill: parent
            enabled: !superficie.fechada
            acceptedButtons: Qt.RightButton
            // Apertado, o item sob o mouse para de contar para abrir sozinho; só outro item
            // conta de novo (mod: OnMouseButton, 117642; 119719-119721).
            onPressed: superficie.modelo.hoverItem("", 0)
            onClicked: (clique) => {
                if (pilula.cliqueDireito(clique.x, clique.y))
                    return
                // Na Barra, as Configurações direto (mod: 117731-117732); fora dela, a engrenagem,
                // e outro clique recomeça os 4 s.
                if (superficie.barra)
                    superficie.modelo.openSettings()
                else
                    superficie.parte.showGear()
            }
        }
    }

    // A forma do entalhe: reta junto à borda de cima, com as curvas saindo da linha ao abrir
    // (mod: 108744). O raio é o menor entre o da pílula toda redonda e a curva do entalhe;
    // a opção "cantos" não vale aqui (mod: 108690).
    Entalhe {
        id: formaDoEntalhe
        objectName: "entalhe"
        z: -1 // por baixo dos itens
        visible: superficie.emEntalhe
        anchors.fill: parent
        corpo: Qt.rect(pilula.x, pilula.y, pilula.width, pilula.height)
        raio: Math.min(pilula.width / 2, pilula.height / 2, superficie.modelo.notchRadius)
        ombro: superficie.ombro * Math.max(0, Math.min(pilula.e, 1))
        naBordaEsquerda: superficie.lugar === 0
        naBordaDireita: superficie.lugar === 2
        color: pilula.corDaForma
        corDaBorda: superficie.aparencia.glassOn ? "transparent" : Qt.alpha(superficie.aparencia.edge, superficie.aparencia.edge.a * (1 - pilula.linha))
        vidro: superficie.aparencia.glassOn
        aparencia: superficie.aparencia
        quanto: 1 - pilula.cinza
        opacity: pilula.opacity
        // O que o preenchimento enche dos ombros (mod: 113398-113417), a camada de cada vez.
        deslocamento: pilula.preenchimento ? pilula.preenchimento.tremor : 0
        camadaDeBaixo: pilula.preenchimento ? pilula.preenchimento.ombroDoFundo : null
        camadaDaLinha: pilula.preenchimento ? pilula.preenchimento.ombroDaLinha : null
        camadaDasPintas: pilula.preenchimento ? pilula.preenchimento.ombroDasPintas : null
        camadaDaLinhaDaFaixa: pilula.preenchimento ? pilula.preenchimento.ombroDaLinhaDaFaixa : null
        camadaDaFaixa: pilula.preenchimento ? pilula.preenchimento.ombroDaFaixa : null
        camadaDoClarao: pilula.preenchimento ? pilula.preenchimento.ombroDoClarao : null
    }

    // O anel com a carga da bateria no entalhe, sobre a linha dele (mod: DrawBatteryRing, 113296, com a
    // notchLine): da ponta da esquerda, no desenho da borda.
    Anel {
        objectName: "anelDoEntalhe"
        z: -1
        anchors.fill: parent
        visible: superficie.anelDaBateria && superficie.emEntalhe
        carga: superficie.modelo.fill.ringPercent
        escala: superficie.aparencia.scale
        quantidade: (1 - pilula.linha) * pilula.opacity * superficie.modelo.fill.bannerLeft
        readonly property var forma: superficie.emEntalhe
            ? formaDoEntalhe.tracado(pilula.x, pilula.y, pilula.x + pilula.width, pilula.y + pilula.height, formaDoEntalhe.raio, formaDoEntalhe.ombro, false)
            : {d: "", comprimento: 0}
        caminho: forma.d
        comprimento: forma.comprimento
    }

    // A linha na borda de dentro da barra (mod: linha 108510): 1 px, cor do texto a 8%.
    Rectangle {
        visible: superficie.barraCheia && !superficie.relogioEscondido
        color: Qt.alpha(superficie.aparencia.glassText, 0.08)
        x: !superficie.barraEmPe ? 0
           : superficie.areaDaBarra.x > 0 ? superficie.areaDaBarra.x : superficie.larguraDaBarraEmPe - 1
        y: superficie.barraEmPe ? 0 : superficie.alturaDaBarra - 1
        width: superficie.barraEmPe ? 1 : superficie.tela.width
        height: superficie.barraEmPe ? superficie.tela.height : 1
    }

    // Os cantos de dentro, nas duas pontas da borda de dentro da barra.
    Repeater {
        model: superficie.barraCheia && !superficie.relogioEscondido && superficie.raioDeDentro > 0
               && !superficie.aparencia.glassOn && !pilula.vidroFosco ? 2 : 0

        CantoInterno {
            required property int index
            readonly property bool noFim: index === 1
            readonly property bool aDireita: superficie.areaDaBarra.x > 0

            raio: superficie.raioDeDentro
            color: pilula.color
            x: !superficie.barraEmPe ? (noFim ? superficie.width - raio : 0)
               : aDireita ? 0 : superficie.larguraDaBarraEmPe
            y: !superficie.barraEmPe ? superficie.alturaDaBarra : noFim ? superficie.height - raio : 0
            espelhadoNaLargura: superficie.barraEmPe ? aDireita : noFim
            espelhadoNaAltura: superficie.barraEmPe && noFim
        }
    }

    Loader {
        id: botaoDoSistemaCarga
        active: superficie.comMenuDoSistema
        x: 0 // no canto da tela, como a maçã do macOS (o recuo de 2 px do logo fica no botão)
        y: 0
        z: 50
        sourceComponent: Component {
            BotaoDoSistema {
                objectName: "botaoDoSistema"
                height: superficie.alturaDaBarra
                fonte: superficie.menuDoSistema
                aparencia: superficie.aparencia
            }
        }
    }
    readonly property Item botaoDoSistema: botaoDoSistemaCarga.item ? botaoDoSistemaCarga.item : faixaVazia

    Loader {
        id: faixaDoMenuCarga
        active: superficie.comMenuGlobal
        // logo depois do botão do logo (sem ele, nos testes, no canto)
        x: botaoDoSistemaCarga.x + (botaoDoSistemaCarga.item ? botaoDoSistemaCarga.item.width : 0)
        y: 0
        z: 50
        sourceComponent: Component {
            FaixaDoMenu {
                objectName: "faixaDoMenu"
                height: superficie.alturaDaBarra
                fonte: superficie.menuGlobal
                aparencia: superficie.aparencia
                // até onde começam os itens da ilha
                larguraMaxima: Math.max(0, superficie.inicioDosItens - 16 - faixaDoMenuCarga.x)
            }
        }
    }
    readonly property Item faixaDoMenu: faixaDoMenuCarga.item ? faixaDoMenuCarga.item : faixaVazia
    Item { id: faixaVazia; visible: false }
}
