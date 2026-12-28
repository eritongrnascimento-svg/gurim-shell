// O painel das tarefas (mod: TasksPanel, 51925-52629; 440 de largura, kTasksWidth 51919):
// "+  Nova tarefa" abre a caixa (Enter adiciona, Esc desiste), e com ela fechada a letra digitada
// a abre já com a letra (mod 52011); quantas estão em andamento, as em andamento e depois as
// últimas concluídas, apagadas. O círculo conclui uma (o visto enche e ela desliza para as
// concluídas) ou a traz de volta; editar e apagar aparecem sob o mouse. A linha nova cresce, a
// apagada encolhe, e as outras deslizam para o lugar (MovimentoDasLinhas).
import QtQuick
import "gurim.js" as Gurim

Item {
    id: tarefas

    // TasksModel.
    required property QtObject dados
    property color cor: "white"
    property color destaque: "#0A85FF"
    // A altura que o painel pode ter, sem as margens (mod: ListMaxHeight, 51235).
    property real alturaMaxima: 500
    // O nível das animações (molas::Level).
    property int nivel: 0
    // O painel abrindo: a caixa fecha e as linhas já estão no lugar (mod: OnOpen, 51933);
    // fechando, as que saíam saem de vez.
    property bool aberto: false
    onAbertoChanged: {
        if (aberto) {
            paraDeDigitar()
            movimento.largaAlturas()
            assenta()
        } else {
            movimento.termina()
        }
    }
    signal tocado()

    // Com a caixa fechada, uma letra abre "Nova tarefa" com ela (mod: OnChar, 52009-52017). As
    // teclas chegam aqui pela superfície dos painéis; Enter, Esc e os atalhos seguem para ela.
    Keys.onPressed: event => {
        if (digitando || event.text.length !== 1 || event.text < " " || event.text === "\u007f"
                || (event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier)))
            return
        comecaADigitar(0, event.text)
        event.accepted = true
    }

    // As linhas crescendo, encolhendo e deslizando (mod: AnimateContents, 52031-52075).
    MovimentoDasLinhas {
        id: movimento
        nivel: tarefas.nivel
        onSaiu: id => tarefas.dados.remove(id)
    }
    readonly property bool animando: movimento.animando
    function avancar(segundos) {
        movimento.avancar(segundos)
    }
    // Onde fica cada linha, o "Nada pendente" e "Concluídas", e a altura da lista (mod: Layout,
    // 52262-52319): cada linha ocupa (46 + 6) vezes a sua sala.
    readonly property var disposicao: {
        let y = 0
        const linhas = {}
        const poe = t => {
            const sala = movimento.sala(t.id)
            linhas[t.id] = { y: y, sala: sala }
            y += (46 + 6) * sala
        }
        const todas = dados.tasks
        todas.filter(t => !t.done).forEach(poe)
        const nada = y
        if (dados.inProgress === 0)
            y += 44
        let concluidas = y
        if (dados.completed > 0) {
            y += 4
            concluidas = y
            y += 28
            todas.filter(t => t.done).forEach(poe)
        }
        return { linhas: linhas, nada: nada, concluidas: concluidas, altura: Math.max(44, y) }
    }
    function assenta() {
        for (const id in disposicao.linhas)
            movimento.poe(id, disposicao.linhas[id].y)
        movimento.largaAlturas(disposicao.linhas)
    }
    onDisposicaoChanged: assenta()
    Component.onCompleted: assenta()

    implicitWidth: 440 - 2 * 16
    implicitHeight: coluna.height

    // Gurim OS: textos secundários nunca abaixo de 0,75, para ler com nitidez.
    function tom(a) { return Qt.rgba(cor.r, cor.g, cor.b, a >= 0.4 ? Math.max(a, 0.75) : a) }
    readonly property color verde: Qt.rgba(0.2, 0.78, 0.35, 1)

    // A caixa aberta, e a tarefa que ela edita (0 uma nova).
    property bool digitando: false
    property double editando: 0
    function comecaADigitar(id, titulo) {
        editando = id
        entrada.text = titulo
        digitando = true
        entrada.forceActiveFocus()
    }
    // O Qt deixa o foco num item que some: a caixa fechada o larga, e a superfície o recebe de
    // volta (o Esc seguinte fecha o painel; issue 52).
    function paraDeDigitar() {
        digitando = false
        editando = 0
        entrada.text = ""
        entrada.focus = false
    }
    function confirma() {
        if (editando !== 0) {
            dados.rename(editando, entrada.text)
        } else {
            // A nova cresce no topo (mod: Commit, 52233).
            const antes = new Set(dados.tasks.map(t => t.id))
            dados.add(entrada.text)
            const nova = dados.tasks.find(t => !antes.has(t.id))
            if (nova)
                movimento.chega(nova.id)
        }
        paraDeDigitar()
    }

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    component Rotulo: Text {
        color: tarefas.cor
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
        height: 30
        radius: Gurim.raio(8, width, height)
        color: principal ? tarefas.destaque : tarefas.tom(toque.containsMouse ? 0.16 : 0.1)
        opacity: apagado ? 0.5 : 1
        Accessible.role: Accessible.Button
        Accessible.name: texto
        Accessible.onPressAction: botao.clicado()
        Rotulo {
            anchors.centerIn: parent
            text: botao.texto
            color: botao.principal ? Gurim.sobre(tarefas.destaque) : tarefas.cor
            font.weight: Font.DemiBold
        }
        MouseArea {
            id: toque
            anchors.fill: parent
            hoverEnabled: true
            onClicked: {
                tarefas.tocado()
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
        signal clicado()
        width: 28
        height: 28
        radius: Gurim.raio(8, width, height)
        color: tarefas.tom(toque.containsMouse ? 0.12 : 0)
        Accessible.role: Accessible.Button
        Accessible.name: nome
        Accessible.onPressAction: botao.clicado()
        Icone {
            anchors.centerIn: parent
            nome: botao.icone
            cor: tarefas.tom(toque.containsMouse ? 0.95 : 0.6)
            tamanho: 14
        }
        MouseArea {
            id: toque
            anchors.fill: parent
            hoverEnabled: true
            onClicked: {
                tarefas.tocado()
                botao.clicado()
            }
        }
    }

    Column {
        id: coluna
        width: tarefas.width
        spacing: 8

        // "+  Nova tarefa" ("Editar tarefa" com uma aberta) e quantas faltam (mod 52393-52432).
        Item {
            width: parent.width
            height: 30
            Rectangle {
                LuzDoCartao {}
                id: nova
                objectName: "novaTarefa"
                width: 150
                height: parent.height
                radius: Gurim.raio(9, width, height)
                color: tarefas.tom(toqueNaNova.containsMouse ? 0.08 : 0)
                Accessible.role: Accessible.Button
                Accessible.name: rotuloDaNova.text
                Accessible.onPressAction: tarefas.comecaADigitar(0, "")
                Icone {
                    x: 6
                    anchors.verticalCenter: parent.verticalCenter
                    nome: tarefas.digitando && tarefas.editando !== 0 ? "edit" : "add"
                    cor: tarefas.tom(0.95)
                    tamanho: 16
                }
                Rotulo {
                    id: rotuloDaNova
                    x: 28
                    width: parent.width - x
                    height: parent.height
                    text: tarefas.digitando && tarefas.editando !== 0 ? qsTr("Editar tarefa") : qsTr("Nova tarefa")
                    color: tarefas.tom(0.95)
                    font.weight: Font.Bold
                }
                MouseArea {
                    id: toqueNaNova
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        tarefas.tocado()
                        tarefas.comecaADigitar(0, "")
                    }
                }
            }
            Rotulo {
                objectName: "tarefasEmAndamento"
                anchors.left: nova.right
                anchors.right: parent.right
                anchors.rightMargin: 4
                height: parent.height
                horizontalAlignment: Text.AlignRight
                font.pixelSize: 11
                text: qsTr("%1 em andamento").arg(tarefas.dados.inProgress)
                color: Qt.rgba(0.3, 0.85, 0.75, 1)
            }
        }

        // A caixa, Cancelar e Adicionar (ou Salvar) (mod 52250-52261 e 52433-52446).
        Rectangle {
            LuzDoCartao {}
            visible: tarefas.digitando
            width: parent.width
            height: 36
            radius: Gurim.raio(8, width, height)
            color: tarefas.tom(0.07)
            border.width: 1
            border.color: entrada.activeFocus ? tarefas.destaque : tarefas.tom(0.1)
            Rotulo {
                anchors.fill: entrada
                text: tarefas.editando !== 0 ? qsTr("Tarefa") : qsTr("O que precisa ser feito?")
                color: tarefas.tom(0.45)
                visible: entrada.text.length === 0
            }
            TextInput {
                id: entrada
                objectName: "caixaDaTarefa"
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                verticalAlignment: TextInput.AlignVCenter
                clip: true
                color: tarefas.cor
                selectionColor: tarefas.destaque
                selectByMouse: true
                font.family: inter.font.family
                font.pixelSize: 13
                maximumLength: tarefas.dados.maxLength
                Accessible.role: Accessible.EditableText
                Accessible.name: qsTr("O que precisa ser feito?")
                onAccepted: tarefas.confirma()
                Keys.onEscapePressed: tarefas.paraDeDigitar()
            }
            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.IBeamCursor
                onPressed: mouse => {
                    tarefas.tocado()
                    entrada.forceActiveFocus()
                    mouse.accepted = false
                }
            }
        }
        Item {
            visible: tarefas.digitando
            width: parent.width
            height: 30
            BotaoDeTexto {
                objectName: "cancelarTarefa"
                width: Math.floor((parent.width - 8) / 2)
                texto: qsTr("Cancelar")
                onClicado: tarefas.paraDeDigitar()
            }
            BotaoDeTexto {
                objectName: "adicionarTarefa"
                x: parent.width - width
                width: Math.floor((parent.width - 8) / 2)
                texto: tarefas.editando !== 0 ? qsTr("Salvar  (Enter)") : qsTr("Adicionar  (Enter)")
                principal: true
                apagado: entrada.text.trim().length === 0
                onClicado: tarefas.confirma()
            }
        }

        // As tarefas, rolando quando são muitas (mod 52262-52326).
        Flickable {
            id: lista
            width: parent.width
            height: Math.min(contentHeight, Math.max(80, tarefas.alturaMaxima - y))
            contentHeight: linhas.height
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            Item {
                id: linhas
                width: lista.width
                height: tarefas.disposicao.altura
                Repeater {
                    model: tarefas.dados.tasks
                    delegate: linha
                }
                // Nada em andamento (mod 52451).
                Rotulo {
                    objectName: "nadaPendente"
                    visible: tarefas.dados.inProgress === 0
                    y: tarefas.disposicao.nada
                    width: parent.width
                    height: 44
                    horizontalAlignment: Text.AlignHCenter
                    text: tarefas.dados.completed > 0 ? qsTr("Tudo feito") : qsTr("Nada pendente")
                    color: tarefas.tom(0.4)
                }
                // "Concluídas  ·  N", sobre as últimas feitas (mod 52460).
                Rotulo {
                    objectName: "concluidas"
                    visible: tarefas.dados.completed > 0
                    x: 4
                    y: tarefas.disposicao.concluidas
                    width: parent.width - 8
                    height: 26
                    text: qsTr("Concluídas") + "  ·  " + tarefas.dados.completed
                    color: tarefas.tom(0.45)
                    font.pixelSize: 11
                    Rectangle {
                        anchors.bottom: parent.bottom
                        width: parent.width
                        height: 1
                        color: tarefas.tom(0.08)
                    }
                }
            }
        }
    }

    // Uma tarefa: o círculo, o título (riscado se feita) e, sob o mouse, a data, editar e apagar
    // (mod 52478-52626). As concluídas apagadas.
    Component {
        id: linha
        Rectangle {
            LuzDoCartao {}
            id: tarefa
            required property var modelData
            readonly property double tarefaId: modelData.id
            readonly property bool editada: tarefas.digitando && tarefas.editando === tarefaId
            // Marcada e ainda no lugar: o visto enche em 0,28 s (mod: kTaskCheckSeconds, 51921);
            // o modelo a faz descer.
            readonly property real cheio: modelData.done ? 1 : enchendo
            property real enchendo: tarefas.dados.completing.indexOf(tarefaId) >= 0 ? 1 : 0
            Behavior on enchendo {
                NumberAnimation {
                    duration: 280
                    easing.type: Easing.InOutCubic
                }
            }
            objectName: "tarefa:" + modelData.title
            // A sala (crescendo ao chegar, encolhendo ao sair) e a altura, deslizando (mod 52499-52505).
            readonly property var lugar: tarefas.disposicao.linhas[tarefaId]
            readonly property real sala: lugar ? lugar.sala : 1
            readonly property bool saindo: movimento.saindo(tarefaId)
            readonly property bool sobMouse: sobre.hovered && !saindo
            y: movimento.altura(tarefaId, lugar ? lugar.y : 0)
            width: linhas.width
            height: 46 * sala
            visible: sala >= 0.02
            clip: sala < 0.999
            radius: Gurim.raio(10, width, height)
            opacity: sala * (modelData.done ? 0.55 : 1)
            color: tarefas.tom(editada ? 0.12 : 0.05 + (sobMouse ? 0.05 : 0))
            border.width: 1
            border.color: tarefas.tom(0.09)
            HoverHandler {
                id: sobre
            }
            // O círculo conclui ou traz de volta; clicado de novo antes de descer, ela fica.
            Item {
                id: circulo
                objectName: "marcar"
                x: 8
                width: 28
                height: 28
                anchors.verticalCenter: parent.verticalCenter
                Accessible.role: Accessible.CheckBox
                Accessible.name: tarefa.modelData.title
                Accessible.checked: tarefa.modelData.done
                Accessible.onPressAction: marca()
                function marca() {
                    tarefas.tocado()
                    if (tarefa.saindo) // mod: Toggle, 52167
                        return
                    tarefas.dados.check(tarefa.tarefaId)
                }
                Rectangle {
                    anchors.centerIn: parent
                    width: 17
                    height: 17
                    radius: width / 2
                    color: "transparent"
                    border.width: 1.5
                    border.color: tarefas.tom(toqueNoCirculo.containsMouse ? 0.95 : 0.6)
                }
                Rectangle {
                    anchors.centerIn: parent
                    // Um pouco maior enquanto enche, e de volta.
                    readonly property real pulo: 1 + 0.25 * Math.sin(tarefa.cheio * Math.PI)
                    width: 17 * tarefa.cheio * pulo
                    height: width
                    radius: width / 2
                    color: tarefas.verde
                    visible: tarefa.cheio > 0.01
                    Icone {
                        anchors.centerIn: parent
                        nome: "check"
                        cor: Qt.rgba(1, 1, 1, tarefa.cheio)
                        tamanho: 11 * parent.pulo
                    }
                }
                MouseArea {
                    id: toqueNoCirculo
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: circulo.marca()
                    // Cada clique conta (mod: Toggle): dois rápidos marcam e desmarcam.
                    onDoubleClicked: circulo.marca()
                }
            }
            Rotulo {
                objectName: "tituloDaTarefa"
                x: circulo.x + circulo.width + 8
                width: (tarefa.sobMouse ? editar.x - 4 : parent.width - 10) - x
                height: tarefa.sobMouse ? 28 : parent.height
                text: tarefa.modelData.title
                color: tarefas.tom(tarefa.cheio > 0.01 ? 0.95 - 0.4 * tarefa.cheio : 0.95)
                font.strikeout: tarefa.cheio > 0.01
            }
            Rotulo {
                visible: tarefa.sobMouse
                x: circulo.x + circulo.width + 8
                y: 25
                width: editar.x - 4 - x
                height: 18
                text: tarefa.modelData.when
                color: tarefas.tom(0.45)
                font.pixelSize: 11
            }
            BotaoDeIcone {
                id: editar
                objectName: "editarTarefa"
                visible: tarefa.sobMouse
                x: apagar.x - 4 - width
                anchors.verticalCenter: parent.verticalCenter
                icone: "edit"
                nome: qsTr("Editar")
                onClicado: tarefas.comecaADigitar(tarefa.tarefaId, tarefa.modelData.title)
            }
            BotaoDeIcone {
                id: apagar
                objectName: "apagarTarefa"
                visible: tarefa.sobMouse
                x: parent.width - 8 - width
                anchors.verticalCenter: parent.verticalCenter
                icone: "recycle-bin"
                nome: qsTr("Apagar")
                // Encolhe e só então sai; marcada, já não desce (mod 51983-51990).
                onClicado: {
                    if (tarefa.saindo)
                        return
                    if (tarefas.dados.completing.indexOf(tarefa.tarefaId) >= 0)
                        tarefas.dados.check(tarefa.tarefaId)
                    movimento.sai(tarefa.tarefaId)
                }
            }
        }
    }
}
