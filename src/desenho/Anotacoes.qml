// O painel das anotações (mod: NotesPanel, 51279-51901; 440 de largura, kNotesWidth 51275): o
// título com quantas há e o botão Tópicos, a caixa onde se escreve (Enter quebra a linha,
// Ctrl+Enter adiciona), quantos caracteres de 2000, o botão de adicionar (Cancelar e Salvar
// editando uma) e as anotações, a mais nova primeiro, com as três primeiras linhas: o lápis (ou
// o clique) edita, o botão de copiar copia e o "x" apaga. Aberto, o que se digita vai para a
// caixa (mod: OnOpen e OnChar, 51287 e 51378). A anotação nova cresce e a apagada encolhe
// (MovimentoDasLinhas).
import QtQuick
import "gurim.js" as Gurim

Item {
    id: notas

    // NotesModel.
    required property QtObject dados
    property color cor: "white"
    property color destaque: "#0A85FF"
    // A altura que o painel pode ter, sem as margens (mod: ListMaxHeight, 51235).
    property real alturaMaxima: 500
    // O nível das animações (molas::Level).
    property int nivel: 0
    // O painel abrindo: a caixa com o cursor no fim (mod: OnOpen, 51290); fechando, as que saíam
    // saem de vez.
    property bool aberto: false
    onAbertoChanged: {
        if (aberto)
            escreve()
        else
            movimento.termina()
    }
    Component.onCompleted: if (aberto) escreve()
    function escreve() {
        escrita.forceActiveFocus()
        escrita.cursorPosition = escrita.length
    }
    signal tocado()

    // As linhas crescendo e encolhendo (mod: AnimateContents, 51416-51435).
    MovimentoDasLinhas {
        id: movimento
        nivel: notas.nivel
        onSaiu: id => notas.dados.remove(id)
    }
    readonly property bool animando: movimento.animando
    function avancar(segundos) {
        movimento.avancar(segundos)
    }
    // Adiciona ou salva; a nova cresce no topo (mod: Add, 51526).
    function adiciona() {
        const antes = new Set(dados.notes.map(n => n.id))
        dados.commit()
        const nova = dados.notes.find(n => !antes.has(n.id))
        if (nova)
            movimento.chega(nova.id)
    }

    implicitWidth: 440 - 2 * 16
    implicitHeight: coluna.height

    // Gurim OS: textos secundários nunca abaixo de 0,75, para ler com nitidez.
    function tom(a) { return Qt.rgba(cor.r, cor.g, cor.b, a >= 0.4 ? Math.max(a, 0.75) : a) }
    readonly property bool vazia: dados.draft.trim().length === 0
    readonly property bool editando: dados.editing !== 0
    // A anotação copiada mostra o visto por um momento (mod: m_copiedAt, 51418).
    property double copiada: 0
    Timer {
        id: vistoDaCopia
        interval: 1400
        onTriggered: notas.copiada = 0
    }

    // [texto, cursor] de NotesModel.toggleTopic e newLine, na caixa.
    function aplica(r) {
        escrita.text = r[0]
        escrita.cursorPosition = r[1]
    }

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    component Rotulo: Text {
        color: notas.cor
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
        property bool principal: false
        property bool apagado: false
        signal clicado()
        height: 32
        radius: Gurim.raio(8, width, height)
        color: principal ? notas.destaque : notas.tom(toque.containsMouse ? 0.16 : 0.1)
        opacity: apagado ? 0.5 : 1
        Accessible.role: Accessible.Button
        Accessible.name: texto
        Accessible.onPressAction: botao.clicado()
        Rotulo {
            anchors.centerIn: parent
            text: botao.texto
            color: botao.principal ? Gurim.sobre(notas.destaque) : notas.cor
            font.weight: Font.DemiBold
        }
        MouseArea {
            id: toque
            anchors.fill: parent
            hoverEnabled: true
            onClicked: {
                notas.tocado()
                botao.clicado()
            }
        }
    }

    // Um botão de ícone (mod: DrawIconButton), claro sob o mouse.
    component BotaoDeIcone: Rectangle {
        LuzDoCartao {}
        id: botao
        property string icone
        property string nome
        property real alfa: 0.5
        signal clicado()
        width: 28
        height: 28
        radius: Gurim.raio(8, width, height)
        color: notas.tom(toque.containsMouse ? 0.12 : 0)
        Accessible.role: Accessible.Button
        Accessible.name: nome
        Accessible.onPressAction: botao.clicado()
        Icone {
            anchors.centerIn: parent
            nome: botao.icone
            cor: notas.tom(toque.containsMouse ? 0.95 : botao.alfa)
            tamanho: 14
        }
        MouseArea {
            id: toque
            anchors.fill: parent
            hoverEnabled: true
            onClicked: {
                notas.tocado()
                botao.clicado()
            }
        }
    }

    Column {
        id: coluna
        width: notas.width

        // A anotação amarela, o título e quantas há; à direita, Tópicos (mod 51750-51782).
        Item {
            width: parent.width
            height: 32
            Icone {
                anchors.verticalCenter: parent.verticalCenter
                nome: "notes"
                cor: Qt.rgba(1, 0.8, 0.25, 1)
                tamanho: 18
            }
            Rotulo {
                objectName: "tituloDasAnotacoes"
                x: 26
                width: topicos.x - x - 8
                height: parent.height
                text: qsTr("Anotações") + (notas.dados.notes.length > 0 ? "  ·  " + notas.dados.notes.length : "")
                color: notas.tom(0.95)
                font.pixelSize: 15
                font.weight: Font.DemiBold
            }
            // A linha do cursor ganha (ou perde) o "• "; Enter continua com eles.
            Rectangle {
                LuzDoCartao {}
                id: topicos
                objectName: "topicos"
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                height: 28
                width: 28 + rotuloDosTopicos.implicitWidth + 12
                radius: height / 2
                color: notas.tom(toqueNosTopicos.containsMouse ? 0.16 : 0.08)
                Accessible.role: Accessible.Button
                Accessible.name: rotuloDosTopicos.text
                Accessible.onPressAction: notas.aplica(notas.dados.toggleTopic(escrita.text, escrita.cursorPosition))
                Icone {
                    x: 6
                    anchors.verticalCenter: parent.verticalCenter
                    nome: "bulleted-list"
                    cor: notas.tom(0.9)
                    tamanho: 15
                }
                Rotulo {
                    id: rotuloDosTopicos
                    x: 28
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTr("Tópicos")
                    color: notas.tom(0.9)
                    font.pixelSize: 12
                }
                MouseArea {
                    id: toqueNosTopicos
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        notas.tocado()
                        notas.aplica(notas.dados.toggleTopic(escrita.text, escrita.cursorPosition))
                        escrita.forceActiveFocus()
                    }
                }
            }
        }

        // A caixa: cresce com o texto, de 112 até quase metade do painel, e rola dali (mod 51569-51582).
        Rectangle {
            LuzDoCartao {}
            id: caixa
            width: parent.width
            height: Math.max(112, Math.min(escrita.contentHeight + 16 + 18,
                                           Math.max(112, Math.min(notas.alturaMaxima * 0.45, notas.alturaMaxima - 214))))
            radius: Gurim.raio(8, width, height)
            color: notas.tom(0.07)
            border.width: 1
            border.color: escrita.activeFocus ? notas.destaque : notas.tom(0.1)
            Rotulo {
                x: 10
                y: 8
                text: qsTr("Escreva sua anotação aqui…")
                color: notas.tom(0.45)
                verticalAlignment: Text.AlignTop
                visible: escrita.text.length === 0
            }
            Flickable {
                id: rolagemDaCaixa
                anchors.fill: parent
                anchors.margins: 8
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                clip: true
                contentHeight: escrita.contentHeight
                boundsBehavior: Flickable.StopAtBounds
                interactive: false
                function segue(r) {
                    if (r.y < contentY)
                        contentY = r.y
                    else if (r.y + r.height > contentY + height)
                        contentY = r.y + r.height - height
                }
                TextEdit {
                    id: escrita
                    objectName: "caixaDaAnotacao"
                    width: rolagemDaCaixa.width
                    wrapMode: TextEdit.Wrap
                    color: notas.cor
                    selectionColor: notas.destaque
                    selectByMouse: true
                    font.family: inter.font.family
                    font.pixelSize: 13
                    Accessible.role: Accessible.EditableText
                    Accessible.name: qsTr("Escreva sua anotação aqui…")
                    Component.onCompleted: {
                        text = notas.dados.draft
                        cursorPosition = length
                    }
                    // Passando de 2000, a caixa volta ao que o modelo guardou.
                    onTextChanged: {
                        if (text === notas.dados.draft)
                            return
                        notas.dados.draft = text
                        if (text !== notas.dados.draft) {
                            const cursor = cursorPosition
                            text = notas.dados.draft
                            cursorPosition = Math.min(cursor, length)
                        }
                    }
                    onCursorRectangleChanged: rolagemDaCaixa.segue(cursorRectangle)
                    // Ctrl+Enter adiciona (ou salva); Enter quebra a linha, seguindo os tópicos (mod 51381).
                    function enter(event) {
                        if (event.modifiers & Qt.ControlModifier)
                            notas.adiciona()
                        else if (selectedText.length > 0)
                            event.accepted = false
                        else
                            notas.aplica(notas.dados.newLine(text, cursorPosition))
                    }
                    Keys.onReturnPressed: event => enter(event)
                    Keys.onEnterPressed: event => enter(event)
                    // Editando, Esc só larga a edição (mod 51372); senão, chega à superfície e fecha.
                    Keys.onEscapePressed: event => {
                        event.accepted = notas.editando
                        if (notas.editando)
                            notas.dados.stopEditing()
                    }
                }
                MouseArea {
                    width: rolagemDaCaixa.width
                    height: Math.max(rolagemDaCaixa.height, escrita.contentHeight)
                    cursorShape: Qt.IBeamCursor
                    onPressed: mouse => {
                        notas.tocado()
                        escrita.forceActiveFocus()
                        mouse.accepted = false
                    }
                }
                WheelHandler {
                    onWheel: roda => rolagemDaCaixa.contentY = Math.max(0, Math.min(rolagemDaCaixa.contentY - roda.angleDelta.y / 120 * 18,
                                                                                        rolagemDaCaixa.contentHeight - rolagemDaCaixa.height))
                }
            }
            // O rascunho mudou por fora (a anotação aberta para editar, salva ou largada): na
            // caixa, com o cursor no fim (mod 51348).
            Connections {
                target: notas.dados
                function onDraftChanged() {
                    if (escrita.text !== notas.dados.draft) {
                        escrita.text = notas.dados.draft
                        escrita.cursorPosition = escrita.length
                    }
                }
            }
        }

        // Quantos caracteres, de 2000: âmbar perto, vermelho no limite (mod 51786).
        Rotulo {
            objectName: "contagemDaAnotacao"
            width: parent.width - 4
            height: 22
            horizontalAlignment: Text.AlignRight
            font.pixelSize: 11
            text: escrita.length + " / " + notas.dados.maxLength
            color: escrita.length >= notas.dados.maxLength ? Gurim.legivel(Qt.rgba(1, 0.4, 0.35, 1))
                 : escrita.length > notas.dados.maxLength * 0.9 ? Gurim.legivel(Qt.rgba(1, 0.75, 0.3, 1)) : notas.tom(0.4)
        }

        Item {
            width: parent.width
            height: 32 + 8
            BotaoDeTexto {
                objectName: "adicionarAnotacao"
                visible: !notas.editando
                width: parent.width
                texto: qsTr("Adicionar anotação  (Ctrl+Enter)")
                principal: !notas.vazia
                onClicado: notas.adiciona()
            }
            BotaoDeTexto {
                objectName: "cancelarAnotacao"
                visible: notas.editando
                width: Math.floor((parent.width - 8) / 2)
                texto: qsTr("Cancelar")
                onClicado: notas.dados.stopEditing()
            }
            BotaoDeTexto {
                objectName: "salvarAnotacao"
                visible: notas.editando
                x: parent.width - width
                width: Math.floor((parent.width - 8) / 2)
                texto: qsTr("Salvar")
                principal: true
                apagado: notas.vazia
                onClicado: notas.adiciona()
            }
        }

        Rotulo {
            objectName: "semAnotacoes"
            visible: notas.dados.notes.length === 0
            width: parent.width
            height: 40
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Nenhuma anotação ainda")
            color: notas.tom(0.4)
        }

        // As anotações, rolando quando são muitas (mod 51599-51653).
        Flickable {
            id: lista
            visible: notas.dados.notes.length > 0
            width: parent.width
            height: visible ? Math.min(contentHeight, Math.max(80, notas.alturaMaxima - y)) : 0
            contentHeight: Math.max(0, linhas.height - 6)
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            Column {
                id: linhas
                width: lista.width
                Repeater {
                    model: notas.dados.notes
                    // A linha e o espaço depois dela, os dois vezes a sala (mod 51623-51642).
                    delegate: Item {
                        id: vaga
                        required property var modelData
                        required property int index
                        readonly property real sala: movimento.sala(modelData.id)
                        width: linhas.width
                        height: (linha.alta + 6) * sala
                        Rectangle {
                            LuzDoCartao {}
                            id: linha
                            readonly property var modelData: vaga.modelData
                            readonly property int index: vaga.index
                            readonly property bool editada: notas.dados.editing === modelData.id
                            readonly property bool saindo: movimento.saindo(modelData.id)
                            objectName: "anotacao" + index
                            width: linhas.width
                            // Tão alta quanto as primeiras linhas (mod 51624).
                            readonly property real alta: Math.max(30 + 18 * Math.max(1, textoDaLinha.lineCount), 28 * 2 + 10)
                            height: alta * vaga.sala
                            visible: vaga.sala >= 0.02
                            clip: vaga.sala < 0.999
                            opacity: vaga.sala
                            radius: Gurim.raio(10, width, height)
                            color: notas.tom((editada ? 0.12 : 0.06) + (sobre.hovered && !saindo ? 0.05 : 0))
                            border.width: editada ? 1.5 : 0
                            border.color: Qt.alpha(notas.destaque, 0.8)
                            HoverHandler {
                                id: sobre
                            }
                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    notas.tocado()
                                    if (linha.saindo) // mod 51346
                                        return
                                    notas.dados.edit(linha.modelData.id)
                                    escrita.forceActiveFocus()
                                }
                            }
                            BotaoDeIcone {
                                objectName: "editarAnotacao" + linha.index
                                x: 4
                                y: 19 - height / 2
                                icone: "edit"
                                nome: qsTr("Editar")
                                alfa: 0.7
                                onClicado: {
                                    if (linha.saindo)
                                        return
                                    notas.dados.edit(linha.modelData.id)
                                    escrita.forceActiveFocus()
                                }
                            }
                            // Quando foi escrita, e as primeiras linhas como escritas, com "…" se há mais.
                            Rotulo {
                                x: 38
                                y: 8
                                width: copiar.x - 4 - x
                                height: 16
                                text: linha.modelData.when
                                color: notas.tom(0.45)
                                font.pixelSize: 11
                            }
                            Rotulo {
                                id: textoDaLinha
                                objectName: "textoDaAnotacao" + linha.index
                                x: 38
                                y: 25
                                width: copiar.x - 4 - x
                                text: linha.modelData.text
                                color: notas.tom(0.92)
                                verticalAlignment: Text.AlignTop
                                wrapMode: Text.Wrap
                                maximumLineCount: 3 // mod: kNoteLinesShown (51277)
                                lineHeightMode: Text.FixedHeight
                                lineHeight: 18
                            }
                            BotaoDeIcone {
                                id: copiar
                                objectName: "copiarAnotacao" + linha.index
                                x: parent.width - width - 4
                                y: 3
                                readonly property bool copiada: notas.copiada === linha.modelData.id
                                icone: copiada ? "check" : "copy"
                                nome: qsTr("Copiar")
                                alfa: copiada ? 0.95 : 0.5
                                onClicado: {
                                    notas.dados.copy(linha.modelData.id)
                                    notas.copiada = linha.modelData.id
                                    vistoDaCopia.restart()
                                }
                            }
                            BotaoDeIcone {
                                objectName: "apagarAnotacao" + linha.index
                                x: copiar.x
                                y: 3 + 28
                                icone: "close"
                                nome: qsTr("Apagar")
                                alfa: 0.35
                                // Encolhe e só então sai (mod 51336-51341).
                                onClicado: {
                                    if (notas.dados.editing === linha.modelData.id)
                                        notas.dados.stopEditing()
                                    movimento.sai(linha.modelData.id)
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
