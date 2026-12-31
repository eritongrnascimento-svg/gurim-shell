// Os eventos do dia escolhido, sob o mês: "Eventos, 3 de outubro", os feriados (barra
// verde), os eventos das agendas (barra na cor da agenda) e os do usuário (barra vermelha,
// sino e o "x" que apaga), "Mostrar N ocultos", e o botão "+  Novo evento" com o editor.
// O clique em um evento do usuário o abre no editor. Mod: DrawEvents e o editor (38185 a
// 39320); linhas de 30 px, coluna da hora de 64 px. No cartão (`compacto`): até 3 linhas de
// 22 px, sem o botão e sem o editor.
import QtQuick
import "gurim.js" as Gurim

Column {
    id: lista

    required property QtObject dados
    property color cor: "white"
    property string fonte
    property bool compacto: false

    readonly property color azul: "#0A85FF"
    readonly property int alturaDaLinha: compacto ? 22 : 30
    readonly property int colunaDaHora: compacto ? 58 : 64
    readonly property var linhas: !compacto || dados.dayEvents.length <= 3 ? dados.dayEvents
        : dados.dayEvents.slice(0, 3).concat([{ kind: "more", title: qsTr("+%1 mais").arg(dados.dayEvents.length - 3),
                                                time: "", color: "transparent", id: "", minute: -1,
                                                remind: false, fired: false }])
    // O editor aberto: "" fechado, "novo" ou o id do evento editado.
    property string editando: ""
    // O Qt deixa o foco num item que some: fechado o editor, o campo dele o larga, e a
    // superfície o recebe de volta (issue 52; o Esc seguinte fecha o painel).
    onEditandoChanged: {
        let foco = editando === "" ? Window.activeFocusItem : null
        for (let item = foco; item; item = item.parent)
            if (item === editor) {
                foco.focus = false
                return
            }
    }

    width: parent ? parent.width : 252

    function abreEditor(linha) {
        if (linha) {
            titulo.text = linha.title
            diaTodo = linha.minute < 0
            hora.valor = linha.minute < 0 ? 9 : Math.floor(linha.minute / 60)
            minuto.valor = linha.minute < 0 ? 0 : linha.minute % 60
            sino = linha.remind
            editando = linha.id
        } else {
            titulo.text = ""
            diaTodo = false
            hora.valor = 9
            minuto.valor = 0
            sino = true
            editando = "novo"
        }
        titulo.forceActiveFocus()
    }
    function salva() {
        const minutoDoDia = diaTodo ? -1 : hora.valor * 60 + minuto.valor
        if (editando === "novo")
            dados.addEvent(titulo.text, minutoDoDia, sino)
        else
            dados.updateEvent(editando, titulo.text, minutoDoDia, sino)
        editando = ""
    }
    property bool diaTodo: false
    property bool sino: true

    // O dia escolhido mudou: o editor de outro dia fecha.
    Connections {
        target: lista.dados
        function onEventsChanged() {
            if (lista.editando !== "" && lista.editando !== "novo"
                    && !lista.dados.dayEvents.some(linha => linha.id === lista.editando))
                lista.editando = ""
        }
    }

    component Escrito: Text {
        color: lista.cor
        font.family: lista.fonte
        font.pixelSize: 12 // 12,5 no mod; o Qt só aceita px inteiros
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    // Um botão de texto em uma cápsula, como os do mod.
    component Capsula: Rectangle {
        LuzDoCartao {}
        id: capsula
        property string texto
        property bool ligada: false
        signal clicada()
        height: 26
        width: rotulo.implicitWidth + 22
        radius: height / 2
        color: ligada ? lista.azul : Qt.alpha(lista.cor, mouse.hovered ? 0.16 : 0.1)
        Accessible.role: Accessible.Button
        Accessible.name: texto
        Accessible.onPressAction: clicada()
        Escrito {
            id: rotulo
            anchors.centerIn: parent
            text: capsula.texto
            color: capsula.ligada ? Gurim.sobre(lista.azul) : lista.cor
            font.weight: Font.DemiBold
        }
        HoverHandler {
            id: mouse
        }
        TapHandler {
            onTapped: capsula.clicada()
        }
    }

    // A hora e os minutos: as setas, a roda ou as setas do teclado mudam o número.
    component Numero: Rectangle {
        LuzDoCartao {}
        id: numero
        property int valor: 0
        property int maximo: 23
        property int passo: 1
        property string nome
        width: 44
        height: 26
        radius: Gurim.raio(6, width, height)
        color: Qt.alpha(lista.cor, 0.08)
        opacity: lista.diaTodo ? 0.35 : 1
        enabled: !lista.diaTodo
        Accessible.role: Accessible.SpinBox
        Accessible.name: nome
        function muda(delta) {
            valor = (valor + delta * passo + (maximo + 1) * 4) % (maximo + 1)
        }
        Escrito {
            x: 6
            height: parent.height
            text: (numero.valor < 10 ? "0" : "") + numero.valor
            font.features: { "tnum": 1 }
        }
        Column {
            anchors.right: parent.right
            anchors.rightMargin: 3
            anchors.verticalCenter: parent.verticalCenter
            Icone {
                objectName: numero.objectName + "Mais"
                tamanho: 10; cor: lista.cor; opacity: 0.7; nome: "chevron-up"
                TapHandler { onTapped: numero.muda(1) }
            }
            Icone {
                objectName: numero.objectName + "Menos"
                tamanho: 10; cor: lista.cor; opacity: 0.7; nome: "chevron-down"
                TapHandler { onTapped: numero.muda(-1) }
            }
        }
        WheelHandler {
            onWheel: (roda) => numero.muda(roda.angleDelta.y > 0 ? 1 : -1)
        }
        // Com o foco (clique ou Tab): as setas do teclado mudam, e os algarismos digitam.
        activeFocusOnTab: true
        border.width: activeFocus ? 1 : 0
        border.color: lista.azul
        TapHandler {
            onTapped: numero.forceActiveFocus()
        }
        Keys.onUpPressed: muda(1)
        Keys.onDownPressed: muda(-1)
        Keys.onPressed: (tecla) => {
            const algarismo = "0123456789".indexOf(tecla.text)
            if (tecla.text.length === 1 && algarismo >= 0) {
                const novo = (valor % 10) * 10 + algarismo
                valor = novo <= maximo ? novo : algarismo
                tecla.accepted = true
            }
        }
    }

    Escrito {
        objectName: "tituloDoDia"
        width: parent.width
        height: lista.compacto ? 24 : 30
        text: lista.dados.dayTitle
        opacity: 0.75
        font.pixelSize: 11 // 11,5 no mod
        font.weight: Font.DemiBold
        visible: !lista.compacto
    }

    Repeater {
        model: lista.linhas
        Item {
            id: linha
            required property var modelData
            readonly property bool doUsuario: modelData.kind === "user"
            objectName: "evento-" + modelData.title
            width: lista.width
            height: lista.alturaDaLinha

            Accessible.role: doUsuario ? Accessible.Button : Accessible.StaticText
            Accessible.name: modelData.time + " " + modelData.title
            Accessible.onPressAction: if (doUsuario) lista.abreEditor(modelData)

            HoverHandler {
                id: sobre
            }
            TapHandler {
                enabled: linha.doUsuario && !lista.compacto
                // O "x" tem o seu próprio clique.
                onTapped: (ponto) => { if (ponto.position.x < linha.width - 26) lista.abreEditor(linha.modelData) }
            }
            Rectangle {
                LuzDoCartao {}
                anchors.fill: parent
                radius: Gurim.raio(6, width, height)
                color: Qt.alpha(lista.cor, 0.07)
                visible: sobre.hovered && linha.doUsuario && !lista.compacto
            }
            Rectangle {
                visible: linha.modelData.kind !== "more"
                x: 2
                anchors.verticalCenter: parent.verticalCenter
                width: 3
                height: parent.height - 10
                radius: 1.5
                color: linha.modelData.color
            }
            Escrito {
                x: 12
                width: lista.colunaDaHora - 12
                height: parent.height
                text: linha.modelData.time
                opacity: 0.75
                font.pixelSize: 11 // 11,5 no mod
                visible: linha.modelData.time !== ""
            }
            Escrito {
                x: linha.modelData.kind === "holiday" || linha.modelData.kind === "more" ? 12 : lista.colunaDaHora
                width: parent.width - x - (linha.doUsuario && !lista.compacto ? 48 : 4)
                height: parent.height
                text: linha.modelData.title
                opacity: linha.modelData.kind === "more" ? 0.5 : 0.95
            }
            // O sino do lembrete, apagado depois de tocar.
            Icone {
                visible: linha.doUsuario && linha.modelData.remind && !lista.compacto
                x: parent.width - 44
                anchors.verticalCenter: parent.verticalCenter
                tamanho: 12
                cor: lista.cor
                opacity: linha.modelData.fired ? 0.3 : 0.7
                nome: "bell"
            }
            // O "x" apaga na hora, sem perguntar (mod: linha 40020).
            Item {
                objectName: "apagar-" + linha.modelData.title
                visible: linha.doUsuario && !lista.compacto
                x: parent.width - 26
                width: 26
                height: parent.height
                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Apagar o evento")
                Accessible.onPressAction: lista.dados.removeEvent(linha.modelData.id)
                TapHandler {
                    onTapped: lista.dados.removeEvent(linha.modelData.id)
                }
                Icone {
                    anchors.centerIn: parent
                    tamanho: 10
                    cor: lista.cor
                    opacity: 0.75
                    nome: "close"
                }
            }
        }
    }

    Escrito {
        objectName: "nenhumEvento"
        visible: lista.linhas.length === 0 && lista.dados.hiddenCount === 0
        width: parent.width
        height: lista.alturaDaLinha
        text: qsTr("Nenhum evento")
        opacity: 0.75
    }

    Escrito {
        objectName: "mostrarOcultos"
        visible: lista.dados.hiddenCount > 0 && !lista.compacto
        width: parent.width
        height: lista.alturaDaLinha
        text: qsTr("Mostrar %1 ocultos").arg(lista.dados.hiddenCount)
        color: lista.azul
        Accessible.role: Accessible.Button
        Accessible.name: text
        Accessible.onPressAction: lista.dados.showHidden()
        TapHandler {
            onTapped: lista.dados.showHidden()
        }
    }

    Item {
        width: 1
        height: 6
        visible: !lista.compacto
    }

    Capsula {
        objectName: "novoEvento"
        visible: !lista.compacto && lista.editando === ""
        texto: qsTr("+  Novo evento")
        onClicada: lista.abreEditor(null)
    }

    // O editor: título, dia todo ou a hora, o sino, a linha que diz o que o lembrete faz, e
    // Cancelar / Adicionar (Salvar ao editar).
    Column {
        id: editor
        objectName: "editorDeEvento"
        visible: lista.editando !== ""
        width: parent.width
        spacing: 8

        Rectangle {
            LuzDoCartao {}
            width: parent.width
            height: 30
            radius: Gurim.raio(6, width, height)
            color: Qt.alpha(lista.cor, 0.08)
            border.width: 1
            border.color: titulo.activeFocus ? lista.azul : Qt.alpha(lista.cor, 0.1)
            Escrito {
                anchors.fill: titulo
                text: qsTr("Título")
                opacity: 0.75
                visible: titulo.text.length === 0
            }
            TextInput {
                id: titulo
                objectName: "tituloDoEvento"
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                verticalAlignment: TextInput.AlignVCenter
                clip: true
                color: lista.cor
                selectionColor: lista.azul
                font.family: lista.fonte
                font.pixelSize: 12 // 12,5 no mod; o Qt só aceita px inteiros
                maximumLength: 200
                Accessible.role: Accessible.EditableText
                Accessible.name: qsTr("Título")
                onAccepted: lista.salva()
                Keys.onEscapePressed: lista.editando = ""
            }
        }

        Row {
            spacing: 8
            height: 30

            Capsula {
                objectName: "diaTodo"
                anchors.verticalCenter: parent.verticalCenter
                texto: qsTr("Dia todo")
                ligada: lista.diaTodo
                onClicada: lista.diaTodo = !lista.diaTodo
            }

            Numero {
                id: hora
                objectName: "horaDoEvento"
                nome: qsTr("Hora")
                anchors.verticalCenter: parent.verticalCenter
            }
            Escrito {
                height: parent.height
                text: ":"
                opacity: lista.diaTodo ? 0.35 : 0.8
            }
            Numero {
                id: minuto
                objectName: "minutoDoEvento"
                nome: qsTr("Minutos")
                maximo: 59
                anchors.verticalCenter: parent.verticalCenter
            }

            Rectangle {
                LuzDoCartao {}
                objectName: "sinoDoEvento"
                anchors.verticalCenter: parent.verticalCenter
                width: 30
                height: 26
                radius: Gurim.raio(13, width, height)
                color: lista.sino ? lista.azul : Qt.alpha(lista.cor, 0.1)
                Accessible.role: Accessible.CheckBox
                Accessible.name: qsTr("Lembrete")
                Accessible.checked: lista.sino
                Accessible.onPressAction: lista.sino = !lista.sino
                Icone {
                    anchors.centerIn: parent
                    tamanho: 13
                    cor: lista.sino ? Gurim.sobre(lista.azul) : lista.cor
                    nome: lista.sino ? "bell" : "ringer-silent"
                }
                TapHandler {
                    onTapped: lista.sino = !lista.sino
                }
            }
        }

        // O que o lembrete faz: um aviso que fica até ser fechado, também com "Não incomodar".
        // Sem som: no modo de observar, a Ilha não toca sons (tarefa 22).
        Escrito {
            objectName: "oQueOLembreteFaz"
            width: parent.width
            height: 18
            text: lista.sino ? qsTr("Um aviso na hora do evento (às 9h no dia todo)")
                             : qsTr("Sem lembrete (o sino liga)")
            opacity: 0.75
            font.pixelSize: 11 // 11,5 no mod
        }

        Row {
            spacing: 8
            Capsula {
                objectName: "cancelarEvento"
                texto: qsTr("Cancelar")
                onClicada: lista.editando = ""
            }
            Capsula {
                objectName: "salvarEvento"
                texto: lista.editando === "novo" ? qsTr("Adicionar") : qsTr("Salvar")
                ligada: true
                onClicada: lista.salva()
            }
        }
    }
}
