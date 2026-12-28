// O painel do uso de IA (mod: AiUsagePanel, 63518-63850; as medidas em Walk, 63645): o robô e o
// título, e para cada agente ligado o nome (com há quanto tempo foi escrito, à direita) e, para
// cada limite que se sabe, o nome dele e o quanto está usado (amarelo a partir de 70%, vermelho a
// partir de 90%), a barra de 6 com a cor de destaque (ou a do aviso) e "Recomeça em ... · hora".
// Sem os limites, o que fazer (e, para o Claude Code ainda sem arquivo, o botão "Copiar a linha",
// que diz "✓ Copiada" por dois segundos). Nenhum agente ligado: como ligar. Medidas do mod a partir
// da margem de 14, que é a do painel aqui (kWidth 320 menos as duas margens).
import QtQuick
import Ilha
import "gurim.js" as Gurim

Item {
    id: uso
    objectName: "painelDoUsoDeIA"

    // AiUsageModel.
    required property QtObject dados
    property color cor: "white"
    property color destaque: "#0A85FF"
    property bool aberto: false
    // O nível das animações (molas::Level).
    property int nivel: 0
    signal tocado()

    // Gurim OS: textos secundários nunca abaixo de 0,75, para ler com nitidez.
    function tom(a) { return Qt.rgba(cor.r, cor.g, cor.b, a >= 0.4 ? Math.max(a, 0.75) : a) }

    // "Copiada" por um instante (mod: AnimateContents, 63587, e o botão, 63821: o texto vale 2 s e a
    // ilha anima 2,2 s, pelo relógio e não pela velocidade das animações); a ilha chama `avancar`
    // enquanto o painel diz que anima.
    property real copiadoEm: -1
    property bool copiada: false
    property bool sobreACopia: false
    property int luzesMexendo: 0
    readonly property bool animando: luzesMexendo > 0 || copiadoEm >= 0
    onAbertoChanged: {
        copiadoEm = -1
        copiada = false
        sobreACopia = false
    }
    function avancar(segundos) {
        if (copiadoEm >= 0) {
            const passou = (Date.now() - copiadoEm) / 1000
            copiada = passou < 2
            if (passou >= 2.2)
                copiadoEm = -1
        }
        luzDaCopia.advance(segundos)
    }
    // O que está sob o mouse acende e apaga com uma mola de 0,2 s (mod: Hover, 30896).
    Mola {
        id: luzDaCopia
        seconds: 0.2
        level: uso.nivel >= 1 ? 2 : 0
        target: uso.sobreACopia ? 1 : 0
        readonly property bool mexendo: moving
        onMexendoChanged: uso.luzesMexendo += mexendo ? 1 : -1
        Component.onDestruction: if (mexendo) uso.luzesMexendo--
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

    readonly property int largura: 292
    implicitWidth: largura
    implicitHeight: coluna.height

    Column {
        id: coluna
        width: uso.largura

        // O robô (28) e o título (mod 63697-63707).
        Item {
            width: parent.width
            height: 28
            Icone {
                x: 4
                anchors.verticalCenter: parent.verticalCenter
                nome: "ai-usage"
                cor: uso.tom(0.95)
                tamanho: 20
            }
            Rotulo {
                objectName: "titulo"
                x: 34
                width: parent.width - 34
                height: parent.height
                font.pixelSize: 13
                font.weight: Font.DemiBold
                text: qsTr("Uso de IA")
                color: uso.tom(0.95)
            }
        }

        Repeater {
            model: uso.dados.agents
            delegate: Column {
                id: agente
                required property var modelData
                objectName: "agente:" + modelData.name
                width: coluna.width

                Item {
                    width: 1
                    height: 12
                }
                // O nome e, à direita, há quanto tempo (mod 63716-63724).
                Item {
                    width: parent.width
                    height: 18
                    Rotulo {
                        objectName: "nome"
                        width: parent.width
                        height: parent.height
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                        text: agente.modelData.name
                        color: uso.tom(0.95)
                    }
                    Rotulo {
                        objectName: "atualizado"
                        visible: agente.modelData.updated !== ""
                        width: parent.width
                        height: parent.height
                        horizontalAlignment: Text.AlignRight
                        font.pixelSize: 11
                        text: agente.modelData.updated
                        color: uso.tom(0.5)
                    }
                }
                Repeater {
                    model: agente.modelData.limits
                    delegate: Column {
                        id: limite
                        required property var modelData
                        objectName: "limite:" + modelData.label
                        width: agente.width
                
                        Item {
                            width: 1
                            height: 6
                        }
                        Item {
                            width: parent.width
                            height: 16
                            Rotulo {
                                width: parent.width
                                height: parent.height
                                font.pixelSize: 12
                                text: limite.modelData.label
                                color: uso.tom(0.7)
                            }
                            Rotulo {
                                objectName: "porcentagem"
                                width: parent.width
                                height: parent.height
                                horizontalAlignment: Text.AlignRight
                                font.pixelSize: 12
                                font.weight: Font.DemiBold
                                text: limite.modelData.percent
                                color: limite.modelData.color !== "" ? limite.modelData.color : uso.tom(0.95)
                            }
                        }
                        Item {
                            width: 1
                            height: 4
                        }
                        // A barra: o fundo e o cheio, com ao menos a espessura quando há algo (mod 63743-63764).
                        Rectangle {
                            LuzDoCartao {}
                            objectName: "barra"
                            width: parent.width
                            height: 6
                            radius: 3
                            color: uso.tom(0.12)
                            Rectangle {
                                objectName: "cheio"
                                readonly property real parte: limite.modelData.fill * parent.width
                                visible: parte > 0.5
                                width: Math.max(parte, parent.height)
                                height: parent.height
                                radius: 3
                                color: limite.modelData.color !== "" ? limite.modelData.color : uso.destaque
                            }
                        }
                        Rotulo {
                            objectName: "recomeca"
                            visible: limite.modelData.left !== ""
                            width: parent.width
                            height: visible ? 16 : 0
                            font.pixelSize: 11
                            text: limite.modelData.left
                            color: uso.tom(0.5)
                        }
                    }
                }
                // O que fazer sem os limites (mod 63777-63819), em linhas que quebram.
                Repeater {
                    model: agente.modelData.notes
                    delegate: Item {
                        id: nota
                        required property string modelData
                        width: agente.width
                        height: 6 + texto.height
                        Rotulo {
                            id: texto
                            objectName: "nota"
                            y: 6
                            width: parent.width
                            height: Math.ceil(implicitHeight)
                            wrapMode: Text.WordWrap
                            elide: Text.ElideNone
                            verticalAlignment: Text.AlignTop
                            font.pixelSize: 11
                            text: nota.modelData
                            color: uso.tom(0.6)
                        }
                    }
                }
                // "Copiar a linha": do tamanho do texto do painel, redondo (mod: button, 63681).
                Item {
                    visible: agente.modelData.copy
                    width: parent.width
                    height: visible ? 8 + 28 : 0
                    Rectangle {
                        LuzDoCartao {}
                        id: botao
                        objectName: "copiar"
                        y: 8
                        width: parent.width
                        height: 28
                        radius: Gurim.raio(14, width, height)
                        color: uso.tom(0.1 + 0.08 * luzDaCopia.value)
                        Accessible.role: Accessible.Button
                        Accessible.name: rotuloDoBotao.text
                        Accessible.onPressAction: uso.copiar()
                        Rotulo {
                            id: rotuloDoBotao
                            anchors.fill: parent
                            horizontalAlignment: Text.AlignHCenter
                            font.pixelSize: 11
                            text: uso.copiada ? qsTr("✓ Copiada") : qsTr("Copiar a linha")
                            color: uso.tom(0.9)
                        }
                        MouseArea {
                            anchors.fill: parent
                            hoverEnabled: true
                            onContainsMouseChanged: uso.sobreACopia = containsMouse
                            onClicked: uso.copiar()
                        }
                    }
                }
            }
        }

        // Nenhum agente ligado (mod 63826).
        Item {
            visible: uso.dados.noneOn
            width: parent.width
            height: visible ? 6 + aviso.height : 0
            Rotulo {
                id: aviso
                objectName: "ligue"
                y: 6
                width: parent.width
                height: Math.ceil(implicitHeight)
                wrapMode: Text.WordWrap
                elide: Text.ElideNone
                verticalAlignment: Text.AlignTop
                font.pixelSize: 11
                text: qsTr("Ligue o Claude Code ou o Codex nas configurações")
                color: uso.tom(0.6)
            }
        }
    }

    function copiar() {
        uso.tocado()
        if (uso.dados.copyLine()) {
            uso.copiadoEm = Date.now()
            uso.copiada = true
        }
    }
}
