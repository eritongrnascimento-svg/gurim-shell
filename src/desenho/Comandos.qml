// O painel dos comandos do usuário (mod: CommandsPanel, 53063-54047; 560 de largura, kCommandsWidth
// 52661, com a margem de 14 do painel): "+  Novo comando" abre o formulário (Enter adiciona, Esc
// desiste; com ele fechado, a letra digitada o abre já com ela, 53214) com o nome, o tipo (abrir
// algo, ou rodar uma linha de comando), o que abre (e "Escolher..."), os argumentos, o atalho de
// teclado, e se é um botão na pílula; embaixo, uma linha por comando com o ícone do que abre, o
// nome, as teclas, o que faz, e os botões: rodar (o visto por um instante), na pílula ou não,
// editar e apagar. A lista rola com a roda, devagar, com a barra fina à direita e o esmaecer nas
// pontas (como a dos apps). Medidas do mod (Layout, 53569-53690).
import QtQuick
import QtCore
import QtQuick.Dialogs
import QtQuick.Effects
import QtQuick.Templates as T
import Ilha
import "gurim.js" as Gurim

Item {
    id: comandos
    objectName: "painelDosComandos"

    // CommandsModel.
    required property QtObject dados
    property color cor: "white"
    property color destaque: "#0A85FF"
    // A altura que o painel pode ter, sem as margens (mod: ListMaxHeight, 51235).
    property real alturaMaxima: 500
    // O nível das animações (molas::Level).
    property int nivel: 0
    // O painel aberto: sem formulário (mod: OnOpen, 53078).
    property bool aberto: false
    signal tocado()

    // Gurim OS: textos secundários nunca abaixo de 0,75, para ler com nitidez.
    function tom(a) { return Qt.rgba(cor.r, cor.g, cor.b, a >= 0.4 ? Math.max(a, 0.75) : a) }
    readonly property color verde: Qt.rgba(0.19, 0.82, 0.35, 1)
    readonly property int largura: 532
    readonly property int alturaDaCaixa: 38
    readonly property int alturaDoBotao: 34
    readonly property int alturaDaLinha: 56

    implicitWidth: largura
    implicitHeight: coluna.height

    // O campo com o foco no formulário: 0 o nome, 1 o que abre, 2 os argumentos (mod: m_field).
    property int campo: 0
    readonly property int campos: dados.terminal ? 2 : 3
    function focaNoCampo() {
        if (!dados.typing)
            return
        (campo === 0 ? caixaDoNome : campo === 1 ? caixaDoAlvo : caixaDosArgumentos).entrada.forceActiveFocus()
    }
    function proximoCampo(passo) {
        campo = (campo + passo + campos) % campos
        focaNoCampo()
    }
    function comecaADigitar(id) {
        dados.startTyping(id)
        campo = 0
        focaNoCampo()
    }
    // O Qt deixa o foco num item que some: o formulário fechado o larga, e a superfície o recebe de
    // volta (o Esc seguinte fecha o painel).
    function largaOFoco() {
        caixaDoNome.entrada.focus = false
        caixaDoAlvo.entrada.focus = false
        caixaDosArgumentos.entrada.focus = false
        captura.focus = false
    }
    readonly property bool digitando: dados.typing
    onDigitandoChanged: if (!digitando) largaOFoco()
    // As teclas esperadas: o foco vai para quem as ouve (mod: SetRecording, 53356).
    readonly property bool gravando: dados.recording
    onGravandoChanged: {
        if (gravando)
            captura.forceActiveFocus()
        else if (digitando)
            focaNoCampo()
    }
    onAbertoChanged: {
        if (aberto) {
            largaOFoco()
            rolagem.value = 0
            rolagem.target = 0
        }
    }

    // Com o formulário fechado, uma letra o abre com ela (mod: OnChar, 53212). As teclas chegam
    // aqui pela superfície dos painéis; Enter, Esc e os atalhos seguem para ela.
    Keys.onPressed: event => {
        if (digitando || event.text.length !== 1 || event.text < " " || event.text === "\u007f"
                || (event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier)))
            return
        comecaADigitar(0)
        dados.name = event.text
        caixaDoNome.entrada.cursorPosition = caixaDoNome.entrada.text.length
        event.accepted = true
    }

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    // As molas das luzes sob o mouse (mod: Hover, animada), avançadas todas juntas.
    property var luzes: []
    property int luzesMexendo: 0
    component Luz: Mola {
        id: mola
        seconds: 0.2
        level: comandos.nivel >= 1 ? 2 : 0
        readonly property bool mexendo: moving
        onMexendoChanged: comandos.luzesMexendo += mexendo ? 1 : -1
        Component.onCompleted: comandos.luzes.push(mola)
        Component.onDestruction: {
            if (mexendo)
                comandos.luzesMexendo--
            const i = comandos.luzes.indexOf(mola)
            if (i >= 0)
                comandos.luzes.splice(i, 1)
        }
    }

    // A rolagem: a roda move o alvo e a mola leva a lista até ele (mod: SmoothScroll, 30381).
    Mola {
        id: rolagem
        level: comandos.nivel
        seconds: 0.32
    }
    Mola {
        id: barra
        level: comandos.nivel
        seconds: 0.3
    }
    Mola {
        id: larga
        level: comandos.nivel >= 1 ? 2 : 0
        seconds: 0.2
        target: sobreABarra.containsMouse || sobreABarra.pressed ? 1 : 0
    }
    property real ultimaRoda: -10000
    readonly property bool recente: Date.now() - ultimaRoda < 800
    readonly property bool animando: rolagem.moving || barra.moving || larga.moving || recente || luzesMexendo > 0
    function avancar(segundos) {
        rolagem.advance(segundos)
        barra.target = (rolagem.moving || recente) && fim > 0 ? 1 : 0
        barra.advance(segundos)
        larga.advance(segundos)
        for (const l of luzes.slice())
            l.advance(segundos)
    }

    // A lista: cada linha 56 de altura e 6 entre elas; sem nenhuma, o aviso de 56 (mod 53653-53681).
    readonly property var linhas: dados.commands
    readonly property real alturaDaLista: Math.max(56, linhas.length * (alturaDaLinha + 6) - (linhas.length > 0 ? 6 : 0))
    readonly property real sala: Math.min(alturaDaLista, Math.max(120, alturaMaxima - vista.y))
    readonly property real fim: Math.max(0, alturaDaLista - sala)
    onFimChanged: if (rolagem.target > fim) rolagem.target = fim
    readonly property real deslocado: Math.max(0, Math.min(rolagem.value, fim))

    // Um botão de texto (mod: DrawButton, 86158); o ativo (um tipo escolhido, as teclas esperadas)
    // e o principal na cor de destaque.
    component BotaoDeTexto: Rectangle {
        LuzDoCartao {}
        id: botao
        property string texto
        property bool ativo: false
        property real esmaecido: 1
        signal clicado()
        height: comandos.alturaDoBotao
        radius: Gurim.raio(8, width, height)
        opacity: esmaecido
        color: ativo ? comandos.destaque : comandos.tom(0.1 + 0.07 * luz.value)
        Luz {
            id: luz
            target: toque.containsMouse ? 1 : 0
        }
        Accessible.role: Accessible.Button
        Accessible.name: texto
        Accessible.onPressAction: botao.clicado()
        Text {
            anchors.fill: parent
            anchors.leftMargin: 6
            anchors.rightMargin: 6
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
            font.family: inter.font.family
            font.pixelSize: 13
            font.weight: Font.DemiBold
            text: botao.texto
            color: botao.ativo ? Gurim.sobre(comandos.destaque) : comandos.cor
        }
        MouseArea {
            id: toque
            anchors.fill: parent
            hoverEnabled: true
            onClicked: {
                comandos.tocado()
                botao.clicado()
            }
        }
    }

    // Um botão de ícone (mod: DrawIconButton), claro sob o mouse; `nivelDoIcone` é a opacidade de
    // repouso do ícone.
    component BotaoDeIcone: Item {
        id: botao
        property string icone
        property string nomeDoBotao
        property real repouso: 0.6
        signal clicado()
        width: 32
        height: 32
        Luz {
            id: luz
            target: toque.containsMouse ? 1 : 0
        }
        Accessible.role: Accessible.Button
        Accessible.name: nomeDoBotao
        Accessible.onPressAction: botao.clicado()
        Rectangle {
            LuzDoCartao {}
            anchors.fill: parent
            radius: Gurim.raio(8, width, height)
            color: comandos.tom(0.12 * luz.value)
            visible: luz.value > 0.01
        }
        Icone {
            anchors.centerIn: parent
            nome: botao.icone
            cor: comandos.tom(botao.repouso + (0.95 - botao.repouso) * luz.value)
            tamanho: 16
        }
        MouseArea {
            id: toque
            anchors.fill: parent
            hoverEnabled: true
            onClicked: {
                comandos.tocado()
                botao.clicado()
            }
        }
    }

    // Um rótulo sobre um campo (mod: label, 53843).
    component RotuloDoCampo: Text {
        width: parent.width - 2
        x: 2
        height: 18
        elide: Text.ElideRight
        verticalAlignment: Text.AlignVCenter
        font.family: inter.font.family
        font.pixelSize: 11
        color: comandos.tom(0.6)
    }

    // A caixa de um campo (mod: DrawTextBox, 51063), com o texto dos dois lados com o modelo.
    component CaixaDeTexto: Rectangle {
        LuzDoCartao {}
        id: caixa
        property alias entrada: texto
        property string dica
        property bool alta: false
        height: alta ? 56 : comandos.alturaDaCaixa
        radius: Gurim.raio(9, width, height)
        color: comandos.tom(0.07)
        border.width: texto.activeFocus ? 1.5 : 1
        border.color: texto.activeFocus ? Qt.rgba(comandos.destaque.r, comandos.destaque.g, comandos.destaque.b, 0.9)
                                        : comandos.tom(0.12)
        Text {
            anchors.fill: parent
            anchors.margins: 10
            visible: texto.text.length === 0
            verticalAlignment: alta ? Text.AlignTop : Text.AlignVCenter
            elide: Text.ElideRight
            font.family: inter.font.family
            font.pixelSize: 13
            text: caixa.dica
            color: comandos.tom(0.4)
        }
        TextInput {
            id: texto
            anchors.fill: parent
            anchors.margins: 10
            verticalAlignment: caixa.alta ? TextInput.AlignTop : TextInput.AlignVCenter
            wrapMode: caixa.alta ? TextInput.WrapAnywhere : TextInput.NoWrap
            clip: true
            color: comandos.cor
            selectionColor: comandos.destaque
            selectByMouse: true
            maximumLength: comandos.dados.maxLength
            font.family: inter.font.family
            font.pixelSize: 13
            Accessible.role: Accessible.EditableText
            Accessible.name: caixa.dica
            onAccepted: comandos.dados.commit()
            Keys.onEscapePressed: event => event.accepted = comandos.dados.escape()
            Keys.onTabPressed: comandos.proximoCampo(1)
            Keys.onBacktabPressed: comandos.proximoCampo(-1)
        }
        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.IBeamCursor
            onPressed: mouse => {
                comandos.tocado()
                texto.forceActiveFocus()
                mouse.accepted = false
            }
        }
    }

    // Quem ouve as teclas enquanto as do atalho são esperadas (mod: o gancho do teclado).
    Item {
        id: captura
        objectName: "capturaDeTeclas"
        Keys.onPressed: event => {
            comandos.dados.recordKey(event.key, event.modifiers)
            event.accepted = true
        }
    }

    Column {
        id: coluna
        width: comandos.largura

        // "+  Novo comando" ("Editar comando" com um aberto para mudar) e quantos há (mod 53811-53841).
        Item {
            width: parent.width
            height: 32
            Rectangle {
                LuzDoCartao {}
                id: novo
                objectName: "novoComando"
                width: 240
                height: parent.height
                radius: Gurim.raio(9, width, height)
                color: comandos.tom(0.08 * luzDoNovo.value)
                Luz {
                    id: luzDoNovo
                    target: toqueNoNovo.containsMouse ? 1 : 0
                }
                Accessible.role: Accessible.Button
                Accessible.name: rotuloDoNovo.text
                Accessible.onPressAction: comandos.comecaADigitar(0)
                Icone {
                    x: 6
                    anchors.verticalCenter: parent.verticalCenter
                    nome: comandos.digitando && comandos.dados.editingId !== 0 ? "edit" : "add"
                    cor: comandos.tom(0.95)
                    tamanho: 16
                }
                Text {
                    id: rotuloDoNovo
                    x: 28
                    width: parent.width - x
                    height: parent.height
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                    font.family: inter.font.family
                    font.pixelSize: 13
                    font.weight: Font.Bold
                    color: comandos.tom(0.95)
                    text: comandos.digitando && comandos.dados.editingId !== 0 ? qsTr("Editar comando") : qsTr("Novo comando")
                }
                MouseArea {
                    id: toqueNoNovo
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        comandos.tocado()
                        comandos.comecaADigitar(0)
                    }
                }
            }
            Text {
                objectName: "quantosComandos"
                visible: !comandos.digitando
                anchors.left: novo.right
                anchors.right: parent.right
                anchors.rightMargin: 4
                height: parent.height
                horizontalAlignment: Text.AlignRight
                verticalAlignment: Text.AlignVCenter
                font.family: inter.font.family
                font.pixelSize: 11
                text: comandos.dados.count
                color: comandos.tom(0.45)
            }
        }
        Item { width: 1; height: 8 }

        // O formulário (mod 53589-53639 e 53842-53957).
        Column {
            id: formulario
            objectName: "formularioDoComando"
            visible: comandos.digitando
            width: parent.width

            RotuloDoCampo {
                text: qsTr("Nome")
            }
            Item { width: 1; height: 4 }
            CaixaDeTexto {
                id: caixaDoNome
                objectName: "caixaDoNome"
                width: parent.width
                dica: qsTr("Nome (como Downloads)")
                entrada.text: comandos.dados.name
                entrada.onTextEdited: comandos.dados.name = entrada.text
                entrada.onActiveFocusChanged: if (entrada.activeFocus) comandos.campo = 0
            }
            Item { width: 1; height: 12 }
            Item {
                width: parent.width
                height: comandos.alturaDoBotao
                BotaoDeTexto {
                    objectName: "tipoAbrir"
                    width: Math.floor((parent.width - 8) / 2)
                    texto: qsTr("Abrir algo")
                    ativo: !comandos.dados.terminal
                    onClicado: comandos.dados.terminal = false
                }
                BotaoDeTexto {
                    objectName: "tipoLinha"
                    x: parent.width - width
                    width: Math.floor((parent.width - 8) / 2)
                    texto: qsTr("Rodar uma linha de comando")
                    ativo: comandos.dados.terminal
                    onClicado: {
                        comandos.dados.terminal = true
                        if (comandos.campo === 2)
                            comandos.campo = 1
                    }
                }
            }
            Item { width: 1; height: 4 }
            // O que o tipo escolhido faz, em uma linha ou duas (mod 53859-53871).
            Text {
                objectName: "dicaDoTipo"
                x: 2
                width: parent.width - 2
                height: 30
                wrapMode: Text.WordWrap
                elide: Text.ElideRight
                maximumLineCount: 2
                font.family: inter.font.family
                font.pixelSize: 11
                color: comandos.tom(0.5)
                text: comandos.dados.terminal
                      ? qsTr("Roda o programa com os argumentos, sem janela e sem shell; para pipes ou redirecionamentos use sh -c \"...\".")
                      : qsTr("Abre um programa, arquivo, pasta ou link no app que o sistema usa para ele, como o Executar do Plasma (Alt+F2).")
            }
            Item { width: 1; height: 4 }
            RotuloDoCampo {
                text: comandos.dados.terminal ? qsTr("Linha de comando") : qsTr("O que ele abre")
            }
            Item { width: 1; height: 4 }
            Item {
                width: parent.width
                height: 56
                CaixaDeTexto {
                    id: caixaDoAlvo
                    objectName: "caixaDoAlvo"
                    width: parent.width - (comandos.dados.terminal ? 0 : 128)
                    alta: true
                    dica: comandos.dados.terminal ? qsTr("Comando (sem shell, sem janela)")
                                                  : qsTr("Programa, arquivo, pasta ou link")
                    entrada.text: comandos.dados.target
                    entrada.onTextEdited: comandos.dados.target = entrada.text
                    entrada.onActiveFocusChanged: if (entrada.activeFocus) comandos.campo = 1
                }
                BotaoDeTexto {
                    objectName: "escolherArquivo"
                    visible: !comandos.dados.terminal
                    x: parent.width - width
                    width: 120
                    height: comandos.alturaDaCaixa
                    texto: qsTr("Escolher...")
                    esmaecido: dialogo.item !== null && dialogo.item.visible ? 0.5 : 1
                    onClicado: {
                        dialogo.active = true
                        dialogo.item.open()
                    }
                }
            }
            Item { width: 1; height: 12 }
            Column {
                visible: !comandos.dados.terminal
                width: parent.width
                RotuloDoCampo {
                    text: qsTr("Argumentos (opcional)")
                }
                Item { width: 1; height: 4 }
                CaixaDeTexto {
                    id: caixaDosArgumentos
                    objectName: "caixaDosArgumentos"
                    width: parent.width
                    dica: qsTr("Argumentos (se tiver)")
                    entrada.text: comandos.dados.arguments
                    entrada.onTextEdited: comandos.dados.arguments = entrada.text
                    entrada.onActiveFocusChanged: if (entrada.activeFocus) comandos.campo = 2
                }
                Item { width: 1; height: 12 }
            }
            // As teclas que o rodam (opcional): um botão que as espera (azul enquanto isso), e um
            // x, só com elas, que as tira (mod 53898-53915).
            RotuloDoCampo {
                text: qsTr("Atalho de teclado (opcional)")
            }
            Item { width: 1; height: 4 }
            Item {
                width: parent.width
                height: comandos.alturaDoBotao
                BotaoDeTexto {
                    objectName: "gravarAtalho"
                    width: parent.width - (comandos.dados.hasShortcut || comandos.dados.recording ? comandos.alturaDoBotao + 8 : 0)
                    texto: comandos.dados.shortcutText
                    ativo: comandos.dados.recording
                    onClicado: comandos.dados.toggleRecording()
                }
                BotaoDeIcone {
                    objectName: "tirarAtalho"
                    visible: comandos.dados.hasShortcut || comandos.dados.recording
                    x: parent.width - width - 1
                    y: 1
                    icone: "close"
                    nomeDoBotao: qsTr("Tirar o atalho")
                    repouso: 0.6
                    onClicado: comandos.dados.clearShortcut()
                }
            }
            Item { width: 1; height: 12 }
            // Um botão na pílula: o nome dele e uma chave (verde ligada; mod 53917-53950).
            Rectangle {
                LuzDoCartao {}
                id: linhaDoBotao
                objectName: "botaoNaIlha"
                width: parent.width
                height: comandos.alturaDoBotao
                radius: Gurim.raio(9, width, height)
                color: comandos.tom(0.05 + 0.05 * luzDaChave.value)
                Luz {
                    id: luzDaChave
                    target: toqueNaChave.containsMouse ? 1 : 0
                }
                Accessible.role: Accessible.CheckBox
                Accessible.name: qsTr("Botão na ilha (o ícone dele na pílula)")
                Accessible.checked: comandos.dados.pinOnPill
                Accessible.onPressAction: comandos.dados.pinOnPill = !comandos.dados.pinOnPill
                Text {
                    x: 12
                    width: chave.x - 8 - x
                    height: parent.height
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                    font.family: inter.font.family
                    font.pixelSize: 13
                    color: comandos.tom(0.9)
                    text: qsTr("Botão na ilha (o ícone dele na pílula)")
                }
                Rectangle {
                    LuzDoCartao {}
                    id: chave
                    x: parent.width - 10 - width
                    anchors.verticalCenter: parent.verticalCenter
                    width: 40
                    height: 22
                    radius: Gurim.raio(11, width, height)
                    color: comandos.dados.pinOnPill ? comandos.verde : comandos.tom(0.22)
                    Rectangle {
                        x: comandos.dados.pinOnPill ? parent.width - width - 2 : 2
                        anchors.verticalCenter: parent.verticalCenter
                        width: 18
                        height: 18
                        radius: Gurim.raio(9, width, height)
                        color: "white"
                    }
                }
                MouseArea {
                    id: toqueNaChave
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        comandos.tocado()
                        comandos.dados.pinOnPill = !comandos.dados.pinOnPill
                    }
                }
            }
            Item { width: 1; height: 8 }
            Item {
                width: parent.width
                height: comandos.alturaDoBotao
                BotaoDeTexto {
                    objectName: "cancelarComando"
                    width: Math.floor((parent.width - 8) / 2)
                    texto: qsTr("Cancelar")
                    onClicado: comandos.dados.stopTyping()
                }
                BotaoDeTexto {
                    objectName: "adicionarComando"
                    x: parent.width - width
                    width: Math.floor((parent.width - 8) / 2)
                    texto: comandos.dados.editingId !== 0 ? qsTr("Salvar  (Enter)") : qsTr("Adicionar  (Enter)")
                    ativo: true
                    onClicado: comandos.dados.commit()
                }
            }
            Item { width: 1; height: 8 }
        }

        // O que deu errado (mod 53646 e 53958).
        Text {
            objectName: "avisoDoComando"
            visible: comandos.dados.status !== ""
            width: parent.width
            height: visible ? 18 : 0
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
            font.family: inter.font.family
            font.pixelSize: 11
            color: Gurim.legivel(Qt.rgba(1, 0.55, 0.5, 1))
            text: comandos.dados.status
        }
        Item { width: 1; height: comandos.dados.status !== "" ? 4 : 0 }

        // A lista, rolando quando são muitos (mod 53652-53688 e 53964-54046).
        Item {
            id: vista
            objectName: "vistaDosComandos"
            // O espaço da lista vai de borda a borda do painel.
            width: parent.width
            height: comandos.sala
            // O esmaecer nas pontas com mais lista além delas (mod: BeginScrollArea, 32100).
            // shortcut: no desenho por software (o dos testes) as pontas ficam cortadas: a máscara
            // pede sombreadores; roteiro manual 64.
            readonly property bool comMascara: GraphicsInfo.api !== GraphicsInfo.Software

            Flickable {
                id: rolante
                objectName: "rolagemDosComandos"
                anchors.fill: parent
                clip: true
                interactive: false
                contentHeight: comandos.alturaDaLista
                contentY: comandos.deslocado
                layer.enabled: vista.comMascara
                layer.effect: MultiEffect {
                    maskEnabled: true
                    maskSource: mascara
                }

                WheelHandler {
                    acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                    onWheel: roda => {
                        const passo = roda.pixelDelta.y !== 0 ? roda.pixelDelta.y : roda.angleDelta.y / 120 * 60
                        rolagem.target = Math.max(0, Math.min(rolagem.target - passo, comandos.fim))
                        comandos.ultimaRoda = Date.now()
                    }
                }

                // Nenhum ainda (mod 53965).
                Text {
                    objectName: "nenhumComando"
                    visible: comandos.linhas.length === 0
                    width: parent.width - 14
                    height: 56
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    wrapMode: Text.WordWrap
                    font.family: inter.font.family
                    font.pixelSize: 11
                    color: comandos.tom(0.4)
                    text: qsTr("Nenhum ainda: um programa, uma pasta, um link ou uma linha de comando, a um clique")
                }

                Repeater {
                    model: comandos.linhas
                    delegate: Rectangle {
                        id: linha
                        required property int index
                        required property var modelData
                        readonly property double comandoId: modelData.id
                        readonly property bool sobre: sobreALinha.hovered
                        objectName: "comando:" + modelData.name
                        y: index * (comandos.alturaDaLinha + 6)
                        width: comandos.largura - 14
                        height: comandos.alturaDaLinha
                        radius: Gurim.raio(12, width, height)
                        color: comandos.tom(sobre ? 0.08 : 0.05)
                        Accessible.role: Accessible.ListItem
                        Accessible.name: modelData.name
                        // Sobre a linha, também sobre os botões dela (mod: m_hover.id, 53981).
                        HoverHandler {
                            id: sobreALinha
                        }
                        // O ícone: o de o que abre, ou o do tipo (mod 53985).
                        Item {
                            id: icone
                            x: 12
                            y: (parent.height - 32) / 2
                            width: 32
                            height: 32
                            Icone {
                                anchors.centerIn: parent
                                visible: figura.status !== Image.Ready
                                nome: linha.modelData.glyph
                                cor: comandos.tom(0.85)
                                tamanho: 32
                            }
                            Image {
                                id: figura
                                anchors.fill: parent
                                asynchronous: true
                                fillMode: Image.PreserveAspectFit
                                sourceSize: Qt.size(64, 64)
                                source: linha.modelData.icon
                            }
                        }
                        Text {
                            objectName: "nomeDoComando"
                            x: icone.x + icone.width + 12
                            y: 9
                            height: 20
                            width: (teclas.visible ? teclas.x - 6 : correr.x - 6) - x
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                            font.family: inter.font.family
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                            color: comandos.tom(0.95)
                            text: linha.modelData.name
                        }
                        // As teclas dele, numa teclinha onde o nome termina (mod 54010).
                        Rectangle {
                            LuzDoCartao {}
                            id: teclas
                            objectName: "teclasDoComando"
                            visible: linha.modelData.shortcut !== 0
                            width: Math.max(40, rotuloDasTeclas.implicitWidth + 14)
                            height: 20
                            x: correr.x - 6 - width
                            y: 8
                            radius: Gurim.raio(10, width, height)
                            color: comandos.tom(0.1)
                            Text {
                                id: rotuloDasTeclas
                                anchors.centerIn: parent
                                font.family: inter.font.family
                                font.pixelSize: 11
                                color: comandos.tom(0.75)
                                text: linha.modelData.shortcutText
                            }
                        }
                        Text {
                            objectName: "oQueFazOComando"
                            x: icone.x + icone.width + 12
                            y: 29
                            width: correr.x - 6 - x
                            height: 21
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                            font.family: inter.font.family
                            font.pixelSize: 11
                            color: comandos.tom(0.45)
                            text: linha.modelData.what
                        }
                        // Rodar (o visto por um instante), na pílula ou não, editar e apagar (mod 54033-54043).
                        BotaoDeIcone {
                            id: correr
                            objectName: "rodarComando"
                            x: parent.width - 10 - 4 * width - 3 * 4
                            y: (parent.height - height) / 2
                            icone: comandos.dados.ranId === linha.comandoId ? "check" : "play"
                            nomeDoBotao: qsTr("Rodar")
                            repouso: comandos.dados.ranId === linha.comandoId ? 0.95 : 0.6
                            onClicado: comandos.dados.run(linha.comandoId)
                        }
                        BotaoDeIcone {
                            objectName: "fixarComando"
                            x: correr.x + width + 4
                            y: correr.y
                            icone: "pin"
                            nomeDoBotao: linha.modelData.pinned ? qsTr("Tirar da pílula") : qsTr("Pôr na pílula")
                            repouso: linha.modelData.pinned ? 0.95 : 0.35
                            onClicado: comandos.dados.togglePin(linha.comandoId)
                        }
                        BotaoDeIcone {
                            objectName: "editarComando"
                            x: correr.x + 2 * (width + 4)
                            y: correr.y
                            icone: "edit"
                            nomeDoBotao: qsTr("Editar")
                            repouso: 0.45
                            onClicado: comandos.comecaADigitar(linha.comandoId)
                        }
                        BotaoDeIcone {
                            objectName: "apagarComando"
                            x: correr.x + 3 * (width + 4)
                            y: correr.y
                            icone: "recycle-bin"
                            nomeDoBotao: qsTr("Apagar")
                            repouso: 0.35
                            onClicado: comandos.dados.remove(linha.comandoId)
                        }
                    }
                }
            }

            // A máscara do esmaecer: transparente na ponta que ainda tem lista além (mod 32108).
            Item {
                id: mascara
                anchors.fill: parent
                visible: false
                layer.enabled: vista.comMascara
                Rectangle {
                    anchors.fill: parent
                    gradient: Gradient {
                        GradientStop { position: 0; color: Qt.rgba(1, 1, 1, comandos.deslocado > 0.5 ? 0 : 1) }
                        GradientStop { position: 0.001 + Math.min(16 / Math.max(vista.height, 1), 0.45); color: "white" }
                        GradientStop { position: 0.999 - Math.min(16 / Math.max(vista.height, 1), 0.45); color: "white" }
                        GradientStop { position: 1; color: Qt.rgba(1, 1, 1, comandos.deslocado < comandos.fim - 0.5 ? 0 : 1) }
                    }
                }
            }

            // A barra fina à direita (mod: DrawScrollBar, 32235; o clique e o arrasto, 32195-32233).
            Item {
                id: faixa
                objectName: "barraDosComandos"
                visible: comandos.fim > 0
                x: parent.width - 14
                width: 14
                height: parent.height
                readonly property real inset: 3
                readonly property real trilho: height - 2 * inset
                readonly property real alturaDoPolegar: Math.max(28, trilho * comandos.sala / Math.max(comandos.alturaDaLista, 1))
                readonly property real topoDoPolegar: inset + (comandos.fim > 0
                    ? (trilho - alturaDoPolegar) * Math.max(0, Math.min(comandos.deslocado / comandos.fim, 1)) : 0)
                readonly property real aparece: Math.max(barra.value, 0.6, larga.value)
                Rectangle {
                    LuzDoCartao {}
                    x: parent.width - 3 - width
                    y: faixa.inset
                    width: 4 + 4 * larga.value
                    height: faixa.trilho
                    radius: width / 2
                    color: comandos.tom(0.1 * 0.6 + 0.06 * larga.value)
                }
                Rectangle {
                    LuzDoCartao {}
                    objectName: "polegarDosComandos"
                    x: parent.width - 3 - width
                    y: faixa.topoDoPolegar
                    width: 4 + 4 * larga.value
                    height: faixa.alturaDoPolegar
                    radius: width / 2
                    color: comandos.tom(0.5 * faixa.aparece + 0.25 * larga.value)
                }
                MouseArea {
                    id: sobreABarra
                    anchors.fill: parent
                    hoverEnabled: true
                    // O ponto do polegar em que se pegou; negativo: o clique no trilho foi uma página.
                    property real pegou: -1
                    onPressed: mouse => {
                        comandos.tocado()
                        if (mouse.y >= faixa.topoDoPolegar && mouse.y < faixa.topoDoPolegar + faixa.alturaDoPolegar) {
                            pegou = mouse.y - faixa.topoDoPolegar
                        } else {
                            pegou = -1
                            const pagina = comandos.sala * 0.9
                            rolagem.target = Math.max(0, Math.min(rolagem.target + (mouse.y > faixa.topoDoPolegar ? pagina : -pagina), comandos.fim))
                        }
                        comandos.ultimaRoda = Date.now()
                    }
                    onPositionChanged: mouse => {
                        if (!pressed || pegou < 0)
                            return
                        const curso = faixa.trilho - faixa.alturaDoPolegar
                        const v = curso <= 0 ? 0 : Math.max(0, Math.min((mouse.y - pegou - faixa.inset) / curso, 1)) * comandos.fim
                        rolagem.value = v
                        rolagem.target = v
                        comandos.ultimaRoda = Date.now()
                    }
                }
            }
        }
    }

    // O seletor de arquivo, só carregado no primeiro pedido, na pasta do usuário. Desenhado dentro
    // da superfície do painel, como o dos atalhos: em janela própria abriria por baixo da camada da
    // ilha.
    Loader {
        id: dialogo
        objectName: "escolhaDoPrograma"
        active: false
        sourceComponent: FileDialog {
            options: FileDialog.DontUseNativeDialog
            popupType: T.Popup.Item
            title: qsTr("Escolha um programa ou um arquivo")
            currentFolder: StandardPaths.writableLocation(StandardPaths.HomeLocation)
            onAccepted: {
                comandos.dados.choose(selectedFile)
                comandos.campo = 1
                comandos.focaNoCampo()
            }
        }
    }
}
