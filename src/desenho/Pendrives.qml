// O painel dos pendrives (mod: DrivesPanel, 59867-60238): cada um numa linha, com o ícone, o nome
// (rótulo e dispositivo) e embaixo o espaço dele, ou como o ejetar foi; "Abrir" e "Ejetar" à direita.
// A linha toda abre o pendrive. O ejetado que já saiu fica um pouco dizendo que pode remover; sem
// nenhum, "Nenhum pendrive". Medidas do mod (Layout, 60049-60089) a partir da margem de 6, que é a
// do painel aqui (kDrivesWidth 330 menos as duas margens).
import QtQuick
import Ilha
import "gurim.js" as Gurim

Item {
    id: pendrives
    objectName: "painelDosPendrives"

    // DrivesModel.
    required property QtObject dados
    property color cor: "white"
    property color destaque: "#0A85FF"
    // O nível das animações (molas::Level).
    property int nivel: 0
    signal tocado()

    // O que se escreve sobre o destaque: branco, ou escuro sobre um claro (mod: AccentInk, 2921).
    readonly property color tinta: Gurim.sobre(destaque)
    // Gurim OS: textos secundários nunca abaixo de 0,75, para ler com nitidez.
    function tom(a) { return Qt.rgba(cor.r, cor.g, cor.b, a >= 0.4 ? Math.max(a, 0.75) : a) }
    // O destaque um pouco mais claro sob o mouse (mod: AccentLit, 2913).
    function destaqueAceso(a, luz) {
        return Qt.rgba(destaque.r + (1 - destaque.r) * 0.12 * luz, destaque.g + (1 - destaque.g) * 0.1 * luz, destaque.b, a)
    }
    // As cores de como o ejetar foi (mod 60145 e 60200).
    readonly property color verde: Gurim.legivel(Qt.rgba(0.2, 0.78, 0.35, 1))
    readonly property color laranja: Qt.rgba(1.0, 0.45, 0.3, 1)

    // O que está sob o mouse acende e apaga com uma mola de 0,2 s (mod: Hover, 30896); é
    // decoração: das animações parciais em diante, na hora.
    property int luzesMexendo: 0
    readonly property bool animando: luzesMexendo > 0
    function avancar(segundos) {
        for (let i = 0; i < linhas.count; ++i) {
            const l = linhas.itemAt(i)
            if (l) {
                l.luz.advance(segundos)
                l.luzAbrir.advance(segundos)
                l.luzEjetar.advance(segundos)
            }
        }
    }
    component Luz: Mola {
        seconds: 0.2
        level: pendrives.nivel >= 1 ? 2 : 0
        readonly property bool mexendo: moving
        onMexendoChanged: pendrives.luzesMexendo += mexendo ? 1 : -1
        Component.onDestruction: if (mexendo) pendrives.luzesMexendo--
    }

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }
    component Rotulo: Text {
        font.family: inter.font.family
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    readonly property int largura: 318
    readonly property int linhaComum: 44
    // Com como o ejetar foi sob o nome, a linha tem lugar para duas linhas dele (mod 60059).
    readonly property int linhaComEstado: 58
    readonly property var itens: dados.rows
    // O topo de cada linha, e o fim da última.
    function topo(i) {
        let y = 0
        for (let k = 0; k < i; ++k)
            y += altura(itens[k])
        return y
    }
    function altura(linha) { return linha.state !== "" ? linhaComEstado : linhaComum }

    implicitWidth: largura
    implicitHeight: itens.length === 0 ? linhaComum : topo(itens.length)

    Repeater {
        id: linhas
        // Uma linha por posição, que lê a sua dos dados: a lista nova a cada mudança (um ejetar que
        // avança) não recria as linhas, e o que acende sob o mouse não recomeça.
        model: pendrives.itens.length
        delegate: Item {
            id: linha
            required property int index
            readonly property var modelData: pendrives.itens[index] || ({name: "", key: "", size: "", state: "", stateText: "", gone: false})
            readonly property alias luz: luz
            readonly property alias luzAbrir: luzAbrir
            readonly property alias luzEjetar: luzEjetar
            readonly property bool ejetado: modelData.gone
            readonly property color corDoEstado: modelData.state === "removable" ? pendrives.verde
                : modelData.state === "inuse" ? pendrives.laranja : pendrives.tom(0.6)
            // Sem estado, o espaço do pendrive, mais apagado.
            readonly property string segundaLinha: modelData.state !== "" ? modelData.stateText : "" // o mod só mostra o nome (DrivesPanel 59876-60135)
            objectName: "pendrive:" + modelData.name
            y: pendrives.topo(index)
            width: pendrives.largura
            height: pendrives.altura(modelData)

            Luz {
                id: luz
                target: !linha.ejetado && (sobreALinha.containsMouse || sobreAbrir.containsMouse || sobreEjetar.containsMouse) ? 1 : 0
            }
            Luz {
                id: luzAbrir
                target: sobreAbrir.containsMouse ? 1 : 0
            }
            Luz {
                id: luzEjetar
                target: sobreEjetar.containsMouse ? 1 : 0
            }

            Rectangle {
                LuzDoCartao {}
                anchors.fill: parent
                radius: Gurim.raio(9, width, height)
                color: pendrives.tom(0.09 * luz.value)
                visible: luz.value > 0.01
            }
            Item {
                width: 36
                height: parent.height
                Icone {
                    anchors.centerIn: parent
                    nome: "drives"
                    cor: pendrives.tom(0.95)
                    tamanho: 18
                }
            }
            Rotulo {
                objectName: "nome"
                x: 36
                y: linha.segundaLinha !== "" ? 4 : 0
                width: (linha.ejetado ? parent.width - 8 : botaoAbrir.x - 6) - 36
                height: linha.segundaLinha !== "" ? 24 : parent.height
                font.pixelSize: 13
                text: linha.modelData.name
                color: pendrives.tom(0.95)
            }
            Rotulo {
                objectName: "segundaLinha"
                x: 36
                y: 28
                width: (linha.ejetado ? parent.width - 8 : botaoAbrir.x - 6) - 36
                height: parent.height - 28 - 2
                font.pixelSize: 11
                wrapMode: Text.WordWrap
                verticalAlignment: Text.AlignTop
                visible: linha.segundaLinha !== ""
                text: linha.segundaLinha
                color: linha.modelData.state !== "" ? linha.corDoEstado : pendrives.tom(0.5)
            }

            // A linha toda abre o pendrive (os botões ficam por cima); a ejetada que saiu não.
            MouseArea {
                id: sobreALinha
                anchors.fill: parent
                enabled: !linha.ejetado
                hoverEnabled: true
                onClicked: {
                    pendrives.tocado()
                    pendrives.dados.open(linha.modelData.key)
                }
            }
            Rectangle {
                LuzDoCartao {}
                id: botaoAbrir
                objectName: "abrir"
                visible: !linha.ejetado
                x: linha.width - 8 - 64 - 6 - 64
                y: Math.round((linha.height - 26) / 2)
                width: 64
                height: 26
                radius: Gurim.raio(13, width, height)
                color: pendrives.tom(0.1 + 0.08 * luzAbrir.value)
                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Abrir")
                Accessible.onPressAction: pendrives.dados.open(linha.modelData.key)
                Rotulo {
                    anchors.fill: parent
                    horizontalAlignment: Text.AlignHCenter
                    font.pixelSize: 11
                    text: qsTr("Abrir")
                    color: pendrives.tom(0.9)
                }
                MouseArea {
                    id: sobreAbrir
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        pendrives.tocado()
                        pendrives.dados.open(linha.modelData.key)
                    }
                }
            }
            Rectangle {
                id: botaoEjetar
                objectName: "ejetar"
                visible: !linha.ejetado
                x: linha.width - 8 - 64
                y: botaoAbrir.y
                width: 64
                height: 26
                radius: Gurim.raio(13, width, height)
                color: pendrives.destaqueAceso(0.9, luzEjetar.value)
                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Ejetar")
                Accessible.onPressAction: pendrives.dados.eject(linha.modelData.key)
                Rotulo {
                    anchors.fill: parent
                    horizontalAlignment: Text.AlignHCenter
                    font.pixelSize: 11
                    text: qsTr("Ejetar")
                    color: pendrives.tinta
                }
                MouseArea {
                    id: sobreEjetar
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        pendrives.tocado()
                        pendrives.dados.eject(linha.modelData.key)
                    }
                }
            }
        }
    }

    // Nada na lista (mod 60228-60237).
    Rotulo {
        objectName: "nenhumPendrive"
        visible: pendrives.itens.length === 0
        x: 12
        width: pendrives.largura - 12
        height: pendrives.linhaComum
        font.pixelSize: 11
        text: qsTr("Nenhum pendrive")
        color: pendrives.tom(0.5)
    }
}
