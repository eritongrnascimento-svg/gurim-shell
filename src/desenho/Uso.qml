// O painel do uso do processador, da memória, da memória de vídeo e da rede (mod: UsagePanel, 50381-
// 50897): quatro abas (CPU, RAM, VRAM e Rede), o título (o nome da placa na VRAM), um gráfico das
// últimas 60 medidas (dois na rede e na placa com temperatura), que andam um passo a cada nova, e os
// números em retângulos de duas colunas; na rede, o botão do monitor do sistema (no mod, o Gerenciador
// de Tarefas). Medidas do mod (Layout, 50521-50562) a partir da margem de 14, que é a do painel aqui:
// 330 de largura no total.
import QtQuick
import QtQuick.Shapes
import Ilha
import "gurim.js" as Gurim

Item {
    id: uso
    objectName: "painelDoUso"

    // UsageModel.
    required property QtObject dados
    property color cor: "white"
    property color destaque: "#0A85FF"
    // O nível das animações (molas::Level).
    property int nivel: 0
    signal tocado()

    // Gurim OS: textos secundários nunca abaixo de 0,75, para ler com nitidez.
    function tom(a) { return Qt.rgba(cor.r, cor.g, cor.b, a >= 0.4 ? Math.max(a, 0.75) : a) }

    // Os gráficos andam e os números contam com o relógio do modelo; cada quadro só pede que se leia de novo.
    property int quadro: 0
    readonly property bool animando: luzesMexendo > 0 || (quadro >= 0 && dados.animating)
    property int luzesMexendo: 0
    function avancar(segundos) {
        quadro++
        for (let i = 0; i < abas.count; i++)
            abas.itemAt(i).luz.advance(segundos)
        luzDoMonitor.advance(segundos)
    }
    component Luz: Mola {
        seconds: 0.2
        level: uso.nivel >= 1 ? 2 : 0
        readonly property bool mexendo: moving
        onMexendoChanged: uso.luzesMexendo += mexendo ? 1 : -1
        Component.onDestruction: if (mexendo) uso.luzesMexendo--
    }

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    readonly property int largura: 302
    readonly property int vao: 8
    readonly property int alturaDaAba: 28
    readonly property int alturaDoGrafico: 62
    readonly property int alturaDoRetangulo: 56
    readonly property int alturaDoBotao: 32
    readonly property bool naRede: dados.kind === 3
    readonly property var retangulos: dados.tiles
    readonly property var graficos: dados.graphs
    readonly property real fimDosGraficos: 38 + 30 + graficos.length * (16 + alturaDoGrafico + vao)
    readonly property real fimDosRetangulos: fimDosGraficos + Math.ceil(retangulos.length / 2) * (alturaDoRetangulo + vao)
    implicitWidth: largura
    // (O mod soma a margem de baixo menos o vão; aqui a margem é a do painel.)
    implicitHeight: (naRede ? fimDosRetangulos + alturaDoBotao + vao : fimDosRetangulos) - vao

    function facil(t) { return t < 0.5 ? 4 * t * t * t : 1 - Math.pow(-2 * t + 2, 3) / 2 } // mod: EaseInOutCubic, 8690

    // As abas: uma trilha redonda, a da vez mais clara (mod: DrawTabs, 50690).
    Rectangle {
        LuzDoCartao {}
        id: trilha
        objectName: "abasDoUso"
        width: uso.largura
        height: uso.alturaDaAba
        radius: height / 2
        color: uso.tom(0.08)
        Rectangle {
            LuzDoCartao {}
            objectName: "abaAcesa"
            readonly property real segmento: trilha.width / 4
            x: segmento * uso.dados.kind + 2
            y: 2
            width: segmento - 4
            height: trilha.height - 4
            radius: height / 2
            color: uso.tom(0.2)
        }
        Repeater {
            id: abas
            model: 4
            delegate: Item {
                id: aba
                required property int index
                readonly property string nome: uso.dados.tabs[index]
                property alias luz: luzDaAba
                objectName: "abaDoUso:" + index
                x: trilha.width / 4 * index
                width: trilha.width / 4
                height: trilha.height
                Luz {
                    id: luzDaAba
                    target: sobAAba.containsMouse ? 1 : 0
                }
                Text {
                    anchors.fill: parent
                    text: aba.nome
                    color: uso.tom(aba.index === uso.dados.kind ? 0.95 : 0.6 + 0.2 * luzDaAba.value)
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    font.family: inter.font.family
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                }
                Accessible.role: Accessible.Button
                Accessible.name: aba.nome
                Accessible.onPressAction: uso.dados.setKind(aba.index)
                MouseArea {
                    id: sobAAba
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        uso.tocado()
                        uso.dados.setKind(aba.index)
                    }
                }
            }
        }
    }

    Text {
        objectName: "tituloDoUso"
        y: 38
        width: uso.largura
        height: 22
        text: uso.dados.title
        color: uso.tom(0.95)
        font.family: inter.font.family
        font.pixelSize: 14
        font.weight: Font.DemiBold
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    // Os gráficos (mod: DrawGraph, 50718): o nome em cima, uma grade fraca, a área e a linha; o mais novo
    // na borda direita, os outros um passo à esquerda cada, deslizando quando vem uma nova.
    Repeater {
        model: uso.graficos.length
        delegate: Item {
            id: grafico
            required property int index
            readonly property var dado: uso.graficos[index]
            objectName: "graficoDoUso:" + index
            y: 38 + 30 + index * (16 + uso.alturaDoGrafico + uso.vao)
            width: uso.largura
            height: 16 + uso.alturaDoGrafico
            readonly property var valores: dado.values
            readonly property real passo: uso.largura / (60 - 1)
            readonly property real deslize: uso.facil(1 - (uso.quadro >= 0 ? uso.dados.shift : 0)) - 1
            readonly property color corDaLinha: dado.color
            readonly property var pontos: {
                const lista = []
                const n = valores.length
                for (let i = 0; i < n; i++)
                    lista.push(Qt.point(uso.largura - (n - 1 - i + deslize) * passo,
                                        uso.alturaDoGrafico - uso.alturaDoGrafico * Math.min(Math.max(valores[i] / dado.top, 0), 1)))
                return lista
            }
            Text {
                width: parent.width
                height: 16
                text: grafico.dado.label
                color: uso.tom(0.5)
                font.family: inter.font.family
                font.pixelSize: 11
                verticalAlignment: Text.AlignVCenter
            }
            Item {
                y: 16
                width: uso.largura
                height: uso.alturaDoGrafico
                clip: true
                Rectangle {
                    anchors.fill: parent
                    color: uso.tom(0.05)
                }
                Repeater {
                    model: 3
                    Rectangle {
                        required property int index
                        y: Math.round(uso.alturaDoGrafico * (index + 1) / 4)
                        width: parent.width
                        height: 1
                        color: uso.tom(0.06)
                    }
                }
                Shape {
                    anchors.fill: parent
                    visible: grafico.pontos.length >= 2
                    ShapePath {
                        fillColor: Qt.rgba(grafico.corDaLinha.r, grafico.corDaLinha.g, grafico.corDaLinha.b, 0.18)
                        strokeColor: "transparent"
                        PathPolyline {
                            path: grafico.pontos.length >= 2
                                  ? [Qt.point(grafico.pontos[0].x, uso.alturaDoGrafico)].concat(grafico.pontos, [Qt.point(grafico.pontos[grafico.pontos.length - 1].x, uso.alturaDoGrafico)])
                                  : []
                        }
                    }
                    ShapePath {
                        fillColor: "transparent"
                        strokeColor: grafico.corDaLinha
                        strokeWidth: 1.5
                        joinStyle: ShapePath.RoundJoin
                        PathPolyline {
                            path: grafico.pontos
                        }
                    }
                }
            }
        }
    }

    // Os números (mod: Tiles e a volta de Draw, 50616 e 50841): duas colunas, o nome pequeno e o valor
    // embaixo, à esquerda na da esquerda e à direita na da direita; menor se não cabe, nunca cortado.
    Repeater {
        model: uso.retangulos.length
        delegate: Rectangle {
            id: retangulo
            required property int index
            readonly property var dado: uso.retangulos[index]
            objectName: "retanguloDoUso:" + index
            readonly property bool direita: index % 2 === 1
            readonly property real meio: (uso.largura - uso.vao) / 2
            x: direita ? meio + uso.vao : 0
            y: uso.fimDosGraficos + Math.floor(index / 2) * (uso.alturaDoRetangulo + uso.vao)
            width: meio
            height: uso.alturaDoRetangulo
            radius: Gurim.raio(10, width, height)
            color: uso.tom(0.07)
            Text {
                objectName: "nomeDoRetangulo"
                x: 12
                y: 8
                width: parent.width - 24
                height: 16
                text: retangulo.dado.label
                color: uso.tom(0.55)
                horizontalAlignment: retangulo.direita ? Text.AlignRight : Text.AlignLeft
                verticalAlignment: Text.AlignVCenter
                font.family: inter.font.family
                font.pixelSize: 11
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: 6
            }
            Text {
                objectName: "valorDoRetangulo"
                x: 12
                y: 25
                width: parent.width - 24
                height: 24
                text: retangulo.dado.value
                color: uso.tom(0.95)
                horizontalAlignment: retangulo.direita ? Text.AlignRight : Text.AlignLeft
                verticalAlignment: Text.AlignVCenter
                font.family: inter.font.family
                font.pixelSize: 17
                font.weight: Font.DemiBold
                font.features: ({"tnum": 1})
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: 9
            }
        }
    }

    // O monitor do sistema, só na rede (mod: o botão do Gerenciador de Tarefas, 50556 e 50820).
    Rectangle {
        LuzDoCartao {}
        id: botaoDoMonitor
        objectName: "botaoDoMonitor"
        visible: uso.naRede
        y: uso.fimDosRetangulos
        width: uso.largura
        height: uso.alturaDoBotao
        radius: height / 2
        color: uso.tom(0.07 + 0.08 * luzDoMonitor.value)
        Luz {
            id: luzDoMonitor
            target: sobOMonitor.containsMouse ? 1 : 0
        }
        Text {
            anchors.fill: parent
            text: qsTr("Monitor do Sistema")
            color: uso.tom(0.95)
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.family: inter.font.family
            font.pixelSize: 12
            font.weight: Font.DemiBold
        }
        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Monitor do Sistema")
        Accessible.onPressAction: uso.dados.openSystemMonitor()
        MouseArea {
            id: sobOMonitor
            anchors.fill: parent
            hoverEnabled: true
            onClicked: {
                uso.tocado()
                uso.dados.openSystemMonitor()
            }
        }
    }
}
