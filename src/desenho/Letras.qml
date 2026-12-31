// O painel das letras (mod: LyricsPanel, 56572-56930; 400 de largura): o título e o artista, as
// linhas numa lista, a cantada agora maior, acesa na cor da letra e mantida no meio enquanto a
// música anda; um clique numa linha leva a música até ela. Sem linhas, o porquê; embaixo, de
// onde vem a letra.
// A roda olha em volta e, 3 s depois da última volta (kBackMs, 56789), a lista volta à linha
// cantada; e ela encurta numa tela baixa (56835).
import QtQuick
import "gurim.js" as Gurim

Item {
    id: letras

    // LyricsModel.
    required property QtObject dados
    property color cor: "white"
    property color destaque: "#0A85FF"
    // O que a tela deixa para o painel, sem a margem de dentro (mod: Panel::MaxHeight, 32060).
    property real alturaMaxima: 1e9
    // Sem a animação das molas (nivel 2), a lista vai direto.
    property int nivel: 0
    signal tocado()

    // A lista: 330, ou o que cabe na tela, ao menos 120 (mod: Layout, 56834-56839): a tela menos o
    // alto (título 20, artista 18, 12), o crédito (26) e as margens de cima e de baixo (16 + 16).
    readonly property real alturaDaLista: Math.max(120, Math.min(330, alturaMaxima + 2 * 16 - (16 + 20 + 18 + 12) - 26 - 16))

    implicitWidth: 400 - 2 * 16
    implicitHeight: coluna.height

    // Gurim OS: textos secundários nunca abaixo de 0,75, para ler com nitidez.
    function tom(a) { return Qt.rgba(cor.r, cor.g, cor.b, a >= 0.4 ? Math.max(a, 0.75) : a) }
    // islandLyricsColor (mod: LyricsColor, 56558).
    readonly property color corDaLinha: dados.colorChoice === 1 ? destaque : dados.colorChoice === 2 ? dados.ownColor : cor

    // Passados 3 s da roda (kBackMs: 3050), a lista volta à linha cantada.
    Timer {
        id: volta
        interval: 3050
        onTriggered: letras.seguir()
    }
    function irPara(y) {
        desliza.stop()
        desliza.from = lista.contentY
        desliza.to = y
        desliza.start()
    }
    // A linha cantada no meio da lista (a primeira e a última também chegam lá: o cabeçalho e o
    // rodapé de um terço). `direto`: sem deslizar.
    function seguir(direto) {
        if (letras.dados.current < 0 || lista.count === 0)
            return
        const antes = lista.contentY
        lista.positionViewAtIndex(letras.dados.current, ListView.Center)
        const depois = lista.contentY
        if (direto === true || antes === depois)
            return
        lista.contentY = antes
        irPara(depois)
    }

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    Column {
        id: coluna
        width: parent.width

        Text {
            objectName: "tituloDaLetra"
            width: parent.width
            height: 20
            text: letras.dados.title
            elide: Text.ElideRight
            color: letras.tom(0.95)
            font.family: inter.font.family
            font.pixelSize: 13
            font.weight: Font.DemiBold
        }
        Text {
            width: parent.width
            height: 18
            text: letras.dados.artist
            elide: Text.ElideRight
            color: letras.tom(0.6)
            font.family: inter.font.family
            font.pixelSize: 12 // mod: 11,5
        }
        Item {
            width: parent.width
            height: 12
        }
        Item {
            width: parent.width
            height: letras.alturaDaLista

            Text {
                objectName: "porqueSemLetra"
                width: parent.width
                visible: letras.dados.lines.length === 0
                text: letras.dados.status
                wrapMode: Text.Wrap
                color: letras.tom(0.55)
                font.family: inter.font.family
                font.pixelSize: 12 // mod: 11,5
            }
            ListView {
                id: lista
                objectName: "linhasDaLetra"
                anchors.fill: parent
                clip: true
                model: letras.dados.lines
                spacing: 10
                // A primeira e a última também chegam ao meio (mod: 56873 e 56893).
                header: Item { height: lista.height / 3 }
                footer: Item { height: lista.height / 3 }
                // A roda rola de 60 em 60 por dente; a linha cantada fica no meio, menos nos 3 s
                // depois da roda (mod: OnWheel, 56755, e FollowLine, 56793).
                currentIndex: letras.dados.current
                interactive: false
                boundsBehavior: Flickable.StopAtBounds
                readonly property int atual: letras.dados.current
                onAtualChanged: if (!volta.running) letras.seguir()
                onCountChanged: if (!volta.running) letras.seguir()
                Component.onCompleted: letras.seguir(true)

                NumberAnimation {
                    id: desliza
                    target: lista
                    property: "contentY"
                    duration: letras.nivel >= 2 ? 0 : 450
                    easing.type: Easing.OutCubic
                }
                WheelHandler {
                    acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                    onWheel: (roda) => {
                        const passo = roda.pixelDelta.y !== 0 ? roda.pixelDelta.y : roda.angleDelta.y / 120 * 60
                        const de = desliza.running ? desliza.to : lista.contentY
                        const ate = Math.max(lista.originY, Math.min(de - passo, lista.originY + lista.contentHeight - lista.height))
                        letras.irPara(ate)
                        volta.restart()
                    }
                }

                delegate: Item {
                    id: linha
                    required property var modelData
                    required property int index
                    readonly property bool agora: index === letras.dados.current
                    width: lista.width
                    height: Math.max(agora ? 26 : 21, texto.implicitHeight)
                    Rectangle {
                        LuzDoCartao {}
                        visible: letras.dados.canSeek && toque.containsMouse
                        x: 0
                        y: -3
                        width: parent.width
                        height: parent.height + 6
                        radius: Gurim.raio(8, width, height)
                        color: letras.tom(0.07)
                    }
                    Text {
                        id: texto
                        x: 8
                        width: parent.width - 16
                        text: linha.modelData.text === "" ? "♪" : linha.modelData.text
                        wrapMode: Text.Wrap
                        color: linha.agora ? letras.corDaLinha
                            : letras.tom((letras.dados.synced && linha.index < letras.dados.current ? 0.4 : 0.65)
                                         + (toque.containsMouse ? 0.2 : 0))
                        font.family: inter.font.family
                        font.pixelSize: linha.agora ? 19 : 15
                        font.weight: linha.agora ? Font.DemiBold : Font.Normal
                    }
                    MouseArea {
                        id: toque
                        anchors.fill: parent
                        hoverEnabled: true
                        enabled: letras.dados.canSeek
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            letras.tocado()
                            volta.stop() // a lista volta a seguir a música
                            letras.dados.seekTo(linha.index)
                        }
                    }
                    Accessible.role: letras.dados.canSeek ? Accessible.Button : Accessible.StaticText
                    Accessible.name: linha.modelData.text
                    Accessible.onPressAction: letras.dados.seekTo(linha.index)
                }
            }
        }
        Item {
            width: parent.width
            height: 8
        }
        Text {
            width: parent.width
            height: 18
            text: qsTr("Letra do lrclib.net")
            color: letras.tom(0.4)
            font.family: inter.font.family
            font.pixelSize: 12 // mod: 11,5
        }
    }
}
