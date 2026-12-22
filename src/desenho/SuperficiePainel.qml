// A superfície dos painéis de uma ilha: cobre a tela, mostra o painel aberto saindo de
// trás da pílula e o fecha com um clique fora dele ou com Esc.
// Um painel novo entra em `conteudos`, com o nome que o modelo lhe dá em openPanel.
import QtQuick
import Ilha

Item {
    id: superficie

    required property QtObject modelo
    // A superfície da ilha: onde a pílula fica aberta e a velocidade das animações.
    required property QtObject ilha

    readonly property var conteudos: ({ "calendar": calendario, "sound": som, "media": midia, "control": central,
                                          "notifications": listaDeNotificacoes, "battery": soBateria, "brightness": soBrilho,
                                          "wifi": soWifi, "bluetooth": soBluetooth, "profiles": perfis, "trayMenu": menuDaBandeja,
                                          "trayList": listaDaBandeja, "weather": clima, "timer": painelDoTimer,
                                          "notes": anotacoes, "tasks": tarefas, "shortcuts": atalhos, "folders": pastas,
                                          "shelf": prateleira, "wallpaper": papeisDeParede, "drives": pendrives, "launcher": lancadorDeApps, "commands": comandos, "aiUsage": usoDeIA, "updates": atualizacoes, "desktops": areasDeTrabalho, "tiling": menuDoMosaico, "mosaicControl": soMosaico, "keyboard": idiomaDoTeclado,
                                          "recycleBin": lixeira, "power": menuDeEnergia, "usage": uso,
                                          "lyrics": letras })

    // Os entalhes à mostra (main.cpp), e onde um deles fica nesta superfície.
    property var entalhes: []
    function entalheAqui(e) {
        const p = e.pilulaAberta
        return Qt.rect(e.lugar === 1 ? Math.floor((width - p.width) / 2) : e.lugar === 0 ? 0 : width - p.width, p.y, p.width, p.height)
    }
    // A pílula aqui. As duas superfícies ficam na mesma área da tela: a ilha inteira, pelas
    // suas âncoras e o seu canto na tela; um entalhe no topo, os de lado no seu canto; a Barra
    // em pé na sua lateral.
    readonly property rect pilula: !ilha.emEntalhe && !ilha.barra
        ? Qt.rect(naArea(4, 8, ilha.origem.x, ilha.width, ilha.tela.width, width) + ilha.pilulaAberta.x,
                  naArea(1, 2, ilha.origem.y, ilha.height, ilha.tela.height, height) + ilha.pilulaAberta.y,
                  ilha.pilulaAberta.width, ilha.pilulaAberta.height)
        : ilha.barraEmPe ? Qt.rect(ilha.deLadoAEsquerda ? 0 : width - ilha.pilulaAberta.width, ilha.pilulaAberta.y,
                                   ilha.pilulaAberta.width, ilha.pilulaAberta.height)
        : Qt.rect(!ilha.emEntalhe || ilha.lugar === 1 ? Math.floor((width - ilha.pilulaAberta.width) / 2)
                  : ilha.lugar === 0 ? 0 : width - ilha.pilulaAberta.width, ilha.pilulaAberta.y,
                  ilha.pilulaAberta.width, ilha.pilulaAberta.height)
    // A engrenagem da ilha aqui. O painel sai de trás da ilha (mod: PanelPlace, 117947-117948;
    // Panel::Open, 31196): a engrenagem mostrada com ele aberto fica com os cliques dela.
    readonly property rect engrenagem: Qt.rect(ilha.areaDaEngrenagem.x + pilula.x - ilha.pilulaAberta.x,
                                               ilha.areaDaEngrenagem.y + pilula.y - ilha.pilulaAberta.y,
                                               ilha.areaDaEngrenagem.width, ilha.areaDaEngrenagem.height)
    // Onde a superfície da ilha começa nesta, em um eixo: presa ao fim, conta dele; presa ao
    // começo, do começo; solta, o compositor a centra. `origem` é contada na tela inteira.
    function naArea(comeco, fim, origem, tamanho, total, proprio) {
        const ancoras = modelo.islandAnchors
        if ((ancoras & fim) && !(ancoras & comeco))
            return proprio - total + origem
        if (ancoras & comeco)
            return origem
        return Math.floor((proprio - tamanho) / 2)
    }
    readonly property bool aberto: modelo.openPanel !== ""
    // O que o KWin desfoca nesta superfície: os painéis abertos (o do clique e o aviso), também enquanto
    // crescem e fecham (decisão 0006).
    readonly property var formasDoVidro: [painel.formaDoVidro, aviso.formaDoVidro].filter(f => f !== null)
        .concat(painel.flancosDoVidro, aviso.flancosDoVidro)
    // O tamanho dos painéis (mod: PanelScale, 73952); o de mídia com o seu por cima, sem passar
    // do que a tela deixa (mod: MediaPanelScale, 48371).
    readonly property real escalaDosPaineis: modelo.look.panelScale
    readonly property real escalaDaMidia: {
        const querida = escalaDosPaineis * modelo.media.panelScale
        return height > 0 ? Math.max(escalaDosPaineis, Math.min(querida, height / 300)) : querida
    }
    // Saindo da pílula, pelo menos da largura dela, se escolhido; na Barra o painel cai do
    // item (mod: Panel::Open, 31197, e o aviso, BannerRect, 107053).
    readonly property real larguraDaIlha: modelo.look.panelsFollow && !ilha.barra ? pilula.width : 0
    // Os cantos dos painéis tão redondos quanto os da pílula; os da Barra e dos entalhes, os
    // seus (mod: PanelCornerShare, 27712).
    readonly property real cantos: ilha.barra || ilha.emEntalhe ? 1 : modelo.look.cornerShare
    // O último painel aberto continua desenhado enquanto fecha.
    property string mostrado: ""
    Connections {
        target: superficie.modelo
        function onPanelChanged() {
            if (superficie.modelo.openPanel !== "")
                superficie.mostrado = superficie.modelo.openPanel
        }
    }

    // Na tela só enquanto há painel aberto ou fechando.
    readonly property bool visivel: aberto || painel.emMovimento || avisoAMostra || aviso.emMovimento
    // O aviso de uma notificação nova sai da pílula como um painel, quando nenhum está aberto.
    readonly property bool avisoAMostra: !aberto && modelo.notifications.bannerShown
    // Região de entrada (dela sai a pílula, ver panelInputRegion): a tela toda, para o clique
    // fora fechar o painel; só o painel, se quem o abriu foi o mouse parado no item, ou enquanto
    // um arquivo sai arrastado das pastas ou da prateleira (o soltar cai no app de baixo, não
    // nesta superfície).
    // Com o aviso, só ele: o resto da tela continua com os cliques de quem está embaixo.
    // Deixando os cliques passarem (islandClickThroughKey), nada: no mod o aviso é da mesma janela.
    readonly property rect areaDeEntrada: modelo.clickThrough ? Qt.rect(0, 0, 0, 0)
        : !aberto ? (avisoAMostra ? aviso.alvo : Qt.rect(0, 0, 0, 0))
        : modelo.panelQuiet || modelo.folders.dragging || modelo.shelf.dragging ? painel.alvo : Qt.rect(0, 0, width, height)
    // Onde o clique dá o teclado à superfície (main.cpp, PanelKeyboard): o painel aberto, ou o
    // aviso, que pode ter o campo de resposta; não o clique fora.
    readonly property rect areaDoTeclado: aberto ? painel.alvo : avisoAMostra ? aviso.alvo : Qt.rect(0, 0, 0, 0)
    // Um painel de escrever aberto por clique pede o teclado sem esperar o clique nele, para o
    // que se digita ir para ele (main.cpp, PanelKeyboard). No mod o painel aberto por clique toma
    // o foco, e o aberto pelo mouse parado no item não (Panel::Open, 31235-31237; 30599).
    readonly property bool pedeOTeclado: (modelo.openPanel === "notes" || modelo.openPanel === "tasks"
                                          || modelo.openPanel === "shortcuts" || modelo.openPanel === "folders"
                                          || modelo.openPanel === "desktops" || modelo.openPanel === "launcher" || modelo.openPanel === "commands") && !modelo.panelQuiet

    // O quanto o aviso saiu da pílula, que o preenchimento e o anel da bateria cedem a ele (mod:
    // BannerMorph, 75456: zero com o aviso em um ponto da tela). Quem desenha a pílula é outra
    // janela: o modelo leva o valor até ela.
    readonly property real avisoSaindo: aviso.ponto < 0 ? aviso.saida : 0
    readonly property int lugarDoAviso: ilha.emEntalhe ? ilha.lugar : 0
    onAvisoSaindoChanged: modelo.fill.setBanner(lugarDoAviso, avisoSaindo)
    Component.onDestruction: modelo.fill.setBanner(lugarDoAviso, 0)

    // O conteúdo aberto também anima o que é dele (a linha ondulada do Pixel, por exemplo).
    readonly property bool conteudoAnimando: aberto && painel.item !== null && painel.item.animando === true
    function avancar(segundos) {
        painel.avancar(segundos * ilha.velocidade)
        aviso.avancar(segundos * ilha.velocidade)
        if (conteudoAnimando)
            painel.item.avancar(segundos * ilha.velocidade)
    }

    // No ritmo da tela, a FrameAnimation; com um limite de quadros, o próprio relógio.
    RelogioDeQuadros {
        id: quadros
        limit: superficie.modelo.frameLimit
        running: painel.emMovimento || aviso.emMovimento || superficie.conteudoAnimando
        onFrame: segundos => superficie.avancar(segundos)
    }
    FrameAnimation {
        id: telaDosQuadros
        function acerta() { running = quadros.running && quadros.limit === 0 } // ver Superficie.qml
        Component.onCompleted: acerta()
        onTriggered: superficie.avancar(quadros.tick(frameTime))
    }
    Connections {
        target: quadros
        function onChanged() { Qt.callLater(telaDosQuadros.acerta) }
    }

    focus: true
    Keys.onEscapePressed: modelo.closePanel()
    // As teclas passam antes pelas tarefas abertas: a letra digitada abre a caixa.
    // Nas pastas, a letra vai para a busca e o Esc a limpa antes de fechar.
    Keys.forwardTo: (modelo.openPanel === "tasks" || modelo.openPanel === "folders" || modelo.openPanel === "commands" || modelo.openPanel === "power") && painel.item ? [painel.item] : []
    // Um campo que larga o foco (o título do evento, com o editor fechado) o deixa sem dono:
    // ele volta à superfície, e o Esc fecha o painel (issue 52).
    Connections {
        target: superficie.Window.window
        function onActiveFocusItemChanged() {
            const janela = superficie.Window.window
            if (janela.activeFocusItem === null || janela.activeFocusItem === janela.contentItem)
                superficie.forceActiveFocus()
        }
    }

    // O clique fora do painel.
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
        onPressed: superficie.modelo.closePanel()
    }

    Painel {
        id: painel
        objectName: "painel"
        anchors.fill: parent
        // Na Barra o painel cai do item, não da barra inteira (mod: Panel::Open, fromPill); em
        // pé, sai ao lado do item, na altura do meio dele (mod: AnchorPanel, 117909).
        readonly property real meioEmPe: superficie.pilula.y + (superficie.modelo.panelAnchor < 0 ? superficie.pilula.height / 2
                                                                                                    : superficie.modelo.panelAnchor)
        // shortcut: um quadrado da largura da pílula no meio do item, não o item.
        origem: superficie.ilha.deLado ? Qt.rect(superficie.pilula.x, meioEmPe - superficie.pilula.width / 2,
                                                 superficie.pilula.width, superficie.pilula.width)
            : superficie.ilha.barra ? Qt.rect(ancora, superficie.pilula.y, 0, superficie.pilula.height)
            : superficie.pilula
        // Gurim OS: o canto de 4 px do vidro fino, em qualquer estilo.
        raio: superficie.modelo.look.glassStyle === 1 && superficie.modelo.look.glassOn ? superficie.modelo.look.panelRadius
            : superficie.modelo.look.gurim ? superficie.modelo.look.panelRadius
            : Math.round((superficie.ilha.barra ? 16 : 26) * superficie.cantos)
        raioInicial: origem.height / 2 * superficie.cantos
        escala: superficie.mostrado === "media" ? superficie.escalaDaMidia : superficie.escalaDosPaineis
        larguraMinima: superficie.larguraDaIlha
        origemNaBorda: superficie.ilha.emEntalhe || superficie.ilha.barra
        // As pastas com a sua margem de 8, a prateleira com a de 12, os papéis de parede com a de
        // 10, os pendrives com a de 6 e as áreas de trabalho com a de 8 (mod: FoldersPanel::Layout,
        // 70816, ShelfPanel::Layout, 68494, WallpaperPanel::Layout, 73116, DrivesPanel::Layout,
        // 60052, e DesktopsPanel::Layout, 66152) e a lixeira com a de 14 (RecycleBinPanel::Layout,
        // 62812) e o uso com a de 14 (UsagePanel::Layout, 50523).
        espacoInterno: superficie.mostrado === "folders" ? 8 : superficie.mostrado === "shelf" ? 12
            : superficie.mostrado === "wallpaper" ? 10 : superficie.mostrado === "drives" ? 6 : superficie.mostrado === "launcher" ? 12 : superficie.mostrado === "commands" ? 14 : superficie.mostrado === "aiUsage" || superficie.mostrado === "updates" ? 14
            : superficie.mostrado === "desktops" || superficie.mostrado === "keyboard" ? 8 : superficie.mostrado === "tiling" ? 6 : superficie.mostrado === "recycleBin" || superficie.mostrado === "usage" ? 14 : superficie.mostrado === "power" ? 6 : 16
        lado: superficie.modelo.panelSide
        aparencia: superficie.modelo.look
        cor: superficie.modelo.look.glassOn ? superficie.modelo.look.panelTint : superficie.modelo.look.background
        borda: superficie.modelo.look.glassOn ? "transparent" : superficie.modelo.look.edge
        // Aberto por atalho (âncora negativa): do meio da pílula.
        // Só a Ilha central centraliza os painéis; os entalhes laterais abrem junto ao ícone.
        readonly property bool ilhaCentral: superficie.ilha.emEntalhe ? superficie.ilha.lugar === 1
            : !superficie.ilha.deLado && Math.abs(superficie.ilha.placeX - 0.5) < 0.001
        ancora: ilhaCentral ? superficie.pilula.x + superficie.pilula.width / 2
            : superficie.pilula.x + (superficie.modelo.panelAnchor < 0 ? superficie.pilula.width / 2
                                                                       : superficie.modelo.panelAnchor)
        aberto: superficie.aberto
        nivel: superficie.modelo.animationLevel
        conteudo: superficie.conteudos[superficie.mostrado] ?? null
        onPressionado: superficie.modelo.pressPanel()
        onMouseNeleChanged: superficie.modelo.pointerOnPanel = mouseNele
    }

    // O aviso sai da pílula, ou entra pela borda mais perto de um dos nove pontos da tela
    // (islandBannerPlace; mod: Island::PlacedBannerRect, 107537): pelo lado nas colunas dos
    // lados, por cima ou por baixo na do meio, e crescendo no meio da tela.
    Painel {
        id: aviso
        objectName: "aviso"
        readonly property QtObject avisos: superficie.modelo.notifications
        readonly property int ponto: avisos.bannerPlace - 1
        readonly property rect posto: ponto < 0 ? Qt.rect(0, 0, 0, 0)
            : avisos.placedBanner(tamanho, Qt.size(superficie.width, superficie.height), superficie.pilula,
                                  superficie.modelo.atBottom)
        function deFora(r) {
            const coluna = ponto % 3, linha = Math.floor(ponto / 3)
            if (coluna !== 1)
                return Qt.rect(r.x + (coluna === 0 ? -1 : 1) * (r.width + 16), r.y, r.width, r.height)
            if (linha !== 1)
                return Qt.rect(r.x, r.y + (linha === 0 ? -1 : 1) * (r.height + 16), r.width, r.height)
            return Qt.rect(r.x + r.width * 0.1, r.y + r.height * 0.1, r.width * 0.8, r.height * 0.8)
        }
        // O ponto escolhido cai logo sob a ilha (ou sobre ela, na metade de baixo), na largura dela ou além: o aviso
        // sai de dentro dela e é recolhido para dentro dela. Entrando por fora da tela, passava por cima da
        // ilha e cobria o que ela mostra.
        // A parte da ilha sob a qual (ou sobre a qual, na metade de baixo) o aviso aparece, ou nulo.
        readonly property var parteJunto: {
            if (ponto < 0)
                return null
            const lado = superficie.modelo.panelSide
            if (lado !== 1 && lado !== 2)
                return null
            const partes = superficie.ilha.emEntalhe ? superficie.entalhes.map(e => superficie.entalheAqui(e)) : [superficie.pilula]
            for (const p of partes) {
                const vao = lado === 1 ? p.y - (posto.y + posto.height) : posto.y - (p.y + p.height)
                // Na largura da parte, ou mais largo que ela e por cima dela toda (issue 142).
                const cabe = posto.x >= p.x - 1 && posto.x + posto.width <= p.x + p.width + 1
                const cobre = posto.x <= p.x + 1 && posto.x + posto.width >= p.x + p.width - 1
                if ((cabe || cobre) && vao >= 0 && vao <= 32)
                    return p
            }
            return null
        }
        readonly property bool juntoDaIlha: parteJunto !== null
        anchors.fill: parent
        lugar: ponto < 0 ? null : posto
        lugarNaOrigem: juntoDaIlha
        origemNaBorda: superficie.ilha.emEntalhe || superficie.ilha.barra
        origem: ponto < 0 ? superficie.pilula : juntoDaIlha ? parteJunto : deFora(posto)
        raioInicial: ponto < 0 || juntoDaIlha ? origem.height / 2 : raio
        espacoInterno: Math.round(16 * avisos.bannerScale)
        // Os cantos: uma fração do raio dos painéis (islandBannerCorners).
        raio: superficie.modelo.look.glassStyle === 1 && superficie.modelo.look.glassOn ? superficie.modelo.look.panelRadius
            : superficie.modelo.look.gurim ? superficie.modelo.look.panelRadius
            : Math.round((superficie.ilha.barra ? 16 : 26) * avisos.bannerScale * avisos.bannerCorners)
        lado: superficie.modelo.panelSide
        aparencia: superficie.modelo.look
        cor: superficie.modelo.look.glassOn ? superficie.modelo.look.panelTint : superficie.modelo.look.background
        borda: superficie.modelo.look.glassOn ? "transparent" : superficie.modelo.look.edge
        ancora: superficie.pilula.x + superficie.pilula.width / 2
        aberto: superficie.avisoAMostra
        nivel: superficie.modelo.animationLevel
        conteudo: conteudoDoAviso
    }
    Component {
        id: conteudoDoAviso
        Aviso {
            dados: superficie.modelo.notifications
            larguraMinima: aviso.ponto < 0 ? superficie.larguraDaIlha : 0
            cor: superficie.modelo.look.glassText
            nivel: superficie.modelo.animationLevel
        }
    }

    Component {
        id: listaDeNotificacoes
        ListaDeNotificacoes {
            dados: superficie.modelo.notifications
            cor: superficie.modelo.look.glassText
            // Até a metade da tela, sem as margens do painel (mod: o centro de notificações),
            // medida antes do tamanho dos painéis.
            alturaMaxima: superficie.height / 2 / painel.escala - 2 * painel.espacoInterno
            nivel: superficie.modelo.animationLevel
            onTocado: superficie.modelo.pressPanel()
        }
    }

    Component {
        id: listaDaBandeja
        BandejaLista {
            dados: superficie.modelo.tray
            cor: superficie.modelo.look.glassText
            ancora: superficie.modelo.panelAnchor
            onTocado: superficie.modelo.pressPanel()
            onSoltoEm: (id, x, y) => superficie.ilha.soltaNaBandeja(id, x - superficie.pilula.x, y - superficie.pilula.y)
        }
    }

    Component {
        id: menuDaBandeja
        MenuDaBandeja {
            dados: superficie.modelo.tray
            cor: superficie.modelo.look.glassText
            onTocado: superficie.modelo.pressPanel()
        }
    }

    Component {
        id: som
        Som {
            dados: superficie.modelo.sound
            cor: superficie.modelo.look.glassText
            fundo: superficie.modelo.look.background
            destaque: superficie.modelo.look.accentColor
            aberto: superficie.aberto
            // Aberta sozinha pelo ícone de volume: a seta volta para a Central inteira.
            comVolta: true
            onTocado: superficie.modelo.pressPanel()
            onVoltou: superficie.modelo.showWholeControlCenter()
        }
    }

    Component {
        id: central
        Central {
            dados: superficie.modelo.controlCenter
            som: superficie.modelo.sound
            mosaico: superficie.modelo.tiling
            nivel: superficie.modelo.animationLevel
            destaque: superficie.modelo.look.accentColor
            aberto: superficie.aberto
            cor: superficie.modelo.look.glassText
            fundo: superficie.modelo.look.background
            luz: superficie.modelo.look.glassLightOn
            claro: superficie.modelo.look.lightness > 0.5
            onTocado: superficie.modelo.pressPanel()
            onConfiguracoes: {
                superficie.modelo.closePanel()
                superficie.modelo.openSettings()
            }
        }
    }

    // A bateria e a energia, ou o brilho, abertos sozinhos pelo ícone na pílula: a seta
    // volta para a Central inteira.
    Component {
        id: soBateria
        Central {
            dados: superficie.modelo.controlCenter
            som: superficie.modelo.sound
            destaque: superficie.modelo.look.accentColor
            so: "battery"
            cor: superficie.modelo.look.glassText
            fundo: superficie.modelo.look.background
            luz: superficie.modelo.look.glassLightOn
            claro: superficie.modelo.look.lightness > 0.5
            onTocado: superficie.modelo.pressPanel()
            onVoltou: superficie.modelo.showWholeControlCenter()
        }
    }
    // A página do Wi-Fi ou a do Bluetooth, aberta sozinha pelo botão na pílula.
    Component {
        id: soWifi
        Central {
            dados: superficie.modelo.controlCenter
            som: superficie.modelo.sound
            destaque: superficie.modelo.look.accentColor
            so: "wifi"
            cor: superficie.modelo.look.glassText
            fundo: superficie.modelo.look.background
            luz: superficie.modelo.look.glassLightOn
            claro: superficie.modelo.look.lightness > 0.5
            onTocado: superficie.modelo.pressPanel()
            onVoltou: superficie.modelo.showWholeControlCenter()
        }
    }
    Component {
        id: soBluetooth
        Central {
            dados: superficie.modelo.controlCenter
            som: superficie.modelo.sound
            destaque: superficie.modelo.look.accentColor
            so: "bluetooth"
            cor: superficie.modelo.look.glassText
            fundo: superficie.modelo.look.background
            luz: superficie.modelo.look.glassLightOn
            claro: superficie.modelo.look.lightness > 0.5
            onTocado: superficie.modelo.pressPanel()
            onVoltou: superficie.modelo.showWholeControlCenter()
        }
    }
    // O mosaico do KWin sozinho, pelo botão dele na pílula (mod: 111503), sem a seta de volta.
    Component {
        id: soMosaico
        Central {
            dados: superficie.modelo.controlCenter
            som: superficie.modelo.sound
            mosaico: superficie.modelo.tiling
            nivel: superficie.modelo.animationLevel
            destaque: superficie.modelo.look.accentColor
            so: "komorebi"
            cor: superficie.modelo.look.glassText
            fundo: superficie.modelo.look.background
            luz: superficie.modelo.look.glassLightOn
            claro: superficie.modelo.look.lightness > 0.5
            onTocado: superficie.modelo.pressPanel()
        }
    }
    Component {
        id: soBrilho
        Central {
            dados: superficie.modelo.controlCenter
            som: superficie.modelo.sound
            destaque: superficie.modelo.look.accentColor
            so: "display"
            cor: superficie.modelo.look.glassText
            fundo: superficie.modelo.look.background
            luz: superficie.modelo.look.glassLightOn
            claro: superficie.modelo.look.lightness > 0.5
            onTocado: superficie.modelo.pressPanel()
            onVoltou: superficie.modelo.showWholeControlCenter()
        }
    }

    Component {
        id: perfis
        Perfis {
            dados: superficie.modelo
            cor: superficie.modelo.look.glassText
            onTocado: superficie.modelo.pressPanel()
            onGerenciar: {
                superficie.modelo.closePanel()
                superficie.modelo.openSettings()
            }
        }
    }

    Component {
        id: painelDoTimer
        PainelDoTimer {
            dados: superficie.modelo.timer
            cor: superficie.modelo.look.glassText
            destaque: superficie.modelo.look.accentColor
            nivel: superficie.modelo.animationLevel
            onTocado: superficie.modelo.pressPanel()
            onFechar: superficie.modelo.closePanel()
        }
    }

    Component {
        id: clima
        Clima {
            dados: superficie.modelo.weather
            cor: superficie.modelo.look.glassText
            destaque: superficie.modelo.look.accentColor
            onTocado: superficie.modelo.pressPanel()
        }
    }

    Component {
        id: anotacoes
        Anotacoes {
            dados: superficie.modelo.notes
            cor: superficie.modelo.look.glassText
            destaque: superficie.modelo.look.accentColor
            // Mod: ListMaxHeight (51235), 62% da tela.
            alturaMaxima: Math.max(320, superficie.height * 0.62 / painel.escala) - 2 * painel.espacoInterno
            aberto: superficie.modelo.openPanel === "notes"
            nivel: superficie.modelo.animationLevel
            onTocado: superficie.modelo.pressPanel()
        }
    }

    Component {
        id: tarefas
        Tarefas {
            dados: superficie.modelo.tasks
            cor: superficie.modelo.look.glassText
            destaque: superficie.modelo.look.accentColor
            alturaMaxima: Math.max(320, superficie.height * 0.62 / painel.escala) - 2 * painel.espacoInterno
            aberto: superficie.modelo.openPanel === "tasks"
            nivel: superficie.modelo.animationLevel
            onTocado: superficie.modelo.pressPanel()
        }
    }

    Component {
        id: pastas
        Pastas {
            dados: superficie.modelo.folders
            cor: superficie.modelo.look.glassText
            destaque: superficie.modelo.look.accentColor
            fundo: superficie.modelo.look.background
            // Mod: Panel::MaxHeight (32061): o que a tela deixa do lado em que o painel sai,
            // menos 12 de cada lado, pelo menos 240; e a largura da tela (Layout, 70820).
            alturaMaxima: Math.max(240, (superficie.modelo.atBottom ? superficie.pilula.y
                                         : superficie.height - superficie.pilula.y - superficie.pilula.height) - 24)
                          / painel.escala - 2 * painel.espacoInterno
            larguraDaTela: superficie.width / painel.escala
            aberto: superficie.modelo.openPanel === "folders"
            nivel: superficie.modelo.animationLevel
            onTocado: superficie.modelo.pressPanel()
        }
    }

    Component {
        id: atalhos
        Atalhos {
            dados: superficie.modelo.shortcuts
            cor: superficie.modelo.look.glassText
            destaque: superficie.modelo.look.accentColor
            // Mod: MaxHeight (32060), o espaço da tela do lado para onde o painel cresce, menos as
            // margens. shortcut: o lado maior, acima ou abaixo da pílula, em vez do lado do painel.
            alturaMaxima: Math.max(240, Math.max(superficie.height - superficie.pilula.y - superficie.pilula.height,
                                                 superficie.pilula.y) / painel.escala - 24) - 2 * painel.espacoInterno
            // Mod 54774: até a tela menos 64.
            larguraMaxima: Math.max(440, superficie.width / painel.escala - 64) - 2 * painel.espacoInterno
            aberto: superficie.modelo.openPanel === "shortcuts"
            nivel: superficie.modelo.animationLevel
            onTocado: superficie.modelo.pressPanel()
        }
    }

    Component {
        id: prateleira
        Prateleira {
            dados: superficie.modelo.shelf
            cor: superficie.modelo.look.glassText
            destaque: superficie.modelo.look.accentColor
            // Mod: Panel::MaxHeight (32060): o que a tela deixa do lado em que o painel sai, menos
            // 12 de cada lado, pelo menos 240.
            alturaMaxima: Math.max(240, (superficie.modelo.atBottom ? superficie.pilula.y
                                         : superficie.height - superficie.pilula.y - superficie.pilula.height) - 24)
                          / painel.escala - 2 * painel.espacoInterno
            aberto: superficie.modelo.openPanel === "shelf"
            nivel: superficie.modelo.animationLevel
            onTocado: superficie.modelo.pressPanel()
        }
    }

    Component {
        id: lancadorDeApps
        Lancador {
            dados: superficie.modelo.launcher
            cor: superficie.modelo.look.glassText
            destaque: superficie.modelo.look.accentColor
            // Mod: ListMaxHeight (51235), 62% da tela.
            alturaMaxima: Math.max(320, superficie.height * 0.62 / painel.escala) - 2 * painel.espacoInterno
            aberto: superficie.modelo.openPanel === "launcher"
            nivel: superficie.modelo.animationLevel
            onTocado: superficie.modelo.pressPanel()
        }
    }

    // O painel das atualizações (mod: UpdatesPanel, 58171): 440 de largura com a margem de 14
    // (kUpdatesWidth, 58169, e padding, 58351); a altura é a que a tela deixa do lado em que o painel sai
    // (MaxHeight, 32061).
    Component {
        id: atualizacoes
        Atualizacoes {
            dados: superficie.modelo.updates
            cor: superficie.modelo.look.glassText
            destaque: superficie.modelo.look.accentColor
            alturaMaxima: Math.max(240, (superficie.modelo.atBottom ? superficie.pilula.y
                                         : superficie.height - superficie.pilula.y - superficie.pilula.height) - 24)
                          / painel.escala - 2 * painel.espacoInterno
            aberto: superficie.modelo.openPanel === "updates"
            nivel: superficie.modelo.animationLevel
            onTocado: superficie.modelo.pressPanel()
        }
    }

    // O painel do uso de IA (mod: AiUsagePanel, 63518): 320 de largura com a margem de 14 (kWidth e
    // padding, 63624 e 63647).
    Component {
        id: usoDeIA
        UsoDeIA {
            dados: superficie.modelo.aiUsage
            cor: superficie.modelo.look.glassText
            destaque: superficie.modelo.look.accentColor
            aberto: superficie.modelo.openPanel === "aiUsage"
            nivel: superficie.modelo.animationLevel
            onTocado: superficie.modelo.pressPanel()
        }
    }

    Component {
        id: comandos
        Comandos {
            dados: superficie.modelo.commands
            cor: superficie.modelo.look.glassText
            destaque: superficie.modelo.look.accentColor
            // Mod: ListMaxHeight (51235), 62% da tela.
            alturaMaxima: Math.max(320, superficie.height * 0.62 / painel.escala) - 2 * painel.espacoInterno
            aberto: superficie.modelo.openPanel === "commands"
            nivel: superficie.modelo.animationLevel
            onTocado: superficie.modelo.pressPanel()
        }
    }

    Component {
        id: pendrives
        Pendrives {
            dados: superficie.modelo.drives
            cor: superficie.modelo.look.glassText
            destaque: superficie.modelo.look.accentColor
            nivel: superficie.modelo.animationLevel
            onTocado: superficie.modelo.pressPanel()
        }
    }

    Component {
        id: idiomaDoTeclado
        IdiomaDoTeclado {
            dados: superficie.modelo.keyboard
            cor: superficie.modelo.look.glassText
            destaque: superficie.modelo.look.accentColor
            nivel: superficie.modelo.animationLevel
            onTocado: superficie.modelo.pressPanel()
        }
    }

    // O menu do layout do mosaico do KWin (mod: KomorebiPanel, 65320).
    Component {
        id: menuDoMosaico
        MenuDoMosaico {
            dados: superficie.modelo.tiling
            cor: superficie.modelo.look.glassText
            destaque: superficie.modelo.look.accentColor
            nivel: superficie.modelo.animationLevel
            onTocado: superficie.modelo.pressPanel()
        }
    }

    Component {
        id: areasDeTrabalho
        AreasDeTrabalho {
            dados: superficie.modelo.desktops
            cor: superficie.modelo.look.glassText
            destaque: superficie.modelo.look.accentColor
            nivel: superficie.modelo.animationLevel
            onTocado: superficie.modelo.pressPanel()
        }
    }

    Component {
        id: papeisDeParede
        PapeisDeParede {
            dados: superficie.modelo.wallpapers
            cor: superficie.modelo.look.glassText
            destaque: superficie.modelo.look.accentColor
            nivel: superficie.modelo.animationLevel
            onTocado: superficie.modelo.pressPanel()
        }
    }

    // O menu do botão de energia (mod: PowerPanel, 49284), com a margem de 6 (Layout, 49519).
    Component {
        id: menuDeEnergia
        MenuDeEnergia {
            dados: superficie.modelo.power
            cor: superficie.modelo.look.glassText
            destaque: superficie.modelo.look.accentColor
            nivel: superficie.modelo.animationLevel
            onTocado: superficie.modelo.pressPanel()
        }
    }

    Component {
        id: lixeira
        Lixeira {
            dados: superficie.modelo.recycleBin
            cor: superficie.modelo.look.glassText
            destaque: superficie.modelo.look.accentColor
            nivel: superficie.modelo.animationLevel
            onTocado: superficie.modelo.pressPanel()
        }
    }

    Component {
        id: uso
        Uso {
            dados: superficie.modelo.usage
            cor: superficie.modelo.look.glassText
            destaque: superficie.modelo.look.accentColor
            nivel: superficie.modelo.animationLevel
            onTocado: superficie.modelo.pressPanel()
        }
    }

    Component {
        id: letras
        Letras {
            dados: superficie.modelo.lyrics
            cor: superficie.modelo.look.glassText
            destaque: superficie.modelo.look.accentColor
            // Mod: Panel::MaxHeight (32061), como o painel das pastas.
            alturaMaxima: Math.max(240, (superficie.modelo.atBottom ? superficie.pilula.y
                                         : superficie.height - superficie.pilula.y - superficie.pilula.height) - 24)
                          / painel.escala - 2 * painel.espacoInterno
            nivel: superficie.modelo.animationLevel
            onTocado: superficie.modelo.pressPanel()
        }
    }

    Component {
        id: midia
        Midia {
            dados: superficie.modelo.media
            som: superficie.modelo.sound
            cor: superficie.modelo.look.glassText
            fundo: superficie.modelo.look.background
            destaque: superficie.modelo.look.highlight
            nivel: superficie.modelo.animationLevel
            onTocado: superficie.modelo.pressPanel()
        }
    }

    // O calendário normal ou em cartão; a vista das agendas e o editor fecham com o painel, e
    // o mês para de deslizar ao abrir e ao fechar.
    Component {
        id: calendario
        Loader {
            id: qualCalendario
            sourceComponent: superficie.modelo.calendar.bigDay ? emCartao : normal
            readonly property bool animando: item !== null && item.animando
            function avancar(segundos) {
                item.avancar(segundos)
            }
            Connections {
                target: superficie
                function onAbertoChanged() {
                    if (qualCalendario.item)
                        qualCalendario.item.fecha()
                }
            }
        }
    }
    Component {
        id: normal
        Calendario {
            dados: superficie.modelo.calendar
            relogios: superficie.modelo.worldClocks
            cor: superficie.modelo.look.glassText
            nivel: superficie.modelo.animationLevel
            onTocado: superficie.modelo.pressPanel()
        }
    }
    Component {
        id: emCartao
        CalendarioCartao {
            dados: superficie.modelo.calendar
            relogios: superficie.modelo.worldClocks
            cor: superficie.modelo.look.glassText
            nivel: superficie.modelo.animationLevel
            onTocado: superficie.modelo.pressPanel()
        }
    }
}
