// O mês do calendário: o título com a engrenagem das agendas e as setas, as iniciais dos
// dias da semana e seis semanas de dias. Hoje fica em um círculo da cor de hoje; o dia
// escolhido, em um anel; o número é da cor da agenda com evento no dia, ou verde no feriado,
// e um ponto marca o dia com evento. O clique em um dia o escolhe. Na troca de mês, o de
// antes sai e o novo entra deslizando para o lado da seta.
// Medidas do mod (CalendarPanel::Layout, DrawMonth, linhas 37630 a 39906), a 100%.
import QtQuick
import Ilha
import "gurim.js" as Gurim

Item {
    id: mes

    // CalendarModel.
    required property QtObject dados
    property color cor: "white"
    property string fonte
    // A engrenagem à esquerda das setas abre as agendas; vira seta de volta nelas.
    property bool comEngrenagem: true
    property bool nasAgendas: false
    signal engrenagem()
    // O nível das animações (molas::Level).
    property int nivel: 0

    // A troca de mês: `deslize` vai de 1 a 0 em 0,45 s, com um pouco de pulo; o título e os
    // dias do de antes saem na direção da seta e somem, os do novo entram dela e aparecem,
    // a 0,6 da largura do painel (mod: m_slide, 37516; ChangeMonth, 37874; AnimateContents,
    // 37702; DrawCalendar, 38954-38966).
    Mola {
        id: deslize
        target: 0
        seconds: 0.45
        damping: 0.85
        level: mes.nivel
    }
    readonly property bool animando: deslize.moving
    function avancar(segundos) {
        deslize.advance(segundos)
    }
    // O painel abriu ou fechou: o mês parado (mod: CalendarPanel::Open, 37681).
    function para() {
        deslize.value = 0
    }
    // A largura do painel: o mês e o espaço de 16 dos dois lados (mod: kPanelPadding, 14908).
    readonly property real distancia: (width + 2 * 16) * 0.6
    property int direcao: 1
    // O mês à mostra e o que sai: índice, título e dias.
    property var mostrado: null
    property var deAntes: null
    readonly property bool deslizando: deslize.value > 0.001 && deAntes !== null
    // O de antes é o que estava à mostra, ou, com o deslize ainda no começo, o que já saía.
    function acompanha() {
        const agora = {indice: dados.monthIndex, titulo: dados.title, dias: dados.days}
        if (mostrado !== null && agora.indice !== mostrado.indice && nivel < 2) {
            if (deslize.value < 0.5)
                deAntes = mostrado
            direcao = agora.indice > mostrado.indice ? 1 : -1
            deslize.value = 1
        }
        mostrado = agora
    }
    Component.onCompleted: acompanha()
    Connections {
        target: mes.dados
        function onMonthChanged() { mes.acompanha() }
    }

    readonly property int vaga: 36
    readonly property real alturaDoTitulo: vaga * 1.2
    readonly property real alturaDosDiasDaSemana: vaga * 0.8
    readonly property real topoDaGrade: alturaDoTitulo + alturaDosDiasDaSemana
    readonly property color verde: Gurim.legivel("#33C759")

    implicitWidth: 7 * vaga
    implicitHeight: nasAgendas ? alturaDoTitulo : topoDaGrade + 6 * vaga
    // Os meses deslizando, recortados no mês.
    clip: true

    component Escrito: Text {
        color: mes.cor
        font.family: mes.fonte
        font.pixelSize: 13
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    component Titulo: Escrito {
        property real deslocamento: 0
        x: mes.vaga * 0.2 + deslocamento
        width: mes.width - (mes.comEngrenagem ? 3 : 2) * mes.vaga - mes.vaga * 0.2
        height: mes.alturaDoTitulo
        horizontalAlignment: Text.AlignLeft
        font.pixelSize: 15
        font.weight: Font.Bold
        // "Novembro de 2026" não cabe nos 137 px a 15 px: a letra diminui até caber.
        fontSizeMode: Text.HorizontalFit
        minimumPixelSize: 11
        elide: Text.ElideRight
    }
    Titulo {
        visible: mes.deslizando && !mes.nasAgendas
        deslocamento: -mes.direcao * (1 - deslize.value) * mes.distancia
        text: mes.deAntes ? mes.deAntes.titulo : ""
        opacity: 0.95 * deslize.value
    }
    Titulo {
        objectName: "tituloDoMes"
        deslocamento: mes.direcao * deslize.value * mes.distancia
        text: mes.nasAgendas ? qsTr("Agendas") : mes.dados.title
        opacity: 0.95 * (1 - deslize.value)
    }
    // O clique no título volta a hoje (mod: o título do mês, 39984), no lugar dele, parado:
    // o título que entra passa por cima das setas.
    Item {
        x: mes.vaga * 0.2
        width: mes.width - (mes.comEngrenagem ? 3 : 2) * mes.vaga - x
        height: mes.alturaDoTitulo
        TapHandler {
            enabled: !mes.nasAgendas
            onTapped: mes.dados.showToday()
        }
    }

    component Botao: Item {
        id: botao
        property string icone
        signal clicado()

        width: mes.vaga
        height: mes.alturaDoTitulo
        Accessible.role: Accessible.Button
        Accessible.onPressAction: clicado()

        HoverHandler {
            id: mouse
        }
        TapHandler {
            onTapped: botao.clicado()
        }
        Rectangle {
            LuzDoCartao {}
            anchors.fill: parent
            anchors.margins: mes.vaga * 0.18
            radius: height / 2
            color: Qt.alpha(mes.cor, 0.16)
            visible: mouse.hovered
        }
        Icone {
            anchors.centerIn: parent
            tamanho: 12
            opacity: 0.9
            cor: mes.cor
            nome: botao.icone
        }
    }

    Botao {
        objectName: "engrenagemDasAgendas"
        visible: mes.comEngrenagem
        x: parent.width - (mes.nasAgendas ? 1 : 3) * mes.vaga
        icone: mes.nasAgendas ? "back" : "settings"
        Accessible.name: mes.nasAgendas ? qsTr("Voltar ao mês") : qsTr("Agendas")
        onClicado: mes.engrenagem()
    }
    Botao {
        objectName: "mesAnterior"
        visible: !mes.nasAgendas
        x: parent.width - 2 * mes.vaga
        icone: "chevron-left"
        Accessible.name: qsTr("Mês anterior")
        onClicado: mes.dados.previousMonth()
    }
    Botao {
        objectName: "proximoMes"
        visible: !mes.nasAgendas
        x: parent.width - mes.vaga
        icone: "chevron-right"
        Accessible.name: qsTr("Próximo mês")
        onClicado: mes.dados.nextMonth()
    }

    Row {
        y: mes.alturaDoTitulo
        visible: !mes.nasAgendas
        Repeater {
            model: mes.dados.weekdays
            Escrito {
                required property string modelData
                width: mes.vaga
                height: mes.alturaDosDiasDaSemana
                text: modelData
                opacity: 0.75
                font.weight: Font.DemiBold
            }
        }
    }

    // Um dia: hoje em um círculo, o escolhido em um anel, o ponto do dia com evento. O desenho
    // desliza; o dia, onde se clica, fica parado, como no mod (o clique pelo Layout, 39999).
    component Dia: Item {
        id: dia
        required property var modelData
        property real deslocamento: 0
        width: mes.vaga
        height: mes.vaga
        Item {
            x: dia.deslocamento
            width: dia.width
            height: dia.height
            Rectangle {
                anchors.centerIn: parent
                width: mes.vaga * 0.8
                height: width
                radius: width / 2
                color: dia.modelData.today ? mes.dados.todayColor : "transparent"
                border.width: dia.modelData.selected && !dia.modelData.today ? 1.5 : 0
                border.color: Qt.alpha(mes.cor, 0.5)
                visible: dia.modelData.today || dia.modelData.selected
            }
            Escrito {
                anchors.fill: parent
                text: dia.modelData.day
                color: dia.modelData.today ? mes.dados.todayInk
                    : dia.modelData.color.valid ? dia.modelData.color
                    : dia.modelData.holiday ? mes.verde : mes.cor
                opacity: dia.modelData.today ? 1 : dia.modelData.inMonth ? 0.9 : 0.55
                font.weight: Font.DemiBold
            }
            // O ponto do dia com evento.
            Rectangle {
                objectName: "pontoDoDia"
                visible: dia.modelData.hasEvents && !dia.modelData.today
                anchors.horizontalCenter: parent.horizontalCenter
                y: parent.height - 7
                width: 4
                height: 4
                radius: 2
                color: dia.modelData.color.valid ? dia.modelData.color : "#FF453A"
                opacity: dia.modelData.inMonth ? 0.9 : 0.55
            }
        }
    }
    // Os dias do de antes só existem enquanto saem: sem nomes nem cliques.
    Grid {
        y: mes.topoDaGrade
        opacity: deslize.value
        visible: mes.deslizando && !mes.nasAgendas
        columns: 7
        Repeater {
            model: mes.deslizando ? mes.deAntes.dias : []
            Dia {
                deslocamento: -mes.direcao * (1 - deslize.value) * mes.distancia
            }
        }
    }
    Grid {
        y: mes.topoDaGrade
        opacity: 1 - deslize.value
        visible: !mes.nasAgendas
        columns: 7
        Repeater {
            model: mes.dados.days
            Dia {
                required property int index
                deslocamento: mes.direcao * deslize.value * mes.distancia
                objectName: "dia-" + index
                Accessible.role: Accessible.Button
                Accessible.name: modelData.day
                Accessible.onPressAction: mes.dados.selectDay(index)

                TapHandler {
                    onTapped: mes.dados.selectDay(parent.index)
                }
            }
        }
    }
}
