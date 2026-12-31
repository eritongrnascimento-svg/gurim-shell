// O painel do idioma do teclado (mod: KeyboardPanel, 64362-64567, e KeyboardEntry, 64300): cada layout
// numa linha de duas (o nome longo e, embaixo, o curto), o atual com o destaque e a marca; o clique
// troca para ele e fecha o painel; depois de uma linha, "Configurações de idioma". Medidas do mod
// (Layout, 64434-64451): linha de 46, 5 a mais antes da última, que tem 34, a partir da margem de 8
// que é a do painel aqui (largura 300 menos as duas margens).
import QtQuick
import Ilha
import "gurim.js" as Gurim

Item {
    id: teclado
    objectName: "painelDoIdiomaDoTeclado"

    // KeyboardModel.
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
        level: teclado.nivel >= 1 ? 2 : 0
        readonly property bool mexendo: moving
        onMexendoChanged: teclado.luzesMexendo += mexendo ? 1 : -1
        Component.onDestruction: if (mexendo) teclado.luzesMexendo--
    }

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    readonly property int largura: 284
    readonly property int alturaDaLinha: 46
    readonly property int alturaDasConfiguracoes: 34
    // O vão antes de "Configurações de idioma" (mod: 64446).
    readonly property int vao: 5
    readonly property var itens: dados.rows
    readonly property int quantas: itens.length
    function topo(i) { return i * alturaDaLinha + (i >= quantas ? vao : 0) }

    implicitWidth: largura
    implicitHeight: quantas * alturaDaLinha + vao + alturaDasConfiguracoes

    Repeater {
        id: linhas
        // Uma linha por posição (os layouts e a última), que lê a sua dos dados: a lista nova a
        // cada mudança não recria as linhas, e o que acende sob o mouse não recomeça.
        model: teclado.quantas + 1
        delegate: Item {
            id: linha
            required property int index
            readonly property alias luz: luz
            readonly property bool dosLayouts: index < teclado.quantas
            readonly property var dela: dosLayouts ? teclado.itens[index] : null
            readonly property bool atual: dosLayouts && dela.current
            readonly property bool sobOMouse: area.containsMouse
            objectName: dosLayouts ? "layout:" + dela.name : "configuracoesDeIdioma"
            y: teclado.topo(index)
            width: teclado.largura
            height: dosLayouts ? teclado.alturaDaLinha : teclado.alturaDasConfiguracoes

            Luz {
                id: luz
                target: linha.sobOMouse ? 1 : 0
            }

            Rectangle {
                LuzDoCartao {}
                anchors.fill: parent
                radius: Gurim.raio(8, width, height)
                color: linha.atual ? teclado.destaqueEm(0.18 + 0.08 * luz.value) : teclado.tom(0.09 * luz.value)
                visible: linha.atual || luz.value > 0.01
            }
            // O nome do idioma e, embaixo, o do layout (mod: 64496 e 64502); a marca à direita (64508).
            Text {
                visible: linha.dosLayouts
                x: 12
                y: 4
                width: parent.width - 12 - 28
                height: parent.height / 2 - 2
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
                text: linha.dosLayouts ? linha.dela.language : ""
                color: teclado.tom(0.95)
                font.family: inter.font.family
                font.pixelSize: 13
            }
            Text {
                visible: linha.dosLayouts
                x: 12
                y: parent.height / 2
                width: parent.width - 12 - 28
                height: parent.height / 2 - 4
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
                text: linha.dosLayouts ? linha.dela.name : ""
                color: teclado.tom(0.6)
                font.family: inter.font.family
                font.pixelSize: 11
            }
            Item {
                visible: linha.atual
                x: parent.width - 28
                width: 28
                height: parent.height
                Icone {
                    anchors.centerIn: parent
                    nome: "check"
                    cor: Gurim.legivel(teclado.destaque)
                    tamanho: 14
                }
            }
            // A última linha: a linha de cima, a engrenagem e o texto (mod: 64516-64540).
            Rectangle {
                visible: !linha.dosLayouts
                x: 12
                y: -3
                width: parent.width - 24
                height: 1
                color: teclado.tom(0.12)
            }
            Item {
                visible: !linha.dosLayouts
                x: 4
                width: 32
                height: parent.height
                Icone {
                    anchors.centerIn: parent
                    nome: "settings"
                    cor: teclado.tom(0.8)
                    tamanho: 14
                }
            }
            Text {
                visible: !linha.dosLayouts
                x: 40
                width: parent.width - 40
                height: parent.height
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
                text: qsTr("Configurações de idioma")
                color: teclado.tom(0.85)
                font.family: inter.font.family
                font.pixelSize: 13
            }

            MouseArea {
                id: area
                anchors.fill: parent
                hoverEnabled: true
                onClicked: {
                    teclado.tocado()
                    if (linha.dosLayouts)
                        teclado.dados.activate(linha.index)
                    else
                        teclado.dados.openSettings()
                }
            }
        }
    }
}
