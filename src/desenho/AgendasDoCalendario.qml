// A vista da engrenagem do calendário (mod: 39324 a 39630): as agendas .ics, cada uma com a
// sua cor (o clique no ponto troca), o estado e o "x"; o campo do link ou do caminho; a cor
// de hoje; o prazo para esconder os passados; e apagar os eventos passados, com um segundo
// clique em até 4 segundos.
import QtQuick
import QtQuick.Dialogs
import QtQuick.Templates as T
import "seletores.js" as Seletores
import "gurim.js" as Gurim

Column {
    id: vista

    required property QtObject dados
    property color cor: "white"
    property string fonte

    readonly property color azul: "#0A85FF"
    // A agenda cuja cor está sendo escolhida; -1 a cor de hoje.
    property int corDe: -1
    property bool confirmando: false

    width: parent ? parent.width : 252
    spacing: 6
    // A vista some com o painel: o seletor, desenhado por cima da superfície, vai junto.
    onVisibleChanged: if (!visible && dialogo.item) dialogo.item.close()

    component Escrito: Text {
        color: vista.cor
        font.family: vista.fonte
        font.pixelSize: 12 // 12,5 no mod; o Qt só aceita px inteiros
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    component Capsula: Rectangle {
        LuzDoCartao {}
        id: capsula
        property string texto
        property bool ligada: false
        property color ponto: "transparent"
        signal clicada()
        height: 26
        width: rotulo.implicitWidth + 22 + (ponto.a > 0 ? 14 : 0)
        radius: height / 2
        color: ligada ? vista.azul : Qt.alpha(vista.cor, mouse.hovered ? 0.16 : 0.1)
        Accessible.role: Accessible.Button
        Accessible.name: texto
        Accessible.onPressAction: clicada()
        Rectangle {
            visible: capsula.ponto.a > 0
            x: 10
            anchors.verticalCenter: parent.verticalCenter
            width: 9
            height: 9
            radius: 4.5
            color: capsula.ponto
        }
        Escrito {
            id: rotulo
            anchors.verticalCenter: parent.verticalCenter
            x: capsula.ponto.a > 0 ? 25 : 11
            text: capsula.texto
            color: capsula.ligada ? Gurim.sobre(vista.azul) : vista.cor
            font.weight: Font.DemiBold
        }
        HoverHandler {
            id: mouse
        }
        TapHandler {
            onTapped: capsula.clicada()
        }
    }
    component Titulo: Escrito {
        width: vista.width
        height: 26
        opacity: 0.75
        font.pixelSize: 11 // 11,5 no mod
        font.weight: Font.DemiBold
    }

    // O seletor de cor de uma agenda (`de`, o índice) ou da cor de hoje (-1).
    function abreSeletor(de, cor) {
        corDe = de
        dialogo.active = true
        dialogo.item.selectedColor = cor
        dialogo.item.open()
        Seletores.alargaOsBotoes(T.Overlay.overlay)
    }
    function estado(linha) {
        return linha.status === 0 ? qsTr("Lendo…")
            : linha.status === 1 ? qsTr("Não é um link .ics (Google: Endereço secreto no formato iCal)")
            : linha.status === 2 ? qsTr("Não foi possível ler")
            : qsTr("%1 eventos").arg(linha.count)
    }

    Escrito {
        objectName: "nenhumaAgenda"
        visible: vista.dados.agendaRows.length === 0
        width: parent.width
        wrapMode: Text.Wrap
        elide: Text.ElideNone
        text: qsTr("Nenhuma agenda ainda. Cole um link .ics (Google Agenda: Configurações, a sua agenda, "
                   + "Endereço secreto no formato iCal) ou o caminho de um arquivo.")
        opacity: 0.75
        font.pixelSize: 11 // 11,5 no mod
    }

    Repeater {
        model: vista.dados.agendaRows
        Item {
            id: agenda
            required property var modelData
            required property int index
            objectName: "agenda-" + index
            width: vista.width
            height: 40
            Rectangle {
                objectName: "corDaAgenda-" + agenda.index
                x: 4
                anchors.verticalCenter: parent.verticalCenter
                width: 12
                height: 12
                radius: Gurim.raio(6, width, height)
                color: agenda.modelData.color
                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Cor da agenda")
                TapHandler {
                    onTapped: vista.abreSeletor(agenda.index, agenda.modelData.color)
                }
            }
            Escrito {
                x: 24
                y: 3
                width: parent.width - x - 28
                height: 18
                text: agenda.modelData.name
                font.weight: Font.DemiBold
            }
            Escrito {
                objectName: "estadoDaAgenda-" + agenda.index
                x: 24
                y: 20
                width: parent.width - x - 28
                height: 16
                text: vista.estado(agenda.modelData)
                opacity: 0.75
                font.pixelSize: 11
            }
            Item {
                objectName: "tirarAgenda-" + agenda.index
                anchors.right: parent.right
                width: 26
                height: parent.height
                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Tirar a agenda")
                Accessible.onPressAction: vista.dados.removeAgenda(agenda.index)
                TapHandler {
                    onTapped: vista.dados.removeAgenda(agenda.index)
                }
                Icone {
                    anchors.centerIn: parent
                    tamanho: 10
                    cor: vista.cor
                    opacity: 0.75
                    nome: "close"
                }
            }
        }
    }

    Row {
        spacing: 6
        Rectangle {
            LuzDoCartao {}
            width: vista.width - adicionar.width - 6
            height: 30
            radius: Gurim.raio(6, width, height)
            color: Qt.alpha(vista.cor, 0.08)
            border.width: 1
            border.color: endereco.activeFocus ? vista.azul : Qt.alpha(vista.cor, 0.1)
            Escrito {
                anchors.fill: endereco
                text: qsTr("Link ou caminho do .ics")
                opacity: 0.75
                visible: endereco.text.length === 0
            }
            TextInput {
                id: endereco
                objectName: "enderecoDaAgenda"
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                verticalAlignment: TextInput.AlignVCenter
                clip: true
                color: vista.cor
                selectionColor: vista.azul
                font.family: vista.fonte
                font.pixelSize: 12 // 12,5 no mod; o Qt só aceita px inteiros
                Accessible.role: Accessible.EditableText
                Accessible.name: qsTr("Link ou caminho do .ics")
                onAccepted: adicionar.clicada()
            }
        }
        Capsula {
            id: adicionar
            objectName: "adicionarAgenda"
            anchors.verticalCenter: parent.verticalCenter
            texto: qsTr("Adicionar")
            ligada: true
            onClicada: {
                vista.dados.addAgenda(endereco.text)
                if (vista.dados.agendaError === "")
                    endereco.text = ""
            }
        }
    }
    Escrito {
        objectName: "erroDaAgenda"
        visible: vista.dados.agendaError !== ""
        width: parent.width
        height: 18
        text: vista.dados.agendaError
        color: Gurim.legivel("#FF9F0A")
        font.pixelSize: 11 // 11,5 no mod
    }

    Titulo {
        text: qsTr("Cor de hoje")
    }
    // As três cápsulas passam dos 252 px em português: a que não cabe desce.
    Flow {
        width: vista.width
        spacing: 6
        Capsula {
            objectName: "hojeVermelho"
            texto: qsTr("Vermelho")
            ponto: "#FF453A"
            ligada: vista.dados.todayChoice === 0
            onClicada: vista.dados.chooseTodayColor(0)
        }
        Capsula {
            objectName: "hojeDestaque"
            texto: qsTr("Destaque")
            ponto: vista.dados.todayChoice === 1 ? vista.dados.todayColor : Qt.alpha(vista.cor, 0.5)
            ligada: vista.dados.todayChoice === 1
            onClicada: vista.dados.chooseTodayColor(1)
        }
        Capsula {
            objectName: "hojeEscolhida"
            texto: qsTr("Escolher")
            ponto: vista.dados.customTodayColor
            ligada: vista.dados.todayChoice === 2
            onClicada: vista.abreSeletor(-1, vista.dados.customTodayColor)
        }
    }

    Titulo {
        text: qsTr("Ocultar eventos passados depois de")
    }
    Flow {
        width: vista.width
        spacing: 6
        Repeater {
            model: [qsTr("Nunca"), qsTr("1 dia"), qsTr("7 dias"), qsTr("30 dias")]
            Capsula {
                required property string modelData
                required property int index
                objectName: "ocultarDepois-" + index
                texto: modelData
                ligada: vista.dados.hidePastAfter === index
                onClicada: vista.dados.chooseHidePastAfter(index)
            }
        }
    }

    Escrito {
        objectName: "contagemDeEventos"
        readonly property bool quaseCheio: vista.dados.eventCount > vista.dados.maxEvents - 20
        width: parent.width
        height: 24
        text: qsTr("%1 de %2 eventos").arg(vista.dados.eventCount).arg(vista.dados.maxEvents)
              + (quaseCheio ? qsTr(" · quase cheio") : "")
        color: quaseCheio ? Gurim.legivel("#FF9F0A") : vista.cor
        opacity: quaseCheio ? 1 : 0.7
        font.pixelSize: 11 // 11,5 no mod
    }
    Capsula {
        objectName: "apagarPassados"
        visible: vista.dados.pastEventCount > 0
        texto: vista.confirmando ? qsTr("Apagar %1 eventos passados?").arg(vista.dados.pastEventCount)
                                 : qsTr("Apagar eventos passados")
        color: vista.confirmando ? "#FF453A" : Qt.alpha(vista.cor, 0.1)
        onClicada: {
            if (vista.confirmando) {
                vista.dados.deletePastEvents()
                vista.confirmando = false
            } else {
                vista.confirmando = true
                confirmacao.restart()
            }
        }
        Timer {
            id: confirmacao
            interval: 4000
            onTriggered: vista.confirmando = false
        }
    }

    // O seletor de cor, só carregado no primeiro pedido (um clique do usuário). Desenhado
    // dentro da superfície do painel: em janela própria, nativa ou do Qt, ele abriria na
    // camada normal, por baixo da superfície (camada de cima do layer-shell), sem mouse nem
    // teclado, e o painel ficaria preso ao modal.
    Loader {
        id: dialogo
        active: false
        sourceComponent: ColorDialog {
            options: ColorDialog.DontUseNativeDialog
            popupType: T.Popup.Item
            title: vista.corDe < 0 ? qsTr("Cor de hoje") : qsTr("Cor da agenda")
            onAccepted: {
                if (vista.corDe < 0)
                    vista.dados.chooseCustomTodayColor(selectedColor)
                else
                    vista.dados.recolorAgenda(vista.corDe, selectedColor)
            }
        }
    }
}
