// A prévia da ilha no topo das abas que a alteram: os itens na ordem atual, uma ficha
// por item, arrastadas para mudar a ordem (a ilha muda enquanto se arrasta) e, com
// entalhes, de um entalhe para outro. Um clique esconde o item; "+ Linha" põe uma linha
// separadora, e um clique numa linha a tira (mod: LayoutOrderChips, PlaceOrderChips,
// DrawOrderStrip, DragNotchChip, 81046-81163, 87691-87995, 89213).
// Medidas do mod, a 100%: 66 de altura; a faixa 4 para dentro dos lados, 6 do topo, 36 de
// altura; fichas 3 para dentro, 2 entre elas, de 50 (relógio), 30 (ícone), 14 (linha) e
// 64 ("+ Linha"); entalhes 12 entre si, um só com 85% da largura.
import QtQuick
import "controles.js" as Controles

Item {
    id: previa

    property QtObject ilha: null // IslandModel
    required property QtObject catalogo

    implicitHeight: 66

    readonly property var trechos: ilha ? ilha.orderStrip : []
    readonly property bool comEntalhes: trechos.length > 0 && trechos[0].place >= 0
    readonly property rect faixa: Qt.rect(4, 6, width - 8, 36)
    // Mod: NotchShoulder e NotchRadius na altura da faixa.
    readonly property real forca: (ilha ? ilha.notchCurve : 75) / 100 * 1.5
    readonly property int curva: Math.round(faixa.height / 4 * forca * forca)
    readonly property int raioDoEntalhe: Math.round(faixa.height / 4 * forca)

    function larguraDaFicha(nome) {
        return nome === "clock" ? 50 : nome.startsWith("line:") ? 14 : nome === "+" ? 64 : 30
    }
    // Fichas lado a lado no trecho, centradas, mais estreitas quando não cabem.
    function poe(nomes, esquerda, direita, place, fichas) {
        const espaco = 2
        let cheia = -espaco
        for (const n of nomes)
            cheia += larguraDaFicha(n) + espaco
        const cabe = direita - esquerda - 6
        const aperto = cheia > cabe && nomes.length > 1
            ? (cabe - espaco * (nomes.length - 1)) / (cheia - espaco * (nomes.length - 1)) : 1
        let total = -espaco
        for (const n of nomes)
            total += Math.floor(larguraDaFicha(n) * aperto) + espaco
        let x = Math.round((esquerda + direita - total) / 2)
        for (const n of nomes) {
            const w = Math.floor(larguraDaFicha(n) * aperto)
            fichas[n] = {x: x, w: w, place: place}
            x += w + espaco
        }
    }
    // Os trechos (um por entalhe) e onde fica cada ficha; "+ Linha" no último.
    readonly property var disposicao: {
        const fichas = {}
        const partes = []
        const grupos = trechos.map(t => t.items.slice())
        if (grupos.length === 0)
            return {fichas: fichas, partes: partes}
        if (ilha.canAddLine)
            grupos[grupos.length - 1].push("+")
        if (!comEntalhes) {
            poe(grupos[0], faixa.x, faixa.x + faixa.width, -1, fichas)
            return {fichas: fichas, partes: partes}
        }
        const entre = 12
        const espaco = faixa.width
        let disponivel = espaco - entre * (grupos.length - 1)
        const desejos = grupos.map(g => {
            let precisa = 6 + curva * 2
            for (const n of g)
                precisa += larguraDaFicha(n) + 2
            return Math.max(precisa, disponivel / grupos.length * 0.6)
        })
        let total = desejos.reduce((a, b) => a + b, 0)
        let esquerda = faixa.x
        if (grupos.length === 1) {
            const largura = Math.round(espaco * 0.85)
            esquerda = Math.round(faixa.x + (espaco - largura) / 2)
            desejos[0] = total = disponivel = largura
        }
        for (let i = 0; i < grupos.length; i++) {
            const largura = Math.floor(disponivel * desejos[i] / total)
            const parte = {place: trechos[i].place, esquerda: esquerda + curva, direita: esquerda + largura - curva}
            partes.push(parte)
            poe(grupos[i], parte.esquerda, parte.direita, parte.place, fichas)
            esquerda += largura + entre
        }
        return {fichas: fichas, partes: partes}
    }

    // A ficha arrastada, entre as do entalhe mais perto do seu meio: depois da última cujo
    // meio ela passou. A ilha segue na hora.
    function arrastaPara(nome, meio) {
        const d = disposicao
        let place = -1
        if (d.partes.length > 0) {
            let perto = Infinity
            for (const p of d.partes) {
                const distancia = meio < p.esquerda ? p.esquerda - meio : meio > p.direita ? meio - p.direita : 0
                if (distancia < perto) {
                    perto = distancia
                    place = p.place
                }
            }
        }
        let depois = ""
        let xDoDepois = -Infinity
        for (const n in d.fichas) {
            const f = d.fichas[n]
            if (n !== nome && n !== "+" && f.place === place && f.x + f.w / 2 < meio && f.x > xDoDepois) {
                depois = n
                xDoDepois = f.x
            }
        }
        ilha.moveItem(nome, place, depois)
    }
    function clica(nome) {
        if (nome === "+")
            ilha.addLine()
        else if (nome.startsWith("line:"))
            ilha.removeLine(nome)
        else if (nome.startsWith("action:")) {
            // A opção do botão (pref:ActionLock...; o menu Win+X é ActionStartMenuKeys).
            const chave = nome.slice(7)
            const id = chave === "winXMenu" ? "pref:ActionStartMenuKeys" : "pref:Action" + chave[0].toUpperCase() + chave.slice(1)
            catalogo.setValue(id, !catalogo.value(id))
        } else if (nome !== "clock" && nome !== "usage") {
            const id = {controlCenter: "pref:Network", volume: "pref:Volume", media: "pref:Media",
                        battery: "pref:Battery", brightness: "pref:Brightness",
                        bell: "pref:Bell", apps: "pref:NotificationApps", tray: "pref:Tray", profiles: "pref:Profiles",
                        microphone: "pref:Microphone", theme: "pref:ThemeButton",
                        countdown: "pref:Countdown", focusedApp: "pref:FocusedApp", tiling: "pref:KomorebiLayout", weather: "pref:Weather", updates: "pref:Updates", timer: "pref:Timer",
                        notes: "pref:Notes", tasks: "pref:Tasks", shortcuts: "pref:Shortcuts", folders: "pref:Folders",
                        shelf: "pref:Shelf", wallpaper: "pref:Wallpaper", drives: "pref:UsbDrives", launcher: "pref:Launcher", commands: "pref:Commands", aiUsage: "pref:AiUsage", desktops: "pref:Desktops", worldClocks: "pref:WorldClocks", inputMethod: "pref:InputMethod", privacy: "pref:Privacy", netSpeed: "pref:NetSpeed", recycleBin: "pref:RecycleBin", power: "pref:Power",
                        lyrics: "pref:Lyrics", visualizer: "pref:Visualizer"}[nome]
            catalogo.setValue(id, !catalogo.value(id))
        }
    }
    function nomeDe(nome) {
        return nome === "controlCenter" ? qsTr("Central de controle") : nome === "volume" ? qsTr("Volume") : nome === "clock" ? qsTr("Relógio")
            : nome === "battery" ? qsTr("Bateria") : nome === "brightness" ? qsTr("Brilho da tela")
            : nome === "media" ? qsTr("O que está tocando") : nome === "bell" ? qsTr("Notificações (sino)")
            : nome.startsWith("action:") ? Controles.nome(nome.slice(7))
            : nome === "tray" ? qsTr("Ícones da bandeja") : nome === "apps" ? qsTr("Ícones dos apps com notificações")
            : nome === "profiles" ? qsTr("Perfis") : nome === "microphone" ? qsTr("Microfone")
            : nome === "theme" ? qsTr("Modo claro e escuro") : nome === "countdown" ? qsTr("Tempo até o próximo")
            : nome === "focusedApp" ? qsTr("App em foco") : nome === "tiling" ? qsTr("Layout do mosaico") : nome === "weather" ? qsTr("Clima") : nome === "updates" ? qsTr("Atualizações") : nome === "timer" ? qsTr("Timer")
            : nome === "notes" ? qsTr("Anotações") : nome === "tasks" ? qsTr("Tarefas")
            : nome === "shortcuts" ? qsTr("Atalhos do teclado") : nome === "folders" ? qsTr("Pastas e locais")
            : nome === "shelf" ? qsTr("Prateleira")
            : nome === "wallpaper" ? qsTr("Papel de parede")
            : nome === "drives" ? qsTr("Pendrives")
            : nome === "launcher" ? qsTr("Apps (lançador)")
            : nome === "commands" ? qsTr("Seus comandos")
            : nome === "aiUsage" ? qsTr("Uso de IA")
            : nome === "desktops" ? qsTr("Áreas de trabalho virtuais")
            : nome === "inputMethod" ? qsTr("Idioma do teclado")
            : nome === "privacy" ? qsTr("Privacidade")
            : nome === "usage" ? qsTr("Uso de CPU, RAM e VRAM")
            : nome === "netSpeed" ? qsTr("Velocidade da rede")
            : nome === "worldClocks" ? qsTr("Relógios mundiais")
            : nome === "recycleBin" ? qsTr("Lixeira")
            : nome === "power" ? qsTr("Botão de desligar")
            : nome === "lyrics" ? qsTr("Letra da música")
            : nome === "visualizer" ? qsTr("Visualizador de áudio")
            : nome === "+" ? qsTr("+ Linha") : qsTr("Linha separadora")
    }
    // Os botões da Central que podem ir para a pílula.
    readonly property var botoes: ilha ? ilha.controlCenter.pillActionKeys : []
    property string sobOMouse: ""
    readonly property string dica: sobOMouse === "+"
        ? qsTr("Adicionar uma linha separadora · arraste-a entre os ícones, clique para remover")
        : sobOMouse.startsWith("line:") ? qsTr("Linha separadora · arraste para mover · clique para remover")
        : sobOMouse === "clock" || sobOMouse === "usage" ? nomeDe(sobOMouse) + qsTr(" · arraste para mover")
        : sobOMouse !== "" ? nomeDe(sobOMouse) + qsTr(" · arraste para mover · clique para esconder")
        : comEntalhes ? qsTr("Arraste de um entalhe para outro · clique para esconder")
        : qsTr("Arraste para mudar a ordem · clique para esconder")

    // A faixa: sem entalhes, uma pílula; com eles, a borda da tela e um entalhe por trecho.
    Rectangle {
        visible: !previa.comEntalhes
        x: previa.faixa.x
        y: previa.faixa.y
        width: previa.faixa.width
        height: previa.faixa.height
        radius: height / 2
        color: Qt.rgba(1, 1, 1, 0.07)
    }
    Rectangle {
        visible: previa.comEntalhes
        x: previa.faixa.x
        y: previa.faixa.y
        width: previa.faixa.width
        height: 2
        color: Qt.rgba(1, 1, 1, 0.04)
    }
    Repeater {
        model: previa.disposicao.partes
        Entalhe {
            required property var modelData
            objectName: "entalheDaPrevia:" + modelData.place
            anchors.fill: parent
            corpo: Qt.rect(modelData.esquerda, previa.faixa.y, modelData.direita - modelData.esquerda,
                           previa.faixa.height)
            raio: previa.raioDoEntalhe
            ombro: previa.curva
            color: Qt.rgba(1, 1, 1, 0.09)
        }
    }

    // Uma ficha por item possível: elas continuam as mesmas enquanto a ordem muda, e a
    // arrastada não perde o mouse.
    Repeater {
        model: ["apps", "tray", "controlCenter", "volume", "battery", "brightness", "clock", "bell", "media", "profiles", "microphone", "theme", "countdown", "focusedApp", "tiling", "weather", "updates", "timer", "notes", "tasks", "shortcuts", "folders", "shelf", "wallpaper", "drives", "launcher", "commands", "aiUsage", "desktops", "worldClocks", "inputMethod", "privacy", "usage", "netSpeed", "recycleBin", "power", "lyrics", "visualizer",
                "line:0", "line:1",
                "line:2", "line:3", "line:4", "line:5",
                "line:6", "line:7", "+"].concat(previa.botoes.map(b => "action:" + b))
        Item {
            id: ficha
            required property string modelData
            readonly property var lugar: previa.disposicao.fichas[modelData]
            readonly property bool erguida: toque.arrastando
            objectName: "ficha:" + modelData
            visible: lugar !== undefined
            z: erguida ? 2 : 1
            x: erguida ? toque.xArrastado : lugar ? lugar.x : 0
            y: previa.faixa.y + 3
            width: lugar ? lugar.w : 0
            height: previa.faixa.height - 6

            Accessible.role: Accessible.Button
            Accessible.name: previa.nomeDe(modelData)
            Accessible.onPressAction: previa.clica(modelData)

            Rectangle {
                readonly property int cresce: ficha.erguida ? 2 : 0
                x: -cresce
                y: -cresce
                width: parent.width + 2 * cresce
                height: parent.height + 2 * cresce
                radius: height / 2
                color: ficha.erguida ? Qt.rgba(1, 1, 1, 0.22) : toque.containsMouse ? Qt.rgba(1, 1, 1, 0.12) : "transparent"
                border.width: ficha.modelData === "+" ? 1 : 0
                border.color: Qt.rgba(1, 1, 1, 0.2)
            }
            Rectangle {
                visible: ficha.modelData.startsWith("line:")
                anchors.horizontalCenter: parent.horizontalCenter
                y: Math.round(parent.height * 0.25)
                width: 1
                height: parent.height - 2 * y
                color: Qt.rgba(1, 1, 1, 0.95)
            }
            Texto {
                visible: ficha.modelData === "clock" || ficha.modelData === "+"
                anchors.centerIn: parent
                text: ficha.modelData === "clock" ? "12:00" : qsTr("+ Linha")
                color: Qt.rgba(1, 1, 1, 0.95)
            }
            Icone {
                visible: ["controlCenter", "volume", "battery", "brightness", "media", "bell", "apps", "tray", "profiles",
                          "microphone", "theme", "countdown", "focusedApp", "tiling", "weather", "updates", "timer", "notes", "tasks", "shortcuts", "folders", "shelf", "wallpaper", "drives", "desktops", "worldClocks", "inputMethod", "privacy", "usage", "netSpeed", "recycleBin", "power", "lyrics", "visualizer"].indexOf(ficha.modelData) >= 0
                    || ficha.modelData.startsWith("action:")
                anchors.centerIn: parent
                nome: ficha.modelData.startsWith("action:") ? Controles.icone(ficha.modelData.slice(7))
                    : ({controlCenter: "control-center", volume: "volume", battery: "battery-8", brightness: "brightness",
                        bell: "bell", apps: "apps", tray: "more", profiles: "profiles",
                        microphone: "microphone", theme: "light-and-dark",
                        countdown: "timer", focusedApp: "focused-app", tiling: "komorebi-layout", weather: "weather", updates: "updates", timer: "timer",
                        notes: "notes", tasks: "tasks", shortcuts: "keyboard", folders: "folders", shelf: "shelf", wallpaper: "wallpaper", drives: "drives", launcher: "grid-view", commands: "commands", aiUsage: "ai-usage", desktops: "desktops", worldClocks: "world-clocks", inputMethod: "keyboard-language", privacy: "privacy", usage: "task-manager", netSpeed: "network-speed", recycleBin: "recycle-bin", power: "power", lyrics: "lyrics"})[ficha.modelData] ?? "music"
                cor: Qt.rgba(1, 1, 1, 0.95)
                tamanho: 16
            }

            MouseArea {
                id: toque
                anchors.fill: parent
                hoverEnabled: true
                property bool arrastando: false
                property real pego: 0
                property real inicio: 0
                property real xArrastado: 0
                onContainsMouseChanged: previa.sobOMouse = containsMouse ? ficha.modelData : ""
                onPressed: mouse => {
                    inicio = mapToItem(previa, mouse.x, 0).x
                    pego = mouse.x
                    arrastando = false
                }
                onPositionChanged: mouse => {
                    if (!pressed || ficha.modelData === "+" || !previa.ilha)
                        return
                    const x = mapToItem(previa, mouse.x, 0).x
                    if (!arrastando && Math.abs(x - inicio) > 4) {
                        xArrastado = ficha.x
                        arrastando = true
                    }
                    if (!arrastando)
                        return
                    xArrastado = Math.max(previa.faixa.x, Math.min(x - pego,
                                          previa.faixa.x + previa.faixa.width - ficha.width))
                    previa.arrastaPara(ficha.modelData, xArrastado + ficha.width / 2)
                }
                onReleased: {
                    if (!arrastando && previa.ilha)
                        previa.clica(ficha.modelData)
                    arrastando = false
                }
                onCanceled: arrastando = false
            }
        }
    }

    Texto {
        objectName: "dicaDaPrevia"
        x: 6
        y: previa.faixa.y + previa.faixa.height + 3
        width: previa.width - 12
        height: previa.height - y - 2
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        text: previa.dica
        color: Qt.rgba(1, 1, 1, 0.6)
        font.pixelSize: 12
    }
}
