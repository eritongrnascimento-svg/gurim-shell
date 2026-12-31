// O painel das áreas de trabalho virtuais (mod: DesktopsPanel, 65918-66231): cada área numa linha
// (a atual com o destaque; o clique vai a ela; sob o mouse, o lápis renomeia e o "x" fecha), uma
// linha, "Nova área de trabalho" e "Visão de tarefas". Renomear digita o nome na própria linha:
// Enter salva, Esc cancela (sem fechar a lista), e um clique fora da caixa termina sem salvar (e
// nada mais). Medidas do mod (Layout, 66152-66170): linha de 36, 7 a mais antes de "Nova área de
// trabalho", a partir da margem de 8, que é a do painel aqui (largura 260 menos as duas margens).
import QtQuick
import Ilha
import "gurim.js" as Gurim

Item {
    id: areas
    objectName: "painelDasAreasDeTrabalho"

    // DesktopsModel.
    required property QtObject dados
    property color cor: "white"
    property color destaque: "#0A85FF"
    // O nível das animações (molas::Level).
    property int nivel: 0
    signal tocado()

    // Gurim OS: textos secundários nunca abaixo de 0,75, para ler com nitidez.
    function tom(a) { return Qt.rgba(cor.r, cor.g, cor.b, a >= 0.4 ? Math.max(a, 0.75) : a) }
    function destaqueEm(a) { return Qt.rgba(destaque.r, destaque.g, destaque.b, a) }

    // O que está sob o mouse acende e apaga com uma mola de 0,2 s (mod: Hover, 30896); é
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
    component Luz: Mola {
        seconds: 0.2
        level: areas.nivel >= 1 ? 2 : 0
        readonly property bool mexendo: moving
        onMexendoChanged: areas.luzesMexendo += mexendo ? 1 : -1
        Component.onDestruction: if (mexendo) areas.luzesMexendo--
    }

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    readonly property int largura: 244
    readonly property int alturaDaLinha: 36
    // O vão antes de "Nova área de trabalho" (mod: 66166).
    readonly property int vao: 7
    readonly property var itens: dados.rows
    readonly property int quantas: itens.length
    function topo(i) { return i * alturaDaLinha + (i >= quantas ? vao : 0) }

    implicitWidth: largura
    implicitHeight: (quantas + 2) * alturaDaLinha + vao

    // Renomeando: a linha e o ID da área (a que se renomeia mesmo se as linhas mudam).
    property int renomeando: -1
    property string renomeandoId: ""
    function comecar(i) {
        if (i < 0 || i >= quantas)
            return
        renomeando = i
        renomeandoId = itens[i].id
        entrada.text = itens[i].name
        entrada.forceActiveFocus()
        entrada.selectAll()
    }
    function parar() {
        renomeando = -1
        renomeandoId = ""
        entrada.text = ""
    }
    // Enter (mod: SaveName, 66121).
    function salvar() {
        let i = -1
        for (let k = 0; k < quantas; ++k)
            if (itens[k].id === renomeandoId)
                i = k
        const digitado = entrada.text
        parar()
        if (i >= 0)
            dados.rename(i, digitado)
    }
    // Mudou com a lista aberta: a linha segue a área renomeada, e para se ela se foi (mod: 66037).
    Connections {
        target: areas.dados
        function onChanged() {
            if (areas.renomeando < 0)
                return
            let i = -1
            for (let k = 0; k < areas.dados.rows.length; ++k)
                if (areas.dados.rows[k].id === areas.renomeandoId)
                    i = k
            if (i < 0)
                areas.parar()
            else
                areas.renomeando = i
        }
    }

    Repeater {
        id: linhas
        // Uma linha por posição (as áreas e as duas de baixo), que lê a sua dos dados: a lista
        // nova a cada mudança não recria as linhas, e o que acende sob o mouse não recomeça.
        model: areas.quantas + 2
        delegate: Item {
            id: linha
            required property int index
            readonly property alias luz: luz
            readonly property bool dasAreas: index < areas.quantas
            readonly property var dela: dasAreas ? areas.itens[index] : null
            readonly property bool atual: dasAreas && dela.current
            readonly property bool nova: index === areas.quantas
            readonly property bool sobOMouse: area.containsMouse
            // Onde o mouse está na linha (mod: PencilRect e RemoveRect, 66088 e 66235).
            property bool sobOX: false
            property bool sobOLapis: false
            readonly property bool renomeandoEla: areas.renomeando === index
            readonly property bool comLapis: sobOMouse && dasAreas && areas.dados.canRename && !renomeandoEla
            readonly property bool comX: sobOMouse && dasAreas && areas.dados.canRemove && !renomeandoEla
            objectName: dasAreas ? "area:" + dela.text : nova ? "areaNova" : "visaoDeTarefas"
            y: areas.topo(index)
            width: areas.largura
            height: areas.alturaDaLinha

            Luz {
                id: luz
                target: linha.sobOMouse ? 1 : 0
            }

            Rectangle {
                LuzDoCartao {}
                anchors.fill: parent
                radius: Gurim.raio(8, width, height)
                color: linha.atual ? areas.destaqueEm(0.18 + 0.08 * luz.value) : areas.tom(0.09 * luz.value)
                visible: linha.atual || luz.value > 0.01
            }
            Item {
                width: 36
                height: parent.height
                Icone {
                    anchors.centerIn: parent
                    // O mod: 0xE7F4 nas áreas, 0xE710 em "Nova" e 0xE7C4 na visão de tarefas (66252).
                    nome: linha.dasAreas ? "desktop" : linha.nova ? "add" : "desktops"
                    cor: linha.atual ? Gurim.legivel(areas.destaque) : areas.tom(0.8)
                    tamanho: 14
                }
            }
            Text {
                visible: !linha.renomeandoEla
                x: 36
                width: parent.width - 36 - (linha.comLapis && linha.comX ? 62 : 32)
                height: parent.height
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
                text: linha.dasAreas ? linha.dela.text : linha.nova ? qsTr("Nova área de trabalho") : qsTr("Visão de tarefas")
                color: areas.tom(0.92)
                font.family: inter.font.family
                font.pixelSize: 13
            }
            // O "x" que fecha a área (mod: 66275) e o lápis ao lado dele (66284).
            Item {
                visible: linha.comX
                x: parent.width - 30
                width: 30
                height: parent.height
                Icone {
                    anchors.centerIn: parent
                    nome: "close"
                    cor: linha.sobOX ? Gurim.legivel(Qt.rgba(1, 0.36, 0.3, 1)) : areas.tom(0.55)
                    tamanho: 14
                }
            }
            Item {
                visible: linha.comLapis
                x: parent.width - (areas.dados.canRemove ? 60 : 30)
                width: 30
                height: parent.height
                Icone {
                    anchors.centerIn: parent
                    nome: "edit"
                    cor: linha.sobOLapis ? areas.tom(0.95) : areas.tom(0.55)
                    tamanho: 14
                }
            }

            MouseArea {
                id: area
                anchors.fill: parent
                hoverEnabled: true
                function sobOLapisEm(x) {
                    const de = linha.width - (areas.dados.canRemove ? 60 : 30)
                    return linha.dasAreas && areas.dados.canRename && linha.index !== areas.renomeando && x >= de && x < de + 30
                }
                function sobOXEm(x) {
                    return linha.dasAreas && areas.dados.canRemove && x >= linha.width - 30
                }
                onPositionChanged: mouse => {
                    linha.sobOX = sobOXEm(mouse.x)
                    linha.sobOLapis = sobOLapisEm(mouse.x)
                }
                onExited: {
                    linha.sobOX = false
                    linha.sobOLapis = false
                }
                onClicked: mouse => {
                    areas.tocado()
                    const lapis = sobOLapisEm(mouse.x)
                    // Renomeando: o clique na caixa foi do cursor; em outro lugar, termina sem salvar (no
                    // lápis de outra, segue nela) e não faz mais nada (mod: OnMouseUp, 65983-65996).
                    if (areas.renomeando >= 0) {
                        if (linha.renomeandoEla && mouse.x >= 36 && mouse.x < linha.width - 8)
                            return
                        areas.parar()
                        if (lapis)
                            areas.comecar(linha.index)
                        return
                    }
                    if (lapis)
                        areas.comecar(linha.index)
                    else if (linha.dasAreas && sobOXEm(mouse.x))
                        areas.dados.remove(linha.index)
                    else if (linha.dasAreas)
                        areas.dados.activate(linha.index)
                    else if (linha.nova)
                        areas.dados.create()
                    else
                        areas.dados.showOverview()
                }
            }
        }
    }

    // O nome digitado na linha da área (mod: DrawTextBox, 66256; a caixa, Layout, 66168).
    Rectangle {
        LuzDoCartao {}
        id: caixa
        visible: areas.renomeando >= 0
        x: 36
        y: areas.renomeando >= 0 ? areas.topo(areas.renomeando) + 4 : 0
        width: areas.largura - 36 - 8
        height: areas.alturaDaLinha - 8
        radius: Gurim.raio(8, width, height)
        color: areas.tom(0.07)
        border.width: 1
        border.color: entrada.activeFocus ? areas.destaque : areas.tom(0.1)
        // A dica de uma vazia: o nome padrão dela (mod: 66257).
        Text {
            anchors.fill: entrada
            verticalAlignment: Text.AlignVCenter
            visible: entrada.text.length === 0 && areas.renomeando >= 0
            text: areas.renomeando >= 0 ? areas.dados.defaultName(areas.renomeando) : ""
            color: areas.tom(0.45)
            font.family: inter.font.family
            font.pixelSize: 13
        }
        TextInput {
            id: entrada
            objectName: "caixaDoNomeDaArea"
            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            verticalAlignment: TextInput.AlignVCenter
            clip: true
            color: areas.cor
            selectionColor: areas.destaque
            selectByMouse: true
            font.family: inter.font.family
            font.pixelSize: 13
            maximumLength: areas.dados.maxNameLength
            Accessible.role: Accessible.EditableText
            Accessible.name: qsTr("Nome da área de trabalho")
            onAccepted: areas.salvar()
            Keys.onEscapePressed: areas.parar()
        }
    }
}
