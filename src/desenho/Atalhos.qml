// O painel dos atalhos do teclado para lembrar (mod: ShortcutsPanel, 54352-55235): a caixa que
// filtra (com o foco ao abrir, mod: OnOpen 54391), os atalhos em teclinhas com o que fazem
// (largura pelo mais comprido, de 440 até quase a tela; o texto quebra), e embaixo "+  Novo
// atalho" e importar. O formulário grava as teclas apertadas (até três combinações, Backspace
// tira a última) ou as recebe escritas, e o que fazem. O clique na linha a edita; o "x", sob o
// mouse, a apaga. Sem linhas crescendo ou deslizando: o mod só acende a linha sob o mouse.
import QtQuick
import QtCore
import QtQuick.Dialogs
import QtQuick.Templates as T
import Ilha
import "gurim.js" as Gurim

Item {
    id: atalhos
    objectName: "painelDosAtalhos"

    // ShortcutsModel.
    required property QtObject dados
    property color cor: "white"
    property color destaque: "#0A85FF"
    // A altura que o painel pode ter, sem as margens (mod: MaxHeight); a largura que o conteúdo
    // pode ter (mod 54774: a tela menos 64).
    property real alturaMaxima: 500
    property real larguraMaxima: 1000
    // O nível das animações (molas::Level).
    property int nivel: 0
    // O painel abrindo: sem formulário, a caixa de filtrar vazia e com o foco (mod: OnOpen).
    property bool aberto: false
    onAbertoChanged: if (aberto) abre()
    Component.onCompleted: if (aberto) abre()
    function abre() {
        dados.clearImportStatus()
        filtro.text = ""
        paraOFormulario()
        lista.contentY = 0
    }
    signal tocado()

    // A linha sob o mouse acende e apaga com uma mola de 0,2 s (mod: HoverFades, 55136); é
    // decoração: das animações parciais em diante, na hora.
    property int luzesMexendo: 0
    readonly property bool animando: luzesMexendo > 0
    function avancar(segundos) {
        for (let i = 0; i < linhas.count; ++i) {
            const l = linhas.itemAt(i)
            if (l)
                l.luz.advance(segundos)
        }
    }

    // Gurim OS: textos secundários nunca abaixo de 0,75, para ler com nitidez.
    function tom(a) { return Qt.rgba(cor.r, cor.g, cor.b, a >= 0.4 ? Math.max(a, 0.75) : a) }

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }
    FontMetrics {
        id: medidaDaTecla
        font.family: inter.font.family
        font.pixelSize: 11
        font.weight: Font.DemiBold
    }
    FontMetrics {
        id: medidaDoTexto
        font.family: inter.font.family
        font.pixelSize: 13
    }

    // As teclas em pedaços: cada tecla e o que a liga à anterior, "+" (juntas) ou "," (outra
    // combinação). Um "+" ou "," que é a própria tecla ("Ctrl++") fica (mod: DrawKeys, 55019).
    function pecas(teclas) {
        const proximo = de => {
            const a = teclas.indexOf("+", de), b = teclas.indexOf(",", de)
            return a < 0 ? b : b < 0 ? a : Math.min(a, b)
        }
        const saida = []
        let em = 0
        let novaCombinacao = false
        while (em <= teclas.length) {
            let fim = proximo(em)
            if (fim === em && fim + 1 <= teclas.length)
                fim = proximo(em + 1)
            let tecla = teclas.substring(em, fim < 0 ? teclas.length : fim)
            while (tecla.length > 1 && tecla[0] === " ")
                tecla = tecla.slice(1)
            if (tecla.length === 0)
                break
            saida.push({ tecla: tecla, junta: saida.length === 0 ? "" : novaCombinacao ? "," : "+" })
            novaCombinacao = fim >= 0 && teclas[fim] === ","
            if (fim < 0)
                break
            em = fim + 1
        }
        return saida
    }
    function larguraDaTecla(tecla) { return Math.max(22, Math.ceil(medidaDaTecla.advanceWidth(tecla)) + 14) }
    function larguraDaJunta(junta) { return junta === "" ? 0 : junta === "," ? 18 : 14 }
    function larguraDasTeclas(teclas) {
        return pecas(teclas).reduce((x, p) => x + larguraDaJunta(p.junta) + larguraDaTecla(p.tecla), 0)
    }

    // Os mostrados (mod: Shown, 54737) e as larguras (mod: Layout, 54749-54782): a coluna das
    // teclas tem a mais larga (de 120 até 55% do máximo), o painel tem ela e o texto mais
    // comprido; acima do máximo, o texto quebra.
    readonly property var mostrados: { dados.shortcuts; return dados.shown(filtro.text) }
    readonly property real extra: 8 + 14 + 40
    readonly property var disposicao: {
        let teclas = 120
        let texto = 0
        for (const a of mostrados) {
            teclas = Math.max(teclas, larguraDasTeclas(a.keys))
            texto = Math.max(texto, Math.ceil(medidaDoTexto.advanceWidth(a.description)))
        }
        const maximo = Math.max(440 - 2 * 16, larguraMaxima)
        teclas = Math.min(teclas, (maximo + 2 * 16) * 0.55)
        const largura = Math.max(440 - 2 * 16, Math.min(maximo, extra + teclas + texto))
        return { teclas: teclas, largura: largura, texto: largura - extra - teclas }
    }

    implicitWidth: disposicao.largura
    implicitHeight: coluna.height

    // O formulário: aberto, o atalho que edita (0 um novo), as teclas escritas ou apertadas, e onde
    // está o foco ("filtro", "teclas" ou "descricao") (mod 54899-54961).
    property bool formulario: false
    property double editando: 0
    property bool escritas: false
    property string foco: "filtro"
    onFocoChanged: poeOFoco()
    function poeOFoco() {
        if (foco === "filtro")
            filtro.forceActiveFocus()
        else if (foco === "descricao")
            descricao.forceActiveFocus()
        else if (escritas)
            escrita.forceActiveFocus()
        else
            gravador.forceActiveFocus()
    }
    // A gravação: as teclas seguradas agora, as apertadas juntas até aqui e quantas combinações
    // já foram (mod: m_held, m_chord e m_chords).
    property string teclas: ""
    property var seguradas: []
    property var acorde: []
    property int acordes: 0

    // Mod: StartForm (54671).
    function comecaOFormulario(id) {
        tocado()
        formulario = true
        editando = id
        const a = dados.shortcuts.find(s => s.id === id)
        teclas = a ? a.keys : ""
        descricao.text = a ? a.description : ""
        escrita.text = teclas
        seguradas = []
        acorde = []
        acordes = teclas === "" ? 0 : teclas.split(", ").length
        foco = id !== 0 ? "descricao" : "teclas"
        poeOFoco()
    }
    // Mod: StopForm (54696).
    function paraOFormulario() {
        formulario = false
        editando = 0
        foco = "filtro"
        poeOFoco()
    }
    // Mod: Commit (54702).
    function confirma() {
        if (escritas)
            teclas = dados.tidyWritten(escrita.text)
        if (teclas === "") {
            foco = "teclas"
            return
        }
        if (editando !== 0)
            dados.change(editando, teclas, descricao.text)
        else
            dados.add(teclas, descricao.text)
        paraOFormulario()
    }

    // A mesma tecla dos dois lados (mod: NormalKey, 54611).
    function normal(k) {
        return k === Qt.Key_Super_L || k === Qt.Key_Super_R ? Qt.Key_Meta
            : k === Qt.Key_AltGr ? Qt.Key_Alt : k === Qt.Key_Backtab ? Qt.Key_Tab : k
    }
    readonly property var modificadores: [Qt.Key_Meta, Qt.Key_Control, Qt.Key_Alt, Qt.Key_Shift]
    // Os modificadores primeiro, na ordem de sempre, depois as outras como foram apertadas (mod:
    // ChordText, 54630).
    function textoDoAcorde() {
        const nomes = modificadores.filter(m => acorde.indexOf(m) >= 0)
            .concat(acorde.filter(k => modificadores.indexOf(k) < 0))
        return nomes.map(k => dados.keyName(k)).join("+")
    }
    // A tecla física: o código do teclado (xkb: o do evdev mais 8) onde o Shift trocaria o símbolo
    // (Shift+1 é "!"); sem o código, ou fora da tabela, a que veio (mod: o VK, 54503-54522).
    readonly property var posicoes: ({
        10: Qt.Key_1, 11: Qt.Key_2, 12: Qt.Key_3, 13: Qt.Key_4, 14: Qt.Key_5, 15: Qt.Key_6, 16: Qt.Key_7,
        17: Qt.Key_8, 18: Qt.Key_9, 19: Qt.Key_0, 20: Qt.Key_Minus, 21: Qt.Key_Equal, 34: Qt.Key_BracketLeft,
        35: Qt.Key_BracketRight, 47: Qt.Key_Semicolon, 48: Qt.Key_Apostrophe, 49: Qt.Key_QuoteLeft,
        51: Qt.Key_Backslash, 59: Qt.Key_Comma, 60: Qt.Key_Period, 61: Qt.Key_Slash
    })
    function fisica(k, codigo, comShift) {
        return comShift && codigo in posicoes ? posicoes[codigo] : k
    }
    // Mod: Record (54649).
    function grava(k) {
        k = normal(k)
        if (seguradas.length === 0 && acorde.length === 0 && acordes >= 3)
            return
        if (seguradas.indexOf(k) < 0)
            seguradas = seguradas.concat([k])
        if (acorde.indexOf(k) < 0 && acorde.length < 6)
            acorde = acorde.concat([k])
    }
    // Todas soltas: a combinação está feita, e outra pode vir (mod: OnKeyUp, 54362).
    function solta(k) {
        seguradas = seguradas.filter(s => s !== normal(k))
        if (seguradas.length === 0 && acorde.length > 0) {
            teclas = (teclas === "" ? "" : teclas + ", ") + textoDoAcorde()
            acorde = []
            acordes++
        }
    }
    // As feitas e a que está sendo apertada (mod: KeysShown, 54665).
    readonly property string teclasAMostra: acorde.length === 0 ? teclas
        : (teclas === "" ? "" : teclas + ", ") + textoDoAcorde()

    // Esc e Tab da caixa de filtrar, da escrita das teclas e da do que faz (mod: OnKey, 54524-54532):
    // Esc fecha o formulário (sem ele, segue e fecha o painel); Tab vai entre teclas e o que faz.
    Keys.onPressed: event => {
        if (!formulario)
            return
        if (event.key === Qt.Key_Escape) {
            paraOFormulario()
            event.accepted = true
        } else if (event.key === Qt.Key_Tab || event.key === Qt.Key_Backtab) {
            foco = foco === "descricao" ? "teclas" : "descricao"
            event.accepted = true
        }
    }

    component Rotulo: Text {
        color: atalhos.cor
        font.family: inter.font.family
        font.pixelSize: 13
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    // Um botão de texto (mod: DrawButton); o principal na cor de destaque.
    component BotaoDeTexto: Rectangle {
        LuzDoCartao {}
        id: botao
        property string texto
        property string nome: texto
        property bool principal: false
        property bool apagado: false
        signal clicado()
        height: 32
        radius: Gurim.raio(8, width, height)
        color: principal ? atalhos.destaque : atalhos.tom(toque.containsMouse ? 0.16 : 0.1)
        opacity: apagado ? 0.5 : 1
        Accessible.role: Accessible.Button
        Accessible.name: nome
        Accessible.onPressAction: botao.clicado()
        Rotulo {
            anchors.centerIn: parent
            width: Math.min(implicitWidth, parent.width - 8)
            text: botao.texto
            color: botao.principal ? Gurim.sobre(atalhos.destaque) : atalhos.cor
            font.pixelSize: 12
            font.weight: Font.DemiBold
        }
        MouseArea {
            id: toque
            anchors.fill: parent
            hoverEnabled: true
            onClicked: {
                atalhos.tocado()
                botao.clicado()
            }
        }
    }

    // Uma caixa (mod: DrawTextBox, 51063): azul com o foco.
    component Caixa: Rectangle {
        LuzDoCartao {}
        property bool comFoco: false
        height: 34
        radius: Gurim.raio(9, width, height)
        color: atalhos.tom(0.07)
        border.width: comFoco ? 1.5 : 1
        border.color: comFoco ? Qt.rgba(atalhos.destaque.r, atalhos.destaque.g, atalhos.destaque.b, 0.9) : atalhos.tom(0.12)
    }
    component Entrada: TextInput {
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.rightMargin: 10
        verticalAlignment: TextInput.AlignVCenter
        clip: true
        color: atalhos.cor
        selectionColor: atalhos.destaque
        selectByMouse: true
        font.family: inter.font.family
        font.pixelSize: 13
        Accessible.role: Accessible.EditableText
    }
    component Dica: Rotulo {
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.rightMargin: 10
        color: atalhos.tom(0.4)
    }

    // As teclas em teclinhas, ligadas por "+" ou "," (mod: DrawKeys, 55019); cortadas no fim.
    component Teclas: Item {
        id: teclinhas
        property string teclas
        height: 22
        clip: true
        Row {
            anchors.verticalCenter: parent.verticalCenter
            Repeater {
                model: atalhos.pecas(teclinhas.teclas)
                delegate: Row {
                    required property var modelData
                    Text {
                        visible: modelData.junta !== ""
                        width: atalhos.larguraDaJunta(modelData.junta)
                        height: 22
                        text: modelData.junta
                        color: atalhos.tom(0.5)
                        font: medidaDaTecla.font
                        verticalAlignment: Text.AlignVCenter
                        horizontalAlignment: Text.AlignHCenter
                    }
                    Rectangle {
                        LuzDoCartao {}
                        width: atalhos.larguraDaTecla(modelData.tecla)
                        height: 22
                        radius: 5
                        color: atalhos.tom(0.1)
                        border.width: 1
                        border.color: atalhos.tom(0.2)
                        Text {
                            anchors.centerIn: parent
                            text: modelData.tecla
                            color: atalhos.tom(0.92)
                            font: medidaDaTecla.font
                        }
                    }
                }
            }
        }
    }

    Column {
        id: coluna
        width: atalhos.width
        spacing: 8

        // A caixa que filtra (mod 55111).
        Caixa {
            width: parent.width
            comFoco: filtro.activeFocus
            Dica {
                text: qsTr("Digite para filtrar os atalhos…")
                visible: filtro.text.length === 0
            }
            Entrada {
                id: filtro
                objectName: "filtroDosAtalhos"
                maximumLength: 80
                Accessible.name: qsTr("Digite para filtrar os atalhos…")
                onTextChanged: lista.contentY = 0
            }
            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.IBeamCursor
                onPressed: mouse => {
                    atalhos.tocado()
                    atalhos.foco = "filtro"
                    filtro.forceActiveFocus()
                    mouse.accepted = false
                }
            }
        }

        // Os atalhos, rolando quando são muitos (mod 55115-55171).
        Flickable {
            id: lista
            width: parent.width
            readonly property real rodape: atalhos.formulario ? 34 + 34 + 32 + 8 * 3 : 32 + 8 + (status.visible ? 20 : 0)
            height: Math.min(contentHeight, Math.max(80, atalhos.alturaMaxima - 34 - 8 - 8 - rodape))
            contentHeight: atalhos.mostrados.length === 0 ? 48 : colunaDasLinhas.height
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            Rotulo {
                objectName: "semAtalhos"
                visible: atalhos.mostrados.length === 0
                width: lista.width
                height: 48
                horizontalAlignment: Text.AlignHCenter
                text: atalhos.dados.shortcuts.length === 0 ? qsTr("Adicione os atalhos que você quer lembrar")
                                                          : qsTr("Nenhum encontrado")
                color: atalhos.tom(0.4)
            }
            Column {
                id: colunaDasLinhas
                width: lista.width
                spacing: 2
                Repeater {
                    id: linhas
                    model: atalhos.mostrados
                    delegate: linha
                }
            }
        }

        // O formulário: as teclas (e "Digitar"/"Gravar" ao lado), o que fazem, Cancelar e
        // Adicionar (ou Salvar) (mod 55172-55219).
        Item {
            visible: atalhos.formulario
            width: parent.width
            height: 34
            Caixa {
                id: caixaDasTeclas
                objectName: "caixaDasTeclas"
                width: parent.width - 92 - 8
                comFoco: atalhos.foco === "teclas" && atalhos.formulario
                // Apertadas: as teclinhas, ou a dica.
                Item {
                    id: gravador
                    objectName: "gravadorDeTeclas"
                    anchors.fill: parent
                    visible: !atalhos.escritas
                    Accessible.role: Accessible.EditableText
                    Accessible.name: qsTr("Pressione as teclas (Tab continua)…")
                    Dica {
                        visible: atalhos.teclasAMostra === ""
                        text: gravador.activeFocus ? qsTr("Pressione as teclas (Tab continua)…")
                                                   : qsTr("Clique e pressione as teclas")
                    }
                    Teclas {
                        objectName: "teclasGravadas"
                        x: 8
                        anchors.verticalCenter: parent.verticalCenter
                        width: parent.width - 8 - 6
                        teclas: atalhos.teclasAMostra
                    }
                    // Nada segurado: Esc desiste, Tab segue para o que faz, Backspace tira a última
                    // combinação; o resto é gravado (mod: OnKey, 54503-54522). Alt também (OnSysKey).
                    // shortcut: as teclas que já são atalhos globais (Meta+E, Alt+Tab, o Meta
                    // sozinho) o KWin pega antes e não chegam aqui; a saída é "Digitar". Trocar se
                    // a ilha pedir o keyboard-shortcuts-inhibit do Wayland enquanto grava.
                    // A tecla física, como o VK do Windows: Shift+1 grava "1", não "!" (fisica).
                    // shortcut: a posição da tecla vem da tabela de um teclado US; noutro layout, a
                    // pontuação com Shift grava a da posição US; trocar pelo xkb se incomodar.
                    Keys.onPressed: event => {
                        event.accepted = true
                        if (event.isAutoRepeat)
                            return
                        // O KWin pode engolir o soltar (Alt+Tab, Meta+E): o modificador que esta
                        // tecla já não traz foi solto, ainda que o aviso não tenha vindo.
                        const presos = { [Qt.Key_Meta]: Qt.MetaModifier, [Qt.Key_Control]: Qt.ControlModifier,
                                         [Qt.Key_Alt]: Qt.AltModifier, [Qt.Key_Shift]: Qt.ShiftModifier }
                        const soltas = atalhos.seguradas.filter(k => !(k in presos) || (event.modifiers & presos[k]))
                        if (soltas.length < atalhos.seguradas.length) {
                            atalhos.seguradas = soltas
                            // A combinação era do KWin: não fica gravada pela metade.
                            if (soltas.length === 0)
                                atalhos.acorde = []
                        }
                        const nada = atalhos.seguradas.length === 0
                        if (nada && event.key === Qt.Key_Escape) {
                            atalhos.paraOFormulario()
                        } else if (nada && (event.key === Qt.Key_Tab || event.key === Qt.Key_Backtab) && atalhos.teclas !== "") {
                            atalhos.foco = "descricao"
                        } else if (nada && event.key === Qt.Key_Backspace) {
                            const virgula = atalhos.teclas.lastIndexOf(", ")
                            atalhos.teclas = virgula < 0 ? "" : atalhos.teclas.substring(0, virgula)
                            atalhos.acordes = atalhos.teclas === "" ? 0 : Math.max(atalhos.acordes - 1, 1)
                        } else {
                            atalhos.grava(atalhos.fisica(event.key, event.nativeScanCode, event.modifiers & Qt.ShiftModifier))
                        }
                    }
                    Keys.onReleased: event => {
                        if (event.isAutoRepeat || atalhos.seguradas.length === 0)
                            return
                        // Soltar: a física, se é ela que está segurada (o Shift pode ter saído antes).
                        const fisica = atalhos.fisica(event.key, event.nativeScanCode, true)
                        atalhos.solta(atalhos.seguradas.indexOf(fisica) >= 0 ? fisica : event.key)
                        event.accepted = true
                    }
                }
                // Escritas, como "Ctrl+Shift+S" (mod 55176); Enter segue para o que faz.
                Dica {
                    visible: atalhos.escritas && escrita.text.length === 0
                    text: qsTr("Como Ctrl+Shift+S, ou Ctrl+K, Ctrl+S")
                }
                Entrada {
                    id: escrita
                    objectName: "escritaDasTeclas"
                    visible: atalhos.escritas
                    maximumLength: 80
                    Accessible.name: qsTr("Como Ctrl+Shift+S, ou Ctrl+K, Ctrl+S")
                    onAccepted: atalhos.foco = "descricao"
                    onTextChanged: if (atalhos.escritas) atalhos.teclas = text
                }
                MouseArea {
                    anchors.fill: parent
                    cursorShape: atalhos.escritas ? Qt.IBeamCursor : Qt.PointingHandCursor
                    onPressed: mouse => {
                        atalhos.tocado()
                        atalhos.foco = "teclas"
                        atalhos.poeOFoco()
                        mouse.accepted = false
                    }
                }
            }
            // Escritas ou apertadas (mod: KeysMode, 54458).
            BotaoDeTexto {
                objectName: "modoDasTeclas"
                x: parent.width - width
                width: 92
                height: 34
                radius: Gurim.raio(9, width, height)
                texto: atalhos.escritas ? qsTr("Gravar") : qsTr("Digitar")
                onClicado: {
                    atalhos.escritas = !atalhos.escritas
                    atalhos.seguradas = []
                    atalhos.acorde = []
                    escrita.text = atalhos.teclas
                    escrita.cursorPosition = escrita.length
                    atalhos.foco = "teclas"
                    atalhos.poeOFoco()
                }
            }
        }
        Caixa {
            visible: atalhos.formulario
            width: parent.width
            comFoco: descricao.activeFocus
            Dica {
                text: qsTr("O que ele faz")
                visible: descricao.text.length === 0
            }
            Entrada {
                id: descricao
                objectName: "descricaoDoAtalho"
                maximumLength: 200
                Accessible.name: qsTr("O que ele faz")
                onAccepted: atalhos.confirma()
            }
            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.IBeamCursor
                onPressed: mouse => {
                    atalhos.tocado()
                    atalhos.foco = "descricao"
                    descricao.forceActiveFocus()
                    mouse.accepted = false
                }
            }
        }
        Item {
            visible: atalhos.formulario
            width: parent.width
            height: 32
            BotaoDeTexto {
                objectName: "cancelarAtalho"
                width: Math.floor((parent.width - 8) / 2)
                texto: qsTr("Cancelar")
                onClicado: atalhos.paraOFormulario()
            }
            BotaoDeTexto {
                objectName: "salvarAtalho"
                x: parent.width - width
                width: Math.floor((parent.width - 8) / 2)
                texto: atalhos.editando !== 0 ? qsTr("Salvar") : qsTr("Adicionar")
                principal: true
                apagado: atalhos.teclas === ""
                onClicado: atalhos.confirma()
            }
        }

        // "+  Novo atalho" e importar (mod 55220-55233). O mod importa um arquivo (o whkdrc do
        // komorebi); no Plasma também os atalhos globais do KGlobalAccel, que fazem o papel dos do
        // komorebi (decisão 0004: o komorebi é o mosaico do KWin).
        Item {
            visible: !atalhos.formulario
            width: parent.width
            height: 32
            BotaoDeTexto {
                objectName: "novoAtalho"
                width: parent.width - doPlasma.width - doArquivo.width - 2 * 8
                texto: qsTr("+  Novo atalho")
                onClicado: atalhos.comecaOFormulario(0)
            }
            BotaoDeTexto {
                id: doPlasma
                objectName: "importarDoPlasma"
                x: doArquivo.x - 8 - width
                width: 100
                texto: qsTr("Do Plasma")
                nome: qsTr("Importar os atalhos do Plasma")
                apagado: atalhos.dados.importing
                onClicado: atalhos.dados.importFromPlasma()
            }
            BotaoDeTexto {
                id: doArquivo
                objectName: "importarArquivo"
                x: parent.width - width
                width: 130
                texto: qsTr("Importar arquivo")
                apagado: dialogo.item !== null && dialogo.item.visible
                onClicado: {
                    dialogo.active = true
                    dialogo.item.open()
                }
            }
        }
        Rotulo {
            id: status
            objectName: "atalhosImportados"
            visible: !atalhos.formulario && text !== ""
            width: parent.width
            height: 20
            text: atalhos.dados.importStatus
            color: atalhos.tom(0.55)
            font.pixelSize: 11
        }
    }

    // Um atalho: as teclas, o que faz (quebrando) e, sob o mouse, o "x" (mod 55130-55168).
    Component {
        id: linha
        Rectangle {
            LuzDoCartao {}
            id: atalho
            required property var modelData
            readonly property double atalhoId: modelData.id
            readonly property bool editado: atalhos.formulario && atalhos.editando === atalhoId
            readonly property alias luz: luz
            objectName: "atalho:" + modelData.keys
            width: colunaDasLinhas.width
            height: Math.max(38, 18 * texto.lineCount + 16)
            radius: Gurim.raio(8, width, height)
            color: atalhos.tom(editado ? 0.12 : 0.07 * luz.value)
            Mola {
                id: luz
                target: sobre.hovered ? 1 : 0
                seconds: 0.2
                level: atalhos.nivel >= 1 ? 2 : 0
            }
            // (O aviso de moving é o de qualquer mudança da mola: só a troca conta.)
            readonly property bool mexendo: luz.moving
            onMexendoChanged: atalhos.luzesMexendo += mexendo ? 1 : -1
            Component.onDestruction: if (mexendo) atalhos.luzesMexendo--
            HoverHandler {
                id: sobre
            }
            Accessible.role: Accessible.Button
            Accessible.name: modelData.keys + " " + modelData.description
            Accessible.onPressAction: atalhos.comecaOFormulario(atalhoId)
            // O clique edita (mod: Part::Row, 54474).
            MouseArea {
                anchors.fill: parent
                onClicked: atalhos.comecaOFormulario(atalho.atalhoId)
            }
            Teclas {
                x: 8
                anchors.verticalCenter: parent.verticalCenter
                width: atalhos.disposicao.teclas
                teclas: atalho.modelData.keys
            }
            Text {
                id: texto
                objectName: "oQueFaz"
                x: 8 + atalhos.disposicao.teclas + 14
                width: Math.max(0, parent.width - 32 - x)
                anchors.verticalCenter: parent.verticalCenter
                text: atalho.modelData.description
                color: atalhos.tom(0.9)
                font: medidaDoTexto.font
                wrapMode: Text.Wrap
                lineHeightMode: Text.FixedHeight
                lineHeight: 18
            }
            // O "x" acende com a linha (mod: DrawIconButton, 55164).
            Rectangle {
                LuzDoCartao {}
                objectName: "apagarAtalho"
                visible: luz.value > 0.01
                opacity: luz.value
                x: parent.width - 6 - width
                anchors.verticalCenter: parent.verticalCenter
                width: 26
                height: 26
                radius: Gurim.raio(8, width, height)
                color: atalhos.tom(toqueNoX.containsMouse ? 0.12 : 0)
                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Apagar")
                Accessible.onPressAction: atalhos.dados.remove(atalho.atalhoId)
                Icone {
                    anchors.centerIn: parent
                    nome: "close"
                    cor: atalhos.tom(toqueNoX.containsMouse ? 0.95 : 0.45)
                    tamanho: 12
                }
                MouseArea {
                    id: toqueNoX
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        atalhos.tocado()
                        atalhos.dados.remove(atalho.atalhoId)
                    }
                }
            }
        }
    }

    // A escolha do arquivo, só carregada no primeiro pedido, na pasta de configurações (onde o
    // mod procura o whkdrc, 54255). Desenhada dentro da superfície do painel, como o seletor de
    // cor das agendas: em janela própria ela abriria por baixo da camada da ilha.
    Loader {
        id: dialogo
        objectName: "escolhaDoArquivo"
        active: false
        sourceComponent: FileDialog {
            options: FileDialog.DontUseNativeDialog
            popupType: T.Popup.Item
            title: qsTr("Importar atalhos (como o whkdrc do komorebi)")
            nameFilters: [qsTr("whkdrc, *.txt (whkdrc *.whkdrc *.txt)"), qsTr("Todos os arquivos") + " (*)"]
            currentFolder: StandardPaths.writableLocation(StandardPaths.GenericConfigLocation)
            onAccepted: atalhos.dados.importFile(selectedFile)
        }
    }
}
