// O painel das atualizações (mod: UpdatesPanel, 58171-58698; as medidas em Layout, 58348, e o desenho
// em Draw, 58493): o ícone e "Atualizações" (com "verificando…" andando enquanto olha) e à direita o
// botão de olhar de novo; a lista que rola, com o título (e "Atualizar tudo" com mais de uma), cada
// pacote (a caixa de marcar com mais de um, o nome, "versão → nova", o olho que ignora ou mostra de
// novo e "Atualizar", que vira o andamento, "Atualizado", "Tentar de novo" ou "Feche para concluir":
// mod 58618-58625), os ignorados por último sob o título deles, e no fim "Abrir o Discover"; e embaixo
// "Verificar a cada" com 1, 3, 6, 12 e 24 h. "Atualizar" e "Atualizar marcados"/"Atualizar tudo"
// atualizam pelo PackageKit (o mod abre um terminal com o winget); só o Discover se ele não responde.
// Medidas do mod a partir da margem de 14, que é a do painel aqui (kUpdatesWidth 440 menos as duas).
import QtQuick
import Ilha
import "gurim.js" as Gurim

Item {
    id: atualizacoes
    objectName: "painelDasAtualizacoes"

    // UpdatesModel.
    required property QtObject dados
    property color cor: "white"
    property color destaque: "#0A85FF"
    // A altura que o painel pode ter, sem as margens (mod: MaxHeight, 32061).
    property real alturaMaxima: 500
    // O painel aberto: a lista começa de cima (mod: OnOpen, 58207).
    property bool aberto: false
    // O nível das animações (molas::Level).
    property int nivel: 0
    signal tocado()

    // Gurim OS: textos secundários nunca abaixo de 0,75, para ler com nitidez.
    function tom(a) { return Qt.rgba(cor.r, cor.g, cor.b, a >= 0.4 ? Math.max(a, 0.75) : a) }
    // O que se escreve sobre o destaque (mod: AccentInk, 2921).
    readonly property color tinta: Gurim.sobre(destaque)
    function destaqueAceso(a, luz) {
        return Qt.rgba(destaque.r + (1 - destaque.r) * 0.12 * luz, destaque.g + (1 - destaque.g) * 0.1 * luz, destaque.b, a)
    }

    readonly property int largura: 412
    readonly property int alturaDoTopo: 30
    readonly property int espaco: 8
    readonly property int alturaDoRotulo: 24
    readonly property int alturaDaFicha: 28
    readonly property int alturaDaLinha: 46
    readonly property int alturaDoTitulo: 30
    readonly property int larguraDoBotao: 136

    // Meia lista parada: o que aparece de cada vez, de 120 até o que a tela deixa (mod: Layout, 58401).
    readonly property real sala: Math.max(120, alturaMaxima - alturaDoTopo - espaco - espaco - alturaDoRotulo - alturaDaFicha)
    readonly property real viewport: Math.min(alturaDaLista, sala)
    implicitWidth: largura
    implicitHeight: alturaDoTopo + espaco + viewport + espaco + alturaDoRotulo + alturaDaFicha

    // As linhas, o topo de cada uma e a altura da lista toda (mod: Layout, 58359-58396).
    readonly property var linhas: dados.rows
    function alturaDe(l) {
        return l.kind === "title" || l.kind === "ignoredTitle" ? alturaDoTitulo
            : l.kind === "app" ? alturaDaLinha
            : l.kind === "status" ? 28 + (l.button ? 32 : 0)
            : espaco + 32
    }
    readonly property var topos: {
        const t = []
        let y = 0
        for (const l of linhas) {
            t.push(y)
            y += alturaDe(l)
        }
        t.push(y)
        return t
    }
    readonly property real alturaDaLista: topos[topos.length - 1]
    readonly property real fim: Math.max(0, alturaDaLista - viewport)
    onFimChanged: if (rolagem.target > fim) rolagem.target = fim
    readonly property real deslocado: Math.max(0, Math.min(rolagem.value, fim))
    readonly property int primeira: {
        let i = 0
        while (i < linhas.length && topos[i + 1] <= deslocado)
            i++
        return i
    }
    readonly property int ultima: {
        let i = primeira
        while (i < linhas.length && topos[i] < deslocado + viewport)
            i++
        return i - 1
    }

    // A rolagem, a barra e o conteúdo entrando (mod: SmoothScroll, 30381, DrawScrollBar, 32235, e
    // PulseContents, 30840).
    Mola {
        id: rolagem
        level: atualizacoes.nivel
        seconds: 0.32
    }
    Mola {
        id: barra
        level: atualizacoes.nivel
        seconds: 0.3
    }
    Mola {
        id: larga
        level: atualizacoes.nivel >= 1 ? 2 : 0
        seconds: 0.2
        target: sobreABarra.containsMouse || sobreABarra.pressed ? 1 : 0
    }
    Mola {
        id: entrada
        level: atualizacoes.nivel
        seconds: 0.3
        value: 1
        target: 1
    }
    Connections {
        target: atualizacoes.dados
        function onListChanged() {
            entrada.value = 0
            entrada.target = 1
        }
    }
    onAbertoChanged: {
        rolagem.value = 0
        rolagem.target = 0
    }

    // O que está sob o mouse acende e apaga com uma mola de 0,2 s (mod: Hover, 30896); é decoração:
    // das animações parciais em diante, na hora.
    property int luzesMexendo: 0
    property real ultimaRoda: -10000
    readonly property bool recente: Date.now() - ultimaRoda < 800
    // O "…" anda enquanto olha (mod: AnimateContents, 58308).
    property real agora: Date.now()
    readonly property bool animando: dados.checking || rolagem.moving || barra.moving || larga.moving || entrada.moving || recente
                                     || luzesMexendo > 0
    function avancar(segundos) {
        agora = Date.now()
        rolagem.advance(segundos)
        barra.target = (rolagem.moving || recente) && fim > 0 ? 1 : 0
        barra.advance(segundos)
        larga.advance(segundos)
        entrada.advance(segundos)
        luzDoOlhar.advance(segundos)
        for (let i = 0; i < fichas.count; ++i)
            fichas.itemAt(i).luz.advance(segundos)
        for (let i = 0; i < lista.count; ++i) {
            const l = lista.itemAt(i)
            if (l)
                l.avancar(segundos)
        }
    }
    component Luz: Mola {
        seconds: 0.2
        level: atualizacoes.nivel >= 1 ? 2 : 0
        readonly property bool mexendo: moving
        onMexendoChanged: atualizacoes.luzesMexendo += mexendo ? 1 : -1
        Component.onDestruction: if (mexendo) atualizacoes.luzesMexendo--
    }

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }
    component Rotulo: Text {
        font.family: inter.font.family
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    // O topo: o ícone, "Atualizações" e à direita olhar de novo (mod: Draw, 58498-58517).
    Item {
        id: topo
        width: atualizacoes.largura
        height: atualizacoes.alturaDoTopo
        Icone {
            x: 0
            y: Math.round((parent.height - height) / 2)
            nome: "updates"
            cor: Gurim.legivel(atualizacoes.destaque)
            tamanho: 20
        }
        Rotulo {
            objectName: "tituloDasAtualizacoes"
            x: 28
            width: botaoDeOlhar.x - 28
            height: parent.height
            font.pixelSize: 14
            font.weight: Font.DemiBold
            text: qsTr("Atualizações") + (atualizacoes.dados.checking
                  ? "  ·  " + qsTr("verificando") + ".".repeat(1 + Math.floor(atualizacoes.agora / 1000 * 3) % 3) : "")
            color: atualizacoes.tom(0.95)
        }
        Item {
            id: botaoDeOlhar
            objectName: "olharDeNovo"
            x: parent.width - 32
            width: 32
            height: parent.height
            Accessible.role: Accessible.Button
            Accessible.name: qsTr("Verificar agora")
            Accessible.onPressAction: atualizacoes.dados.check()
            Luz {
                id: luzDoOlhar
                target: sobreOOlhar.containsMouse ? 1 : 0
            }
            Rectangle {
                LuzDoCartao {}
                anchors.fill: parent
                radius: height / 2
                color: atualizacoes.tom(0.1 * luzDoOlhar.value)
                visible: luzDoOlhar.value > 0.01
            }
            Icone {
                anchors.centerIn: parent
                nome: "reload"
                cor: atualizacoes.tom((atualizacoes.dados.checking ? 0.3 : 0.7) + (0.95 - (atualizacoes.dados.checking ? 0.3 : 0.7)) * luzDoOlhar.value)
                tamanho: 16
            }
            MouseArea {
                id: sobreOOlhar
                anchors.fill: parent
                hoverEnabled: true
                onClicked: {
                    atualizacoes.tocado()
                    atualizacoes.dados.check()
                }
            }
        }
    }

    // A lista que rola (mod: BeginScrollArea e DrawScrollBar, 58519 e 58664).
    Item {
        id: vista
        objectName: "listaDasAtualizacoes"
        y: atualizacoes.alturaDoTopo + atualizacoes.espaco
        width: atualizacoes.largura
        height: atualizacoes.viewport
        opacity: entrada.value

        Flickable {
            id: rolante
            anchors.fill: parent
            clip: true
            interactive: false
            contentHeight: atualizacoes.alturaDaLista
            contentY: atualizacoes.deslocado

            WheelHandler {
                acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                onWheel: roda => {
                    const passo = roda.pixelDelta.y !== 0 ? roda.pixelDelta.y : roda.angleDelta.y / 120 * 60
                    rolagem.target = Math.max(0, Math.min(rolagem.target - passo, atualizacoes.fim))
                    atualizacoes.ultimaRoda = Date.now()
                }
            }

            Repeater {
                id: lista
                model: Math.max(0, atualizacoes.ultima - atualizacoes.primeira + 1)
                delegate: Item {
                    id: linha
                    required property int index
                    readonly property int lugar: atualizacoes.primeira + index
                    readonly property var dado: atualizacoes.linhas[lugar] || ({kind: ""})
                    readonly property string tipo: dado.kind
                    readonly property bool ignorado: tipo === "app" && dado.ignored
                    readonly property real apagado: ignorado ? 0.55 : 1.0
                    readonly property bool ultimoDosPacotes: lugar + 1 >= atualizacoes.linhas.length
                                                            || atualizacoes.linhas[lugar + 1].kind !== "app"
                    objectName: tipo === "app" ? "pacote:" + dado.id : tipo
                    y: atualizacoes.topos[lugar]
                    width: atualizacoes.largura
                    height: atualizacoes.alturaDe(dado)

                    function avancar(segundos) {
                        luzDaCaixa.advance(segundos)
                        luzDoOlho.advance(segundos)
                        luzDoPrincipal.advance(segundos)
                    }
                    Luz {
                        id: luzDaCaixa
                        target: sobreALinha.containsMouse ? 1 : 0
                    }
                    Luz {
                        id: luzDoOlho
                        target: sobreOOlho.containsMouse ? 1 : 0
                    }
                    Luz {
                        id: luzDoPrincipal
                        target: sobreOPrincipal.containsMouse ? 1 : 0
                    }

                    // O título dos pacotes, e "Atualizar tudo" (ou nada) à direita (mod: 58521-58548).
                    Rotulo {
                        visible: linha.tipo === "title" || linha.tipo === "ignoredTitle"
                        width: linha.tipo === "title" && linha.dado.all ? parent.width - 150 - 6 : parent.width
                        height: parent.height
                        font.pixelSize: 11
                        text: linha.dado.text || ""
                        color: atualizacoes.tom(linha.tipo === "title" ? 0.6 : 0.5)
                    }

                    // O botão principal da linha: "Atualizar tudo", "Atualizar", "Ver no Discover" ou "Abrir o Discover".
                    Rectangle {
                        id: principal
                        objectName: "botaoPrincipal"
                        readonly property bool presente: linha.tipo === "app" || (linha.tipo === "title" && linha.dado.all)
                                                        || (linha.tipo === "status" && linha.dado.button) || linha.tipo === "discover" || linha.tipo === "store"
                        readonly property bool principalDoDestaque: linha.tipo === "title"
                        // Em andamento, feita ou esperando para fechar: apagado (mod: 58625); falhou, não.
                        readonly property real opaco: linha.tipo === "app" && (linha.dado.inDiscover || (linha.dado.state > 0 && linha.dado.state !== 3)) ? 0.6 : 1.0
                        visible: presente
                        x: linha.tipo === "app" ? parent.width - atualizacoes.larguraDoBotao
                           : linha.tipo === "title" ? parent.width - 150 : 0
                        y: linha.tipo === "app" ? 8 : linha.tipo === "title" ? 3
                           : linha.tipo === "status" ? 28 : atualizacoes.espaco
                        width: linha.tipo === "app" ? atualizacoes.larguraDoBotao : linha.tipo === "title" ? 150 : parent.width
                        height: linha.tipo === "app" ? parent.height - 16 : linha.tipo === "title" ? parent.height - 6 : 32
                        radius: Gurim.raio(9, width, height)
                        color: principalDoDestaque ? atualizacoes.destaqueAceso(1 - 0.15 * luzDoPrincipal.value, 0)
                                                   : atualizacoes.tom((0.1 + 0.07 * luzDoPrincipal.value) * opaco)
                        Accessible.role: Accessible.Button
                        Accessible.name: textoDoPrincipal.text
                        Accessible.onPressAction: linha.agir()
                        Rotulo {
                            id: textoDoPrincipal
                            anchors.fill: parent
                            horizontalAlignment: Text.AlignHCenter
                            font.pixelSize: 12
                            // A ferramenta é o Discover, ou o Gurim Update no Gurim OS (UpdatesModel::tool).
                            readonly property string ferramenta: atualizacoes.dados ? atualizacoes.dados.tool : "Discover"
                            text: linha.tipo === "title" ? (linha.dado.allText || "")
                                : linha.tipo === "app" ? (linha.dado.stateText || (linha.dado.inDiscover ? qsTr("No %1").arg(ferramenta) : qsTr("Atualizar")))
                                : linha.tipo === "status" ? qsTr("Ver no %1").arg(ferramenta)
                                : linha.tipo === "store" ? qsTr("Abrir a Gurim Store") : qsTr("Abrir o %1").arg(ferramenta)
                            color: principal.principalDoDestaque ? atualizacoes.tinta : atualizacoes.tom(0.9 * principal.opaco)
                        }
                        MouseArea {
                            id: sobreOPrincipal
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: {
                                atualizacoes.tocado()
                                linha.agir()
                            }
                        }
                    }
                    function agir() {
                        if (tipo === "title")
                            atualizacoes.dados.updateAll()
                        else if (tipo === "app")
                            atualizacoes.dados.updateApp(dado.id)
                        else if (tipo === "status")
                            atualizacoes.dados.openDiscover()
                        else if (tipo === "discover")
                            atualizacoes.dados.openDiscoverAndClose()
                        else if (tipo === "store")
                            atualizacoes.dados.openStoreAndClose()
                    }

                    // Um pacote: a caixa, o nome, "versão → nova", e o olho que o ignora ou o mostra de novo
                    // (mod: 58579-58625). A caixa ou o nome marcam (mod: 58467), por baixo dos botões.
                    readonly property real recuo: tipo === "app" && dado.tickable ? 28 : 0
                    MouseArea {
                        id: sobreALinha
                        enabled: linha.tipo === "app" && linha.dado.tickable === true
                        hoverEnabled: true
                        width: olho.x - 6
                        height: parent.height
                        onClicked: {
                            atualizacoes.tocado()
                            atualizacoes.dados.toggleTick(linha.dado.id)
                        }
                    }
                    Rectangle {
                        objectName: "caixa"
                        visible: linha.tipo === "app" && linha.dado.tickable === true
                        x: 0
                        y: Math.round((parent.height - height) / 2)
                        width: 18
                        height: 18
                        radius: 4
                        color: linha.dado.ticked ? atualizacoes.destaque : "transparent"
                        border.width: linha.dado.ticked ? 0 : 1.25
                        border.color: atualizacoes.tom(0.4 + 0.45 * luzDaCaixa.value)
                        Icone {
                            anchors.centerIn: parent
                            visible: linha.dado.ticked === true
                            nome: "check"
                            cor: atualizacoes.tinta
                            tamanho: 14
                        }
                    }
                    Rotulo {
                        visible: linha.tipo === "app"
                        x: linha.recuo
                        y: 4
                        width: olho.x - 8 - linha.recuo
                        height: 20
                        font.pixelSize: 13
                        font.weight: Font.DemiBold
                        text: linha.dado.name || ""
                        color: atualizacoes.tom(0.95 * linha.apagado)
                    }
                    Rotulo {
                        visible: linha.tipo === "app"
                        x: linha.recuo
                        y: 24
                        width: olho.x - 8 - linha.recuo
                        height: parent.height - 24 - 4
                        font.pixelSize: 11
                        text: (linha.dado.state === 3 ? linha.dado.error : linha.dado.versions) || ""
                        color: atualizacoes.tom(0.5 * linha.apagado)
                    }
                    Item {
                        id: olho
                        objectName: "olho"
                        visible: linha.tipo === "app"
                        readonly property real lado: parent.height - 16
                        x: parent.width - atualizacoes.larguraDoBotao - 6 - lado
                        y: 8
                        width: lado
                        height: lado
                        Accessible.role: Accessible.Button
                        Accessible.name: linha.ignorado ? qsTr("Mostrar de novo") : qsTr("Ignorar")
                        Accessible.onPressAction: atualizacoes.dados.toggleIgnored(linha.dado.id)
                        Rectangle {
                            LuzDoCartao {}
                            anchors.fill: parent
                            radius: height / 2
                            color: atualizacoes.tom(0.1 * luzDoOlho.value)
                            visible: luzDoOlho.value > 0.01
                        }
                        Icone {
                            anchors.centerIn: parent
                            nome: linha.ignorado ? "show" : "hide"
                            cor: atualizacoes.tom(0.7 + 0.25 * luzDoOlho.value)
                            tamanho: 16
                        }
                        MouseArea {
                            id: sobreOOlho
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: {
                                atualizacoes.tocado()
                                atualizacoes.dados.toggleIgnored(linha.dado.id)
                            }
                        }
                    }
                    Rectangle {
                        visible: linha.tipo === "app" && !linha.ultimoDosPacotes
                        y: parent.height - 1
                        width: parent.width
                        height: 1
                        color: atualizacoes.tom(0.07)
                    }

                    // Nada na lista: o porquê (mod: 58549-58564).
                    Rotulo {
                        visible: linha.tipo === "status"
                        width: parent.width
                        height: 28
                        font.pixelSize: 12
                        text: linha.dado.text || ""
                        color: atualizacoes.tom(0.45)
                    }
                }
            }
        }

        // A barra fina à direita (mod: DrawScrollBar, 32235; o clique e o arrasto, 32195-32233).
        Item {
            id: faixa
            objectName: "barraDasAtualizacoes"
            visible: atualizacoes.fim > 0
            x: parent.width - 14
            width: 14
            height: parent.height
            readonly property real inset: 3
            readonly property real trilho: height - 2 * inset
            readonly property real alturaDoPolegar: Math.max(28, trilho * atualizacoes.viewport / Math.max(atualizacoes.alturaDaLista, 1))
            readonly property real topoDoPolegar: inset + (atualizacoes.fim > 0
                ? (trilho - alturaDoPolegar) * Math.max(0, Math.min(atualizacoes.deslocado / atualizacoes.fim, 1)) : 0)
            readonly property real aparece: Math.max(barra.value, 0.6, larga.value)
            Rectangle {
                LuzDoCartao {}
                x: parent.width - 3 - width
                y: faixa.inset
                width: 4 + 4 * larga.value
                height: faixa.trilho
                radius: width / 2
                color: atualizacoes.tom(0.1 * 0.6 + 0.06 * larga.value)
            }
            Rectangle {
                LuzDoCartao {}
                objectName: "polegar"
                x: parent.width - 3 - width
                y: faixa.topoDoPolegar
                width: 4 + 4 * larga.value
                height: faixa.alturaDoPolegar
                radius: width / 2
                color: atualizacoes.tom(0.5 * faixa.aparece + 0.25 * larga.value)
            }
            MouseArea {
                id: sobreABarra
                anchors.fill: parent
                hoverEnabled: true
                // O ponto do polegar em que se pegou; negativo: o clique no trilho foi uma página.
                property real pegou: -1
                onPressed: mouse => {
                    atualizacoes.tocado()
                    if (mouse.y >= faixa.topoDoPolegar && mouse.y < faixa.topoDoPolegar + faixa.alturaDoPolegar) {
                        pegou = mouse.y - faixa.topoDoPolegar
                    } else {
                        pegou = -1
                        const pagina = atualizacoes.viewport * 0.9
                        rolagem.target = Math.max(0, Math.min(rolagem.target + (mouse.y > faixa.topoDoPolegar ? pagina : -pagina), atualizacoes.fim))
                    }
                    atualizacoes.ultimaRoda = Date.now()
                }
                onPositionChanged: mouse => {
                    if (!pressed || pegou < 0)
                        return
                    const curso = faixa.trilho - faixa.alturaDoPolegar
                    const v = curso <= 0 ? 0 : Math.max(0, Math.min((mouse.y - pegou - faixa.inset) / curso, 1)) * atualizacoes.fim
                    rolagem.value = v
                    rolagem.target = v
                    atualizacoes.ultimaRoda = Date.now()
                }
            }
        }
    }

    // "Verificar a cada": 1, 3, 6, 12 ou 24 horas, a em uso com o contorno (mod: Draw, 58666-58697).
    Rotulo {
        objectName: "verificarACada"
        y: atualizacoes.alturaDoTopo + atualizacoes.espaco + atualizacoes.viewport + atualizacoes.espaco
        width: atualizacoes.largura
        height: atualizacoes.alturaDoRotulo
        font.pixelSize: 11
        text: qsTr("Verificar a cada")
        color: atualizacoes.tom(0.6)
    }
    Repeater {
        id: fichas
        model: atualizacoes.dados.everyHours
        delegate: Item {
            id: ficha
            required property int index
            required property var modelData
            readonly property alias luz: luzDaFicha
            readonly property bool escolhida: atualizacoes.dados.every === index
            objectName: "cadaHoras:" + modelData
            readonly property real larguraDaFicha: Math.floor((atualizacoes.largura - 8 * (fichas.count - 1)) / fichas.count)
            x: index * (larguraDaFicha + 8)
            y: atualizacoes.alturaDoTopo + atualizacoes.espaco + atualizacoes.viewport + atualizacoes.espaco + atualizacoes.alturaDoRotulo
            width: larguraDaFicha
            height: atualizacoes.alturaDaFicha
            Accessible.role: Accessible.Button
            Accessible.name: qsTr("A cada %1 h").arg(modelData)
            Accessible.checked: escolhida
            Accessible.onPressAction: atualizacoes.dados.chooseEvery(index)
            Luz {
                id: luzDaFicha
                target: sobreAFicha.containsMouse ? 1 : 0
            }
            Rectangle {
                LuzDoCartao {}
                anchors.fill: parent
                radius: height / 2
                color: atualizacoes.tom(ficha.escolhida ? 0.18 : 0.08 + 0.08 * luzDaFicha.value)
                border.width: ficha.escolhida ? 1.5 : 0
                border.color: atualizacoes.tom(0.7)
            }
            Rotulo {
                anchors.fill: parent
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: 11
                text: qsTr("%1 h").arg(ficha.modelData)
                color: atualizacoes.tom(0.9)
            }
            MouseArea {
                id: sobreAFicha
                anchors.fill: parent
                hoverEnabled: true
                onClicked: {
                    atualizacoes.tocado()
                    atualizacoes.dados.chooseEvery(index)
                }
            }
        }
    }
}
