// O painel da prateleira (mod: ShelfPanel, 67976-68575): o título e "Limpar tudo"; os arquivos
// guardados, o mais novo primeiro, cada um com a miniatura (ou o ícone do tipo), o nome e a pasta;
// até 7 linhas, a roda rola uma linha a cada meio dente. Segurado e arrastado 6 px, o arquivo sai
// para o app onde for solto (copiado ou movido como escolhido para as pastas; a pergunta aparece
// embaixo); o clique o abre; o "x" da linha sob o mouse o tira. Vazia: o ícone e como usar.
// Medidas do mod (Layout, 68491-68543) a partir da margem de 12, que é a do painel aqui.
import QtQuick
import Ilha
import "gurim.js" as Gurim

Item {
    id: prateleira
    objectName: "painelDaPrateleira"

    // ShelfModel.
    required property QtObject dados
    property color cor: "white"
    property color destaque: "#0A85FF"
    // A altura que o painel pode ter, sem as margens (mod: MaxHeight).
    property real alturaMaxima: 500
    // O nível das animações (molas::Level).
    property int nivel: 0
    // Abrindo: do começo da lista (mod: OnOpen, 68039).
    property bool aberto: false
    onAbertoChanged: if (aberto) topo = 0
    signal tocado()

    // A linha e o "Limpar tudo" sob o mouse acendem e apagam com uma mola de 0,2 s (mod: Hover,
    // 30896); é decoração: das animações parciais em diante, na hora.
    property int luzesMexendo: 0
    readonly property bool animando: luzesMexendo > 0
    function avancar(segundos) {
        luzDoLimpar.advance(segundos)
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
    component Rotulo: Text {
        font.family: inter.font.family
        font.pixelSize: 11
        verticalAlignment: Text.AlignVCenter
        color: prateleira.tom(0.9)
    }

    readonly property int largura: 340 - 2 * 12
    readonly property int alturaDaLinha: 52
    readonly property int topoDaLista: 26 + 6
    // Quantas aparecem: até 7, as que cabem numa tela baixa, pelo menos uma (mod 68504-68507).
    readonly property int quantas: dados.count
    readonly property int mostradas: Math.min(quantas, 7, Math.max(1, Math.floor((alturaMaxima - topoDaLista) / alturaDaLinha)))
    property int topo: 0
    readonly property int topoMaximo: Math.max(0, quantas - mostradas)
    onTopoMaximoChanged: topo = Math.min(topo, topoMaximo)
    readonly property real fimDaLista: topoDaLista + mostradas * alturaDaLinha
    Connections {
        target: prateleira.dados
        // Arquivos acabados de soltar: do mais novo (mod: Refresh(true), 67987).
        function onAdded() { prateleira.topo = 0 }
        // O arrasto do sistema acabou: o soltar não volta a este painel.
        function onDraggingChanged() { if (!prateleira.dados.dragging) prateleira.segurado = "" }
    }

    implicitWidth: largura
    implicitHeight: quantas === 0 ? 112 : fimDaLista + (dados.asking ? 8 + 96 : 0)

    // O arquivo segurado (sai arrastado quando o mouse anda 6 px) e onde (mod 68558-68561).
    property string segurado: ""
    property point seguradoEm
    property int rodaGuardada: 0

    Rotulo {
        objectName: "tituloDaPrateleira"
        x: 4
        width: prateleira.largura - 4
        height: 26
        text: qsTr("Prateleira")
        color: prateleira.tom(0.95)
        font.pixelSize: 13
        font.weight: Font.DemiBold
    }

    // "Limpar tudo", só com algo nela (mod 68064-68074).
    Rectangle {
        LuzDoCartao {}
        objectName: "limparTudo"
        visible: prateleira.quantas > 0
        x: prateleira.largura - width
        y: 1
        width: 96
        height: 24
        radius: height / 2
        color: prateleira.tom(0.1 + 0.08 * luzDoLimpar.value)
        Mola {
            id: luzDoLimpar
            target: sobreOLimpar.containsMouse ? 1 : 0
            seconds: 0.2
            level: prateleira.nivel >= 1 ? 2 : 0
            readonly property bool mexendo: moving
            onMexendoChanged: prateleira.luzesMexendo += mexendo ? 1 : -1
        }
        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Limpar tudo")
        Accessible.onPressAction: prateleira.dados.clear()
        Rotulo {
            anchors.fill: parent
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Limpar tudo")
        }
        MouseArea {
            id: sobreOLimpar
            anchors.fill: parent
            hoverEnabled: true
            onClicked: {
                prateleira.tocado()
                prateleira.dados.clear()
            }
        }
    }

    // Vazia: o ícone e o que fazer (mod 68075-68087).
    // A frase quebra em duas linhas; no mod ela fica numa só e é cortada no fim.
    Icone {
        visible: prateleira.quantas === 0
        x: Math.round((prateleira.largura - width) / 2)
        y: prateleira.topoDaLista + (40 - height) / 2
        nome: "shelf"
        cor: prateleira.tom(0.35)
        tamanho: 26
    }
    Rotulo {
        objectName: "prateleiraVazia"
        visible: prateleira.quantas === 0
        x: 6
        y: prateleira.topoDaLista + 40 + 4
        width: prateleira.largura - 12
        height: 36
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        text: qsTr("Solte arquivos na pílula para guardá-los aqui, depois arraste para outro app")
        color: prateleira.tom(0.55)
    }

    // Os arquivos (mod: Draw, 68089-68158).
    Item {
        id: lista
        y: prateleira.topoDaLista
        width: prateleira.largura
        height: prateleira.mostradas * prateleira.alturaDaLinha
        clip: true
        Repeater {
            id: linhas
            model: prateleira.dados.files
            delegate: linha
        }
        // A roda: uma linha a cada meio dente (mod: OnWheel, 68316).
        WheelHandler {
            onWheel: e => {
                prateleira.rodaGuardada += e.angleDelta.y
                const passos = Math.trunc(prateleira.rodaGuardada / 60)
                prateleira.rodaGuardada -= passos * 60
                prateleira.topo = Math.max(0, Math.min(prateleira.topo - passos, prateleira.topoMaximo))
            }
        }
    }

    Component {
        id: linha
        Item {
            id: arquivo
            required property var modelData
            required property int index
            readonly property alias luz: luz
            // (Pelo HoverHandler da linha: o "x" por cima não a apaga.)
            readonly property bool acesa: sobreALinha.hovered
            objectName: "arquivo:" + modelData.name
            y: (index - prateleira.topo) * prateleira.alturaDaLinha
            visible: index >= prateleira.topo && index < prateleira.topo + prateleira.mostradas
            width: lista.width
            height: prateleira.alturaDaLinha
            Mola {
                id: luz
                target: arquivo.acesa ? 1 : 0
                seconds: 0.2
                level: prateleira.nivel >= 1 ? 2 : 0
            }
            readonly property bool mexendo: luz.moving
            onMexendoChanged: prateleira.luzesMexendo += mexendo ? 1 : -1
            Component.onDestruction: if (mexendo) prateleira.luzesMexendo--
            Accessible.role: Accessible.Button
            Accessible.name: modelData.name + ", " + modelData.folder
            Accessible.onPressAction: prateleira.dados.open(modelData.path)

            Rectangle {
                LuzDoCartao {}
                anchors.fill: parent
                visible: luz.value > 0.01
                radius: Gurim.raio(8, width, height)
                color: prateleira.tom(0.09 * luz.value)
            }
            // A miniatura nas suas proporções; o ícone no seu tamanho, sem esticar (mod 68116-68127).
            Item {
                x: 4
                y: 4
                width: prateleira.alturaDaLinha - 8
                height: width
                Image {
                    id: miniatura
                    objectName: "miniatura"
                    anchors.fill: parent
                    source: arquivo.modelData.thumb
                    sourceSize: Qt.size(Math.ceil(width * Screen.devicePixelRatio), Math.ceil(height * Screen.devicePixelRatio))
                    fillMode: Image.PreserveAspectFit
                    asynchronous: true
                    visible: status === Image.Ready
                }
                Image {
                    objectName: "iconeDoTipo"
                    anchors.centerIn: parent
                    visible: !miniatura.visible
                    width: 32
                    height: 32
                    sourceSize: Qt.size(Math.ceil(32 * Screen.devicePixelRatio), Math.ceil(32 * Screen.devicePixelRatio))
                    source: "image://app/" + encodeURIComponent(arquivo.modelData.icon)
                }
            }
            // O nome em cima e a pasta embaixo, cortados no fim sem reticências (mod 68021-68027).
            Rotulo {
                objectName: "nome"
                x: 58
                y: 4
                width: arquivo.width - (arquivo.acesa ? 34 : 10) - x
                height: arquivo.height / 2 - 4
                clip: true
                text: arquivo.modelData.name
                color: prateleira.tom(0.95)
                font.pixelSize: 12 // 12,5 no mod; o Qt só aceita px inteiros
            }
            Rotulo {
                objectName: "pasta"
                x: 58
                y: arquivo.height / 2
                width: arquivo.width - (arquivo.acesa ? 34 : 10) - x
                height: arquivo.height / 2 - 4
                clip: true
                text: arquivo.modelData.folder
                color: prateleira.tom(0.5)
            }
            HoverHandler {
                id: sobreALinha
            }
            MouseArea {
                id: sobre
                anchors.fill: parent
                onPressed: m => {
                    prateleira.tocado()
                    if (prateleira.dados.asking)
                        return
                    prateleira.segurado = arquivo.modelData.path
                    prateleira.seguradoEm = Qt.point(m.x, m.y)
                }
                // Segurado: sai arrastado quando o mouse anda 6 px (mod: OnMouseMove, 68222).
                onPositionChanged: m => {
                    if (prateleira.segurado !== arquivo.modelData.path)
                        return
                    if (Math.abs(m.x - prateleira.seguradoEm.x) < 6 && Math.abs(m.y - prateleira.seguradoEm.y) < 6)
                        return
                    prateleira.segurado = "*"
                    prateleira.dados.startDrag(arquivo.modelData.path)
                }
                // Um clique (não um arrasto) o abre (mod 68306-68311).
                onReleased: {
                    const era = prateleira.segurado
                    prateleira.segurado = ""
                    if (era === arquivo.modelData.path && containsMouse)
                        prateleira.dados.open(arquivo.modelData.path)
                }
                onCanceled: if (!prateleira.dados.dragging) prateleira.segurado = ""
            }
            // O "x" da linha sob o mouse tira o arquivo, vermelho com o mouse nele (mod 68149-68156).
            Item {
                objectName: "tirarDaPrateleira"
                visible: arquivo.acesa
                x: arquivo.width - 30
                width: 26
                height: arquivo.height
                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Tirar da prateleira")
                Accessible.onPressAction: prateleira.dados.remove(arquivo.modelData.path)
                Icone {
                    anchors.centerIn: parent
                    nome: "close"
                    cor: sobreOX.containsMouse ? Gurim.legivel(Qt.rgba(1, 0.36, 0.3, 1)) : prateleira.tom(0.55)
                    tamanho: 14
                }
                MouseArea {
                    id: sobreOX
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        prateleira.tocado()
                        prateleira.dados.remove(arquivo.modelData.path)
                    }
                }
            }
        }
    }

    // Copiados ou movidos? (mod: DrawAsk, 68165-68218), sob a lista; depois o arquivo é
    // arrastado de novo.
    Item {
        id: pergunta
        objectName: "perguntaDaPrateleira"
        visible: prateleira.dados.asking && prateleira.quantas > 0
        y: prateleira.fimDaLista + 8
        width: prateleira.largura
        height: 96
        Rectangle {
            LuzDoCartao {}
            anchors.fill: parent
            radius: Gurim.raio(10, width, height)
            color: prateleira.tom(0.06)
        }
        Rotulo {
            x: 10
            y: 6
            width: parent.width - 20
            height: 22
            text: qsTr("Arquivos arrastados para fora da ilha são:")
            font.pixelSize: 12 // 12,5 no mod; o Qt só aceita px inteiros
        }
        Repeater {
            model: 2
            delegate: Rectangle {
                id: botao
                required property int index
                objectName: index === 0 ? "copiados" : "movidos"
                readonly property real metade: (pergunta.width - 8) / 2
                x: index === 0 ? 8 : metade + 8
                y: 30
                width: metade - 8
                height: 30
                radius: height / 2
                color: sobreOBotao.containsMouse ? prateleira.destaque : prateleira.tom(0.12)
                Accessible.role: Accessible.Button
                Accessible.name: rotulo.text
                Accessible.onPressAction: prateleira.dados.answer(index + 1)
                Rotulo {
                    id: rotulo
                    anchors.fill: parent
                    horizontalAlignment: Text.AlignHCenter
                    text: botao.index === 0 ? qsTr("Copiados") : qsTr("Movidos")
                    color: sobreOBotao.containsMouse ? Gurim.sobre(prateleira.destaque) : prateleira.tom(0.9)
                }
                MouseArea {
                    id: sobreOBotao
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        prateleira.tocado()
                        prateleira.dados.answer(botao.index + 1)
                    }
                }
            }
        }
        Item {
            objectName: "lembrarDaPrateleira"
            y: 64
            width: parent.width
            height: 32
            Accessible.role: Accessible.CheckBox
            Accessible.checked: prateleira.dados.askRemember
            Accessible.name: rotuloDoLembrar.text
            Accessible.onPressAction: prateleira.dados.toggleRemember()
            Rectangle {
                x: 10
                anchors.verticalCenter: parent.verticalCenter
                width: 14
                height: 14
                radius: 3
                color: prateleira.dados.askRemember ? prateleira.destaque : "transparent"
                border.width: prateleira.dados.askRemember ? 0 : 1
                border.color: prateleira.tom(0.5)
                Icone {
                    anchors.centerIn: parent
                    visible: prateleira.dados.askRemember
                    nome: "check"
                    cor: "white"
                    tamanho: 10
                }
            }
            Rotulo {
                id: rotuloDoLembrar
                x: 32
                width: parent.width - x
                height: parent.height
                text: qsTr("Lembrar minha escolha (fica nas configurações da ilha)")
                color: prateleira.tom(sobreOLembrar.containsMouse ? 0.95 : 0.75)
            }
            MouseArea {
                id: sobreOLembrar
                anchors.fill: parent
                hoverEnabled: true
                onClicked: {
                    prateleira.tocado()
                    prateleira.dados.toggleRemember()
                }
            }
        }
    }
}
