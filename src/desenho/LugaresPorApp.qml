// "Posição e ícones por app" (aba Posição): cada app com lugar próprio tem a sua grade, os
// seus ícones, o seu relógio, a mídia, a ordem, a borda e o tamanho; os apps usados há pouco entram
// com um clique (mod: a vista AppPlaces, 82946). Tudo passa pelo catálogo, que grava na lista do
// estilo (appPlaces, appPlacesFixed ou appPlacesBar); nos estilos Fixo e Barra não há grade, borda
// nem tamanho (mod: AppPlaceKeepsSpot, 44092).
import QtQuick
import "gurim.js" as Gurim

Column {
    id: lista

    required property QtObject catalogo
    property bool inerte: false

    readonly property var apps: { catalogo.revision; return catalogo.appPlaces() }
    readonly property var recentes: { catalogo.revision; return catalogo.recentApps() }

    spacing: 8
    topPadding: 8

    // Uma pílula que liga e desliga (mod: AppItemChip).
    component Escolha: Rectangle {
        id: escolha
        property string texto
        property bool ligada: false
        signal alternada()
        objectName: "escolha:" + texto
        width: rotulo.implicitWidth + 16
        height: 22
        radius: Gurim.raio(11, width, height)
        color: ligada ? Gurim.destaque() : Gurim.veu(0.08)
        Texto {
            id: rotulo
            anchors.centerIn: parent
            text: escolha.texto
            color: escolha.ligada ? Gurim.sobre(Gurim.destaque()) : Gurim.tinta()
            font.pixelSize: 12
        }
        MouseArea {
            anchors.fill: parent
            enabled: !lista.inerte
            onClicked: escolha.alternada()
        }
        Accessible.role: Accessible.CheckBox
        Accessible.name: texto
        Accessible.checked: ligada
        Accessible.onPressAction: alternada()
    }

    Repeater {
        model: lista.apps

        Row {
            id: app
            required property var modelData
            required property int index
            objectName: "app:" + modelData.app
            spacing: 8

            GradeDePosicao {
                visible: app.modelData.spot
                objectName: "grade:" + app.modelData.app
                nome: app.modelData.app
                lugar: app.modelData.place
                inerte: lista.inerte
                onEscolhido: ponto => lista.catalogo.setAppPlace(app.index, ponto)
            }
            Column {
                spacing: 4
                Texto {
                    text: app.modelData.app
                    font.pixelSize: 12
                }
                Flow {
                    width: lista.width - (app.modelData.spot ? 54 + 8 : 0) - 30
                    spacing: 4
                    // Um interruptor por grupo da pílula (mod: AppItemChip, 90364): aceso, o grupo
                    // aparece com este app em foco; apagado, fica escondido.
                    Repeater {
                        model: app.modelData.chips
                        Escolha {
                            required property var modelData
                            objectName: "grupo:" + app.modelData.app + ":" + modelData.group
                            texto: modelData.name
                            ligada: modelData.on
                            onAlternada: lista.catalogo.toggleAppGroup(app.index, modelData.group)
                        }
                    }
                    Escolha { texto: qsTr("Segundos"); ligada: app.modelData.seconds; onAlternada: lista.catalogo.toggleAppClock(app.index, 0) }
                    Escolha { texto: qsTr("Dia da semana"); ligada: app.modelData.weekday; onAlternada: lista.catalogo.toggleAppClock(app.index, 1) }
                    Escolha { texto: qsTr("Dia e mês"); ligada: app.modelData.date; onAlternada: lista.catalogo.toggleAppClock(app.index, 2) }
                    Escolha { texto: qsTr("Ano"); ligada: app.modelData.year; onAlternada: lista.catalogo.toggleAppClock(app.index, 3) }
                    Escolha { objectName: "meio:" + app.modelData.app; texto: qsTr("Relógio no meio"); ligada: app.modelData.center; onAlternada: lista.catalogo.toggleAppClockCenter(app.index) }
                    // A mídia do app: os botões e a capa com o título, os dele ou os de todos (mod: 90386).
                    Escolha { objectName: "botoes:" + app.modelData.app; texto: qsTr("Botões da mídia"); ligada: app.modelData.mediaButtons; onAlternada: lista.catalogo.toggleAppMedia(app.index, 0) }
                    Escolha { objectName: "titulo:" + app.modelData.app; texto: qsTr("Capa e título"); ligada: app.modelData.mediaTitle; onAlternada: lista.catalogo.toggleAppMedia(app.index, 1) }
                }
                // A ordem dos itens do app na pílula: cada um com as setas para trás e para a frente, e a
                // volta à ordem de todos (mod: a tira de cada app, 78225 e LayoutOrderChips).
                Flow {
                    width: lista.width - (app.modelData.spot ? 54 + 8 : 0) - 30
                    spacing: 4
                    Repeater {
                        model: app.modelData.order
                        Row {
                            id: item
                            required property var modelData
                            required property int index
                            spacing: 2
                            Texto {
                                objectName: "antes:" + app.modelData.app + ":" + item.modelData.group
                                visible: item.index > 0
                                text: "‹"
                                font.pixelSize: 14
                                Accessible.role: Accessible.Button
                                Accessible.name: qsTr("%1 para trás").arg(item.modelData.name)
                                Accessible.onPressAction: lista.catalogo.moveAppItem(app.index, item.modelData.group, -1)
                                MouseArea { anchors.fill: parent; anchors.margins: -4; enabled: !lista.inerte
                                    onClicked: lista.catalogo.moveAppItem(app.index, item.modelData.group, -1) }
                            }
                            Texto { text: item.modelData.name; font.pixelSize: 11; opacity: 0.8 }
                            Texto {
                                objectName: "depois:" + app.modelData.app + ":" + item.modelData.group
                                visible: item.index < app.modelData.order.length - 1
                                text: "›"
                                font.pixelSize: 14
                                Accessible.role: Accessible.Button
                                Accessible.name: qsTr("%1 para a frente").arg(item.modelData.name)
                                Accessible.onPressAction: lista.catalogo.moveAppItem(app.index, item.modelData.group, 1)
                                MouseArea { anchors.fill: parent; anchors.margins: -4; enabled: !lista.inerte
                                    onClicked: lista.catalogo.moveAppItem(app.index, item.modelData.group, 1) }
                            }
                        }
                    }
                    Escolha {
                        objectName: "ordemDeTodos:" + app.modelData.app
                        visible: app.modelData.ownOrder
                        texto: qsTr("Ordem de todos")
                        onAlternada: lista.catalogo.resetAppOrder(app.index)
                    }
                }
                // A distância das bordas e o tamanho da ilha com o app: só onde o estilo guarda o lugar
                // dele; voltar ao valor de todos apaga o próprio (mod: 90370-90376).
                Row {
                    visible: app.modelData.spot
                    spacing: 8
                    Deslizante {
                        objectName: "borda:" + app.modelData.app
                        width: (lista.width - 54 - 8 - 30 - 8) / 2
                        nome: qsTr("Borda")
                        minimo: 0; maximo: 48; passo: 2
                        padrao: app.modelData.gapUsual
                        valor: app.modelData.gap
                        unidade: qsTr(" px")
                        onMovido: v => lista.catalogo.setAppGap(app.index, v === app.modelData.gapUsual ? -1 : v)
                    }
                    Deslizante {
                        objectName: "tamanho:" + app.modelData.app
                        width: (lista.width - 54 - 8 - 30 - 8) / 2
                        nome: qsTr("Tamanho")
                        minimo: 70; maximo: 150; passo: 5
                        padrao: app.modelData.sizeUsual
                        valor: app.modelData.size
                        unidade: "%"
                        onMovido: v => lista.catalogo.setAppSize(app.index, v === app.modelData.sizeUsual ? -1 : v)
                    }
                }
            }
            Texto {
                objectName: "remover:" + app.modelData.app
                text: "×"
                font.pixelSize: 16
                opacity: 0.75
                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Remover %1").arg(app.modelData.app)
                Accessible.onPressAction: lista.catalogo.removeAppPlace(app.index)
                MouseArea {
                    anchors.fill: parent
                    anchors.margins: -6
                    enabled: !lista.inerte
                    onClicked: lista.catalogo.removeAppPlace(app.index)
                }
            }
        }
    }

    Texto {
        text: lista.recentes.length > 0 ? qsTr("Adicionar um app usado há pouco:")
            : qsTr("Use o app que quer à parte e volte aqui: ele aparece para adicionar")
        font.pixelSize: 12
        opacity: 0.75
    }
    Flow {
        width: lista.width
        spacing: 4
        Repeater {
            model: lista.recentes
            Escolha {
                required property string modelData
                objectName: "adicionar:" + modelData
                texto: "+ " + modelData
                onAlternada: lista.catalogo.addAppPlace(modelData)
            }
        }
    }
}
