// Gurim OS: o menu de apps (opção dockAppMenu), no lugar da grade em tela cheia. Um painel no meio da
// tela, logo acima da dock ou da barra: os favoritos nas três primeiras linhas, na ordem que a pessoa
// arrastar; embaixo, o monitor do computador e o calendário, que abre espaço para as notificações quando
// elas chegam (dockAppMenuWidgets desliga os dois); e a busca, a mesma da grade.
// Quem o abre e fecha, acha os apps e abre os resultados é SobreADock.qml (`sobre`).
import QtQuick
import Ilha
import "gurim.js" as Gurim

Rectangle {
    id: menu
    objectName: "menuDeApps"

    required property Item sobre
    readonly property QtObject modelo: sobre.modelo
    readonly property QtObject aparencia: sobre.aparencia
    readonly property QtObject ilha: sobre.ilha
    readonly property color tinta: sobre.tinta
    readonly property color destaque: Gurim.legivel(aparencia.accentColor)
    readonly property alias consulta: campo.text
    readonly property bool buscando: campo.text.trim().length > 0
    property bool todos: false
    // A aba dos cards do sistema, no lugar dos favoritos.
    property bool abaDeCards: false
    readonly property bool inicio: !buscando && !todos
    readonly property string mono: Gurim.fonteDoRotulo(inter.font.family)

    // --- As medidas. Numa tela baixa os cartões encolhem, depois as linhas; por fim os cartões saem. ---
    readonly property int margem: 20
    readonly property int colunas: 8
    readonly property int cabecalho: 28
    readonly property int alturaDaBusca: 44
    readonly property real disponivel: sobre.chao - 12
    readonly property int sobraFixa: 2 * margem + cabecalho + 6 + 14 + alturaDaBusca
    readonly property bool comCartoes: (modelo.appMenuWidgets || abaDeCards) && cabemCartoes
    readonly property int alturaDosCartoes: comCartoes ? Math.max(200, Math.min(288, disponivel - sobraFixa - 12 - 3 * 104)) : 0
    readonly property int alturaDaLinha: Math.max(72, Math.min(104, Math.floor((disponivel - sobraFixa - (comCartoes ? 12 + alturaDosCartoes : 0)) / 3)))
    readonly property int alturaDoInicio: sobraFixa + 3 * alturaDaLinha + (comCartoes ? 12 + alturaDosCartoes : 0)

    width: Math.min(880, sobre.width - 24)
    height: inicio ? alturaDoInicio : Math.max(alturaDoInicio, Math.min(disponivel, 600))
    x: Math.round((sobre.width - width) / 2)
    y: Math.round(sobre.chao - height)
    radius: Gurim.raioDaJanela()
    // O vidro daqui cobre mais que o da barra: há texto pequeno por cima de qualquer papel de parede.
    color: Qt.alpha(aparencia.frostedFill, Math.max(0.82, aparencia.frostedFill.a))
    border.width: 1
    border.color: aparencia.edge

    readonly property real passo: 1 - Math.pow(1 - sobre.progressoGrade, 3)
    opacity: passo
    transform: [
        Scale {
            origin.x: menu.width / 2
            origin.y: menu.height
            xScale: 0.96 + 0.04 * menu.passo
            yScale: 0.96 + 0.04 * menu.passo
        },
        Translate { y: (1 - menu.passo) * 14 }
    ]

    function abriu() {
        campo.text = ""
        todos = false
        abaDeCards = false
        escolhido = 0
        aba = "tudo"
        solto = ""
        fotos++
        campo.forceActiveFocus()
        if (ilha && ilha.calendar)
            ilha.calendar.showToday()
    }
    // Esc, por partes: o que se digitou, a lista de todos os apps, e só então o menu. Verdadeiro se bastou.
    function volta() {
        if (solto !== "") {
            solto = ""
            return true
        }
        if (campo.text.length > 0) {
            campo.text = ""
            return true
        }
        if (todos) {
            todos = false
            return true
        }
        if (abaDeCards) {
            abaDeCards = false
            return true
        }
        return false
    }
    // O computador só é medido para este cartão enquanto ele está à vista.
    readonly property bool medindo: visible && comCartoes && inicio
    onMedindoChanged: if (ilha && ilha.usage) ilha.usage.setForMenu(medindo)
    Component.onDestruction: if (medindo && ilha && ilha.usage) ilha.usage.setForMenu(false)

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }
    // O clique no painel não o fecha.
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
        onPressed: (mouse) => {
            campo.forceActiveFocus()
            if (menu.solto !== "") {
                menu.solto = ""
            } else if (mouse.button === Qt.RightButton) {
                menu.soltoX = mouse.x + painelSolto.width
                menu.soltoY = mouse.y + painelSolto.height
                menu.solto = "ajustes"
                menu.soltoY = mouse.y + painelSolto.height
            }
        }
    }

    component Rotulo: Text {
        color: menu.destaque
        font.family: menu.mono
        font.pixelSize: 11
        font.letterSpacing: 1.2
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    component Letra: Text {
        color: menu.tinta
        font.family: inter.font.family
        font.pixelSize: 13
        elide: Text.ElideRight
    }
    component Cartao: Rectangle {
        radius: Gurim.raioDoCartao()
        color: Qt.alpha(menu.tinta, 0.05)
        border.width: 1
        border.color: Qt.alpha(menu.tinta, 0.13)
    }
    // Um botão só com o ícone, ou com o texto.
    component BotaoDoMenu: Rectangle {
        id: botao
        property string icone
        property string texto
        property string dica: texto
        property int lado: 16
        property bool contorno: true
        property bool aceso: false
        signal tocado()
        signal tocadoDireito()
        implicitWidth: texto !== "" ? letras.implicitWidth + 20 : height
        implicitHeight: 26
        radius: Gurim.raio(6, width, height)
        color: Qt.alpha(menu.tinta, toque.pressed ? 0.18 : toque.containsMouse || aceso ? 0.12 : contorno ? 0.05 : 0)
        border.width: contorno ? 1 : 0
        border.color: aceso ? menu.destaque : Qt.alpha(menu.tinta, 0.16)
        Accessible.role: Accessible.Button
        Accessible.name: dica
        Accessible.onPressAction: tocado()
        Icone {
            anchors.centerIn: parent
            visible: botao.icone !== ""
            nome: botao.icone
            cor: menu.tinta
            tamanho: botao.lado
        }
        Letra {
            id: letras
            anchors.centerIn: parent
            visible: botao.icone === ""
            text: botao.texto
            font.pixelSize: 12
        }
        MouseArea {
            id: toque
            anchors.fill: parent
            hoverEnabled: true
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            onClicked: (mouse) => mouse.button === Qt.RightButton ? botao.tocadoDireito() : botao.tocado()
        }
    }

    function menuDoApp(id, item, x, y) {
        const ponto = item.mapToItem(sobre, x, y)
        sobre.contextoDaGrade = id
        sobre.ancora = ponto.x
        sobre.chaoDoContexto = ponto.y + 6
    }

    // --- O início: os favoritos ---
    Item {
        id: areaDoInicio
        x: menu.margem
        y: menu.margem
        width: menu.width - 2 * menu.margem
        height: menu.height - 2 * menu.margem - menu.alturaDaBusca - 14
        visible: menu.inicio

        Rotulo {
            height: menu.cabecalho - 6
            text: menu.abaDeCards ? qsTr("CARDS DO SISTEMA") : qsTr("FAVORITOS")
        }
        Rectangle {
            objectName: "todosOsAppsDoMenu"
            anchors.right: parent.right
            width: linhaDeTodos.width + 16
            height: menu.cabecalho - 4
            y: -2
            radius: Gurim.raio(6, width, height)
            color: Qt.alpha(menu.tinta, toqueDeTodos.containsMouse ? 0.10 : 0)
            Accessible.role: Accessible.Button
            Accessible.name: textoDeTodos.text
            Accessible.onPressAction: vai()
            function vai() {
                if (menu.abaDeCards)
                    menu.abaDeCards = false
                else
                    menu.todos = true
            }
            Row {
                id: linhaDeTodos
                anchors.centerIn: parent
                spacing: 4
                Letra {
                    id: textoDeTodos
                    text: menu.abaDeCards ? qsTr("Favoritos") : qsTr("Todos os apps")
                    font.pixelSize: 12
                }
                Icone {
                    anchors.verticalCenter: parent.verticalCenter
                    nome: "chevron-right"
                    cor: menu.tinta
                    tamanho: 12
                }
            }
            MouseArea {
                id: toqueDeTodos
                anchors.fill: parent
                hoverEnabled: true
                onClicked: parent.vai()
            }
        }

        // Os favoritos em três linhas; o que passar disso rola. Arrastar um abre a vaga onde ele vai cair.
        Flickable {
            id: favoritos
            visible: !menu.abaDeCards
            objectName: "favoritosDoMenu"
            y: menu.cabecalho + 6
            width: parent.width
            height: 3 * menu.alturaDaLinha
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            contentHeight: Math.ceil(lista.length / menu.colunas) * menu.alturaDaLinha
            interactive: contentHeight > height && arrastado === ""
            readonly property var lista: menu.modelo.favoriteApps
            readonly property real larguraDaCelula: width / menu.colunas
            property string arrastado: ""
            property int de: -1
            property int para: -1
            property point mao: Qt.point(0, 0)
            // Onde fica o de posição `i` enquanto o arrastado sai de `de` e vai para `para`.
            function lugar(i) {
                if (arrastado === "" || i === de)
                    return i === de && arrastado !== "" ? para : i
                if (de < i && i <= para)
                    return i - 1
                if (para <= i && i < de)
                    return i + 1
                return i
            }
            function alvo(x, y) {
                const coluna = Math.max(0, Math.min(menu.colunas - 1, Math.floor(x / larguraDaCelula)))
                const linha = Math.max(0, Math.floor(y / menu.alturaDaLinha))
                return Math.max(0, Math.min(lista.length - 1, linha * menu.colunas + coluna))
            }

            Letra {
                width: favoritos.width
                height: favoritos.height
                visible: favoritos.lista.length === 0
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                wrapMode: Text.Wrap
                opacity: 0.85
                text: qsTr("Nenhum favorito. Em Todos os apps, clique com o botão direito em um app e escolha Pôr nos favoritos.")
            }
            // A vaga do que está sendo arrastado.
            Rectangle {
                visible: favoritos.arrastado !== ""
                x: (favoritos.para % menu.colunas) * favoritos.larguraDaCelula + 4
                y: Math.floor(favoritos.para / menu.colunas) * menu.alturaDaLinha + 2
                width: favoritos.larguraDaCelula - 8
                height: menu.alturaDaLinha - 6
                radius: Gurim.raioDoCartao()
                color: Qt.alpha(menu.destaque, 0.12)
                border.width: 1
                border.color: menu.destaque
            }
            Repeater {
                model: favoritos.lista
                delegate: CelulaDeApp {
                    id: favorito
                    required property var modelData
                    required property int index
                    readonly property bool naMao: favoritos.arrastado === modelData.id
                    readonly property int posicao: favoritos.lugar(index)
                    objectName: "favoritoDoMenu:" + modelData.id
                    dados: modelData
                    width: favoritos.larguraDaCelula
                    height: menu.alturaDaLinha
                    z: naMao ? 5 : 0
                    scale: naMao ? 1.06 : 1
                    aceso: toqueDoFavorito.containsMouse || naMao
                    x: naMao ? favoritos.mao.x - width / 2 : (posicao % menu.colunas) * width
                    y: naMao ? favoritos.mao.y - height / 2 : Math.floor(posicao / menu.colunas) * height
                    Behavior on x { enabled: favoritos.arrastado !== "" && !favorito.naMao; NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }
                    Behavior on y { enabled: favoritos.arrastado !== "" && !favorito.naMao; NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }
                    Accessible.role: Accessible.Button
                    Accessible.name: modelData.name
                    Accessible.onPressAction: menu.sobre.abreApp(modelData.id)
                    MouseArea {
                        id: toqueDoFavorito
                        anchors.fill: parent
                        hoverEnabled: true
                        acceptedButtons: Qt.LeftButton | Qt.RightButton
                        preventStealing: favorito.naMao
                        property point inicio: Qt.point(0, 0)
                        onPressed: mouse => {
                            inicio = Qt.point(mouse.x, mouse.y)
                            if (mouse.button === Qt.RightButton)
                                menu.menuDoApp(favorito.modelData.id, toqueDoFavorito, mouse.x, mouse.y)
                        }
                        onPositionChanged: mouse => {
                            if (!(mouse.buttons & Qt.LeftButton))
                                return
                            if (!favorito.naMao && Math.hypot(mouse.x - inicio.x, mouse.y - inicio.y) < 10)
                                return
                            const p = toqueDoFavorito.mapToItem(favoritos.contentItem, mouse.x, mouse.y)
                            favoritos.mao = p
                            if (!favorito.naMao) {
                                favoritos.de = favoritos.para = favorito.index
                                favoritos.arrastado = favorito.modelData.id
                            }
                            favoritos.para = favoritos.alvo(p.x, p.y)
                        }
                        onReleased: mouse => {
                            if (mouse.button !== Qt.LeftButton)
                                return
                            if (!favorito.naMao) {
                                if (containsMouse)
                                    menu.sobre.abreApp(favorito.modelData.id)
                                return
                            }
                            // Solta antes de pedir: o pedido refaz a lista, e esta célula some.
                            const id = favoritos.arrastado, para = favoritos.para, modelo = menu.modelo
                            const mudou = para !== favoritos.de
                            favoritos.arrastado = ""
                            if (mudou)
                                modelo.moveFavorite(id, para)
                        }
                        onCanceled: favoritos.arrastado = ""
                    }
                }
            }
        }

        // --- A aba dos cards: o clima, a música, o som e o brilho e os controles; o monitor e o calendário ficam embaixo ---
        Row {
            id: cardsDoSistema
            objectName: "cardsDoSistema"
            visible: menu.abaDeCards
            y: favoritos.y
            height: favoritos.height
            spacing: 10
            readonly property bool baixo: height < 270
            readonly property QtObject central: menu.ilha ? menu.ilha.controlCenter : null
            readonly property QtObject som: menu.ilha ? menu.ilha.sound : null
            readonly property QtObject musica: menu.ilha ? menu.ilha.media : null
            readonly property QtObject clima: menu.ilha ? menu.ilha.weather : null

            Cartao {
                id: cardDoClima
                objectName: "climaDoMenu"
                width: Math.round(areaDoInicio.width * 0.27)
                height: parent.height
                readonly property QtObject clima: cardsDoSistema.clima
                readonly property bool tem: clima !== null && clima.valid
                Rotulo {
                    x: 14
                    y: 10
                    width: parent.width - 28
                    height: 20
                    text: qsTr("CLIMA")
                }
                Letra {
                    visible: !cardDoClima.tem
                    x: 14
                    y: 42
                    width: parent.width - 28
                    wrapMode: Text.WordWrap
                    elide: Text.ElideNone
                    text: qsTr("Escolha a sua cidade nas Configurações da Ilha para ver a previsão aqui.")
                }
                CeuDoClima {
                    visible: cardDoClima.tem
                    x: 14
                    y: 40
                    tamanho: 44
                    icone: cardDoClima.tem ? cardDoClima.clima.skyIcon : ""
                    emoji: cardDoClima.tem ? cardDoClima.clima.skyEmoji : ""
                    escolha: cardDoClima.tem ? cardDoClima.clima.icons : 0
                    cor: menu.tinta
                }
                Letra {
                    visible: cardDoClima.tem
                    x: 70
                    y: 36
                    width: parent.width - 84
                    text: cardDoClima.tem ? cardDoClima.clima.temperatureText : ""
                    font.pixelSize: 30
                    font.weight: Font.DemiBold
                }
                Letra {
                    visible: cardDoClima.tem
                    x: 70
                    y: 72
                    width: parent.width - 84
                    // O título é a cidade e a temperatura, separadas por dois espaços.
                    text: cardDoClima.tem ? cardDoClima.clima.title.split("  ")[0] : ""
                    font.pixelSize: 12
                }
                Column {
                    visible: cardDoClima.tem
                    x: 14
                    y: 102
                    width: parent.width - 28
                    spacing: 4
                    Repeater {
                        model: cardDoClima.tem ? cardDoClima.clima.details.slice(0, 3) : []
                        delegate: Item {
                            id: detalhe
                            required property var modelData
                            width: parent.width
                            height: 18
                            Letra {
                                text: detalhe.modelData.name
                                width: parent.width - 70
                                font.pixelSize: 12
                                opacity: 0.85
                            }
                            Letra {
                                anchors.right: parent.right
                                text: detalhe.modelData.value
                                font.pixelSize: 12
                                font.weight: Font.DemiBold
                            }
                        }
                    }
                }
                Row {
                    visible: cardDoClima.tem && cardDoClima.height >= 252
                    x: 8
                    y: parent.height - 76
                    width: parent.width - 16
                    Repeater {
                        model: cardDoClima.tem ? cardDoClima.clima.days.slice(1, 4) : []
                        delegate: Item {
                            id: dia3
                            required property var modelData
                            width: parent.width / 3
                            height: 68
                            Letra {
                                width: parent.width
                                horizontalAlignment: Text.AlignHCenter
                                text: dia3.modelData.name
                                font.pixelSize: 11
                                opacity: 0.85
                            }
                            CeuDoClima {
                                anchors.horizontalCenter: parent.horizontalCenter
                                y: 19
                                tamanho: 22
                                icone: dia3.modelData.icon
                                emoji: dia3.modelData.emoji
                                escolha: cardDoClima.clima.icons
                                cor: menu.tinta
                            }
                            Letra {
                                width: parent.width
                                y: 47
                                horizontalAlignment: Text.AlignHCenter
                                text: dia3.modelData.high + " / " + dia3.modelData.low
                                font.pixelSize: 11
                            }
                        }
                    }
                }
            }

            Column {
                width: Math.round(areaDoInicio.width * 0.33)
                height: parent.height
                spacing: 10
                Cartao {
                    id: cardDaMusica
                    objectName: "musicaDoMenu"
                    width: parent.width
                    height: Math.round((parent.height - 10) * 0.52)
                    readonly property QtObject m: cardsDoSistema.musica
                    readonly property bool tem: m !== null && m.present
                    Rotulo {
                        x: 14
                        y: 10
                        width: parent.width - 28
                        height: 20
                        text: cardDaMusica.tem && cardDaMusica.m.appName !== "" ? cardDaMusica.m.appName.toUpperCase() : qsTr("MÚSICA")
                    }
                    Letra {
                        visible: !cardDaMusica.tem
                        x: 14
                        y: 42
                        width: parent.width - 28
                        text: qsTr("Nada tocando agora")
                    }
                    Rectangle {
                        visible: cardDaMusica.tem
                        x: 14
                        y: 38
                        width: Math.min(76, parent.height - 52)
                        height: width
                        radius: 8
                        color: Qt.alpha(menu.tinta, 0.08)
                        Icone {
                            anchors.centerIn: parent
                            nome: "music"
                            cor: menu.tinta
                            tamanho: 22
                        }
                        Capa {
                            id: capaDoMenu
                            anchors.fill: parent
                            raio: 8
                            fonte: menu.abaDeCards && cardDaMusica.tem ? cardDaMusica.m.artUrl : ""
                        }
                    }
                    Column {
                        visible: cardDaMusica.tem
                        x: capaDoMenu.width + 28
                        y: 36
                        width: parent.width - x - 12
                        spacing: 2
                        Letra {
                            width: parent.width
                            text: cardDaMusica.tem ? cardDaMusica.m.title : ""
                            font.weight: Font.DemiBold
                        }
                        Letra {
                            width: parent.width
                            text: cardDaMusica.tem ? cardDaMusica.m.artist : ""
                            font.pixelSize: 12
                            opacity: 0.85
                        }
                        Row {
                            spacing: 4
                            Repeater {
                                model: cardDaMusica.tem ? [
                                    {qual: "previous", icone: "previous-track", dica: qsTr("Anterior"), pode: cardDaMusica.m.canPrevious},
                                    {qual: "playPause", icone: cardDaMusica.m.playing ? "pause" : "play",
                                     dica: cardDaMusica.m.playing ? qsTr("Pausar") : qsTr("Tocar"), pode: cardDaMusica.m.canPlayPause},
                                    {qual: "next", icone: "next-track", dica: qsTr("Próxima"), pode: cardDaMusica.m.canNext}] : []
                                delegate: BotaoDoMenu {
                                    required property var modelData
                                    objectName: "musicaDoMenu:" + modelData.qual
                                    height: 30
                                    width: 34
                                    icone: modelData.icone
                                    dica: modelData.dica
                                    contorno: false
                                    enabled: modelData.pode
                                    opacity: modelData.pode ? 1 : 0.5
                                    onTocado: cardDaMusica.m[modelData.qual]()
                                }
                            }
                        }
                    }
                }
                Cartao {
                    id: cardDoSom
                    objectName: "somDoMenu"
                    width: parent.width
                    height: parent.height - cardDaMusica.height - 10
                    readonly property var linhas: {
                        const c = cardsDoSistema.central, som = cardsDoSistema.som, lista = []
                        if (som && som.available)
                            lista.push({chave: "som", nome: qsTr("Som"), icone: som.muted ? "mute" : "volume", parte: Math.min(1, som.muted ? 0 : som.volume)})
                        if (c && c.brightnessShown && c.brightnessAvailable)
                            lista.push({chave: "brilho", nome: qsTr("Brilho"), icone: "brightness", parte: c.brightnessPercent / 100})
                        return lista
                    }
                    Letra {
                        visible: cardDoSom.linhas.length === 0
                        x: 14
                        anchors.verticalCenter: parent.verticalCenter
                        width: parent.width - 28
                        text: qsTr("Sem saída de som nem brilho para ajustar")
                    }
                    Column {
                        anchors.verticalCenter: parent.verticalCenter
                        x: 14
                        width: parent.width - 28
                        spacing: cardsDoSistema.baixo ? 6 : 16
                        Repeater {
                            // Só a quantidade: refazer as linhas a cada passo soltava o arraste.
                            model: cardDoSom.linhas.length
                            delegate: Item {
                                id: deslize
                                required property int index
                                readonly property var d: cardDoSom.linhas[index] || {chave: "", nome: "", icone: "volume", parte: 0}
                                objectName: "deslizeDoMenu:" + d.chave
                                width: parent.width
                                height: 36
                                Icone {
                                    anchors.verticalCenter: parent.verticalCenter
                                    nome: deslize.d.icone
                                    cor: menu.tinta
                                    tamanho: 18
                                }
                                Letra {
                                    x: 30
                                    text: deslize.d.nome
                                    font.pixelSize: 12
                                }
                                Letra {
                                    anchors.right: parent.right
                                    text: Math.round(deslize.d.parte * 100) + "%"
                                    font.pixelSize: 12
                                    font.weight: Font.DemiBold
                                }
                                Rectangle {
                                    id: trilho
                                    x: 30
                                    y: 25
                                    width: parent.width - 30
                                    height: 5
                                    radius: 2.5
                                    color: Qt.alpha(menu.tinta, 0.16)
                                    Rectangle {
                                        width: parent.width * Math.max(0, Math.min(1, deslize.d.parte))
                                        height: parent.height
                                        radius: 2.5
                                        color: menu.aparencia.accentColor
                                    }
                                }
                                MouseArea {
                                    anchors.fill: trilho
                                    anchors.topMargin: -12
                                    anchors.bottomMargin: -8
                                    function muda(x) {
                                        const parte = Math.max(0, Math.min(1, x / trilho.width))
                                        if (deslize.d.chave === "som")
                                            cardsDoSistema.som.changeVolume(parte)
                                        else
                                            cardsDoSistema.central.changeBrightness(0, parte)
                                    }
                                    onPressed: (mouse) => muda(mouse.x)
                                    onPositionChanged: (mouse) => { if (pressed) muda(mouse.x) }
                                }
                            }
                        }
                    }
                }
            }

            Cartao {
                objectName: "controlesDoMenu"
                width: areaDoInicio.width - x
                height: parent.height
                Rotulo {
                    x: 14
                    y: 10
                    width: parent.width - 28
                    height: 20
                    text: qsTr("CONTROLES")
                }
                Grid {
                    id: gradeDeControles
                    x: 12
                    y: 36
                    width: parent.width - 24
                    height: parent.height - y - 12
                    columns: 2
                    spacing: 8
                    Repeater {
                        model: {
                            const c = cardsDoSistema.central
                            if (!c)
                                return []
                            const sim = (v) => v ? qsTr("Ligado") : qsTr("Desligado")
                            return [
                                {chave: "wifi", icone: "wifi", nome: qsTr("Wi-Fi"), ligado: c.wifiEnabled, pode: c.wifiAvailable,
                                 valor: !c.wifiAvailable ? qsTr("Sem Wi-Fi") : c.wifiEnabled && c.wifiName !== "" ? c.wifiName : sim(c.wifiEnabled)},
                                {chave: "bluetooth", icone: "bluetooth", nome: qsTr("Bluetooth"), ligado: c.bluetoothPowered, pode: c.bluetoothAvailable,
                                 valor: !c.bluetoothAvailable ? qsTr("Indisponível") : c.bluetoothPowered && c.bluetoothName !== "" ? c.bluetoothName : sim(c.bluetoothPowered)},
                                {chave: "avisos", icone: "bell", nome: qsTr("Não incomodar"), ligado: c.doNotDisturbOn, pode: c.doNotDisturbAvailable, valor: sim(c.doNotDisturbOn)},
                                {chave: "noite", icone: "night-light", nome: qsTr("Luz noturna"), ligado: c.nightLightOn, pode: c.nightLightAvailable, valor: sim(c.nightLightOn)},
                                {chave: "tema", icone: "dark-mode", nome: qsTr("Tema"), ligado: c.darkMode, pode: true, valor: c.darkMode ? qsTr("Escuro") : qsTr("Claro")},
                                {chave: "aviao", icone: "airplane", nome: qsTr("Modo avião"), ligado: c.airplaneOn, pode: c.airplaneAvailable, valor: sim(c.airplaneOn)}]
                        }
                        delegate: Rectangle {
                            id: controle
                            required property var modelData
                            objectName: "controleDoMenu:" + modelData.chave
                            width: (gradeDeControles.width - 8) / 2
                            height: (gradeDeControles.height - 16) / 3
                            radius: Gurim.raioDoCartao()
                            color: Qt.alpha(modelData.ligado ? menu.destaque : menu.tinta, toqueDoControle.containsMouse && modelData.pode ? 0.18 : modelData.ligado ? 0.13 : 0.05)
                            border.width: 1
                            border.color: modelData.ligado ? menu.destaque : Qt.alpha(menu.tinta, 0.14)
                            opacity: modelData.pode ? 1 : 0.6
                            Accessible.role: Accessible.Button
                            Accessible.name: modelData.nome + ": " + modelData.valor
                            Icone {
                                x: 12
                                anchors.verticalCenter: parent.verticalCenter
                                nome: controle.modelData.icone
                                cor: menu.tinta
                                tamanho: 18
                            }
                            Column {
                                x: 40
                                width: parent.width - 48
                                anchors.verticalCenter: parent.verticalCenter
                                Letra {
                                    width: parent.width
                                    text: controle.modelData.nome
                                    font.pixelSize: 12
                                    font.weight: Font.DemiBold
                                }
                                Letra {
                                    width: parent.width
                                    text: controle.modelData.valor
                                    font.pixelSize: 11
                                    opacity: 0.85
                                }
                            }
                            MouseArea {
                                id: toqueDoControle
                                anchors.fill: parent
                                hoverEnabled: true
                                enabled: controle.modelData.pode
                                onClicked: {
                                    const c = cardsDoSistema.central
                                    switch (controle.modelData.chave) {
                                    case "wifi": c.toggleWifi(); break
                                    case "bluetooth": c.toggleBluetooth(); break
                                    case "avisos": c.toggleDoNotDisturb(); break
                                    case "noite": c.toggleNightLight(); break
                                    case "tema": c.launch("darkMode"); break
                                    case "aviao": c.toggleAirplane(); break
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        // --- Os cartões ---
        Row {
            id: cartoes
            objectName: "cartoesDoMenu"
            visible: menu.comCartoes
            y: favoritos.y + favoritos.height + 12
            height: menu.alturaDosCartoes
            spacing: 10
            readonly property QtObject avisos: menu.ilha ? menu.ilha.notifications : null
            readonly property var chegadas: avisos ? avisos.list : []
            readonly property bool comAvisos: chegadas.length > 0
            readonly property bool apertado: height < 250

            Cartao {
                objectName: "monitorDoMenu"
                width: Math.round(areaDoInicio.width * (cartoes.comAvisos ? 0.28 : 0.34))
                height: parent.height
                Rotulo {
                    x: 14
                    y: 10
                    height: 20
                    text: qsTr("MONITOR")
                }
                BotaoDoMenu {
                    objectName: "abrirMonitorDoMenu"
                    anchors.right: parent.right
                    anchors.rightMargin: 8
                    y: 8
                    icone: "open-in-new-window"
                    lado: 14
                    contorno: false
                    dica: qsTr("Abrir o monitor")
                    onTocado: {
                        menu.ilha.controlCenter.launch("taskManager")
                        menu.sobre.fecha()
                    }
                }
                Column {
                    id: medidas
                    x: 14
                    y: 36
                    width: parent.width - 28
                    readonly property var linhas: menu.ilha ? menu.ilha.usage.meters : []
                    Repeater {
                        model: medidas.linhas
                        delegate: Item {
                            id: medida
                            required property var modelData
                            objectName: "medidaDoMenu:" + modelData.key
                            width: medidas.width
                            height: (cartoes.height - 46) / Math.max(1, medidas.linhas.length)
                            Letra {
                                text: medida.modelData.name
                                width: parent.width - 46
                            }
                            Letra {
                                anchors.right: parent.right
                                text: medida.modelData.percent < 0 ? "–" : medida.modelData.percent + "%"
                                font.weight: Font.DemiBold
                            }
                            Letra {
                                visible: !cartoes.apertado
                                y: 18
                                width: parent.width
                                text: medida.modelData.detail
                                font.pixelSize: 11
                                opacity: 0.85
                            }
                            Rectangle {
                                y: cartoes.apertado ? 21 : 37
                                width: parent.width
                                height: 4
                                radius: 2
                                color: Qt.alpha(menu.tinta, 0.14)
                                Rectangle {
                                    width: parent.width * Math.max(0, Math.min(100, medida.modelData.percent)) / 100
                                    height: parent.height
                                    radius: 2
                                    color: menu.destaque
                                    Behavior on width { NumberAnimation { duration: 300; easing.type: Easing.OutCubic } }
                                }
                            }
                        }
                    }
                }
            }

            // O calendário do mês; com notificações, encolhe para o dia de hoje.
            Cartao {
                id: cartaoDoDia
                objectName: "calendarioDoMenu"
                readonly property QtObject calendario: menu.ilha ? menu.ilha.calendar : null
                readonly property var eventos: calendario ? calendario.dayEvents : []
                width: cartoes.comAvisos ? Math.round(areaDoInicio.width * 0.22)
                                         : areaDoInicio.width - 10 - Math.round(areaDoInicio.width * 0.34)
                height: parent.height
                Rotulo {
                    x: 14
                    y: 10
                    width: parent.width - 90
                    height: 20
                    text: (cartoes.comAvisos ? qsTr("Hoje") : cartaoDoDia.calendario ? cartaoDoDia.calendario.title : "").toLocaleUpperCase()
                }
                Row {
                    visible: !cartoes.comAvisos
                    anchors.right: parent.right
                    anchors.rightMargin: 8
                    y: 8
                    BotaoDoMenu {
                        objectName: "mesAnteriorDoMenu"
                        icone: "chevron-left"
                        lado: 13
                        contorno: false
                        dica: qsTr("Mês anterior")
                        onTocado: cartaoDoDia.calendario.previousMonth()
                    }
                    BotaoDoMenu {
                        objectName: "mesSeguinteDoMenu"
                        icone: "chevron-right"
                        lado: 13
                        contorno: false
                        dica: qsTr("Próximo mês")
                        onTocado: cartaoDoDia.calendario.nextMonth()
                    }
                }
                Grid {
                    id: mes
                    visible: !cartoes.comAvisos
                    x: 10
                    y: 38
                    columns: 7
                    width: Math.round(parent.width * 0.56)
                    readonly property real celula: width / 7
                    readonly property real linha: (cartoes.height - 38 - 18 - 10) / 6
                    Repeater {
                        model: cartaoDoDia.calendario && mes.visible ? cartaoDoDia.calendario.weekdays : []
                        Letra {
                            required property var modelData
                            width: mes.celula
                            height: 18
                            horizontalAlignment: Text.AlignHCenter
                            text: modelData
                            font.family: menu.mono
                            font.pixelSize: 10
                            opacity: 0.85
                        }
                    }
                    Repeater {
                        model: cartaoDoDia.calendario && mes.visible ? cartaoDoDia.calendario.days : []
                        Item {
                            id: dia
                            required property var modelData
                            required property int index
                            objectName: "diaDoMenu:" + index
                            width: mes.celula
                            height: mes.linha
                            Rectangle {
                                anchors.centerIn: parent
                                width: Math.min(34, parent.width - 2)
                                height: parent.height - 2
                                radius: Gurim.raio(6, width, height)
                                color: dia.modelData.today ? menu.aparencia.accentColor
                                     : Qt.alpha(menu.tinta, dia.modelData.selected ? 0.16 : toqueDoDia.containsMouse ? 0.08 : 0)
                            }
                            Letra {
                                anchors.centerIn: parent
                                text: dia.modelData.day
                                color: dia.modelData.today ? Gurim.sobre(menu.aparencia.accentColor) : menu.tinta
                                opacity: dia.modelData.inMonth ? 1 : 0.45
                                font.weight: dia.modelData.today ? Font.Bold : Font.Normal
                            }
                            Rectangle {
                                visible: dia.modelData.hasEvents || dia.modelData.holiday
                                anchors.horizontalCenter: parent.horizontalCenter
                                anchors.bottom: parent.bottom
                                anchors.bottomMargin: 2
                                width: 4
                                height: 4
                                radius: 2
                                color: dia.modelData.today ? Gurim.sobre(menu.aparencia.accentColor) : menu.destaque
                            }
                            MouseArea {
                                id: toqueDoDia
                                anchors.fill: parent
                                hoverEnabled: true
                                onClicked: cartaoDoDia.calendario.selectDay(dia.index)
                            }
                        }
                    }
                }
                Column {
                    x: cartoes.comAvisos ? 14 : mes.x + mes.width + 14
                    y: cartoes.comAvisos ? 34 : 40
                    width: parent.width - x - 12
                    spacing: 8
                    Letra {
                        visible: cartoes.comAvisos && cartaoDoDia.calendario !== null
                        text: cartaoDoDia.calendario ? cartaoDoDia.calendario.selectedDay : ""
                        font.pixelSize: cartoes.apertado ? 34 : 48
                        font.weight: Font.Bold
                        lineHeight: 0.9
                    }
                    Letra {
                        width: parent.width
                        readonly property string semana: {
                            // Em português o dia da semana vem em minúsculas.
                            const nome = cartaoDoDia.calendario ? String(cartaoDoDia.calendario.selectedWeekday) : ""
                            return nome.charAt(0).toLocaleUpperCase() + nome.slice(1)
                        }
                        text: cartoes.comAvisos || !cartaoDoDia.calendario ? semana : semana + ", " + cartaoDoDia.calendario.selectedDay
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                    }
                    Repeater {
                        model: cartaoDoDia.eventos.slice(0, cartoes.apertado ? 2 : cartoes.comAvisos ? 2 : 4)
                        Item {
                            id: evento
                            required property var modelData
                            width: parent.width
                            height: 34
                            Rectangle {
                                width: 2
                                height: parent.height
                                radius: 1
                                color: menu.destaque
                            }
                            Letra {
                                x: 10
                                width: parent.width - 10
                                text: evento.modelData.time || qsTr("Dia todo")
                                font.pixelSize: 11
                                opacity: 0.85
                            }
                            Letra {
                                x: 10
                                y: 15
                                width: parent.width - 10
                                text: evento.modelData.title
                            }
                        }
                    }
                    Letra {
                        visible: cartaoDoDia.eventos.length === 0
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: qsTr("Nada marcado")
                        font.pixelSize: 12
                        opacity: 0.85
                    }
                }
            }

            // As notificações, só quando há alguma.
            Cartao {
                id: cartaoDosAvisos
                objectName: "notificacoesDoMenu"
                visible: cartoes.comAvisos
                width: areaDoInicio.width - 20 - Math.round(areaDoInicio.width * 0.28) - Math.round(areaDoInicio.width * 0.22)
                height: parent.height
                property int respondendo: 0
                Rotulo {
                    id: rotuloDosAvisos
                    x: 14
                    y: 10
                    height: 20
                    text: qsTr("NOTIFICAÇÕES")
                }
                Rectangle {
                    anchors.left: rotuloDosAvisos.right
                    anchors.leftMargin: 8
                    y: 12
                    width: Math.max(18, conta.implicitWidth + 10)
                    height: 16
                    radius: Gurim.raio(4, width, height)
                    color: menu.aparencia.accentColor
                    Letra {
                        id: conta
                        anchors.centerIn: parent
                        text: cartoes.chegadas.length
                        color: Gurim.sobre(menu.aparencia.accentColor)
                        font.pixelSize: 11
                        font.weight: Font.Bold
                    }
                }
                BotaoDoMenu {
                    objectName: "limparNotificacoesDoMenu"
                    anchors.right: parent.right
                    anchors.rightMargin: 8
                    y: 7
                    texto: qsTr("Limpar")
                    contorno: false
                    onTocado: cartoes.avisos.clearAll()
                }
                ListView {
                    id: listaDosAvisos
                    x: 8
                    y: 36
                    width: parent.width - 16
                    height: parent.height - 42
                    clip: true
                    spacing: 2
                    boundsBehavior: Flickable.StopAtBounds
                    model: cartoes.visible ? cartoes.chegadas : []
                    delegate: Rectangle {
                        id: aviso
                        required property var modelData
                        required property int index
                        readonly property bool responde: modelData.reply === true && cartaoDosAvisos.respondendo === modelData.id
                        objectName: "notificacaoDoMenu:" + modelData.id
                        width: listaDosAvisos.width
                        height: textos.height + 14
                        radius: Gurim.raio(6, width, height)
                        color: Qt.alpha(menu.tinta, toqueDoAviso.containsMouse ? 0.08 : 0)
                        MouseArea {
                            id: toqueDoAviso
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: {
                                const avisos = cartoes.avisos, id = aviso.modelData.id
                                menu.sobre.fecha()
                                avisos.activate(id)
                            }
                        }
                        IconeDoApp {
                            x: 8
                            y: 8
                            width: 26
                            height: 26
                            fonte: aviso.modelData.icon
                            nome: aviso.modelData.app
                            tinta: menu.tinta
                        }
                        Column {
                            id: textos
                            x: 44
                            y: 7
                            width: parent.width - 44 - 34
                            spacing: 1
                            Letra {
                                width: parent.width
                                text: aviso.modelData.summary || aviso.modelData.app
                                font.weight: Font.DemiBold
                            }
                            Letra {
                                visible: text.length > 0
                                width: parent.width
                                text: aviso.modelData.body
                                textFormat: Text.PlainText
                                font.pixelSize: 12
                                opacity: 0.85
                                maximumLineCount: 1
                            }
                            BotaoDoMenu {
                                objectName: "responderDoMenu:" + aviso.modelData.id
                                visible: aviso.modelData.reply === true && !aviso.responde
                                texto: qsTr("Responder")
                                onTocado: cartaoDosAvisos.respondendo = aviso.modelData.id
                            }
                            Rectangle {
                                visible: aviso.responde
                                width: parent.width
                                height: 28
                                radius: Gurim.raio(6, width, height)
                                color: Qt.alpha(menu.tinta, 0.08)
                                border.width: 1
                                border.color: menu.destaque
                                TextInput {
                                    objectName: "campoDaRespostaDoMenu"
                                    anchors.fill: parent
                                    anchors.leftMargin: 8
                                    anchors.rightMargin: 8
                                    verticalAlignment: TextInput.AlignVCenter
                                    clip: true
                                    color: menu.tinta
                                    font.family: inter.font.family
                                    font.pixelSize: 12
                                    onVisibleChanged: if (visible) forceActiveFocus()
                                    Keys.onEscapePressed: {
                                        cartaoDosAvisos.respondendo = 0
                                        campo.forceActiveFocus()
                                    }
                                    onAccepted: {
                                        const avisos = cartoes.avisos, id = aviso.modelData.id, resposta = text
                                        cartaoDosAvisos.respondendo = 0
                                        campo.forceActiveFocus()
                                        avisos.reply(id, resposta)
                                    }
                                }
                            }
                        }
                        BotaoDoMenu {
                            anchors.right: parent.right
                            anchors.rightMargin: 4
                            y: 6
                            visible: toqueDoAviso.containsMouse || opacity > 0.9
                            contorno: false
                            icone: "close"
                            lado: 12
                            dica: qsTr("Dispensar")
                            onTocado: cartoes.avisos.clear(aviso.modelData.id)
                        }
                    }
                }
            }
        }
    }

    // Um app na lista: o ícone, o nome e o realce.
    component CelulaDeApp: Item {
        id: celula
        property var dados
        property bool aceso: false
        readonly property int lado: height >= 96 ? 48 : 38
        Rectangle {
            anchors.fill: parent
            anchors.leftMargin: 4
            anchors.rightMargin: 4
            anchors.topMargin: 2
            anchors.bottomMargin: 4
            radius: Gurim.raioDoCartao()
            color: Qt.alpha(menu.tinta, 0.10)
            opacity: celula.aceso ? 1 : 0
            Behavior on opacity { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
        }
        IconeDoApp {
            id: desenho
            anchors.horizontalCenter: parent.horizontalCenter
            y: Math.round((celula.height - celula.lado - 24) / 2) - 1
            width: celula.lado
            height: celula.lado
            fonte: celula.dados.icon
            nome: celula.dados.name
            tinta: menu.tinta
        }
        Letra {
            anchors.top: desenho.bottom
            anchors.topMargin: 6
            x: 8
            width: parent.width - 16
            horizontalAlignment: Text.AlignHCenter
            text: celula.dados.name
            font.pixelSize: 12
        }
    }

    // --- Todos os apps, em ordem de nome ---
    Item {
        x: menu.margem
        y: menu.margem
        width: areaDoInicio.width
        height: areaDoInicio.height
        visible: menu.todos && !menu.buscando
        Rotulo {
            height: menu.cabecalho - 6
            text: qsTr("TODOS OS APPS")
        }
        BotaoDoMenu {
            objectName: "voltarDoMenu"
            anchors.right: parent.right
            y: -2
            texto: qsTr("Favoritos")
            onTocado: menu.todos = false
        }
        GridView {
            id: gradeDeTodos
            objectName: "todosDoMenu"
            y: menu.cabecalho + 6
            width: parent.width
            height: parent.height - y
            cellWidth: width / menu.colunas
            cellHeight: 98
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: menu.todos && menu.sobre.emMenu ? menu.modelo.appsMatching("") : []
            delegate: CelulaDeApp {
                id: umApp
                required property var modelData
                objectName: "appDoMenu:" + modelData.id
                dados: modelData
                width: gradeDeTodos.cellWidth
                height: gradeDeTodos.cellHeight
                aceso: toqueDoApp.containsMouse
                Accessible.role: Accessible.Button
                Accessible.name: modelData.name
                Accessible.onPressAction: menu.sobre.abreApp(modelData.id)
                MouseArea {
                    id: toqueDoApp
                    anchors.fill: parent
                    hoverEnabled: true
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    onPressed: mouse => {
                        if (mouse.button === Qt.RightButton)
                            menu.menuDoApp(umApp.modelData.id, toqueDoApp, mouse.x, mouse.y)
                    }
                    onClicked: mouse => {
                        if (mouse.button === Qt.LeftButton)
                            menu.sobre.abreApp(umApp.modelData.id)
                    }
                }
            }
        }
    }

    // --- A busca: os mesmos resultados da grade, separados por tipo ---
    property string aba: "tudo"
    property int escolhido: 0
    readonly property var linhasDaBusca: {
        if (!buscando || !sobre.emMenu)
            return []
        const apps = [], arquivos = [], ajustes = []
        for (const r of sobre.apps)
            (r.source === "app" ? apps : r.source === "file" ? arquivos : ajustes).push(r)
        const web = {source: "web", name: qsTr("Pesquisar “%1” na web").arg(campo.text.trim()), subtitle: qsTr("Navegador padrão"), icon: ""}
        const linhas = []
        let ordem = 0
        const grupo = (titulo, itens) => {
            if (itens.length === 0)
                return
            linhas.push({titulo: titulo})
            for (const item of itens)
                linhas.push({item: item, ordem: ordem++})
        }
        if (aba === "tudo") {
            const primeiro = sobre.apps.length > 0 ? sobre.apps[0] : null
            const resto = lista => lista.filter(r => r !== primeiro)
            if (primeiro)
                grupo(qsTr("MELHOR RESULTADO"), [primeiro])
            grupo(qsTr("APPS"), resto(apps).slice(0, 4))
            grupo(qsTr("ARQUIVOS"), resto(arquivos).slice(0, 5))
            grupo(qsTr("AJUSTES E MAIS"), resto(ajustes).slice(0, 4))
            grupo(qsTr("WEB"), [web])
        } else if (aba === "apps") {
            grupo(qsTr("APPS"), apps)
        } else if (aba === "arquivos") {
            grupo(qsTr("ARQUIVOS"), arquivos.slice(0, 100))
        } else if (aba === "ajustes") {
            grupo(qsTr("AJUSTES E MAIS"), ajustes)
        } else {
            grupo(qsTr("WEB"), [web])
        }
        return linhas
    }
    readonly property var achados: linhasDaBusca.filter(l => l.item !== undefined).map(l => l.item)
    readonly property var atual: achados.length > 0 ? achados[Math.min(escolhido, achados.length - 1)] : null
    function abreAchado(item) {
        if (!item)
            return
        if (item.source === "web")
            sobre.buscaNaWeb(campo.text)
        else
            sobre.abreResultado(item)
    }
    function anda(quanto) {
        escolhido = Math.max(0, Math.min(achados.length - 1, Math.min(escolhido, achados.length - 1) + quanto))
        for (let i = 0; i < linhasDaBusca.length; ++i)
            if (linhasDaBusca[i].ordem === escolhido)
                resultados.positionViewAtIndex(i, ListView.Contain)
    }
    function idDoContexto(item) {
        if (!item || item.source === "web")
            return ""
        return item.source === "app" ? item.id
             : item.url ? "arquivo:" + decodeURIComponent(String(item.url).replace(/^file:\/\//, "")) : ""
    }

    Item {
        id: areaDaBusca
        objectName: "buscaDoMenu"
        x: menu.margem
        y: menu.margem
        width: areaDoInicio.width
        height: areaDoInicio.height
        visible: menu.buscando
        Row {
            id: abas
            spacing: 4
            Repeater {
                model: [{chave: "tudo", texto: qsTr("Tudo")}, {chave: "apps", texto: qsTr("Apps")}, {chave: "arquivos", texto: qsTr("Arquivos")},
                        {chave: "ajustes", texto: qsTr("Ajustes")}, {chave: "web", texto: qsTr("Web")}]
                Rectangle {
                    id: umaAba
                    required property var modelData
                    readonly property bool ligada: menu.aba === modelData.chave
                    objectName: "abaDoMenu:" + modelData.chave
                    width: nomeDaAba.implicitWidth + 24
                    height: 28
                    radius: Gurim.raio(6, width, height)
                    color: ligada ? menu.aparencia.accentColor : Qt.alpha(menu.tinta, toqueDaAba.containsMouse ? 0.10 : 0)
                    Accessible.role: Accessible.PageTab
                    Accessible.name: modelData.texto
                    Letra {
                        id: nomeDaAba
                        anchors.centerIn: parent
                        text: umaAba.modelData.texto
                        color: umaAba.ligada ? Gurim.sobre(menu.aparencia.accentColor) : menu.tinta
                        font.weight: umaAba.ligada ? Font.DemiBold : Font.Normal
                    }
                    MouseArea {
                        id: toqueDaAba
                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: {
                            menu.aba = umaAba.modelData.chave
                            menu.escolhido = 0
                        }
                    }
                }
            }
        }
        ListView {
            id: resultados
            objectName: "resultadosDoMenu"
            y: 38
            width: parent.width - detalhes.width - 14
            height: parent.height - y
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: menu.linhasDaBusca
            delegate: Item {
                id: achado
                required property var modelData
                readonly property var item: modelData.item ?? null
                readonly property bool aceso: item !== null && Math.min(menu.escolhido, menu.achados.length - 1) === modelData.ordem
                objectName: item ? "achadoDoMenu:" + modelData.ordem : "grupoDoMenu"
                width: resultados.width
                height: item ? 48 : 26
                Rotulo {
                    visible: achado.item === null
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 5
                    text: achado.modelData.titulo || ""
                }
                Rectangle {
                    visible: achado.item !== null
                    anchors.fill: parent
                    anchors.bottomMargin: 2
                    radius: Gurim.raioDoCartao()
                    color: achado.aceso ? Qt.alpha(menu.destaque, 0.14) : "transparent"
                    border.width: achado.aceso ? 1 : 0
                    border.color: menu.destaque
                }
                IconeDoApp {
                    visible: achado.item !== null && achado.item.source !== "web"
                    x: 10
                    anchors.verticalCenter: parent.verticalCenter
                    width: 30
                    height: 30
                    fonte: achado.item ? achado.item.icon || "" : ""
                    nome: achado.item ? achado.item.name : ""
                    tinta: menu.tinta
                }
                Icone {
                    visible: achado.item !== null && achado.item.source === "web"
                    x: 15
                    anchors.verticalCenter: parent.verticalCenter
                    nome: "world-clocks"
                    cor: menu.tinta
                    tamanho: 20
                }
                Letra {
                    visible: achado.item !== null
                    x: 52
                    y: segunda.text === "" ? 14 : 6
                    width: parent.width - 62
                    text: achado.item ? achado.item.name : ""
                    font.weight: Font.DemiBold
                }
                Letra {
                    id: segunda
                    x: 52
                    y: 24
                    width: parent.width - 62
                    text: !achado.item ? "" : achado.item.source === "app" ? qsTr("Aplicativo")
                        : [achado.item.subtitle, achado.item.props].filter(t => t).join(" · ")
                    font.pixelSize: 11
                    opacity: 0.85
                }
                MouseArea {
                    anchors.fill: parent
                    enabled: achado.item !== null
                    hoverEnabled: true
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    onPositionChanged: menu.escolhido = achado.modelData.ordem
                    onPressed: mouse => {
                        const de = menu.idDoContexto(achado.item)
                        if (mouse.button === Qt.RightButton && de !== "")
                            menu.menuDoApp(de, achado, mouse.x, mouse.y)
                    }
                    onClicked: mouse => {
                        if (mouse.button === Qt.LeftButton)
                            menu.abreAchado(achado.item)
                    }
                }
            }
        }
        // O que se faz com o escolhido: as mesmas linhas do menu do botão direito.
        Cartao {
            id: detalhes
            objectName: "detalhesDoMenu"
            anchors.right: parent.right
            y: 38
            width: Math.round(parent.width * 0.34)
            height: parent.height - y
            visible: menu.atual !== null
            clip: true
            readonly property string de: menu.idDoContexto(menu.atual)
            readonly property var acoes: de === "" ? [] : (menu.sobre.versao, menu.modelo.menu(de)).filter(l => l.id !== "")
            Column {
                id: cabecaDosDetalhes
                y: 18
                width: parent.width
                spacing: 6
                Item {
                    width: parent.width
                    height: 76
                    IconeDoApp {
                        anchors.centerIn: parent
                        width: 68
                        height: 68
                        visible: menu.atual !== null && menu.atual.source !== "web" && !foto.visible
                        fonte: menu.atual ? menu.atual.icon || "" : ""
                        nome: menu.atual ? menu.atual.name : ""
                        tinta: menu.tinta
                    }
                    Icone {
                        anchors.centerIn: parent
                        visible: menu.atual !== null && menu.atual.source === "web"
                        nome: "world-clocks"
                        cor: menu.tinta
                        tamanho: 56
                    }
                    Image {
                        id: foto
                        anchors.centerIn: parent
                        width: 130
                        height: 76
                        asynchronous: true
                        fillMode: Image.PreserveAspectFit
                        sourceSize: Qt.size(260, 152)
                        visible: status === Image.Ready && implicitWidth > 1
                        source: menu.atual && menu.atual.source === "file" && menu.atual.url ? "image://miniatura/" + encodeURIComponent(menu.atual.url) : ""
                    }
                }
                Letra {
                    x: 12
                    width: parent.width - 24
                    horizontalAlignment: Text.AlignHCenter
                    text: menu.atual ? menu.atual.name : ""
                    font.pixelSize: 15
                    font.weight: Font.DemiBold
                    elide: Text.ElideMiddle
                }
                Rectangle {
                    x: 12
                    width: parent.width - 24
                    height: 1
                    color: Qt.alpha(menu.tinta, 0.13)
                }
            }
            ListView {
                x: 8
                y: cabecaDosDetalhes.y + cabecaDosDetalhes.height + 6
                width: parent.width - 16
                height: parent.height - y - 8
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                // "Abrir" serve a tudo; um arquivo já traz o dele.
                model: [{id: "", text: qsTr("Abrir"), enabled: true}].concat(detalhes.acoes.filter(l => l.id !== "fopen" && l.id !== "new"))
                delegate: Rectangle {
                    id: acao
                    required property var modelData
                    objectName: "acaoDoMenu:" + modelData.id
                    width: ListView.view.width
                    height: 32
                    radius: Gurim.raio(6, width, height)
                    color: Qt.alpha(menu.tinta, toqueDaAcao.containsMouse ? 0.10 : 0)
                    Letra {
                        x: 10
                        width: parent.width - 20
                        anchors.verticalCenter: parent.verticalCenter
                        text: acao.modelData.text
                    }
                    MouseArea {
                        id: toqueDaAcao
                        anchors.fill: parent
                        hoverEnabled: true
                        enabled: acao.modelData.enabled
                        onClicked: {
                            if (acao.modelData.id === "")
                                menu.abreAchado(menu.atual)
                            else
                                menu.sobre.executaDoMenu(detalhes.de, acao.modelData.id)
                        }
                    }
                }
            }
        }
    }

    // --- Embaixo: a busca, os cartões, a conta, os ajustes e a energia ---
    // O menu solto sobre a linha dos botões: "energia", "conta" ou "ajustes". O menu de apps continua aberto.
    property string solto: ""
    property real soltoX: 0
    property real soltoY: 0
    property int fotos: 0 // muda a cada abertura: a foto trocada nas Configurações aparece
    readonly property QtObject energia: ilha ? ilha.power : null
    readonly property bool cabemCartoes: ilha !== null && disponivel >= sobraFixa + 3 * 84 + 12 + 200

    function abreSolto(qual, item) {
        if (solto === qual) {
            solto = ""
            return
        }
        const p = item.mapToItem(menu, item.width, 0)
        soltoX = p.x
        soltoY = p.y - 8
        solto = qual
        if (qual === "energia" && energia)
            energia.panelOpened()
    }
    readonly property var linhasSoltas: {
        const separa = {id: "", icone: "", texto: ""}
        const linha = (id, icone, texto, marcada) => ({id: id, icone: icone, texto: texto, marcada: marcada === true, ativa: true, perigo: false})
        if (solto === "energia")
            return (energia ? energia.rows : []).map(l => l.separator ? separa
                : {id: "energia:" + l.action, icone: l.icon || "", ativa: l.allowed !== false, marcada: false,
                   perigo: energia.confirm === l.action, texto: energia.confirm === l.action ? qsTr("Confirmar: %1").arg(l.name) : l.name})
        if (solto === "conta") {
            return [linha("account", "contact", qsTr("Sua conta, foto e senha")),
                    linha("accountLock", "lock", qsTr("Bloqueio de tela")),
                    linha("accountLook", "personalize", qsTr("Aparência")),
                    linha("accountNotices", "bell", qsTr("Notificações")),
                    linha("explorer", "folder-open", qsTr("Pasta pessoal")),
                    separa,
                    linha("lock", "lock", qsTr("Bloquear agora"))]
        }
        if (solto === "ajustes")
            return (cabemCartoes ? [linha("cartoes", "calendar", qsTr("Cards junto dos favoritos"), modelo.appMenuWidgets)] : []).concat([
                    linha("grade", "grid-view", qsTr("Usar a grade em tela cheia")),
                    separa,
                    linha("ilha", "dock", qsTr("Configurações da Ilha")),
                    linha("windowsSettings", "settings", qsTr("Configurações do sistema"))])
        return []
    }
    function escolheSolto(id) {
        const sobre = menu.sobre, ilha = menu.ilha, modelo = menu.modelo
        if (id.startsWith("energia:")) {
            const acao = Number(id.slice(8)), e = menu.energia
            if (e.confirm === acao) {
                e.confirmed()
            } else {
                e.activate(acao)
                if (e.confirm >= 0)
                    return // desligar, reiniciar e sair perguntam na própria linha
            }
        } else if (id === "cartoes") {
            solto = ""
            modelo.requestAppMenuWidgets(!modelo.appMenuWidgets)
            return
        } else if (id === "grade") {
            solto = ""
            sobre.menuDe = ""
            modelo.requestAppMenu(false)
            return
        } else if (id === "ilha") {
            ilha.openSettings()
        } else {
            ilha.controlCenter.launch(id)
        }
        solto = ""
        sobre.fecha()
    }

    Rectangle {
        id: fundoDoCampo
        x: menu.margem
        y: menu.height - menu.margem - height
        width: menu.width - 2 * menu.margem - (menu.cabemCartoes ? 4 : 3) * (menu.alturaDaBusca + 8)
        height: menu.alturaDaBusca
        radius: Gurim.raioDoCartao()
        color: Qt.alpha(menu.tinta, 0.07)
        border.width: 1
        border.color: menu.buscando ? menu.destaque : Qt.alpha(menu.tinta, 0.18)
        Icone {
            x: 14
            anchors.verticalCenter: parent.verticalCenter
            nome: "search"
            cor: menu.tinta
            tamanho: 18
        }
        Letra {
            x: 42
            anchors.verticalCenter: parent.verticalCenter
            visible: campo.text.length === 0
            opacity: 0.85
            font.pixelSize: 15
            text: qsTr("Pesquisar apps, arquivos e ajustes")
        }
        TextInput {
            id: campo
            objectName: "campoDoMenu"
            anchors.fill: parent
            anchors.leftMargin: 42
            anchors.rightMargin: 14
            verticalAlignment: TextInput.AlignVCenter
            clip: true
            color: menu.tinta
            selectionColor: menu.aparencia.accentColor
            selectedTextColor: Gurim.sobre(menu.aparencia.accentColor)
            font.family: inter.font.family
            font.pixelSize: 15
            Accessible.role: Accessible.EditableText
            Accessible.name: qsTr("Pesquisar apps, arquivos e ajustes")
            Accessible.searchEdit: true
            onTextChanged: {
                menu.escolhido = 0
                resultados.positionViewAtBeginning()
                if (menu.sobre.emMenu && menu.sobre.buscaGlobal)
                    menu.sobre.buscaGlobal.setQuery(text)
            }
            Keys.onUpPressed: menu.anda(-1)
            Keys.onDownPressed: menu.anda(1)
            Keys.onReturnPressed: menu.abreAchado(menu.atual)
            Keys.onEnterPressed: menu.abreAchado(menu.atual)
        }
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.NoButton
            cursorShape: Qt.IBeamCursor
        }
    }
    Row {
        anchors.right: parent.right
        anchors.rightMargin: menu.margem
        anchors.verticalCenter: fundoDoCampo.verticalCenter
        spacing: 8
        BotaoDoMenu {
            objectName: "botaoDosCards"
            visible: menu.cabemCartoes
            height: menu.alturaDaBusca
            width: height
            radius: Gurim.raioDoCartao()
            aceso: menu.abaDeCards && menu.inicio
            dica: aceso ? qsTr("Voltar aos favoritos") : qsTr("Cards do sistema")
            // Um painel de cards, e não a grade de ícones: por isso é desenhado aqui.
            Item {
                anchors.centerIn: parent
                width: 18
                height: 18
                Repeater {
                    model: [[0, 0, 8, 11], [0, 13, 8, 5], [10, 0, 8, 5], [10, 7, 8, 11]]
                    delegate: Rectangle {
                        required property var modelData
                        x: modelData[0]
                        y: modelData[1]
                        width: modelData[2]
                        height: modelData[3]
                        radius: 2
                        color: menu.abaDeCards && menu.inicio ? menu.tinta : "transparent"
                        border.width: 1.4
                        border.color: menu.tinta
                    }
                }
            }
            onTocado: {
                const abre = !(menu.abaDeCards && menu.inicio)
                menu.solto = ""
                campo.text = ""
                menu.todos = false
                menu.abaDeCards = abre
            }
            onTocadoDireito: menu.abreSolto("ajustes", this)
        }
        BotaoDoMenu {
            id: botaoDaConta
            objectName: "contaDoMenu"
            height: menu.alturaDaBusca
            width: height
            radius: Gurim.raioDoCartao()
            icone: fotoDaConta.visible ? "" : "contact"
            lado: 18
            aceso: menu.solto === "conta"
            dica: qsTr("Sua conta")
            Image {
                id: fotoDaConta
                objectName: "fotoDoMenu"
                anchors.fill: parent
                anchors.margins: 3
                cache: false
                sourceSize: Qt.size(76, 76)
                visible: status === Image.Ready && implicitWidth > 1
                // O raio é o do botão menos a margem, no dobro da medida.
                source: menu.fotos > 0 ? "image://perfil/" + menu.fotos + "/10" : ""
            }
            onTocado: {
                menu.ilha.controlCenter.launch("account")
                menu.sobre.fecha()
            }
            onTocadoDireito: menu.abreSolto("conta", this)
        }
        BotaoDoMenu {
            objectName: "ajustesDoMenu"
            height: menu.alturaDaBusca
            width: height
            radius: Gurim.raioDoCartao()
            icone: "settings"
            lado: 18
            aceso: menu.solto === "ajustes"
            dica: qsTr("Configurações")
            onTocado: {
                menu.ilha.controlCenter.launch("windowsSettings")
                menu.sobre.fecha()
            }
            onTocadoDireito: menu.abreSolto("ajustes", this)
        }
        BotaoDoMenu {
            objectName: "energiaDoMenu"
            height: menu.alturaDaBusca
            width: height
            radius: Gurim.raioDoCartao()
            icone: "power"
            lado: 18
            aceso: menu.solto === "energia"
            dica: qsTr("Energia")
            onTocado: menu.abreSolto("energia", this)
            onTocadoDireito: menu.abreSolto("ajustes", this)
        }
    }

    // Com o menu solto aberto, o clique fora dele só o dispensa (e o de outro botão da linha o troca).
    MouseArea {
        width: parent.width
        height: fundoDoCampo.y - 7
        visible: menu.solto !== ""
        acceptedButtons: Qt.AllButtons
        onPressed: menu.solto = ""
    }
    Rectangle {
        id: painelSolto
        objectName: "soltoDoMenu"
        visible: menu.solto !== ""
        width: 252
        height: colunaSolta.height + 12
        x: Math.max(8, Math.min(menu.width - width - 8, Math.round(menu.soltoX - width)))
        y: Math.max(8, Math.min(menu.height - height - 8, Math.round(menu.soltoY - height)))
        radius: Gurim.raioDoCartao() + 4
        color: menu.aparencia.solidBackground
        border.width: 1
        border.color: Qt.alpha(menu.tinta, 0.18)
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
        }
        Column {
            id: colunaSolta
            x: 6
            y: 6
            width: parent.width - 12
            Repeater {
                model: menu.linhasSoltas
                delegate: Item {
                    id: solta
                    required property var modelData
                    readonly property bool separador: modelData.id === ""
                    objectName: "soltaDoMenu:" + modelData.id
                    width: colunaSolta.width
                    height: separador ? 9 : 34
                    Accessible.role: separador ? Accessible.Separator : Accessible.MenuItem
                    Accessible.name: modelData.texto
                    Accessible.onPressAction: if (!separador && modelData.ativa) menu.escolheSolto(modelData.id)
                    Rectangle {
                        visible: solta.separador
                        anchors.centerIn: parent
                        width: parent.width - 12
                        height: 1
                        color: Qt.alpha(menu.tinta, 0.15)
                    }
                    Rectangle {
                        visible: !solta.separador && solta.modelData.ativa && (toqueSolto.containsMouse || solta.modelData.perigo)
                        anchors.fill: parent
                        radius: Gurim.raioDoCartao()
                        color: solta.modelData.perigo === true ? Qt.alpha("#e5484d", 0.24) : Qt.alpha(menu.tinta, 0.12)
                    }
                    Icone {
                        x: 10
                        anchors.verticalCenter: parent.verticalCenter
                        visible: !solta.separador
                        nome: solta.modelData.icone
                        cor: menu.tinta
                        tamanho: 16
                    }
                    Letra {
                        x: 36
                        width: parent.width - 36 - 32
                        anchors.verticalCenter: parent.verticalCenter
                        visible: !solta.separador
                        opacity: solta.modelData.ativa ? 1 : 0.7
                        text: solta.modelData.texto
                    }
                    Icone {
                        anchors.right: parent.right
                        anchors.rightMargin: 10
                        anchors.verticalCenter: parent.verticalCenter
                        visible: solta.modelData.marcada === true
                        nome: "check"
                        cor: menu.destaque
                        tamanho: 16
                    }
                    MouseArea {
                        id: toqueSolto
                        anchors.fill: parent
                        hoverEnabled: true
                        enabled: !solta.separador && solta.modelData.ativa === true
                        onClicked: menu.escolheSolto(solta.modelData.id)
                    }
                }
            }
        }
    }
}
