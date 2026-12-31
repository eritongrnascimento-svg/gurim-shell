// O painel do timer (mod: TimerPanel, 60912-62550; 320 de largura, Layout 62242), como o app
// Relógio do macOS: abas do timer, do cronômetro, do Pomodoro e dos alarmes; a duração em rodas
// (horas, minutos e segundos: a roda do mouse, arrastar para cima e para baixo, ou um clique e
// os algarismos), depois um anel que vai se fechando com o tempo dentro, e os botões redondos de
// cancelar e de pausar ou continuar; o cronômetro com centésimos; os alarmes em lista (cada um
// com a chave, o som, o lápis e a lixeira) e o novo com a hora em rodas, os dias, o nome e o som.
// Aberto pelo tempo na pílula, as Live Activities (mod: ShowActivity e DrawActivity, 60942 e
// 61907): cada um que corre numa linha, o próximo alarme e "Mostrar tudo".
import QtQuick
import Ilha
import "gurim.js" as Gurim

Item {
    id: painel

    // TimerModel.
    required property QtObject dados
    property color cor: "white"
    property color destaque: "#0A85FF"
    // O nível das animações (molas::Level): a página só desliza sem o nível "nenhuma" (SpringTowards).
    property int nivel: 0
    signal tocado()
    // Cancelado o último das Live Activities, o painel fecha, como no iPhone (mod: 61191, 61298).
    signal fechar()

    implicitWidth: (dados.activity ? 340 : 320) - 2 * 16
    implicitHeight: dados.activity ? atividades.height : coluna.height

    readonly property color laranja: Gurim.legivel(Qt.rgba(1, 0.62, 0.04, 1))
    readonly property color verde: Gurim.legivel(Qt.rgba(0.19, 0.82, 0.35, 1))
    // Gurim OS: textos secundários nunca abaixo de 0,75, para ler com nitidez.
    function tom(a) { return Qt.rgba(cor.r, cor.g, cor.b, a >= 0.4 ? Math.max(a, 0.75) : a) }
    readonly property int aba: dados.tab
    readonly property int modo: aba === 1 ? 1 : aba === 2 ? 2 : 0
    readonly property var estado: dados.modes[modo]

    // O alarme sendo criado (indice -1) ou editado, com a hora, o som, os dias e o nome.
    property bool editando: false
    property int indice: -1
    property int novoMinuto: 7 * 60
    property bool novoSom: true
    property int novosDias: 0x7F

    // A página entrando (mod: m_pageIn, 61023: 0,32 s; em 1 de saída), do lado da aba escolhida: para a
    // direita indo para uma aba mais à direita (m_pageDirection, 61453). Trocando de aba e também
    // abrindo "Mostrar tudo" (61166) ela recomeça.
    property real direcao: 1
    property int abaDeAntes: dados.tab
    readonly property real entrada: chegada.value
    readonly property bool animando: chegada.moving
    function avancar(segundos) {
        chegada.advance(segundos)
    }
    Mola {
        id: chegada
        value: 1
        target: 1
        seconds: 0.32
        level: painel.nivel
    }
    onAbaChanged: {
        terminaDigitacao(true)
        editando = false
        direcao = aba > abaDeAntes ? 1 : -1
        abaDeAntes = aba
        if (nivel < 2)
            chegada.value = 0
    }
    readonly property bool emAtividade: dados.activity
    onEmAtividadeChanged: {
        if (!emAtividade && nivel < 2)
            chegada.value = 0
    }

    // Um clique em qualquer lugar do painel: os algarismos digitados ficam (mod: 61148-61158).
    function toque() {
        terminaDigitacao(true)
        tocado()
    }

    // ---- As rodas (mod: 61469-61586).
    // O giro da roda do mouse ainda sem um passo inteiro (mod: m_wheelSpin, 61316): um dente de
    // 120 é um passo; uma roda de alta resolução manda pedaços dele.
    property int giro: 0
    // A roda com os algarismos sendo digitados (mod: m_typing) e o que já foi digitado (m_typed).
    property Item rodaDigitada: null
    property string digitado: ""

    // Mod: OnWheel (61305): para cima, o valor de cima (como uma lista que rola).
    function giraRoda(roda, delta) {
        giro += delta
        const passos = Math.trunc(giro / 120)
        giro = giro % 120
        if (passos !== 0) {
            terminaDigitacao(true)
            roda.passo(-passos)
        }
    }

    // Mod: EndTyping (61560): o valor digitado vale e fica guardado; a hora de um alarme, como o
    // relógio mostra, com 12 horas.
    function terminaDigitacao(guarda) {
        const roda = rodaDigitada
        if (roda !== null && guarda && digitado !== "") {
            let valor = parseInt(digitado, 10)
            if (roda.horaDoAlarme && dados.twelveHours)
                valor = valor % 12 + (novoMinuto >= 12 * 60 ? 12 : 0)
            roda.define(valor)
            dados.saveLengths()
        }
        rodaDigitada = null
        digitado = ""
    }

    function digitaEm(roda) {
        rodaDigitada = roda
        digitado = ""
        if (roda !== null)
            roda.forceActiveFocus()
    }

    // Mod: OnKey e OnChar (61329-61398): dois algarismos passam à próxima roda; Enter e Tab
    // guardam (Tab passa à próxima), Esc desiste, as setas andam um passo.
    function tecla(roda, evento) {
        if (rodaDigitada !== roda)
            return
        const k = evento.key
        if (k === Qt.Key_Up || k === Qt.Key_Down) {
            terminaDigitacao(true)
            rodaDigitada = roda
            roda.passo(k === Qt.Key_Up ? 1 : -1)
        } else if (k === Qt.Key_Return || k === Qt.Key_Enter || k === Qt.Key_Tab) {
            terminaDigitacao(true)
            if (k === Qt.Key_Tab && roda.proxima !== null)
                digitaEm(roda.proxima)
        } else if (k === Qt.Key_Escape) {
            terminaDigitacao(false)
        } else if (k === Qt.Key_Backspace && digitado !== "") {
            digitado = digitado.slice(0, -1)
        } else if (evento.text.length === 1 && evento.text >= "0" && evento.text <= "9") {
            if (digitado.length >= 2)
                digitado = ""
            digitado += evento.text
            if (digitado.length === 2) {
                terminaDigitacao(true)
                if (roda.proxima !== null)
                    digitaEm(roda.proxima)
            }
        } else {
            return
        }
        evento.accepted = true
    }

    Component.onDestruction: terminaDigitacao(true) // mod: OnClose (61015)

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    component Rotulo: Text {
        color: painel.cor
        font.family: inter.font.family
        font.pixelSize: 12
        horizontalAlignment: Text.AlignHCenter
        elide: Text.ElideRight
    }

    // Um botão em pílula (mod: DrawPillButton, 61671): aceso, na cor de destaque.
    component BotaoEmPilula: Rectangle {
        LuzDoCartao {}
        id: botao
        property string texto
        property string icone
        property bool aceso: false
        signal clicado()
        height: 30
        radius: height / 2
        color: aceso ? painel.destaque : painel.tom(toque.containsMouse ? 0.16 : 0.1)
        Accessible.role: Accessible.Button
        Accessible.name: texto
        Accessible.onPressAction: botao.clicado()
        Rotulo {
            visible: botao.icone === ""
            anchors.fill: parent
            verticalAlignment: Text.AlignVCenter
            text: botao.texto
            font.pixelSize: 12
            font.weight: Font.DemiBold
            color: botao.aceso ? Gurim.sobre(painel.destaque) : painel.tom(0.9)
        }
        Icone {
            visible: botao.icone !== ""
            anchors.centerIn: parent
            nome: botao.icone
            cor: botao.aceso ? Gurim.sobre(painel.destaque) : painel.tom(0.9)
            tamanho: 14
        }
        MouseArea {
            id: toque
            anchors.fill: parent
            hoverEnabled: true
            onClicked: {
                painel.toque()
                botao.clicado()
            }
        }
    }

    // Um botão redondo de 76 (mod: DrawRoundButton, 61622): o texto (ou o ícone) na cor, o fundo
    // dela apagado; apagado também sem nada para fazer. Nas Live Activities, de 44 com o ícone.
    component BotaoRedondo: Rectangle {
        LuzDoCartao {}
        id: redondo
        property string texto
        property string icone
        property color tinta: painel.tom(0.9)
        property bool ativo: true
        signal clicado()
        width: 76
        height: width
        radius: width / 2
        color: Qt.rgba(tinta.r, tinta.g, tinta.b, toqueRedondo.containsMouse && ativo ? 0.3 : 0.2)
        opacity: ativo ? 1 : 0.7
        Accessible.role: Accessible.Button
        Accessible.name: texto
        Accessible.onPressAction: if (ativo) redondo.clicado()
        Rotulo {
            visible: redondo.icone === ""
            anchors.fill: parent
            verticalAlignment: Text.AlignVCenter
            text: redondo.texto
            color: redondo.tinta
            font.pixelSize: 14
            font.weight: Font.DemiBold
        }
        Icone {
            visible: redondo.icone !== ""
            anchors.centerIn: parent
            nome: redondo.icone
            cor: redondo.tinta
            tamanho: 20
        }
        MouseArea {
            id: toqueRedondo
            anchors.fill: parent
            hoverEnabled: true
            onClicked: {
                painel.toque()
                if (redondo.ativo)
                    redondo.clicado()
            }
        }
    }

    // Uma roda (mod: DrawWheel, 61712): o valor no meio, os vizinhos apagados em cima e em
    // baixo, com um contorno na cor de destaque enquanto digitada; a roda do mouse anda um passo a
    // cada dente, arrastar anda um a cada 30 px (guardado ao soltar), e um clique sem arrastar
    // passa a digitar os algarismos (mod: OnMouseUp, 61132). Dá a volta.
    component Roda: Item {
        id: roda
        property int valor
        property int maximo: 59
        property bool dozeHoras: false
        property bool horaDoAlarme: false
        property string nome
        // A próxima roda da página, para digitar (mod: NextWheel, 61547).
        property Item proxima: null
        readonly property bool digitando: painel.rodaDigitada === roda
        signal mudou(int valor)
        width: 62
        height: 90
        function volta(v) { return ((v % (maximo + 1)) + maximo + 1) % (maximo + 1) }
        function texto(v) {
            const n = volta(v)
            return dozeHoras ? String((n + 11) % 12 + 1) : (n < 10 ? "0" : "") + n
        }
        function passo(n) { roda.mudou(volta(valor + n)) }
        // Mod: SetWheelValue (61501): o digitado fica entre 0 e o máximo.
        function define(v) { roda.mudou(Math.min(Math.max(v, 0), maximo)) }
        Accessible.role: Accessible.SpinBox
        Accessible.name: nome + " " + texto(valor)
        Accessible.onIncreaseAction: passo(1)
        Accessible.onDecreaseAction: passo(-1)
        Keys.onPressed: evento => painel.tecla(roda, evento)
        Rectangle {
            LuzDoCartao {}
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width
            height: 30
            radius: Gurim.raio(8, width, height)
            color: painel.tom(arrasto.containsMouse ? 0.13 : 0.08)
            border.width: roda.digitando ? 1.5 : 0
            border.color: painel.destaque
        }
        Column {
            Repeater {
                model: [-1, 0, 1]
                Rotulo {
                    required property int modelData
                    width: roda.width
                    height: 30
                    verticalAlignment: Text.AlignVCenter
                    text: modelData === 0 && roda.digitando && painel.digitado !== "" ? painel.digitado
                                                                                    : roda.texto(roda.valor + modelData)
                    color: painel.tom(modelData === 0 ? 0.95 : 0.35)
                    font.pixelSize: modelData === 0 ? 24 : 16
                    font.weight: modelData === 0 ? Font.DemiBold : Font.Normal
                    font.features: { "tnum": 1 }
                }
            }
        }
        // Mod: OnMouseDown e OnMouseMove (61085-61128): o valor do começo mais um passo a cada 30 px.
        MouseArea {
            id: arrasto
            anchors.fill: parent
            hoverEnabled: true
            preventStealing: true
            property real inicio: 0
            property int valorNoInicio: 0
            property bool moveu: false
            onPressed: mouse => {
                painel.toque()
                inicio = mouse.y
                valorNoInicio = roda.valor
                moveu = false
            }
            onPositionChanged: mouse => {
                if (!pressed)
                    return
                if (Math.abs(mouse.y - inicio) > 4)
                    moveu = true
                const quero = roda.volta(valorNoInicio + Math.round((inicio - mouse.y) / 30))
                if (quero !== roda.valor)
                    roda.mudou(quero)
            }
            onReleased: {
                if (moveu)
                    painel.dados.saveLengths()
                else
                    painel.digitaEm(roda)
            }
            onWheel: wheel => painel.giraRoda(roda, wheel.angleDelta.y)
        }
    }

    // Três rodas de uma duração em segundos (o timer 0, o foco 1, a pausa 2; mod: SetWheelValue,
    // 61501: um segundo ao menos, então passar por 0:00:00 deixa os segundos em 01).
    component Duracao: Row {
        id: duracao
        property int qual: 0
        property int segundos: 0
        property Item seguinte: null
        readonly property Item primeira: horas
        spacing: 6
        anchors.horizontalCenter: parent.horizontalCenter
        function muda(h, m, s) { painel.dados.setLength(qual, Math.max(1, h * 3600 + m * 60 + s)) }
        Roda {
            id: horas
            objectName: "rodaDasHoras" + duracao.qual
            nome: qsTr("Horas")
            maximo: 23
            proxima: minutos
            valor: Math.floor(duracao.segundos / 3600)
            onMudou: v => duracao.muda(v, Math.floor(duracao.segundos / 60) % 60, duracao.segundos % 60)
        }
        Roda {
            id: minutos
            objectName: "rodaDosMinutos" + duracao.qual
            nome: qsTr("Minutos")
            proxima: segundos
            valor: Math.floor(duracao.segundos / 60) % 60
            onMudou: v => duracao.muda(Math.floor(duracao.segundos / 3600), v, duracao.segundos % 60)
        }
        Roda {
            id: segundos
            objectName: "rodaDosSegundos" + duracao.qual
            nome: qsTr("Segundos")
            proxima: duracao.seguinte
            valor: duracao.segundos % 60
            onMudou: v => duracao.muda(Math.floor(duracao.segundos / 3600), Math.floor(duracao.segundos / 60) % 60, v)
        }
    }

    // As Live Activities (mod: DrawActivity, 61907, e Layout, 62273-62321): uma linha de 64 por
    // um que corre, o anel (ou o ícone do cronômetro), o nome sobre o tempo em laranja (verde na
    // pausa) e os botões redondos de cancelar e de pausar; o próximo alarme com a chave; e
    // "Mostrar tudo", o painel todo na aba do clicado.
    Column {
        id: atividades
        objectName: "liveActivities"
        visible: painel.dados.activity
        width: painel.width
        Repeater {
            model: atividades.visible ? painel.dados.activityModes : []
            Item {
                id: linha
                required property var modelData
                required property int index
                objectName: "atividade" + index
                width: atividades.width
                height: 64
                readonly property color tinta: modelData.mode === 2 && painel.dados.onBreak ? painel.verde : painel.laranja
                AnelDoTimer {
                    visible: linha.modelData.mode !== 1
                    anchors.verticalCenter: parent.verticalCenter
                    width: 44
                    height: 44
                    grossura: 4
                    pontasRedondas: true
                    parte: linha.modelData.share
                    trilho: painel.tom(0.1)
                    cor: linha.tinta
                }
                Icone {
                    visible: linha.modelData.mode === 1
                    x: 12
                    anchors.verticalCenter: parent.verticalCenter
                    nome: "timer"
                    cor: linha.tinta
                    tamanho: 20
                }
                Column {
                    x: 44 + 12
                    anchors.verticalCenter: parent.verticalCenter
                    width: botoesDaLinha.x - x - 8
                    Rotulo {
                        width: parent.width
                        horizontalAlignment: Text.AlignLeft
                        text: linha.modelData.name
                        color: painel.tom(0.55)
                    }
                    Rotulo {
                        objectName: "tempoDaAtividade" + linha.index
                        width: parent.width
                        horizontalAlignment: Text.AlignLeft
                        text: linha.modelData.text
                        color: Qt.rgba(linha.tinta.r, linha.tinta.g, linha.tinta.b, linha.modelData.running ? 1 : 0.6)
                        font.pixelSize: 30
                        font.weight: Font.DemiBold
                        font.features: { "tnum": 1 }
                    }
                }
                Row {
                    id: botoesDaLinha
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 6
                    BotaoRedondo {
                        objectName: "cancelarAtividade" + linha.index
                        width: 44
                        icone: "close"
                        texto: linha.modelData.mode === 1 ? qsTr("Zerar") : qsTr("Cancelar")
                        onClicado: {
                            // A linha sai com o cancelado: o resto não passa por ela.
                            const p = painel
                            p.dados.secondary(linha.modelData.mode)
                            if (p.dados.activityModes.length === 0)
                                p.fechar()
                        }
                    }
                    BotaoRedondo {
                        objectName: "pausarAtividade" + linha.index
                        width: 44
                        icone: linha.modelData.running ? "pause" : "play"
                        texto: linha.modelData.running ? qsTr("Pausar") : qsTr("Continuar")
                        tinta: linha.tinta
                        onClicado: painel.dados.primary(linha.modelData.mode)
                    }
                }
            }
        }
        // O próximo alarme ligado, dentro de um dia.
        Item {
            id: proximoAlarme
            readonly property var alarme: painel.dados.nextAlarm
            visible: atividades.visible && alarme.index !== undefined
            width: atividades.width
            height: visible ? 48 : 0
            Icone {
                x: 12
                anchors.verticalCenter: parent.verticalCenter
                nome: "clock"
                cor: Qt.rgba(1, 0.62, 0.04, proximoAlarme.alarme.on ? 1 : 0.5)
                tamanho: 20
            }
            Column {
                x: 44 + 12
                anchors.verticalCenter: parent.verticalCenter
                width: chaveDoProximo.x - x - 8
                Rotulo {
                    width: parent.width
                    horizontalAlignment: Text.AlignLeft
                    text: proximoAlarme.alarme.title || ""
                    color: painel.tom(0.55)
                }
                Rotulo {
                    objectName: "textoDoProximoAlarme"
                    width: parent.width
                    horizontalAlignment: Text.AlignLeft
                    text: proximoAlarme.alarme.text || ""
                    color: painel.tom(proximoAlarme.alarme.on ? 0.95 : 0.5)
                }
            }
            Chave {
                id: chaveDoProximo
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                width: 40
                height: 22
                ligada: proximoAlarme.alarme.on === true
                nome: proximoAlarme.alarme.title || ""
                destaque: painel.verde
                onAlternada: {
                    painel.toque()
                    painel.dados.toggleAlarm(proximoAlarme.alarme.index)
                }
            }
        }
        Item { width: 1; height: 8 }
        BotaoEmPilula {
            objectName: "mostrarTudo"
            width: 120
            height: 28
            texto: qsTr("Mostrar tudo")
            onClicado: painel.dados.showAll()
        }
    }

    Column {
        id: coluna
        visible: !painel.dados.activity
        width: painel.width
        spacing: 16

        // As abas (mod: DrawTabs, 61589): o destaque desliza até a escolhida.
        Rectangle {
            LuzDoCartao {}
            id: abas
            width: parent.width
            height: 30
            radius: Gurim.raio(15, width, height)
            color: painel.tom(0.08)
            readonly property real segmento: width / 4
            Rectangle {
                LuzDoCartao {}
                x: abas.segmento * painel.aba + 2
                y: 2
                width: abas.segmento - 4
                height: abas.height - 4
                radius: height / 2
                color: painel.tom(0.2)
                Behavior on x { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }
            }
            Repeater {
                model: [qsTr("Timer"), qsTr("Cronômetro"), qsTr("Pomodoro"), qsTr("Alarmes")]
                Rotulo {
                    required property string modelData
                    required property int index
                    objectName: "aba" + index
                    x: abas.segmento * index
                    width: abas.segmento
                    height: abas.height
                    verticalAlignment: Text.AlignVCenter
                    text: modelData
                    color: painel.tom(index === painel.aba ? 0.95 : 0.6)
                    font.weight: Font.DemiBold
                    Accessible.role: Accessible.PageTab
                    Accessible.name: modelData
                    Accessible.onPressAction: painel.dados.tab = index
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            painel.toque()
                            painel.dados.tab = parent.index
                        }
                    }
                }
            }
        }

        // A página (tudo menos as abas) entra do lado da aba escolhida: de 24 de lado, com a opacidade
        // (mod: m_pageIn, 61058-61072, e SetTab, 61450).
        Column {
            id: pagina
            objectName: "paginaDoTimer"
            width: parent.width
            spacing: coluna.spacing
            opacity: Math.max(0, Math.min(painel.entrada, 1))
            layer.enabled: painel.entrada < 0.999
            transform: Translate { x: painel.direcao * (1 - Math.max(0, Math.min(painel.entrada, 1))) * 24 }

            // O timer pronto: a duração e os atalhos de 1, 5, 10 e 25 min (mod: kPresets, 61412).
            Column {
                visible: painel.aba === 0 && !painel.estado.active
                width: parent.width
                spacing: 22
                Duracao {
                    qual: 0
                    segundos: painel.dados.timerLength
                }
                Row {
                    spacing: 6
                    Repeater {
                        model: [1, 5, 10, 25]
                        BotaoEmPilula {
                            required property int modelData
                            width: (coluna.width - 18) / 4
                            height: 28
                            texto: qsTr("%1 min").arg(modelData)
                            aceso: painel.dados.timerLength === modelData * 60
                            onClicado: painel.dados.setPreset(modelData)
                        }
                    }
                }
            }

            // O Pomodoro pronto: o foco e a pausa.
            Column {
                visible: painel.aba === 2 && !painel.estado.active
                width: parent.width
                spacing: 4
                Rotulo {
                    width: parent.width
                    text: qsTr("Foco")
                    color: painel.tom(0.6)
                }
                Duracao {
                    qual: 1
                    segundos: painel.dados.focusLength
                    seguinte: pausa.primeira // mod: NextWheel, 61554
                }
                Item { width: 1; height: 14 }
                Rotulo {
                    width: parent.width
                    text: qsTr("Pausa")
                    color: painel.tom(0.6)
                }
                Duracao {
                    id: pausa
                    qual: 2
                    segundos: painel.dados.breakLength
                }
            }

            // Correndo ou pausado: o anel com o tempo e o nome (no Pomodoro, as rodadas feitas);
            // verde na pausa do Pomodoro (mod: DrawClock, 61870, e DrawRing, 61810).
            Item {
                visible: painel.aba !== 1 && painel.aba !== 3 && painel.estado.active
                width: parent.width
                height: 170
                AnelDoTimer {
                    objectName: "anelDoPainel"
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 170
                    height: 170
                    grossura: 6
                    pontasRedondas: true
                    parte: painel.estado.share
                    trilho: painel.tom(0.1)
                    cor: painel.aba === 2 && painel.dados.onBreak ? painel.verde : painel.laranja
                }
                Column {
                    anchors.centerIn: parent
                    Rotulo {
                        objectName: "tempoDoPainel"
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: painel.estado.text
                        color: painel.tom(painel.estado.running ? 0.95 : 0.7)
                        font.pixelSize: 30
                        font.weight: Font.DemiBold
                        font.features: { "tnum": 1 }
                    }
                    Rotulo {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: painel.estado.name + (painel.aba === 2 && painel.dados.rounds > 0 ? " · " + painel.dados.rounds + " ✓" : "")
                        color: painel.tom(0.55)
                    }
                }
            }

            // O cronômetro, com centésimos (mod: TimerText com hundredths, 60688): o contado que o
            // modelo dá (pelo relógio monotônico) a cada segundo, e daí até o próximo, contados aqui
            // enquanto ele corre e o painel está aberto.
            Rotulo {
                id: cronometro
                objectName: "tempoDoCronometro"
                visible: painel.aba === 1
                width: parent.width
                height: 70
                verticalAlignment: Text.AlignVCenter
                property double agora: Date.now()
                property double desde: Date.now()
                readonly property var visto: painel.estado
                onVistoChanged: desde = agora = Date.now()
                readonly property real contado: painel.estado.running
                    ? painel.estado.counted + Math.max(0, agora - desde) / 1000 : painel.estado.counted
                text: {
                    const s = Math.max(0, contado)
                    const inteiro = Math.floor(s)
                    const dois = n => (n < 10 ? "0" : "") + n
                    const base = inteiro >= 3600 ? Math.floor(inteiro / 3600) + ":" + dois(Math.floor(inteiro / 60) % 60) + ":" + dois(inteiro % 60)
                                                 : Math.floor(inteiro / 60) + ":" + dois(inteiro % 60)
                    return base + "." + dois(Math.min(99, Math.floor((s - inteiro) * 100)))
                }
                color: painel.tom(painel.estado.running ? 0.95 : 0.75)
                font.pixelSize: 40
                font.weight: Font.DemiBold
                font.features: { "tnum": 1 }
                Timer {
                    interval: 33
                    repeat: true
                    running: cronometro.visible && painel.estado.running
                    onTriggered: cronometro.agora = Date.now()
                }
            }

            // Os botões redondos; com o anel, nos cantos de baixo dele, como o Relógio do iOS.
            Item {
                id: botoes
                visible: painel.aba !== 3
                width: parent.width
                // Mod 62469: 40% do botão sobe para o lado do anel.
                readonly property int subida: painel.aba !== 1 && painel.estado.active ? 30 + coluna.spacing : 0
                height: 76 - subida
                BotaoRedondo {
                    y: -botoes.subida
                    objectName: "botaoDaEsquerda"
                    texto: painel.aba === 1 ? qsTr("Zerar") : qsTr("Cancelar")
                    ativo: painel.estado.active
                    onClicado: painel.dados.secondary(painel.modo)
                }
                BotaoRedondo {
                    objectName: "botaoDaDireita"
                    y: -botoes.subida
                    anchors.right: parent.right
                    texto: painel.estado.running ? qsTr("Pausar") : painel.estado.active ? qsTr("Continuar") : qsTr("Iniciar")
                    tinta: painel.estado.running ? painel.laranja : painel.verde
                    onClicado: painel.dados.primary(painel.modo)
                }
            }

            // Os alarmes (mod: DrawAlarms, 61995).
            Column {
                visible: painel.aba === 3 && !painel.editando
                width: parent.width
                Repeater {
                    model: painel.dados.alarms
                    Item {
                        id: alarme
                        required property var modelData
                        required property int index
                        width: coluna.width
                        height: 58
                        Rotulo {
                            x: 0
                            y: 4
                            width: parent.width - 150
                            horizontalAlignment: Text.AlignLeft
                            text: alarme.modelData.time
                            color: painel.tom(alarme.modelData.on ? 0.95 : 0.45)
                            font.pixelSize: 28
                            font.features: { "tnum": 1 }
                        }
                        Rotulo {
                            y: 38
                            width: parent.width - 150
                            horizontalAlignment: Text.AlignLeft
                            text: alarme.modelData.when
                            color: painel.tom(0.5 * (alarme.modelData.on ? 1 : 0.7))
                        }
                        Row {
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 6
                            BotaoEmPilula {
                                width: 28
                                height: 28
                                icone: "edit"
                                texto: qsTr("Editar")
                                color: "transparent"
                                onClicado: {
                                    painel.indice = alarme.index
                                    painel.novoMinuto = alarme.modelData.minute
                                    painel.novoSom = alarme.modelData.sound
                                    painel.novosDias = alarme.modelData.days
                                    nomeDoAlarme.text = alarme.modelData.name
                                    painel.editando = true
                                }
                            }
                            BotaoEmPilula {
                                width: 28
                                height: 28
                                icone: alarme.modelData.sound ? "bell" : "ringer-silent"
                                texto: qsTr("Som")
                                color: "transparent"
                                onClicado: painel.dados.toggleAlarmSound(alarme.index)
                            }
                            BotaoEmPilula {
                                width: 28
                                height: 28
                                icone: "recycle-bin"
                                texto: qsTr("Apagar")
                                color: "transparent"
                                onClicado: painel.dados.removeAlarm(alarme.index)
                            }
                            Item { width: 6; height: 1 }
                            Chave {
                                anchors.verticalCenter: parent.verticalCenter
                                width: 40
                                height: 22
                                ligada: alarme.modelData.on
                                nome: alarme.modelData.time
                                destaque: painel.verde
                                onAlternada: {
                                    painel.toque()
                                    painel.dados.toggleAlarm(alarme.index)
                                }
                            }
                        }
                        Rectangle {
                            visible: alarme.index + 1 < painel.dados.alarms.length
                            anchors.bottom: parent.bottom
                            width: parent.width
                            height: 1
                            color: painel.tom(0.08)
                        }
                    }
                }
                Rotulo {
                    visible: painel.dados.alarms.length === 0
                    width: parent.width
                    height: 40
                    verticalAlignment: Text.AlignVCenter
                    text: qsTr("Nenhum alarme ainda")
                    color: painel.tom(0.5)
                }
                Item { width: 1; height: 8 }
                BotaoEmPilula {
                    objectName: "adicionarAlarme"
                    visible: painel.dados.alarms.length < 8
                    width: parent.width
                    height: 32
                    texto: qsTr("+ Adicionar alarme")
                    onClicado: {
                        painel.indice = -1
                        painel.novoMinuto = 7 * 60
                        painel.novoSom = true
                        painel.novosDias = 0x7F
                        nomeDoAlarme.text = ""
                        painel.editando = true
                    }
                }
            }

            // O alarme novo ou editado: o nome, a hora em rodas, os dias, o AM e PM, o som e os
            // botões (mod: Layout, 62346-62387).
            Column {
                visible: painel.aba === 3 && painel.editando
                width: parent.width
                spacing: 12
                Rectangle {
                    LuzDoCartao {}
                    width: parent.width
                    height: 32
                    radius: Gurim.raio(9, width, height)
                    color: painel.tom(0.07)
                    border.width: 1
                    border.color: nomeDoAlarme.activeFocus ? painel.destaque : painel.tom(0.1)
                    Rotulo {
                        anchors.fill: nomeDoAlarme
                        horizontalAlignment: Text.AlignLeft
                        verticalAlignment: Text.AlignVCenter
                        text: qsTr("Nome (opcional)")
                        color: painel.tom(0.45)
                        visible: nomeDoAlarme.text.length === 0
                    }
                    TextInput {
                        id: nomeDoAlarme
                        objectName: "nomeDoAlarme"
                        anchors.fill: parent
                        anchors.leftMargin: 10
                        anchors.rightMargin: 10
                        verticalAlignment: TextInput.AlignVCenter
                        clip: true
                        color: painel.cor
                        selectionColor: painel.destaque
                        font.family: inter.font.family
                        font.pixelSize: 13
                        maximumLength: 32 // mod: kMaxAlarmName (60736)
                        Accessible.role: Accessible.EditableText
                        Accessible.name: qsTr("Nome (opcional)")
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.IBeamCursor
                        onPressed: mouse => {
                            painel.toque()
                            nomeDoAlarme.forceActiveFocus()
                            mouse.accepted = false
                        }
                    }
                }
                Row {
                    anchors.horizontalCenter: parent.horizontalCenter
                    Roda {
                        objectName: "rodaDaHoraDoAlarme"
                        nome: qsTr("Horas")
                        maximo: 23
                        dozeHoras: painel.dados.twelveHours
                        horaDoAlarme: true
                        proxima: minutoDoAlarme
                        valor: Math.floor(painel.novoMinuto / 60)
                        onMudou: v => painel.novoMinuto = v * 60 + painel.novoMinuto % 60
                    }
                    Rotulo {
                        width: 20
                        height: 90
                        verticalAlignment: Text.AlignVCenter
                        text: ":"
                        color: painel.tom(0.8)
                        font.pixelSize: 24
                    }
                    Roda {
                        id: minutoDoAlarme
                        objectName: "rodaDoMinutoDoAlarme"
                        nome: qsTr("Minutos")
                        valor: painel.novoMinuto % 60
                        onMudou: v => painel.novoMinuto = Math.floor(painel.novoMinuto / 60) * 60 + v
                    }
                }
                // Os dias, cada um um círculo com a inicial (aceso: toca nele).
                Row {
                    spacing: (parent.width - 7 * 32) / 6
                    Repeater {
                        model: painel.dados.weekdays
                        Rectangle {
                            LuzDoCartao {}
                            id: dia
                            required property var modelData
                            readonly property bool aceso: (painel.novosDias >> modelData.day) & 1
                            width: 32
                            height: 32
                            radius: Gurim.raio(16, width, height)
                            color: aceso ? painel.destaque : painel.tom(0.08)
                            Accessible.role: Accessible.CheckBox
                            Accessible.name: modelData.letter
                            Accessible.checked: aceso
                            Rotulo {
                                anchors.fill: parent
                                verticalAlignment: Text.AlignVCenter
                                text: dia.modelData.letter
                                color: dia.aceso ? Gurim.sobre(painel.destaque) : painel.tom(0.8)
                                font.pixelSize: 12
                                font.weight: Font.DemiBold
                            }
                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    painel.toque()
                                    painel.novosDias ^= 1 << dia.modelData.day
                                }
                            }
                        }
                    }
                }
                Rotulo {
                    width: parent.width
                    text: painel.dados.daysText(painel.novosDias)
                    color: painel.tom(0.55)
                }
                Item {
                    width: parent.width
                    height: 30
                    Row {
                        spacing: 6
                        BotaoEmPilula {
                            visible: painel.dados.twelveHours
                            width: 64
                            texto: painel.dados.alarmMarker(painel.novoMinuto)
                            onClicado: painel.novoMinuto = (painel.novoMinuto + 12 * 60) % (24 * 60)
                        }
                        BotaoEmPilula {
                            width: 44
                            icone: painel.novoSom ? "bell" : "ringer-silent"
                            texto: qsTr("Som")
                            aceso: painel.novoSom
                            onClicado: painel.novoSom = !painel.novoSom
                        }
                    }
                    Row {
                        anchors.right: parent.right
                        spacing: 6
                        BotaoEmPilula {
                            width: 84
                            texto: qsTr("Cancelar")
                            onClicado: painel.editando = false
                        }
                        BotaoEmPilula {
                            objectName: "salvarAlarme"
                            width: 84
                            texto: qsTr("Salvar")
                            aceso: true
                            onClicado: {
                                painel.dados.saveAlarm(painel.indice, painel.novoMinuto, painel.novoSom, painel.novosDias,
                                                       nomeDoAlarme.text)
                                painel.editando = false
                            }
                        }
                    }
                }
            }
        }
    }
}
