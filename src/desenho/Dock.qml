// A dock (decisão 0008): uma prateleira arredondada na borda de baixo da tela, com os ícones dos apps
// fixados e, depois de uma linha, os dos outros apps abertos, cada app aberto com um ponto embaixo. O
// clique abre o app, traz a janela dele para a frente ou a minimiza (DockModel::click); o botão do meio
// abre outra janela. Sob o mouse os ícones crescem em onda e a prateleira alarga; um ícone pula quando
// o app abre ou pede atenção (MovimentoDaDock faz as contas).
//
// A superfície tem lugar para a dock no seu maior: a prateleira em repouso, mais a folga dos lados
// (o quanto a fileira alarga), a de cima (o ícone ampliado e o pulo) e a de baixo (até a borda da
// tela). O compositor a centraliza; só `areaDaDock` recebe cliques.
import QtQuick
import Ilha
import "gurim.js" as Gurim

Item {
    id: dock

    // O DockModel e a aparência da ilha principal (as cores do tema dela).
    required property QtObject modelo
    required property QtObject aparencia
    // Gurim OS: a cor do que fica na prateleira (marcas, separador, relógio da barra, ícones em tinta).
    // Segue a faixa de baixo do papel de parede vista através do fundo da própria prateleira; ler
    // `bottomText` refaz a conta quando o papel de parede ou o tema mudam.
    readonly property color tinta: aparencia.bottomText !== undefined && typeof aparencia.readableOn === "function"
                                   ? aparencia.readableOn(prateleira.color, true)
                                   : aparencia.text
    // Bolhas opacas (o nome do app): a cor do tema, o papel de parede não aparece atrás delas.
    readonly property color tintaSolida: aparencia.solidText ?? aparencia.text
    // Quem diz o nível, a velocidade e o limite de quadros das animações (o modelo da ilha principal,
    // aba Animações); sem ele, todas, a 100%, no ritmo da tela.
    property QtObject animacoes: null
    // Quando esta dock está à mostra (DockHiding); sem ele, sempre.
    property QtObject esconder: null
    readonly property bool aMostra: !esconder || esconder.shown
    // De 0 (à mostra) a 1 (escondida sob a borda da tela), pelo tempo de entrar e de sair.
    property real andamento: 0
    readonly property real descida: andamento * andamento * (3 - 2 * andamento) * (alturaDaPrateleira + modelo.bottomGap + acima + 2)
    readonly property int alturaDaPrateleira: tamanho + 2 * respiro
    // Para quem reserva a faixa ("nunca esconder") e para quem vê se há janela sobre a dock.
    readonly property int faixa: alturaDaPrateleira + modelo.bottomGap
    readonly property size repouso: Qt.size(Math.round(prateleiraEmRepouso), alturaDaPrateleira)
    // O botão direito num ícone pede o menu dele: o item e o meio do ícone nesta superfície. Quem abre
    // é a superfície que fica por cima da dock (SobreADock.qml); `pedidos` avisa de cada pedido.
    // O fixado que está sendo arrastado (o id), onde o mouse está na fileira, e a posição entre os
    // fixados em que cairia. Pelo id, não pelo ícone: a dock pode mudar no meio do arrasto. Pela
    // posição do mouse, não pelo quanto andou: ao começar o arrasto a ampliação some e a fileira encolhe.
    property string arrastado: ""
    property real mouseDoArrasto: 0
    readonly property int fixados: itens.filter(item => item.pinned === true).length
    // Os fixados vêm juntos, depois do botão dos apps e da linha dele (quando há).
    readonly property int primeiroFixado: itens.findIndex(item => item.pinned === true)
    // A posição entre os fixados sobre a qual o mouse está.
    function alvoDoArrasto() {
        const primeiro = (movimento.centers[primeiroFixado] ?? 0) + movimento.grow / 2 - rolo.contentX
        return Math.max(0, Math.min(fixados - 1, Math.round((mouseDoArrasto - primeiro) / (tamanho + modelo.iconGap))))
    }
    // Coordenada local do ícone da janela na superfície Wayland desta Dock. O KWin usa essa
    // geometria para animar minimizar/restaurar com o efeito escolhido pelo usuário no Plasma.
    function geometriaDaJanela(windowId) {
        const itemId = modelo.itemIdForWindow(windowId)
        if (!itemId)
            return Qt.rect(0, 0, 0, 0)
        for (let i = 0; i < itens.length; ++i) {
            if (itens[i].kind !== "app" || itens[i].id !== itemId)
                continue
            const delegate = repetidor.itemAt(i)
            if (!delegate)
                return Qt.rect(0, 0, 0, 0)
            const p = delegate.mapToItem(dock, 0, 0)
            return Qt.rect(Math.round(p.x), Math.round(p.y), Math.round(delegate.width), Math.round(delegate.height))
        }
        return Qt.rect(0, 0, 0, 0)
    }
    // `janelasDoMenu`: em vez do menu, a lista das janelas do app (o clique num app com várias).
    property string menuPedido: ""
    property real centroDoMenu: 0
    property bool janelasDoMenu: false
    property int pedidos: 0
    function pedeMenu(id, centro, janelas) {
        menuPedido = id
        centroDoMenu = centro
        janelasDoMenu = janelas
        pedidos++
    }
    // O tamanho da tela desta dock, para a largura máxima.
    property size tela: Qt.size(1920, 1080)

    readonly property var itens: modelo.items
    readonly property int quantos: itens.length
    readonly property int tamanho: modelo.iconSize
    // O respiro entre os ícones e a beira da prateleira; a linha separadora ocupa um respiro de largura.
    readonly property int respiro: Math.max(4, Math.round(tamanho / 6))
    // A largura dos ícones em repouso, com os espaços (a linha separadora ocupa um respiro).
    readonly property real fileiraEmRepouso: {
        let largura = Math.max(0, quantos - 1) * modelo.iconGap
        for (const item of itens)
            largura += item.kind === "separator" ? respiro : tamanho
        return largura
    }
    readonly property real limite: Math.max(tamanho + 2 * respiro, tela.width * modelo.maxWidthShare)
    // O que passou da largura máxima rola com a roda do mouse, e aí nada cresce.
    readonly property bool sobra: fileiraEmRepouso + 2 * respiro > limite + 0.5
    // Gurim OS (layout Gurim 11): a barra vai de um lado a outro da tela, deixando a folga da
    // borda de baixo também dos lados e o alcance da sombra, para caber na superfície.
    readonly property bool barra: modelo.bar
    readonly property real larguraDaBarra: Math.max(tamanho + 2 * respiro,
                                                   tela.width - 2 * (sombra.alcance + Math.max(8, modelo.bottomGap)))
    readonly property real prateleiraEmRepouso: barra ? Math.max(Math.min(fileiraEmRepouso + 2 * respiro, limite), larguraDaBarra)
                                                     : Math.min(fileiraEmRepouso + 2 * respiro, limite)
    // Na barra, os ícones ficam no meio dela.
    readonly property real recuoDaFileira: barra ? Math.max(0, (prateleiraEmRepouso - 2 * respiro - fileiraEmRepouso) / 2) : 0
    // Também não cresce a dock que, alargada, não caberia na tela.
    readonly property real ampliacao: barra || sobra || prateleiraEmRepouso + (modelo.magnification - 1)
                                               * Math.min(modelo.magnificationRange + tamanho, quantos * tamanho) > tela.width
                                      ? 1 : modelo.magnification
    // Mod: kDockBounce, 5148: o pulo mais alto sobe 55% do ícone.
    readonly property real alturaDoPulo: tamanho * 0.55
    // Gurim OS: com o nome do app sob o mouse ligado, a folga de cima também leva o rótulo.
    readonly property int alturaDoRotulo: modelo.labels ? 30 : 0
    readonly property int folgaDeCima: Math.ceil(tamanho * (ampliacao - 1) + alturaDoPulo) + alturaDoRotulo
    // O ícone sob o mouse, para o rótulo com o nome (null: nenhum).
    property Item appSobMouse: null
    // O mais que a fileira alarga: a onda inteira sob o mouse, nunca mais que todos os ícones no máximo.
    // E, no mínimo, o que a sombra do vidro sai da prateleira.
    readonly property int folgaDosLados: Math.max(sombra.alcance, Math.ceil((ampliacao - 1)
                                                   * Math.min(modelo.magnificationRange + tamanho, quantos * tamanho) / 2))
    readonly property bool comItens: quantos > 0
    readonly property real velocidade: animacoes ? animacoes.animationSpeed / 100 : 1

    // O quanto o maior ícone ampliado passa da prateleira agora (o pulo não aumenta a área de clique).
    readonly property int acima: Math.ceil(Math.max(0, (Math.max(1, ...movimento.scales) - 1) * tamanho - respiro))
    // Onde a superfície recebe cliques: a prateleira e o que os ícones passam dela; o resto (a folga
    // até a borda, os lados, o que sobra em cima) deixa o clique passar.
    // Escondida, só a borda que a traz de volta. À mostra numa dock que se esconde, vai até a borda da
    // tela: o mouse parado na última linha, que a trouxe, não pode ficar fora dela.
    readonly property rect areaDaDock: aMostra
        ? Qt.rect(Math.floor(prateleira.x), folgaDeCima - acima, Math.ceil(prateleira.width),
                  alturaDaPrateleira + acima + (esconder && esconder.hides ? modelo.bottomGap : 0))
        : Qt.rect(Math.floor(prateleira.x), height - esconder.revealHeight, Math.ceil(prateleira.width), esconder.revealHeight)
    readonly property bool mouseNaDock: ponteiro.hovered && ponteiro.point.position.x >= areaDaDock.x
                                        && ponteiro.point.position.x <= areaDaDock.x + areaDaDock.width
                                        && ponteiro.point.position.y >= areaDaDock.y
                                        && ponteiro.point.position.y <= areaDaDock.y + areaDaDock.height

    // A forma que o KWin desfoca (glass_region.h): a prateleira, com os cantos dela.
    readonly property var formasDoVidro: comItens && andamento < 1
        ? [{x: prateleira.x, y: prateleira.y, largura: prateleira.width, altura: prateleira.height, raio: prateleira.radius,
            ombro: -1, esquerda: false, direita: false, opacidade: 1}]
        : []

    width: Math.max(1, Math.round(prateleiraEmRepouso) + 2 * folgaDosLados)
    height: folgaDeCima + tamanho + 2 * respiro + modelo.bottomGap

    // Um quadro das animações: `segundos` do relógio, na velocidade escolhida.
    function avancar(segundos) {
        movimento.advance(segundos * velocidade)
        if (esconder)
            esconder.advance(segundos) // as esperas são do usuário: não mudam com a velocidade
        const alvo = aMostra ? 0 : 1
        if (andamento !== alvo) {
            const duracao = esconder ? (aMostra ? esconder.showSeconds : esconder.hideSeconds) : 0
            const passo = duracao > 0 && !(animacoes && animacoes.animationLevel >= 2) ? segundos * velocidade / duracao : 1
            andamento = aMostra ? Math.max(0, andamento - passo) : Math.min(1, andamento + passo)
        }
    }
    // Um instante depois, por atribuição: o mouse na área mostra a dock, e mostrada a área muda; como
    // ligação o Qt avisava de laço.
    function avisaDoMouse() {
        if (esconder)
            esconder.hovered = mouseNaDock
    }
    onMouseNaDockChanged: Qt.callLater(avisaDoMouse)

    MovimentoDaDock {
        id: movimento
        keys: dock.itens.map(item => item.kind === "separator" ? "" : item.id)
        widths: dock.itens.map(item => item.kind === "separator" ? dock.respiro : dock.tamanho)
        gap: dock.modelo.iconGap
        magnification: dock.ampliacao
        range: dock.modelo.magnificationRange
        level: dock.animacoes ? dock.animacoes.animationLevel : 0
        hovering: dock.mouseNaDock && dock.aMostra && dock.arrastado === "" // arrastando, nada amplia
        // Contado da beira esquerda da fileira em repouso.
        mouseX: ponteiro.point.position.x - (dock.folgaDosLados + dock.respiro - rolo.contentX)
    }
    Connections {
        target: dock.modelo
        function onBounceRequested(id, grupos) { movimento.bounce(id, grupos) }
        function onBounceSettled(id) { movimento.settle(id) }
        // 1: pula; 2: a dock está escondida e só o ícone espia (DockHiding::Asked).
        function onAttentionRequested(id) {
            const pedido = dock.esconder ? dock.esconder.attention() : 1
            if (pedido === 1)
                movimento.bounce(id, 1)
            else if (pedido === 2)
                movimento.peek(id)
        }
    }
    // No ritmo da tela, a FrameAnimation; com um limite de quadros, o próprio relógio (como na ilha).
    RelogioDeQuadros {
        id: quadros
        limit: dock.animacoes ? dock.animacoes.frameLimit : 0
        running: movimento.moving || dock.andamento !== (dock.aMostra ? 0 : 1) || (dock.esconder !== null && dock.esconder.waiting)
        onFrame: segundos => dock.avancar(segundos)
    }
    FrameAnimation {
        id: telaDosQuadros
        function acerta() { running = quadros.running && quadros.limit === 0 }
        Component.onCompleted: acerta()
        onTriggered: dock.avancar(quadros.tick(frameTime))
    }
    Connections {
        target: quadros
        function onChanged() { Qt.callLater(telaDosQuadros.acerta) }
    }

    HoverHandler {
        id: ponteiro
    }

    // O vidro da dock é sempre o mesmo, com a luz e a sombra, sem depender das opções de vidro da ilha.
    // A sombra some com a dock que desce: escondida, não sobra um risco na borda da tela.
    SombraDoVidro {
        id: sombra
        objectName: "sombraDaDock"
        forma: Qt.rect(prateleira.x, prateleira.y, prateleira.width, prateleira.height)
        raio: prateleira.radius
        quanto: dock.comItens ? 1 - dock.andamento : 0
    }
    Rectangle {
        id: prateleira
        objectName: "prateleiraDaDock"
        // Alarga igual para os dois lados com os ícones que crescem.
        x: dock.folgaDosLados - movimento.grow / 2
        y: dock.folgaDeCima + dock.descida
        width: dock.prateleiraEmRepouso + movimento.grow
        height: dock.alturaDaPrateleira
        readonly property bool segueIlha: dock.modelo.glassStyle === 1
        // "Vidro da Ilha" (Gurim OS): o vidro fino da Skill, igual ao da ilha de cima: canto de 4 px,
        // borda de 1 px, a tinta fosca da ilha (o fundo dela a 45%, mais desfocado à vista) e sem o
        // brilho grosso do Liquid Glass. Sem o visual do Gurim, os cantos seguem os da ilha.
        radius: segueIlha
            ? (dock.aparencia.gurim ? 4 : Math.min(height / 2, 4 + (height / 2 - 4) * dock.aparencia.cornerShare))
            : Math.min(dock.modelo.corner, height / 2)
        // O estilo atual preserva a tinta que já existia.
        color: segueIlha ? dock.aparencia.frostedFill
                         : Qt.alpha(dock.aparencia.solidBackground, dock.modelo.backgroundOpacity)
        border.width: segueIlha ? 1 : 0
        border.color: segueIlha ? dock.aparencia.edge : "transparent"
        Vidro {
            objectName: "vidroDaDock"
            anchors.fill: parent
            visible: !prateleira.segueIlha
            aparencia: dock.aparencia
            raio: prateleira.radius
            luz: true
            borda: 1
            grande: 1
            pequeno: false
        }
        // No vidro fino, só um fio de luz no alto (a borda de cima um pouco mais clara), como os cards da Skill.
        Rectangle {
            visible: prateleira.segueIlha
            x: prateleira.radius
            y: 1
            width: parent.width - 2 * prateleira.radius
            height: 1
            color: Qt.alpha(dock.tinta, 0.10)
        }
    }

    // Os ícones, cada um no seu lugar de agora. Só há recorte quando a fileira não coube: aí ela rola.
    Item {
        id: rolo
        objectName: "roloDaDock"
        readonly property bool sobra: dock.sobra
        property real contentX: 0
        readonly property real ateOnde: Math.max(0, dock.fileiraEmRepouso - width)
        onAteOndeChanged: contentX = Math.min(contentX, ateOnde)
        x: prateleira.x + dock.respiro + dock.recuoDaFileira
        y: 0
        width: prateleira.width - 2 * dock.respiro - 2 * dock.recuoDaFileira
        height: dock.height
        clip: sobra

        Repeater {
            id: repetidor
            // Pela posição, não pela lista: os ícones não são refeitos a cada mudança (a janela em foco
            // muda, um app abre), e um clique ou um arrasto em curso não se perde. Só o fim cresce e encolhe.
            model: ListModel {
                id: posicoes
                readonly property int quantos: dock.quantos
                function acerta() {
                    while (count < quantos)
                        append({})
                    while (count > quantos)
                        remove(count - 1)
                }
                onQuantosChanged: acerta()
                Component.onCompleted: acerta()
            }
            delegate: Item {
                id: app
                required property int index
                readonly property var modelData: dock.itens[index] ?? ({kind: "separator"})
                readonly property bool separador: modelData.kind === "separator"
                readonly property real escala: movimento.scales[index] ?? 1
                readonly property real centro: movimento.centers[index] ?? 0
                readonly property real salto: (movimento.lifts[index] ?? 0) * dock.alturaDoPulo
                // Espiando de uma dock escondida, o ícone sobe até ficar 10 px acima da borda da tela
                // (mod: kAttentionRestGap, 12698).
                readonly property real espia: (movimento.peeks[index] ?? 0)
                                              * Math.max(0, dock.descida - dock.respiro - dock.modelo.bottomGap + 10)
                objectName: separador ? "separadorDaDock" : "appDaDock:" + modelData.id
                width: separador ? dock.respiro : dock.tamanho * escala
                height: dock.tamanho * (separador ? 1 : escala)
                // A fileira alarga para os dois lados: metade do que cresceu já está na prateleira.
                readonly property bool arrastando: !separador && dock.arrastado !== "" && modelData.id === dock.arrastado
                z: arrastando ? 1 : 0
                opacity: arrastando ? 0.85 : 1
                x: arrastando ? dock.mouseDoArrasto - width / 2 : centro + movimento.grow / 2 - width / 2 - rolo.contentX
                // Cresce para cima, da base, que fica no lugar; o pulo o tira do chão.
                y: dock.folgaDeCima + dock.respiro + dock.tamanho - height - salto + dock.descida - espia

                Rectangle {
                    visible: app.separador
                    anchors.centerIn: parent
                    width: 1
                    height: Math.round(parent.height * 0.7)
                    color: Qt.alpha(dock.tinta, 0.25)
                }
                // Desenhado no maior tamanho e reduzido: a imagem é pedida uma vez, não a cada quadro.
                IconeDoApp {
                    visible: !app.separador
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    width: Math.ceil(dock.tamanho * dock.modelo.magnification)
                    height: width
                    transformOrigin: Item.Bottom
                    scale: dock.tamanho * app.escala / width * (toque.pressed ? 0.9 : 1) * zoomDaBarra
                    // Gurim 11: a barra não amplia a fileira (a onda da dock); o ícone sob o mouse cresce
                    // um pouco, sozinho, da base.
                    property real zoomDaBarra: dock.barra && toque.containsMouse && dock.arrastado === "" ? 1.12 : 1
                    Behavior on zoomDaBarra {
                        NumberAnimation { duration: 140; easing.type: Easing.OutCubic }
                    }
                    fonte: app.separador ? "" : app.modelData.icon
                    nome: app.separador ? "" : app.modelData.name
                    tinta: dock.tinta
                }
                // Arrastar arquivo sobre um app aberto traz uma janela dele à frente após uma pausa.
                Timer {
                    id: ativarAoArrastar
                    interval: 650
                    onTriggered: {
                        if (soltarNoApp.containsDrag && app.modelData.open)
                            dock.modelo.activateOpenWindow(app.index)
                    }
                }
                DropArea {
                    id: soltarNoApp
                    objectName: "soltarNoApp:" + (app.separador ? "" : app.modelData.id)
                    anchors.fill: parent
                    enabled: !app.separador && app.modelData.kind === "app" && app.modelData.open
                             && dock.modelo.dropActivate
                    onEntered: arrasto => {
                        arrasto.accepted = arrasto.hasUrls
                        if (arrasto.hasUrls)
                            ativarAoArrastar.restart()
                    }
                    onExited: ativarAoArrastar.stop()
                    onDropped: solto => {
                        ativarAoArrastar.stop()
                        solto.accepted = false
                    }
                }
                Rectangle {
                    visible: soltarNoApp.containsDrag
                    anchors.fill: parent
                    anchors.margins: -3
                    radius: Gurim.raio(10, width, height)
                    color: Qt.alpha(dock.aparencia.accentColor, 0.18)
                }
                // Arquivos soltos na lixeira vão para a lixeira.
                DropArea {
                    id: soltar
                    objectName: "soltarNaLixeira"
                    anchors.fill: parent
                    enabled: !app.separador && app.modelData.kind === "trash"
                    onEntered: (arrasto) => arrasto.accepted = arrasto.hasUrls
                    onDropped: (solto) => {
                        if (solto.hasUrls) {
                            dock.modelo.dropOnTrash(solto.urls)
                            solto.accept()
                        }
                    }
                }
                Rectangle {
                    visible: soltar.containsDrag
                    anchors.fill: parent
                    anchors.margins: -3
                    radius: Gurim.raio(10, width, height)
                    color: Qt.alpha(dock.tinta, 0.18)
                }
                // A marca do app aberto, no respiro sob o ícone; fica no chão quando o ícone pula. Gurim OS:
                // cinco estilos (aba Dock): ponto, traço, um ponto por janela, brilho, traço que cresce
                // no app em foco.
                Item {
                    id: marca
                    objectName: "pontoDaDock:" + (app.separador ? "" : app.modelData.id)
                    readonly property int estilo: dock.modelo.indicator ?? 0
                    readonly property bool emFoco: !app.separador && app.modelData.active === true
                    readonly property int lado: Math.max(3, Math.round(dock.tamanho / 12))
                    visible: !app.separador && app.modelData.open && dock.modelo.dots
                    width: app.width
                    height: lado
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: parent.height + app.salto + Math.max(0, Math.round((dock.respiro - height) / 2))

                    // 0: ponto
                    Rectangle {
                        visible: marca.estilo === 0
                        anchors.centerIn: parent
                        width: marca.lado
                        height: width
                        radius: width / 2
                        color: dock.tinta
                    }
                    // 1: traço; 4: traço que cresce e pega a cor de destaque no app em foco
                    Rectangle {
                        visible: marca.estilo === 1 || marca.estilo === 4
                        anchors.centerIn: parent
                        height: Math.max(3, Math.round(marca.lado * 0.8))
                        radius: height / 2
                        width: marca.estilo === 4 && marca.emFoco ? Math.round(dock.tamanho * 0.42)
                                                                    : Math.round(dock.tamanho * (marca.estilo === 4 ? 0.16 : 0.26))
                        color: marca.estilo === 4 && marca.emFoco ? dock.aparencia.accentColor : dock.tinta
                        opacity: marca.estilo === 4 && !marca.emFoco ? 0.6 : 1
                        Behavior on width {
                            enabled: (dock.animacoes?.animationLevel ?? 0) < 2
                            NumberAnimation { duration: 220; easing.type: Easing.OutCubic }
                        }
                        Behavior on color { ColorAnimation { duration: 220 } }
                    }
                    // 2: um ponto por janela (até três)
                    Row {
                        visible: marca.estilo === 2
                        anchors.centerIn: parent
                        spacing: Math.max(2, Math.round(marca.lado * 0.8))
                        Repeater {
                            model: Math.min(3, Math.max(1, app.separador ? 1 : (app.modelData.windows ?? 1)))
                            Rectangle {
                                width: marca.lado
                                height: width
                                radius: width / 2
                                color: dock.tinta
                            }
                        }
                    }
                    // 3: brilho, uma luz suave sob o ícone (mais forte no app em foco)
                    Rectangle {
                        visible: marca.estilo === 3
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.verticalCenter: parent.verticalCenter
                        width: Math.round(dock.tamanho * 0.7)
                        height: Math.max(4, marca.lado + 1)
                        radius: height / 2
                        opacity: marca.emFoco ? 0.95 : 0.55
                        gradient: Gradient {
                            orientation: Gradient.Horizontal
                            GradientStop { position: 0.0; color: Qt.alpha(dock.aparencia.accentColor, 0) }
                            GradientStop { position: 0.5; color: dock.aparencia.accentColor }
                            GradientStop { position: 1.0; color: Qt.alpha(dock.aparencia.accentColor, 0) }
                        }
                        Behavior on opacity { NumberAnimation { duration: 200 } }
                    }
                }
                MouseArea {
                    id: toque
                    anchors.fill: parent
                    enabled: !app.separador
                    // O zoom do ícone na barra do Gurim 11 e o nome do app sob o mouse (Gurim OS).
                    hoverEnabled: dock.barra || dock.modelo.labels
                    onContainsMouseChanged: {
                        if (containsMouse)
                            dock.appSobMouse = app
                        else if (dock.appSobMouse === app)
                            dock.appSobMouse = null
                    }
                    acceptedButtons: Qt.LeftButton | Qt.MiddleButton | Qt.RightButton
                    // Arrastar um fixado para os lados muda a ordem dele (a partir de 10 px, para o clique
                    // não virar arrasto).
                    property real apertouEm: 0
                    property bool arrastou: false
                    onPressed: (clique) => {
                        dock.appSobMouse = null // o clique abre o app ou um menu: o rótulo sai
                        apertouEm = mapToItem(dock, clique.x, 0).x
                        arrastou = false
                    }
                    onPositionChanged: (mouse) => {
                        if (!(pressedButtons & Qt.LeftButton) || app.modelData.pinned !== true)
                            return
                        if (dock.arrastado === "" && Math.abs(mapToItem(dock, mouse.x, 0).x - apertouEm) > 10) {
                            dock.arrastado = app.modelData.id
                            arrastou = true
                        }
                        if (dock.arrastado === app.modelData.id)
                            dock.mouseDoArrasto = mapToItem(rolo, mouse.x, 0).x
                    }
                    onReleased: {
                        if (dock.arrastado !== "" && arrastou)
                            dock.modelo.movePin(dock.arrastado, dock.alvoDoArrasto())
                        if (arrastou)
                            dock.arrastado = ""
                    }
                    onCanceled: dock.arrastado = ""
                    onClicked: (clique) => {
                        if (arrastou)
                            return
                        const centro = app.mapToItem(dock, app.width / 2, 0).x
                        if (app.modelData.kind === "launcher")
                            // a grade ou o menu de apps; no clique direito, a troca entre os dois
                            dock.pedeMenu(clique.button === Qt.RightButton ? "botaoDosApps" : app.modelData.id, centro, false)
                        else if (clique.button === Qt.RightButton)
                            dock.pedeMenu(app.modelData.id, centro, false)
                        else if (clique.button === Qt.MiddleButton)
                            dock.modelo.newWindow(app.index)
                        else if ((app.modelData.windows ?? 0) > 1)
                            dock.pedeMenu(app.modelData.id, centro, true) // várias janelas: escolhe pelo título
                        else
                            dock.modelo.click(app.index)
                    }
                }
            }
        }
    }
    // Gurim OS: o nome do app sob o mouse, acima do ícone (acompanha a onda e o pulo). Sem entrada: o
    // clique passa.
    Rectangle {
        id: rotulo
        objectName: "rotuloDaDock"
        readonly property Item alvo: dock.appSobMouse
        readonly property string nome: alvo && !alvo.separador ? (alvo.modelData.name ?? "") : ""
        readonly property bool aMostra: dock.modelo.labels && nome !== "" && dock.arrastado === "" && dock.aMostra
        property string texto: ""
        onNomeChanged: if (nome !== "") texto = nome
        visible: opacity > 0
        opacity: aMostra ? 1 : 0
        Behavior on opacity {
            enabled: (dock.animacoes?.animationLevel ?? 0) < 2
            NumberAnimation { duration: rotulo.aMostra ? 140 : 90; easing.type: Easing.OutCubic }
        }
        z: 10
        width: Math.ceil(textoDoRotulo.implicitWidth) + 20
        height: 24
        radius: dock.aparencia.gurim ? 6 : height / 2
        color: Qt.alpha(dock.aparencia.solidBackground, 0.92)
        border.width: 1
        border.color: dock.aparencia.edge
        x: alvo ? Math.round(Math.max(2, Math.min(dock.width - width - 2,
                                                   rolo.x + alvo.x + alvo.width / 2 - width / 2))) : x
        y: alvo ? Math.round(Math.max(2, alvo.y - height - 8)) : y
        Text {
            id: textoDoRotulo
            anchors.centerIn: parent
            text: rotulo.texto
            color: dock.tintaSolida
            font.pixelSize: 12
            font.weight: Font.Medium
            elide: Text.ElideRight
            maximumLineCount: 1
        }
    }
    // Onde o fixado arrastado cairia: uma linha no espaço entre os ícones.
    Rectangle {
        visible: dock.arrastado !== ""
        readonly property int de: dock.itens.findIndex(item => item.id === dock.arrastado)
        readonly property int para: de < 0 ? 0 : (dock.mouseDoArrasto, movimento.centers, dock.alvoDoArrasto())
        objectName: "marcaDoArrasto"
        width: 2
        height: dock.tamanho
        radius: 1
        color: dock.tinta
        // Ao lado do ícone que hoje ocupa o lugar: depois dele se o arrastado vem de antes, antes se vem de depois.
        x: rolo.x - rolo.contentX + movimento.grow / 2 + (movimento.centers[dock.primeiroFixado + para] ?? 0)
           + (dock.primeiroFixado + para > de ? 1 : -1) * (dock.tamanho + dock.modelo.iconGap) / 2 - 1
        y: dock.folgaDeCima + dock.respiro + dock.descida
    }
    // --- Gurim OS, layout Gurim 11: o botão G e a busca à esquerda; o estado e o relógio à direita ---
    // O G abre a grade de apps; o campo abre a busca (apps, arquivos, configurações e a web) e o
    // estado abre a central de controle, as duas em SobreADock.qml, apoiadas na ponta da barra.
    readonly property QtObject ilha: animacoes // o IslandModel da ilha principal (nos testes, talvez nada)
    property date agora: new Date()
    Timer {
        running: ladosDaBarra.visible
        interval: 1000
        repeat: true
        triggeredOnStart: true
        onTriggered: dock.agora = new Date()
    }
    FontLoader {
        id: interDaBarra
        source: "fontes/InterVariable.ttf"
    }
    Item {
        id: ladosDaBarra
        objectName: "ladosDaBarra"
        visible: dock.barra && dock.comItens
        x: prateleira.x
        y: prateleira.y
        width: prateleira.width
        height: prateleira.height
        readonly property color tinta: dock.tinta
        readonly property string mono: Gurim.fonteDoRotulo(interDaBarra.font.family)
        readonly property int recuo: dock.respiro + 2

        Rectangle {
            id: botaoG
            objectName: "botaoGDaBarra"
            x: ladosDaBarra.recuo
            anchors.verticalCenter: parent.verticalCenter
            width: dock.tamanho
            height: dock.tamanho
            radius: Gurim.raio(6, width, height)
            readonly property color cor: dock.aparencia.accentColor
            // Gurim OS: com o menu de apps, este é o botão dele, com o logo; a energia fica no clique direito.
            readonly property bool doMenu: dock.modelo.appMenu
            color: doMenu ? Qt.alpha(ladosDaBarra.tinta, toqueDoG.pressed ? 0.18 : toqueDoG.containsMouse ? 0.12 : 0) : toqueDoG.pressed ? Qt.darker(cor, 1.15) : toqueDoG.containsMouse ? Qt.lighter(cor, 1.08) : cor
            Accessible.role: Accessible.Button
            // Gurim OS: o botão de energia abre o menu de energia (com o atalho para todos os apps); o clique direito, a grade.
            Accessible.name: doMenu ? qsTr("Menu de apps") : qsTr("Energia e apps")
            Image {
                anchors.centerIn: parent
                visible: botaoG.doMenu
                width: Math.round(dock.tamanho * 0.82)
                height: width
                sourceSize: Qt.size(width * 2, height * 2)
                source: botaoG.doMenu ? "image://app/gurim-logo" : ""
            }
            Icone {
                visible: !botaoG.doMenu
                anchors.centerIn: parent
                nome: "power"
                tamanho: Math.round(dock.tamanho * 0.55)
                readonly property color fundo: botaoG.cor
                cor: 0.299 * fundo.r + 0.587 * fundo.g + 0.114 * fundo.b > 0.6 ? "#14170f" : "white"
            }
            MouseArea {
                id: toqueDoG
                anchors.fill: parent
                hoverEnabled: true
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                onClicked: (clique) => dock.pedeMenu((clique.button === Qt.RightButton) !== botaoG.doMenu ? "launcher" : "energia",
                                                     botaoG.mapToItem(dock, 0, 0).x, false)
            }
        }
        Rectangle {
            id: campoDaBarra
            objectName: "buscaDaBarra"
            anchors.left: botaoG.right
            anchors.leftMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            width: Math.round(Math.min(240, Math.max(140, dock.tela.width * 0.13)))
            height: dock.tamanho
            radius: Gurim.raio(6, width, height)
            color: Qt.alpha(ladosDaBarra.tinta, toqueDaBusca.containsMouse ? 0.10 : 0.06)
            border.width: 1
            border.color: Qt.alpha(ladosDaBarra.tinta, 0.14)
            Accessible.role: Accessible.Button
            Accessible.name: qsTr("Pesquisar apps e arquivos")
            Text {
                anchors.verticalCenter: parent.verticalCenter
                x: 10
                width: parent.width - 20
                elide: Text.ElideRight
                text: qsTr("Pesquisar apps e arquivos")
                color: ladosDaBarra.tinta
                opacity: 0.75
                font.family: interDaBarra.font.family
                font.pixelSize: 13
            }
            MouseArea {
                id: toqueDaBusca
                anchors.fill: parent
                hoverEnabled: true
                onClicked: dock.pedeMenu("busca", campoDaBarra.mapToItem(dock, 0, 0).x - botaoG.width - 8, false)
            }
        }

        // Gurim OS: os ícones da bandeja (item "bandeja" da barra), à esquerda do estado. O clique vai ao
        // aplicativo; o direito abre o menu dele; o do meio, como na ilha, fixa ou solta.
        Row {
            id: bandejaDaBarra
            objectName: "bandejaDaBarra"
            readonly property QtObject bandeja: dock.ilha ? dock.ilha.tray : null
            readonly property var icones: bandeja ? bandeja.items.concat(bandeja.more) : []
            visible: estado.tem("bandeja") && icones.length > 0
            anchors.right: fundoDoEstado.left
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            spacing: 2
            Repeater {
                model: bandejaDaBarra.visible ? bandejaDaBarra.icones : []
                delegate: Rectangle {
                    id: iconeDaBandeja
                    required property var modelData
                    objectName: "bandejaDaBarra:" + modelData.id
                    width: Math.round(dock.tamanho * 0.8)
                    height: width
                    radius: Gurim.raio(6, width, height)
                    color: toqueDaBandeja.containsMouse ? Qt.alpha(ladosDaBarra.tinta, 0.10) : "transparent"
                    Accessible.role: Accessible.Button
                    Accessible.name: modelData.name
                    Image {
                        anchors.centerIn: parent
                        width: 18
                        height: 18
                        sourceSize: Qt.size(36, 36)
                        source: iconeDaBandeja.modelData.icon
                    }
                    MouseArea {
                        id: toqueDaBandeja
                        anchors.fill: parent
                        hoverEnabled: true
                        acceptedButtons: Qt.LeftButton | Qt.RightButton | Qt.MiddleButton
                        onClicked: (clique) => {
                            const p = iconeDaBandeja.mapToGlobal(iconeDaBandeja.width / 2, 0)
                            const b = bandejaDaBarra.bandeja
                            if (clique.button === Qt.RightButton)
                                b.contextClick(iconeDaBandeja.modelData.id, Math.round(p.x), Math.round(p.y))
                            else if (clique.button === Qt.MiddleButton)
                                b.togglePin(iconeDaBandeja.modelData.id)
                            else
                                b.activate(iconeDaBandeja.modelData.id, Math.round(p.x), Math.round(p.y))
                        }
                        onWheel: (roda) => bandejaDaBarra.bandeja.wheel(iconeDaBandeja.modelData.id,
                                                                         roda.angleDelta.x, roda.angleDelta.y)
                    }
                }
            }
        }

        // O estado: o processador, a rede, o som (e a bateria, quando há) e o relógio com a data.
        Rectangle {
            id: fundoDoEstado
            anchors.fill: estado
            anchors.margins: -6
            radius: Gurim.raio(6, width, height)
            visible: toqueDoEstado.containsMouse
            color: Qt.alpha(ladosDaBarra.tinta, 0.08)
        }
        Row {
            id: estado
            objectName: "estadoDaBarra"
            anchors.right: cantoDaAreaDeTrabalho.visible ? cantoDaAreaDeTrabalho.left : parent.right
            anchors.rightMargin: cantoDaAreaDeTrabalho.visible ? 12 : ladosDaBarra.recuo + 6
            anchors.verticalCenter: parent.verticalCenter
            spacing: 16
            readonly property QtObject central: dock.ilha ? dock.ilha.controlCenter : null
            readonly property QtObject som: dock.ilha ? dock.ilha.sound : null
            readonly property QtObject uso: dock.ilha ? dock.ilha.usage : null
            readonly property QtObject midia: dock.ilha ? dock.ilha.media : null
            readonly property QtObject clima: dock.ilha ? dock.ilha.weather : null
            // O que o usuário escolheu mostrar (clique direito aqui: os itens da barra).
            function tem(chave) { return dock.modelo.barItems.indexOf(chave) >= 0 }
            Row {
                objectName: "midiaDaBarra"
                visible: estado.tem("midia") && estado.midia !== null && estado.midia.present
                anchors.verticalCenter: parent.verticalCenter
                spacing: 6
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: estado.midia && estado.midia.playing ? "▶" : "❚❚"
                    color: dock.aparencia.accentColor
                    font.pixelSize: 9
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    width: Math.min(implicitWidth, 180)
                    elide: Text.ElideRight
                    text: estado.midia ? estado.midia.title : ""
                    color: ladosDaBarra.tinta
                    font.family: interDaBarra.font.family
                    font.pixelSize: 12
                }
            }
            Text {
                objectName: "climaDaBarra"
                visible: estado.tem("clima") && estado.clima !== null && estado.clima.valid
                anchors.verticalCenter: parent.verticalCenter
                text: estado.clima ? estado.clima.skyEmoji + " " + estado.clima.temperatureText : ""
                color: ladosDaBarra.tinta
                font.family: interDaBarra.font.family
                font.pixelSize: 13
            }
            Repeater {
                // Os monitores de desempenho, no mono dos rótulos.
                model: [{chave: "cpu", rotulo: "CPU"}, {chave: "ram", rotulo: "RAM"}, {chave: "vram", rotulo: "VRAM"}]
                delegate: Text {
                    required property var modelData
                    objectName: modelData.chave + "DaBarra"
                    visible: estado.tem(modelData.chave) && estado.uso !== null
                    anchors.verticalCenter: parent.verticalCenter
                    text: modelData.rotulo + " " + (!estado.uso ? "" : modelData.chave === "cpu" ? estado.uso.cpuText
                                                    : modelData.chave === "ram" ? estado.uso.ramText : estado.uso.vramText)
                    color: ladosDaBarra.tinta
                    opacity: 0.75
                    font.family: ladosDaBarra.mono
                    font.pixelSize: 11
                }
            }
            Column {
                objectName: "velocidadeDaBarra"
                visible: estado.tem("velocidade") && estado.uso !== null
                anchors.verticalCenter: parent.verticalCenter
                Text {
                    text: estado.uso ? estado.uso.netUp : ""
                    color: ladosDaBarra.tinta
                    opacity: 0.75
                    font.family: ladosDaBarra.mono
                    font.pixelSize: 10
                }
                Text {
                    text: estado.uso ? estado.uso.netDown : ""
                    color: ladosDaBarra.tinta
                    opacity: 0.75
                    font.family: ladosDaBarra.mono
                    font.pixelSize: 10
                }
            }
            Text {
                objectName: "redeDaBarra"
                visible: estado.tem("rede") && estado.central !== null && (estado.central.wifiAvailable || estado.central.wiredAvailable)
                readonly property bool cabo: estado.central !== null && estado.central.wiredConnected
                readonly property bool conectado: cabo || (estado.central !== null && estado.central.wifiName !== "")
                anchors.verticalCenter: parent.verticalCenter
                text: cabo ? qsTr("Cabo") : qsTr("Wi-Fi")
                color: ladosDaBarra.tinta
                opacity: conectado ? 1 : 0.45
                font.family: interDaBarra.font.family
                font.pixelSize: 13
            }
            Text {
                objectName: "somDaBarra"
                visible: estado.tem("som") && estado.som !== null && estado.som.available
                anchors.verticalCenter: parent.verticalCenter
                text: estado.som ? (estado.som.muted ? qsTr("Mudo") : estado.som.percentText) : ""
                color: ladosDaBarra.tinta
                font.family: interDaBarra.font.family
                font.pixelSize: 13
            }
            Text {
                objectName: "bateriaDaBarra"
                visible: estado.tem("bateria") && estado.central !== null && estado.central.batteryShown
                anchors.verticalCenter: parent.verticalCenter
                text: estado.central ? (estado.central.batteryCharging ? "⚡" : "") + estado.central.batteryPercent + "%" : ""
                color: ladosDaBarra.tinta
                font.family: interDaBarra.font.family
                font.pixelSize: 13
            }
            Column {
                objectName: "relogioDaBarra"
                visible: estado.tem("relogio")
                anchors.verticalCenter: parent.verticalCenter
                spacing: 0
                Text {
                    text: Qt.formatTime(dock.agora, "HH:mm")
                    color: ladosDaBarra.tinta
                    font.family: interDaBarra.font.family
                    font.weight: Font.DemiBold
                    font.pixelSize: 13
                }
                Text {
                    text: Qt.formatDate(dock.agora, "dd/MM/yyyy")
                    color: ladosDaBarra.tinta
                    opacity: 0.75
                    font.family: interDaBarra.font.family
                    font.pixelSize: 10
                }
            }
        }
        // Gurim OS: o canto da direita mostra a área de trabalho (item "areaDeTrabalho"), como no Windows 11.
        Rectangle {
            id: cantoDaAreaDeTrabalho
            objectName: "cantoDaAreaDeTrabalho"
            visible: estado.tem("areaDeTrabalho") && estado.central !== null
            anchors.right: parent.right
            anchors.rightMargin: ladosDaBarra.recuo
            anchors.verticalCenter: parent.verticalCenter
            width: 8
            height: Math.round(dock.tamanho * 0.8)
            radius: 2
            color: Qt.alpha(ladosDaBarra.tinta, toqueDoCanto.containsMouse ? 0.22 : 0.08)
            Behavior on color { ColorAnimation { duration: 120 } }
            Accessible.role: Accessible.Button
            Accessible.name: qsTr("Mostrar a área de trabalho")
            Rectangle {
                anchors.left: parent.left
                anchors.leftMargin: -5
                anchors.verticalCenter: parent.verticalCenter
                width: 1
                height: parent.height * 0.7
                color: Qt.alpha(ladosDaBarra.tinta, 0.2)
            }
            MouseArea {
                id: toqueDoCanto
                anchors.fill: parent
                anchors.margins: -4
                hoverEnabled: true
                onClicked: estado.central.launch("showDesktop")
            }
        }
        MouseArea {
            id: toqueDoEstado
            anchors.fill: fundoDoEstado
            hoverEnabled: true
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            Accessible.role: Accessible.Button
            Accessible.name: qsTr("Central de controle")
            // O clique direito escolhe o que a barra mostra.
            onClicked: (clique) => dock.pedeMenu(clique.button === Qt.RightButton ? "itensDaBarra" : "central",
                                                fundoDoEstado.mapToItem(dock, fundoDoEstado.width, 0).x, false)
            // A roda do mouse sobre o estado muda o volume, como no ícone de som da ilha.
            onWheel: (roda) => {
                if (estado.som)
                    estado.som.wheel(roda.angleDelta.y, false)
            }
        }
    }

    // A roda do mouse rola os ícones que não couberam (mod: maxWidth, 1718).
    WheelHandler {
        enabled: dock.sobra
        onWheel: (roda) => {
            const passo = roda.angleDelta.y !== 0 ? roda.angleDelta.y : roda.angleDelta.x
            rolo.contentX = Math.max(0, Math.min(rolo.ateOnde, rolo.contentX - passo))
        }
    }
}
