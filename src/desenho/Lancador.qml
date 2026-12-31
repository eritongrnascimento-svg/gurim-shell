// O painel do lançador de apps (mod: LauncherPanel, 68833-69306): a caixa de buscar (com o foco ao
// abrir), e embaixo uma linha por app (o ícone e o nome; a estrela e, nos que têm programa no
// disco, o botão da pasta, sob o mouse; a estrela de um favorito sempre), sob "Favoritos" e
// "Todos os apps" quando nada foi digitado. As setas escolhem (acesa; o mouse também), Page Up e
// Page Down uma página, Home e End a primeira e a última, Enter ou o clique abre e o painel
// fecha. A lista rola com a roda, devagar, com a barra fina à direita e o esmaecer nas pontas.
// Medidas do mod (Layout, 69111-69158) a partir da margem de 12, que é a do painel aqui
// (kLauncherWidth 360 menos as duas margens); só as linhas à vista existem.
import QtQuick
import QtQuick.Effects
import Ilha
import "gurim.js" as Gurim

Item {
    id: lancador
    objectName: "painelDoLancador"

    // LauncherModel.
    required property QtObject dados
    property color cor: "white"
    property color destaque: "#0A85FF"
    // A altura que o painel pode ter, sem as margens (mod: ListMaxHeight, 51235).
    property real alturaMaxima: 500
    // O nível das animações (molas::Level).
    property int nivel: 0
    // O painel aberto: a busca com o foco (mod: OnOpen, 68848).
    property bool aberto: false
    onAbertoChanged: if (aberto) busca.forceActiveFocus()
    Component.onCompleted: if (aberto) busca.forceActiveFocus()
    signal tocado()

    // Gurim OS: textos secundários nunca abaixo de 0,75, para ler com nitidez.
    function tom(a) { return Qt.rgba(cor.r, cor.g, cor.b, a >= 0.4 ? Math.max(a, 0.75) : a) }

    readonly property int largura: 336
    readonly property int margem: 12
    readonly property int alturaDaBusca: 36
    readonly property int alturaDaLinha: 40
    readonly property int alturaDoTitulo: 30
    readonly property int botao: 28
    // A vista da lista: a mesma qualquer coisa que se digite, de 160 até 440 (mod 69151: o que a tela
    // deixa menos a busca, o espaço e a margem de baixo, 56 + 12).
    readonly property real sala: Math.max(160, Math.min(440, alturaMaxima - 44))

    implicitWidth: largura
    implicitHeight: alturaDaBusca + 8 + sala

    // As linhas, o topo de cada uma e a altura da lista toda.
    readonly property var linhas: dados.rows
    readonly property var topos: {
        const t = []
        let y = 0
        for (const l of linhas) {
            t.push(y)
            y += l.header ? alturaDoTitulo : alturaDaLinha
        }
        t.push(y)
        return t
    }
    readonly property real alturaDaLista: topos[topos.length - 1]
    readonly property real fim: Math.max(0, alturaDaLista - sala)
    onFimChanged: if (rolagem.target > fim) rolagem.target = fim
    readonly property real deslocado: Math.max(0, Math.min(rolagem.value, fim))

    // A primeira e a última linha à vista.
    readonly property int primeira: {
        let i = 0
        while (i < linhas.length && topos[i + 1] <= deslocado)
            i++
        return i
    }
    readonly property int ultima: {
        let i = primeira
        while (i < linhas.length && topos[i] < deslocado + sala)
            i++
        return i - 1
    }

    // A rolagem: a roda move o alvo e a mola leva a lista até ele (mod: SmoothScroll, 30381).
    Mola {
        id: rolagem
        level: lancador.nivel
        seconds: 0.32
    }
    // A barra: cheia enquanto rola ou logo depois, e mais larga sob o mouse (mod: DrawScrollBar, 32235).
    Mola {
        id: barra
        level: lancador.nivel
        seconds: 0.3
    }
    Mola {
        id: larga
        level: lancador.nivel >= 1 ? 2 : 0
        seconds: 0.2
        target: sobreABarra.containsMouse || sobreABarra.pressed ? 1 : 0
    }
    // O conteúdo "pulsa" quando a primeira lista chega (mod: PulseContents, 68978).
    Mola {
        id: entrada
        level: lancador.nivel
        seconds: 0.3
        value: 1
        target: 1
    }
    // Onde o mouse estava, na tela, da última vez que escolheu uma linha (ver `toque`).
    property point ondeOMouseEstava: Qt.point(-1, -1)
    property real ultimaRoda: -10000
    readonly property bool recente: Date.now() - ultimaRoda < 800
    property int luzesMexendo: 0
    readonly property bool animando: rolagem.moving || barra.moving || larga.moving || entrada.moving || recente
                                     || luzesMexendo > 0
    function avancar(segundos) {
        rolagem.advance(segundos)
        barra.target = (rolagem.moving || recente) && fim > 0 ? 1 : 0
        barra.advance(segundos)
        larga.advance(segundos)
        entrada.advance(segundos)
        for (let i = 0; i < lista.count; ++i) {
            const l = lista.itemAt(i)
            if (l)
                l.avancar(segundos)
        }
    }
    Connections {
        target: lancador.dados
        // Outra busca, ou o painel abrindo: a lista volta ao começo (mod: Filter(false), 69063).
        function onScrolledToTop() {
            rolagem.value = 0
            rolagem.target = 0
        }
        function onFirstListed() {
            entrada.value = 0
            entrada.target = 1
        }
    }
    // Mod: Select (69101): a linha escolhida à vista, a primeira com o título sobre ela.
    function mostra() {
        for (let i = 0; i < linhas.length; ++i) {
            if (!linhas[i].header && linhas[i].entry === dados.selected) {
                const topo = dados.selected === 0 ? 0 : topos[i]
                const base = topos[i + 1]
                if (topo < rolagem.target)
                    rolagem.target = topo
                else if (base > rolagem.target + sala)
                    rolagem.target = base - sala
                rolagem.target = Math.max(0, Math.min(rolagem.target, fim))
                return
            }
        }
    }
    function escolhe(lugar) {
        if (dados.shownCount === 0)
            return
        dados.select(lugar)
        mostra()
    }

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    // A caixa de buscar (mod: DrawTextBox, 51063).
    Rectangle {
        LuzDoCartao {}
        id: caixa
        objectName: "caixaDoLancador"
        width: lancador.largura
        height: lancador.alturaDaBusca
        radius: Gurim.raio(9, width, height)
        color: lancador.tom(0.07)
        border.width: busca.activeFocus ? 1.5 : 1
        border.color: busca.activeFocus ? Qt.rgba(lancador.destaque.r, lancador.destaque.g, lancador.destaque.b, 0.9)
                                        : lancador.tom(0.12)
        Text {
            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            visible: busca.text.length === 0
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
            font.family: inter.font.family
            font.pixelSize: 13
            text: qsTr("Buscar apps")
            color: lancador.tom(0.4)
        }
        TextInput {
            id: busca
            objectName: "buscaDoLancador"
            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            verticalAlignment: TextInput.AlignVCenter
            clip: true
            color: lancador.cor
            selectionColor: lancador.destaque
            selectByMouse: true
            maximumLength: 80
            font.family: inter.font.family
            font.pixelSize: 13
            text: lancador.dados.query
            onTextEdited: lancador.dados.query = text
            Accessible.role: Accessible.EditableText
            Accessible.name: qsTr("Buscar apps")
            // Mod: OnKey e OnChar (68909-68958).
            Keys.onEscapePressed: event => event.accepted = lancador.dados.escape()
            Keys.onPressed: event => {
                const k = event.key
                const ctrl = (event.modifiers & Qt.ControlModifier) !== 0
                const ultima = lancador.dados.shownCount - 1
                const pagina = lancador.dados.pageRows(lancador.sala, lancador.alturaDaLinha)
                const atual = lancador.dados.selected
                if (k === Qt.Key_Up) lancador.escolhe(atual - 1)
                else if (k === Qt.Key_Down) lancador.escolhe(atual + 1)
                else if (k === Qt.Key_PageUp) lancador.escolhe(atual - pagina)
                else if (k === Qt.Key_PageDown) lancador.escolhe(atual + pagina)
                else if ((k === Qt.Key_Home || k === Qt.Key_End) && lancador.dados.jumpAllowed(ctrl))
                    lancador.escolhe(k === Qt.Key_Home ? 0 : ultima)
                else if (k === Qt.Key_Return || k === Qt.Key_Enter) lancador.dados.openSelected()
                else return
                event.accepted = true
            }
        }
        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.IBeamCursor
            onPressed: mouse => {
                lancador.tocado()
                busca.forceActiveFocus()
                mouse.accepted = false
            }
        }
    }

    // A lista: a viewport vai de borda a borda do painel (a margem inclusive), como a do mod.
    Item {
        id: vista
        objectName: "vistaDoLancador"
        x: -lancador.margem
        y: lancador.alturaDaBusca + 8
        width: lancador.largura + 2 * lancador.margem
        height: lancador.sala
        opacity: entrada.value
        // O esmaecer nas pontas com mais lista além delas (mod: BeginScrollArea, 32100).
        // shortcut: no desenho por software (o dos testes) as pontas ficam cortadas: a máscara pede
        // sombreadores; roteiro manual 62.
        readonly property bool comMascara: GraphicsInfo.api !== GraphicsInfo.Software

        Flickable {
            id: rolante
            objectName: "rolagemDoLancador"
            anchors.fill: parent
            clip: true
            interactive: false
            contentHeight: lancador.alturaDaLista
            contentY: lancador.deslocado
            layer.enabled: vista.comMascara
            layer.effect: MultiEffect {
                maskEnabled: true
                maskSource: mascara
            }

            WheelHandler {
                acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                onWheel: roda => {
                    const passo = roda.pixelDelta.y !== 0 ? roda.pixelDelta.y : roda.angleDelta.y / 120 * 60
                    rolagem.target = Math.max(0, Math.min(rolagem.target - passo, lancador.fim))
                    lancador.ultimaRoda = Date.now()
                }
            }

            Repeater {
                id: lista
                model: Math.max(0, lancador.ultima - lancador.primeira + 1)
                delegate: Item {
                    id: linha
                    required property int index
                    readonly property int lugar: lancador.primeira + index
                    readonly property var dado: lancador.linhas[lugar] || ({header: true, favorites: false})
                    readonly property bool titulo: dado.header === true
                    readonly property bool escolhida: !titulo && dado.entry === lancador.dados.selected
                    // O que está sob o mouse: nada, a linha, a estrela ou a pasta (mod: Hit, 68994).
                    property string parte: ""
                    readonly property bool sobre: !titulo && toque.containsMouse
                    readonly property bool favorito: !titulo && dado.favorite === true
                    readonly property bool comPasta: !titulo && dado.hasFile === true
                    objectName: titulo ? "tituloDoLancador" : "linhaDoLancador:" + dado.id
                    x: lancador.margem
                    y: lancador.topos[lugar]
                    width: lancador.largura
                    height: titulo ? lancador.alturaDoTitulo : lancador.alturaDaLinha
                    Accessible.role: Accessible.Button
                    Accessible.name: titulo ? "" : dado.name
                    Accessible.onPressAction: if (!titulo) lancador.dados.open(dado.entry)

                    function avancar(segundos) {
                        luz.advance(segundos)
                        luzPasta.advance(segundos)
                    }
                    component Luz: Mola {
                        seconds: 0.2
                        level: lancador.nivel >= 1 ? 2 : 0
                        readonly property bool mexendo: moving
                        onMexendoChanged: lancador.luzesMexendo += mexendo ? 1 : -1
                        Component.onDestruction: if (mexendo) lancador.luzesMexendo--
                    }
                    Luz {
                        id: luz
                        target: linha.escolhida ? 1 : 0
                    }
                    Luz {
                        id: luzPasta
                        target: linha.parte === "pasta" ? 1 : 0
                    }

                    // O título da seção (mod 69221).
                    Text {
                        visible: linha.titulo
                        x: 6
                        y: 10
                        width: parent.width - 6
                        height: parent.height - 10
                        elide: Text.ElideRight
                        font.family: inter.font.family
                        font.pixelSize: 11
                        text: linha.dado.favorites ? qsTr("Favoritos") : qsTr("Todos os apps")
                        color: lancador.tom(0.5)
                    }

                    Rectangle {
                        LuzDoCartao {}
                        visible: !linha.titulo && luz.value > 0.01
                        anchors.fill: parent
                        radius: Gurim.raio(10, width, height)
                        color: lancador.tom(0.09 * luz.value)
                    }
                    // O ícone (o da grade até chegar, ou sem ele; mod 69260).
                    Item {
                        visible: !linha.titulo
                        x: 8
                        y: (parent.height - 24) / 2
                        width: 24
                        height: 24
                        Icone {
                            anchors.centerIn: parent
                            visible: icone.status !== Image.Ready
                            nome: "grid-view"
                            cor: lancador.tom(0.35)
                            tamanho: 24
                        }
                        Image {
                            id: icone
                            anchors.fill: parent
                            asynchronous: true
                            fillMode: Image.PreserveAspectFit
                            sourceSize: Qt.size(48, 48)
                            source: !linha.titulo && linha.dado.icon !== "" ? "image://app/" + encodeURIComponent(linha.dado.icon) : ""
                        }
                    }
                    Text {
                        visible: !linha.titulo
                        objectName: "nomeDoApp"
                        x: 8 + 24 + 10
                        y: (parent.height - 19) / 2
                        height: 19
                        width: (linha.sobre && linha.comPasta ? pasta.x : linha.sobre || linha.favorito ? estrela.x
                                                                                                      : parent.width - 4) - 4 - x
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideRight
                        font.family: inter.font.family
                        font.pixelSize: 13
                        text: linha.dado.name || ""
                        color: lancador.tom(0.95)
                    }
                    // A estrela, acesa na cor de destaque enquanto é favorito (mod 69289).
                    Item {
                        id: estrela
                        objectName: "estrela"
                        visible: !linha.titulo && (linha.sobre || linha.favorito)
                        x: parent.width - 6 - lancador.botao
                        y: (parent.height - lancador.botao) / 2
                        width: lancador.botao
                        height: lancador.botao
                        Icone {
                            anchors.centerIn: parent
                            nome: linha.favorito ? "favorite-star-fill" : "favorite-star"
                            cor: linha.favorito ? Qt.rgba(lancador.destaque.r, lancador.destaque.g, lancador.destaque.b, 0.95)
                                                : lancador.tom(linha.parte === "estrela" ? 0.95 : 0.5)
                            tamanho: 16
                        }
                    }
                    // O botão da pasta do programa, só nos que têm um (mod: DrawIconButton, 51159).
                    Item {
                        id: pasta
                        objectName: "pasta"
                        visible: linha.sobre && linha.comPasta
                        x: estrela.x - 2 - lancador.botao
                        y: estrela.y
                        width: lancador.botao
                        height: lancador.botao
                        Rectangle {
                            LuzDoCartao {}
                            anchors.fill: parent
                            radius: width / 2
                            color: lancador.tom(0.1 * luzPasta.value)
                            visible: luzPasta.value > 0.01
                        }
                        Icone {
                            anchors.centerIn: parent
                            nome: "folder-open"
                            cor: lancador.tom(0.45 + 0.5 * luzPasta.value)
                            tamanho: 16
                        }
                    }

                    // O mouse escolhe a linha; o clique abre, ou muda a estrela, ou mostra a pasta
                    // (mod: OnMouseMove e OnMouseUp, 68862-68901).
                    MouseArea {
                        id: toque
                        anchors.fill: parent
                        enabled: !linha.titulo
                        hoverEnabled: true
                        function qual(x) {
                            return x >= estrela.x ? "estrela" : linha.comPasta && x >= pasta.x && x < estrela.x - 2 ? "pasta" : "linha"
                        }
                        // Só o mouse que se mexeu escolhe (mod: OnMouseMove). A lista que rola por baixo do mouse
                        // parado também "entra" nas linhas, e isso tirava a escolha das teclas (End, Home; Qt 6.11).
                        onPositionChanged: mouse => {
                            linha.parte = qual(mouse.x)
                            const onde = toque.mapToGlobal(mouse.x, mouse.y)
                            if (onde.x === lancador.ondeOMouseEstava.x && onde.y === lancador.ondeOMouseEstava.y)
                                return
                            lancador.ondeOMouseEstava = onde
                            lancador.dados.select(linha.dado.entry)
                        }
                        onExited: linha.parte = ""
                        onClicked: mouse => {
                            lancador.tocado()
                            const onde = qual(mouse.x)
                            if (onde === "estrela")
                                lancador.dados.toggleFavorite(linha.dado.id)
                            else if (onde === "pasta")
                                lancador.dados.showFile(linha.dado.entry)
                            else
                                lancador.dados.open(linha.dado.entry)
                        }
                    }
                }
            }
        }

        // Nada para mostrar (mod 69234).
        Text {
            objectName: "semApps"
            visible: lancador.linhas.length === 0
            y: 24
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            font.family: inter.font.family
            font.pixelSize: 11
            text: lancador.dados.loading ? qsTr("Carregando...") : qsTr("Nenhum app encontrado")
            color: lancador.tom(0.45)
        }

        // A máscara do esmaecer: transparente na ponta que ainda tem lista além (mod 32108).
        Item {
            id: mascara
            anchors.fill: parent
            visible: false
            layer.enabled: vista.comMascara
            Rectangle {
                anchors.fill: parent
                readonly property real borda: Math.min(16 / Math.max(vista.height, 1), 0.45)
                gradient: Gradient {
                    GradientStop { position: 0; color: Qt.rgba(1, 1, 1, lancador.deslocado > 0.5 ? 0 : 1) }
                    GradientStop { position: 0.001 + Math.min(16 / Math.max(vista.height, 1), 0.45); color: "white" }
                    GradientStop { position: 0.999 - Math.min(16 / Math.max(vista.height, 1), 0.45); color: "white" }
                    GradientStop { position: 1; color: Qt.rgba(1, 1, 1, lancador.deslocado < lancador.fim - 0.5 ? 0 : 1) }
                }
            }
        }

        // A barra fina à direita (mod: DrawScrollBar, 32235; o clique e o arrasto, 32195-32233).
        Item {
            id: faixa
            objectName: "barraDoLancador"
            visible: lancador.fim > 0
            x: parent.width - 14
            width: 14
            height: parent.height
            readonly property real inset: 3
            readonly property real trilho: height - 2 * inset
            readonly property real alturaDoPolegar: Math.max(28, trilho * lancador.sala / Math.max(lancador.alturaDaLista, 1))
            readonly property real topoDoPolegar: inset + (lancador.fim > 0
                ? (trilho - alturaDoPolegar) * Math.max(0, Math.min(lancador.deslocado / lancador.fim, 1)) : 0)
            readonly property real aparece: Math.max(barra.value, 0.6, larga.value)
            Rectangle {
                LuzDoCartao {}
                x: parent.width - 3 - width
                y: faixa.inset
                width: 4 + 4 * larga.value
                height: faixa.trilho
                radius: width / 2
                color: lancador.tom(0.1 * 0.6 + 0.06 * larga.value)
            }
            Rectangle {
                LuzDoCartao {}
                objectName: "polegar"
                x: parent.width - 3 - width
                y: faixa.topoDoPolegar
                width: 4 + 4 * larga.value
                height: faixa.alturaDoPolegar
                radius: width / 2
                color: lancador.tom(0.5 * faixa.aparece + 0.25 * larga.value)
            }
            MouseArea {
                id: sobreABarra
                anchors.fill: parent
                hoverEnabled: true
                // O ponto do polegar em que se pegou; negativo: o clique no trilho foi uma página.
                property real pegou: -1
                onPressed: mouse => {
                    lancador.tocado()
                    if (mouse.y >= faixa.topoDoPolegar && mouse.y < faixa.topoDoPolegar + faixa.alturaDoPolegar) {
                        pegou = mouse.y - faixa.topoDoPolegar
                    } else {
                        pegou = -1
                        const pagina = lancador.sala * 0.9
                        rolagem.target = Math.max(0, Math.min(rolagem.target + (mouse.y > faixa.topoDoPolegar ? pagina : -pagina), lancador.fim))
                    }
                    lancador.ultimaRoda = Date.now()
                }
                onPositionChanged: mouse => {
                    if (!pressed || pegou < 0)
                        return
                    const curso = faixa.trilho - faixa.alturaDoPolegar
                    const v = curso <= 0 ? 0 : Math.max(0, Math.min((mouse.y - pegou - faixa.inset) / curso, 1)) * lancador.fim
                    rolagem.value = v
                    rolagem.target = v
                    lancador.ultimaRoda = Date.now()
                }
            }
        }
    }
}
