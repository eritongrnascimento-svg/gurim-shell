// A janela de Configurações, desenhada a partir do catálogo de opções: as abas na
// barra lateral, a busca, e um cartão por linha da aba (ou da busca). Nada aqui é
// escrito por opção: abas, rótulos, cartões e controles vêm de `catalogo`.
// Disposição de ControlPanel::LayoutSettingsWindow no mod (linha 82189) e medidas da
// seção "Configurações" da especificação.
import QtQuick
import "ajuste.js" as Ajuste
import "gurim.js" as Gurim

Item {
    id: configuracoes

    required property QtObject catalogo // OptionsCatalog
    // A ilha (IslandModel), para a prévia no topo das abas.
    property QtObject ilha: null
    // Os perfis e o backup (Profiles); sem eles, o cartão de perfis fica vazio.
    property QtObject perfis: null
    // As telas e as ilhas nelas (Monitors); sem elas, o cartão da aba Monitores fica vazio.
    property QtObject monitores: null
    // A aba Logs (Logs): o texto, Copiar e Salvar.
    property QtObject registros: null

    // Os seletores (pasta, imagem, cor, backup, logs) só abrem por um clique; os testes os desligam.
    property bool comDialogos: true
    signal dialogoPedido(string tipo, string icone)
    function dialogo(tipo, icone) {
        dialogoPedido(tipo, icone)
        if (tipo === "link") {
            // O aplicativo o abre no navegador, fora do serviço da ilha (issue 108).
            if (ilha)
                ilha.openLink(icone)
            return
        }
        if (!comDialogos)
            return
        dialogos.active = true
        dialogos.item.registros = configuracoes.registros
        dialogos.item.perfis = configuracoes.perfis
        dialogos.item.catalogo = configuracoes.catalogo
        dialogos.item.abre(tipo, icone)
    }
    Loader {
        id: dialogos
        active: false
        source: "Dialogos.qml"
    }
    // Os botões da linha "Sua pasta": escolher, abrir, salvar os ícones (mod: 90032-90055).
    Connections {
        target: configuracoes.catalogo
        function onActionRequested(id, valor) {
            // Backup: exportar e importar pedem o arquivo; Redefinir, dois cliques.
            if (id === "choice:Backup" && configuracoes.perfis) {
                if (valor === 2)
                    configuracoes.perfis.askReset()
                else
                    configuracoes.dialogo(valor === 0 ? "exportar" : "importar", "")
                return
            }
            // Fundo, Texto e Ícones: o seletor de cada cor própria (mod: 90007-90008).
            if (id === "choice:Colors") {
                configuracoes.dialogo("corPropria", String(valor))
                return
            }
            // A cor própria da letra (mod: 90116-90122).
            if (id === "choice:LyricsColor") {
                configuracoes.dialogo("corPropria", "letra")
                return
            }
            // A cor própria do visualizador (mod: 90141-90147).
            if (id === "choice:VisualizerColor") {
                configuracoes.dialogo("corPropria", "visualizador")
                return
            }
            // A cor própria do preenchimento da pílula, de cada tipo (mod: 90148-90158).
            if (id === "choice:FillColor" || id === "choice:FillCopyColor" || id === "choice:FillChargeColor") {
                configuracoes.dialogo("corPropria", id === "choice:FillColor" ? "preenchimento0"
                    : id === "choice:FillCopyColor" ? "preenchimento1" : "preenchimento2")
                return
            }
            if (id !== "choice:IconFolder")
                return
            if (valor === 0)
                configuracoes.dialogo("pasta", "")
            else if (valor === 1)
                icones.openFolder()
            else
                icones.saveIcons()
        }
    }

    // Barra lateral: 21% da janela, entre 240 e 320; abaixo de 900, coluna de 60.
    readonly property bool estreita: width < 900
    readonly property int larguraDaBarra: estreita
        ? 60 : Math.max(240, Math.min(320, Math.round(width * 0.21)))
    readonly property int margemDaPagina: 16
    readonly property int esquerdaDaPagina: larguraDaBarra + (estreita ? 8 : 12)
    readonly property int direitaDaPagina: width - Math.round(margemDaPagina * 1.5)
    readonly property int larguraDoCartao:
        Math.max(200, Math.min(direitaDaPagina - esquerdaDaPagina, 1500))
    // Duas colunas só com espaço para elas (mod, 82322): cartões de 1000 ou mais.
    readonly property bool emPares: larguraDoCartao >= 1000
    readonly property int metade: Math.floor((larguraDoCartao - 8) / 2)

    readonly property var abas: catalogo.tabs
    readonly property var formasDoVidro: ilha
        ? [{x: 0, y: 0, largura: width, altura: height, raio: 0, ombro: -1,
            esquerda: false, direita: false, opacidade: 1}] : []
    property int abaAtual: 0
    readonly property string busca: campo.texto.trim()
    readonly property var linhasDoCatalogo: {
        if (abas.length === 0)
            return []
        var aba = abas[Math.min(abaAtual, abas.length - 1)].id
        if (busca.length > 0)
            return catalogo.rows(aba, busca)
        // O texto do assistente e as notas das novidades mudam com as escolhas.
        if (aba === "Setup" || aba === "WhatsNew")
            catalogo.revision
        return aba === "Setup" ? catalogo.setupRows(passo) : catalogo.rows(aba, "")
    }

    // O Assistente de configuração (mod: PressSetupButton, 86435): o passo aberto, de 0 a 5.
    // Abrir a aba começa do primeiro passo, com os valores de agora guardados para o Cancelar.
    property int passo: 0
    onIdDaAbaChanged: if (idDaAba === "Setup") {
        passo = 0
        catalogo.startSetup()
    }
    // 0: Pular ou Cancelar, que voltam o que havia; 1: Voltar; 2: Iniciar, Avançar ou Concluir.
    function botaoDoAssistente(botao) {
        if (botao === 1) {
            passo = Math.max(0, passo - 1)
            return
        }
        if (botao === 2 && passo < 5) {
            passo++
            return
        }
        catalogo.finishSetup(botao === 0)
        abreAba("General")
    }
    function abreAba(id) {
        campo.texto = ""
        for (var i = 0; i < abas.length; i++)
            if (abas[i].id === id)
                abaAtual = i
    }

    // O arranjo: cada elemento é um rótulo de seção ou uma linha com um ou dois cartões.
    property var linhas: []
    property string assinatura: "?"

    // A aba aberta continua a mesma quando Monitores entra ou sai da lista.
    property string idDaAba: abas.length > 0 ? abas[0].id : ""
    onAbaAtualChanged: if (abas[abaAtual]) idDaAba = abas[abaAtual].id
    onAbasChanged: {
        for (var i = 0; i < abas.length; i++) {
            if (abas[i].id === idDaAba) {
                abaAtual = i
                return
            }
        }
        abaAtual = 0
    }
    onLinhasDoCatalogoChanged: arranja()
    onEmParesChanged: arranja()
    onMetadeChanged: arranja()
    Component.onCompleted: arranja()

    // Com quem a linha divide a largura (mod: LineShare, 82442): 1, chave ao lado de
    // chave; 2, controle deslizante ou escolha de uma linha só ao lado de outro; 0, sozinha.
    function parte(linha) {
        if (linha.control === "toggle")
            return 1
        if (linha.control === "slider")
            return 2
        if (linha.kind !== "choice" || linha.control !== "segmented")
            return 0
        var maisLargo = 0
        for (var i = 0; i < linha.options.length; i++)
            maisLargo = Math.max(maisLargo, medida.advanceWidth(linha.options[i].text))
        return Ajuste.reparte(maisLargo, linha.options.length, metade - 24).linhas === 1 ? 2 : 0
    }

    function arranja() {
        var novas = [], espera = null, parteDaEspera = 0
        function solta() {
            if (espera)
                novas.push({itens: [espera], parte: 0})
            espera = null
        }
        for (var i = 0; i < linhasDoCatalogo.length; i++) {
            var linha = linhasDoCatalogo[i]
            if (linha.kind === "label") {
                solta()
                novas.push({rotulo: linha.name, itens: []})
                continue
            }
            var p = emPares ? parte(linha) : 0
            if (p && espera && p === parteDaEspera) {
                novas.push({itens: [espera, linha], parte: p})
                espera = null
                continue
            }
            solta()
            if (p) {
                espera = linha
                parteDaEspera = p
            } else {
                novas.push({itens: [linha], parte: 0})
            }
        }
        solta()
        // Só refaz os cartões quando o arranjo muda, não a cada pixel de largura.
        // O nome e a descrição entram: o assistente troca o texto do mesmo cartão a cada passo.
        var nova = JSON.stringify(novas.map(n => n.rotulo || n.itens.map(l => [l.id, l.name, l.description])))
        if (nova !== assinatura) {
            assinatura = nova
            quadro.fecha()
            linhas = novas
            pagina.contentY = 0
        }
    }

    Texto { id: modeloDeTexto; visible: false }
    FontMetrics { id: medida; font: modeloDeTexto.font }

    // Gurim OS: o fundo no "vidro fino" da Skill: uma tinta só, uniforme, sem a luz nem a borda
    // brilhante do Liquid Glass. A moldura e os cantos são da decoração da janela: o conteúdo vai
    // reto até ela, para a barra de título e o corpo parecerem uma peça só.
    Rectangle {
        objectName: "fundoDasConfiguracoes"
        anchors.fill: parent
        color: configuracoes.ilha ? Qt.alpha(configuracoes.ilha.look.panelTint, 0.92) : "#0E0E0E"
    }

    BarraLateral {
        id: barraLateral
        objectName: "barraLateral"
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: configuracoes.larguraDaBarra
        topo: configuracoes.estreita ? 16 : 16 + 32 + 14
        abas: configuracoes.abas
        atual: configuracoes.busca.length > 0 ? -1 : configuracoes.abaAtual
        onEscolhida: indice => {
            campo.texto = ""
            configuracoes.abaAtual = indice
        }
    }

    // Na barra lateral; com a janela estreita, no topo da página.
    CampoDeBusca {
        id: campo
        objectName: "busca"
        x: configuracoes.estreita ? configuracoes.esquerdaDaPagina : 16
        y: 16
        width: configuracoes.estreita
            ? configuracoes.direitaDaPagina - configuracoes.esquerdaDaPagina
            : configuracoes.larguraDaBarra - 16 - 8
    }

    Texto {
        id: titulo
        objectName: "titulo"
        x: configuracoes.esquerdaDaPagina
        y: configuracoes.estreita ? 16 + 32 + 12 : 16
        width: configuracoes.larguraDoCartao
        height: 40
        verticalAlignment: Text.AlignVCenter
        text: configuracoes.busca.length > 0 ? qsTr("Busca")
            : (configuracoes.abas[configuracoes.abaAtual] || {title: ""}).title
        font.pixelSize: 24
        font.weight: Font.DemiBold
    }

    // Gurim OS: "Restaurar padrões…", no fim da linha do título.
    Botao {
        objectName: "botaoRestaurar"
        anchors.verticalCenter: titulo.verticalCenter
        x: configuracoes.direitaDaPagina - width
        width: 170
        visible: configuracoes.busca.length === 0
        texto: qsTr("Restaurar padrões…")
        onAcionado: {
            restaurarPadroes.abaAberta = configuracoes.idDaAba
            restaurarPadroes.abre()
        }
    }

    Texto {
        objectName: "nadaEncontrado"
        x: configuracoes.esquerdaDaPagina
        y: titulo.y + titulo.height + 10
        visible: configuracoes.linhas.length === 0 && configuracoes.busca.length > 0
        text: qsTr("Nada encontrado")
        opacity: 0.75
    }

    Flickable {
        id: pagina
        objectName: "pagina"
        x: configuracoes.esquerdaDaPagina
        y: titulo.y + titulo.height + 10
        width: configuracoes.width - x
        height: Math.max(0, configuracoes.height - y - 12)
        contentHeight: Math.max(coluna.height, quadro.visible ? quadro.y + quadro.height : 0) + 16
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        Column {
            id: coluna
            width: configuracoes.larguraDoCartao

            Repeater {
                model: configuracoes.linhas

                Item {
                    id: linha

                    required property int index
                    required property var modelData
                    readonly property bool rotulo: modelData.itens.length === 0
                    readonly property real alturaDosCartoes: {
                        var altura = 0
                        for (var i = 0; i < cartoes.count; i++)
                            if (cartoes.itemAt(i))
                                altura = Math.max(altura, cartoes.itemAt(i).implicitHeight)
                        return altura
                    }

                    width: coluna.width
                    // Distância entre cartões 4; um rótulo tem 30, com 14 acima fora do topo.
                    height: rotulo ? (index > 0 ? 14 : 0) + 30 : alturaDosCartoes + 4

                    Texto {
                        visible: linha.rotulo
                        y: linha.index > 0 ? 14 : 0
                        width: parent.width
                        height: 30
                        verticalAlignment: Text.AlignVCenter
                        text: linha.modelData.rotulo || ""
                        font.weight: Font.DemiBold
                        opacity: 0.8
                        Accessible.role: Accessible.Heading
                        Accessible.name: text
                    }

                    Repeater {
                        id: cartoes
                        model: linha.modelData.itens

                        Cartao {
                            id: cartao

                            required property int index
                            required property var modelData

                            dados: modelData
                            catalogo: configuracoes.catalogo
                            ilha: configuracoes.ilha
                            perfis: configuracoes.perfis
                            monitores: configuracoes.monitores
                            registros: configuracoes.registros
                            passo: configuracoes.passo
                            onPedeAssistente: botao => configuracoes.botaoDoAssistente(botao)
                            x: index * (configuracoes.metade + 8)
                            width: linha.modelData.itens.length === 2
                                ? configuracoes.metade : configuracoes.larguraDoCartao
                            // Chave ao lado de chave: as duas com a altura da mais alta.
                            height: linha.modelData.parte === 1
                                ? linha.alturaDosCartoes : implicitHeight
                            onPedeOQuePrecisa: quadro.abre(dados.id, cartao)
                            onPedeDialogo: (tipo, icone) => configuracoes.dialogo(tipo, icone)
                        }
                    }
                }
            }
        }

        // Sob o cartão da opção esmaecida que foi clicada.
        Precisa {
            id: quadro
            objectName: "precisa"

            property string opcao: ""

            function abre(id, cartao) {
                var canto = cartao.mapToItem(pagina.contentItem, 0, 0)
                x = canto.x + 16
                y = canto.y + cartao.height - 6
                width = Math.min(cartao.width - 32, 560)
                var precisa = configuracoes.catalogo.needs(id)
                // O vidro fosco sem o efeito Desfoque: o clique abre a página dos efeitos (mod: 89914).
                if (precisa.page && !precisa.canChange) {
                    configuracoes.catalogo.openSettingsPage(precisa.page)
                    return
                }
                // Esmaecida sem motivo nem mudança (o mod tem casos assim): nada a mostrar.
                if (precisa.title.length === 0 && !precisa.canChange)
                    return
                dados = precisa
                opcao = id
                // Rola o bastante para o quadro aparecer inteiro.
                if (y + height + 16 > pagina.contentY + pagina.height)
                    pagina.contentY = Math.max(0, y + height + 16 - pagina.height)
            }
            function fecha() {
                opcao = ""
            }

            z: 10
            visible: opcao.length > 0
            onSim: {
                configuracoes.catalogo.applyNeeds(opcao)
                fecha()
            }
            onFechar: fecha()
        }
    }

    BarraDeRolagem {
        objectName: "rolagemDaPagina"
        alvo: pagina
        // Na margem direita, entre os cartões e a borda da janela.
        x: configuracoes.direitaDaPagina + Math.max(2, (configuracoes.width - configuracoes.direitaDaPagina - width) / 2)
        y: pagina.y
        height: pagina.height
    }

    RestaurarPadroes {
        id: restaurarPadroes
        objectName: "restaurarPadroes"
        anchors.fill: parent
        catalogo: configuracoes.catalogo
    }
}
