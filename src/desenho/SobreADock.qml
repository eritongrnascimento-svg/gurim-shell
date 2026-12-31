// O que abre por cima da dock, numa superfície do tamanho da tela que só existe enquanto algo está
// aberto (como a dos painéis da ilha): o menu do botão direito de um ícone, a lista das janelas de um
// app, ou a grade de apps em tela cheia (o botão dos apps). O clique fora e o Esc fecham. O menu fica
// acima da dock, sem cobri-la; a grade cobre a tela, sobre o vidro.
import QtQuick
import Ilha
import "gurim.js" as Gurim
import "pastas.js" as Pastas

Item {
    id: sobre

    required property QtObject modelo    // DockModel
    required property QtObject aparencia // as cores da ilha principal
    // Gurim OS: menus, grade, central e busca abrem sobre janelas e têm fundo próprio: a cor do tema,
    // não a que segue o papel de parede (aparencia.text), que podia sumir num menu opaco.
    readonly property color tinta: aparencia.solidText ?? aparencia.text
    property QtObject buscaGlobal: null // KRunner, criado só enquanto a grade está aberta
    // O IslandModel da ilha principal: a central de controle da barra do Gurim 11 usa o dele.
    property QtObject ilha: null

    // O item cujo menu está aberto (o id do app, ou "trash"); vazio: nada aberto.
    property string menuDe: ""
    // Menu de contexto aberto na grade em tela cheia; não fecha a grade ao dispensá-lo.
    property string contextoDaGrade: ""
    // Em vez do menu, a lista das janelas do app.
    property bool janelas: false
    // O meio do ícone e a linha em que o menu se apoia, nas coordenadas desta superfície.
    // Sem valor ligado ao tamanho: quem abre o menu os escreve, e uma ligação viva os reescreveria quando
    // a superfície recebe o tamanho da tela, na primeira vez que aparece (o menu caía sobre a dock).
    property real ancora: 0
    property real chao: 0
    readonly property bool aberto: menuDe !== ""
    // A grade de apps: o item é o botão dos apps.
    readonly property bool grade: menuDe === "launcher"
    // Gurim OS: no lugar da grade, o menu de apps (MenuDeApps.qml).
    readonly property bool emMenu: grade && modelo.appMenu
    // Onde o menu do botão direito se apoia quando sai do menu de apps (`chao` segura o próprio menu).
    property real chaoDoContexto: 0
    // Uma linha do menu do botão direito escolhida dentro do menu de apps: fixar e favoritar deixam o
    // menu aberto; o resto abre outra coisa, e ele sai da frente.
    function executaDoMenu(de, qual) {
        const modelo = sobre.modelo
        if (["pin", "unpin", "favorite", "outfolder", "fcopy"].indexOf(qual) < 0)
            fecha()
        modelo.runMenu(de, qual)
    }
    // Gurim OS (barra do Gurim 11): a busca, que se apoia na ponta esquerda da barra, e a central de
    // controle, na direita. Não são menus da dock: o DockModel não tem linhas para elas.
    readonly property bool buscaAberta: menuDe === "busca"
    readonly property bool centralAberta: menuDe === "central"
    readonly property bool itensAbertos: menuDe === "itensDaBarra"
    // Gurim OS: o menu do G (energia e o atalho para todos os apps).
    readonly property bool energiaAberta: menuDe === "energia"
    // A grade pedida de dentro de um menu: a dock a abre (com a busca global, que só ela cria).
    signal pedeGrade()
    readonly property bool menuGradeOpen: grade && contextoDaGrade !== ""
    readonly property bool proprio: buscaAberta || centralAberta || itensAbertos || energiaAberta
    property string arquivoSelecionadoId: ""
    readonly property var arquivoSelecionado: {
        const resultados = apps.filter(item => item.source === "file")
        if (resultados.length === 0)
            return null
        return resultados.find(item => item.id === arquivoSelecionadoId) || resultados[0]
    }
    property real progressoGrade: 0
    // Gurim 11: a busca, a central e os itens da barra sobem e aparecem ao abrir e descem ao fechar.
    property real progressoDaBarra: 0
    onProprioChanged: {
        if (proprio) {
            barraSaindo.stop()
            barraEntrando.from = progressoDaBarra
            barraEntrando.restart()
        } else {
            barraSaindo.stop()
            progressoDaBarra = 0
        }
    }
    readonly property var apps: {
        if (!grade && !buscaAberta)
            return []
        const query = buscaAberta ? buscaDaBarra.text : emMenu ? menuDeApps.consulta : busca.text
        const local = modelo.appsMatching(query)
        const merged = []
        const names = new Set()
        const filePaths = new Set()
        for (const app of local) {
            const name = String(app.name || "").trim().toLocaleLowerCase()
            names.add(name)
            merged.push({id: app.id, name: app.name, icon: app.icon, exec: app.exec, path: app.path,
                         categories: app.categories, folder: app.folder, source: "app"})
        }
        // Sem busca, a grade junta em pastas os apps de contêineres e os módulos de um mesmo programa.
        if (!query.trim() && emMenu)
            return []
        if (!query.trim() && grade)
            return (modelo.gridFoldersVersion, Pastas.agrupar(merged, modelo.groupMode))
        if (!query.trim() || !buscaGlobal)
            return merged
        // KRunner consulta os mesmos plugins do Plasma (apps, módulos de Configurações, Baloo e demais runners).
        for (const result of buscaGlobal.results) {
            const source = result.source || "runner"
            if (source === "file") {
                const path = String(result.url || "")
                if (!path || filePaths.has(path))
                    continue
                filePaths.add(path)
                merged.push({id: result.id, matchId: result.matchId, name: result.name,
                             icon: result.icon, subtitle: result.subtitle, source: "file",
                             url: path, path: result.path || "", props: result.props || ""})
                continue
            }
            const name = String(result.name || "").trim().toLocaleLowerCase()
            if (!name || names.has(name))
                continue
            names.add(name)
            merged.push({id: "runner:" + result.matchId, matchId: result.matchId, name: result.name,
                         icon: result.icon, subtitle: result.subtitle, source: "runner",
                         url: result.url || "", props: result.props || ""})
        }
        return merged
    }
    onAppsChanged: {
        if (arquivoSelecionado && arquivoSelecionado.id !== arquivoSelecionadoId)
            arquivoSelecionadoId = arquivoSelecionado.id
        else if (!arquivoSelecionado)
            arquivoSelecionadoId = ""
    }
    // A forma que o KWin desfoca (glass_region.h): a tela toda, enquanto a grade está aberta.
    // Gurim OS: os painéis do Gurim 11 (busca, central, itens, energia) também ficam sobre o vidro.
    readonly property var formasDoVidro: {
        if (!modelo.glassShown)
            return []
        if (emMenu)
            return menuDeApps.opacity <= 0 ? []
                : [{x: menuDeApps.x, y: menuDeApps.y + (1 - menuDeApps.passo) * 14, largura: menuDeApps.width, altura: menuDeApps.height,
                    raio: menuDeApps.radius, ombro: -1, esquerda: false, direita: false, opacidade: menuDeApps.opacity}]
        if (grade)
            return [{x: 0, y: 0, largura: width, altura: height, raio: 0, ombro: -1, esquerda: false, direita: false, opacidade: 1}]
        const formas = []
        for (const p of [painelDaBusca, painelDaCentral, painelDosItens, painelDeEnergia])
            if (p.visible && p.opacity > 0)
                formas.push({x: p.x, y: p.y + (1 - progressoDaBarra) * 12, largura: p.width, altura: p.height,
                             raio: p.radius, ombro: -1, esquerda: false, direita: false, opacidade: p.opacity})
        return formas
    }
    onGradeChanged: {
        if (grade) {
            contextoDaGrade = ""
            pastaAberta = null
            busca.text = ""
            if (buscaGlobal)
                buscaGlobal.setQuery("")
            // (emMenu ainda pode não ter mudado: depende da mesma `grade`)
            if (modelo.appMenu)
                menuDeApps.abriu()
            else
                busca.forceActiveFocus()
            gradeSaindo.stop()
            progressoGrade = 0
            gradeEntrando.restart()
        }
    }
    onBuscaAbertaChanged: {
        if (buscaAberta) {
            buscaDaBarra.text = ""
            escolhido = 0
            if (buscaGlobal)
                buscaGlobal.setQuery("")
            buscaDaBarra.forceActiveFocus()
        }
    }
    // A linha escolhida com as setas na busca da barra; a última é a da web.
    property int escolhido: 0
    readonly property var achados: buscaAberta ? apps.slice(0, 120) : [] // a lista rola (roda do mouse)
    // A busca na web: o navegador padrão, no DuckDuckGo.
    function buscaNaWeb(texto) {
        const termo = texto.trim()
        if (!termo)
            return
        fecha()
        Qt.openUrlExternally("https://duckduckgo.com/?q=" + encodeURIComponent(termo))
    }
    function abreEscolhido() {
        if (escolhido < achados.length)
            abreResultado(achados[escolhido])
        else
            buscaNaWeb(buscaDaBarra.text)
    }
    function abreApp(id) {
        const modelo = sobre.modelo
        // Ao abrir um membro da pasta, fecha primeiro o painel interno e depois a grade.
        // `fecha()` sozinho encerraria apenas a pasta por causa da proteção para cliques de retorno.
        pastaAberta = null
        contextoDaGrade = ""
        fecha()
        modelo.startApp(id)
    }
    // A pasta aberta na grade (um item de Pastas.agrupar), ou null.
    property var pastaAberta: null
    // Gurim OS: o painel da pasta nasce da própria pasta, com zoom (e volta para ela ao fechar).
    // `pastaMostrada` segura o conteúdo enquanto o painel encolhe; `origemDaPasta`, o meio da pasta.
    property var pastaMostrada: null
    property point origemDaPasta: Qt.point(width / 2, height / 2)
    property real aberturaDaPasta: 0
    onPastaAbertaChanged: {
        pastaAbrindo.stop()
        pastaFechando.stop()
        if (pastaAberta) {
            pastaMostrada = pastaAberta
            pastaAbrindo.start()
        } else {
            pastaFechando.start()
        }
    }
    NumberAnimation {
        id: pastaAbrindo
        target: sobre
        property: "aberturaDaPasta"
        to: 1
        duration: 240
        easing.type: Easing.OutBack
        easing.overshoot: 0.9
    }
    NumberAnimation {
        id: pastaFechando
        target: sobre
        property: "aberturaDaPasta"
        to: 0
        duration: 170
        easing.type: Easing.InCubic
        onFinished: sobre.pastaMostrada = null
    }
    function abreResultado(resultado) {
        if (resultado.source === "pasta") {
            pastaAberta = resultado
        } else if (resultado.source === "runner" || resultado.source === "file") {
            if (buscaGlobal && buscaGlobal.runMatch(resultado.matchId))
                fecha()
        } else {
            abreApp(resultado.id)
        }
    }
    // Os menus mudam com o que a dock mostra (a lixeira que perguntou, o app que abriu).
    property int versao: 0
    readonly property var linhas: menuGradeOpen ? (versao, modelo.menu(contextoDaGrade))
        : aberto && !proprio ? (versao, janelas ? modelo.windowMenu(menuDe) : modelo.menu(menuDe)) : []
    // Um item sem menu (ou que sumiu) não fica aberto. Um instante depois: fechar daqui de dentro
    // mudava o que as linhas olham, e o Qt avisava de laço.
    onMenuDeChanged: Qt.callLater(confere)
    onVersaoChanged: Qt.callLater(confere)
    function confere() {
        if (aberto && !grade && !proprio && linhas.length === 0)
            fecha()
    }

    function fecha() {
        if (pastaAberta && grade && contextoDaGrade === "") {
            pastaAberta = null
            return
        }
        if (contextoDaGrade !== "") {
            contextoDaGrade = ""
            return
        }
        if (emMenu && voltando && menuDeApps.volta())
            return
        if (grade) {
            gradeEntrando.stop()
            gradeSaindo.stop()
            gradeSaindo.start()
        } else if (proprio) {
            barraEntrando.stop()
            if (!barraSaindo.running)
                barraSaindo.start()
        } else {
            menuDe = ""
        }
    }

    NumberAnimation {
        id: gradeEntrando
        target: sobre
        property: "progressoGrade"
        to: 1
        duration: 404
        easing.type: Easing.Linear
    }
    NumberAnimation {
        id: gradeSaindo
        target: sobre
        property: "progressoGrade"
        to: 0
        duration: 190
        easing.type: Easing.Linear
        onFinished: sobre.menuDe = ""
    }
    NumberAnimation {
        id: barraEntrando
        target: sobre
        property: "progressoDaBarra"
        to: 1
        duration: 220
        easing.type: Easing.OutCubic
    }
    NumberAnimation {
        id: barraSaindo
        target: sobre
        property: "progressoDaBarra"
        to: 0
        duration: 150
        easing.type: Easing.InCubic
        onFinished: sobre.menuDe = ""
    }

    Connections {
        target: sobre.modelo
        function onMenuChanged() { sobre.versao++ }
    }

    // O que a central da barra faz (QT_LOGGING_RULES="ilha.central.debug=true"): desligado por padrão.
    LoggingCategory {
        id: registroDaCentral
        name: "ilha.central"
        defaultLogLevel: LoggingCategory.Warning
    }

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    focus: true
    // No menu de apps o Esc volta por partes; o clique fora fecha de uma vez.
    property bool voltando: false
    Keys.onEscapePressed: {
        voltando = true
        fecha()
        voltando = false
    }

    // O clique fora fecha.
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
        onPressed: (mouse) => {
            console.debug(registroDaCentral, "clique fora", mouse.x, mouse.y, sobre.menuDe)
            sobre.fecha()
        }
    }

    // O zoom do Umbriel parte do centro, com metade do tamanho final.
    Item {
        id: conteudoDaGrade
        anchors.fill: parent
        visible: sobre.grade && !sobre.emMenu
        objectName: "zoomDaGrade"
        transformOrigin: Item.Center
        // Mola crítica do Umbriel (massa 1, amortecimento 1, rigidez 900).
        // Em 404 ms a energia restante cai abaixo do limite de 0,0001.
        readonly property real tempo: 12.12 * sobre.progressoGrade
        readonly property real zoom: sobre.progressoGrade >= 1 ? 1 : 1 - (1 + tempo) * Math.exp(-tempo)
        scale: 0.5 + 0.5 * zoom
        opacity: zoom
        // A grade é estática enquanto anima; uma textura evita rerenderizar toda a árvore a cada quadro.
        // Gurim OS: só enquanto anima; parada, a textura de tela cheia só gastava memória de vídeo.
        layer.enabled: gradeEntrando.running || gradeSaindo.running
        layer.smooth: true

        Rectangle {
            objectName: "fundoDaGrade"
            anchors.fill: parent
        // Sobre o vidro, meio transparente; sem o desfoque, quase liso, para os nomes se lerem.
        color: Qt.alpha(sobre.aparencia.solidBackground, sobre.modelo.glassShown ? 0.55 : 0.94)
    }
    Rectangle {
        id: campo
        visible: sobre.grade
        anchors.horizontalCenter: parent.horizontalCenter
        y: Math.round(sobre.height * 0.07)
        width: Math.min(420, sobre.width - 48)
        height: 38
        radius: Gurim.raio(10, width, height)
        color: Qt.alpha(sobre.tinta, 0.10)
        border.width: 1
        border.color: Qt.alpha(sobre.tinta, busca.activeFocus ? 0.45 : 0.18)
        // O clique no campo não fecha a grade. Gurim OS: o cursor de texto sobre o campo inteiro.
        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.IBeamCursor
            onPressed: busca.forceActiveFocus()
        }
        Text {
            anchors.fill: busca
            verticalAlignment: Text.AlignVCenter
            visible: busca.text.length === 0
            color: sobre.tinta
            opacity: 0.75
            font: busca.font
            text: qsTr("Buscar no GurimPad: apps, arquivos e configurações")
        }
        TextInput {
            id: busca
            objectName: "buscaDaGrade"
            anchors.fill: parent
            anchors.leftMargin: 14
            anchors.rightMargin: 14
            verticalAlignment: TextInput.AlignVCenter
            clip: true
            color: sobre.tinta
            selectionColor: sobre.aparencia.accentColor
            font.family: inter.font.family
            font.pixelSize: 15
            Accessible.role: Accessible.EditableText
            Accessible.name: qsTr("Buscar no GurimPad: apps, arquivos e configurações")
            Accessible.searchEdit: true
            onTextChanged: if (sobre.grade && sobre.buscaGlobal) sobre.buscaGlobal.setQuery(text)
            // Enter abre o primeiro achado, inclusive arquivos e módulos de Configurações.
            Keys.onReturnPressed: if (sobre.apps.length > 0) sobre.abreResultado(sobre.apps[0])
            Keys.onEnterPressed: if (sobre.apps.length > 0) sobre.abreResultado(sobre.apps[0])
        }
    }
    // Gurim OS: como a grade junta os apps — só as pastas automáticas (contêineres, programas e as
    // suas) ou tudo por categoria. Some durante a busca.
    Row {
        id: modosDaGrade
        objectName: "modosDaGrade"
        visible: sobre.grade && busca.text.length === 0
        anchors.verticalCenter: campo.verticalCenter
        anchors.left: campo.right
        anchors.leftMargin: 12
        spacing: 4
        Repeater {
            model: [{chave: "auto", texto: qsTr("Aplicativos")}, {chave: "categoria", texto: qsTr("Categorias")}]
            Rectangle {
                id: modo
                required property var modelData
                objectName: "modoDaGrade:" + modelData.chave
                readonly property bool ligado: sobre.modelo.groupMode === modelData.chave
                width: rotulo.implicitWidth + 24
                height: 30
                radius: height / 2
                color: Qt.alpha(sobre.tinta, ligado ? 0.22 : toqueDoModo.containsMouse ? 0.12 : 0.06)
                border.width: 1
                border.color: Qt.alpha(sobre.tinta, ligado ? 0.35 : 0.14)
                Text {
                    id: rotulo
                    anchors.centerIn: parent
                    color: sobre.tinta
                    font.family: inter.font.family
                    font.pixelSize: 12
                    font.weight: modo.ligado ? Font.DemiBold : Font.Normal
                    text: modo.modelData.texto
                }
                MouseArea {
                    id: toqueDoModo
                    anchors.fill: parent
                    hoverEnabled: true
                    Accessible.role: Accessible.Button
                    Accessible.name: modo.modelData.texto
                    onClicked: {
                        sobre.pastaAberta = null
                        sobre.modelo.requestGroupMode(modo.modelData.chave)
                    }
                }
            }
        }
    }
    GridView {
        id: quadro // não `grade`: o id esconderia a propriedade da raiz
        objectName: "gradeDeApps"
        visible: sobre.grade
        readonly property int colunas: Math.max(1, Math.floor(Math.min(sobre.width * 0.84, 1400) / cellWidth))
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: campo.bottom
        anchors.topMargin: 28
        anchors.bottom: sobre.arquivoSelecionado ? detalhesDoArquivo.top : parent.bottom
        anchors.bottomMargin: sobre.arquivoSelecionado ? 12 : Math.round(sobre.height * 0.07)
        width: colunas * cellWidth
        cellWidth: 136
        cellHeight: 128
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        cacheBuffer: cellHeight * 2
        flickDeceleration: 2600
        maximumFlickVelocity: 5200
        model: sobre.emMenu ? [] : sobre.apps
        // O toque num lugar vazio da grade fecha (arrastar rola a lista).
        TapHandler {
            onTapped: (ponto) => {
                if (!quadro.itemAt(ponto.position.x + quadro.contentX, ponto.position.y + quadro.contentY))
                    sobre.fecha()
            }
        }
        delegate: Item {
            id: celula
            required property var modelData
            required property int index
            objectName: "appDaGrade:" + modelData.id
            width: quadro.cellWidth
            height: quadro.cellHeight
            Accessible.role: Accessible.Button
            Accessible.name: modelData.name
            Accessible.onPressAction: sobre.abreResultado(modelData)
            Rectangle {
                anchors.fill: parent
                anchors.margins: 6
                radius: Gurim.raio(14, width, height)
                // Gurim OS: o realce esmaece em vez de piscar.
                readonly property bool aceso: toqueDoApp.containsMouse || (celula.modelData.source === "file" && sobre.arquivoSelecionadoId === celula.modelData.id)
                opacity: aceso ? 1 : 0
                visible: opacity > 0
                Behavior on opacity { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
                color: Qt.alpha(sobre.tinta, celula.modelData.source === "file" && sobre.arquivoSelecionadoId === celula.modelData.id ? 0.16 : 0.10)
            }
            IconeDoApp {
                id: figura
                anchors.horizontalCenter: parent.horizontalCenter
                y: 14
                width: 64
                height: 64
                // Um preview indisponível é devolvido como imagem transparente 1×1 (Ready);
                // nesse caso ainda mostramos o ícone MIME do arquivo.
                visible: celula.modelData.source !== "pasta" && !miniatura.visible
                fonte: celula.modelData.icon
                nome: celula.modelData.name
                tinta: sobre.tinta
            }
            // Gurim OS: a miniatura do arquivo achado (foto, vídeo, PDF...), no lugar do ícone do tipo.
            Image {
                id: miniatura
                objectName: "miniaturaDaBusca"
                anchors.horizontalCenter: parent.horizontalCenter
                y: 10
                width: 96
                height: 72
                asynchronous: true
                fillMode: Image.PreserveAspectFit
                sourceSize: Qt.size(192, 144)
                visible: status === Image.Ready && implicitWidth > 1
                source: celula.modelData.url ? "image://miniatura/" + encodeURIComponent(celula.modelData.url) : ""
            }
            // A pasta: até quatro ícones dos apps dela, num quadrado de vidro.
            Rectangle {
                id: quadradoDaPasta
                objectName: "pastaDaGrade:" + celula.modelData.name
                visible: celula.modelData.source === "pasta"
                anchors.horizontalCenter: parent.horizontalCenter
                y: 4
                width: 84
                height: 84
                radius: Gurim.raio(20, width, height)
                color: Qt.alpha(sobre.tinta, 0.14)
                border.width: 1
                border.color: Qt.alpha(sobre.tinta, 0.18)
                Grid {
                    anchors.centerIn: parent
                    columns: 2
                    spacing: 6
                    Repeater {
                        model: celula.modelData.source === "pasta" ? celula.modelData.icons : []
                        IconeDoApp {
                            required property var modelData
                            width: 32
                            height: 32
                            fonte: modelData
                            nome: celula.modelData.name
                            tinta: sobre.tinta
                        }
                    }
                }
            }
            Text {
                // A pasta é maior que o ícone de um app: o nome dela fica logo abaixo do quadrado.
                anchors.top: celula.modelData.source === "pasta" ? quadradoDaPasta.bottom : figura.bottom
                anchors.topMargin: celula.modelData.source === "pasta" ? 6 : 8
                anchors.horizontalCenter: parent.horizontalCenter
                width: parent.width - 16
                horizontalAlignment: Text.AlignHCenter
                color: sobre.tinta
                font.family: inter.font.family
                font.pixelSize: 12
                elide: Text.ElideRight
                maximumLineCount: 2
                wrapMode: Text.Wrap
                // Gurim OS: os arquivos mostram as propriedades (tamanho e data); o caminho vem no toque.
                text: celula.modelData.props ? celula.modelData.name + "\n" + celula.modelData.props
                    + (celula.modelData.subtitle ? "\n" + celula.modelData.subtitle : "")
                    : celula.modelData.subtitle ? celula.modelData.name + "\n" + celula.modelData.subtitle : celula.modelData.name
            }
            MouseArea {
                id: toqueDoApp
                anchors.fill: parent
                anchors.margins: 6
                hoverEnabled: true
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                onEntered: if (celula.modelData.source === "file") sobre.arquivoSelecionadoId = celula.modelData.id
                onPressed: mouse => {
                    if (mouse.button !== Qt.RightButton)
                        return
                    const d = celula.modelData
                    // Gurim OS: o menu do app, o de um arquivo achado pela busca e o de uma pasta sua.
                    const de = d.source === "app" ? d.id
                        : (d.source === "runner" || d.source === "file") && d.url ? "arquivo:" + decodeURIComponent(String(d.url).replace(/^file:\/\//, ""))
                        : d.source === "pasta" && d.propria ? d.id : ""
                    if (de === "")
                        return
                    const ponto = toqueDoApp.mapToItem(sobre, mouse.x, mouse.y)
                    sobre.contextoDaGrade = de
                    sobre.ancora = ponto.x
                    sobre.chao = ponto.y + 6
                    mouse.accepted = true
                }
                onClicked: mouse => {
                    if (mouse.button !== Qt.LeftButton)
                        return
                    if (celula.modelData.source === "pasta")
                        sobre.origemDaPasta = celula.mapToItem(sobre, celula.width / 2, 46)
                    sobre.abreResultado(celula.modelData)
                }
            }
        }
    }

    // A prévia e as propriedades completas do arquivo selecionado ficam dentro da própria grade.
    Rectangle {
        id: detalhesDoArquivo
        objectName: "detalhesDoArquivoSelecionado"
        visible: sobre.grade && sobre.arquivoSelecionado !== null
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Math.round(sobre.height * 0.035)
        width: Math.min(620, sobre.width - 48)
        height: 126
        radius: Gurim.raio(18, width, height)
        color: Qt.alpha(sobre.tinta, 0.09)
        border.width: 1
        border.color: Qt.alpha(sobre.tinta, 0.16)
        Image {
            id: previewDoArquivoSelecionado
            objectName: "previewDoArquivoSelecionado"
            anchors.left: parent.left
            anchors.leftMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            width: 152
            height: 102
            asynchronous: true
            fillMode: Image.PreserveAspectFit
            sourceSize: Qt.size(304, 204)
            visible: status === Image.Ready && implicitWidth > 1
            source: sobre.arquivoSelecionado && sobre.arquivoSelecionado.url
                ? "image://miniatura/" + encodeURIComponent(sobre.arquivoSelecionado.url) : ""
        }
        IconeDoApp {
            objectName: "iconeFallbackDoArquivoSelecionado"
            anchors.centerIn: previewDoArquivoSelecionado
            width: 64
            height: 64
            visible: !previewDoArquivoSelecionado.visible
            fonte: sobre.arquivoSelecionado ? sobre.arquivoSelecionado.icon : ""
            nome: sobre.arquivoSelecionado ? sobre.arquivoSelecionado.name : ""
            tinta: sobre.tinta
        }
        Column {
            anchors.left: previewDoArquivoSelecionado.right
            anchors.leftMargin: 18
            anchors.right: parent.right
            anchors.rightMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            spacing: 4
            Text {
                objectName: "nomeDoArquivoSelecionado"
                width: parent.width
                color: sobre.tinta
                font.family: inter.font.family
                font.pixelSize: 14
                font.weight: Font.DemiBold
                elide: Text.ElideMiddle
                text: sobre.arquivoSelecionado ? sobre.arquivoSelecionado.name : ""
            }
            Text {
                objectName: "caminhoDoArquivoSelecionado"
                width: parent.width
                color: sobre.tinta
                opacity: 0.78
                font.family: inter.font.family
                font.pixelSize: 12
                elide: Text.ElideMiddle
                text: sobre.arquivoSelecionado ? sobre.arquivoSelecionado.path : ""
            }
            Text {
                width: parent.width
                color: sobre.tinta
                opacity: 0.75
                font.family: inter.font.family
                font.pixelSize: 11
                elide: Text.ElideRight
                text: sobre.arquivoSelecionado
                    ? sobre.arquivoSelecionado.props + (sobre.arquivoSelecionado.subtitle ? " · " + sobre.arquivoSelecionado.subtitle : "") : ""
            }
        }
    }

        // A pasta aberta: um painel no meio da grade com os apps dela; o clique fora ou o Esc fecham.
        MouseArea {
            anchors.fill: parent
            visible: sobre.grade && sobre.pastaAberta !== null
            onClicked: sobre.pastaAberta = null
        }
        Rectangle {
            id: painelDaPasta
            objectName: "painelDaPasta"
            visible: sobre.grade && sobre.pastaMostrada !== null && sobre.aberturaDaPasta > 0
            readonly property var membros: sobre.pastaMostrada ? sobre.pastaMostrada.apps : []
            // O zoom a partir da pasta: começa do tamanho dela, no lugar dela, e cresce até o meio.
            opacity: Math.min(1, sobre.aberturaDaPasta * 1.6)
            transform: [
                Scale {
                    origin.x: painelDaPasta.width / 2
                    origin.y: painelDaPasta.height / 2
                    readonly property real inicio: 84 / Math.max(1, painelDaPasta.width)
                    xScale: inicio + (1 - inicio) * sobre.aberturaDaPasta
                    yScale: xScale
                },
                Translate {
                    readonly property point meio: painelDaPasta.parent
                        ? painelDaPasta.parent.mapToItem(sobre, painelDaPasta.parent.width / 2, painelDaPasta.parent.height / 2)
                        : Qt.point(0, 0)
                    x: (sobre.origemDaPasta.x - meio.x) * (1 - sobre.aberturaDaPasta)
                    y: (sobre.origemDaPasta.y - meio.y) * (1 - sobre.aberturaDaPasta)
                }
            ]
            readonly property int colunas: Math.max(1, Math.min(5, membros.length))
            anchors.centerIn: parent
            width: colunas * 136 + 32
            height: Math.min(sobre.height * 0.7, Math.ceil(membros.length / colunas) * 128 + 72)
            radius: Gurim.raio(22, width, height)
            color: Qt.alpha(sobre.aparencia.solidBackground, 0.92)
            border.width: 1
            border.color: Qt.alpha(sobre.tinta, 0.18)
            MouseArea { anchors.fill: parent } // o clique dentro não fecha
            Text {
                x: 16
                y: 14
                width: parent.width - 32
                horizontalAlignment: Text.AlignHCenter
                color: sobre.tinta
                font.family: inter.font.family
                font.pixelSize: 17
                font.weight: Font.DemiBold
                text: sobre.pastaMostrada ? sobre.pastaMostrada.name : ""
            }
            GridView {
                objectName: "gradeDaPasta"
                x: 16
                y: 52
                width: painelDaPasta.colunas * cellWidth
                height: parent.height - 64
                cellWidth: 136
                cellHeight: 128
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                model: painelDaPasta.membros
                delegate: Item {
                    id: membro
                    required property var modelData
                    objectName: "appDaPasta:" + modelData.id
                    width: 136
                    height: 128
                    Rectangle {
                        anchors.fill: parent
                        anchors.margins: 6
                        radius: Gurim.raio(14, width, height)
                        visible: toqueDoMembro.containsMouse
                        color: Qt.alpha(sobre.tinta, 0.10)
                    }
                    IconeDoApp {
                        id: figuraDoMembro
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: 14
                        width: 64
                        height: 64
                        fonte: membro.modelData.icon
                        nome: membro.modelData.name
                        tinta: sobre.tinta
                    }
                    Text {
                        anchors.top: figuraDoMembro.bottom
                        anchors.topMargin: 8
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: parent.width - 16
                        horizontalAlignment: Text.AlignHCenter
                        color: sobre.tinta
                        font.family: inter.font.family
                        font.pixelSize: 12
                        elide: Text.ElideRight
                        maximumLineCount: 2
                        wrapMode: Text.Wrap
                        text: membro.modelData.name
                    }
                    MouseArea {
                        id: toqueDoMembro
                        anchors.fill: parent
                        anchors.margins: 6
                        hoverEnabled: true
                        acceptedButtons: Qt.LeftButton | Qt.RightButton
                        onClicked: mouse => {
                            if (mouse.button === Qt.RightButton) {
                                const ponto = toqueDoMembro.mapToItem(sobre, mouse.x, mouse.y)
                                sobre.contextoDaGrade = membro.modelData.id
                                sobre.ancora = ponto.x
                                sobre.chao = ponto.y + 6
                            } else {
                                sobre.abreResultado(membro.modelData)
                            }
                        }
                    }
                }
            }
        }
    }

    // --- Gurim 11: a busca da barra, apoiada na ponta esquerda dela ---
    Rectangle {
        id: painelDaBusca
        objectName: "painelDaBusca"
        visible: sobre.buscaAberta
        // abre subindo 12 px e crescendo de 96 por cento, a partir da barra
        opacity: sobre.progressoDaBarra
        transform: [
            Scale {
                origin.x: 0
                origin.y: painelDaBusca.height
                xScale: 0.96 + 0.04 * sobre.progressoDaBarra
                yScale: 0.96 + 0.04 * sobre.progressoDaBarra
            },
            Translate { y: (1 - sobre.progressoDaBarra) * 12 }
        ]
        width: Math.min(520, sobre.width - 16)
        height: colunaDaBusca.height + 16
        x: Math.max(8, Math.min(sobre.width - width - 8, Math.round(sobre.ancora)))
        y: Math.round(sobre.chao - height)
        radius: Gurim.raio(12, width, height)
        color: sobre.aparencia.frostedFill
        border.width: 1
        border.color: sobre.aparencia.edge
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
            onPressed: buscaDaBarra.forceActiveFocus()
        }
        Column {
            id: colunaDaBusca
            x: 8
            y: 8
            width: parent.width - 16
            spacing: 4
            Text {
                x: 6
                height: 22
                verticalAlignment: Text.AlignVCenter
                text: qsTr("PESQUISAR")
                color: sobre.tinta
                opacity: 0.75
                font.family: Gurim.fonteDoRotulo(inter.font.family)
                font.pixelSize: 10
                font.letterSpacing: 1.5
            }
            Rectangle {
                width: parent.width
                height: 38
                radius: Gurim.raio(8, width, height)
                color: Qt.alpha(sobre.tinta, 0.08)
                border.width: 1
                border.color: Qt.alpha(sobre.aparencia.accentColor, buscaDaBarra.activeFocus ? 0.8 : 0.3)
                Text {
                    anchors.fill: buscaDaBarra
                    verticalAlignment: Text.AlignVCenter
                    visible: buscaDaBarra.text.length === 0
                    color: sobre.tinta
                    opacity: 0.75
                    font: buscaDaBarra.font
                    text: qsTr("Apps, arquivos, configurações ou a web")
                }
                TextInput {
                    id: buscaDaBarra
                    objectName: "campoDaBuscaDaBarra"
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    verticalAlignment: TextInput.AlignVCenter
                    clip: true
                    color: sobre.tinta
                    selectionColor: sobre.aparencia.accentColor
                    font.family: inter.font.family
                    font.pixelSize: 15
                    Accessible.role: Accessible.EditableText
                    Accessible.name: qsTr("Pesquisar apps, arquivos, configurações ou a web")
                    Accessible.searchEdit: true
                    onTextChanged: {
                        sobre.escolhido = 0
                        if (sobre.buscaAberta && sobre.buscaGlobal)
                            sobre.buscaGlobal.setQuery(text)
                    }
                    Keys.onReturnPressed: sobre.abreEscolhido()
                    Keys.onEnterPressed: sobre.abreEscolhido()
                    Keys.onDownPressed: sobre.escolhido = Math.min(sobre.escolhido + 1, sobre.achados.length)
                    Keys.onUpPressed: sobre.escolhido = Math.max(sobre.escolhido - 1, 0)
                    // Gurim OS: o cursor de texto sobre o campo (o clique segue para o campo).
                    MouseArea {
                        anchors.fill: parent
                        acceptedButtons: Qt.NoButton
                        cursorShape: Qt.IBeamCursor
                    }
                }
            }
            // Os achados: oito à mostra e o resto pela roda do mouse (ou pelas setas).
            ListView {
                id: listaDaBusca
                objectName: "listaDaBusca"
                width: colunaDaBusca.width
                height: Math.min(contentHeight, 8 * 40 + 7 * spacing)
                clip: true
                spacing: 4
                boundsBehavior: Flickable.StopAtBounds
                model: sobre.achados
                readonly property int escolhido: sobre.escolhido
                onEscolhidoChanged: if (escolhido < count) positionViewAtIndex(escolhido, ListView.Contain)
                delegate: Rectangle {
                    id: achado
                    required property var modelData
                    required property int index
                    objectName: "achadoDaBusca:" + modelData.id
                    width: listaDaBusca.width
                    height: 40
                    radius: Gurim.raio(8, width, height)
                    color: sobre.escolhido === index ? Qt.alpha(sobre.aparencia.accentColor, 0.18)
                         : toqueDoAchado.containsMouse ? Qt.alpha(sobre.tinta, 0.08) : "transparent"
                    IconeDoApp {
                        id: iconeDoAchado
                        x: 8
                        anchors.verticalCenter: parent.verticalCenter
                        width: 26
                        height: 26
                        fonte: achado.modelData.icon
                        nome: achado.modelData.name
                        tinta: sobre.tinta
                    }
                    Column {
                        anchors.left: iconeDoAchado.right
                        anchors.leftMargin: 10
                        anchors.right: parent.right
                        anchors.rightMargin: 10
                        anchors.verticalCenter: parent.verticalCenter
                        Text {
                            width: parent.width
                            elide: Text.ElideRight
                            text: achado.modelData.name
                            color: sobre.tinta
                            font.family: inter.font.family
                            font.pixelSize: 13
                        }
                        Text {
                            width: parent.width
                            visible: text !== ""
                            elide: Text.ElideMiddle
                            text: achado.modelData.subtitle ?? (achado.modelData.source === "app" ? qsTr("Aplicativo") : "")
                            color: sobre.tinta
                            opacity: 0.75
                            font.family: inter.font.family
                            font.pixelSize: 11
                        }
                    }
                    MouseArea {
                        id: toqueDoAchado
                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: sobre.abreResultado(achado.modelData)
                    }
                }
            }
            // Por último, a web: o termo no navegador padrão.
            Rectangle {
                objectName: "buscaNaWeb"
                visible: buscaDaBarra.text.trim().length > 0
                width: colunaDaBusca.width
                height: 40
                radius: Gurim.raio(8, width, height)
                color: sobre.escolhido === sobre.achados.length ? Qt.alpha(sobre.aparencia.accentColor, 0.18)
                     : toqueDaWeb.containsMouse ? Qt.alpha(sobre.tinta, 0.08) : "transparent"
                IconeDoApp {
                    id: iconeDaWeb
                    x: 8
                    anchors.verticalCenter: parent.verticalCenter
                    width: 26
                    height: 26
                    fonte: "internet-web-browser"
                    nome: qsTr("Web")
                    tinta: sobre.tinta
                }
                Text {
                    anchors.left: iconeDaWeb.right
                    anchors.leftMargin: 10
                    anchors.right: parent.right
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    elide: Text.ElideRight
                    text: qsTr("Pesquisar na web: “%1”").arg(buscaDaBarra.text.trim())
                    color: sobre.tinta
                    font.family: inter.font.family
                    font.pixelSize: 13
                }
                MouseArea {
                    id: toqueDaWeb
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: sobre.buscaNaWeb(buscaDaBarra.text)
                }
            }
        }
    }

    // --- Gurim 11 (Gurim OS): o menu do G, apoiado na ponta esquerda da barra: todos os apps e a energia ---
    Rectangle {
        id: painelDeEnergia
        objectName: "energiaDaBarra"
        readonly property QtObject energia: sobre.ilha ? sobre.ilha.power : null
        visible: sobre.energiaAberta
        opacity: sobre.progressoDaBarra
        transform: [
            Scale {
                origin.x: 0
                origin.y: painelDeEnergia.height
                xScale: 0.96 + 0.04 * sobre.progressoDaBarra
                yScale: 0.96 + 0.04 * sobre.progressoDaBarra
            },
            Translate { y: (1 - sobre.progressoDaBarra) * 12 }
        ]
        width: 280
        height: colunaDeEnergia.height + 16
        x: Math.max(8, Math.min(sobre.width - width - 8, Math.round(sobre.ancora)))
        y: Math.round(sobre.chao - height)
        radius: Gurim.raio(12, width, height)
        color: sobre.aparencia.frostedFill
        border.width: 1
        border.color: sobre.aparencia.edge
        onVisibleChanged: if (visible && energia) energia.panelOpened()
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
        }
        Column {
            id: colunaDeEnergia
            x: 8
            y: 8
            width: parent.width - 16
            spacing: 2
            Item {
                width: parent.width
                height: 26
                Text {
                    x: 6
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTr("GURIM")
                    color: sobre.aparencia.accentColor
                    font.family: Gurim.fonteDoRotulo(inter.font.family)
                    font.pixelSize: 10
                    font.letterSpacing: 1.5
                }
            }
            // A linha de um item: o ícone, o nome e o realce que esmaece.
            component LinhaDeEnergia: Rectangle {
                id: linha
                property string icone
                property string texto
                property bool perigo: false
                property bool ativa: true
                signal escolhida()
                width: colunaDeEnergia.width
                height: 36
                radius: Gurim.raio(7, width, height)
                color: Qt.alpha(perigo ? "#e5484d" : sobre.tinta, toque.containsMouse && ativa ? (perigo ? 0.22 : 0.10) : 0)
                Behavior on color { ColorAnimation { duration: 110 } }
                opacity: ativa ? 1 : 0.7
                Accessible.role: Accessible.Button
                Accessible.name: texto
                Accessible.onPressAction: if (ativa) escolhida()
                Icone {
                    x: 10
                    anchors.verticalCenter: parent.verticalCenter
                    nome: linha.icone
                    cor: sobre.tinta
                    tamanho: 16
                }
                Text {
                    x: 36
                    anchors.verticalCenter: parent.verticalCenter
                    text: linha.texto
                    color: sobre.tinta
                    font.family: inter.font.family
                    font.pixelSize: 13
                }
                MouseArea {
                    id: toque
                    anchors.fill: parent
                    hoverEnabled: true
                    enabled: linha.ativa
                    onClicked: linha.escolhida()
                }
            }
            LinhaDeEnergia {
                objectName: "energiaTodosOsApps"
                icone: "apps"
                texto: qsTr("Todos os apps")
                onEscolhida: sobre.pedeGrade()
            }
            LinhaDeEnergia {
                objectName: "energiaTrocaDoMenu"
                icone: sobre.modelo.appMenu ? "grid-view" : "widgets"
                texto: sobre.modelo.appMenu ? qsTr("Usar a grade em tela cheia") : qsTr("Usar o menu de apps")
                onEscolhida: {
                    sobre.modelo.requestAppMenu(!sobre.modelo.appMenu)
                    sobre.pedeGrade()
                }
            }
            Rectangle {
                width: parent.width
                height: 9
                color: "transparent"
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    x: 6
                    width: parent.width - 12
                    height: 1
                    color: Qt.alpha(sobre.tinta, 0.12)
                }
            }
            Repeater {
                model: painelDeEnergia.energia ? painelDeEnergia.energia.rows : []
                delegate: Item {
                    id: acao
                    required property var modelData
                    required property int index
                    width: colunaDeEnergia.width
                    height: modelData.separator ? 9 : 36
                    Rectangle {
                        visible: acao.modelData.separator === true
                        anchors.verticalCenter: parent.verticalCenter
                        x: 6
                        width: parent.width - 12
                        height: 1
                        color: Qt.alpha(sobre.tinta, 0.12)
                    }
                    LinhaDeEnergia {
                        visible: acao.modelData.separator !== true
                        objectName: "energiaAcao:" + acao.modelData.action
                        icone: acao.modelData.icon || ""
                        texto: acao.modelData.name || ""
                        ativa: acao.modelData.allowed !== false
                        // Desligar e reiniciar pedem a confirmação ali mesmo (a opção da ilha).
                        perigo: painelDeEnergia.energia !== null && painelDeEnergia.energia.confirm === acao.modelData.action
                        onEscolhida: {
                            const e = painelDeEnergia.energia
                            if (e.confirm === acao.modelData.action) {
                                e.confirmed()
                                sobre.fecha()
                                return
                            }
                            e.activate(acao.modelData.action)
                            if (e.confirm < 0)
                                sobre.fecha()
                        }
                    }
                }
            }
            Text {
                visible: painelDeEnergia.energia !== null && painelDeEnergia.energia.confirm >= 0
                x: 10
                width: parent.width - 20
                wrapMode: Text.WordWrap
                text: painelDeEnergia.energia ? painelDeEnergia.energia.question + " " + qsTr("Clique de novo para confirmar.") : ""
                color: sobre.tinta
                opacity: 0.75
                font.family: inter.font.family
                font.pixelSize: 11
            }
        }
    }

    // --- Gurim 11: a central de controle, apoiada na ponta direita da barra ---
    Rectangle {
        id: painelDaCentral
        objectName: "centralDaBarra"
        visible: sobre.centralAberta && central !== null
        // abre subindo 12 px e crescendo de 96 por cento, a partir da barra
        opacity: sobre.progressoDaBarra
        transform: [
            Scale {
                origin.x: painelDaCentral.width
                origin.y: painelDaCentral.height
                xScale: 0.96 + 0.04 * sobre.progressoDaBarra
                yScale: 0.96 + 0.04 * sobre.progressoDaBarra
            },
            Translate { y: (1 - sobre.progressoDaBarra) * 12 }
        ]
        readonly property QtObject central: sobre.ilha ? sobre.ilha.controlCenter : null
        readonly property QtObject som: sobre.ilha ? sobre.ilha.sound : null
        width: 344
        height: colunaDaCentral.height + 24
        x: Math.max(8, Math.min(sobre.width - width - 8, Math.round(sobre.ancora - width)))
        y: Math.round(sobre.chao - height)
        radius: Gurim.raio(12, width, height)
        color: sobre.aparencia.frostedFill
        border.width: 1
        border.color: sobre.aparencia.edge
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
        }
        function nomeDoPerfil(perfil) {
            return perfil === "performance" ? qsTr("Desempenho")
                 : perfil === "power-saver" ? qsTr("Economia") : perfil === "balanced" ? qsTr("Equilibrado") : qsTr("Indisponível")
        }
        Column {
            id: colunaDaCentral
            x: 12
            y: 12
            width: parent.width - 24
            spacing: 8
            Item {
                width: parent.width
                height: 18
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTr("CENTRAL DE CONTROLE")
                    color: sobre.tinta
                    opacity: 0.75
                    font.family: Gurim.fonteDoRotulo(inter.font.family)
                    font.pixelSize: 10
                    font.letterSpacing: 1.5
                }
                Text {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    text: "GURIM"
                    color: sobre.aparencia.accentColor
                    font.family: Gurim.fonteDoRotulo(inter.font.family)
                    font.pixelSize: 10
                    font.letterSpacing: 1.5
                }
            }
            Grid {
                columns: 2
                spacing: 8
                readonly property real lado: (colunaDaCentral.width - spacing) / 2
                Repeater {
                    model: {
                        const c = painelDaCentral.central
                        if (!c)
                            return []
                        return [
                            {key: "wifi", titulo: qsTr("Wi-Fi"), ligado: c.wifiEnabled, pode: c.wifiAvailable,
                             valor: !c.wifiAvailable ? qsTr("Sem Wi-Fi") : !c.wifiEnabled ? qsTr("Desligado")
                                  : (c.wifiName !== "" ? c.wifiName : qsTr("Sem conexão"))},
                            {key: "bluetooth", titulo: qsTr("Bluetooth"), ligado: c.bluetoothPowered, pode: c.bluetoothAvailable,
                             valor: !c.bluetoothAvailable ? qsTr("Indisponível") : !c.bluetoothPowered ? qsTr("Desligado")
                                  : (c.bluetoothName !== "" ? c.bluetoothName : qsTr("Ligado"))},
                            {key: "naoIncomodar", titulo: qsTr("Não incomodar"), ligado: c.doNotDisturbOn, pode: c.doNotDisturbAvailable,
                             valor: c.doNotDisturbOn ? qsTr("Ligado") : qsTr("Desligado")},
                            {key: "energia", titulo: qsTr("Energia"), ligado: c.powerProfile === "performance",
                             pode: c.powerProfiles.length > 0, valor: painelDaCentral.nomeDoPerfil(c.powerProfile)},
                            // Gurim OS: mais controles na central do Gurim 11.
                            {key: "luzNoturna", titulo: qsTr("Luz noturna"), ligado: c.nightLightOn, pode: c.nightLightAvailable,
                             valor: c.nightLightOn ? qsTr("Ligada") : qsTr("Desligada")},
                            {key: "temaEscuro", titulo: qsTr("Tema"), ligado: c.darkMode, pode: true,
                             valor: c.darkMode ? qsTr("Escuro") : qsTr("Claro")},
                            {key: "aviao", titulo: qsTr("Modo avião"), ligado: c.airplaneOn, pode: c.airplaneAvailable,
                             valor: c.airplaneOn ? qsTr("Ligado") : qsTr("Desligado")},
                            {key: "microfone", titulo: qsTr("Microfone"), ligado: false, pode: true,
                             valor: qsTr("Silenciar ou ligar")}
                        ]
                    }
                    delegate: Rectangle {
                        id: cartao
                        required property var modelData
                        objectName: "cartaoDaCentral:" + modelData.key
                        width: parent.lado
                        height: 62
                        radius: Gurim.raio(8, width, height)
                        color: toqueDoCartao.containsMouse && modelData.pode ? Qt.alpha(sobre.tinta, 0.10)
                                                                             : Qt.alpha(sobre.tinta, 0.05)
                        border.width: 1
                        border.color: modelData.ligado ? Qt.alpha(sobre.aparencia.accentColor, 0.75)
                                                       : Qt.alpha(sobre.tinta, 0.16)
                        opacity: modelData.pode ? 1 : 0.7
                        Accessible.role: Accessible.Button
                        Accessible.name: modelData.titulo + ": " + modelData.valor
                        Column {
                            x: 12
                            anchors.verticalCenter: parent.verticalCenter
                            width: parent.width - 24
                            spacing: 3
                            Text {
                                text: cartao.modelData.titulo
                                color: sobre.tinta
                                opacity: 0.75
                                font.family: inter.font.family
                                font.pixelSize: 11
                            }
                            Text {
                                width: parent.width
                                elide: Text.ElideRight
                                text: cartao.modelData.valor
                                color: sobre.tinta
                                font.family: inter.font.family
                                font.weight: Font.DemiBold
                                font.pixelSize: 13
                            }
                        }
                        MouseArea {
                            id: toqueDoCartao
                            anchors.fill: parent
                            hoverEnabled: true
                            enabled: cartao.modelData.pode
                            onClicked: {
                                const c = painelDaCentral.central
                                console.debug(registroDaCentral, "cartão", cartao.modelData.key, "pode", cartao.modelData.pode,
                                              "dnd", c.doNotDisturbAvailable, c.doNotDisturbOn, "perfis", c.powerProfiles, c.powerProfile)
                                switch (cartao.modelData.key) {
                                case "wifi": c.toggleWifi(); break
                                case "bluetooth": c.toggleBluetooth(); break
                                case "naoIncomodar": c.toggleDoNotDisturb(); break
                                case "luzNoturna": c.toggleNightLight(); break
                                case "temaEscuro": c.launch("darkMode"); break
                                case "aviao": c.toggleAirplane(); break
                                case "microfone": c.launch("microphone"); break
                                case "energia": {
                                    // Dá a volta pelos perfis que o sistema tem.
                                    const perfis = c.powerProfiles
                                    c.chooseProfile(perfis[(perfis.indexOf(c.powerProfile) + 1) % perfis.length])
                                    break
                                }
                                }
                            }
                        }
                    }
                }
            }
            Repeater {
                // Os dois controles deslizantes: o som e, quando a tela deixa, o brilho.
                model: {
                    const c = painelDaCentral.central, som = painelDaCentral.som
                    const lista = []
                    if (som && som.available)
                        lista.push({key: "som", titulo: qsTr("Som"), parte: Math.min(1, som.muted ? 0 : som.volume)})
                    if (c && c.brightnessShown && c.brightnessAvailable)
                        lista.push({key: "brilho", titulo: qsTr("Brilho"), parte: c.brightnessPercent / 100})
                    return lista
                }
                delegate: Rectangle {
                    id: deslize
                    required property var modelData
                    objectName: "deslizeDaCentral:" + modelData.key
                    width: colunaDaCentral.width
                    height: 52
                    radius: Gurim.raio(8, width, height)
                    color: Qt.alpha(sobre.tinta, 0.05)
                    border.width: 1
                    border.color: Qt.alpha(sobre.tinta, 0.16)
                    Text {
                        x: 12
                        y: 9
                        text: deslize.modelData.titulo
                        color: sobre.tinta
                        opacity: 0.75
                        font.family: inter.font.family
                        font.pixelSize: 12
                    }
                    Text {
                        anchors.right: parent.right
                        anchors.rightMargin: 12
                        y: 9
                        text: Math.round(deslize.modelData.parte * 100) + "%"
                        color: sobre.tinta
                        opacity: 0.75
                        font.family: Gurim.fonteDoRotulo(inter.font.family)
                        font.pixelSize: 10
                    }
                    Rectangle {
                        id: trilho
                        x: 12
                        y: 34
                        width: parent.width - 24
                        height: 4
                        radius: 2
                        color: Qt.alpha(sobre.tinta, 0.15)
                        Rectangle {
                            width: parent.width * Math.max(0, Math.min(1, deslize.modelData.parte))
                            height: parent.height
                            radius: 2
                            color: sobre.aparencia.accentColor
                        }
                    }
                    MouseArea {
                        anchors.fill: trilho
                        anchors.topMargin: -10
                        anchors.bottomMargin: -10
                        function muda(mouse) {
                            const parte = Math.max(0, Math.min(1, mouse.x / trilho.width))
                            console.debug(registroDaCentral, "deslize", deslize.modelData.key, parte)
                            if (deslize.modelData.key === "som")
                                painelDaCentral.som.changeVolume(parte)
                            else
                                painelDaCentral.central.changeBrightness(0, parte)
                        }
                        onPressed: (mouse) => muda(mouse)
                        onPositionChanged: (mouse) => { if (pressed) muda(mouse) }
                    }
                    // A roda do mouse em qualquer ponto do controle: 5% por passo, como na pílula e na barra.
                    WheelHandler {
                        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                        onWheel: (roda) => {
                            const delta = roda.angleDelta.y !== 0 ? roda.angleDelta.y : roda.angleDelta.x
                            if (deslize.modelData.key === "som")
                                painelDaCentral.som.wheel(delta, false)
                            else
                                painelDaCentral.central.wheelBrightness(delta)
                        }
                    }
                }
            }
            // Gurim OS: atalhos rápidos, como os da central da ilha.
            Flow {
                objectName: "atalhosDaCentral"
                width: colunaDaCentral.width
                spacing: 6
                Repeater {
                    model: [
                        {key: "screenshot", nome: qsTr("Captura"), icone: "screenshot"},
                        {key: "showDesktop", nome: qsTr("Área de trabalho"), icone: "desktop"},
                        {key: "explorer", nome: qsTr("Arquivos"), icone: "folder-open"},
                        {key: "calculator", nome: qsTr("Calculadora"), icone: "calculator"},
                        {key: "taskManager", nome: qsTr("Tarefas do sistema"), icone: "task-manager"},
                        {key: "emoji", nome: qsTr("Emojis"), icone: "emoji"},
                        {key: "clipboard", nome: qsTr("Área de transferência"), icone: "clipboard"},
                        {key: "windowsSettings", nome: qsTr("Configurações"), icone: "settings"},
                        {key: "lock", nome: qsTr("Bloquear"), icone: "lock"}
                    ]
                    delegate: Rectangle {
                        id: atalho
                        required property var modelData
                        objectName: "atalhoDaCentral:" + modelData.key
                        width: (colunaDaCentral.width - 2 * 6) / 3
                        height: 54
                        radius: Gurim.raio(8, width, height)
                        color: Qt.alpha(sobre.tinta, toqueDoAtalho.containsMouse ? 0.10 : 0.05)
                        Behavior on color { ColorAnimation { duration: 110 } }
                        border.width: 1
                        border.color: Qt.alpha(sobre.tinta, 0.12)
                        Accessible.role: Accessible.Button
                        Accessible.name: modelData.nome
                        Icone {
                            anchors.horizontalCenter: parent.horizontalCenter
                            y: 9
                            nome: atalho.modelData.icone
                            cor: sobre.tinta
                            tamanho: 16
                        }
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            y: 31
                            width: parent.width - 8
                            horizontalAlignment: Text.AlignHCenter
                            elide: Text.ElideRight
                            text: atalho.modelData.nome
                            color: sobre.tinta
                            opacity: 0.8
                            font.family: inter.font.family
                            font.pixelSize: 10
                        }
                        MouseArea {
                            id: toqueDoAtalho
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: {
                                painelDaCentral.central.launch(atalho.modelData.key)
                                sobre.fecha()
                            }
                        }
                    }
                }
            }
            Text {
                objectName: "editarABarra"
                anchors.right: parent.right
                text: qsTr("Itens da barra…")
                color: sobre.aparencia.accentColor
                font.family: inter.font.family
                font.pixelSize: 12
                MouseArea {
                    anchors.fill: parent
                    anchors.margins: -4
                    onClicked: sobre.menuDe = "itensDaBarra"
                }
            }
        }
    }

    // --- Gurim 11: o que a barra mostra à direita (o clique direito no estado dela) ---
    Rectangle {
        id: painelDosItens
        objectName: "itensDaBarra"
        visible: sobre.itensAbertos
        // abre subindo 12 px e crescendo de 96 por cento, a partir da barra
        opacity: sobre.progressoDaBarra
        transform: [
            Scale {
                origin.x: painelDosItens.width
                origin.y: painelDosItens.height
                xScale: 0.96 + 0.04 * sobre.progressoDaBarra
                yScale: 0.96 + 0.04 * sobre.progressoDaBarra
            },
            Translate { y: (1 - sobre.progressoDaBarra) * 12 }
        ]
        width: 280
        height: colunaDosItens.height + 16
        x: Math.max(8, Math.min(sobre.width - width - 8, Math.round(sobre.ancora - width)))
        y: Math.round(sobre.chao - height)
        radius: Gurim.raio(12, width, height)
        color: sobre.aparencia.frostedFill
        border.width: 1
        border.color: sobre.aparencia.edge
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
        }
        Column {
            id: colunaDosItens
            x: 8
            y: 8
            width: parent.width - 16
            Text {
                x: 6
                height: 26
                verticalAlignment: Text.AlignVCenter
                text: qsTr("ITENS DA BARRA")
                color: sobre.tinta
                opacity: 0.75
                font.family: Gurim.fonteDoRotulo(inter.font.family)
                font.pixelSize: 10
                font.letterSpacing: 1.5
            }
            Repeater {
                model: [
                    {chave: "bandeja", nome: qsTr("Ícones da bandeja")},
                    {chave: "midia", nome: qsTr("Mídia tocando")},
                    {chave: "clima", nome: qsTr("Clima")},
                    {chave: "cpu", nome: qsTr("Processador (CPU)")},
                    {chave: "ram", nome: qsTr("Memória (RAM)")},
                    {chave: "vram", nome: qsTr("Memória de vídeo (VRAM)")},
                    {chave: "velocidade", nome: qsTr("Velocidade da rede")},
                    {chave: "rede", nome: qsTr("Wi-Fi ou cabo")},
                    {chave: "som", nome: qsTr("Volume")},
                    {chave: "bateria", nome: qsTr("Bateria")},
                    {chave: "relogio", nome: qsTr("Relógio e data")},
                    {chave: "areaDeTrabalho", nome: qsTr("Canto: mostrar a área de trabalho")}
                ]
                delegate: Rectangle {
                    id: itemDaBarra
                    required property var modelData
                    readonly property bool ligado: sobre.modelo.barItems.indexOf(modelData.chave) >= 0
                    objectName: "itemDaBarra:" + modelData.chave
                    width: colunaDosItens.width
                    height: 32
                    radius: Gurim.raio(7, width, height)
                    color: toqueDoItem.containsMouse ? Qt.alpha(sobre.tinta, 0.10) : "transparent"
                    Accessible.role: Accessible.CheckBox
                    Accessible.checked: ligado
                    Accessible.name: modelData.nome
                    Rectangle {
                        id: caixa
                        x: 8
                        anchors.verticalCenter: parent.verticalCenter
                        width: 14
                        height: 14
                        radius: Gurim.raio(3, width, height)
                        color: itemDaBarra.ligado ? sobre.aparencia.accentColor : "transparent"
                        border.width: 1
                        border.color: itemDaBarra.ligado ? sobre.aparencia.accentColor : Qt.alpha(sobre.tinta, 0.4)
                        Text {
                            anchors.centerIn: parent
                            visible: itemDaBarra.ligado
                            text: "✓"
                            color: "#14170f"
                            font.pixelSize: 11
                            font.bold: true
                        }
                    }
                    Text {
                        anchors.left: caixa.right
                        anchors.leftMargin: 10
                        anchors.right: parent.right
                        anchors.rightMargin: 8
                        anchors.verticalCenter: parent.verticalCenter
                        elide: Text.ElideRight
                        text: itemDaBarra.modelData.nome
                        color: sobre.tinta
                        font.family: inter.font.family
                        font.pixelSize: 13
                    }
                    MouseArea {
                        id: toqueDoItem
                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: sobre.modelo.toggleBarItem(itemDaBarra.modelData.chave)
                    }
                }
            }
        }
    }

    MenuDeApps {
        id: menuDeApps
        sobre: sobre
        visible: sobre.emMenu
    }

    // --- O menu e a lista de janelas ---
    // Sobre o menu de apps, o clique fora do menu do botão direito só dispensa este.
    MouseArea {
        anchors.fill: parent
        visible: sobre.emMenu && sobre.contextoDaGrade !== ""
        acceptedButtons: Qt.AllButtons
        onPressed: sobre.contextoDaGrade = ""
    }
    Rectangle {
        id: menu
        objectName: "menuDaDock"
        visible: sobre.menuGradeOpen || (sobre.aberto && !sobre.grade && !sobre.proprio)
        width: 240
        height: coluna.height + 12
        x: Math.max(8, Math.min(sobre.width - width - 8, Math.round(sobre.ancora - width / 2)))
        y: sobre.menuGradeOpen ? Math.max(8, Math.min(sobre.height - height - 8, Math.round(sobre.emMenu ? sobre.chaoDoContexto : sobre.chao)))
                               : Math.round(sobre.chao - height)
        radius: Gurim.raio(12, width, height)
        color: sobre.aparencia.solidBackground
        border.width: 1
        border.color: Qt.alpha(sobre.tinta, 0.18)

        // O clique no fundo do menu não o fecha.
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
        }
        Column {
            id: coluna
            x: 6
            y: 6
            width: parent.width - 12
            Repeater {
                model: sobre.linhas
                delegate: Item {
                    id: linha
                    required property var modelData
                    readonly property bool separador: modelData.id === ""
                    objectName: separador ? "separadorDoMenu" : "linhaDoMenu:" + modelData.id
                    width: coluna.width
                    height: separador ? 9 : 30
                    Accessible.role: separador ? Accessible.Separator : Accessible.MenuItem
                    Accessible.name: separador ? "" : modelData.text
                    Accessible.onPressAction: toque.clicked(null)

                    Rectangle {
                        visible: linha.separador
                        anchors.centerIn: parent
                        width: parent.width - 12
                        height: 1
                        color: Qt.alpha(sobre.tinta, 0.15)
                    }
                    Rectangle {
                        visible: !linha.separador && toque.containsMouse && linha.modelData.enabled
                        anchors.fill: parent
                        radius: Gurim.raio(7, width, height)
                        color: Qt.alpha(sobre.tinta, 0.12)
                    }
                    Text {
                        visible: !linha.separador
                        x: 10
                        width: parent.width - 20
                        anchors.verticalCenter: parent.verticalCenter
                        color: sobre.tinta
                        opacity: linha.modelData.enabled ? 1 : 0.7
                        font.family: inter.font.family
                        font.pixelSize: 13
                        elide: Text.ElideRight
                        text: linha.separador ? "" : linha.modelData.text
                    }
                    MouseArea {
                        id: toque
                        anchors.fill: parent
                        enabled: !linha.separador
                        hoverEnabled: true
                        onClicked: {
                            if (!linha.modelData.enabled)
                                return
                            // Fecha antes de pedir: o pedido pode refazer estas linhas, e esta some.
                            const modelo = sobre.modelo, de = sobre.menuGradeOpen ? sobre.contextoDaGrade : sobre.menuDe,
                                  qual = linha.modelData.id, grade = sobre.menuGradeOpen
                            if (sobre.emMenu) {
                                const acima = sobre
                                acima.contextoDaGrade = ""
                                acima.executaDoMenu(de, qual)
                                return
                            }
                            if (!linha.modelData.stays) {
                                if (grade)
                                    sobre.contextoDaGrade = ""
                                else
                                    sobre.fecha()
                            }
                            modelo.runMenu(de, qual)
                        }
                    }
                }
            }
        }
    }
}
