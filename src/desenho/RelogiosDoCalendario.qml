// O editor dos relógios de outras cidades, na vista do calendário (no mod o clique no item abre as
// configurações de data e hora do Windows, onde se adicionam os relógios, 118545; aqui eles se
// adicionam e se tiram na própria ilha): cada relógio com o "x", o campo que acha a cidade ou o
// fuso entre os da base de dados do sistema e o nome dele (opcional, como o DisplayName do mod,
// 60397). Com fusos escolhidos no relógio digital do Plasma, são eles que valem (lidos e vigiados);
// o editor só os mostra, e muda no Plasma.
import QtQuick
import "gurim.js" as Gurim

Column {
    id: vista

    // WorldClocksModel.
    required property QtObject dados
    property color cor: "white"
    property string fonte

    readonly property color azul: "#0A85FF"
    readonly property var achados: dados.search(busca.text, 5)

    component Escrito: Text {
        color: vista.cor
        font.family: vista.fonte
        font.pixelSize: 12
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    component Capsula: Rectangle {
        LuzDoCartao {}
        id: capsula
        property string texto
        property bool ligada: false
        signal clicada()
        height: 26
        width: rotulo.implicitWidth + 22
        radius: height / 2
        color: ligada ? vista.azul : Qt.alpha(vista.cor, mouse.hovered ? 0.16 : 0.1)
        Accessible.role: Accessible.Button
        Accessible.name: texto
        Accessible.onPressAction: clicada()
        Escrito {
            id: rotulo
            anchors.verticalCenter: parent.verticalCenter
            x: 11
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

    Escrito {
        objectName: "tituloDosRelogios"
        width: parent.width
        height: 26
        text: qsTr("Relógios mundiais")
        opacity: 0.75
        font.pixelSize: 11
        font.weight: Font.DemiBold
    }

    Escrito {
        objectName: "nenhumRelogio"
        visible: vista.dados.zones.length === 0
        width: parent.width
        wrapMode: Text.Wrap
        elide: Text.ElideNone
        text: qsTr("Nenhum relógio ainda. Procure uma cidade ou um fuso horário (até %1).").arg(vista.dados.maxClocks)
        opacity: 0.75
        font.pixelSize: 11
    }

    Escrito {
        objectName: "avisoDoPlasma"
        visible: vista.dados.fromPlasma
        width: parent.width
        wrapMode: Text.Wrap
        elide: Text.ElideNone
        text: qsTr("São os do relógio digital do Plasma. Para mudar, use as configurações dele (Fusos horários).")
        opacity: 0.75
        font.pixelSize: 11
    }

    Repeater {
        model: vista.dados.zones
        Item {
            id: linha
            required property var modelData
            required property int index
            objectName: "relogioDaLista-" + index
            width: vista.width
            height: 40
            Escrito {
                x: 4
                y: 3
                width: parent.width - x - 28
                height: 18
                text: linha.modelData.text
                font.weight: Font.DemiBold
            }
            Escrito {
                x: 4
                y: 20
                width: parent.width - x - 28
                height: 16
                text: linha.modelData.id
                opacity: 0.75
                font.pixelSize: 11
            }
            Item {
                objectName: "tirarRelogio-" + linha.index
                visible: !vista.dados.fromPlasma
                anchors.right: parent.right
                width: 26
                height: parent.height
                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Tirar o relógio")
                Accessible.onPressAction: vista.dados.remove(linha.index)
                TapHandler {
                    onTapped: vista.dados.remove(linha.index)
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

    Rectangle {
        LuzDoCartao {}
        visible: vista.dados.canAdd
        width: vista.width
        height: 30
        radius: Gurim.raio(6, width, height)
        color: Qt.alpha(vista.cor, 0.08)
        border.width: 1
        border.color: nome.activeFocus ? vista.azul : Qt.alpha(vista.cor, 0.1)
        Escrito {
            anchors.fill: nome
            text: qsTr("Nome (opcional)")
            opacity: 0.75
            visible: nome.text.length === 0
        }
        TextInput {
            id: nome
            objectName: "nomeDoRelogio"
            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            verticalAlignment: TextInput.AlignVCenter
            clip: true
            maximumLength: vista.dados.maxNameLength
            color: vista.cor
            selectionColor: vista.azul
            font.family: vista.fonte
            font.pixelSize: 12
            Accessible.role: Accessible.EditableText
            Accessible.name: qsTr("Nome do relógio")
        }
    }
    Rectangle {
        LuzDoCartao {}
        visible: vista.dados.canAdd
        width: vista.width
        height: 30
        radius: Gurim.raio(6, width, height)
        color: Qt.alpha(vista.cor, 0.08)
        border.width: 1
        border.color: busca.activeFocus ? vista.azul : Qt.alpha(vista.cor, 0.1)
        Escrito {
            anchors.fill: busca
            text: qsTr("Cidade ou fuso horário")
            opacity: 0.75
            visible: busca.text.length === 0
        }
        TextInput {
            id: busca
            objectName: "buscaDoRelogio"
            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            verticalAlignment: TextInput.AlignVCenter
            clip: true
            color: vista.cor
            selectionColor: vista.azul
            font.family: vista.fonte
            font.pixelSize: 12
            Accessible.role: Accessible.EditableText
            Accessible.name: qsTr("Cidade ou fuso horário")
            onAccepted: if (vista.achados.length > 0) vista.escolhe(vista.achados[0].id)
        }
    }
    function escolhe(id) {
        if (vista.dados.add(id, nome.text)) {
            busca.text = ""
            nome.text = ""
        }
    }
    Repeater {
        model: vista.dados.canAdd ? vista.achados : []
        Item {
            id: achado
            required property var modelData
            required property int index
            objectName: "achado-" + index
            width: vista.width
            height: 28
            Rectangle {
                LuzDoCartao {}
                anchors.fill: parent
                radius: Gurim.raio(6, width, height)
                color: Qt.alpha(vista.cor, ponteiro.hovered ? 0.12 : 0.05)
            }
            Escrito {
                x: 10
                width: parent.width - 20
                height: parent.height
                text: achado.modelData.text
            }
            Accessible.role: Accessible.Button
            Accessible.name: achado.modelData.text
            Accessible.onPressAction: vista.escolhe(achado.modelData.id)
            HoverHandler {
                id: ponteiro
            }
            TapHandler {
                onTapped: vista.escolhe(achado.modelData.id)
            }
        }
    }
    Escrito {
        objectName: "semAchados"
        visible: vista.dados.canAdd && busca.text.length > 0 && vista.achados.length === 0
        width: parent.width
        height: 20
        text: qsTr("Nenhum fuso com esse nome")
        opacity: 0.75
        font.pixelSize: 11
    }

    Capsula {
        objectName: "concluirRelogios"
        texto: qsTr("Concluir")
        ligada: true
        onClicada: vista.dados.editing = false
    }
}
