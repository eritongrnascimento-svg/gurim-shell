// O menu do layout do mosaico do KWin (mod: KomorebiPanel, 65314-65513): os layouts (o mostrado com
// a marca), uma linha, e depois o mosaico, o monocle e a pausa (marcados quando ligados), para o
// monitor da ilha. A linha esmaecida não faz nada e diz o porquê na dica; as outras rodam o
// pedido e fecham o menu. Medidas do mod (Layout, 65414-65432): largura 280, margem 6, linha de
// 34 e 9 a mais antes do mosaico; a margem é a do painel aqui.
import QtQuick
import Ilha
import "gurim.js" as Gurim

Item {
    id: menu
    objectName: "menuDoMosaico"

    // TilingModel.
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
        level: menu.nivel >= 1 ? 2 : 0
        readonly property bool mexendo: moving
        onMexendoChanged: menu.luzesMexendo += mexendo ? 1 : -1
        Component.onDestruction: if (mexendo) menu.luzesMexendo--
    }

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    readonly property int largura: 268
    readonly property int alturaDaLinha: 34
    readonly property int separador: 9
    readonly property var itens: dados.rows
    // A linha que abre o segundo grupo (o mosaico), depois dos layouts.
    readonly property int primeiraDoSegundoGrupo: {
        for (let i = 0; i < itens.length; ++i)
            if (itens[i].separator)
                return i
        return itens.length
    }
    function topo(i) { return i * alturaDaLinha + (i >= primeiraDoSegundoGrupo ? separador : 0) }

    implicitWidth: largura
    implicitHeight: itens.length * alturaDaLinha + separador

    Repeater {
        id: linhas
        model: menu.itens.length
        delegate: Item {
            id: linha
            required property int index
            readonly property alias luz: luz
            readonly property var dela: menu.itens[index]
            readonly property bool marcada: dela.checked
            readonly property bool serve: dela.enabled
            readonly property bool comMotivo: !serve && dela.reason !== ""
            readonly property bool sobOMouse: area.containsMouse && serve
            objectName: "linhaDoMosaico:" + dela.id
            y: menu.topo(index)
            width: menu.largura
            height: menu.alturaDaLinha
            opacity: serve ? 1 : 0.7

            Luz {
                id: luz
                target: linha.sobOMouse ? 1 : 0
            }

            Rectangle {
                LuzDoCartao {}
                anchors.fill: parent
                radius: Gurim.raio(9, width, height)
                color: menu.tom(0.09 * luz.value)
                visible: luz.value > 0.01
            }
            // A linha entre os dois grupos (mod: 65499).
            Rectangle {
                visible: linha.dela.separator
                x: 14
                y: -menu.separador / 2
                width: parent.width - 28
                height: 1
                color: menu.tom(0.10)
            }
            IconeDoMosaico {
                x: Math.round((menu.alturaDaLinha - width) / 2)
                anchors.verticalCenter: parent.verticalCenter
                qual: linha.dela.icon
                cor: linha.marcada ? Gurim.legivel(menu.destaque) : menu.tom(0.85)
            }
            Text {
                x: menu.alturaDaLinha
                y: linha.comMotivo ? 2 : 0
                width: parent.width - menu.alturaDaLinha - 28
                height: linha.comMotivo ? parent.height - 12 : parent.height
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
                text: linha.dela.name
                color: menu.tom(0.95)
                font.family: inter.font.family
                font.pixelSize: 13
            }
            // O porquê de uma linha esmaecida, embaixo do nome (o que o mod não tem: lá todas servem).
            Text {
                objectName: "motivoDaLinha"
                visible: linha.comMotivo
                x: menu.alturaDaLinha
                y: parent.height - 14
                width: parent.width - menu.alturaDaLinha - 12
                height: 12
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
                text: linha.dela.reason
                color: menu.tom(0.7)
                font.family: inter.font.family
                font.pixelSize: 10
            }
            Item {
                visible: linha.marcada
                x: parent.width - 28
                width: 28
                height: parent.height
                Icone {
                    anchors.centerIn: parent
                    nome: "check"
                    cor: Gurim.legivel(menu.destaque)
                    tamanho: 14
                }
            }

            MouseArea {
                id: area
                anchors.fill: parent
                hoverEnabled: true
                onClicked: {
                    menu.tocado()
                    menu.dados.chooseRow(linha.index)
                }
            }
        }
    }
}
