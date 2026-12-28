// A pílula: a forma visível da ilha quando aberta. Quem a posiciona e a encolhe
// até a linha é a superfície; aqui ficam o conteúdo e a largura que ele pede.
// Medidas da tabela "Valores visuais" da especificação, em pixels a 100%.
import QtQuick
import Ilha
import "controles.js" as Controles

Rectangle {
    id: pilula

    property alias text: hora.text
    // A fonte da hora, que a pílula pequena de só o relógio também usa.
    readonly property alias fonteDaHora: hora.font
    // A seta mantém a ilha aberta em vez de minimizar, e se está mantendo.
    property bool setaMantem: false
    // O nível das animações (molas::Level): as trocas de música são decorações, que das
    // parciais em diante vão na hora.
    property int nivel: 0
    readonly property bool animando: trocaDoTitulo.moving || trocaDaCapa.moving || dobra.moving || giroDoTema.moving
                                     || trocaDaLetra.moving || trocaDoMosaico.moving || larguraDoMosaico.moving || pontoDasAtualizacoes.moving || trocaDoClima.moving || larguraDoClima.moving || trocaDoFoco.moving || larguraDoFoco.moving || rolagem.moving || realcando || (carregaPreenchimento.item !== null && carregaPreenchimento.item.animando)
                                     || usoNaPilula.contando
    // Os números do uso contam com o relógio do modelo; cada quadro só pede que se leia de novo.
    property int quadro: 0
    function avancar(segundos) {
        quadro++
        trocaDoTitulo.advance(segundos)
        trocaDaLetra.advance(segundos)
        trocaDoMosaico.advance(segundos)
        larguraDoMosaico.advance(segundos)
        trocaDaCapa.advance(segundos)
        dobra.advance(segundos)
        giroDoTema.advance(segundos)
        pontoDasAtualizacoes.advance(segundos)
        trocaDoClima.advance(segundos)
        trocaDoFoco.advance(segundos)
        for (let i = 0; i < brilhos; ++i)
            realces.itemAt(i).avancar(segundos)
        contaOsRealces()
        larguraDoFoco.advance(segundos)
        rolagem.advance(segundos)
        larguraDoClima.advance(segundos)
        if (carregaPreenchimento.item)
            carregaPreenchimento.item.avancar(segundos)
    }
    // O ponto vermelho das atualizações: a conta que ele mostra (a última, enquanto some) e a mola que o
    // faz crescer com quique e sumir sem (mod: m_updatesDot e m_updatesDotCount, 112374-112380).
    readonly property int atualizacoesEsperando: ilha !== null ? ilha.updates.count : 0
    property int contaDasAtualizacoes: 0
    onAtualizacoesEsperandoChanged: if (atualizacoesEsperando > 0) contaDasAtualizacoes = atualizacoesEsperando
    Component.onCompleted: if (atualizacoesEsperando > 0) contaDasAtualizacoes = atualizacoesEsperando
    Mola {
        id: pontoDasAtualizacoes
        seconds: 0.42
        damping: pilula.atualizacoesEsperando > 0 ? 0.72 : 1.0
        level: pilula.nivel
        target: pilula.atualizacoesEsperando > 0 ? 1 : 0
    }
    property bool mantida: false
    property alias opacidadeDoConteudo: conteudo.opacity
    // A Barra não tem a seta, e põe o conteúdo fora do meio.
    property bool comSeta: true
    // Em um entalhe, a hora só aparece no entalhe do relógio.
    property bool comHora: true
    // O item de volume: o som do modelo (SoundModel), ou nada.
    property QtObject som: null
    property bool comVolume: true
    // O ícone da Central de controle: a Central do modelo (ControlCenterModel), ou nada.
    property QtObject central: null
    property bool comCentral: true
    // Os ícones da bateria e do brilho (dados da Central), onde a ordem os põe.
    property bool comSistema: true
    // O que está tocando: a mídia do modelo (MediaModel), ou nada.
    property QtObject tocando: null
    property bool comMidia: true
    // Os ícones da bandeja: a bandeja do modelo (TrayModel), ou nada.
    property QtObject bandeja: null
    property bool comBandeja: true
    // Na pílula: "⋯", se há ícones não fixados; os abertos de lado a partir dele (estilo Na
    // pílula); e os fixados.
    readonly property bool bandejaAMostra: comBandeja && bandeja !== null && bandeja.itemShown
    readonly property bool comMaisDaBandeja: bandejaAMostra && bandeja.more.length > 0
    readonly property var iconesDaBandejaNaPilula: bandejaAMostra ? bandeja.openMore.concat(bandeja.items) : []
    readonly property int iconesNaBandeja: iconesDaBandejaNaPilula.length
    readonly property int vagasDaBandeja: iconesNaBandeja + (comMaisDaBandeja ? 1 : 0)
    // Um ícone da bandeja arrastado (o id; "" nenhum) e onde ele cairia, no conteúdo.
    property string arrastoDaBandeja: ""
    property point pontoDoArrastoDaBandeja
    // Onde um ícone da bandeja solto em `p` (no conteúdo) cai: antes do primeiro ícone à
    // direita dele, do lado desse ícone (fixado ou não), ou no fim dos fixados; fora da
    // pílula, na lista dos não fixados. Null: fica onde está.
    function destinoDaBandeja(id, p) {
        const folga = Math.round(6 * aparencia.scale)
        if (p.y < -folga || p.y > conteudo.height + folga)
            return {before: "", pinned: false, marca: -1}
        const passo = vagaDeIcone + espacoEntreItens
        const inicio = (disposicao.x.tray || 0) + (comMaisDaBandeja ? passo : 0)
        const icones = iconesDaBandejaNaPilula
        for (let i = 0; i < icones.length; i++) {
            if (icones[i].id !== id && inicio + i * passo + vagaDeIcone / 2 > p.x)
                return {before: icones[i].id, pinned: icones[i].pinned, marca: inicio + i * passo - espacoEntreItens / 2}
        }
        return {before: "", pinned: true, marca: inicio + icones.length * passo - espacoEntreItens / 2}
    }
    function soltaDaBandeja(id, p) {
        const fim = destinoDaBandeja(id, p)
        if (fim)
            bandeja.move(id, fim.before, fim.pinned)
    }
    // Um ícone arrastado da lista sob a pílula e solto em `p` (nas coordenadas da pílula):
    // verdadeiro se caiu nela.
    function soltaNaPilula(id, x, y) {
        const p = mapToItem(conteudo, x, y)
        if (p.x < -espacoNasPontas || p.x > conteudo.width + espacoNasPontas || p.y < 0 || p.y > conteudo.height)
            return false
        soltaDaBandeja(id, p)
        return true
    }
    // O modelo da ilha (IslandModel), para o tempo até o próximo e o app em foco; ou nada.
    property QtObject ilha: null
    // O botão de perfis: o modelo da ilha (stepProfile, profileBubble), ou nada.
    property QtObject perfis: null
    property bool comPerfis: true
    property real desvioX: 0
    property real desvioY: 0
    // Os itens desta parte, na ordem (IslandPart::items), e o relógio mantido no meio.
    property var itens: ["tray", "controlCenter", "volume", "clock", "media"]
    // As notificações do modelo (NotificationsModel), ou nada: o sino e os aplicativos com
    // notificações não lidas, quando estão em `itens`.
    property QtObject notificacoes: null
    property bool comNotificacoes: true
    property bool relogioNoMeio: false
    // Na Barra com o relógio no meio (IslandModel::barClockPlace): o comprimento da barra, de
    // ponta a ponta da tela, e onde o relógio e os itens ficam nela (mod: 106522-106560).
    property real comprimentoDaBarra: 0
    property int relogioNaBarra: 0
    // Em pé (a Barra de lado e a pílula em pé; mod: 106572 e 106617): os itens de cima para
    // baixo, cada um de pé. O conteúdo gira 90° e cada ícone e texto volta -90°, no seu lugar;
    // o mouse e a ordem continuam contando ao longo do conteúdo. `aEsquerda`: a seta aponta
    // para a borda.
    property bool emPe: false
    property bool aEsquerda: true
    readonly property real giro: emPe ? -90 : 0
    // O dia e o mês sob a hora, em pé (IslandModel::uprightDate).
    property string dataEmPe: ""
    // Onde o conteúdo começa ao longo da pílula: em x deitada, em y em pé.
    readonly property real inicioDoConteudo: emPe ? conteudo.y + (conteudo.height - conteudo.width) / 2 : conteudo.x
    // Segurar Ctrl e arrastar um item o leva a outro lugar (islandOrderDrag): solto depois
    // de `depois` ("" no começo) nesta pílula, ou além da ponta (lado -1 ou 1).
    property bool arrastaComCtrl: false
    // As teclas seguras segundo o compositor (IslandModel::heldModifiers).
    property int teclasSeguras: 0
    function comShift(roda) {
        return ((roda.modifiers | teclasSeguras) & Qt.ShiftModifier) !== 0
    }
    signal arrastoComecou()
    signal itemArrastado(string nome, string depois, int lado)
    signal setaClicada()
    // Um item que abre um painel: seu nome e o seu meio, a partir da ponta esquerda da
    // pílula. Sob o mouse: nome vazio quando o mouse sai.
    signal itemClicado(string nome, real meio)
    signal mouseNoItem(string nome, real meio)

    // A roda sobre o que está tocando: troca a música, com a opção, ou muda o volume.
    function rodaNaMidia(roda) {
        if (rolaComRoda(roda, true))
            return
        const delta = roda.angleDelta.y !== 0 ? roda.angleDelta.y : roda.angleDelta.x
        if (tocando.wheelChangesSong)
            tocando.wheel(delta)
        else if (som !== null && som.available)
            som.wheel(delta, comShift(roda))
    }

    // Cores, medidas e fontes: a aparência do modelo (aba Aparência).
    required property QtObject aparencia
    // A escala dos itens de duas linhas e do uso: a do texto, até 1,15 a da pílula (mod: m_usageScale,
    // 104963); na pílula em pé, a da pílula.
    readonly property real escalaDeUso: Math.min(giro !== 0 ? aparencia.scale : aparencia.textSize / 13, aparencia.scale * 1.15)
    // 1 na linha, 0 na pílula: a linha é sempre toda redonda e não tem a borda da pílula.
    property real linha: 0
    // A pílula como barra de progresso: num entalhe, quanto vem antes deste ao longo de todos e o
    // comprimento somado (mod: NotchBarPlace, 113236); 0 no total: só esta pílula.
    property real preenchimentoAntes: 0
    property real preenchimentoTotal: 0
    // A forma do entalhe que recorta o preenchimento: os quatro cantos (cima-esquerda, cima-direita,
    // baixo-direita, baixo-esquerda; -1: o raio da pílula) e quanto ela passa do corpo de cada lado (os ombros).
    property var preenchimentoRaios: [-1, -1, -1, -1]
    property real preenchimentoOmbroEsq: 0
    property real preenchimentoOmbroDir: 0
    // O quanto a Barra se fechou na pílula pequena de só o relógio, 0 a 1 (mod: `clock`, 108432).
    property real relogioFechando: 0
    property bool comBorda: true
    // O anel com a carga da bateria na borda da pílula (mod: DrawBatteryRing, 113296): quem decide se
    // vale aqui é a superfície; num entalhe o anel segue a forma dele, lá.
    property bool comAnel: false

    // A espessura da pílula (a altura; em pé e na Barra, a da superfície) e o espaço que os itens têm
    // (0: sem limite; quem limita é a superfície: a tela, o vizinho do entalhe ou a Barra). Passado
    // dele, os itens rolam com a roda entre as pontas redondas, com a ponta esmaecida (mod: 106444).
    property real espessura: aparencia.pillHeight
    property real larguraMaximaDoConteudo: 0
    // O quanto a pílula passa de cada lado do que se vê, onde as pontas redondas cortam os itens.
    readonly property real pontasDaRolagem: Math.round(comprimentoDaBarra > 0 ? espessura / 2 : Math.max(0, espessura / 2 - aparencia.pillPadding))
    readonly property bool rolando: disposicaoNatural.excesso > 0
    // Para onde a roda leva os itens, a mola que os segue (mod: m_pillScrollTarget, 0,35 s) e o
    // quanto já andaram.
    property real rolagemPedida: 0
    // A cor em que a ponta esmaece: a da pílula (a tinta sobre o vidro, com ele).
    property color corDoEsmaecer: aparencia.background
    Mola {
        id: rolagem
        seconds: 0.35
        level: pilula.nivel
        target: Math.max(0, Math.min(pilula.rolagemPedida, pilula.disposicaoNatural.excesso))
    }
    readonly property real rolagemAtual: Math.max(0, Math.min(rolagem.value, disposicaoNatural.excesso))
    onRolandoChanged: if (!rolando) {
        rolagemPedida = 0
        rolagem.value = 0
    }
    // A roda sobre os itens, em passos (mod: ScrollPill, 75279): positivo vai adiante.
    function rolaPilula(passos) {
        if (!rolando)
            return false
        rolagemPedida = Math.max(0, Math.min(rolagemPedida + passos * 2 * vagaDeIcone, disposicaoNatural.excesso))
        return true
    }
    // A roda de um item (mod: WM_MOUSEWHEEL e WM_MOUSEHWHEEL, 119910-119962): a horizontal rola a
    // pílula comprida de qualquer item; a vertical, com Shift sobre qualquer um, e sem ele fora dos
    // que usam a roda (`usaARoda`); nunca com um aviso aberto. Verdadeiro se rolou.
    function rolaComRoda(roda, usaARoda) {
        if (notificacoes !== null && notificacoes.bannerShown)
            return false
        const y = roda.angleDelta.y
        if (y === 0)
            return roda.angleDelta.x !== 0 && rolaPilula(roda.angleDelta.x / 120)
        return (comShift(roda) || !usaARoda) && rolaPilula(-y / 120)
    }
    // Onde o relógio ficou, para não trocar de lado à toa (mod: m_clockAfter): o nome do grupo que vem
    // depois dele, "" se ele é o último. Guardado fora das propriedades de propósito: o mod também
    // o lembra de uma disposição para a outra.
    readonly property var relogioAntesDe: ({nome: undefined})

    readonly property int espacoNasPontas: aparencia.pillPadding
    readonly property int espacoEntreItens: aparencia.itemSpacing
    readonly property int vagaDeIcone: aparencia.iconSlot
    readonly property real tamanhoDoIcone: aparencia.iconSize
    readonly property int larguraAberta: conteudo.width + 2 * espacoNasPontas + (rolando ? 2 * pontasDaRolagem : 0)
    readonly property int larguraDaLinha: Math.round(2 * aparencia.scale)

    // A largura de um item na pílula; a mídia leva junto os seus botões.
    function larguraDe(nome) {
        return nome === "controlCenter" ? iconeDaCentral.width : nome === "volume" ? volume.width : nome === "clock" ? hora.width
            : nome === "media" ? midia.width + (botoesDeMidia.visible ? espacoEntreItens + botoesDeMidia.width : 0)
            : nome === "bell" ? sino.width : nome === "apps" ? aplicativos.width
            : nome === "battery" ? bateria.width : nome === "brightness" ? brilho.width
            : nome.startsWith("action:") ? vagaDeIcone
            : nome === "tray" ? vagasDaBandeja * (vagaDeIcone + espacoEntreItens) - espacoEntreItens
            : nome === "profiles" ? botaoDePerfis.width
            : nome === "microphone" ? microfone.width : nome === "theme" ? tema.width
            : nome === "countdown" ? contagem.width : nome === "focusedApp" ? appEmFoco.width
            : nome === "tiling" ? mosaico.width
            : nome === "weather" ? climaNaPilula.width : nome === "timer" ? timerNaPilula.width
            : nome === "visualizer" ? visualizador.width
            : nome === "notes" ? anotacoes.width : nome === "tasks" ? tarefas.width
            : nome === "shortcuts" ? atalhos.width : nome === "folders" ? pastas.width
            : nome === "shelf" ? prateleira.width
            : nome === "wallpaper" ? papelDeParede.width
            : nome === "recycleBin" ? lixeira.width
            : nome === "power" ? energia.width
            : nome === "drives" ? pendrives.width
            : nome === "updates" ? atualizacoesNaPilula.width
            : nome === "launcher" ? lancadorDeApps.width
            : nome === "commands" ? (1 + botoesDeComandos.length) * vagaDeIcone + botoesDeComandos.length * espacoEntreItens
            : nome === "aiUsage" ? usoDeIA.width
            : nome === "desktops" ? areasDeTrabalho.width
            : nome === "inputMethod" ? idiomaDoTeclado.width
            : nome === "privacy" ? privacidade.width
            : nome === "usage" ? usoNaPilula.width
            : nome === "netSpeed" ? velocidadeDaRede.width
            : nome === "worldClocks" ? relogiosMundiais.width
            : nome === "lyrics" ? letraNaPilula.width
            : larguraDaLinha
    }
    // Onde cada item fica, na ordem da parte (mod: Island::Layout, 105270-106355). Cada
    // grupo leva as linhas antes dele; uma linha só fica entre dois grupos à mostra.
    // Em duas contas: `itensPostos` não olha o espaço que a pílula tem, porque é dela que o entalhe tira a
    // largura que quer (Superficie, `corpoQueOEntalheQuer`), e desse pedido sai o espaço que ele recebe. Numa
    // conta só, o pedido dependia do espaço e o Qt acusava um laço a cada troca da quantidade de entalhes.
    readonly property var itensPostos: {
        const espaco = espacoEntreItens
        const aMostra = n => n === "controlCenter" ? iconeDaCentral.visible : n === "volume" ? volume.visible : n === "clock" ? comHora
            : n === "media" ? midia.visible : n === "bell" ? sino.visible : n === "apps" ? aplicativos.visible : n === "tray" ? vagasDaBandeja > 0
            : n === "battery" ? bateria.visible : n === "brightness" ? brilho.visible : n === "profiles" ? botaoDePerfis.visible
            : n === "microphone" ? microfone.visible : n === "theme" ? tema.visible
            : n === "countdown" ? contagem.visible : n === "focusedApp" ? appEmFoco.visible
            : n === "tiling" ? mosaico.visible
            : n === "weather" ? climaNaPilula.visible : n === "timer" ? timerNaPilula.visible
            : n === "visualizer" ? visualizador.visible
            : n === "notes" ? anotacoes.visible : n === "tasks" ? tarefas.visible
            : n === "shortcuts" ? atalhos.visible : n === "folders" ? pastas.visible
            : n === "shelf" ? prateleira.visible
            : n === "wallpaper" ? papelDeParede.visible
            : n === "recycleBin" ? lixeira.visible
            : n === "power" ? energia.visible
            : n === "drives" ? pendrives.visible
            : n === "updates" ? atualizacoesNaPilula.visible
            : n === "launcher" ? lancadorDeApps.visible
            : n === "commands" ? comandos.visible
            : n === "aiUsage" ? usoDeIA.visible
            : n === "desktops" ? areasDeTrabalho.visible
            : n === "inputMethod" ? idiomaDoTeclado.visible
            : n === "privacy" ? privacidade.visible
            : n === "usage" ? usoNaPilula.visible
            : n === "netSpeed" ? velocidadeDaRede.visible
            : n === "worldClocks" ? relogiosMundiais.visible
            : n === "lyrics" ? letraNaPilula.visible
            : n.startsWith("action:") ? comSistema && central !== null : false
        let grupos = []
        let linhas = []
        for (const n of itens) {
            if (n.startsWith("line:")) {
                if (grupos.length > 0 && linhas.length === 0)
                    linhas.push(n)
            } else if (aMostra(n)) {
                grupos.push({nome: n, linhas: linhas})
                linhas = []
            }
        }
        // O relógio no meio: onde os dois lados (com a seta) ficam mais parecidos (mod: 106254) e
        // fica onde estava enquanto outro lugar não for claramente melhor: dentro de 0,6 ícone (mod:
        // 106279-106284), e na Barra enquanto os dois lados cabem nas suas metades (mod: 106285-106305),
        // para um item que vai e volta (o microfone) não o fazer pular de lado; na Barra com os
        // itens do seu lado (islandBarFixedSides; mod: 106263), onde a ordem o põe.
        const doRelogio = grupos.findIndex(g => g.nome === "clock")
        const nomeEm = i => i < grupos.length ? grupos[i].nome : ""
        if (relogioNoMeio && doRelogio >= 0 && relogioNaBarra !== 3) {
            const relogio = grupos.splice(doRelogio, 1)[0]
            relogio.linhas = []
            const larguraDoGrupo = g => g.linhas.length * (larguraDaLinha + espaco) + larguraDe(g.nome) + espaco
            let total = comSeta ? vagaDeIcone + espaco : 0
            for (const g of grupos)
                total += larguraDoGrupo(g)
            // `antes[i]`: o que vem antes do grupo i, com o relógio logo antes dele.
            const antes = [0]
            for (const g of grupos)
                antes.push(antes[antes.length - 1] + larguraDoGrupo(g))
            const desigual = i => Math.abs(antes[i] - (total - antes[i]))
            let melhor = 0
            for (let i = 1; i <= grupos.length; i++) {
                if (desigual(i) < desigual(melhor))
                    melhor = i
            }
            let lugar = melhor
            const lembrado = relogioAntesDe.nome
            for (let i = 0; i <= grupos.length; i++) {
                if (lembrado !== undefined && nomeEm(i) === lembrado && desigual(i) <= desigual(melhor) + vagaDeIcone * 0.6)
                    lugar = i
            }
            if (comprimentoDaBarra > 0) {
                const metade = comprimentoDaBarra / 2 - espessura
                const meioDoRelogio = larguraDoGrupo(relogio) / 2
                for (let i = 0; i <= grupos.length; i++) {
                    if (lembrado !== undefined && nomeEm(i) === lembrado && antes[i] + meioDoRelogio <= metade
                            && total - antes[i] + meioDoRelogio <= metade)
                        lugar = i
                }
            }
            grupos.splice(lugar, 0, relogio)
            grupos[0].linhas = []
        }
        // Onde ele ficou (mod: m_clockAfter, 106310): o grupo que vem depois dele.
        const noRelogio = grupos.findIndex(g => g.nome === "clock")
        if (noRelogio >= 0)
            relogioAntesDe.nome = nomeEm(noRelogio + 1)
        let x = 0
        const xs = {}
        const xsDasLinhas = []
        for (const g of grupos) {
            for (const l of g.linhas) {
                xsDasLinhas.push(x)
                x += larguraDaLinha + espaco
            }
            xs[g.nome] = x
            x += larguraDe(g.nome) + espaco
        }
        if (comSeta) {
            xs.seta = x
            x += vagaDeIcone + espaco
        }
        return {x: xs, linhas: xsDasLinhas, largura: Math.max(0, x - espaco), ordem: grupos.map(g => g.nome)}
    }
    readonly property var disposicaoNatural: {
        const postos = itensPostos
        const xs = Object.assign({}, postos.x)
        const xsDasLinhas = postos.linhas.slice()
        let largura = postos.largura
        // Mais itens do que cabem (mod: 106444-106521): a pílula para antes das bordas da tela, do
        // vizinho ou da Barra, e os itens deslizam com a roda (ver `disposicao`); `largura` passa a ser
        // a do que se vê.
        const espacoDeVer = larguraMaximaDoConteudo
        const excesso = espacoDeVer > vagaDeIcone * 2 && largura > espacoDeVer ? largura - espacoDeVer : 0
        // Na Barra, o relógio no meio da tela até onde os itens cabem; nos cantos, os itens
        // antes dele encostam na ponta do começo e os depois dele na do fim (mod: 106522-106560).
        // O conteúdo vai então de ponta a ponta da barra. Rolando, não (mod: 106556).
        if (excesso <= 0 && relogioNaBarra > 0 && xs.clock !== undefined && comprimentoDaBarra > 0) {
            const ponta = espacoNasPontas
            const fim = comprimentoDaBarra - ponta - largura
            const doRelogio = Math.min(Math.max(Math.round(comprimentoDaBarra / 2 - xs.clock - larguraDe("clock") / 2), ponta),
                                       Math.max(ponta, fim))
            const nosCantos = relogioNaBarra >= 2
            const relogio = xs.clock
            const desvio = v => (!nosCantos || v === relogio ? doRelogio : v < relogio ? ponta : Math.max(doRelogio, fim)) - ponta
            for (const n in xs)
                xs[n] += desvio(xs[n])
            for (let i = 0; i < xsDasLinhas.length; i++)
                xsDasLinhas[i] += desvio(xsDasLinhas[i])
            largura = Math.max(largura, comprimentoDaBarra - 2 * ponta)
        }
        return {x: xs, linhas: xsDasLinhas, largura: excesso > 0 ? espacoDeVer : largura, larguraNatural: largura,
                excesso: excesso, ordem: postos.ordem}
    }
    // Os itens como estão na tela: rolados por quanto a roda os deslizou (mod: m_pillScroll).
    readonly property var disposicao: {
        const d = disposicaoNatural
        if (d.excesso <= 0)
            return d
        const desvio = -Math.min(Math.max(rolagem.value, 0), d.excesso)
        const xs = {}
        for (const n in d.x)
            xs[n] = d.x[n] + desvio
        return {x: xs, linhas: d.linhas.map(v => v + desvio), largura: d.largura, larguraNatural: d.larguraNatural,
                excesso: d.excesso, ordem: d.ordem}
    }
    // O meio de cada item à mostra, a partir da ponta da pílula (o `meio` do clique): o modelo o
    // guarda para abrir sob o item um painel pedido sem clique (a Central, o atalho, o lembrete).
    // A mídia e os comandos contam só o ícone, sem os botões; a lista da bandeja é o "⋯"; o uso,
    // cada vaga (mod: IslandSlot::rect por item, 117897).
    readonly property var meios: {
        const m = {}
        // Um item rolado para fora da pílula conta como fora dela (mod: 106481, os que saem do que se vê).
        for (const n of disposicao.ordem)
            if (!rolando || (disposicao.x[n] + larguraDe(n) > 0 && disposicao.x[n] < conteudo.width))
                m[n] = inicioDoConteudo + disposicao.x[n] + larguraDe(n) / 2
        if (m.media !== undefined)
            m.media = inicioDoConteudo + disposicao.x.media + midia.width / 2
        if (m.commands !== undefined)
            m.commands = inicioDoConteudo + disposicao.x.commands + vagaDeIcone / 2
        if (comMaisDaBandeja && m.tray !== undefined)
            m.trayList = inicioDoConteudo + disposicao.x.tray + vagaDeIcone / 2
        if (m.usage !== undefined)
            usoNaPilula.vagas.forEach((v, i) => { m["usage:" + v.kind] = usoNaPilula.meioDa(i) })
        return m
    }
    // Onde um item arrastado até `x` (no conteúdo) cai: depois do último cujo meio passou,
    // ou além de uma ponta; e o x da marca.
    function destino(nome, x) {
        const lado = x < -espacoNasPontas ? -1 : x > conteudo.width + espacoNasPontas ? 1 : 0
        let depois = ""
        let marca = -espacoEntreItens / 2
        for (const n of disposicao.ordem) {
            if (n !== nome && disposicao.x[n] + larguraDe(n) / 2 < x) {
                depois = n
                marca = disposicao.x[n] + larguraDe(n) + espacoEntreItens / 2
            }
        }
        return {depois: depois, lado: lado, marca: marca}
    }
    readonly property int alturaAberta: aparencia.pillHeight
    // O clique direito em (x, y) da pílula: sobre um ícone da bandeja, o menu do aplicativo
    // (verdadeiro); fora deles, quem chamou mostra a engrenagem.
    function cliqueDireito(x, y) {
        const p = mapToItem(conteudo, x, y)
        const item = conteudo.enabled ? conteudo.childAt(p.x, conteudo.height / 2) : null
        if (!item || item.objectName !== "iconeDaBandeja")
            return false
        item.menu()
        return true
    }

    // Os comandos escolhidos como botão (CommandsModel::pinnedButtons), cada um depois do ícone do
    // painel (mod: PillGroup::Commands, 105868).
    readonly property var botoesDeComandos: ilha && ilha.commands && itens.indexOf("commands") >= 0 ? ilha.commands.pinnedButtons : []

    // O item sob arquivos arrastados (IslandModel::filesOnItem): aceso como sob o mouse (mod:
    // m_hover em Island::DragOverAt, 117525).
    property string itemComArquivos: ""
    // O item sob o mouse, seu nome (a dica) e seu centro na pílula.
    readonly property Item itemSobOMouse: mouse.hovered && conteudo.enabled
        ? conteudo.childAt(mouse.point.position.x, conteudo.height / 2)
        : itemComArquivos === "folders" && pastas.visible ? pastas : null
    readonly property string dica: itemSobOMouse && itemSobOMouse.nome ? itemSobOMouse.nome : ""
    // O item no ponto `x` da pílula; os rolados para fora, atrás das pontas, não contam.
    function itemEm(x) {
        const p = mapToItem(conteudo, x, 0).x
        return conteudo.enabled && (!rolando || (p >= 0 && p <= conteudo.width)) ? conteudo.childAt(p, conteudo.height / 2) : null
    }
    // O grupo do item no ponto `x` da pílula ("" fora dos itens).
    function grupoEm(x) {
        const i = itemEm(x)
        return i && i.grupo ? i.grupo : ""
    }
    // O centro na pílula do item no ponto `x` (de onde o painel dele sai).
    function meioEm(x) {
        const i = itemEm(x)
        return i ? inicioDoConteudo + i.x + i.width / 2 : 0
    }
    // O alfinete aparece depois de um tempo no mesmo ícone da bandeja (TrayModel::hoverIcon).
    onItemSobOMouseChanged: {
        if (bandeja !== null)
            bandeja.hoverIcon(itemSobOMouse && itemSobOMouse.objectName === "iconeDaBandeja" ? itemSobOMouse.modelData.id : "")
        acende()
    }
    readonly property real centroDoItemSobOMouse: itemSobOMouse
        ? inicioDoConteudo + itemSobOMouse.x + itemSobOMouse.width / 2 : larguraAberta / 2
    // A dica mais larga que a pílula pode mostrar e quanto seu ícone se afasta do meio.
    // Sem a seta (um entalhe), a do volume.
    // Entram também as dicas dos relógios mundiais, de várias linhas (a do item e a do relógio, mod:
    // 110751 e 110746) e a dos indicadores de privacidade, com os apps (110916), e a do uso de IA (110793) e a dos botões dos comandos (110782): a superfície guarda a largura da de linha mais longa (que a dica quebra em
    // 320 px, 117018) e a altura da de mais linhas.
    // shortcut: a de mais letras, não a mais larga medida; trocar quando a dica tiver superfície própria.
    function linhaMaisLonga(texto) {
        return texto.split("\n").reduce((maior, linha) => Math.max(maior, linha.length), 0)
    }
    function linhas(texto) {
        return texto.split("\n").length
    }
    function itemDeMaisDica(medida) {
        // Só os que aparecem: um rolado para fora não pede largura à superfície.
        const aVista = i => !rolando || (i.x + i.width > 0 && i.x < conteudo.width)
        let maior = comSeta ? seta : volume.visible ? volume : null
        const candidatos = [hora.visible ? hora : null, relogiosMundiais, privacidade.visible ? privacidade : null, usoDeIA.visible ? usoDeIA : null,
                            velocidadeDaRede.visible ? velocidadeDaRede : null]
        for (let i = 0; i < iconesDaBandeja.count; i++)
            candidatos.push(iconesDaBandeja.itemAt(i))
        // Os botões dos comandos, de nome e teclas em duas linhas (mod 110782).
        for (let i = 0; i < repetidorDosComandos.count; i++)
            candidatos.push(repetidorDosComandos.itemAt(i))
        for (const icone of candidatos)
            if (icone && icone.nome !== "" && aVista(icone) && (!maior || medida(icone.nome) > medida(maior.nome)))
                maior = icone
        return maior
    }
    readonly property Item itemDaMaiorDica: itemDeMaisDica(linhaMaisLonga)
    readonly property Item itemDaDicaMaisAlta: itemDeMaisDica(linhas)
    readonly property string dicaMaisAlta: itemDaDicaMaisAlta ? itemDaDicaMaisAlta.nome : ""
    // A dica do relógio aparece também com as dicas desligadas (mod: 117014).
    readonly property bool dicaDoRelogio: itemSobOMouse !== null && itemSobOMouse.objectName === "hora" && itemSobOMouse.nome !== ""
    readonly property string maiorDica: itemDaMaiorDica ? itemDaMaiorDica.nome : ""
    // O item de volume e quanto o meio dele se afasta do meio da pílula: a bolha da escolha
    // da saída fica sob ele.
    readonly property bool comVolumeAVista: volume.visible
    readonly property real centroDoVolume: inicioDoConteudo + volume.x + volume.width / 2
    readonly property real afastamentoDoVolume: espacoNasPontas + volume.x + volume.width / 2 - larguraAberta / 2
    // O mesmo para o brilho e os perfis: a bolha de texto de cada um fica sob o item (mod:
    // SlotMiddle(IslandItem::Brightness), 104847, e (Profiles), 111797).
    readonly property bool comBrilhoAVista: brilho.visible
    readonly property real afastamentoDoBrilho: espacoNasPontas + brilho.x + brilho.width / 2 - larguraAberta / 2
    readonly property bool comPerfisAVista: botaoDePerfis.visible
    readonly property real afastamentoDosPerfis: espacoNasPontas + botaoDePerfis.x + botaoDePerfis.width / 2 - larguraAberta / 2
    readonly property real afastamentoDaMaiorDica: !itemDaMaiorDica ? 0
        : Math.abs(espacoNasPontas + itemDaMaiorDica.x + itemDaMaiorDica.width / 2 - larguraAberta / 2)

    // Opção "cantos" (mod: 108687-108696).
    radius: Math.min(width, height) / 2 * (aparencia.cornerShare + (1 - aparencia.cornerShare) * linha)
    color: aparencia.background
    clip: true

    // O vidro (decisão 0006): a luz sobre a tinta, por baixo de tudo o mais; esmaece com a forma.
    property bool comVidro: false
    property real quantoDoVidro: 1
    Vidro {
        objectName: "vidro"
        anchors.fill: parent
        visible: pilula.comVidro
        aparencia: pilula.aparencia
        raio: pilula.radius
        aro: true
        luz: pilula.aparencia.glassLightOn && pilula.aparencia.glassRimOn
        brilhoDoTopo: pilula.aparencia.glassRimOn
        aroEscuro: !pilula.aparencia.glassRimOn
        quanto: pilula.quantoDoVidro
    }

    // A pílula enchendo com o progresso dos trabalhos ou a carga da bateria (mod: DrawFill, 113349),
    // por baixo dos itens; some quando a pílula vira linha (113522-113530, 108782).
    Loader {
        id: carregaPreenchimento
        anchors.fill: parent
        active: pilula.ilha !== null
        sourceComponent: Preenchimento {
            fill: pilula.ilha.fill
            // Some com a pílula virando linha (113522, 108782) e, na Barra, com ela fechando no relógio
            // (`1 - clock * 3`, 108528).
            aparece: (1 - pilula.linha) * (1 - Math.max(0, Math.min(pilula.relogioFechando * 3, 1)))
            escala: pilula.aparencia.scale
            emPe: pilula.emPe
            aEsquerda: pilula.aEsquerda
            raio: pilula.radius
            raioCE: pilula.preenchimentoRaios[0]
            raioCD: pilula.preenchimentoRaios[1]
            raioBD: pilula.preenchimentoRaios[2]
            raioBE: pilula.preenchimentoRaios[3]
            ombroEsq: pilula.preenchimentoOmbroEsq
            ombroDir: pilula.preenchimentoOmbroDir
            nivel: pilula.nivel
            antes: pilula.preenchimentoAntes
            total: pilula.preenchimentoTotal
        }
    }

    // O desenho do preenchimento, de onde o entalhe tira o que enche os ombros dele.
    readonly property alias preenchimento: carregaPreenchimento.item

    Anel {
        id: anelDaBateria
        anchors.fill: parent
        visible: pilula.comAnel && pilula.ilha !== null
        carga: pilula.ilha !== null ? pilula.ilha.fill.ringPercent : -1
        escala: pilula.aparencia.scale
        // Some com o aviso saindo da pílula, como o preenchimento (mod: 108790).
        quantidade: (1 - pilula.linha) * (pilula.ilha !== null ? pilula.ilha.fill.bannerLeft : 1)
        readonly property var forma: daPilula(pilula.width, pilula.height, pilula.radius, espessura)
        caminho: forma.d
        comprimento: forma.comprimento
    }

    // Realce atrás do item sob o mouse: 4 para dentro da pílula, 2 além do item de cada
    // lado, pontas redondas (mod: 109073-109085); em pé, 4 para dentro das laterais. Cada item
    // acende e apaga a seu tempo, com uma mola de 0,2 s (HoverFades, 30491, e 109033): passando de
    // um para outro, o de antes apaga enquanto o novo acende, e por isso são vários realces, um
    // por item aceso ou apagando (os que acabaram de apagar voltam a servir). A "⋯" da bandeja
    // fica acesa com a lista aberta (109040). É uma decoração: das animações parciais em diante, na hora.
    // (Uma lista que só cresce: com um número no lugar, o Repeater refaria os que já existem.)
    readonly property int brilhos: listaDeRealces.count
    ListModel {
        id: listaDeRealces
    }
    function acende() {
        const acesos = []
        if (itemSobOMouse !== null)
            acesos.push(itemSobOMouse)
        if (bandeja !== null && bandeja.listOpen && maisDaBandeja.visible && acesos.indexOf(maisDaBandeja) < 0)
            acesos.push(maisDaBandeja)
        const achados = []
        for (let i = 0; i < brilhos; ++i) {
            const b = realces.itemAt(i)
            b.ligado = acesos.indexOf(b.item) >= 0
            if (b.ligado)
                achados.push(b.item)
        }
        for (const novo of acesos) {
            if (achados.indexOf(novo) >= 0)
                continue
            let livre = null
            for (let i = 0; i < brilhos && livre === null; ++i)
                if (realces.itemAt(i).item === null)
                    livre = realces.itemAt(i)
            if (livre === null) {
                listaDeRealces.append({})
                livre = realces.itemAt(brilhos - 1)
            }
            livre.item = novo
            livre.ligado = true
        }
        contaOsRealces()
    }
    Connections {
        target: pilula.bandeja
        function onListOpenChanged() { pilula.acende() }
    }
    Repeater {
        id: realces
        model: listaDeRealces
        Rectangle {
            id: realce
            // O item que ele acende (nulo: livre), e se é para estar aceso.
            property Item item: null
            property bool ligado: false
            readonly property real margem: Math.round(4 * pilula.aparencia.scale)
            readonly property real inicio: item ? pilula.inicioDoConteudo + item.x - margem / 2 : 0
            readonly property real comprimento: item ? item.width + margem : 0
            readonly property bool mexendo: item !== null && (brilho.moving || !ligado)
            function avancar(segundos) {
                brilho.advance(segundos)
                if (!ligado && brilho.value <= 0)
                    item = null
            }
            Mola {
                id: brilho
                seconds: 0.2
                level: pilula.nivel >= 1 ? 2 : 0
                target: realce.ligado ? 1 : 0
            }
            objectName: "realce"
            visible: pilula.aparencia.hoverHighlight && item !== null && brilho.value > 0.01
            x: pilula.emPe ? margem : inicio
            y: pilula.emPe ? inicio : conteudo.y + margem
            width: pilula.emPe ? pilula.width - 2 * margem : comprimento
            height: pilula.emPe ? comprimento : conteudo.height - 2 * margem
            radius: Math.min(width, height) / 2
            color: pilula.aparencia.highlight
            opacity: conteudo.opacity * brilho.value
        }
    }
    // Algum realce ainda se mexe (o relógio de quadros só anda enquanto isso).
    property bool realcando: false
    function contaOsRealces() {
        let algum = false
        for (let i = 0; i < brilhos; ++i)
            algum = algum || realces.itemAt(i).mexendo
        realcando = algum
    }

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    // Do tamanho da pílula aberta e centrado: a forma, ao encolher, o recorta.
    // As linhas separadoras: meia altura da pílula, 1 px, o texto a 30% (mod: 108981).
    // Fora do conteúdo, para o mouse sobre elas não achar um item.
    Item {
        anchors.fill: conteudo
        rotation: conteudo.rotation
        opacity: conteudo.opacity
        Repeater {
            model: pilula.disposicao.linhas
            Rectangle {
                required property real modelData
                objectName: "linhaSeparadora"
                readonly property real traco: Math.max(1, Math.round(pilula.aparencia.scale))
                x: Math.floor(modelData + (pilula.larguraDaLinha - traco) / 2 + 0.5)
                y: Math.round(parent.height / 2 - Math.round(parent.height * 0.25))
                width: traco
                height: 2 * Math.round(parent.height * 0.25)
                color: Qt.alpha(pilula.aparencia.glassText, 0.3)
            }
        }
        // Onde o ícone da bandeja arrastado vai cair.
        Rectangle {
            objectName: "marcaDaBandeja"
            readonly property var fim: pilula.arrastoDaBandeja !== ""
                ? pilula.destinoDaBandeja(pilula.arrastoDaBandeja, pilula.pontoDoArrastoDaBandeja) : null
            visible: fim !== null && fim.marca >= 0
            x: fim ? Math.round(fim.marca - 1) : 0
            y: Math.round(parent.height * 0.2)
            width: 2
            height: Math.round(parent.height * 0.6)
            radius: 1
            color: Qt.rgba(0.04, 0.52, 1, 1)
        }
        // Onde o item arrastado com Ctrl vai cair.
        Rectangle {
            objectName: "marcaDoArrasto"
            visible: arrasto.nome !== "" && arrasto.active && arrasto.solto.lado === 0
            x: Math.round(arrasto.solto.marca - 1)
            y: Math.round(parent.height * 0.2)
            width: 2
            height: Math.round(parent.height * 0.6)
            radius: 1
            color: Qt.rgba(0.04, 0.52, 1, 1)
        }
    }

    // A roda fora dos itens que a usam rola os itens que não cabem; os que a usam passam a sua para
    // cá nas vezes em que o mod rola (rolaComRoda). Por baixo do conteúdo, para ele não ganhar um
    // filho que o `childAt` ache.
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.NoButton
        onWheel: (roda) => {
            if (!pilula.rolaComRoda(roda, false))
                roda.accepted = false
        }
    }

    // Rolando, a ponta com mais itens além dela esmaece na cor da pílula (mod: fadeEnd, 110126), 22 de
    // largura, sem cobrir a borda (1,5). Do tamanho do conteúdo e girando com ele, mas fora dele: o
    // `childAt` não os acha, e o mouse passa por eles.
    Item {
        objectName: "esmaecimento"
        z: 1
        anchors.centerIn: parent
        anchors.horizontalCenterOffset: pilula.desvioX
        anchors.verticalCenterOffset: pilula.desvioY
        rotation: pilula.emPe ? 90 : 0
        width: conteudo.width
        height: conteudo.height
        Repeater {
            model: pilula.rolando ? [true, false] : []
            Rectangle {
                required property bool modelData
                objectName: modelData ? "esmaeceOComeco" : "esmaeceOFim"
                visible: modelData ? pilula.rolagemAtual > 0.5 : pilula.rolagemAtual < pilula.disposicaoNatural.excesso - 0.5
                x: modelData ? 0 : parent.width - width
                width: Math.round(22 * pilula.aparencia.scale)
                height: (pilula.emPe ? pilula.width : pilula.height) - 3
                anchors.verticalCenter: parent.verticalCenter
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0; color: modelData ? pilula.corDoEsmaecer : Qt.alpha(pilula.corDoEsmaecer, 0) }
                    GradientStop { position: 1; color: modelData ? Qt.alpha(pilula.corDoEsmaecer, 0) : pilula.corDoEsmaecer }
                }
            }
        }
    }

    Item {
        id: conteudo
        z: 0
        anchors.centerIn: parent
        anchors.horizontalCenterOffset: pilula.desvioX
        anchors.verticalCenterOffset: pilula.desvioY
        rotation: pilula.emPe ? 90 : 0
        // Invisível na linha, não pode ficar com os cliques dela.
        enabled: opacity > 0
        // Em pé, da vaga de um ícone: cada item de uma vaga gira inteiro, sem passar dela.
        height: pilula.emPe ? pilula.vagaDeIcone : pilula.alturaAberta
        // Largura inteira, para a pílula cair em pixels inteiros.
        width: pilula.disposicao.largura
        // Rolando, só o que está entre as pontas redondas aparece (mod: 108913).
        clip: pilula.rolando

        HoverHandler {
            id: mouse
        }

        // Ctrl + arrastar um item (mod: Island::DragGroup, 116771): passa de 6 px, fecha o
        // painel e, solto, leva o item para lá.
        DragHandler {
            id: arrasto
            target: null
            enabled: pilula.arrastaComCtrl && conteudo.enabled
            // Com o Ctrl seguro no compositor, qualquer evento serve; senão, o evento traz o Ctrl.
            acceptedModifiers: (pilula.teclasSeguras & Qt.ControlModifier) ? Qt.KeyboardModifierMask
                                                                         : Qt.ControlModifier
            dragThreshold: Math.round(6 * pilula.aparencia.scale)
            property string nome: ""
            property real ultimoX: 0
            readonly property var solto: pilula.destino(nome, ultimoX)
            onCentroidChanged: if (active) ultimoX = centroid.position.x
            onActiveChanged: {
                if (active) {
                    const item = conteudo.childAt(centroid.pressPosition.x, conteudo.height / 2)
                    nome = item && item.grupo ? item.grupo : ""
                    ultimoX = centroid.position.x
                    if (nome !== "")
                        pilula.arrastoComecou()
                } else if (nome !== "") {
                    const fim = pilula.destino(nome, ultimoX)
                    const arrastado = nome
                    nome = ""
                    pilula.itemArrastado(arrastado, fim.depois, fim.lado)
                }
            }
        }

        // A bandeja: "⋯", que abre os ícones não fixados (de lado, aqui, ou no painel sob a
        // pílula), e um ícone por aplicativo, lado a lado, com o nome dele na dica. O clique e a
        // roda vão ao aplicativo com o ponto da tela, como no painel do Plasma
        // (StatusNotifierItem.qml); o clique direito (ver cliqueDireito) abre o menu dele; o
        // botão do meio, ou o alfinete que aparece depois de dois segundos, fixa ou solta.
        Item {
            rotation: pilula.giro
            id: maisDaBandeja
            objectName: "maisDaBandeja"
            visible: pilula.comMaisDaBandeja
            readonly property string grupo: "tray"
            readonly property string nome: qsTr("Mais ícones")
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            x: pilula.disposicao.x.tray || 0
            width: pilula.vagaDeIcone
            height: parent.height
            Accessible.role: Accessible.Button
            Accessible.name: nome
            Accessible.onPressAction: pilula.bandeja.clickMore(meio)
            Icone {
                anchors.centerIn: parent
                tamanho: pilula.tamanhoDoIcone
                cor: pilula.aparencia.icon
                opacity: pilula.bandeja && pilula.bandeja.listOpen ? 0.6 : 1
                nome: "more"
            }
            TapHandler {
                onTapped: pilula.bandeja.clickMore(maisDaBandeja.meio)
            }
            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.NoButton
                onWheel: (roda) => pilula.bandeja.wheelList(roda.angleDelta.y)
            }
        }
        Repeater {
            id: iconesDaBandeja
            // Pelo número de ícones, não pela lista: um ícone que muda não refaz os outros, e o
            // mouse sobre eles (a dica, um clique começado) não se perde.
            model: pilula.iconesNaBandeja
            Item {
                rotation: pilula.giro
                id: iconeDaBandeja
                required property int index
                readonly property var modelData: pilula.iconesDaBandejaNaPilula[index] || {id: "", name: "", icon: "", pinned: true}
                objectName: "iconeDaBandeja"
                readonly property string grupo: "tray"
                readonly property string nome: modelData.name
                x: (pilula.disposicao.x.tray || 0)
                   + (index + (pilula.comMaisDaBandeja ? 1 : 0)) * (pilula.vagaDeIcone + pilula.espacoEntreItens)
                width: pilula.vagaDeIcone
                height: parent.height
                Accessible.role: Accessible.Button
                Accessible.name: nome
                Accessible.onPressAction: ativa()
                readonly property real meio: pilula.inicioDoConteudo + x + width / 2

                function ponto() {
                    const p = mapToGlobal(width / 2, height / 2)
                    return Qt.point(Math.round(p.x), Math.round(p.y))
                }
                function ativa() {
                    const p = ponto()
                    pilula.bandeja.activate(modelData.id, p.x, p.y, meio)
                }
                function menu() {
                    const p = ponto()
                    pilula.bandeja.contextClick(modelData.id, p.x, p.y, meio)
                }

                Image {
                    anchors.centerIn: parent
                    width: Math.round(pilula.tamanhoDoIcone)
                    height: width
                    sourceSize: Qt.size(width, height)
                    fillMode: Image.PreserveAspectFit
                    source: iconeDaBandeja.modelData.icon
                    // Arrastado, segue o mouse.
                    transform: Translate {
                        x: arrastoDoIcone.active ? arrastoDoIcone.activeTranslation.x : 0
                        y: arrastoDoIcone.active ? arrastoDoIcone.activeTranslation.y : 0
                    }
                }
                // Arrastar (sem Ctrl, que é o arrastar do grupo inteiro) leva o ícone a outro
                // lugar da bandeja, ou para fora da pílula, à lista (mod: Island::DragTrayIcon).
                DragHandler {
                    id: arrastoDoIcone
                    target: null
                    // Ganha do arrastar da pílula inteira (islandFreeDrag), que fica com o resto dela.
                    grabPermissions: PointerHandler.CanTakeOverFromAnything
                    enabled: !(pilula.teclasSeguras & Qt.ControlModifier)
                    acceptedModifiers: Qt.NoModifier
                    dragThreshold: Math.round(6 * pilula.aparencia.scale)
                    onCentroidChanged: if (active)
                        pilula.pontoDoArrastoDaBandeja = iconeDaBandeja.mapToItem(conteudo, centroid.position)
                    onActiveChanged: {
                        if (active) {
                            pilula.pontoDoArrastoDaBandeja = iconeDaBandeja.mapToItem(conteudo, centroid.position)
                            pilula.arrastoDaBandeja = iconeDaBandeja.modelData.id
                        } else if (pilula.arrastoDaBandeja !== "") {
                            const id = pilula.arrastoDaBandeja
                            pilula.arrastoDaBandeja = ""
                            pilula.soltaDaBandeja(id, pilula.pontoDoArrastoDaBandeja)
                        }
                    }
                }
                // O alfinete: fixa o não fixado, solta o fixado.
                Rectangle {
                    id: alfinete
                    objectName: "alfinete"
                    readonly property real lado: Math.round(14 * pilula.aparencia.scale)
                    visible: pilula.bandeja !== null && pilula.bandeja.pinShown === iconeDaBandeja.modelData.id
                    x: parent.width - lado
                    y: Math.round(2 * pilula.aparencia.scale)
                    width: lado
                    height: lado
                    radius: lado / 2
                    color: Qt.rgba(0.04, 0.52, 1, 1)
                    Accessible.role: Accessible.Button
                    Accessible.name: iconeDaBandeja.modelData.pinned ? qsTr("Soltar da pílula") : qsTr("Fixar na pílula")
                    Accessible.onPressAction: pilula.bandeja.togglePin(iconeDaBandeja.modelData.id)
                    Icone {
                        anchors.centerIn: parent
                        tamanho: Math.round(9 * pilula.aparencia.scale)
                        cor: "white"
                        nome: iconeDaBandeja.modelData.pinned ? "unpin" : "pin"
                    }
                }
                TapHandler {
                    onTapped: (ponto) => {
                        if (alfinete.visible && alfinete.contains(alfinete.mapFromItem(iconeDaBandeja, ponto.position)))
                            pilula.bandeja.togglePin(iconeDaBandeja.modelData.id)
                        else
                            iconeDaBandeja.ativa()
                    }
                }
                TapHandler {
                    acceptedButtons: Qt.MiddleButton
                    onTapped: pilula.bandeja.togglePin(iconeDaBandeja.modelData.id)
                }
                MouseArea {
                    anchors.fill: parent
                    acceptedButtons: Qt.NoButton
                    onWheel: (roda) => {
                        if (pilula.rolaComRoda(roda, false))
                            return
                        // Sobre os abertos de lado, a roda rola a lista, se ela passa do limite.
                        if (!iconeDaBandeja.modelData.pinned && pilula.bandeja.wheelList(roda.angleDelta.y))
                            return
                        pilula.bandeja.wheel(iconeDaBandeja.modelData.id, roda.angleDelta.x, roda.angleDelta.y)
                    }
                }
            }
        }

        // O que está tocando: a nota, ou a capa e o título (até a largura escolhida, rolando
        // enquanto toca, se pedido; com o artista ao lado, se o título é curto); o clique abre
        // o painel. A roda troca de música, com a opção, ou muda o volume (mod: 119988 e
        // 120012). Outra música: o título de antes sobe e sai enquanto o novo sobe de baixo, a
        // capa de antes esmaece na nova e a largura acompanha (mod: m_mediaSwap, 74703).
        Item {
            id: midia
            objectName: "midia"
            readonly property string grupo: "media"
            x: pilula.disposicao.x.media || 0
            visible: pilula.comMidia && pilula.tocando !== null && pilula.tocando.itemShown
            readonly property bool comCapa: visible && pilula.tocando.coverShown
            // Em pé, sem o título (mod: 105550).
            readonly property bool comTitulo: visible && pilula.tocando.titleShown && !pilula.emPe
            readonly property real lado: Math.round(18 * pilula.aparencia.scale)
            readonly property real limite: Math.round((visible ? pilula.tocando.titleLimit : 0) * pilula.aparencia.scale)
            // Mod: kMediaTitleShortWidth (28018), o título curto com o artista.
            readonly property bool curto: comTitulo && pilula.tocando.artist !== ""
                                          && medida.advanceWidth < 90 * pilula.aparencia.scale
            // A linha cantada no lugar do título, sem o artista (islandLyricsInTitle; mod:
            // LyricsInTitle, 100629, e 105565). Em pé, não (o título também não).
            readonly property bool comLetra: comTitulo && pilula.ilha !== null && pilula.ilha.lyrics.inTitle
            // Fora de "Segue a linha", o título fica tão largo quanto a linha mais larga desde
            // que a letra entrou no lugar dele (mod: m_titleLyricsWidth, 105606-105618).
            readonly property bool letraMantida: comLetra && pilula.ilha.lyrics.line !== "" && !pilula.ilha.lyrics.widthFollows
            property real larguraDaLetraMantida: 0
            readonly property real larguraDoTextoDoTitulo: Math.min(titulo.implicitWidth, limite)
            onLetraMantidaChanged: larguraDaLetraMantida = letraMantida ? larguraDoTextoDoTitulo : 0
            onLarguraDoTextoDoTituloChanged: {
                if (letraMantida)
                    larguraDaLetraMantida = Math.max(larguraDaLetraMantida, larguraDoTextoDoTitulo)
            }
            readonly property string textoDoTitulo: !comTitulo ? "" : comLetra ? pilula.ilha.lyrics.line
                : curto ? pilula.tocando.title + " · " + pilula.tocando.artist : pilula.tocando.title
            readonly property real larguraDoTitulo: titulo.width + (larguraAntes - titulo.width) * trocaDoTitulo.value
            // Mod: MediaTitleSlotWidth (48390).
            width: !comCapa ? pilula.vagaDeIcone
                : lado + (comTitulo ? Math.round(8 * pilula.aparencia.scale) + Math.round(larguraDoTitulo)
                                      + Math.round(4 * pilula.aparencia.scale) : 0)
            height: parent.height

            readonly property string nome: qsTr("O que está tocando")
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: comCapa && pilula.tocando.title !== "" ? nome + ": " + pilula.tocando.title : nome
            Accessible.onPressAction: pilula.itemClicado("media", meio)

            TextMetrics {
                id: medida
                font: titulo.font
                text: midia.comTitulo ? pilula.tocando.title : ""
            }
            TextMetrics {
                id: medidaAntes
                font: titulo.font
                text: midia.tituloAntes
            }
            readonly property real larguraAntes: Math.min(Math.ceil(medidaAntes.advanceWidth), limite)

            // A troca: só com as animações todas (são decorações; mod: SpringDecoration).
            property string tituloMostrado: ""
            property string tituloAntes: ""
            onTextoDoTituloChanged: {
                if (tituloMostrado !== "" && textoDoTitulo !== "" && pilula.nivel === 0) {
                    tituloAntes = tituloMostrado
                    trocaDoTitulo.value = 1
                }
                tituloMostrado = textoDoTitulo
            }
            property string capaMostrada: ""
            property string capaAntes: ""
            readonly property string capaAgora: comCapa ? pilula.tocando.artUrl : ""
            onCapaAgoraChanged: {
                if (capaMostrada !== "" && capaAgora !== "" && comTitulo && pilula.nivel === 0) {
                    capaAntes = capaMostrada
                    trocaDaCapa.value = 1
                }
                capaMostrada = capaAgora
            }
            Mola {
                id: trocaDoTitulo
                target: 0
                seconds: 0.55
                level: pilula.nivel
            }
            Mola {
                id: trocaDaCapa
                target: 0
                seconds: 0.6
                level: pilula.nivel
            }

            Icone {
                rotation: pilula.giro
                visible: !midia.comCapa
                x: Math.round((pilula.vagaDeIcone - width) / 2)
                anchors.verticalCenter: parent.verticalCenter
                nome: "music"
                cor: pilula.aparencia.icon
                tamanho: pilula.tamanhoDoIcone
            }
            Rectangle {
                rotation: pilula.giro
                id: capa
                objectName: "capaNaPilula"
                visible: midia.comCapa
                width: midia.lado
                height: midia.lado
                radius: Math.round(4 * pilula.aparencia.scale)
                anchors.verticalCenter: parent.verticalCenter
                color: Qt.alpha(pilula.aparencia.icon, 0.25)
                Capa {
                    objectName: "capaAntes"
                    visible: trocaDaCapa.value > 0.01
                    anchors.fill: parent
                    fonte: visible ? midia.capaAntes : ""
                    raio: capa.radius
                    opacity: trocaDaCapa.value
                }
                Capa {
                    anchors.fill: parent
                    fonte: midia.capaAgora
                    raio: capa.radius
                    opacity: 1 - trocaDaCapa.value
                }
            }
            Item {
                x: capa.width + Math.round(8 * pilula.aparencia.scale)
                width: midia.larguraDoTitulo
                height: parent.height
                clip: trocaDoTitulo.value > 0
                Rolante {
                    objectName: "tituloAntes"
                    visible: trocaDoTitulo.value > 0.01
                    y: -height * (1 - trocaDoTitulo.value)
                    width: midia.larguraAntes
                    height: parent.height
                    opacity: trocaDoTitulo.value
                    text: midia.tituloAntes
                    color: titulo.color
                    font: titulo.font
                }
                Rolante {
                    id: titulo
                    objectName: "tituloNaPilula"
                    visible: midia.comTitulo
                    y: height * trocaDoTitulo.value
                    opacity: 1 - trocaDoTitulo.value
                    width: Math.max(midia.larguraDoTextoDoTitulo, midia.letraMantida ? midia.larguraDaLetraMantida : 0)
                    height: parent.height
                    text: midia.textoDoTitulo
                    rolando: midia.comTitulo && pilula.tocando.titleScrolls
                    color: pilula.aparencia.glassText
                    font.family: pilula.aparencia.textFont || inter.font.family
                    font.pixelSize: Math.round(pilula.aparencia.textSize)
                    font.weight: Font.DemiBold
                }
            }

            TapHandler {
                onTapped: pilula.itemClicado("media", midia.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "media" : "", midia.meio)
            }
            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.NoButton
                onWheel: (roda) => pilula.rodaNaMidia(roda)
            }
        }

        // Os botões de mídia: anterior, tocar ou pausar, próxima; ou só tocar e pausar.
        Item {
            id: botoesDeMidia
            objectName: "botoesDeMidia"
            readonly property string grupo: "media"
            x: midia.x + midia.width + pilula.espacoEntreItens
            visible: midia.visible && pilula.tocando.buttonsShown
            width: fila.width
            height: parent.height
            readonly property string nome: qsTr("Controles de mídia")
            // Maiores com a opção, nunca mais altos que a pílula (mod: MediaButtonsFit, 48384).
            readonly property real fator: !visible ? 1
                : Math.max(1, Math.min(pilula.tocando.buttonsScale,
                                       (pilula.alturaAberta - Math.round(6 * pilula.aparencia.scale)) / pilula.tamanhoDoIcone))

            Row {
                id: fila
                height: parent.height
                Repeater {
                    model: botoesDeMidia.visible && pilula.tocando.onlyPlayPause ? ["tocar"] : ["anterior", "tocar", "proxima"]

                    Item {
                        id: botao
                        required property string modelData
                        readonly property bool ativo: !botoesDeMidia.visible ? false
                            : modelData === "anterior" ? pilula.tocando.canPrevious
                            : modelData === "proxima" ? pilula.tocando.canNext : pilula.tocando.canPlayPause
                        objectName: "botaoDeMidia-" + modelData
                        width: Math.round(pilula.vagaDeIcone * botoesDeMidia.fator)
                        height: parent.height
                        Accessible.role: Accessible.Button
                        Accessible.name: modelData === "anterior" ? qsTr("Anterior")
                            : modelData === "proxima" ? qsTr("Próxima")
                            : botoesDeMidia.visible && pilula.tocando.playing ? qsTr("Pausar") : qsTr("Tocar")
                        Accessible.onPressAction: aperta()
                        function aperta() {
                            if (modelData === "anterior")
                                pilula.tocando.previous()
                            else if (modelData === "proxima")
                                pilula.tocando.next()
                            else
                                pilula.tocando.playPause()
                        }

                        Icone {
                            rotation: pilula.giro
                            anchors.centerIn: parent
                            nome: botao.modelData === "anterior" ? "previous-track"
                                : botao.modelData === "proxima" ? "next-track"
                                : botoesDeMidia.visible && pilula.tocando.playing ? "pause" : "play"
                            cor: pilula.aparencia.icon
                            tamanho: pilula.tamanhoDoIcone * botoesDeMidia.fator
                            opacity: botao.ativo ? 1 : 0.7
                        }
                        TapHandler {
                            onTapped: botao.aperta()
                        }
                    }
                }
            }
            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.NoButton
                onWheel: (roda) => pilula.rodaNaMidia(roda)
            }
        }

        // Os aplicativos com notificações não lidas, cada um com a sua contagem; o clique
        // executa a ação padrão da notificação mais nova dele (mod: PillGroup::Apps).
        // islandFoldApps: recolhidos numa seta, saem com o mouse nela ou neles, com o clique
        // nela e com uma notificação nova, e a pílula cresce junto (mod: 105326-105343).
        Row {
            id: aplicativos
            objectName: "aplicativos"
            readonly property string grupo: "apps"
            x: pilula.disposicao.x.apps || 0
            visible: pilula.comNotificacoes && pilula.notificacoes !== null && pilula.itens.indexOf("apps") >= 0
            height: parent.height
            spacing: Math.round(4 * pilula.aparencia.scale)
            readonly property bool recolhidos: visible && pilula.notificacoes.appsFolded
            // A dica: a da seta (mod: 110738) com eles recolhidos.
            readonly property string nome: recolhidos && !pilula.notificacoes.appsOpen ? setaDosAplicativos.nome
                                                                                      : qsTr("Notificações não lidas")

            HoverHandler {
                onHoveredChanged: {
                    if (!pilula.notificacoes)
                        return
                    pilula.notificacoes.pointerOnApps = hovered
                    if (hovered)
                        pilula.notificacoes.openApps()
                }
            }

            Item {
                rotation: pilula.giro
                id: setaDosAplicativos
                objectName: "setaDosAplicativos"
                visible: aplicativos.recolhidos
                width: pilula.vagaDeIcone
                height: parent.height
                readonly property string nome: qsTr("Apps com notificações")
                Accessible.role: Accessible.Button
                Accessible.name: nome
                Accessible.onPressAction: pilula.notificacoes.openApps()
                Icone {
                    anchors.centerIn: parent
                    tamanho: pilula.tamanhoDoIcone
                    cor: pilula.aparencia.icon
                    nome: pilula.notificacoes && pilula.notificacoes.appsOpen ? "chevron-left" : "chevron-right"
                }
                TapHandler {
                    onTapped: pilula.notificacoes.openApps()
                }
            }

            // Para fora da seta até `dobra` (mod: m_appsAmount, 112185).
            Mola {
                id: dobra
                target: !aplicativos.recolhidos || pilula.notificacoes.appsOpen ? 1 : 0
                seconds: target > 0 ? panelWidthSeconds * 0.8 : panelCloseSeconds
                level: pilula.nivel
                Component.onCompleted: value = target
            }

            Row {
                id: osAplicativos
                objectName: "osAplicativos"
                visible: dobra.value > 0.001
                height: parent.height
                width: Math.round(implicitWidth * Math.min(dobra.value, 1))
                clip: aplicativos.recolhidos
                spacing: aplicativos.spacing

                Repeater {
                    model: aplicativos.visible ? pilula.notificacoes.apps : []
                    Item {
                        rotation: pilula.giro
                        id: app
                        required property var modelData
                        required property int index
                        objectName: "aplicativo-" + modelData.key
                        width: pilula.vagaDeIcone
                        height: parent.height
                        readonly property string nome: modelData.name
                        Accessible.role: Accessible.Button
                        Accessible.name: qsTr("%1: %n não lida(s)", "", modelData.count).arg(modelData.name)
                        Accessible.onPressAction: pilula.notificacoes.clickApp(modelData.key)

                        // O ícone do aplicativo no tamanho do ícone da pílula (mod: 109751-109770,
                        // DrawAppIcon 112003); sem ícone, a inicial.
                        IconeDoApp {
                            objectName: "iconeDoAppComAviso"
                            width: Math.round(pilula.tamanhoDoIcone)
                            height: width
                            anchors.centerIn: parent
                            fonte: app.modelData.icon
                            nome: app.modelData.name
                            tinta: pilula.aparencia.glassText
                            fundo: Qt.alpha(pilula.aparencia.icon, 0.25)
                            luz: false
                            familia: pilula.aparencia.textFont
                        }
                        // A contagem, num círculo vermelho no canto (o ponto vermelho do mod).
                        Rectangle {
                            objectName: "contagem"
                            readonly property real lado: Math.round(12 * pilula.aparencia.scale)
                            x: parent.width - width
                            y: Math.round(parent.height / 2 - 9 * pilula.aparencia.scale - 2)
                            width: Math.max(lado, numero.implicitWidth + 4)
                            height: lado
                            radius: lado / 2
                            color: "#ff3b30"
                            Text {
                                id: numero
                                anchors.centerIn: parent
                                text: app.modelData.count > 99 ? "99+" : app.modelData.count
                                color: "white"
                                font.family: inter.font.family
                                font.pixelSize: Math.round(parent.height * 0.75)
                                font.weight: Font.Bold
                            }
                        }
                        TapHandler {
                            onTapped: pilula.notificacoes.clickApp(app.modelData.key)
                        }
                    }
                }
            }
        }

        // A bateria (mod: PillGroup::Battery): o nível em dez degraus, a porcentagem com a
        // opção; o clique abre só a bateria e a energia.
        Item {
            id: bateria
            objectName: "bateria"
            readonly property string grupo: "battery"
            x: pilula.disposicao.x.battery || 0
            visible: pilula.comSistema && pilula.central !== null && pilula.itens.indexOf("battery") >= 0
            width: pilula.vagaDeIcone + (porcentagemDaBateria.visible ? porcentagemDaBateria.width + 4 : 0)
            height: parent.height

            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: visible ? qsTr("Bateria: %1%").arg(pilula.central.batteryPercent) : qsTr("Bateria")
            Accessible.onPressAction: pilula.itemClicado("battery", meio)

            Icone {
                rotation: pilula.giro
                x: Math.round((pilula.vagaDeIcone - width) / 2)
                anchors.verticalCenter: parent.verticalCenter
                nome: bateria.visible ? pilula.central.batteryIcon : "battery"
                cor: pilula.aparencia.icon
                tamanho: pilula.tamanhoDoIcone
            }
            Text {
                rotation: pilula.giro
                id: porcentagemDaBateria
                visible: bateria.visible && pilula.central.batteryPercentShown
                x: pilula.vagaDeIcone + 4
                width: Math.round(implicitWidth)
                anchors.verticalCenter: parent.verticalCenter
                text: visible ? pilula.central.batteryPercent + "%" : ""
                color: pilula.aparencia.glassText
                font.family: pilula.aparencia.textFont || inter.font.family
                font.pixelSize: Math.round(pilula.aparencia.textSize)
                font.weight: Font.DemiBold
            }
            TapHandler {
                onTapped: pilula.itemClicado("battery", bateria.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "battery" : "", bateria.meio)
            }
        }

        // O brilho (mod: PillGroup::Brightness): o clique abre só o brilho; a roda o muda,
        // 5% a cada dente.
        Item {
            rotation: pilula.giro
            id: brilho
            objectName: "brilho"
            readonly property string grupo: "brightness"
            x: pilula.disposicao.x.brightness || 0
            visible: pilula.comSistema && pilula.central !== null && pilula.itens.indexOf("brightness") >= 0
            width: pilula.vagaDeIcone
            height: parent.height

            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: visible ? qsTr("Brilho da tela: %1%").arg(pilula.central.brightnessPercent) : qsTr("Brilho da tela")
            Accessible.onPressAction: pilula.itemClicado("brightness", meio)

            Icone {
                anchors.centerIn: parent
                nome: "brightness"
                cor: pilula.aparencia.icon
                tamanho: pilula.tamanhoDoIcone
            }
            TapHandler {
                onTapped: pilula.itemClicado("brightness", brilho.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "brightness" : "", brilho.meio)
            }
            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.NoButton
                onWheel: (roda) => {
                    if (!pilula.rolaComRoda(roda, true))
                        pilula.central.wheelBrightness(roda.angleDelta.y !== 0 ? roda.angleDelta.y : roda.angleDelta.x)
                }
            }
        }

        // O sino: abre a lista; o ponto vermelho fica até ela abrir (mod: PillGroup::Bell).
        Item {
            rotation: pilula.giro
            id: sino
            objectName: "sino"
            readonly property string grupo: "bell"
            x: pilula.disposicao.x.bell || 0
            visible: pilula.comNotificacoes && pilula.notificacoes !== null && pilula.itens.indexOf("bell") >= 0
            width: pilula.vagaDeIcone
            height: parent.height

            readonly property string nome: qsTr("Notificações")
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: sino.visible && pilula.notificacoes.unseen ? qsTr("Notificações: há novas") : nome
            Accessible.onPressAction: pilula.itemClicado("bell", meio)

            // Com "Não incomodar", uma lua (mod: kGlyphMoon, 104902).
            Icone {
                id: iconeDoSino
                objectName: "iconeDoSino"
                anchors.centerIn: parent
                nome: sino.visible && pilula.notificacoes.doNotDisturb ? "moon" : "bell"
                cor: pilula.aparencia.icon
                tamanho: pilula.tamanhoDoIcone
            }
            Rectangle {
                objectName: "pontoVermelho"
                visible: sino.visible && pilula.notificacoes.unseen
                readonly property real lado: Math.max(4, Math.round(6 * pilula.aparencia.scale))
                width: lado
                height: lado
                radius: lado / 2
                x: iconeDoSino.x + iconeDoSino.width - lado + 1
                y: iconeDoSino.y - 1
                color: "#ff3b30"
            }
            TapHandler {
                onTapped: pilula.itemClicado("bell", sino.meio)
            }
            // O botão do meio liga e desliga "Não incomodar" (mod: WM_MBUTTONUP, 117686).
            TapHandler {
                acceptedButtons: Qt.MiddleButton
                onTapped: pilula.notificacoes.toggleDoNotDisturb()
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "bell" : "", sino.meio)
            }
        }

        // A Central de controle (mod: PillGroup::Network, antes do volume): o clique a abre.
        Item {
            rotation: pilula.giro
            id: iconeDaCentral
            objectName: "centralDeControle"
            readonly property string grupo: "controlCenter"
            x: pilula.disposicao.x.controlCenter || 0
            visible: pilula.comCentral && pilula.central !== null && pilula.central.itemShown
            width: pilula.vagaDeIcone
            height: parent.height

            readonly property string nome: qsTr("Central de controle")
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: nome
            Accessible.onPressAction: pilula.itemClicado("controlCenter", meio)

            Icone {
                anchors.centerIn: parent
                nome: "control-center"
                cor: pilula.aparencia.icon
                tamanho: pilula.tamanhoDoIcone
            }
            TapHandler {
                onTapped: pilula.itemClicado("controlCenter", iconeDaCentral.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "controlCenter" : "", iconeDaCentral.meio)
            }
        }

        // Os botões da Central na pílula (pillNetwork, pillLock...), cada um no seu lugar da
        // ordem; aceso enquanto ligado (mod: PillGroup::Action*, 106146, e RunPillAction).
        Repeater {
            model: pilula.comSistema && pilula.central !== null ? pilula.itens.filter(n => n.startsWith("action:")) : []
            Item {
                rotation: pilula.giro
                id: acao
                required property string modelData
                readonly property string grupo: modelData
                readonly property string chave: modelData.slice(7)
                objectName: "acao:" + chave
                x: pilula.disposicao.x[modelData] || 0
                width: pilula.vagaDeIcone
                height: parent.height

                readonly property string nome: Controles.nome(chave)
                readonly property real meio: pilula.inicioDoConteudo + x + width / 2
                readonly property QtObject c: pilula.central
                readonly property bool ligado: chave === "network" ? c.wifiEnabled : chave === "bluetooth" ? c.bluetoothPowered
                    : chave === "nightLight" ? c.nightLightOn : chave === "airplane" ? c.airplaneOn : false
                Accessible.role: Accessible.Button
                Accessible.name: nome
                Accessible.onPressAction: pilula.itemClicado(modelData, meio)

                Rectangle {
                    objectName: "aceso"
                    visible: acao.ligado
                    anchors.centerIn: parent
                    width: Math.min(acao.width, acao.height)
                    height: width
                    radius: width / 2
                    color: Qt.alpha(pilula.aparencia.icon, 0.22)
                }
                Icone {
                    anchors.centerIn: parent
                    nome: acao.chave === "network" && !acao.c.wifiAvailable && acao.c.wiredConnected ? "ethernet"
                        : Controles.icone(acao.chave)
                    cor: pilula.aparencia.icon
                    tamanho: pilula.tamanhoDoIcone
                }
                TapHandler {
                    onTapped: pilula.itemClicado(acao.modelData, acao.meio)
                }
                HoverHandler {
                    onHoveredChanged: pilula.mouseNoItem(hovered ? acao.modelData : "", acao.meio)
                }
            }
        }

        // O botão de perfis (mod: PillGroup::Profiles): o clique abre o painel dos perfis;
        // Shift e a roda passam por eles, com o nome ao lado, e o escolhido vale numa pausa.
        Item {
            id: botaoDePerfis
            objectName: "perfis"
            readonly property string grupo: "profiles"
            x: pilula.disposicao.x.profiles || 0
            visible: pilula.comPerfis && pilula.perfis !== null && pilula.itens.indexOf("profiles") >= 0
            width: pilula.vagaDeIcone
            height: parent.height

            readonly property string nome: qsTr("Perfis")
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: nome
            Accessible.onPressAction: pilula.itemClicado("profiles", meio)

            Icone {
                rotation: pilula.giro
                x: Math.round((pilula.vagaDeIcone - width) / 2)
                anchors.verticalCenter: parent.verticalCenter
                nome: "profiles"
                cor: pilula.aparencia.icon
                tamanho: pilula.tamanhoDoIcone
            }
            TapHandler {
                onTapped: pilula.itemClicado("profiles", botaoDePerfis.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "profiles" : "", botaoDePerfis.meio)
            }
            // Com Shift, alguns compositores entregam a roda como horizontal.
            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.NoButton
                onWheel: (roda) => {
                    const delta = roda.angleDelta.y !== 0 ? roda.angleDelta.y : roda.angleDelta.x
                    if (pilula.comShift(roda) && delta !== 0)
                        pilula.perfis.stepProfile(delta < 0 ? 1 : -1)
                    else
                        roda.accepted = false  // cai na roda da pílula, que rola a que não cabe
                }
            }
        }

        // O app em foco neste monitor (mod: PillGroup::FocusedApp, 105987): o ícone dele (a da área
        // de trabalho, o símbolo dela) e o nome, com o título da janela se escolhido, até 140 de
        // largura (280 com o título); o nome inteiro na dica (kItemNameMaxWidth e o desenho em
        // 109467). Como o do mosaico (ItemWidth, 65519; 106040-106064): ao mudar o nome ou o ícone, o
        // de antes sobe e sai enquanto o novo sobe de baixo (0,5 s, uma decoração) e a largura segue o
        // novo com uma mola de 0,45 s (m_focusWidth, 112391-112400); a troca não vale em pé nem na
        // primeira vez.
        Item {
            rotation: pilula.giro
            id: appEmFoco
            objectName: "appEmFoco"
            readonly property string grupo: "focusedApp"
            x: pilula.disposicao.x.focusedApp || 0
            visible: pilula.comSistema && pilula.ilha !== null && pilula.itens.indexOf("focusedApp") >= 0
            readonly property real escala: pilula.aparencia.scale
            readonly property real vaga: Math.round(22 * escala)
            readonly property real limite: Math.round((visible && pilula.ilha.focusedTitled ? 280 : 140) * escala)
            // Em pé, só o ícone, numa vaga de ícone (mod: 106058); senão, o que o nome pede, até o limite.
            readonly property real alvo: pilula.emPe ? pilula.vagaDeIcone
                : vaga + Math.min(Math.ceil(medidaDoNomeEmFoco.advanceWidth), limite) + Math.round(6 * escala)
            width: larguraDoFoco.value
            height: parent.height

            readonly property string icone: visible ? pilula.ilha.focusedIcon : ""
            readonly property string nome: visible ? pilula.ilha.focusedText : ""
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: nome
            Accessible.onPressAction: pilula.itemClicado("focusedApp", meio)

            // O que mostra agora e o de antes, que sai enquanto o novo entra.
            property string nomeMostrado: ""
            property string iconeMostrado: ""
            property string nomeAntes: ""
            property string iconeAntes: ""
            property bool mostrou: false
            // (Lê do modelo e não de `nome` e `icone`, que se atualizam um depois do outro: a troca vê os dois juntos.)
            function conferir() {
                const nomeAgora = visible ? pilula.ilha.focusedText : ""
                const iconeAgora = visible ? pilula.ilha.focusedIcon : ""
                if (!visible || (nomeAgora === nomeMostrado && iconeAgora === iconeMostrado))
                    return
                if (nomeMostrado !== "" && mostrou && !pilula.emPe && pilula.nivel === 0) {
                    nomeAntes = nomeMostrado
                    iconeAntes = iconeMostrado
                    trocaDoFoco.value = 1
                }
                nomeMostrado = nomeAgora
                iconeMostrado = iconeAgora
            }
            onNomeChanged: conferir()
            onIconeChanged: conferir()
            // Voltando depois de sumir: na largura dele de uma vez, sem trocar nada (106005).
            onAlvoChanged: if (!mostrou || pilula.emPe) larguraDoFoco.value = alvo
            Component.onCompleted: {
                larguraDoFoco.value = alvo
                conferir()
                mostrou = visible
            }
            onVisibleChanged: {
                if (visible) {
                    larguraDoFoco.value = alvo
                    mostrou = true
                    conferir()
                } else {
                    mostrou = false
                    nomeMostrado = ""
                    iconeMostrado = ""
                }
            }
            TextMetrics {
                id: medidaDoNomeEmFoco
                font.family: pilula.aparencia.textFont || inter.font.family
                font.pixelSize: Math.round(pilula.aparencia.textSize)
                font.weight: Font.DemiBold
                text: appEmFoco.nome
            }
            Mola {
                id: larguraDoFoco
                seconds: 0.45
                level: pilula.nivel
                target: appEmFoco.alvo
            }
            Mola {
                id: trocaDoFoco
                target: 0
                seconds: 0.5
                level: pilula.nivel
            }

            // Um ícone e um nome, deslocados `desloca` e com a opacidade `luz` (109481-109522).
            component NomeadoEmFoco: Item {
                id: nomeado
                property string texto
                property string icone
                property real desloca: 0
                property real luz: 1
                property string nomeDoIcone: ""
                property string nomeDoTexto: ""
                visible: luz > 0.004 && (texto !== "" || icone !== "")
                opacity: luz
                y: desloca
                width: parent.width
                height: parent.height
                Image {
                    objectName: nomeado.nomeDoIcone
                    visible: nomeado.icone !== ""
                    x: Math.round(((pilula.emPe ? nomeado.width : appEmFoco.vaga) - width) / 2)
                    anchors.verticalCenter: parent.verticalCenter
                    width: Math.round(pilula.tamanhoDoIcone)
                    height: width
                    sourceSize: Qt.size(width, height)
                    fillMode: Image.PreserveAspectFit
                    source: visible ? "image://app/" + encodeURIComponent(nomeado.icone) : ""
                }
                Icone {
                    visible: nomeado.icone === "" && appEmFoco.visible
                    x: Math.round(((pilula.emPe ? nomeado.width : appEmFoco.vaga) - width) / 2)
                    anchors.verticalCenter: parent.verticalCenter
                    nome: "desktop"
                    cor: pilula.aparencia.icon
                    tamanho: pilula.tamanhoDoIcone
                }
                Text {
                    objectName: nomeado.nomeDoTexto
                    visible: !pilula.emPe
                    x: appEmFoco.vaga
                    width: nomeado.width - appEmFoco.vaga - Math.round(4 * appEmFoco.escala)
                    anchors.verticalCenter: parent.verticalCenter
                    elide: Text.ElideRight
                    text: nomeado.texto
                    color: pilula.aparencia.glassText
                    font.family: pilula.aparencia.textFont || inter.font.family
                    font.pixelSize: Math.round(pilula.aparencia.textSize)
                    font.weight: Font.DemiBold
                }
            }
            NomeadoEmFoco {
                objectName: "appEmFocoAntes"
                nomeDoIcone: "iconeAntesDoAppEmFoco"
                nomeDoTexto: "nomeAntesDoAppEmFoco"
                texto: appEmFoco.nomeAntes
                icone: appEmFoco.iconeAntes
                luz: trocaDoFoco.value * trocaDoFoco.value
                desloca: -(1 - trocaDoFoco.value) * 8 * appEmFoco.escala
            }
            NomeadoEmFoco {
                objectName: "appEmFocoAgora"
                nomeDoIcone: "iconeDoAppEmFoco"
                nomeDoTexto: "nomeDoAppEmFoco"
                texto: appEmFoco.nomeMostrado
                icone: appEmFoco.iconeMostrado
                luz: 1 - trocaDoFoco.value * trocaDoFoco.value
                desloca: trocaDoFoco.value * 8 * appEmFoco.escala
            }
            TapHandler {
                onTapped: pilula.itemClicado("focusedApp", appEmFoco.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "focusedApp" : "", appEmFoco.meio)
            }
        }

        // O mosaico do KWin neste monitor (mod: PillGroup::KomorebiLayout, 105986-106078; o desenho, 109468-109558):
        // as áreas de trabalho primeiro, uma bolinha cada (com mais de uma; a mostrada acesa, as com janelas
        // fracas, as vazias um anel; as vazias de fora com a opção), e depois um ícone do layout e o nome dele,
        // até 140 de largura (o nome inteiro na dica). O nome novo sobe de baixo enquanto o de antes sobe e sai,
        // e a largura segue o nome com uma mola de 0,45 s (112391-112400). Em pé, só o ícone. O clique abre o
        // menu (118609), o mouse parado também (118078); o da bolinha leva à área de trabalho (118613).
        // Este item só guarda o lugar do grupo; as bolinhas e o layout são irmãos dele, para cada um ter a sua
        // dica (110710 e 110825).
        Item {
            id: mosaico
            objectName: "mosaicoDoKWin"
            readonly property string grupo: "tiling"
            readonly property QtObject dados: pilula.ilha !== null ? pilula.ilha.tiling : null
            readonly property real escala: pilula.aparencia.scale
            x: pilula.disposicao.x.tiling || 0
            visible: pilula.comSistema && dados !== null && dados.shown && pilula.itens.indexOf("tiling") >= 0
            height: parent.height
            // A bolinha mede 70% do espaço de um ícone (106008), e há um espaço entre cada item.
            readonly property real vagaDoPonto: Math.round(pilula.vagaDeIcone * 0.7)
            readonly property var pontos: visible && !pilula.emPe ? dados.dots : []
            readonly property real larguraDosPontos: pontos.length * (vagaDoPonto + pilula.espacoEntreItens)
            // O nome e o ícone que o layout mostra, e os de antes (que saem enquanto o novo entra).
            // (Os dois de uma vez: o nome e o ícone mudam juntos, e a troca vê os dois.)
            readonly property var olhar: visible ? dados.look : null
            readonly property string nome: olhar !== null ? olhar.name : ""
            readonly property int icone: olhar !== null ? olhar.icon : -1
            property string nomeMostrado: ""
            property int iconeMostrado: -1
            property string nomeAntes: ""
            property int iconeAntes: -1
            property bool mostrou: false
            function conferir() {
                if (olhar === null || (olhar.name === nomeMostrado && olhar.icon === iconeMostrado))
                    return
                if (nomeMostrado !== "" && mostrou && !pilula.emPe && pilula.nivel === 0) {
                    nomeAntes = nomeMostrado
                    iconeAntes = iconeMostrado
                    trocaDoMosaico.value = 1
                }
                nomeMostrado = olhar.name
                iconeMostrado = olhar.icon
            }
            onOlharChanged: conferir()
            // Voltando depois de sumir: na largura dele de uma vez, sem trocar nada (106005).
            // A largura que o nome quer, até o limite (106057); em pé, um espaço de ícone.
            readonly property real alvo: pilula.emPe ? pilula.vagaDeIcone
                : Math.round(22 * escala) + Math.min(Math.ceil(medidaDoNome.advanceWidth), Math.round(140 * escala)) + Math.round(6 * escala)
            onAlvoChanged: if (!mostrou || pilula.emPe) larguraDoMosaico.value = alvo
            Component.onCompleted: larguraDoMosaico.value = alvo
            width: larguraDosPontos + (visible ? larguraDoMosaico.value : 0)
            TextMetrics {
                id: medidaDoNome
                font.family: pilula.aparencia.textFont || inter.font.family
                font.pixelSize: Math.round(pilula.aparencia.textSize)
                font.weight: Font.DemiBold
                text: mosaico.nome
            }
            Mola {
                id: larguraDoMosaico
                seconds: 0.45
                level: pilula.nivel
                target: mosaico.alvo
            }
            Mola {
                id: trocaDoMosaico
                target: 0
                seconds: 0.5
                level: pilula.nivel
            }
            // Sumindo, esquece o que mostrou; voltando, entra na largura dele de uma vez, sem trocar nada.
            onVisibleChanged: {
                if (visible) {
                    larguraDoMosaico.value = alvo
                    mostrou = true
                    conferir()
                } else {
                    mostrou = false
                    nomeMostrado = ""
                    iconeMostrado = -1
                }
            }
        }

        Repeater {
            model: mosaico.pontos
            delegate: Item {
                id: ponto
                required property int index
                required property var modelData
                objectName: "pontoDoMosaico:" + modelData.index
                readonly property string grupo: "tiling"
                readonly property string nome: modelData.text
                readonly property bool acesa: modelData.here
                readonly property bool comJanelas: modelData.windows
                readonly property real e: mosaico.escala
                x: mosaico.x + index * (mosaico.vagaDoPonto + pilula.espacoEntreItens)
                width: mosaico.vagaDoPonto
                height: parent.height
                visible: mosaico.visible
                readonly property real meio: pilula.inicioDoConteudo + x + width / 2
                Accessible.role: Accessible.Button
                Accessible.name: nome
                Accessible.onPressAction: pilula.itemClicado("tilingDot:" + modelData.index, meio)
                // A acesa, as com janelas e as vazias (109533-109558); mais claras sob o mouse.
                Rectangle {
                    anchors.centerIn: parent
                    width: 7 * ponto.e
                    height: width
                    radius: width / 2
                    color: ponto.acesa || ponto.comJanelas
                        ? Qt.alpha(pilula.aparencia.glassText, ponto.acesa ? 0.95 : sobOMouse.hovered ? 0.65 : 0.45) : "transparent"
                    border.width: ponto.acesa || ponto.comJanelas ? 0 : 1.2 * ponto.e
                    border.color: Qt.alpha(pilula.aparencia.glassText, sobOMouse.hovered ? 0.65 : 0.4)
                }
                TapHandler {
                    onTapped: pilula.itemClicado("tilingDot:" + ponto.modelData.index, ponto.meio)
                }
                HoverHandler {
                    id: sobOMouse
                }
            }
        }

        Item {
            id: layoutDoMosaico
            rotation: pilula.giro
            objectName: "layoutDoMosaico"
            readonly property string grupo: "tiling"
            readonly property real escala: mosaico.escala
            x: mosaico.x + mosaico.larguraDosPontos
            visible: mosaico.visible
            width: mosaico.visible ? larguraDoMosaico.value : 0
            height: parent.height
            readonly property string nome: mosaico.visible ? mosaico.dados.tip : ""
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: nome
            Accessible.onPressAction: pilula.itemClicado("tiling", meio)

            // Um nome com o ícone dele, no lugar do mostrado, deslocado `desloca` e com a opacidade dada
            // (109481-109522); o ícone do layout é o do mosaico, ou o símbolo dele (um layout personalizado).
            component Nomeado: Item {
                id: nomeado
                property string texto
                property int qual: -1
                property real desloca: 0
                property real luz: 1
                property real e: 1
                property string familia
                visible: luz > 0.004 && texto !== ""
                opacity: luz
                y: desloca
                width: parent.width
                height: parent.height
                IconeDoMosaico {
                    visible: nomeado.qual >= 0
                    x: Math.round((pilula.emPe ? nomeado.width : Math.round(22 * nomeado.e)) / 2 - width / 2)
                    anchors.verticalCenter: parent.verticalCenter
                    qual: nomeado.qual
                    cor: Qt.alpha(pilula.aparencia.icon, 0.95)
                    escala: pilula.tamanhoDoIcone / 15
                }
                Icone {
                    visible: nomeado.qual < 0
                    x: Math.round(((pilula.emPe ? nomeado.width : Math.round(22 * nomeado.e)) - width) / 2)
                    anchors.verticalCenter: parent.verticalCenter
                    nome: "komorebi-layout"
                    cor: pilula.aparencia.icon
                    tamanho: pilula.tamanhoDoIcone
                }
                Text {
                    visible: !pilula.emPe
                    x: Math.round(22 * nomeado.e)
                    width: nomeado.width - x - Math.round(4 * nomeado.e)
                    anchors.verticalCenter: parent.verticalCenter
                    elide: Text.ElideRight
                    text: nomeado.texto
                    color: pilula.aparencia.glassText
                    font.family: nomeado.familia
                    font.pixelSize: Math.round(pilula.aparencia.textSize)
                    font.weight: Font.DemiBold
                }
            }
            Nomeado {
                objectName: "nomeAntesDoLayout"
                texto: mosaico.nomeAntes
                qual: mosaico.iconeAntes
                e: layoutDoMosaico.escala
                familia: pilula.aparencia.textFont || inter.font.family
                luz: trocaDoMosaico.value * trocaDoMosaico.value
                desloca: -(1 - trocaDoMosaico.value) * 8 * layoutDoMosaico.escala
            }
            Nomeado {
                objectName: "nomeDoLayout"
                texto: mosaico.nomeMostrado
                qual: mosaico.iconeMostrado
                e: layoutDoMosaico.escala
                familia: pilula.aparencia.textFont || inter.font.family
                luz: 1 - trocaDoMosaico.value * trocaDoMosaico.value
                desloca: trocaDoMosaico.value * 8 * layoutDoMosaico.escala
            }
            TapHandler {
                onTapped: pilula.itemClicado("tiling", layoutDoMosaico.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "tiling" : "", layoutDoMosaico.meio)
            }
        }

        // O tempo até o próximo (mod: PillGroup::Countdown, 105830): duas linhas curtas, o nome
        // pequeno e esmaecido sobre quanto falta, da largura da mais larga até 140 (StackedWidth,
        // 102208, e o desenho em 109361); o clique abre o calendário no dia do evento (118560).
        Item {
            id: contagem
            objectName: "tempoAteOProximo"
            readonly property string grupo: "countdown"
            x: pilula.disposicao.x.countdown || 0
            visible: pilula.comSistema && pilula.ilha !== null && pilula.itens.indexOf("countdown") >= 0
            readonly property real escala: pilula.aparencia.scale
            width: Math.min(Math.max(Math.round(30 * escala), Math.ceil(Math.max(rotulo.implicitWidth, valor.implicitWidth) + 8 * escala)),
                            Math.round(140 * escala))
            height: parent.height

            readonly property string nome: visible ? pilula.ilha.countdownTitle + "\n" + pilula.ilha.countdownText : ""
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: visible ? pilula.ilha.countdownTitle + ", " + pilula.ilha.countdownText : ""
            Accessible.onPressAction: pilula.itemClicado("countdown", meio)

            Column {
                rotation: pilula.giro
                anchors.centerIn: parent
                width: parent.width
                Text {
                    id: rotulo
                    objectName: "nomeDaContagem"
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
                    height: Math.round(9 * contagem.escala)
                    verticalAlignment: Text.AlignVCenter
                    text: contagem.visible ? pilula.ilha.countdownTitle : ""
                    color: Qt.alpha(pilula.aparencia.glassText, 0.75)
                    font.family: pilula.aparencia.textFont || inter.font.family
                    font.pixelSize: Math.max(1, Math.round(7.5 * contagem.escala))
                    font.weight: Font.DemiBold
                }
                Text {
                    id: valor
                    objectName: "tempoDaContagem"
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
                    height: Math.round(13 * contagem.escala)
                    verticalAlignment: Text.AlignVCenter
                    text: contagem.visible ? pilula.ilha.countdownText : ""
                    color: Qt.alpha(pilula.aparencia.glassText, 0.95)
                    font.family: pilula.aparencia.textFont || inter.font.family
                    font.pixelSize: Math.round(11 * contagem.escala)
                    font.weight: Font.DemiBold
                }
            }
            TapHandler {
                onTapped: pilula.itemClicado("countdown", contagem.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "countdown" : "", contagem.meio)
            }
        }

        // As letras (mod: PillGroup::Lyrics, 106079, e o desenho em 109312): a linha cantada agora,
        // do tamanho e da cor escolhidos, até a largura escolhida (mais longa, termina em "…"); a
        // nova sobe de baixo enquanto a de antes sobe e sai. Fora de "Segue a linha", a largura
        // fica a da linha mais larga até uma pausa. Como ícone, só o ícone. O clique abre o painel.
        Item {
            id: letraNaPilula
            objectName: "letraNaPilula"
            readonly property string grupo: "lyrics"
            readonly property QtObject letras: pilula.ilha !== null ? pilula.ilha.lyrics : null
            readonly property bool comoIcone: letras !== null && letras.iconShown
            // Em pé, só o ícone: uma linha não cabe de través (mod: 101442).
            x: pilula.disposicao.x.lyrics || 0
            visible: pilula.comSistema && letras !== null && letras.itemShown && (comoIcone || !pilula.emPe)
                     && pilula.itens.indexOf("lyrics") >= 0
            readonly property real escala: pilula.aparencia.scale
            readonly property string linha: letras !== null ? letras.line : ""
            // A de antes, enquanto sai.
            property string linhaAntes: ""
            onLinhaChanged: {
                linhaAntes = linhaMostrada
                linhaMostrada = linha
                if (linha === "")
                    larguraMantida = 0
                // A primeira depois de uma pausa (ou a última antes dela) vem e vai com o espaço,
                // sem subir (109317).
                trocaDaLetra.value = linhaAntes !== "" && linha !== "" && pilula.nivel === 0 ? 1 : 0
            }
            property string linhaMostrada: ""
            readonly property string texto: linha !== "" ? linha : linhaAntes
            TextMetrics {
                id: medidaDaLetra
                font: letraAgora.font
                text: letraNaPilula.texto
            }
            property real larguraMantida: 0
            readonly property real larguraDaLinha: texto === "" ? 0
                : Math.min(Math.ceil(medidaDaLetra.advanceWidth) + Math.round(8 * escala),
                           Math.round((letras !== null ? letras.maxWidth : 360) * escala))
            onLarguraDaLinhaChanged: {
                if (letras !== null && !letras.widthFollows && linha !== "")
                    larguraMantida = Math.max(larguraMantida, larguraDaLinha)
            }
            width: comoIcone ? pilula.vagaDeIcone : Math.max(larguraDaLinha, larguraMantida)
            height: parent.height
            // islandLyricsColor: a do texto, o destaque do sistema, ou a própria (mod: LyricsColor, 56558).
            readonly property color cor: letras === null || letras.colorChoice === 0 ? pilula.aparencia.glassText
                : letras.colorChoice === 1 ? pilula.aparencia.accentColor : letras.ownColor

            readonly property string nome: qsTr("Letra da música")
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: linha !== "" ? nome + ": " + linha : nome
            Accessible.onPressAction: pilula.itemClicado("lyrics", meio)

            Mola {
                id: trocaDaLetra
                target: 0
                seconds: 0.3
                level: pilula.nivel
            }
            Icone {
                rotation: pilula.giro
                anchors.centerIn: parent
                visible: letraNaPilula.comoIcone
                nome: "lyrics"
                cor: pilula.aparencia.icon
                tamanho: pilula.tamanhoDoIcone
            }
            Item {
                visible: !letraNaPilula.comoIcone
                anchors.fill: parent
                clip: true
                Text {
                    objectName: "letraAntes"
                    visible: trocaDaLetra.value > 0.01
                    width: parent.width
                    height: parent.height
                    y: -Math.round(10 * letraNaPilula.escala) * (1 - trocaDaLetra.value)
                    opacity: 0.95 * trocaDaLetra.value
                    text: letraNaPilula.linhaAntes
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                    color: letraNaPilula.cor
                    font: letraAgora.font
                }
                Text {
                    id: letraAgora
                    objectName: "letraNaPilulaTexto"
                    width: parent.width
                    height: parent.height
                    y: Math.round(10 * letraNaPilula.escala) * trocaDaLetra.value
                    opacity: 0.95 * (1 - trocaDaLetra.value)
                    text: letraNaPilula.linha
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                    color: letraNaPilula.cor
                    font.family: pilula.aparencia.textFont || inter.font.family
                    font.pixelSize: Math.round((letraNaPilula.letras !== null ? letraNaPilula.letras.textSize : 13)
                                               * letraNaPilula.escala)
                    font.weight: Font.DemiBold
                }
            }
            TapHandler {
                onTapped: pilula.itemClicado("lyrics", letraNaPilula.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "lyrics" : "", letraNaPilula.meio)
            }
        }

        // O clima (mod: PillGroup::Weather, 105936, e o desenho em 109583): o céu e a temperatura;
        // a nuvem (E753) até o clima vir. O clique abre o painel do clima. Ao mudar o céu ou a
        // temperatura, o de antes sobe e sai enquanto o novo sobe de baixo (m_weatherSwap, 102361 e
        // 109584: 0,5 s, uma decoração), e a largura segue o que ele mostra com uma mola de 0,45 s
        // (m_weatherWidth, 112386).
        Item {
            id: climaNaPilula
            objectName: "climaNaPilula"
            readonly property string grupo: "weather"
            readonly property QtObject clima: pilula.ilha !== null ? pilula.ilha.weather : null
            x: pilula.disposicao.x.weather || 0
            visible: pilula.comSistema && clima !== null && pilula.itens.indexOf("weather") >= 0
            readonly property real escala: pilula.aparencia.scale
            readonly property bool comClima: visible && clima.temperatureText.length > 0
            // O que ele mostra agora (m_weatherShown: o céu e os graus), e o de antes, que sai.
            readonly property string ceu: comClima ? clima.skyIcon : ""
            readonly property string ceuEmoji: comClima ? clima.skyEmoji : ""
            readonly property string graus: comClima ? clima.temperatureText : ""
            property string ceuAntes: ""
            property string ceuEmojiAntes: ""
            property string grausAntes: ""
            property bool mostrou: false
            // (Lê do modelo e não de `ceu`, `ceuEmoji` e `graus`, que se atualizam um depois do outro.)
            function conferir() {
                const tem = visible && clima !== null && clima.temperatureText.length > 0
                const ceuAgora = tem ? clima.skyIcon : ""
                const emojiAgora = tem ? clima.skyEmoji : ""
                const grausAgora = tem ? clima.temperatureText : ""
                if (ceuAgora === ceuMostrado && emojiAgora === ceuEmojiMostrado && grausAgora === grausMostrados)
                    return
                if (mostrou && pilula.nivel === 0) {
                    ceuAntes = ceuMostrado
                    ceuEmojiAntes = ceuEmojiMostrado
                    grausAntes = grausMostrados
                    trocaDoClima.value = 1
                }
                ceuMostrado = ceuAgora
                ceuEmojiMostrado = emojiAgora
                grausMostrados = grausAgora
            }
            property string ceuMostrado: ""
            property string ceuEmojiMostrado: ""
            property string grausMostrados: ""
            onCeuChanged: conferir()
            onCeuEmojiChanged: conferir()
            onGrausChanged: conferir()
            Component.onCompleted: {
                larguraDoClima.value = alvo
                ceuMostrado = ceu
                ceuEmojiMostrado = ceuEmoji
                grausMostrados = graus
                mostrou = true
            }
            readonly property real alvo: comClima ? Math.round(20 * escala) + Math.ceil(temperatura.implicitWidth) + Math.round(4 * escala)
                                                  : pilula.vagaDeIcone
            width: larguraDoClima.value
            height: parent.height
            Mola {
                id: larguraDoClima
                seconds: 0.45
                level: pilula.nivel
                target: climaNaPilula.alvo
            }
            Mola {
                id: trocaDoClima
                target: 0
                seconds: 0.5
                level: pilula.nivel
            }

            readonly property string nome: comClima ? clima.temperatureText : qsTr("Clima")
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: comClima ? qsTr("Clima: %1").arg(clima.temperatureText) : nome

            Accessible.onPressAction: pilula.itemClicado("weather", meio)

            Icone {
                rotation: pilula.giro
                anchors.centerIn: parent
                visible: !climaNaPilula.comClima
                nome: "weather"
                cor: pilula.aparencia.icon
                tamanho: pilula.tamanhoDoIcone
            }
            // O céu e a temperatura, deslocados `desloca` e com a opacidade `luz` (109586-109626).
            component Tempo: Item {
                id: tempo
                property string ceu
                property string ceuEmoji
                property string graus
                property real desloca: 0
                property real luz: 1
                property string nomeDosGraus: ""
                visible: luz > 0.004 && graus !== ""
                opacity: luz
                y: desloca
                width: parent.width
                height: parent.height
                CeuDoClima {
                    rotation: pilula.giro
                    x: Math.round((Math.round(20 * climaNaPilula.escala) - width) / 2)
                    anchors.verticalCenter: parent.verticalCenter
                    tamanho: Math.round(17 * climaNaPilula.escala)
                    icone: tempo.ceu
                    emoji: tempo.ceuEmoji
                    escolha: climaNaPilula.comClima ? climaNaPilula.clima.icons : 0
                    cor: pilula.aparencia.icon
                }
                Text {
                    id: textoDosGraus
                    objectName: tempo.nomeDosGraus
                    rotation: pilula.giro
                    x: Math.round(20 * climaNaPilula.escala)
                    anchors.verticalCenter: parent.verticalCenter
                    text: tempo.graus
                    color: Qt.alpha(pilula.aparencia.glassText, 0.95)
                    font.family: pilula.aparencia.textFont || inter.font.family
                    font.pixelSize: Math.round(pilula.aparencia.textSize)
                    font.weight: Font.DemiBold
                }
            }
            Tempo {
                objectName: "climaAntesNaPilula"
                nomeDosGraus: "temperaturaAntesNaPilula"
                ceu: climaNaPilula.ceuAntes
                ceuEmoji: climaNaPilula.ceuEmojiAntes
                graus: climaNaPilula.grausAntes
                luz: trocaDoClima.value * trocaDoClima.value
                desloca: -(1 - trocaDoClima.value) * 8 * climaNaPilula.escala
            }
            Tempo {
                id: tempoAgora
                objectName: "climaAgoraNaPilula"
                nomeDosGraus: "temperaturaNaPilula"
                ceu: climaNaPilula.ceuMostrado
                ceuEmoji: climaNaPilula.ceuEmojiMostrado
                graus: climaNaPilula.grausMostrados
                luz: 1 - trocaDoClima.value * trocaDoClima.value
                desloca: trocaDoClima.value * 8 * climaNaPilula.escala
            }
            // A que mede a largura é a do clima que veio (o alvo da mola), não a que ainda sobe.
            Text {
                id: temperatura
                visible: false
                text: climaNaPilula.graus
                font.family: pilula.aparencia.textFont || inter.font.family
                font.pixelSize: Math.round(pilula.aparencia.textSize)
                font.weight: Font.DemiBold
            }
            TapHandler {
                onTapped: pilula.itemClicado("weather", climaNaPilula.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "weather" : "", climaNaPilula.meio)
            }
        }

        // O botão das anotações (mod: PillGroup::Notes, 105732): o clique abre o painel delas
        // (OpenListPanel, 73816).
        Item {
            rotation: pilula.giro
            id: anotacoes
            objectName: "anotacoes"
            readonly property string grupo: "notes"
            x: pilula.disposicao.x.notes || 0
            visible: pilula.itens.indexOf("notes") >= 0
            width: pilula.vagaDeIcone
            height: parent.height

            readonly property string nome: qsTr("Anotações")
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: nome
            Accessible.onPressAction: pilula.itemClicado("notes", meio)
            Icone {
                anchors.centerIn: parent
                nome: "notes"
                cor: pilula.aparencia.icon
                tamanho: pilula.tamanhoDoIcone
            }
            TapHandler {
                onTapped: pilula.itemClicado("notes", anotacoes.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "notes" : "", anotacoes.meio)
            }
        }

        // O botão das pastas e lugares (mod: IslandItem::Folders, 105789; a dica "Pastas e
        // locais", 110707): o clique abre o painel delas (TogglePanel, 118603).
        Item {
            rotation: pilula.giro
            id: pastas
            objectName: "pastas"
            readonly property string grupo: "folders"
            x: pilula.disposicao.x.folders || 0
            visible: pilula.itens.indexOf("folders") >= 0
            width: pilula.vagaDeIcone
            height: parent.height

            readonly property string nome: qsTr("Pastas e locais")
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: nome
            Accessible.onPressAction: pilula.itemClicado("folders", meio)
            Icone {
                anchors.centerIn: parent
                nome: "folders"
                cor: pilula.aparencia.icon
                tamanho: pilula.tamanhoDoIcone
            }
            TapHandler {
                onTapped: pilula.itemClicado("folders", pastas.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "folders" : "", pastas.meio)
            }
        }

        // O botão dos papéis de parede (mod: IslandItem::Wallpaper, 105792; a dica, 110901): o
        // clique abre o painel deles (TogglePanel, 118606); a roda, a próxima imagem para baixo e a
        // anterior para cima (StepWallpaper, 119970).
        Item {
            rotation: pilula.giro
            id: papelDeParede
            objectName: "papelDeParede"
            readonly property string grupo: "wallpaper"
            x: pilula.disposicao.x.wallpaper || 0
            visible: pilula.itens.indexOf("wallpaper") >= 0
            width: pilula.vagaDeIcone
            height: parent.height

            readonly property string nome: qsTr("Papel de parede (a roda: o próximo)")
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: nome
            Accessible.onPressAction: pilula.itemClicado("wallpaper", meio)
            Icone {
                anchors.centerIn: parent
                nome: "wallpaper"
                cor: pilula.aparencia.icon
                tamanho: pilula.tamanhoDoIcone
            }
            TapHandler {
                onTapped: pilula.itemClicado("wallpaper", papelDeParede.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "wallpaper" : "", papelDeParede.meio)
            }
            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.NoButton
                onWheel: (roda) => {
                    if (pilula.rolaComRoda(roda, true))
                        return
                    if (roda.angleDelta.y !== 0 && pilula.ilha !== null)
                        pilula.ilha.wheelWallpaper(roda.angleDelta.y < 0 ? 1 : -1, papelDeParede.meio)
                }
            }
        }

        // A lixeira (mod: PillGroup::RecycleBin, 105931): o ícone e, ao lado, quantos itens ela
        // tem (nada quando vazia), junto do desenho do ícone e não da vaga (addSideText, 105186);
        // o clique abre o painel (118567); a dica, o nome e o que tem (110818). Só a partir do
        // tamanho escolhido (RecycleBinShown, 60511), o que a ilha decide.
        Item {
            id: lixeira
            objectName: "lixeira"
            readonly property string grupo: "recycleBin"
            readonly property QtObject dados: pilula.ilha !== null ? pilula.ilha.recycleBin : null
            x: pilula.disposicao.x.recycleBin || 0
            visible: dados !== null && pilula.itens.indexOf("recycleBin") >= 0
            readonly property real inicioDoTexto: Math.round(pilula.vagaDeIcone - (pilula.vagaDeIcone - pilula.tamanhoDoIcone) / 2
                                                             + 3 * pilula.aparencia.scale)
            width: dados !== null && dados.count !== "" ? inicioDoTexto + itensDaLixeira.width : pilula.vagaDeIcone
            height: parent.height

            readonly property string nome: dados ? dados.tip : qsTr("Lixeira")
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: nome
            Accessible.onPressAction: pilula.itemClicado("recycleBin", meio)
            Icone {
                rotation: pilula.giro
                x: Math.round((pilula.vagaDeIcone - width) / 2)
                anchors.verticalCenter: parent.verticalCenter
                nome: "recycle-bin"
                cor: pilula.aparencia.icon
                tamanho: pilula.tamanhoDoIcone
            }
            Text {
                id: itensDaLixeira
                objectName: "itensDaLixeira"
                rotation: pilula.giro
                x: lixeira.inicioDoTexto
                width: Math.ceil(implicitWidth)
                anchors.verticalCenter: parent.verticalCenter
                text: lixeira.dados ? lixeira.dados.count : ""
                color: pilula.aparencia.glassText
                font.family: pilula.aparencia.textFont || inter.font.family
                font.pixelSize: Math.round(pilula.aparencia.textSize)
                font.weight: Font.DemiBold
            }
            TapHandler {
                onTapped: pilula.itemClicado("recycleBin", lixeira.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "recycleBin" : "", lixeira.meio)
            }
        }

        // O ícone dos pendrives (mod: PillGroup::Drives, 105797; a dica, kPillGroupInfo, 42115): só
        // com algum conectado; o clique abre a lista deles (TogglePanel, 118517). Não abre pelo
        // mouse parado nem tem roda: não está entre os do HoverPanel (118050).
        Item {
            rotation: pilula.giro
            id: pendrives
            objectName: "pendrives"
            readonly property string grupo: "drives"
            x: pilula.disposicao.x.drives || 0
            visible: pilula.itens.indexOf("drives") >= 0
            width: pilula.vagaDeIcone
            height: parent.height

            readonly property string nome: qsTr("Pendrives")
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: nome
            Accessible.onPressAction: pilula.itemClicado("drives", meio)
            Icone {
                anchors.centerIn: parent
                nome: "drives"
                cor: pilula.aparencia.icon
                tamanho: pilula.tamanhoDoIcone
            }
            TapHandler {
                onTapped: pilula.itemClicado("drives", pendrives.meio)
            }
        }

        // O ícone das atualizações (mod: PillGroup::Updates, 105741): sempre que a opção está ligada; com
        // alguma à espera (as ignoradas não contam), um ponto vermelho com a conta ("9+" de dez em
        // diante) que cresce com quique ao chegar a primeira e some ao acabar (mod: 110072 e 112374).
        // O clique e o mouse parado abrem o painel (OpenUpdates, 73756, e HoverPanel, 118067); a dica é
        // o nome (kPillGroupInfo, 42109).
        Item {
            rotation: pilula.giro
            id: atualizacoesNaPilula
            objectName: "atualizacoesNaPilula"
            readonly property string grupo: "updates"
            readonly property QtObject dados: pilula.ilha !== null ? pilula.ilha.updates : null
            x: pilula.disposicao.x.updates || 0
            visible: dados !== null && pilula.itens.indexOf("updates") >= 0
            width: pilula.vagaDeIcone
            height: parent.height

            readonly property string nome: qsTr("Atualizações")
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: dados !== null && dados.count > 0 ? nome + ": " + dados.count : nome
            Accessible.onPressAction: pilula.itemClicado("updates", meio)
            Icone {
                id: iconeDasAtualizacoes
                anchors.centerIn: parent
                nome: "updates"
                cor: pilula.aparencia.icon
                tamanho: pilula.tamanhoDoIcone
            }
            // O ponto: o centro do ícone mais (6, -5) e raio 6, a 100% (mod: 110078).
            Rectangle {
                objectName: "pontoDasAtualizacoes"
                visible: pontoDasAtualizacoes.value > 0.004 && pilula.contaDasAtualizacoes > 0
                readonly property real grande: Math.max(0, pontoDasAtualizacoes.value)
                readonly property real raio: 6 * pilula.aparencia.scale
                x: iconeDasAtualizacoes.x + iconeDasAtualizacoes.width / 2 + 6 * pilula.aparencia.scale - raio
                y: iconeDasAtualizacoes.y + iconeDasAtualizacoes.height / 2 - 5 * pilula.aparencia.scale - raio
                width: raio * 2
                height: raio * 2
                radius: raio
                color: "#ff453a"
                opacity: Math.min(grande, 1)
                scale: grande
                Text {
                    anchors.centerIn: parent
                    font.family: pilula.fonteDaHora.family
                    font.pixelSize: Math.max(5, 7.5 * pilula.aparencia.scale)
                    font.weight: Font.DemiBold
                    text: pilula.contaDasAtualizacoes > 9 ? "9+" : String(pilula.contaDasAtualizacoes)
                    color: "white"
                }
            }
            TapHandler {
                onTapped: pilula.itemClicado("updates", atualizacoesNaPilula.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "updates" : "", atualizacoesNaPilula.meio)
            }
        }

        // O botão dos apps (mod: PillGroup::Launcher, 105892; a dica "Apps", 110768): sempre que a
        // opção está ligada; o clique abre o painel do lançador (TogglePanel, 118579). Não abre pelo
        // mouse parado nem tem roda: não está entre os do HoverPanel (118050).
        Item {
            rotation: pilula.giro
            id: lancadorDeApps
            objectName: "lancadorDeApps"
            readonly property string grupo: "launcher"
            x: pilula.disposicao.x.launcher || 0
            visible: pilula.itens.indexOf("launcher") >= 0
            width: pilula.vagaDeIcone
            height: parent.height

            readonly property string nome: qsTr("Apps")
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: nome
            Accessible.onPressAction: pilula.itemClicado("launcher", meio)
            Icone {
                anchors.centerIn: parent
                nome: "grid-view"
                cor: pilula.aparencia.icon
                tamanho: pilula.tamanhoDoIcone
            }
            TapHandler {
                onTapped: pilula.itemClicado("launcher", lancadorDeApps.meio)
            }
        }

        // Os comandos (mod: PillGroup::Commands, 105868; a dica, 110777): o ícone do painel deles e,
        // depois, um botão para cada um escolhido, com o ícone do que abre (o do tipo sem um); o
        // clique no ícone abre o painel, no botão roda o comando (OnClick, 118585). Não abrem pelo
        // mouse parado (fora do HoverPanel, 118050).
        Item {
            rotation: pilula.giro
            id: comandos
            objectName: "comandos"
            readonly property string grupo: "commands"
            x: pilula.disposicao.x.commands || 0
            visible: pilula.itens.indexOf("commands") >= 0
            width: pilula.vagaDeIcone
            height: parent.height

            readonly property string nome: qsTr("Seus comandos")
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: nome
            Accessible.onPressAction: pilula.itemClicado("commands", meio)
            Icone {
                anchors.centerIn: parent
                nome: "commands"
                cor: pilula.aparencia.icon
                tamanho: pilula.tamanhoDoIcone
            }
            TapHandler {
                onTapped: pilula.itemClicado("commands", comandos.meio)
            }
        }
        Repeater {
            id: repetidorDosComandos
            model: pilula.botoesDeComandos.length
            Item {
                rotation: pilula.giro
                id: botaoDeComando
                required property int index
                readonly property var modelData: pilula.botoesDeComandos[index] || {index: -1, name: "", icon: "", glyph: "commands", tip: ""}
                objectName: "botaoDeComando"
                readonly property string grupo: "commands"
                readonly property string nome: modelData.tip
                x: (pilula.disposicao.x.commands || 0) + (index + 1) * (pilula.vagaDeIcone + pilula.espacoEntreItens)
                width: pilula.vagaDeIcone
                height: parent.height
                Accessible.role: Accessible.Button
                Accessible.name: modelData.name
                Accessible.onPressAction: pilula.ilha.commands.runPinned(modelData.index)
                Icone {
                    anchors.centerIn: parent
                    visible: figura.status !== Image.Ready
                    nome: botaoDeComando.modelData.glyph
                    cor: pilula.aparencia.icon
                    tamanho: pilula.tamanhoDoIcone
                }
                Image {
                    id: figura
                    anchors.centerIn: parent
                    width: Math.round(pilula.tamanhoDoIcone)
                    height: width
                    sourceSize: Qt.size(width * 2, height * 2)
                    fillMode: Image.PreserveAspectFit
                    asynchronous: true
                    source: botaoDeComando.modelData.icon
                }
                TapHandler {
                    onTapped: pilula.ilha.commands.runPinned(botaoDeComando.modelData.index)
                }
            }
        }

        // O uso de IA (mod: PillGroup::AiUsage, 105834): para cada agente ligado que tem limites, o
        // ícone do app dele (só o texto sem o app) e ao lado o uso do limite mais apertado com o tempo
        // até recomeçar, amarelo a partir de 70% e vermelho a partir de 90% (109974); o robô sozinho
        // enquanto nenhum tem limites (o painel diz como). O clique e o mouse parado abrem o painel
        // (118576 e HoverPanel, 118073); a dica, os limites de cada um (110793).
        Item {
            id: usoDeIA
            objectName: "usoDeIA"
            readonly property string grupo: "aiUsage"
            readonly property QtObject dados: pilula.ilha !== null ? pilula.ilha.aiUsage : null
            readonly property var entradas: dados !== null ? dados.pill : []
            x: pilula.disposicao.x.aiUsage || 0
            visible: dados !== null && pilula.itens.indexOf("aiUsage") >= 0
            width: entradas.length === 0 ? pilula.vagaDeIcone : fileira.width
            height: parent.height

            // Perto do desenho do ícone e não da vaga (mod: addSideText, 105186).
            readonly property real inicioDoTexto: Math.round(pilula.vagaDeIcone - (pilula.vagaDeIcone - pilula.tamanhoDoIcone) / 2
                                                             + 3 * pilula.aparencia.scale)
            readonly property string nome: dados ? dados.tip : qsTr("Uso de IA")
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: nome.replace(/\n/g, ", ")
            Accessible.onPressAction: pilula.itemClicado("aiUsage", meio)
            Icone {
                visible: usoDeIA.entradas.length === 0
                rotation: pilula.giro
                x: Math.round((pilula.vagaDeIcone - width) / 2)
                anchors.verticalCenter: parent.verticalCenter
                nome: "ai-usage"
                cor: pilula.aparencia.icon
                tamanho: pilula.tamanhoDoIcone
            }
            // Um depois do outro (a largura sai dos filhos na hora, sem esperar o Row).
            Item {
                id: fileira
                objectName: "fileiraDoUsoDeIA"
                width: childrenRect.width
                height: parent.height
                Repeater {
                    id: entradasDaPilula
                    model: usoDeIA.entradas
                    delegate: Item {
                        id: entrada
                        required property int index
                        required property var modelData
                        objectName: "usoDeIA:" + modelData.agent
                        readonly property var anterior: index > 0 ? entradasDaPilula.itemAt(index - 1) : null
                        readonly property bool comApp: modelData.icon !== ""
                        x: anterior ? anterior.x + anterior.width + pilula.espacoEntreItens : 0
                        width: (comApp ? usoDeIA.inicioDoTexto : 0) + Math.ceil(valorDoUso.implicitWidth)
                        height: usoDeIA.height
                        Image {
                            visible: entrada.comApp
                            rotation: pilula.giro
                            x: Math.round((pilula.vagaDeIcone - width) / 2)
                            anchors.verticalCenter: parent.verticalCenter
                            width: Math.round(pilula.tamanhoDoIcone)
                            height: width
                            sourceSize: Qt.size(width, height)
                            fillMode: Image.PreserveAspectFit
                            source: entrada.comApp ? "image://app/" + encodeURIComponent(entrada.modelData.icon) : ""
                        }
                        Text {
                            id: valorDoUso
                            objectName: "valorDoUso:" + entrada.modelData.agent
                            rotation: pilula.giro
                            x: entrada.comApp ? usoDeIA.inicioDoTexto : 0
                            anchors.verticalCenter: parent.verticalCenter
                            text: entrada.modelData.text
                            color: entrada.modelData.color !== "" ? Qt.alpha(entrada.modelData.color, 0.95) : pilula.aparencia.glassText
                            font.family: pilula.aparencia.textFont || inter.font.family
                            font.pixelSize: Math.round(pilula.aparencia.textSize)
                            font.weight: Font.DemiBold
                        }
                    }
                }
            }
            TapHandler {
                onTapped: pilula.itemClicado("aiUsage", usoDeIA.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "aiUsage" : "", usoDeIA.meio)
            }
        }

        // O idioma do teclado (mod: PillGroup::InputMethod, 105752; o texto, 109810: uma linha, em
        // semibold, no tamanho do texto da pílula, num espaço de ícone; a dica, kPillGroupInfo,
        // 42112): só com mais de um layout; o clique abre a lista deles (TogglePanel, 118392), e o
        // mouse parado no item também (HoverPanel, 118062).
        Item {
            rotation: pilula.giro
            id: idiomaDoTeclado
            objectName: "idiomaDoTeclado"
            readonly property string grupo: "inputMethod"
            readonly property QtObject dados: pilula.ilha !== null ? pilula.ilha.keyboard : null
            readonly property string texto: dados !== null ? dados.text : ""
            x: pilula.disposicao.x.inputMethod || 0
            visible: texto !== "" && pilula.itens.indexOf("inputMethod") >= 0
            width: pilula.vagaDeIcone
            height: parent.height

            readonly property string nome: qsTr("Idioma do teclado")
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: visible ? qsTr("Idioma do teclado: %1").arg(texto) : nome
            Accessible.onPressAction: pilula.itemClicado("inputMethod", meio)

            Text {
                anchors.fill: parent
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                text: idiomaDoTeclado.texto
                color: pilula.aparencia.glassText
                font.family: pilula.aparencia.textFont || inter.font.family
                font.pixelSize: Math.round(pilula.aparencia.textSize)
                font.weight: Font.DemiBold
            }
            TapHandler {
                onTapped: pilula.itemClicado("inputMethod", idiomaDoTeclado.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "inputMethod" : "", idiomaDoTeclado.meio)
            }
        }

        // Os indicadores de privacidade (mod: PillGroup::Privacy, 105761; o desenho, 109851-109891; a
        // dica, PrivacyText, 110916): um ícone para cada coisa em uso (microfone, câmera e localização,
        // só enquanto algum app usa), em cores como as do macOS (laranja, verde e azul), no tamanho dos
        // ícones da pílula, sobre um brilho leve da cor; quando a câmera começa, anéis saem dela
        // algumas vezes (4,8 s, um a cada 1,6 s). A dica diz quais apps; o clique abre a página da coisa
        // nas Configurações do Sistema (118403).
        Item {
            rotation: pilula.giro
            id: privacidade
            objectName: "privacidade"
            readonly property string grupo: "privacy"
            readonly property QtObject dados: pilula.ilha !== null ? pilula.ilha.privacy : null
            readonly property var tipos: dados !== null ? dados.kinds : []
            readonly property real escala: pilula.aparencia.scale
            x: pilula.disposicao.x.privacy || 0
            visible: tipos.length > 0 && pilula.itens.indexOf("privacy") >= 0
            width: tipos.length * pilula.vagaDeIcone + Math.max(0, tipos.length - 1) * pilula.espacoEntreItens
            height: parent.height

            readonly property string nome: dados !== null ? dados.text : ""
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: nome
            Accessible.onPressAction: if (dados !== null && tipos.length > 0) dados.open(tipos[0])

            Repeater {
                model: privacidade.tipos
                delegate: Item {
                    id: marca
                    required property string modelData
                    required property int index
                    x: index * (pilula.vagaDeIcone + pilula.espacoEntreItens)
                    width: pilula.vagaDeIcone
                    height: privacidade.height
                    objectName: "privacidade-" + modelData
                    readonly property color cor: modelData === "microphone" ? Qt.rgba(1.0, 0.62, 0.04, 1)
                        : modelData === "camera" ? Qt.rgba(0.19, 0.82, 0.35, 1) : Qt.rgba(0.04, 0.52, 1.0, 1)
                    readonly property real raio: 8 * privacidade.escala
                    // Os anéis da câmera (109867-109887): saem do brilho, devagar à medida que crescem, e somem
                    // antes do próximo.
                    readonly property real idade: modelData === "camera" && privacidade.dados !== null ? privacidade.dados.cameraAge : -1
                    readonly property real fase: idade >= 0 ? (idade % 1.6) / 1.6 : 0
                    readonly property real raioDoAnel: raio * (1 + 0.75 * (1 - Math.pow(1 - fase, 3)))
                    readonly property real forcaDoAnel: Math.min(1, fase * 5) * (1 - fase) * (1 - fase)

                    Rectangle {
                        objectName: "anel-" + marca.modelData
                        visible: marca.idade >= 0
                        anchors.centerIn: parent
                        width: marca.raioDoAnel * 2
                        height: width
                        radius: width / 2
                        color: "transparent"
                        border.width: 1.5 * privacidade.escala
                        border.color: Qt.rgba(marca.cor.r, marca.cor.g, marca.cor.b, 0.7 * marca.forcaDoAnel)
                    }
                    Rectangle {
                        objectName: "brilho"
                        anchors.centerIn: parent
                        width: marca.raio * 2.8
                        height: width
                        radius: width / 2
                        color: Qt.rgba(marca.cor.r, marca.cor.g, marca.cor.b, 0.2)
                    }
                    Icone {
                        anchors.centerIn: parent
                        nome: marca.modelData === "microphone" ? "microphone" : marca.modelData === "camera" ? "video" : "location"
                        cor: marca.cor
                        tamanho: pilula.tamanhoDoIcone
                    }
                    TapHandler {
                        onTapped: privacidade.dados.open(marca.modelData)
                    }
                }
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "privacy" : "", privacidade.meio)
            }
        }

        // O uso do processador, da memória e da memória de vídeo (mod: PillGroup::Usage, 105697; o desenho,
        // 109403; o clique, 118642): um espaço para cada um ligado, o nome pequeno e esmaecido com o seu
        // ícone sobre o valor, que conta até o novo em 0,8 s (UsageText, 101591); cada espaço da largura do
        // mais largo dos valores (100%, 88.8G, 888M; 105055). O clique abre o painel na aba dele, ou troca
        // a aba com o painel aberto (118651), e o mouse parado também o abre (HoverPanel, 118079).
        Item {
            id: usoNaPilula
            objectName: "uso"
            readonly property string grupo: "usage"
            readonly property QtObject dados: pilula.ilha !== null ? pilula.ilha.usage : null
            readonly property var vagas: pilula.quadro >= 0 && dados !== null ? dados.usages : []
            readonly property real escala: pilula.escalaDeUso
            readonly property bool contando: dados !== null && pilula.quadro >= 0 && dados.animating
            readonly property real larguraDaVaga: Math.max(Math.round(34 * escala),
                Math.ceil(Math.max(medidaDe100.advanceWidth, medidaDe88.advanceWidth, medidaDe888.advanceWidth) + 6 * escala))
            x: pilula.disposicao.x.usage || 0
            visible: dados !== null && dados.usageShown && pilula.itens.indexOf("usage") >= 0
            width: vagas.length * larguraDaVaga + Math.max(0, vagas.length - 1) * pilula.espacoEntreItens
            height: parent.height

            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            function vagaEm(x) {
                const v = Math.floor(x / (larguraDaVaga + pilula.espacoEntreItens))
                return v >= 0 && v < vagas.length ? v : -1
            }
            function meioDa(v) { return pilula.inicioDoConteudo + x + v * (larguraDaVaga + pilula.espacoEntreItens) + larguraDaVaga / 2 }
            readonly property font fonteDoValor: Qt.font({family: pilula.aparencia.textFont || inter.font.family,
                                                          pixelSize: Math.round(11 * escala), weight: Font.DemiBold, features: {"tnum": 1}})
            TextMetrics { id: medidaDe100; font: usoNaPilula.fonteDoValor; text: "100%" }
            TextMetrics { id: medidaDe88; font: usoNaPilula.fonteDoValor; text: "88.8G" }
            TextMetrics { id: medidaDe888; font: usoNaPilula.fonteDoValor; text: "888M" }

            Accessible.role: Accessible.Button
            Accessible.name: vagas.map(v => v.name + " " + v.text).join(", ")
            Accessible.onPressAction: if (vagas.length > 0) pilula.itemClicado("usage:" + vagas[0].kind, meio)

            Repeater {
                model: usoNaPilula.vagas.length
                delegate: Item {
                    id: vaga
                    required property int index
                    readonly property var dado: usoNaPilula.vagas[index]
                    objectName: "uso-" + (dado ? dado.kind : "")
                    x: index * (usoNaPilula.larguraDaVaga + pilula.espacoEntreItens)
                    width: usoNaPilula.larguraDaVaga
                    height: usoNaPilula.height
                    Column {
                        rotation: pilula.giro
                        anchors.centerIn: parent
                        width: parent.width
                        Item {
                            width: parent.width
                            height: Math.round(9 * usoNaPilula.escala)
                            Row {
                                anchors.centerIn: parent
                                spacing: Math.round(2 * usoNaPilula.escala)
                                Icone {
                                    anchors.verticalCenter: parent.verticalCenter
                                    nome: vaga.dado ? vaga.dado.icon : "component"
                                    cor: Qt.alpha(pilula.aparencia.glassText, 0.75)
                                    tamanho: Math.max(1, Math.round(7 * usoNaPilula.escala))
                                }
                                Text {
                                    objectName: "nomeDoUso"
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: vaga.dado ? vaga.dado.name : ""
                                    color: Qt.alpha(pilula.aparencia.glassText, 0.75)
                                    font.family: pilula.aparencia.textFont || inter.font.family
                                    font.pixelSize: Math.max(1, Math.round(7.5 * usoNaPilula.escala))
                                    font.weight: Font.DemiBold
                                }
                            }
                        }
                        Text {
                            objectName: "valorDoUso"
                            width: parent.width
                            horizontalAlignment: Text.AlignHCenter
                            height: Math.round(13 * usoNaPilula.escala)
                            verticalAlignment: Text.AlignVCenter
                            text: vaga.dado ? vaga.dado.text : ""
                            color: Qt.alpha(pilula.aparencia.glassText, 0.95)
                            font: usoNaPilula.fonteDoValor
                        }
                    }
                }
            }
            TapHandler {
                onTapped: (ponto) => {
                    const v = usoNaPilula.vagaEm(ponto.position.x)
                    if (v >= 0)
                        pilula.itemClicado("usage:" + usoNaPilula.vagas[v].kind, usoNaPilula.meioDa(v))
                }
            }
            HoverHandler {
                id: sobOUso
                // Só quando muda o espaço sob o mouse: avisar a cada movimento recomeçaria a espera do painel.
                property int ultimo: -1
                function avisa() {
                    const v = sobOUso.hovered ? usoNaPilula.vagaEm(sobOUso.point.position.x) : -1
                    if (v === ultimo)
                        return
                    ultimo = v
                    pilula.mouseNoItem(v >= 0 ? "usage:" + usoNaPilula.vagas[v].kind : "", v >= 0 ? usoNaPilula.meioDa(v) : usoNaPilula.meio)
                }
                onHoveredChanged: avisa()
                onPointChanged: avisa()
            }
        }

        // A velocidade da rede (mod: PillGroup::NetSpeed, 105802; a dica, 110742; o clique, 118534): o
        // enviado sobre o recebido, em bytes por segundo, "↑ 12K" esmaecido e "↓ 3.4M"; da largura do mais
        // largo deles, "↓ 888M", para os números que mudam a cada segundo não mexerem nos vizinhos
        // (StackedWidth, 102208). O clique abre a aba da rede do painel do uso.
        Item {
            id: velocidadeDaRede
            objectName: "velocidadeDaRede"
            readonly property string grupo: "netSpeed"
            readonly property QtObject dados: pilula.ilha !== null ? pilula.ilha.usage : null
            readonly property real escala: pilula.escalaDeUso
            x: pilula.disposicao.x.netSpeed || 0
            visible: dados !== null && dados.netShown && pilula.itens.indexOf("netSpeed") >= 0
            width: Math.min(Math.max(Math.round(30 * escala),
                                     Math.ceil(Math.max(medidaDoEnviado.advanceWidth, medidaDoMaisLargo.advanceWidth) + 8 * escala)),
                            Math.round(140 * escala))
            height: parent.height

            readonly property string nome: dados !== null ? dados.netTip : ""
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            TextMetrics {
                id: medidaDoEnviado
                font.family: pilula.aparencia.textFont || inter.font.family
                font.pixelSize: Math.max(1, Math.round(7.5 * velocidadeDaRede.escala))
                font.weight: Font.DemiBold
                text: velocidadeDaRede.dados !== null ? velocidadeDaRede.dados.netUp : ""
            }
            TextMetrics {
                id: medidaDoMaisLargo
                font.family: pilula.aparencia.textFont || inter.font.family
                font.pixelSize: Math.round(11 * velocidadeDaRede.escala)
                font.weight: Font.DemiBold
                text: String.fromCharCode(0x2193, 0x20) + "888M" // seta para baixo e o maior valor (o verificador de traduções não aceita o literal)
            }
            Accessible.role: Accessible.Button
            Accessible.name: visible ? dados.netUp + ", " + dados.netDown : ""
            Accessible.onPressAction: pilula.itemClicado("netSpeed", meio)

            Column {
                rotation: pilula.giro
                anchors.centerIn: parent
                width: parent.width
                Text {
                    objectName: "enviadoDaRede"
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
                    height: Math.round(9 * velocidadeDaRede.escala)
                    verticalAlignment: Text.AlignVCenter
                    text: velocidadeDaRede.dados !== null ? velocidadeDaRede.dados.netUp : ""
                    color: Qt.alpha(pilula.aparencia.glassText, 0.75)
                    font.family: pilula.aparencia.textFont || inter.font.family
                    font.pixelSize: Math.max(1, Math.round(7.5 * velocidadeDaRede.escala))
                    font.weight: Font.DemiBold
                }
                Text {
                    objectName: "recebidoDaRede"
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
                    height: Math.round(13 * velocidadeDaRede.escala)
                    verticalAlignment: Text.AlignVCenter
                    text: velocidadeDaRede.dados !== null ? velocidadeDaRede.dados.netDown : ""
                    color: Qt.alpha(pilula.aparencia.glassText, 0.95)
                    font.family: pilula.aparencia.textFont || inter.font.family
                    font.pixelSize: Math.round(11 * velocidadeDaRede.escala)
                    font.weight: Font.DemiBold
                    font.features: ({"tnum": 1})
                }
            }
            TapHandler {
                onTapped: pilula.itemClicado("netSpeed", velocidadeDaRede.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "netSpeed" : "", velocidadeDaRede.meio)
            }
        }

        // As áreas de trabalho virtuais (mod: IslandItem::Desktops, 105776; os pontos, 109818; a dica,
        // 110704): um ponto cada, a atual mais comprida e mais clara, como as páginas do iPhone, e
        // "2/12" de dez em diante; o clique abre a lista delas (TogglePanel, 118600), e a roda troca
        // para a próxima (para baixo) ou a anterior (para cima) (119975).
        Item {
            rotation: pilula.giro
            id: areasDeTrabalho
            objectName: "areasDeTrabalho"
            readonly property string grupo: "desktops"
            readonly property QtObject dados: pilula.ilha !== null ? pilula.ilha.desktops : null
            readonly property real escala: pilula.aparencia.scale
            readonly property int total: dados !== null ? dados.count : 0
            readonly property int atual: dados !== null ? dados.current : -1
            x: pilula.disposicao.x.desktops || 0
            visible: dados !== null && total > 0 && pilula.itens.indexOf("desktops") >= 0
            width: total > 9 ? Math.round(40 * escala) : Math.round((total * 8 + 8) * escala)
            height: parent.height

            readonly property string nome: dados !== null ? dados.currentName : ""
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: visible ? qsTr("Áreas de trabalho virtuais: %1 de %2").arg(atual + 1).arg(total) : qsTr("Áreas de trabalho virtuais")
            Accessible.onPressAction: pilula.itemClicado("desktops", meio)

            Text {
                visible: areasDeTrabalho.total > 9
                anchors.fill: parent
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                text: (areasDeTrabalho.atual + 1) + "/" + areasDeTrabalho.total
                color: pilula.aparencia.glassText
                font.family: pilula.aparencia.textFont || inter.font.family
                font.pixelSize: Math.round(pilula.aparencia.textSize)
            }
            Repeater {
                model: areasDeTrabalho.total > 9 ? 0 : areasDeTrabalho.total
                delegate: Rectangle {
                    required property int index
                    readonly property bool dela: index === areasDeTrabalho.atual
                    readonly property real e: areasDeTrabalho.escala
                    // O primeiro ponto a 4 da borda; a atual com 10 de comprimento, as outras com 4, e 4 entre eles.
                    x: (4 + 8 * index + (areasDeTrabalho.atual >= 0 && index > areasDeTrabalho.atual ? 6 : 0)) * e
                    width: (dela ? 10 : 4) * e
                    height: 4 * e
                    y: (parent.height - height) / 2
                    radius: height / 2
                    color: Qt.alpha(pilula.aparencia.icon, dela ? 0.95 : 0.38)
                }
            }
            TapHandler {
                onTapped: pilula.itemClicado("desktops", areasDeTrabalho.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "desktops" : "", areasDeTrabalho.meio)
            }
            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.NoButton
                onWheel: (roda) => {
                    if (pilula.rolaComRoda(roda, true))
                        return
                    const delta = roda.angleDelta.y !== 0 ? roda.angleDelta.y : roda.angleDelta.x
                    if (delta !== 0 && areasDeTrabalho.dados !== null)
                        areasDeTrabalho.dados.step(delta < 0 ? 1 : -1)
                }
            }
        }

        // Os relógios de outras cidades (mod: PillGroup::WorldClocks, 105813): um item de duas linhas por
        // relógio, o nome pequeno e esmaecido sobre a hora dele ("+1" ou "−1" com o dia à frente ou
        // atrás), cada um da largura da mais larga até 140 (StackedWidth, 102208); um globo enquanto
        // não há nenhum. Nenhum aqui com "dentro do relógio" (a dica dele os lista). A dica é a lista
        // (110751) e o clique leva a onde se adicionam (118545).
        Item {
            id: relogiosMundiais
            objectName: "relogiosMundiais"
            readonly property string grupo: "worldClocks"
            readonly property QtObject dados: pilula.ilha !== null ? pilula.ilha.worldClocks : null
            readonly property real escala: pilula.aparencia.scale
            x: pilula.disposicao.x.worldClocks || 0
            visible: pilula.comSistema && dados !== null && pilula.itens.indexOf("worldClocks") >= 0
            width: dados !== null && dados.count > 0 ? linhaDosRelogios.width : pilula.vagaDeIcone
            height: parent.height

            readonly property string nome: visible ? dados.itemTip : ""
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: visible ? dados.itemTip.replace("\n", ", ") : ""
            Accessible.onPressAction: pilula.itemClicado("worldClocks", meio)

            Icone {
                visible: relogiosMundiais.dados !== null && relogiosMundiais.dados.count === 0
                anchors.centerIn: parent
                rotation: pilula.giro
                nome: "world-clocks"
                cor: pilula.aparencia.icon
                tamanho: pilula.tamanhoDoIcone
            }
            Row {
                id: linhaDosRelogios
                anchors.verticalCenter: parent.verticalCenter
                spacing: pilula.espacoEntreItens
                Repeater {
                    model: relogiosMundiais.dados !== null ? relogiosMundiais.dados.clocks : []
                    delegate: Item {
                        id: relogio
                        required property var modelData
                        objectName: "relogioMundial"
                        width: Math.min(Math.max(Math.round(30 * relogiosMundiais.escala),
                                                 Math.ceil(Math.max(nomeDoRelogio.implicitWidth, horaDoRelogio.implicitWidth) + 8 * relogiosMundiais.escala)),
                                        Math.round(140 * relogiosMundiais.escala))
                        height: relogiosMundiais.height
                        Column {
                            rotation: pilula.giro
                            anchors.centerIn: parent
                            width: parent.width
                            Text {
                                id: nomeDoRelogio
                                objectName: "nomeDoRelogio"
                                width: parent.width
                                horizontalAlignment: Text.AlignHCenter
                                elide: Text.ElideRight
                                height: Math.round(9 * relogiosMundiais.escala)
                                verticalAlignment: Text.AlignVCenter
                                text: relogio.modelData.name
                                color: Qt.alpha(pilula.aparencia.glassText, 0.75)
                                font.family: pilula.aparencia.textFont || inter.font.family
                                font.pixelSize: Math.max(1, Math.round(7.5 * relogiosMundiais.escala))
                                font.weight: Font.DemiBold
                            }
                            Text {
                                id: horaDoRelogio
                                objectName: "horaDoRelogio"
                                width: parent.width
                                horizontalAlignment: Text.AlignHCenter
                                elide: Text.ElideRight
                                height: Math.round(13 * relogiosMundiais.escala)
                                verticalAlignment: Text.AlignVCenter
                                text: relogio.modelData.text
                                color: Qt.alpha(pilula.aparencia.glassText, 0.95)
                                font.family: pilula.aparencia.textFont || inter.font.family
                                font.pixelSize: Math.round(11 * relogiosMundiais.escala)
                                font.weight: Font.DemiBold
                            }
                        }
                    }
                }
            }
            TapHandler {
                onTapped: pilula.itemClicado("worldClocks", relogiosMundiais.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "worldClocks" : "", relogiosMundiais.meio)
            }
        }

        // O botão de energia (mod: PillGroup::Power, 105694): o ícone de desligar; o clique abre o
        // menu, ou roda a única ação ligada (118490, no modelo: clickItem); a dica é o nome do botão
        // (110850 e 42101). Só com a opção ligada e alguma ação que valha (101361).
        Item {
            id: energia
            objectName: "energia"
            rotation: pilula.giro
            readonly property string grupo: "power"
            readonly property QtObject dados: pilula.ilha !== null ? pilula.ilha.power : null
            x: pilula.disposicao.x.power || 0
            visible: dados !== null && pilula.itens.indexOf("power") >= 0
            width: pilula.vagaDeIcone
            height: parent.height

            readonly property string nome: dados ? dados.tip : qsTr("Botão de desligar")
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: nome
            Accessible.onPressAction: pilula.itemClicado("power", meio)
            Icone {
                anchors.centerIn: parent
                nome: "power"
                cor: pilula.aparencia.icon
                tamanho: pilula.tamanhoDoIcone
            }
            TapHandler {
                onTapped: pilula.itemClicado("power", energia.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "power" : "", energia.meio)
            }
        }

        // O botão das tarefas (mod: PillGroup::Tasks, 105735): o clique abre o painel delas
        // (OpenListPanel, 73816).
        Item {
            rotation: pilula.giro
            id: tarefas
            objectName: "tarefas"
            readonly property string grupo: "tasks"
            x: pilula.disposicao.x.tasks || 0
            visible: pilula.itens.indexOf("tasks") >= 0
            width: pilula.vagaDeIcone
            height: parent.height

            readonly property string nome: qsTr("Tarefas")
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: nome
            Accessible.onPressAction: pilula.itemClicado("tasks", meio)
            Icone {
                anchors.centerIn: parent
                nome: "tasks"
                cor: pilula.aparencia.icon
                tamanho: pilula.tamanhoDoIcone
            }
            TapHandler {
                onTapped: pilula.itemClicado("tasks", tarefas.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "tasks" : "", tarefas.meio)
            }
        }

        // O botão dos atalhos do teclado (mod: PillGroup::Shortcuts, 105738): o clique abre o
        // painel deles (OpenListPanel, 73816).
        Item {
            rotation: pilula.giro
            id: atalhos
            objectName: "atalhos"
            readonly property string grupo: "shortcuts"
            x: pilula.disposicao.x.shortcuts || 0
            visible: pilula.itens.indexOf("shortcuts") >= 0
            width: pilula.vagaDeIcone
            height: parent.height

            readonly property string nome: qsTr("Atalhos do teclado")
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: nome
            Accessible.onPressAction: pilula.itemClicado("shortcuts", meio)
            Icone {
                anchors.centerIn: parent
                nome: "keyboard"
                cor: pilula.aparencia.icon
                tamanho: pilula.tamanhoDoIcone
            }
            TapHandler {
                onTapped: pilula.itemClicado("shortcuts", atalhos.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "shortcuts" : "", atalhos.meio)
            }
        }

        // A prateleira (mod: PillGroup::Shelf, 105895): o ícone e, ao lado, quantos arquivos ela
        // guarda, junto do desenho do ícone e não da vaga (addSideText, 105186: 3 além do
        // ícone). Só com arquivos nela (101449); o clique abre o painel (118582).
        Item {
            id: prateleira
            objectName: "prateleira"
            readonly property string grupo: "shelf"
            readonly property QtObject dados: pilula.ilha !== null ? pilula.ilha.shelf : null
            x: pilula.disposicao.x.shelf || 0
            visible: dados !== null && pilula.itens.indexOf("shelf") >= 0
            readonly property real inicioDoTexto: Math.round(pilula.vagaDeIcone - (pilula.vagaDeIcone - pilula.tamanhoDoIcone) / 2
                                                             + 3 * pilula.aparencia.scale)
            width: inicioDoTexto + quantos.width
            height: parent.height

            // Mod 110771: o nome e a contagem depois de um rótulo, sem plural a errar.
            readonly property string nome: qsTr("Prateleira") + "\n" + qsTr("Arquivos: %1").arg(dados ? dados.count : 0)
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: nome
            Accessible.onPressAction: pilula.itemClicado("shelf", meio)
            Icone {
                rotation: pilula.giro
                x: Math.round((pilula.vagaDeIcone - width) / 2)
                anchors.verticalCenter: parent.verticalCenter
                nome: "shelf"
                cor: pilula.aparencia.icon
                tamanho: pilula.tamanhoDoIcone
            }
            Text {
                id: quantos
                objectName: "quantosNaPrateleira"
                rotation: pilula.giro
                x: prateleira.inicioDoTexto
                width: Math.ceil(implicitWidth)
                anchors.verticalCenter: parent.verticalCenter
                text: prateleira.dados ? prateleira.dados.count : ""
                color: pilula.aparencia.glassText
                font.family: pilula.aparencia.textFont || inter.font.family
                font.pixelSize: Math.round(pilula.aparencia.textSize)
                font.weight: Font.DemiBold
            }
            TapHandler {
                onTapped: pilula.itemClicado("shelf", prateleira.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "shelf" : "", prateleira.meio)
            }
        }

        // O timer (mod: PillGroup::Timer, 105915): o que acaba primeiro, o nome pequeno sobre o
        // tempo, com a largura de "88:88" guardada para os algarismos que mudam (StackedWidth,
        // 102208); o ícone com nenhum correndo. Com dois acabando no mesmo segundo, os dois, cada
        // um na sua vaga (105919-105925). O clique no tempo abre as Live Activities, atrás delas a
        // aba do clicado (118524); no ícone, o painel.
        Item {
            id: timerNaPilula
            objectName: "timerNaPilula"
            readonly property string grupo: "timer"
            readonly property QtObject timer: pilula.ilha !== null ? pilula.ilha.timer : null
            x: pilula.disposicao.x.timer || 0
            visible: pilula.comSistema && timer !== null && pilula.itens.indexOf("timer") >= 0
            readonly property real escala: pilula.aparencia.scale
            readonly property var vagas: visible ? timer.pill : []
            readonly property bool correndo: vagas.length > 0
            function larguraDa(vaga) {
                return Math.min(Math.max(Math.round(30 * escala),
                                         Math.ceil(Math.max(larguraDoNome.advanceWidth(vaga.name), larguraDoTempo.advanceWidth("88:88"),
                                                            larguraDoTempo.advanceWidth(vaga.text)) + 8 * escala)),
                                Math.round(140 * escala))
            }
            width: correndo ? vagas.reduce((soma, vaga) => soma + larguraDa(vaga), 0) + (vagas.length - 1) * pilula.espacoEntreItens
                            : pilula.vagaDeIcone
            height: parent.height

            readonly property string nome: correndo ? vagas[0].name + "\n" + vagas[0].text : qsTr("Timer")
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            function clica(modo) {
                if (modo >= 0)
                    timer.tab = modo // a aba atrás das Live Activities
                pilula.itemClicado("timer", meio)
            }
            Accessible.role: Accessible.Button
            Accessible.name: correndo ? vagas.map(v => v.name + ", " + v.text).join("; ") : qsTr("Timer")
            Accessible.onPressAction: clica(correndo ? vagas[0].mode : -1)

            FontMetrics {
                id: larguraDoTempo
                font.family: pilula.aparencia.textFont || inter.font.family
                font.pixelSize: Math.round(11 * timerNaPilula.escala)
                font.weight: Font.DemiBold
                font.features: { "tnum": 1 }
            }
            FontMetrics {
                id: larguraDoNome
                font.family: pilula.aparencia.textFont || inter.font.family
                font.pixelSize: Math.max(1, Math.round(7.5 * timerNaPilula.escala))
                font.weight: Font.DemiBold
            }
            Icone {
                rotation: pilula.giro
                anchors.centerIn: parent
                visible: !timerNaPilula.correndo
                nome: "timer"
                cor: pilula.aparencia.icon
                tamanho: pilula.tamanhoDoIcone
            }
            TapHandler {
                enabled: !timerNaPilula.correndo
                onTapped: timerNaPilula.clica(-1)
            }
            Row {
                spacing: pilula.espacoEntreItens
                height: parent.height
                Repeater {
                    model: timerNaPilula.vagas
                    Item {
                        id: vaga
                        required property var modelData
                        required property int index
                        width: timerNaPilula.larguraDa(modelData)
                        height: parent.height
                        Column {
                            rotation: pilula.giro
                            anchors.centerIn: parent
                            width: parent.width
                            Text {
                                width: parent.width
                                horizontalAlignment: Text.AlignHCenter
                                elide: Text.ElideRight
                                height: Math.round(9 * timerNaPilula.escala)
                                verticalAlignment: Text.AlignVCenter
                                text: vaga.modelData.name
                                color: Qt.alpha(pilula.aparencia.glassText, 0.75)
                                font: larguraDoNome.font
                            }
                            Text {
                                objectName: vaga.index === 0 ? "tempoDoTimer" : "tempoDoTimer" + vaga.index
                                width: parent.width
                                horizontalAlignment: Text.AlignHCenter
                                height: Math.round(13 * timerNaPilula.escala)
                                verticalAlignment: Text.AlignVCenter
                                text: vaga.modelData.text
                                color: Qt.alpha(pilula.aparencia.glassText, 0.95)
                                font: larguraDoTempo.font
                            }
                        }
                        TapHandler {
                            onTapped: timerNaPilula.clica(vaga.modelData.mode)
                        }
                    }
                }
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "timer" : "", timerNaPilula.meio)
            }
        }

        // O visualizador de áudio (mod: PillGroup::Visualizer, 105902, e as barras em 109273): as
        // barras no meio do seu lugar, que é mais largo com barras mais largas ou mais espaço entre
        // elas. O clique abre o painel do que está tocando (118446).
        Item {
            id: visualizador
            objectName: "visualizador"
            readonly property string grupo: "visualizer"
            readonly property QtObject dados: pilula.ilha !== null ? pilula.ilha.visualizer : null
            x: pilula.disposicao.x.visualizer || 0
            visible: pilula.comSistema && dados !== null && pilula.itens.indexOf("visualizer") >= 0
            width: barrasDoVisualizador.visible
                ? Math.max(pilula.vagaDeIcone, Math.ceil(barrasDoVisualizador.implicitWidth + Math.round(4 * pilula.aparencia.scale)))
                : pilula.vagaDeIcone
            height: parent.height
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: qsTr("Visualizador de áudio")
            Accessible.onPressAction: pilula.itemClicado("visualizer", meio)

            Loader {
                id: barrasDoVisualizador
                active: visualizador.dados !== null
                rotation: pilula.giro
                anchors.centerIn: parent
                width: item ? item.implicitWidth : 0
                height: item ? item.implicitHeight : 0
                sourceComponent: Barras {
                    dados: visualizador.dados
                    escala: pilula.aparencia.scale
                    // (Nunca fora da pílula.)
                    alturaMaxima: visualizador.height - Math.round(6 * pilula.aparencia.scale)
                    corDosIcones: pilula.aparencia.icon
                    destaque: pilula.aparencia.accentColor
                    capa: pilula.tocando !== null ? pilula.tocando.artUrl : ""
                }
            }
            TapHandler {
                onTapped: pilula.itemClicado("visualizer", visualizador.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "visualizer" : "", visualizador.meio)
            }
        }

        // O botão de claro e escuro (mod: PillGroup::Theme, 106135): um círculo meio cheio que dá
        // meia volta quando o esquema troca (m_themeTurn, 109641 e 112347); o clique troca
        // (118636).
        Item {
            rotation: pilula.giro
            id: tema
            objectName: "tema"
            readonly property string grupo: "theme"
            x: pilula.disposicao.x.theme || 0
            visible: pilula.comSistema && pilula.central !== null && pilula.itens.indexOf("theme") >= 0
            width: pilula.vagaDeIcone
            height: parent.height

            readonly property bool escuro: pilula.central !== null && pilula.central.darkMode
            readonly property string nome: qsTr("Modo claro e escuro")
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: nome
            Accessible.onPressAction: pilula.itemClicado("theme", meio)

            Mola {
                id: giroDoTema
                seconds: 0.5
                damping: bounceDamping
                level: pilula.nivel
                target: tema.escuro ? 1 : 0
                Component.onCompleted: value = target // já no esquema em uso, sem girar
            }
            Icone {
                objectName: "iconeDoTema"
                anchors.centerIn: parent
                rotation: giroDoTema.value * 180
                nome: "light-and-dark"
                cor: pilula.aparencia.icon
                tamanho: pilula.tamanhoDoIcone
            }
            TapHandler {
                onTapped: pilula.itemClicado("theme", tema.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "theme" : "", tema.meio)
            }
        }

        // O botão do microfone (mod: PillGroup::Microphone, 105725): o microfone, riscado quando
        // mudo; o clique e o botão do meio silenciam e reativam (118499 e 117701).
        Item {
            rotation: pilula.giro
            id: microfone
            objectName: "microfone"
            readonly property string grupo: "microphone"
            x: pilula.disposicao.x.microphone || 0
            visible: pilula.comSistema && pilula.som !== null && pilula.itens.indexOf("microphone") >= 0
            width: pilula.vagaDeIcone
            height: parent.height

            readonly property bool mudo: visible && pilula.som.microphoneMuted
            readonly property string nome: qsTr("Microfone")
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: mudo ? qsTr("Microfone: mudo") : nome
            Accessible.onPressAction: pilula.itemClicado("microphone", meio)

            Icone {
                anchors.centerIn: parent
                nome: microfone.mudo ? "microphone-off" : "microphone"
                cor: pilula.aparencia.icon
                tamanho: pilula.tamanhoDoIcone
            }
            TapHandler {
                onTapped: pilula.itemClicado("microphone", microfone.meio)
            }
            TapHandler {
                acceptedButtons: Qt.MiddleButton
                onTapped: pilula.som.toggleMicrophone()
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "microphone" : "", microfone.meio)
            }
        }

        // Volume: o nível e o mudo; o clique abre o painel de som, a roda muda o volume
        // (com Shift, o dispositivo de saída) e o botão do meio silencia.
        Item {
            id: volume
            objectName: "volume"
            readonly property string grupo: "volume"
            x: pilula.disposicao.x.volume || 0
            visible: pilula.comVolume && pilula.som !== null && pilula.som.itemShown
            width: pilula.vagaDeIcone + (porcentagem.visible ? porcentagem.width + 4 : 0)
            height: parent.height

            readonly property string nome: qsTr("Volume")
            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: !visible ? nome : pilula.som.muted ? qsTr("Volume: mudo")
                : qsTr("Volume: %1").arg(pilula.som.percentText)
            Accessible.onPressAction: pilula.itemClicado("volume", meio)

            IconeDeVolume {
                rotation: pilula.giro
                x: Math.round((pilula.vagaDeIcone - width) / 2)
                anchors.verticalCenter: parent.verticalCenter
                nivel: volume.visible ? pilula.som.level : 0
                cor: pilula.aparencia.icon
                tamanho: pilula.tamanhoDoIcone
            }
            // Opção "porcentagem do volume ao lado do ícone".
            Text {
                rotation: pilula.giro
                id: porcentagem
                objectName: "porcentagemDoVolume"
                visible: volume.visible && pilula.som.percentShown
                x: pilula.vagaDeIcone + 4
                width: Math.round(implicitWidth)
                anchors.verticalCenter: parent.verticalCenter
                text: volume.visible ? pilula.som.percentText : ""
                color: pilula.aparencia.glassText
                font.family: pilula.aparencia.textFont || inter.font.family
                font.pixelSize: Math.round(pilula.aparencia.textSize)
                font.weight: Font.DemiBold
            }

            TapHandler {
                onTapped: pilula.itemClicado("volume", volume.meio)
            }
            TapHandler {
                acceptedButtons: Qt.MiddleButton
                onTapped: pilula.som.toggleMute()
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "volume" : "", volume.meio)
            }
            // Com Shift, alguns compositores entregam a roda como horizontal.
            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.NoButton
                onWheel: (roda) => {
                    // Com Shift o volume é quem usa a roda (a saída); a horizontal sem ele rola (mod: 119910).
                    if (roda.angleDelta.y === 0 && !pilula.comShift(roda) && pilula.rolaComRoda(roda, true))
                        return
                    pilula.som.wheel(roda.angleDelta.y !== 0 ? roda.angleDelta.y : roda.angleDelta.x, pilula.comShift(roda))
                }
            }
        }

        Text {
            id: hora
            objectName: "hora"
            readonly property string grupo: "clock"
            x: pilula.disposicao.x.clock || 0
            visible: pilula.comHora
            // A dica: os relógios de outras cidades, só com "Relógios mundiais dentro do relógio" (mod:
            // HasItemTip, 15152, e ItemTip, 110746).
            readonly property string nome: pilula.ilha !== null ? pilula.ilha.worldClocks.clockTip : ""
            // Em pé, uma vaga de 40 com duas linhas, de pé (mod: 105172 e 110004): a hora e,
            // sob ela, o dia e o mês, menores e mais apagados.
            width: pilula.emPe ? Math.round(40 * pilula.aparencia.scale) : Math.round(implicitWidth)
            height: pilula.emPe ? parent.height : implicitHeight
            anchors.verticalCenter: parent.verticalCenter
            color: pilula.emPe ? "transparent" : pilula.aparencia.glassText
            // Fonte do relógio; sem ela, a da ilha; sem nenhuma, a Inter embutida.
            font.family: pilula.aparencia.clockFont || inter.font.family
            font.pixelSize: Math.round(pilula.aparencia.textSize)
            font.weight: Font.DemiBold

            readonly property real meio: pilula.inicioDoConteudo + x + width / 2
            Accessible.role: Accessible.Button
            Accessible.name: qsTr("Calendário")
            Accessible.onPressAction: pilula.itemClicado("clock", meio)
            TapHandler {
                onTapped: pilula.itemClicado("clock", hora.meio)
            }
            HoverHandler {
                onHoveredChanged: pilula.mouseNoItem(hovered ? "clock" : "", hora.meio)
            }
            // Em pé: a hora na metade de cima (2 além do meio) e a data na de baixo.
            Item {
                visible: pilula.emPe
                anchors.centerIn: parent
                width: hora.width
                height: hora.width
                rotation: pilula.giro
                Text {
                    objectName: "textoDaHora"
                    width: parent.width
                    height: parent.height / 2 + Math.round(2 * pilula.aparencia.scale)
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    text: hora.text
                    font: hora.font
                    color: pilula.aparencia.glassText
                }
                Text {
                    objectName: "dataSobAHora"
                    visible: text !== ""
                    y: parent.height / 2
                    width: parent.width
                    height: parent.height / 2
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    text: pilula.dataEmPe
                    color: Qt.alpha(pilula.aparencia.glassText, 0.75)
                    font.family: pilula.aparencia.clockFont || inter.font.family
                    font.pixelSize: Math.round(11.5 * pilula.aparencia.scale)
                }
            }
        }

        Item {
            id: seta
            objectName: "seta"
            x: pilula.disposicao.x.seta || 0
            visible: pilula.comSeta
            width: pilula.vagaDeIcone
            height: pilula.vagaDeIcone
            anchors.verticalCenter: parent.verticalCenter

            Accessible.role: Accessible.Button
            // O nome do ícone: a dica e o nome acessível.
            readonly property string nome: !pilula.setaMantem ? qsTr("Minimizar")
                : pilula.mantida ? qsTr("Parar de manter aberta") : qsTr("Manter aberta")
            Accessible.name: nome
            Accessible.onPressAction: pilula.setaClicada()

            TapHandler {
                onTapped: pilula.setaClicada()
            }

            // A seta aponta para a linha; mantendo aberta, o alfinete (mod: 106366-106375).
            // Em pé, para a lateral (com o conteúdo girado, -180 aponta para a esquerda).
            Icone {
                anchors.centerIn: parent
                rotation: !pilula.emPe ? 0 : pilula.setaMantem ? pilula.giro : pilula.aEsquerda ? -180 : 0
                tamanho: pilula.tamanhoDoIcone
                cor: pilula.aparencia.icon
                nome: !pilula.setaMantem ? "chevron-up" : pilula.mantida ? "unpin" : "pin"
            }
        }
    }

    // Borda: traço interno de 1 px, por cima do preenchimento (mod: 108764-108775).
    Rectangle {
        anchors.fill: parent
        radius: pilula.radius
        color: "transparent"
        border.width: 1
        border.color: pilula.aparencia.edge
        opacity: 1 - pilula.linha
        visible: pilula.comBorda
    }
}
