// Gurim OS: "Restaurar padrões". Um quadro sobre as Configurações com as seções da barra lateral
// que têm opções; as marcadas voltam ao padrão. A aba aberta já vem marcada.
import QtQuick
import "gurim.js" as Gurim

Item {
    id: restaurar

    required property QtObject catalogo
    property string abaAberta: ""
    property var abas: []
    property var marcadas: ({})
    readonly property int quantas: {
        var n = 0
        for (var id in marcadas)
            if (marcadas[id])
                n++
        return n
    }

    signal fechado()

    function abre() {
        abas = catalogo.resettableTabs()
        var m = {}
        for (var i = 0; i < abas.length; i++)
            m[abas[i].id] = abas[i].id === abaAberta
        marcadas = m
        visible = true
        quadro.forceActiveFocus()
    }
    function fecha() {
        visible = false
        fechado()
    }
    function alterna(id) {
        var m = Object.assign({}, marcadas)
        m[id] = !m[id]
        marcadas = m
    }
    function todas(ligar) {
        var m = {}
        for (var i = 0; i < abas.length; i++)
            m[abas[i].id] = ligar
        marcadas = m
    }
    function confirma() {
        var lista = []
        for (var id in marcadas)
            if (marcadas[id])
                lista.push(id)
        if (lista.length > 0)
            catalogo.resetTabs(lista)
        fecha()
    }

    visible: false
    z: 50

    // O fundo escurecido: um clique fora fecha sem mudar nada.
    Rectangle {
        anchors.fill: parent
        radius: 12
        color: Qt.rgba(0, 0, 0, 0.45)
        MouseArea {
            anchors.fill: parent
            onClicked: restaurar.fecha()
            onWheel: wheel => wheel.accepted = true
        }
    }

    Rectangle {
        id: quadro
        objectName: "quadroRestaurar"
        anchors.centerIn: parent
        width: Math.min(520, restaurar.width - 48)
        height: Math.min(restaurar.height - 48, conteudo.implicitHeight + 32)
        radius: Gurim.raio(12, width, height)
        color: Gurim.aparencia() ? Qt.alpha(Gurim.aparencia().panelTint, 0.98) : Qt.rgba(0.09, 0.10, 0.10, 0.96)
        border.width: 1
        border.color: Gurim.veu(0.14)
        Keys.onEscapePressed: restaurar.fecha()
        MouseArea { anchors.fill: parent } // o clique no quadro não fecha

        Column {
            id: conteudo
            x: 16
            y: 16
            width: quadro.width - 32
            spacing: 10

            Texto {
                width: parent.width
                text: qsTr("Restaurar padrões")
                font.pixelSize: 18
                font.weight: Font.DemiBold
            }
            Texto {
                width: parent.width
                wrapMode: Text.WordWrap
                opacity: 0.75
                text: qsTr("Escolha as seções que voltam ao padrão. Os apps fixados na dock, os perfis e as listas ficam como estão.")
            }

            Flickable {
                id: lista
                width: parent.width
                height: Math.min(contentHeight, restaurar.height - 48 - 32 - 190)
                contentHeight: linhas.height
                clip: true
                boundsBehavior: Flickable.StopAtBounds

                Column {
                    id: linhas
                    width: lista.width - 14
                    Repeater {
                        model: restaurar.abas
                        Item {
                            required property var modelData
                            width: linhas.width
                            height: 34
                            Texto {
                                anchors.verticalCenter: parent.verticalCenter
                                text: modelData.title
                            }
                            Chave {
                                anchors.right: parent.right
                                anchors.verticalCenter: parent.verticalCenter
                                nome: modelData.title
                                ligada: restaurar.marcadas[modelData.id] === true
                                onAlternada: restaurar.alterna(modelData.id)
                            }
                            MouseArea {
                                anchors.fill: parent
                                anchors.rightMargin: 44
                                onClicked: restaurar.alterna(modelData.id)
                            }
                        }
                    }
                }
            }
            BarraDeRolagem {
                alvo: lista
                x: lista.width - width
                y: lista.y
                height: lista.height
            }

            Item {
                width: parent.width
                height: 32
                Botao {
                    width: 130
                    texto: restaurar.quantas === restaurar.abas.length ? qsTr("Desmarcar todas") : qsTr("Marcar todas")
                    onAcionado: restaurar.todas(restaurar.quantas !== restaurar.abas.length)
                }
                Row {
                    anchors.right: parent.right
                    spacing: 8
                    Botao {
                        width: 100
                        texto: qsTr("Cancelar")
                        onAcionado: restaurar.fecha()
                    }
                    Botao {
                        objectName: "confirmarRestaurar"
                        width: 120
                        principal: true
                        opacity: restaurar.quantas > 0 ? 1 : 0.7
                        texto: qsTr("Restaurar")
                        onAcionado: if (restaurar.quantas > 0) restaurar.confirma()
                    }
                }
            }
        }
    }
}
