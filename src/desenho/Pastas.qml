// O painel das pastas e lugares (mod: FoldersPanel, 69308-72351): os fixados na primeira coluna
// e, ao lado, o que há em cada pasta aberta, até três colunas à mostra (as primeiras deslizam
// para fora). Acima, Voltar e a busca na última pasta; em cada pasta, "Abrir no gerenciador de
// arquivos" com o botão da ordem (o menu) e o da direção. Sob o mouse, os botões da linha: o "x"
// e o lápis de um fixado, o alfinete de uma pasta ou lugar, a estrela e as cópias de um arquivo.
// Arrastar um fixado muda a ordem; arrastar um arquivo o leva para outro app (a pergunta vem na
// primeira vez); arquivos de fora soltos numa pasta vão para ela pelo KIO (Ctrl+Z desfaz); a roda
// rola a coluna; o mouse parado num arquivo mostra a miniatura grande. As
// linhas entram subindo uma depois da outra e as colunas deslizam (mod: RowIn e ColumnSlide,
// 70212-70318), no relógio da superfície (avancar), como as outras listas (MovimentoDasLinhas).
import QtQuick
import "gurim.js" as Gurim

Item {
    id: pastas

    // FoldersModel.
    required property QtObject dados
    property color cor: Gurim.sobre(pastas.destaque)
    property color destaque: "#0A85FF"
    property color fundo: "black"
    // A altura que as colunas podem ter, sem as margens (mod: MaxHeight, 32060), e a largura
    // da tela (mod: Layout, 70820: mais estreitas numa tela sem lugar para as três).
    property real alturaMaxima: 500
    property real larguraDaTela: 1920
    property int nivel: 0
    property bool aberto: false
    signal tocado()

    // Gurim OS: textos secundários nunca abaixo de 0,75, para ler com nitidez.
    function tom(a) { return Qt.rgba(cor.r, cor.g, cor.b, a >= 0.4 ? Math.max(a, 0.75) : a) }
    function realce(a) { return Qt.rgba(destaque.r, destaque.g, destaque.b, a) }
    function rgb(c, a) { return Qt.rgba(((c >> 16) & 255) / 255, ((c >> 8) & 255) / 255, (c & 255) / 255, a) }
    function glifo(g) { return g ? g.toString(16).toUpperCase() : "" }

    // Mod: Layout (70814).
    readonly property real linha: 30
    readonly property real vao: 4
    readonly property real largura: Math.max(200, Math.min(360, Math.floor((larguraDaTela - 24 - 16) / 3 - vao)))
    readonly property real passo: largura + vao
    readonly property var colunas: dados.columns
    readonly property int primeira: dados.first
    readonly property real voltar: colunas.length > 1 ? linha : 0
    readonly property int linhasVisiveis: Math.max(4, Math.floor(Math.max(alturaMaxima - voltar, linha * 4) / linha))
    onLinhasVisiveisChanged: dados.setVisibleRows(linhasVisiveis)
    Component.onCompleted: {
        dados.setVisibleRows(linhasVisiveis)
        // As colunas de quando o painel abriu também entram subindo.
        registra()
    }
    readonly property var linhasDoMenu: dados.menuRows()
    readonly property var glifosDoLook: dados.lookGlyphs()
    readonly property var coresDoLook: dados.lookColors()
    readonly property int porLinhaDoLook: Math.max(1, Math.floor(largura / linha))
    readonly property int linhasDeGlifos: Math.ceil(glifosDoLook.length / porLinhaDoLook)
    readonly property int linhasDeCores: Math.ceil((coresDoLook.length + 1) / porLinhaDoLook)
    readonly property int maisLonga: {
        let n = 1
        for (let i = primeira; i < colunas.length; ++i) {
            const c = colunas[i]
            const linhas = c.menu ? linhasDoMenu.length : c.lookPin !== "" ? linhasDeGlifos + linhasDeCores + 2 : c.items.length
            n = Math.max(n, linhas + (i > 0 ? 1 : 0))
        }
        return n
    }
    readonly property int linhas: Math.min(maisLonga, linhasVisiveis)
    readonly property real alturaDasColunas: linhas * linha
    readonly property real direitaDasColunas: Math.max(1, colunas.length - primeira) * passo - vao
    implicitWidth: direitaDasColunas
    implicitHeight: voltar + alturaDasColunas + (dados.asking ? vao + 96 : 0)

    // O relógio das animações: só anda enquanto algo se move (a superfície chama avancar).
    property real agora: 0
    property real ate: 0
    readonly property bool animando: agora < ate || carregando
    readonly property bool carregando: colunas.some(c => c.loading && lendoHa(c) < 0.15)
    // Há quanto tempo a coluna está sendo lida, em segundos.
    function lendoHa(c) { return agora - (inicios[c.serial] ?? agora) + c.loadingSince / 1000 }
    function avancar(segundos) { agora += segundos }
    function anima(segundos) { ate = Math.max(ate, agora + segundos) }
    readonly property bool semAnimacao: nivel === 2
    // Mod: kRowInSeconds, kRowInStep e kRowInCascade (70212-70216).
    property var inicios: ({})
    property var chegadas: ({})
    // Quando cada leva de arquivos soltos apareceu (mod: Dropped::seenAt, 71109).
    property var soltos: ({})
    property real deslizeDe: 0
    property real deslizeEm: -10
    property int primeiraAntes: 0
    property var saindo: null
    property real saindoEm: -10
    property var anteriores: []
    onColunasChanged: registra()
    function registra() {
        for (const c of colunas) {
            if (!(c.serial in inicios)) {
                inicios[c.serial] = agora
                anima(0.18 + 10 * 0.015)
            }
            if (c.arrivalsSerial && !((c.arrivalsSerial + "") in chegadas)) {
                chegadas[c.arrivalsSerial + ""] = agora
                anima(0.18)
            }
            for (const caminho in c.dropped) {
                const s = c.dropped[caminho] + ""
                if (!(s in soltos)) {
                    soltos[s] = agora
                    anima(1.6)
                }
            }
        }
        // Voltar: a última sai esmaecendo onde estava (ou deslizando com as outras).
        if (colunas.length < anteriores.length && aberto) {
            saindo = { coluna: anteriores[anteriores.length - 1], indice: anteriores.length - 1 }
            saindoEm = agora
            anima(0.24)
        }
        anteriores = colunas
        if (primeira !== primeiraAntes) {
            deslizeDe = (primeira - primeiraAntes) * passo
            deslizeEm = agora
            primeiraAntes = primeira
            anima(0.24)
        }
    }
    onAbertoChanged: {
        saindo = null
        anteriores = colunas
        primeiraAntes = primeira
        deslizeEm = -10
    }
    function entrada(c, mostrada, caminho) {
        if (semAnimacao)
            return 1
        let desde = agora - (inicios[c.serial] ?? -10) - Math.min(mostrada, 10) * 0.015
        if (c.arrivalsSerial && c.arrivals.indexOf(caminho) >= 0)
            desde = Math.min(desde, agora - (chegadas[c.arrivalsSerial + ""] ?? -10))
        const t = Math.max(0, Math.min(1, desde / 0.18))
        return 1 - (1 - t) * (1 - t) * (1 - t)
    }
    // Mod: DroppedLit (70380): o arquivo solto acende ao aparecer e apaga em 1,6 s.
    function soltoAceso(c, caminho) {
        const s = c.dropped ? c.dropped[caminho] : undefined
        return s === undefined ? 0 : Math.max(0, 1 - (agora - (soltos[s + ""] ?? agora)) / 1.6)
    }
    readonly property real deslize: {
        if (semAnimacao)
            return 0
        const t = Math.max(0, Math.min(1, (agora - deslizeEm) / 0.24))
        return deslizeDe * (1 - t) * (1 - t) * (1 - t)
    }
    readonly property real saida: semAnimacao || !saindo ? 0 : Math.max(0, 1 - (agora - saindoEm) / 0.24)

    // O que está sob o mouse (mod: HitTest, 70883): {coluna, linha, botao}; linha -2 é o
    // cabeçalho, -10 - k a linha k do menu, -100 - k a célula k do look; coluna -2, Voltar.
    property var sob: ({ coluna: -1, linha: -1, botao: "" })
    function xDa(i) { return (i - primeira) * passo }
    function acerta(x, y) {
        if (voltar > 0 && x >= 0 && x < 120 && y >= 0 && y < voltar)
            return { coluna: -2, linha: -2, botao: "" }
        for (let i = primeira; i < colunas.length; ++i) {
            const esquerda = xDa(i)
            if (x < esquerda || x >= esquerda + largura || y < voltar || y >= voltar + alturaDasColunas)
                continue
            const c = colunas[i]
            const mostrada = Math.floor((y - voltar) / linha)
            const dentro = x - esquerda
            if (c.lookPin !== "") {
                for (let k = 0; k <= glifosDoLook.length + coresDoLook.length + 2; ++k) {
                    const r = celula(k)
                    if (dentro >= r.x && dentro < r.x + r.width && y - voltar >= r.y && y - voltar < r.y + r.height)
                        return { coluna: i, linha: -100 - k, botao: "" }
                }
                return { coluna: -1, linha: -1, botao: "" }
            }
            const cabecalho = i > 0 ? 1 : 0
            if (mostrada < cabecalho)
                return { coluna: i, linha: -2, botao: dentro >= largura - 30 ? "direction" : dentro >= largura - 124 ? "sort" : "" }
            if (c.menu) {
                const k = mostrada - cabecalho
                return k < linhasDoMenu.length && linhasDoMenu[k].part !== "caption" ? { coluna: i, linha: -10 - k, botao: "" }
                                                                                       : { coluna: -1, linha: -1, botao: "" }
            }
            const l = c.top + mostrada - cabecalho
            if (l >= c.items.length)
                return { coluna: -1, linha: -1, botao: "" }
            const item = c.items[l]
            const noFim = dentro >= largura - 28
            const arquivo = item.kind === 0
            let botao = ""
            if (item.pinned && noFim) botao = "remove"
            else if (item.pinned && arquivo && dentro >= largura - 52) botao = "copyPath"
            else if (item.pinned && arquivo && dentro >= largura - 76) botao = "copyFile"
            else if (item.pinned && !arquivo && dentro >= largura - 52) botao = "edit"
            else if ((item.kind === 1 || item.kind === 4) && !item.pinned && dentro >= largura - 50 && !noFim) botao = "pin"
            else if (arquivo && noFim) botao = "copyPath"
            else if (arquivo && dentro >= largura - 52) botao = "copyFile"
            else if (arquivo && !item.pinned && dentro >= largura - 76) botao = "pin"
            return { coluna: i, linha: l, botao: botao }
        }
        return { coluna: -1, linha: -1, botao: "" }
    }
    function igual(a, coluna, linha) { return a.coluna === coluna && a.linha === linha }

    // As células do ícone e da cor de um fixado (mod: LookCell, 70995), contadas do topo da coluna.
    function celula(k) {
        const g = glifosDoLook.length, cores = coresDoLook.length + 1
        let topo = linha
        if (k >= g + cores) {
            topo += (linhasDeGlifos + linhasDeCores + (k - g - cores)) * linha
            return Qt.rect(0, topo, largura, linha)
        }
        let em = k
        if (k >= g) {
            topo += linhasDeGlifos * linha
            em -= g
        }
        return Qt.rect((em % porLinhaDoLook) * linha, topo + Math.floor(em / porLinhaDoLook) * linha, linha, linha)
    }

    // Um fixado arrastado (mod: m_dragRow, m_dropRow, 71072) e um arquivo segurado para sair.
    property int pinoSegurado: -1
    property int pinoSolto: -1
    property bool pinoArrastado: false
    property point pinoDe
    property var arquivoSegurado: null
    property bool saiu: false
    property point arquivoDe
    // Mod: PinShownAt (70060).
    function pinoMostradoEm(l) {
        if (!pinoArrastado || pinoSegurado < 0 || l >= colunas[0].items.length - 2)
            return l
        if (l === pinoSolto)
            return pinoSegurado
        if (pinoSegurado < pinoSolto && l >= pinoSegurado && l < pinoSolto)
            return l + 1
        if (pinoSegurado > pinoSolto && l > pinoSolto && l <= pinoSegurado)
            return l - 1
        return l
    }

    // A miniatura grande do arquivo sob o mouse, depois de meio segundo (mod: FollowPreview, 71133).
    property var previa: null
    Timer {
        id: esperaDaPrevia
        interval: 500
        onTriggered: {
            const item = pastas.itemSob()
            pastas.previa = item && item.kind === 0 && pastas.dados.thumbnails && item.big.toString() !== ""
                ? { coluna: pastas.sob.coluna, linha: pastas.sob.linha, imagem: item.big } : null
        }
    }
    function itemSob() {
        const c = colunas[sob.coluna]
        return c && sob.linha >= 0 ? c.items[sob.linha] : null
    }
    function segue(novo) {
        if (igual(novo, sob.coluna, sob.linha) && novo.botao === sob.botao)
            return
        const outro = !igual(novo, sob.coluna, sob.linha)
        sob = novo
        if (outro) {
            previa = null
            esperaDaPrevia.stop()
            const item = itemSob()
            if (dados.thumbnails && item && item.kind === 0)
                esperaDaPrevia.start()
        }
    }

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }
    component Rotulo: Text {
        color: pastas.cor
        font.family: inter.font.family
        font.pixelSize: 13
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    // Uma linha (mod: drawRow, 71660): o fundo sob o mouse ou aberta, o ícone (miniatura, ícone do
    // tipo ou glifo), o nome, a informação da ordem e a seta de uma pasta.
    component Linha: Item {
        id: l
        property bool aceso: false
        property bool aberta: false
        property int glifo: 0
        property int tinta: -1
        property string icone: ""
        property url miniatura
        property string texto
        property string info
        property bool seta: false
        property real alfa: 1
        property real sobraNoFim: 0
        property real solto: 0
        width: pastas.largura
        height: pastas.linha
        Rectangle {
            LuzDoCartao {}
            anchors.fill: parent
            radius: Gurim.raio(8, width, height)
            color: l.aberta ? pastas.realce(0.2) : pastas.tom(0.09)
            visible: l.aberta || l.aceso
        }
        Rectangle {
            anchors.fill: parent
            radius: Gurim.raio(8, width, height)
            color: pastas.realce(0.35 * l.solto)
            visible: l.solto > 0
        }
        Item {
            width: 30
            height: parent.height
            Image {
                id: miniaturaDaLinha
                anchors.centerIn: parent
                width: 16
                height: 16
                source: l.miniatura
                asynchronous: true
                fillMode: Image.PreserveAspectFit
                sourceSize: Qt.size(32, 32)
                opacity: l.alfa
                visible: source.toString() !== "" && status === Image.Ready
            }
            Image {
                anchors.centerIn: parent
                width: 16
                height: 16
                source: l.icone !== "" ? "image://app/" + l.icone : ""
                sourceSize: Qt.size(32, 32)
                opacity: l.alfa
                visible: l.icone !== "" && !miniaturaDaLinha.visible
            }
            Icone {
                anchors.centerIn: parent
                nome: pastas.glifo(l.glifo)
                cor: l.tinta >= 0 ? pastas.rgb(l.tinta, l.alfa) : pastas.tom(0.85 * l.alfa)
                tamanho: 14
                visible: l.glifo !== 0 && l.icone === "" && !miniaturaDaLinha.visible
            }
        }
        Rotulo {
            x: 32
            width: Math.min(parent.width - (l.seta ? (l.aceso ? 50 : 22) : 8), parent.width - l.sobraNoFim) - x
            height: parent.height
            text: l.texto
            color: pastas.tom(0.92 * l.alfa)
        }
        Icone {
            x: parent.width - (l.aceso ? 50 : 22)
            anchors.verticalCenter: parent.verticalCenter
            nome: "chevron-right"
            cor: pastas.tom(0.45 * l.alfa)
            tamanho: 10
            visible: l.seta
        }
    }
    // Um botão de glifo no fim da linha.
    component BotaoDaLinha: Icone {
        property real direita
        property bool sobEle: false
        property color corPropria: pastas.tom(sobEle ? 0.95 : 0.5)
        x: direita - 24 + (24 - tamanho) / 2
        anchors.verticalCenter: parent.verticalCenter
        cor: corPropria
        tamanho: 10
    }

    // Voltar e a busca (mod: m_back e m_searchBox, 70852-70861).
    Linha {
        objectName: "voltar"
        visible: pastas.voltar > 0
        width: 120
        aceso: pastas.igual(pastas.sob, -2, -2)
        glifo: 0xE72B
        texto: qsTr("Voltar")
        alfa: 0.85
    }
    Rectangle {
        LuzDoCartao {}
        id: caixaDaBusca
        objectName: "caixaDaBusca"
        visible: pastas.dados.searchShown
        x: 120 + 8
        y: 2
        width: pastas.direitaDasColunas - x
        height: pastas.voltar - 4
        radius: Gurim.raio(9, width, height)
        color: pastas.tom(0.07)
        border.width: busca.activeFocus ? 1.5 : 1
        border.color: busca.activeFocus ? pastas.realce(0.9) : pastas.tom(0.12)
        Rotulo {
            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            text: qsTr("Buscar aqui (um nome ou *.pdf)")
            color: pastas.tom(0.4)
            visible: busca.text.length === 0
        }
        TextInput {
            id: busca
            objectName: "busca"
            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            verticalAlignment: TextInput.AlignVCenter
            clip: true
            color: pastas.cor
            selectionColor: pastas.destaque
            font.family: inter.font.family
            font.pixelSize: 13
            maximumLength: 80
            text: pastas.dados.search
            onTextEdited: pastas.dados.search = text
            Accessible.role: Accessible.EditableText
            Accessible.name: qsTr("Buscar aqui (um nome ou *.pdf)")
            // Sem o que desfazer na busca, Ctrl+Z desfaz o último soltar.
            Keys.onPressed: e => {
                if (e.key === Qt.Key_Z && (e.modifiers & Qt.ControlModifier) && !canUndo) {
                    pastas.dados.undo()
                    e.accepted = true
                }
            }
            // Esc limpa a busca antes de fechar o painel (mod: OnKey, 69440).
            Keys.onEscapePressed: event => {
                event.accepted = text.length > 0
                if (event.accepted)
                    pastas.dados.search = ""
            }
        }
    }
    // Com uma pasta aberta, o que se digita vai para a busca, e o Esc a limpa antes de fechar
    // (mod: OnKey e OnChar, 69436-69464); as teclas chegam da superfície (Keys.forwardTo).
    Keys.onPressed: e => {
        // Ctrl+Z desfaz o último soltar (pelo desfazer do KIO, compartilhado com o Dolphin pelo
        // D-Bus, org.kde.kio.FileUndoManager).
        if (e.key === Qt.Key_Z && (e.modifiers & Qt.ControlModifier)) {
            dados.undo()
            e.accepted = true
            return
        }
        if (!dados.searchShown)
            return
        if (e.key === Qt.Key_Escape) {
            e.accepted = dados.search !== ""
            dados.search = ""
        } else if (e.text.length > 0 && e.text >= " " && !(e.modifiers & (Qt.ControlModifier | Qt.AltModifier))) {
            dados.search = (dados.search + e.text).slice(0, 80)
            busca.forceActiveFocus()
            busca.cursorPosition = busca.length
            e.accepted = true
        }
    }
    readonly property bool buscaAMostra: dados.searchShown
    onBuscaAMostraChanged: if (buscaAMostra && aberto) busca.forceActiveFocus()

    // As colunas, deslizando quando uma sai de vista de um lado (mod: Draw, 72191-72239).
    Item {
        id: areaDasColunas
        y: pastas.voltar
        width: pastas.direitaDasColunas
        height: pastas.alturaDasColunas
        clip: pastas.deslize !== 0 || pastas.saida > 0
        Repeater {
            model: pastas.colunas.length
            delegate: Coluna {
                required property int index
                indice: index
                coluna: pastas.colunas[index]
                x: pastas.xDa(index) + pastas.deslize
                visible: index >= pastas.primeira - (pastas.deslize > 0 ? 1 : 0)
            }
        }
        // A coluna que sai (Voltar): esmaecendo onde estava, ou deslizando com as outras.
        Coluna {
            visible: pastas.saida > 0 && pastas.saindo !== null
            indice: -1
            coluna: pastas.saindo ? pastas.saindo.coluna : null
            x: pastas.saindo ? (pastas.deslize !== 0 ? pastas.xDa(pastas.saindo.indice) + pastas.deslize
                                                    : pastas.xDa(pastas.saindo.indice)) : 0
            opacity: pastas.deslize !== 0 ? 1 : pastas.saida
        }
    }

    component Coluna: Item {
        id: col
        property int indice
        property var coluna
        readonly property bool comCabecalho: indice !== 0
        readonly property real alturaUtil: pastas.alturaDasColunas
        width: pastas.largura
        height: alturaUtil
        objectName: "coluna" + indice
        // Uma linha fina entre as colunas.
        Rectangle {
            x: -3
            width: 1
            height: parent.height
            color: pastas.tom(0.1)
            visible: col.indice !== 0
        }
        // Arquivos sobre a pasta da própria coluna: ela contornada (mod 71986-71993).
        Rectangle {
            objectName: "soltarNaColuna" + col.indice
            anchors.fill: parent
            anchors.margins: 1
            radius: Gurim.raio(8, width, height)
            color: "transparent"
            border.width: 1.5
            border.color: pastas.realce(0.9)
            visible: pastas.dados.dropColumn === col.indice && pastas.dados.dropRow === -3
        }
        // O ícone e a cor de um fixado (mod 71782-71852).
        Item {
            anchors.fill: parent
            visible: col.coluna !== null && col.coluna.lookPin !== ""
            readonly property var look: col.coluna && col.coluna.lookPin !== "" ? pastas.dados.lookOf(col.coluna.lookPin) : ({ glyph: 0, color: -1 })
            id: look
            Linha {
                glifo: 0xE790
                texto: qsTr("Ícone e cor")
                alfa: 0.75
            }
            Repeater {
                model: col.coluna && col.coluna.lookPin !== "" ? pastas.glifosDoLook.length + pastas.coresDoLook.length + 3 : 0
                delegate: Item {
                    id: cel
                    required property int index
                    readonly property rect r: pastas.celula(index)
                    readonly property int g: pastas.glifosDoLook.length
                    readonly property int nCores: pastas.coresDoLook.length + 1
                    readonly property bool aceso: pastas.igual(pastas.sob, col.indice, -100 - index)
                    readonly property bool escolhido: index < g && pastas.glifosDoLook[index] === look.look.glyph
                    readonly property int corDaCelula: index >= g && index < g + nCores - 1 ? pastas.coresDoLook[index - g]
                        : index === g + nCores - 1 && look.look.color >= 0 && pastas.coresDoLook.indexOf(look.look.color) < 0 ? look.look.color : -1
                    objectName: "celula" + index
                    x: r.x
                    y: r.y
                    width: r.width
                    height: r.height
                    visible: r.y + r.height <= col.alturaUtil + 0.5
                    Linha {
                        visible: cel.index >= cel.g + cel.nCores
                        width: parent.width
                        aceso: cel.aceso
                        glifo: cel.index === cel.g + cel.nCores + 1 ? 0xE73E : 0xE7A7
                        texto: cel.index === cel.g + cel.nCores + 1 ? qsTr("Aplicar") : qsTr("Restaurar padrão")
                        alfa: 0.85
                    }
                    Rectangle {
                        LuzDoCartao {}
                        visible: cel.index < cel.g + cel.nCores && (cel.escolhido || cel.aceso)
                        anchors.fill: parent
                        anchors.margins: 2
                        radius: Gurim.raio(8, width, height)
                        color: cel.escolhido ? pastas.realce(0.25) : pastas.tom(0.09)
                    }
                    Icone {
                        visible: cel.index < cel.g
                        anchors.centerIn: parent
                        nome: cel.index < cel.g ? pastas.glifo(pastas.glifosDoLook[cel.index]) : ""
                        cor: look.look.color >= 0 ? pastas.rgb(look.look.color, 1) : pastas.tom(0.85)
                        tamanho: 14
                    }
                    Rectangle {
                        visible: cel.index >= cel.g && cel.index < cel.g + cel.nCores && cel.corDaCelula >= 0
                        anchors.centerIn: parent
                        width: 16
                        height: 16
                        radius: Gurim.raio(8, width, height)
                        color: pastas.rgb(cel.corDaCelula, 1)
                    }
                    // Qualquer outra cor: a paleta.
                    Icone {
                        visible: cel.index === cel.g + cel.nCores - 1 && cel.corDaCelula < 0
                        anchors.centerIn: parent
                        nome: "E790"
                        cor: pastas.tom(0.7)
                        tamanho: 10
                    }
                    Rectangle {
                        visible: cel.index >= cel.g && cel.index < cel.g + cel.nCores && cel.corDaCelula >= 0
                                 && cel.corDaCelula === look.look.color
                        anchors.centerIn: parent
                        width: 22
                        height: 22
                        radius: Gurim.raio(11, width, height)
                        color: "transparent"
                        border.width: 1.5
                        border.color: pastas.tom(0.9)
                    }
                }
            }
        }
        // "Abrir no gerenciador de arquivos", a ordem e a direção (mod 71854-71928).
        Linha {
            id: cabecalho
            objectName: "abrirNoGerenciador" + col.indice
            visible: col.comCabecalho && col.coluna !== null && col.coluna.lookPin === ""
            aceso: pastas.igual(pastas.sob, col.indice, -2) && pastas.sob.botao === ""
            glifo: 0xE8A7
            texto: qsTr("Abrir no gerenciador de arquivos")
            alfa: 0.75
            sobraNoFim: 124
            Rectangle {
                LuzDoCartao {}
                id: botaoDaOrdem
                objectName: "ordem" + col.indice
                x: parent.width - 124
                y: 4
                width: 90
                height: parent.height - 8
                radius: height / 2
                readonly property bool aceso: (pastas.igual(pastas.sob, col.indice, -2) && pastas.sob.botao === "sort")
                                              || (col.coluna !== null && col.coluna.menu)
                color: pastas.tom(0.06 + (aceso ? 0.08 : 0))
                readonly property bool filtrado: col.coluna !== null && col.coluna.filter !== 0
                Icone {
                    x: 4 + (18 - tamanho) / 2
                    anchors.verticalCenter: parent.verticalCenter
                    nome: botaoDaOrdem.filtrado ? "filter" : "sort"
                    cor: botaoDaOrdem.filtrado ? Gurim.legivel(pastas.destaque) : pastas.tom(0.7)
                    tamanho: 10
                }
                Rotulo {
                    x: 24
                    width: parent.width - 28
                    height: parent.height
                    text: !col.coluna ? "" : [qsTr("Nome"), qsTr("Data"), qsTr("Tipo"), qsTr("Tamanho")][col.coluna.sort]
                    color: pastas.tom(0.7)
                }
            }
            Rectangle {
                LuzDoCartao {}
                id: direcao
                objectName: "direcao" + col.indice
                x: parent.width - 30
                y: 4
                width: 30
                height: parent.height - 8
                radius: height / 2
                readonly property bool aceso: pastas.igual(pastas.sob, col.indice, -2) && pastas.sob.botao === "direction"
                color: pastas.tom(0.06 + (aceso ? 0.08 : 0))
                Icone {
                    anchors.centerIn: parent
                    nome: col.coluna && col.coluna.descending ? "down" : "up"
                    cor: pastas.tom(0.7)
                    tamanho: 10
                }
            }
        }
        // O menu da ordem: as ordens (a escolhida com a direção), pastas junto e os tipos.
        Repeater {
            model: col.coluna && col.coluna.menu ? pastas.linhasDoMenu : []
            delegate: Item {
                id: m
                required property var modelData
                required property int index
                readonly property bool ordenada: modelData.part === "sort" && col.coluna.sort === modelData.value
                readonly property bool marcada: ordenada || (modelData.part === "mixed" && col.coluna.mixed)
                                                || (modelData.part === "filter" && col.coluna.filter === modelData.value)
                y: (index + 1) * pastas.linha
                width: pastas.largura
                height: pastas.linha
                visible: y + height <= col.alturaUtil + 0.5
                objectName: "menu" + col.indice + "_" + index
                Rotulo {
                    visible: m.modelData.part === "caption"
                    x: 10
                    height: parent.height
                    text: m.modelData.text
                    color: pastas.tom(0.5)
                }
                Linha {
                    visible: m.modelData.part !== "caption"
                    aceso: pastas.igual(pastas.sob, col.indice, -10 - m.index)
                    glifo: m.marcada ? 0xE73E : 0
                    texto: m.modelData.text
                    sobraNoFim: m.ordenada ? 30 : 0
                    Icone {
                        visible: m.ordenada
                        x: parent.width - 28 + 7
                        anchors.verticalCenter: parent.verticalCenter
                        nome: col.coluna && col.coluna.descending ? "down" : "up"
                        cor: pastas.tom(0.6)
                        tamanho: 10
                    }
                }
            }
        }
        // Lendo (só uma pasta que demora: kReadingDelay, 70218), vazia ou nada encontrado.
        Rotulo {
            objectName: "aviso" + col.indice
            x: 30
            y: col.comCabecalho ? pastas.linha : 0
            width: parent.width - x
            height: pastas.linha
            visible: col.coluna !== null && col.coluna.lookPin === "" && !col.coluna.menu && col.indice !== 0
                     && (col.coluna.loading ? pastas.lendoHa(col.coluna) >= 0.15 : col.coluna.items.length === 0)
            text: !col.coluna ? "" : col.coluna.loading ? qsTr("Lendo…") : col.coluna.empty ? qsTr("Vazia") : qsTr("Nada encontrado")
            color: pastas.tom(0.5)
        }
        // As linhas (mod 72017-72189).
        Repeater {
            model: col.coluna && col.coluna.lookPin === "" && !col.coluna.menu && !col.coluna.loading
                   ? Math.max(0, Math.min(col.coluna.items.length - col.coluna.top,
                                          Math.floor(col.alturaUtil / pastas.linha) - (col.comCabecalho ? 1 : 0))) : 0
            delegate: Item {
                id: r
                required property int index
                readonly property int linhaNaColuna: col.coluna.top + index
                readonly property int fonte: col.indice === 0 ? pastas.pinoMostradoEm(linhaNaColuna) : linhaNaColuna
                readonly property var item: col.coluna.items[fonte]
                readonly property real entra: col.indice < 0 ? 1 : pastas.entrada(col.coluna, index, item.path)
                readonly property bool segurado: col.indice === 0 && pastas.pinoArrastado && linhaNaColuna === pastas.pinoSolto
                // Arquivos sobre ela: acesa também, sem os botões (mod 72030-72035).
                readonly property bool sobArquivos: col.indice >= 0 && pastas.dados.dropColumn === col.indice && pastas.dados.dropRow === linhaNaColuna
                readonly property bool aceso: segurado || sobArquivos || (!pastas.pinoArrastado && pastas.igual(pastas.sob, col.indice, linhaNaColuna))
                readonly property bool botoes: aceso && !pastas.pinoArrastado && pastas.dados.dropColumn < 0
                readonly property bool arquivo: item.kind === 0
                readonly property bool comInfo: item.info !== ""
                readonly property bool seta: item.navigable && !(botoes && item.pinned) && (!comInfo || aceso)
                readonly property bool copias: botoes && arquivo
                readonly property real direitaDaInfo: width - (seta ? 50 : copias ? 80 : 8)
                readonly property real esquerdaDaInfo: direitaDaInfo - (col.coluna.sort === 2 ? 130 : 112)
                objectName: "linha" + col.indice + "_" + linhaNaColuna
                y: ((col.comCabecalho ? 1 : 0) + index) * pastas.linha + (1 - entra) * 6
                width: pastas.largura
                height: pastas.linha
                Linha {
                    aceso: r.aceso
                    aberta: col.coluna.opened === r.fonte
                    glifo: r.item.glyph
                    tinta: r.item.color
                    icone: r.item.icon
                    miniatura: r.item.thumb
                    texto: r.item.name
                    seta: r.seta
                    alfa: r.entra
                    solto: col.indice < 0 ? 0 : pastas.soltoAceso(col.coluna, r.item.path)
                    sobraNoFim: r.comInfo ? parent.width - r.esquerdaDaInfo + 4 : r.copias ? 80
                        : r.botoes && r.item.pinned ? 56 : r.botoes && r.item.kind === 4 ? 50 : 0
                }
                Rotulo {
                    visible: r.comInfo
                    x: r.esquerdaDaInfo
                    width: r.direitaDaInfo - x
                    height: parent.height
                    horizontalAlignment: Text.AlignRight
                    font.pixelSize: 12
                    text: r.item.info
                    color: pastas.tom(0.5 * r.entra)
                }
                // Um fixado: o "x" e o lápis (um favorito, as cópias); uma pasta ou um lugar: o
                // alfinete; um arquivo: a estrela e as cópias (mod 72136-72187).
                BotaoDaLinha {
                    objectName: "tirar" + col.indice + "_" + r.linhaNaColuna
                    visible: r.botoes && r.item.pinned
                    direita: r.width - 4
                    nome: "close"
                    sobEle: pastas.sob.botao === "remove"
                    corPropria: sobEle ? Gurim.legivel(Qt.rgba(1, 0.36, 0.3, 1)) : pastas.tom(0.55)
                }
                BotaoDaLinha {
                    visible: r.botoes && r.item.pinned && !r.arquivo
                    direita: r.width - 28
                    nome: "edit"
                    sobEle: pastas.sob.botao === "edit"
                    corPropria: pastas.tom(sobEle ? 0.95 : 0.55)
                }
                BotaoDaLinha {
                    objectName: "fixar" + col.indice + "_" + r.linhaNaColuna
                    visible: r.botoes && !r.item.pinned && (r.item.kind === 1 || r.item.kind === 4)
                    direita: r.width - 26
                    nome: "pin"
                    sobEle: pastas.sob.botao === "pin"
                    corPropria: r.item.pinnedHere ? pastas.realce(0.9) : pastas.tom(sobEle ? 0.95 : 0.5)
                }
                BotaoDaLinha {
                    objectName: "estrela" + col.indice + "_" + r.linhaNaColuna
                    visible: r.copias && !r.item.pinned
                    direita: r.width - 52
                    nome: r.item.favorite ? "favorite-star-fill" : "favorite-star"
                    sobEle: pastas.sob.botao === "pin"
                    corPropria: r.item.favorite ? pastas.realce(0.95) : pastas.tom(sobEle ? 0.95 : 0.5)
                }
                Repeater {
                    model: r.copias ? 2 : 0
                    delegate: BotaoDaLinha {
                        required property int index
                        readonly property string tipo: index === 0 ? "copyFile" : "copyPath"
                        readonly property bool feito: pastas.dados.copiedButton === tipo && pastas.dados.copiedPath === r.item.path
                        objectName: tipo + col.indice + "_" + r.linhaNaColuna
                        direita: (r.item.pinned ? r.width - 28 : r.width - 4) - 24 * (1 - index)
                        nome: feito ? "check" : index === 0 ? "copy" : "link"
                        sobEle: pastas.sob.botao === tipo
                        corPropria: feito ? pastas.realce(0.95) : pastas.tom(sobEle ? 0.95 : 0.5)
                    }
                }
            }
        }
    }

    // Copiados ou movidos? (mod 71709-71754), sob as colunas.
    Item {
        id: pergunta
        objectName: "pergunta"
        visible: pastas.dados.asking
        y: pastas.voltar + pastas.alturaDasColunas + pastas.vao
        width: pastas.direitaDasColunas
        height: 96
        Rectangle {
            LuzDoCartao {}
            anchors.fill: parent
            radius: Gurim.raio(10, width, height)
            color: pastas.tom(0.06)
        }
        Rotulo {
            x: 10
            width: parent.width - 20
            height: 28
            text: qsTr("Arquivos arrastados para fora da ilha são:")
            color: pastas.tom(0.9)
        }
        Repeater {
            model: 2
            delegate: Rectangle {
                required property int index
                objectName: index === 0 ? "copiados" : "movidos"
                readonly property real metade: (pergunta.width - pastas.vao) / 2
                x: index * (metade + pastas.vao)
                y: 30
                width: metade
                height: 30
                radius: Gurim.raio(8, width, height)
                color: pastas.igual(pastas.sob, -3, index + 1) ? pastas.destaque : pastas.realce(0.85)
                Rotulo {
                    anchors.centerIn: parent
                    text: index === 0 ? qsTr("Copiados") : qsTr("Movidos")
                    color: "white"
                    font.weight: Font.DemiBold
                }
            }
        }
        Item {
            objectName: "lembrar"
            y: 64
            width: parent.width
            height: 32
            Rectangle {
                x: 10
                anchors.verticalCenter: parent.verticalCenter
                width: 14
                height: 14
                radius: 3
                color: pastas.dados.askRemember ? pastas.destaque : "transparent"
                border.width: pastas.dados.askRemember ? 0 : 1
                border.color: pastas.tom(0.5)
                Icone {
                    anchors.centerIn: parent
                    visible: pastas.dados.askRemember
                    nome: "check"
                    cor: Gurim.sobre(pastas.destaque)
                    tamanho: 10
                }
            }
            Rotulo {
                x: 32
                width: parent.width - x
                height: parent.height
                text: qsTr("Lembrar minha escolha (fica nas configurações da ilha)")
                color: pastas.tom(pastas.igual(pastas.sob, -3, 3) ? 0.95 : 0.75)
            }
        }
    }

    // A dica da seta da ordem: quem vem primeiro e por quê (mod 72240-72303).
    Rectangle {
        id: dica
        readonly property bool mostrada: pastas.sob.linha === -2 && pastas.sob.botao === "direction" && pastas.deslize === 0
        visible: mostrada
        x: pastas.xDa(pastas.sob.coluna) + pastas.largura - width
        y: pastas.voltar + pastas.linha - 4 + 6
        width: Math.ceil(Math.max(primeiro.implicitWidth, porque.implicitWidth)) + 16
        height: Math.ceil(primeiro.implicitHeight + porque.implicitHeight) + 12
        radius: Gurim.raio(6, width, height)
        color: pastas.fundo
        border.width: 1
        border.color: pastas.tom(0.15)
        Rectangle {
            LuzDoCartao {}
            anchors.fill: parent
            radius: parent.radius
            color: pastas.tom(0.08)
        }
        Rotulo {
            id: primeiro
            x: 8
            y: 6
            text: dica.mostrada ? pastas.dados.orderWay(pastas.sob.coluna) : ""
            color: pastas.tom(0.92)
        }
        Rotulo {
            id: porque
            x: 8
            y: primeiro.y + primeiro.implicitHeight
            text: dica.mostrada ? pastas.dados.orderBy(pastas.sob.coluna) : ""
            color: pastas.tom(0.55)
            font.pixelSize: 12
        }
    }

    // A miniatura grande ao lado da coluna (ou antes dela, sem lugar depois), dentro das colunas
    // (mod 72304-72350).
    Rectangle {
        id: grande
        objectName: "previa"
        readonly property bool mostrada: pastas.previa !== null && pastas.igual(pastas.sob, pastas.previa.coluna, pastas.previa.linha)
                                         && imagemGrande.status === Image.Ready && pastas.pinoSegurado < 0
        visible: mostrada
        readonly property real w: imagemGrande.paintedWidth + 16
        readonly property real h: imagemGrande.paintedHeight + 16
        readonly property real esquerdaDaArea: 0
        readonly property real direitaDaArea: pastas.direitaDasColunas
        readonly property real colunaX: pastas.previa ? pastas.xDa(pastas.previa.coluna) : 0
        readonly property real topoDaLinha: pastas.previa ? pastas.voltar + ((pastas.previa.coluna > 0 ? 1 : 0)
                                                                            + pastas.previa.linha - pastas.colunas[pastas.previa.coluna].top) * pastas.linha : 0
        x: {
            let esquerda = colunaX + pastas.largura + 6
            if (esquerda + w > direitaDaArea)
                esquerda = colunaX - 6 - w
            return Math.max(esquerdaDaArea, Math.min(esquerda, Math.max(esquerdaDaArea, direitaDaArea - w)))
        }
        y: Math.max(pastas.voltar, Math.min(topoDaLinha, Math.max(pastas.voltar, pastas.voltar + pastas.alturaDasColunas - h)))
        width: w
        height: h
        radius: Gurim.raio(10, width, height)
        color: pastas.fundo
        border.width: 1
        border.color: pastas.tom(0.15)
        Image {
            id: imagemGrande
            // No máximo 200, sem aumentar uma pequena (mod 72318).
            x: 8
            y: 8
            source: pastas.previa ? pastas.previa.imagem : ""
            asynchronous: true
            sourceSize: Qt.size(200, 200)
        }
    }

    // O mouse: o que está sob ele, os cliques, os arrastos e a roda (mod: OnMouseDown,
    // OnMouseMove, OnMouseUp e OnWheel, 69391-69688 e 71330).
    function acertaNaPergunta(x, y) {
        const topo = voltar + alturaDasColunas + vao
        if (!dados.asking || y < topo)
            return null
        const metade = (direitaDasColunas - vao) / 2
        if (y >= topo + 30 && y < topo + 60)
            return { coluna: -3, linha: x < metade ? 1 : x >= metade + vao ? 2 : 0, botao: "" }
        if (y >= topo + 64 && y < topo + 96)
            return { coluna: -3, linha: 3, botao: "" }
        return { coluna: -3, linha: 0, botao: "" }
    }
    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton
        // Um clique na busca vai para ela.
        propagateComposedEvents: true
        function sobEm(x, y) { return pastas.acertaNaPergunta(x, y) ?? pastas.acerta(x, y) }
        onPositionChanged: m => {
            if (pastas.arquivoSegurado) {
                if (Math.abs(m.x - pastas.arquivoDe.x) < 6 && Math.abs(m.y - pastas.arquivoDe.y) < 6)
                    return
                const s = pastas.arquivoSegurado
                pastas.arquivoSegurado = null
                pastas.saiu = true
                pastas.dados.startDrag(s.coluna, s.linha)
                return
            }
            if (pastas.pinoSegurado >= 0) {
                if (!pastas.pinoArrastado && Math.abs(m.y - pastas.pinoDe.y) < 5)
                    return
                pastas.pinoArrastado = true
                const c = pastas.colunas[0]
                const l = c.top + Math.floor((m.y - pastas.voltar) / pastas.linha)
                pastas.pinoSolto = Math.max(0, Math.min(l, c.items.length - 3))
                return
            }
            pastas.segue(sobEm(m.x, m.y))
        }
        onExited: pastas.segue({ coluna: -1, linha: -1, botao: "" })
        onPressed: m => {
            pastas.tocado()
            pastas.saiu = false
            if (caixaDaBusca.visible && m.x >= caixaDaBusca.x && m.y < pastas.voltar) {
                busca.forceActiveFocus()
                m.accepted = false
                return
            }
            const s = pastas.acertaNaPergunta(m.x, m.y) ? null : pastas.acerta(m.x, m.y)
            if (!s || s.linha < 0)
                return
            const item = pastas.colunas[s.coluna].items[s.linha]
            // Um arquivo ou uma pasta segurado numa pasta sai arrastado; um fixado muda de lugar.
            if (s.coluna > 0 && s.botao === "" && (item.kind === 0 || item.kind === 1) && !pastas.dados.asking) {
                pastas.arquivoSegurado = s
                pastas.arquivoDe = Qt.point(m.x, m.y)
            } else if (s.coluna === 0 && item.pinned && s.botao === "") {
                pastas.pinoSegurado = s.linha
                pastas.pinoSolto = s.linha
                pastas.pinoDe = Qt.point(m.x, m.y)
                pastas.pinoArrastado = false
            }
        }
        onReleased: m => {
            pastas.arquivoSegurado = null
            // O arquivo que saiu arrastado não é um clique.
            if (pastas.saiu) {
                pastas.saiu = false
                return
            }
            if (pastas.pinoSegurado >= 0) {
                const de = pastas.pinoSegurado, para = pastas.pinoSolto, arrastado = pastas.pinoArrastado
                pastas.pinoSegurado = -1
                pastas.pinoArrastado = false
                if (arrastado) {
                    pastas.dados.movePin(de, para)
                    return
                }
            }
            pastas.clica(sobEm(m.x, m.y))
        }
        onCanceled: {
            pastas.arquivoSegurado = null
            pastas.saiu = false
            pastas.pinoSegurado = -1
            pastas.pinoArrastado = false
        }
        onWheel: roda => {
            // 3 linhas por dente (mod 69666).
            pastas.restoDaRoda += roda.angleDelta.y
            const passos = Math.trunc(pastas.restoDaRoda / 40)
            pastas.restoDaRoda -= passos * 40
            const s = pastas.acerta(roda.x, Math.max(pastas.voltar, Math.min(roda.y, pastas.voltar + pastas.alturaDasColunas - 1)))
            const i = s.coluna >= 0 ? s.coluna : -1
            if (i >= 0 && passos !== 0)
                pastas.dados.scroll(i, passos, Math.round(pastas.alturaDasColunas / pastas.linha) - (i > 0 ? 1 : 0))
        }
    }
    property int restoDaRoda: 0

    // Arquivos arrastados sobre o painel (mod: DragOverAt, DragGone e DropAt, 69498-69590): a
    // coluna e a linha sob eles (o cabeçalho e o fundo da coluna: a pasta dela); a pasta que os
    // receberia acende, e, soltos, vão para ela.
    function soltaEm(x, y) {
        for (let i = primeira; i < colunas.length; ++i) {
            const esquerda = xDa(i)
            if (x < esquerda || x >= esquerda + largura || y < voltar || y >= voltar + alturaDasColunas)
                continue
            const mostrada = Math.floor((y - voltar) / linha), cabecalho = i > 0 ? 1 : 0
            return { coluna: i, linha: mostrada < cabecalho ? -1 : colunas[i].top + mostrada - cabecalho }
        }
        return { coluna: -1, linha: -1 }
    }
    DropArea {
        objectName: "soltar"
        anchors.fill: parent
        keys: ["text/uri-list"]
        function confere(drag) {
            const s = pastas.soltaEm(drag.x, drag.y)
            pastas.segue({ coluna: -1, linha: -1, botao: "" })
            const acao = pastas.dados.filesOver(s.coluna, s.linha, drag.urls, drag.supportedActions)
            if (acao)
                drag.accept(acao)
            else
                drag.accepted = false
        }
        // A chegada é sempre aceita, para os movimentos seguintes chegarem aqui.
        onEntered: drag => {
            confere(drag)
            drag.accepted = true
        }
        onPositionChanged: drag => confere(drag)
        onExited: pastas.dados.filesGone()
        // Quem move é o KIO: a fonte ouve "copiado", para nunca apagar o original por conta
        // própria (como o "optimized move" do Windows, mod 69564-69566).
        onDropped: drop => {
            const acao = pastas.dados.dropFiles(drop.urls, drop.supportedActions)
            if (acao)
                drop.accept(Qt.CopyAction)
            else
                drop.accepted = false
        }
    }

    function clica(s) {
        if (s.coluna === -3) {
            if (s.linha === 3)
                dados.toggleRemember()
            else if (s.linha === 1 || s.linha === 2)
                dados.answer(s.linha)
            return
        }
        // Um menu aberto: o clique fora só o fecha (mod 71395).
        const noMenu = s.linha <= -10 && s.linha > -100
        if (!noMenu && !(s.linha === -2 && s.botao === "sort") && colunas.some(c => c.menu)) {
            dados.closeMenus()
            return
        }
        if (s.coluna === -2) {
            dados.back()
            return
        }
        if (s.coluna < 0)
            return
        if (s.linha === -2 && s.botao === "sort")
            dados.toggleMenu(s.coluna)
        else if (s.linha === -2 && s.botao === "direction")
            dados.switchDirection(s.coluna)
        else if (noMenu)
            dados.chooseMenu(s.coluna, -10 - s.linha)
        else if (s.linha <= -100)
            clicaNoLook(s.coluna, -100 - s.linha)
        else
            dados.activate(s.coluna, s.linha, s.botao)
    }
    // Mod 71481-71505: um ícone ou cor (de novo: o de sempre), outra cor (o seletor), padrão ou fechar.
    function clicaNoLook(coluna, k) {
        const pino = colunas[coluna].lookPin
        const g = glifosDoLook.length, nCores = coresDoLook.length + 1
        if (k === g + nCores + 1) {
            dados.closeLook()
            return
        }
        const atual = dados.lookOf(pino)
        let glyph = atual.glyph, color = atual.color
        if (k < g) {
            glyph = glifosDoLook[k] === glyph ? 0 : glifosDoLook[k]
        } else if (k < g + nCores - 1) {
            const escolhida = coresDoLook[k - g]
            color = escolhida === color ? -1 : escolhida
        } else if (k === g + nCores - 1) {
            dados.pickColor(pino, color >= 0 ? rgb(color, 1) : destaque)
            return
        } else {
            glyph = 0
            color = -1
        }
        dados.setLook(pino, glyph, color)
    }
}
