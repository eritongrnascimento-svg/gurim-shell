// As amostras de cor: um círculo por conjunto de cores, o escolhido com anel azul.
// Não guarda o valor: mostra `valor` e avisa o clique com `escolhido`.
import QtQuick
import "gurim.js" as Gurim

Item {
    id: amostras

    property var opcoes: [] // [{value, text, name}]
    property var valor
    property bool inerte: false
    property string nome

    signal escolhido(int valor)

    // O LookModel: o destaque do Plasma e as cores próprias, para a amostra do Destaque e a das
    // Cores próprias. Sem ele, os valores de partida do mod.
    property QtObject aparencia: null

    // A cor de cada conjunto (mod: ThemeSwatchColor, 83932-83960): [o círculo, a metade da
    // direita]. Os automáticos são metade preto, metade claro, e o invertido ao contrário
    // (87029-87043).
    readonly property color claro: "#F5F5F7"
    readonly property var cores: ({
        "Black": ["#000000", "#000000"],
        "Graphite": ["#2B2B30", "#2B2B30"],
        "Light": [claro, claro],
        "Accent": [destaque, destaque],
        "Glass": ["#99303036", "#99303036"],
        "Auto": ["#000000", claro],
        "AutoInverted": [claro, "#000000"],
        "Custom": [fundoPropriaCor, fundoPropriaCor]
    })
    readonly property color destaque: aparencia ? aparencia.swatchAccent : Qt.rgba(0.1, 0.25, 0.45, 1)
    readonly property color fundoPropriaCor: aparencia ? aparencia.customBackgroundColor : "#1C1C1E"
    // A bolinha da amostra das Cores próprias: a cor dos ícones (87046-87053).
    readonly property color iconesPropriaCor: aparencia ? aparencia.customIconsColor : "#64D2FF"

    implicitHeight: 40
    height: implicitHeight

    Accessible.role: Accessible.Grouping
    Accessible.name: nome

    Row {
        anchors.verticalCenter: parent.verticalCenter
        spacing: 10

        Repeater {
            model: amostras.opcoes

            Item {
                id: amostra

                required property int index
                required property var modelData
                readonly property bool escolhida: modelData.value === amostras.valor
                readonly property var par: amostras.cores[modelData.name] || ["#808080", "#808080"]

                objectName: "amostra" + index
                width: 32
                height: 32

                activeFocusOnTab: !amostras.inerte
                Accessible.role: Accessible.RadioButton
                Accessible.name: modelData.text
                Accessible.checkable: true
                Accessible.checked: escolhida
                Accessible.onPressAction: if (!amostras.inerte) amostras.escolhido(modelData.value)
                Keys.onSpacePressed: if (!amostras.inerte) amostras.escolhido(modelData.value)

                // Anel da escolhida (azul) ou do foco pelo teclado (branco).
                Rectangle {
                    anchors.fill: parent
                    radius: Gurim.raio(16, width, height)
                    color: "transparent"
                    border.width: 2
                    border.color: amostra.escolhida ? "#0A85FF" : "white"
                    visible: amostra.escolhida || amostra.activeFocus
                }
                // Duas metades: os conjuntos automáticos mostram o claro e o escuro.
                Rectangle {
                    anchors.centerIn: parent
                    width: 24
                    height: 24
                    radius: Gurim.raio(12, width, height)
                    border.color: Qt.rgba(1, 1, 1, 0.25)
                    border.width: 1
                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop { position: 0.0; color: amostra.par[0] }
                        GradientStop { position: 0.499; color: amostra.par[0] }
                        GradientStop { position: 0.501; color: amostra.par[1] }
                        GradientStop { position: 1.0; color: amostra.par[1] }
                    }
                }
                // As cores próprias: o fundo com um ponto da cor dos ícones (raio × 0,45).
                Rectangle {
                    objectName: "pontoDosIcones"
                    visible: amostra.modelData.name === "Custom"
                    anchors.centerIn: parent
                    width: 24 * 0.45
                    height: width
                    radius: width / 2
                    color: amostras.iconesPropriaCor
                }
                MouseArea {
                    anchors.fill: parent
                    enabled: !amostras.inerte
                    onClicked: amostras.escolhido(amostra.modelData.value)
                }
            }
        }
    }
}
