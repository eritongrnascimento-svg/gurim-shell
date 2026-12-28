// Os ícones não fixados da bandeja, abertos de "⋯" sob a pílula (mod: TrayListPanel, 63855):
// em uma grade (islandTrayStyle 1; células de 40, as colunas escolhidas) ou em uma lista com
// os nomes (2; linhas de 230 por 34, até doze por coluna). O clique e a roda vão ao
// aplicativo, o clique direito abre o menu dele, e o botão do meio ou o alfinete (depois de
// dois segundos no ícone) o fixa na pílula. Embaixo, como fixar.
import QtQuick
import Ilha
import "gurim.js" as Gurim

Item {
    id: lista

    required property QtObject dados // TrayModel
    property color cor: "white"
    // Onde o painel saiu, para o menu de um ícone sair do mesmo lugar.
    property real ancora: 0
    signal tocado()
    // Um ícone arrastado e solto em (x, y) da cena: na pílula, fica fixado lá.
    signal soltoEm(string id, real x, real y)

    readonly property bool comNomes: dados.style === 2
    readonly property var naoFixados: dados.more
    readonly property int linhasPorColuna: 12 // mod: kListRows
    readonly property int colunas: comNomes ? Math.max(1, Math.ceil(naoFixados.length / linhasPorColuna)) : dados.columns
    readonly property int linhas: Math.max(1, Math.ceil(naoFixados.length / colunas))
    readonly property int larguraDaCelula: comNomes ? 230 : 40
    readonly property int alturaDaCelula: comNomes ? 34 : 40

    implicitWidth: Math.max(colunas * larguraDaCelula, 200)
    implicitHeight: linhas * alturaDaCelula + 8 + dica.implicitHeight

    HoverHandler {
        onHoveredChanged: if (!hovered) lista.dados.hoverIcon("")
    }

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    Repeater {
        model: lista.naoFixados.length
        Item {
            id: celula
            required property int index
            readonly property var modelData: lista.naoFixados[index] || {id: "", name: "", icon: "", pinned: false}
            objectName: "iconeDaLista"
            readonly property string nome: modelData.name
            // Com nomes, coluna a coluna; na grade, linha a linha (mod: Layout).
            x: (lista.comNomes ? Math.floor(index / lista.linhas) : index % lista.colunas) * lista.larguraDaCelula
            y: (lista.comNomes ? index % lista.linhas : Math.floor(index / lista.colunas)) * lista.alturaDaCelula
            width: lista.larguraDaCelula
            height: lista.alturaDaCelula
            Accessible.role: Accessible.Button
            Accessible.name: nome
            Accessible.onPressAction: ativa()

            function ponto() {
                const p = mapToGlobal(width / 2, height / 2)
                return Qt.point(Math.round(p.x), Math.round(p.y))
            }
            function ativa() {
                const p = ponto()
                lista.dados.activate(modelData.id, p.x, p.y, lista.ancora)
            }

            Rectangle {
                LuzDoCartao {}
                anchors.fill: parent
                anchors.margins: 2
                radius: Gurim.raio(6, width, height)
                color: Qt.alpha(lista.cor, 0.1)
                visible: sobOMouse.hovered
            }
            Image {
                id: imagem
                x: lista.comNomes ? 8 : (parent.width - width) / 2
                anchors.verticalCenter: parent.verticalCenter
                width: 20
                height: 20
                sourceSize: Qt.size(width, height)
                fillMode: Image.PreserveAspectFit
                source: celula.modelData.icon
                transform: Translate {
                    x: arrasto.active ? arrasto.activeTranslation.x : 0
                    y: arrasto.active ? arrasto.activeTranslation.y : 0
                }
            }
            DragHandler {
                id: arrasto
                target: null
                dragThreshold: 6
                property point ultimo
                onCentroidChanged: if (active) ultimo = celula.mapToItem(null, centroid.position)
                onActiveChanged: if (!active)
                    lista.soltoEm(celula.modelData.id, ultimo.x, ultimo.y)
            }
            Text {
                visible: lista.comNomes
                x: imagem.x + imagem.width + 10
                width: parent.width - x - 30
                anchors.verticalCenter: parent.verticalCenter
                color: lista.cor
                font.family: inter.font.family
                font.pixelSize: 13
                elide: Text.ElideRight
                text: celula.nome
            }
            // O alfinete: no canto de cima da célula, ou no fim da linha com nomes.
            Rectangle {
                LuzDoCartao {}
                id: alfinete
                objectName: "alfinete"
                visible: lista.dados.pinShown === celula.modelData.id
                x: parent.width - width - (lista.comNomes ? 8 : 1)
                y: lista.comNomes ? (parent.height - height) / 2 : 1
                width: 14
                height: 14
                radius: Gurim.raio(7, width, height)
                color: Qt.rgba(0.04, 0.52, 1, 1)
                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Fixar na pílula")
                Accessible.onPressAction: lista.dados.togglePin(celula.modelData.id)
                Icone {
                    anchors.centerIn: parent
                    tamanho: 9
                    cor: "white"
                    nome: "pin"
                }
            }
            HoverHandler {
                id: sobOMouse
                // A saída de uma célula chega depois da entrada na vizinha: quem limpa é a lista.
                onHoveredChanged: if (hovered) lista.dados.hoverIcon(celula.modelData.id)
            }
            TapHandler {
                onTapped: (ponto) => {
                    lista.tocado()
                    if (alfinete.visible && alfinete.contains(alfinete.mapFromItem(celula, ponto.position)))
                        lista.dados.togglePin(celula.modelData.id)
                    else
                        celula.ativa()
                }
            }
            TapHandler {
                acceptedButtons: Qt.MiddleButton
                onTapped: {
                    lista.tocado()
                    lista.dados.togglePin(celula.modelData.id)
                }
            }
            TapHandler {
                acceptedButtons: Qt.RightButton
                onTapped: {
                    const p = celula.ponto()
                    lista.dados.contextClick(celula.modelData.id, p.x, p.y, lista.ancora)
                }
            }
            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.NoButton
                onWheel: (roda) => lista.dados.wheel(celula.modelData.id, roda.angleDelta.x, roda.angleDelta.y)
            }
        }
    }

    Text {
        id: dica
        objectName: "dicaDaLista"
        y: lista.linhas * lista.alturaDaCelula + 8
        width: lista.implicitWidth
        color: lista.cor
        opacity: 0.75
        font.family: inter.font.family
        font.pixelSize: 11
        wrapMode: Text.WordWrap
        horizontalAlignment: Text.AlignHCenter
        text: qsTr("Botão do meio, ou o alfinete depois de um momento no ícone: fica na pílula")
    }
}
