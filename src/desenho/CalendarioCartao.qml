// O calendário em cartão ("Calendário com o dia grande", mod: 37927 a 38040 e 38543 a
// 38819): à esquerda o dia escolhido grande (dia da semana, mês, o número e a semana, com o
// feriado do dia), no meio o mês, e à direita o botão das agendas, os eventos do dia e os
// próximos. Sem a hora grande e sem "+  Novo evento". Coluna da esquerda de 160 px e da
// direita de 190 px. Os botões de alarme e de timer do mod ficam de fora: esses itens não
// fazem parte do núcleo.
import QtQuick
import "gurim.js" as Gurim

Item {
    id: cartao

    required property QtObject dados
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
        onActiveChanged: if (active) cartao.tocado()
    }
    // O painel abriu ou fechou: reabre no mês parado (o cartão não tem editor de evento).
    function fecha() {
        nasAgendas = false
        mes.para()
    }

    function mostraORelogios() {
        nasAgendas = false
        relogios.editing = true
    }

    readonly property int esquerda: 160
    readonly property int direita: 190
    readonly property int espaco: 16

    implicitWidth: esquerda + espaco + mes.implicitWidth + 2 * espaco + 1 + direita
    implicitHeight: Math.max(mes.implicitHeight + (nasAgendas ? agendas.implicitHeight + 6 : nosRelogios ? editor.implicitHeight + 6 : 0),
                             lado.implicitHeight, colunaDaDireita.implicitHeight)

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    component Escrito: Text {
        color: cartao.cor
        font.family: inter.font.family
        font.pixelSize: 13
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    Column {
        id: lado
        width: cartao.esquerda
        height: cartao.implicitHeight
        Item { width: 1; height: 24 }
        Escrito {
            objectName: "diaDaSemanaGrande"
            width: parent.width
            height: 22
            text: cartao.dados.selectedWeekday
            font.pixelSize: 15
            font.weight: Font.Bold
        }
        Escrito {
            width: parent.width
            height: 20
            text: cartao.dados.selectedMonth
            opacity: 0.75
        }
        Escrito {
            objectName: "diaGrande"
            width: parent.width
            height: 84
            text: cartao.dados.selectedDay
            font.pixelSize: 64
            font.weight: Font.DemiBold
            font.features: { "tnum": 1 }
        }
    }
    Column {
        anchors.bottom: lado.bottom
        anchors.bottomMargin: 8
        width: cartao.esquerda
        Escrito {
            width: parent.width
            height: 18
            text: qsTr("Semana %1").arg(cartao.dados.selectedWeek)
            opacity: 0.75
            font.pixelSize: 11 // 11,5 no mod
        }
        Escrito {
            objectName: "feriadoDoDia"
            width: parent.width
            height: 18
            visible: text !== ""
            text: cartao.dados.selectedHoliday
            color: "#33C759"
            font.pixelSize: 11 // 11,5 no mod
        }
    }

    Mes {
        id: mes
        x: cartao.esquerda + cartao.espaco
        dados: cartao.dados
        cor: cartao.cor
        fonte: inter.font.family
        comEngrenagem: cartao.nasAgendas
        nasAgendas: cartao.nasAgendas
        nivel: cartao.nivel
        onEngrenagem: cartao.nasAgendas = false
    }
    RelogiosDoCalendario {
        id: editor
        objectName: "editorDosRelogios"
        visible: cartao.nosRelogios
        x: mes.x
        y: mes.implicitHeight + 6
        width: mes.implicitWidth
        dados: cartao.relogios
        cor: cartao.cor
        fonte: inter.font.family
    }
    AgendasDoCalendario {
        id: agendas
        visible: cartao.nasAgendas
        x: mes.x
        y: mes.implicitHeight + 6
        width: mes.implicitWidth
        dados: cartao.dados
        cor: cartao.cor
        fonte: inter.font.family
    }

    Rectangle {
        x: mes.x + mes.implicitWidth + cartao.espaco
        width: 1
        height: cartao.implicitHeight
        color: Qt.alpha(cartao.cor, 0.1)
    }

    Column {
        id: colunaDaDireita
        x: cartao.implicitWidth - cartao.direita
        width: cartao.direita
        spacing: 8

        Rectangle {
            LuzDoCartao {}
            objectName: "botaoDasAgendas"
            width: parent.width
            height: 32
            radius: Gurim.raio(8, width, height)
            color: Qt.alpha(cartao.cor, botao.hovered || cartao.nasAgendas ? 0.16 : 0.1)
            Accessible.role: Accessible.Button
            Accessible.name: qsTr("Agendas")
            Accessible.onPressAction: cartao.nasAgendas = !cartao.nasAgendas
            HoverHandler {
                id: botao
            }
            TapHandler {
                onTapped: cartao.nasAgendas = !cartao.nasAgendas
            }
            Icone {
                x: 10
                anchors.verticalCenter: parent.verticalCenter
                tamanho: 14
                cor: cartao.cor
                nome: "settings"
            }
            Escrito {
                x: 32
                height: parent.height
                text: qsTr("Agendas")
                font.weight: Font.DemiBold
            }
        }

        Rectangle {
            LuzDoCartao {}
            objectName: "botaoDosRelogios"
            visible: cartao.relogios !== null && cartao.relogios.wanted
            width: parent.width
            height: 32
            radius: Gurim.raio(8, width, height)
            color: Qt.alpha(cartao.cor, botaoDosRelogios.hovered || cartao.nosRelogios ? 0.16 : 0.1)
            Accessible.role: Accessible.Button
            Accessible.name: qsTr("Relógios mundiais")
            Accessible.onPressAction: cartao.mostraORelogios()
            HoverHandler {
                id: botaoDosRelogios
            }
            TapHandler {
                onTapped: cartao.mostraORelogios()
            }
            Icone {
                x: 10
                anchors.verticalCenter: parent.verticalCenter
                tamanho: 14
                cor: cartao.cor
                nome: "world-clocks"
            }
            Escrito {
                x: 32
                height: parent.height
                text: qsTr("Relógios mundiais")
                font.weight: Font.DemiBold
            }
        }

        Column {
            width: parent.width
            visible: cartao.dados.showEvents
            Escrito {
                width: parent.width
                height: 24
                horizontalAlignment: Text.AlignLeft
                text: cartao.dados.dayTitle
                opacity: 0.75
                font.pixelSize: 11 // 11,5 no mod
                font.weight: Font.DemiBold
            }
            EventosDoDia {
                width: parent.width
                dados: cartao.dados
                cor: cartao.cor
                fonte: inter.font.family
                compacto: true
            }
            Proximos {
                visible: mostradas.length > 0
                dados: cartao.dados
                titulo: qsTr("Próximos eventos")
                linhas: cartao.dados.upcoming
                limite: 3
                cor: cartao.cor
                fonte: inter.font.family
            }
            Proximos {
                visible: mostradas.length > 0
                dados: cartao.dados
                titulo: qsTr("Próximos feriados")
                linhas: cartao.dados.upcomingHolidays
                limite: 3
                cor: cartao.cor
                fonte: inter.font.family
            }
        }
    }
}
