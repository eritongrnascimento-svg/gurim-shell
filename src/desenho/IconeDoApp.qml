// O ícone de um aplicativo (mod: DrawAppIcon, 112003, e o ícone dos painéis): o do tema do
// sistema, pelo provedor image://app/ (`fonte` é o nome do tema, um caminho ou o nome de um
// .desktop); sem ícone (sem `fonte`, ou que o tema não conhece), um círculo com a inicial do `nome`.
import QtQuick

Item {
    id: icone

    property string fonte: ""
    property string nome: ""
    // A cor da inicial e a do círculo atrás dela ("transparent" para só a letra).
    property color tinta: "white"
    property color fundo: Qt.alpha(tinta, 0.16)
    // A luz do vidro na borda do círculo (a mesma dos cartões); desligada onde o círculo é de outro.
    property bool luz: true
    // Sem ícone, nada (onde o fundo tem outro desenho para o app sem ícone).
    property bool soIcone: false
    property string familia: ""
    property real tamanhoDaLetra: Math.round(height * 0.45)
    // O provedor devolve um pixel transparente para o que não conhece.
    readonly property bool comIcone: fonte !== "" && imagem.status === Image.Ready && imagem.implicitWidth > 1

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    Image {
        id: imagem
        objectName: "iconeDoApp"
        anchors.fill: parent
        visible: icone.comIcone
        sourceSize: Qt.size(Math.ceil(width * Screen.devicePixelRatio), Math.ceil(height * Screen.devicePixelRatio))
        fillMode: Image.PreserveAspectFit
        source: icone.fonte.startsWith("data:image/") ? icone.fonte
            : icone.fonte !== "" ? "image://app/" + encodeURIComponent(icone.fonte) : ""
    }
    Rectangle {
        objectName: "inicialDoApp"
        anchors.fill: parent
        visible: !icone.comIcone && !icone.soIcone
        radius: width / 2
        color: icone.fundo
        LuzDoCartao {
            visible: icone.luz
        }
        Text {
            anchors.fill: parent
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            text: icone.nome.charAt(0).toUpperCase()
            color: icone.tinta
            font.family: icone.familia || inter.font.family
            font.pixelSize: icone.tamanhoDaLetra
            font.weight: Font.DemiBold
        }
    }
}
