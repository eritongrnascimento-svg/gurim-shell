// O painel do clima (mod: WeatherPanel, 56940-57698; 620 de largura, kWeatherWidth 55926): a
// cidade e a temperatura, o botão que troca a cidade, a busca, o nascer e o pôr do sol, os
// detalhes (em duas linhas ou em cartões), um cartão por dia e as horas do dia escolhido, oito
// por vez (a roda passa as outras). Em baixo, a fonte dos dados, como os termos dela pedem.
import QtQuick
import "gurim.js" as Gurim

Item {
    id: clima

    // WeatherModel.
    required property QtObject dados
    property color cor: "white"
    property color destaque: "#0A85FF"
    signal tocado()

    // Mod: kHoursShown (57121).
    readonly property int horasAMostra: 8
    implicitWidth: 620 - 2 * 16
    implicitHeight: coluna.height

    // Gurim OS: textos secundários nunca abaixo de 0,75, para ler com nitidez.
    function tom(a) { return Qt.rgba(cor.r, cor.g, cor.b, a >= 0.4 ? Math.max(a, 0.75) : a) }
    readonly property color amarelo: Gurim.legivel(Qt.rgba(1, 0.82, 0.35, 1))

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    component Rotulo: Text {
        color: clima.cor
        font.family: inter.font.family
        font.pixelSize: 12
        horizontalAlignment: Text.AlignHCenter
        elide: Text.ElideRight
    }

    // Um botão de texto (mod: DrawButton).
    component BotaoDeTexto: Rectangle {
        LuzDoCartao {}
        id: botao
        property string texto
        property bool apagado: false
        signal clicado()
        radius: Gurim.raio(8, width, height)
        color: clima.tom(toque.containsMouse ? 0.16 : 0.1)
        opacity: apagado ? 0.5 : 1
        Accessible.role: Accessible.Button
        Accessible.name: texto
        Accessible.onPressAction: botao.clicado()
        Rotulo {
            anchors.centerIn: parent
            text: botao.texto
            font.weight: Font.DemiBold
            font.pixelSize: 13
        }
        MouseArea {
            id: toque
            anchors.fill: parent
            hoverEnabled: true
            onClicked: {
                clima.tocado()
                botao.clicado()
            }
        }
    }

    Component.onCompleted: if (dados.choosing) entrada.forceActiveFocus()

    Column {
        id: coluna
        width: clima.width
        spacing: 8

        // A cidade (mod 57372: "Campinas  19°C") e o botão que a troca (o alfinete, E707).
        Item {
            visible: clima.dados.valid
            width: parent.width
            height: 40
            Rectangle {
                LuzDoCartao {}
                objectName: "trocarCidade"
                width: 32
                height: 32
                radius: Gurim.raio(8, width, height)
                anchors.verticalCenter: parent.verticalCenter
                color: clima.tom(trocar.containsMouse ? 0.16 : 0.06)
                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Trocar a cidade")
                Accessible.onPressAction: clima.dados.toggleChoosing()
                Icone {
                    anchors.centerIn: parent
                    nome: "map-pin"
                    cor: clima.tom(0.8)
                    tamanho: 16
                }
                MouseArea {
                    id: trocar
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        clima.tocado()
                        clima.dados.toggleChoosing()
                        if (clima.dados.choosing)
                            entrada.forceActiveFocus()
                    }
                }
            }
            Rotulo {
                objectName: "tituloDoClima"
                anchors.fill: parent
                anchors.leftMargin: 40
                anchors.rightMargin: 40
                verticalAlignment: Text.AlignVCenter
                text: clima.dados.title
                color: clima.tom(0.95)
                font.pixelSize: 26
                font.weight: Font.DemiBold
            }
        }

        // A busca da cidade (mod 57354-57367).
        Item {
            visible: clima.dados.choosing
            width: parent.width
            height: 36
            Rectangle {
                LuzDoCartao {}
                id: caixa
                width: parent.width - 110
                height: parent.height
                radius: Gurim.raio(8, width, height)
                color: clima.tom(0.07)
                border.width: 1
                border.color: entrada.activeFocus ? clima.destaque : clima.tom(0.1)
                Rotulo {
                    anchors.fill: entrada
                    horizontalAlignment: Text.AlignLeft
                    verticalAlignment: Text.AlignVCenter
                    text: qsTr("Sua cidade (como Campinas)")
                    color: clima.tom(0.45)
                    font.pixelSize: 13
                    visible: entrada.text.length === 0
                }
                TextInput {
                    id: entrada
                    objectName: "cidadeDoClima"
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    verticalAlignment: TextInput.AlignVCenter
                    clip: true
                    color: clima.cor
                    selectionColor: clima.destaque
                    font.family: inter.font.family
                    font.pixelSize: 13
                    maximumLength: 80 // mod 57104
                    Accessible.role: Accessible.EditableText
                    Accessible.name: qsTr("Sua cidade (como Campinas)")
                    onAccepted: clima.dados.search(text)
                    // Com um clima à mostra, o Esc só fecha a busca (mod 57086).
                    Keys.onEscapePressed: event => {
                        event.accepted = clima.dados.valid
                        clima.dados.stopChoosing()
                    }
                }
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.IBeamCursor
                    onPressed: mouse => {
                        clima.tocado()
                        entrada.forceActiveFocus()
                        mouse.accepted = false
                    }
                }
            }
            BotaoDeTexto {
                objectName: "buscarCidade"
                x: caixa.width + 8
                width: parent.width - x
                height: parent.height
                texto: qsTr("Buscar")
                apagado: clima.dados.searching
                onClicado: clima.dados.search(entrada.text)
            }
        }
        Rotulo {
            objectName: "estadoDoClima"
            visible: clima.dados.choosing
            width: parent.width
            height: 22
            horizontalAlignment: Text.AlignLeft
            verticalAlignment: Text.AlignVCenter
            text: clima.dados.status
            color: clima.tom(0.55)
        }

        // O nascer e o pôr do sol.
        Rotulo {
            visible: clima.dados.valid
            width: parent.width
            height: 24
            verticalAlignment: Text.AlignVCenter
            text: "☀️ " + clima.dados.sunrise + "     🌙 " + clima.dados.sunset
            color: clima.amarelo
            font.pixelSize: 13
            font.weight: Font.DemiBold
        }

        // Os detalhes em duas linhas (mod 57448).
        Column {
            visible: clima.dados.valid && !clima.dados.cards
            width: parent.width
            Repeater {
                model: clima.dados.detailLines
                Rotulo {
                    required property string modelData
                    width: coluna.width
                    height: 18
                    text: modelData
                    color: clima.tom(0.6)
                }
            }
        }
        // Os detalhes em cartões, duas fileiras de quatro (islandWeatherCards, mod 57389).
        Grid {
            objectName: "cartoesDoClima"
            visible: clima.dados.valid && clima.dados.cards
            width: parent.width
            columns: 4
            spacing: 6
            Repeater {
                model: clima.dados.cards ? clima.dados.details : []
                Rectangle {
                    LuzDoCartao {}
                    required property var modelData
                    width: (coluna.width - 3 * 6) / 4
                    height: (110 - 6) / 2
                    radius: Gurim.raio(12, width, height)
                    color: clima.tom(0.06)
                    Rotulo {
                        x: 8
                        y: 8
                        width: parent.width - 16
                        horizontalAlignment: Text.AlignLeft
                        text: modelData.name
                        color: clima.tom(0.55)
                        font.pixelSize: 11
                    }
                    Rotulo {
                        x: 8
                        y: parent.height - 8 - 20
                        width: parent.width - 16
                        height: 20
                        horizontalAlignment: Text.AlignLeft
                        text: modelData.value
                        color: clima.tom(0.95)
                        font.pixelSize: 13
                        font.weight: Font.DemiBold
                    }
                }
            }
        }

        // A semana: um cartão por dia; o clique mostra as horas dele (mod 57049).
        Row {
            objectName: "diasDoClima"
            visible: clima.dados.valid
            width: parent.width
            spacing: 6
            Repeater {
                model: clima.dados.days
                Rectangle {
                    LuzDoCartao {}
                    id: dia
                    required property var modelData
                    required property int index
                    readonly property bool escolhido: index === clima.dados.chosenDay
                    width: (coluna.width - 6 * (clima.dados.days.length - 1)) / Math.max(1, clima.dados.days.length)
                    height: 118
                    radius: Gurim.raio(12, width, height)
                    color: clima.tom((escolhido ? 0.14 : 0.06) + (toqueNoDia.containsMouse ? 0.05 : 0))
                    border.width: escolhido ? 1.5 : 0
                    border.color: Qt.rgba(clima.destaque.r, clima.destaque.g, clima.destaque.b, 0.7)
                    Accessible.role: Accessible.Button
                    Accessible.name: modelData.name
                    Accessible.onPressAction: clima.dados.chooseDay(index)
                    Rotulo {
                        y: 8
                        width: parent.width
                        height: 18
                        text: dia.modelData.name
                        color: clima.tom(0.75)
                    }
                    CeuDoClima {
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: 30
                        tamanho: 32
                        icone: dia.modelData.icon
                        emoji: dia.modelData.emoji
                        escolha: clima.dados.icons
                        cor: clima.tom(0.9)
                    }
                    Rotulo {
                        y: 70
                        width: parent.width
                        height: 20
                        text: dia.modelData.high
                        color: clima.tom(0.95)
                        font.pixelSize: 13
                        font.weight: Font.DemiBold
                    }
                    Rotulo {
                        y: 92
                        width: parent.width
                        height: 18
                        text: dia.modelData.low
                        color: clima.tom(0.5)
                    }
                    MouseArea {
                        id: toqueNoDia
                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: {
                            clima.tocado()
                            clima.dados.chooseDay(dia.index)
                            horas.contentX = 0 // do começo dele (agora, para hoje)
                        }
                    }
                }
            }
        }

        // As horas do dia escolhido, oito por vez: a temperatura numa linha, o céu, o vento e a
        // hora (mod 57545-57613 e DrawHoursStrip 57622).
        Rectangle {
            LuzDoCartao {}
            visible: clima.dados.valid && clima.dados.hours.length >= 2
            width: parent.width
            height: 122
            radius: Gurim.raio(12, width, height)
            color: clima.tom(0.05)
            clip: true

            Flickable {
                id: horas
                objectName: "horasDoClima"
                anchors.fill: parent
                readonly property real colunaDaHora: width / Math.min(Math.max(1, clima.dados.hours.length), clima.horasAMostra)
                contentWidth: colunaDaHora * clima.dados.hours.length
                contentHeight: height
                flickableDirection: Flickable.HorizontalFlick
                boundsBehavior: Flickable.StopAtBounds
                // A roda passa duas horas por dente (mod 57030).
                WheelHandler {
                    onWheel: event => {
                        const delta = event.angleDelta.y !== 0 ? event.angleDelta.y : event.angleDelta.x
                        horas.contentX = Math.max(0, Math.min(horas.contentWidth - horas.width,
                                                              horas.contentX - delta / 120 * 2 * horas.colunaDaHora))
                    }
                }

                readonly property var temperaturas: clima.dados.hours.map(h => h.temperature)
                readonly property real menor: Math.min(...temperaturas)
                readonly property real maior: Math.max(...temperaturas)
                function altura(t) {
                    return 46 - 18 * (t - menor) / Math.max(maior - menor, 1)
                }

                Canvas {
                    id: linhaDasTemperaturas
                    width: horas.contentWidth
                    height: horas.height
                    onPaint: {
                        const ctx = getContext("2d")
                        ctx.reset()
                        const t = horas.temperaturas
                        if (t.length < 2)
                            return
                        ctx.strokeStyle = Qt.rgba(1, 0.78, 0.3, 0.9)
                        ctx.lineWidth = 1.5
                        ctx.beginPath()
                        for (let i = 0; i < t.length; i++) {
                            const x = horas.colunaDaHora * (i + 0.5)
                            if (i === 0)
                                ctx.moveTo(x, horas.altura(t[i]))
                            else
                                ctx.lineTo(x, horas.altura(t[i]))
                        }
                        ctx.stroke()
                    }
                    Connections {
                        target: horas
                        function onTemperaturasChanged() { linhaDasTemperaturas.requestPaint() }
                        function onColunaDaHoraChanged() { linhaDasTemperaturas.requestPaint() }
                    }
                }
                Repeater {
                    model: clima.dados.hours
                    Item {
                        id: hora
                        required property var modelData
                        required property int index
                        readonly property real ponto: horas.altura(modelData.temperature)
                        x: horas.colunaDaHora * index
                        width: horas.colunaDaHora
                        height: horas.height
                        Rotulo {
                            y: hora.ponto - 22
                            width: parent.width
                            height: 18
                            text: hora.modelData.text
                            color: clima.tom(0.9)
                        }
                        Rectangle {
                            LuzDoCartao {}
                            x: parent.width / 2 - 2.5
                            y: hora.ponto - 2.5
                            width: 5
                            height: 5
                            radius: 2.5
                            color: Gurim.legivel(Qt.rgba(1, 0.78, 0.3, 1))
                        }
                        CeuDoClima {
                            anchors.horizontalCenter: parent.horizontalCenter
                            y: 53
                            tamanho: 22
                            icone: hora.modelData.icon
                            emoji: hora.modelData.emoji
                            escolha: clima.dados.icons
                            cor: clima.tom(0.9)
                        }
                        Rotulo {
                            y: 80
                            width: parent.width
                            height: 17
                            text: hora.modelData.wind
                            color: clima.tom(0.6)
                            font.pixelSize: 11
                        }
                        Rotulo {
                            y: 98
                            width: parent.width
                            height: 18
                            text: hora.modelData.when
                            color: clima.tom(0.85)
                            font.weight: Font.DemiBold
                        }
                    }
                }
            }
            // Quanto do dia já passou na rolagem.
            Rectangle {
                LuzDoCartao {}
                visible: clima.dados.hours.length > clima.horasAMostra
                readonly property real trilho: parent.width - 24
                width: trilho * clima.horasAMostra / Math.max(1, clima.dados.hours.length)
                x: 12 + (trilho - width) * (horas.contentWidth > horas.width ? horas.contentX / (horas.contentWidth - horas.width) : 0)
                y: parent.height - 5
                height: 3
                radius: 1.5
                color: clima.tom(0.25)
            }
        }

        // A fonte dos dados (mod 57614).
        Rotulo {
            visible: clima.dados.valid
            width: parent.width
            height: 18
            text: qsTr("Dados do clima: Open-Meteo.com")
            color: clima.tom(0.3)
        }
    }
}
