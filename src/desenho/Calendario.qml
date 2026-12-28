// O conteúdo do painel do calendário: a hora grande e a data por extenso, o mês, e sob ele
// os eventos do dia escolhido com "+  Novo evento", os próximos eventos e os próximos
// feriados. A engrenagem do mês troca o que fica sob o título pelas agendas.
// Com "Eventos no calendário" desligado, só a hora e o mês.
// Medidas do mod (CalendarPanel::Prepare, Layout, DrawCalendar e DrawMonth, linhas 37630 a
// 39906), em pixels a 100%.
import QtQuick
import "gurim.js" as Gurim

Item {
    id: calendario

    // CalendarModel.
    required property QtObject dados
    // A cor do texto da ilha.
    property color cor: "white"
    property bool nasAgendas: false
    // WorldClocksModel (ou nada): os relógios de outras cidades, o botão deles e o editor.
    property QtObject relogios: null
    readonly property bool nosRelogios: relogios !== null && relogios.editing && !nasAgendas
    // O nível das animações (molas::Level).
    property int nivel: 0
    // A troca de mês desliza; a superfície dos painéis a avança.
    readonly property bool animando: mes.animando
    function avancar(segundos) {
        mes.avancar(segundos)
    }
    // Um toque nele: o painel aberto pelo mouse parado passa a ficar aberto.
    signal tocado()
    PointHandler {
        onActiveChanged: if (active) calendario.tocado()
    }
    // O painel abriu ou fechou: reabre no mês parado, e o rascunho do editor de evento vai
    // embora.
    function fecha() {
        nasAgendas = false
        eventos.editando = ""
        mes.para()
    }

    readonly property int vaga: 36
    readonly property int alturaDoRelogio: 74

    implicitWidth: 7 * vaga
    implicitHeight: alturaDoRelogio + mes.implicitHeight + 6 + (sobOMes.visible ? sobOMes.implicitHeight : 0)

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    component Escrito: Text {
        color: calendario.cor
        font.family: inter.font.family
        font.pixelSize: 13
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    Escrito {
        objectName: "horaGrande"
        width: parent.width
        height: calendario.alturaDoRelogio * 0.62
        text: calendario.dados.timeText
        opacity: 0.97
        font.pixelSize: 34
        font.weight: Font.DemiBold
        font.features: { "tnum": 1 } // algarismos da mesma largura: a hora não treme
    }
    Escrito {
        objectName: "dataPorExtenso"
        y: calendario.alturaDoRelogio * 0.62
        width: parent.width
        height: calendario.alturaDoRelogio - 8 - y
        verticalAlignment: Text.AlignTop
        text: calendario.dados.dateText
        opacity: 0.75
        elide: Text.ElideRight
    }
    Rectangle {
        y: calendario.alturaDoRelogio - 1
        width: parent.width
        height: 1
        color: Qt.alpha(calendario.cor, 0.1)
    }

    Mes {
        id: mes
        y: calendario.alturaDoRelogio
        width: parent.width
        dados: calendario.dados
        cor: calendario.cor
        fonte: inter.font.family
        nasAgendas: calendario.nasAgendas
        nivel: calendario.nivel
        onEngrenagem: {
            calendario.nasAgendas = !calendario.nasAgendas
            if (calendario.relogios !== null)
                calendario.relogios.editing = false
        }
    }

    Column {
        id: sobOMes
        objectName: "sobOMes"
        y: calendario.alturaDoRelogio + mes.implicitHeight + 6
        width: parent.width
        visible: calendario.nasAgendas || calendario.nosRelogios || calendario.dados.showEvents
                 || (calendario.relogios !== null && calendario.relogios.wanted)

        AgendasDoCalendario {
            visible: calendario.nasAgendas
            dados: calendario.dados
            cor: calendario.cor
            fonte: inter.font.family
        }
        RelogiosDoCalendario {
            objectName: "editorDosRelogios"
            visible: calendario.nosRelogios
            dados: calendario.relogios
            cor: calendario.cor
            fonte: inter.font.family
        }
        EventosDoDia {
            id: eventos
            visible: !calendario.nasAgendas && !calendario.nosRelogios && calendario.dados.showEvents
            dados: calendario.dados
            cor: calendario.cor
            fonte: inter.font.family
        }
        Proximos {
            objectName: "proximosEventos"
            visible: !calendario.nasAgendas && !calendario.nosRelogios && calendario.dados.showEvents && mostradas.length > 0
            dados: calendario.dados
            titulo: qsTr("Próximos eventos")
            linhas: calendario.dados.upcoming
            cor: calendario.cor
            fonte: inter.font.family
        }
        Proximos {
            objectName: "proximosFeriados"
            visible: !calendario.nasAgendas && !calendario.nosRelogios && calendario.dados.showEvents && mostradas.length > 0
            dados: calendario.dados
            titulo: qsTr("Próximos feriados")
            linhas: calendario.dados.upcomingHolidays
            cor: calendario.cor
            fonte: inter.font.family
        }

        // O caminho para o editor dos relógios (no mod o clique no item deles; aqui também com eles
        // dentro do relógio, sem item para clicar).
        Rectangle {
            LuzDoCartao {}
            objectName: "botaoDosRelogios"
            visible: !calendario.nasAgendas && !calendario.nosRelogios && calendario.relogios !== null && calendario.relogios.wanted
            width: parent.width
            height: 32
            radius: Gurim.raio(8, width, height)
            color: Qt.alpha(calendario.cor, botao.hovered ? 0.16 : 0.1)
            Accessible.role: Accessible.Button
            Accessible.name: qsTr("Relógios mundiais")
            Accessible.onPressAction: calendario.relogios.editing = true
            HoverHandler {
                id: botao
            }
            TapHandler {
                onTapped: calendario.relogios.editing = true
            }
            Icone {
                x: 10
                anchors.verticalCenter: parent.verticalCenter
                tamanho: 14
                cor: calendario.cor
                nome: "world-clocks"
            }
            Escrito {
                x: 32
                height: parent.height
                horizontalAlignment: Text.AlignLeft
                text: qsTr("Relógios mundiais")
                font.weight: Font.DemiBold
            }
        }
    }
}
