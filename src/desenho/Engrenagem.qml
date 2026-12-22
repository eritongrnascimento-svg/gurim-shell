// A engrenagem sob a ilha: uma bolha que abre as Configurações. Com `texto`, é a bolha de texto
// no lugar dela (mod: ShowTextBubble, 110250, e m_gearText): a mesma bolha, larga como o texto.
// Medidas do mod (kGearBubbleWidth e kGearBubbleHeight), em pixels a 100%.
import QtQuick

Item {
    id: engrenagem

    signal clicada()

    required property QtObject aparencia
    // Quanto está à mostra (GearAmount do mod), de 0 a 1, um pouco mais ao quicar; e a borda de
    // onde cresce, a junto à pílula (Item.Top, Bottom, Left ou Right).
    property real quanto: 1
    property int origem: Item.Top
    // O mouse sobre ela: acende com o primeiro plano a 0,12 (mod: 108842-108846).
    property bool sobOMouse: false
    // O texto no lugar do ícone (m_gearText); vazio, o ícone.
    property string texto: ""
    property string nomeDaBolha: "bolhaDaEngrenagem"
    readonly property font fonte: textoDaBolha.font

    // A da engrenagem, ou a do texto mais 28 (GearBubbleWidth, 111895-111898; ShowTextBubble, 110265).
    width: texto === "" ? Math.round(46 * aparencia.scale)
                        : Math.ceil(textoDaBolha.implicitWidth) + Math.round(28 * aparencia.scale)
    height: Math.round(30 * aparencia.scale)

    // Como no mod (108828-108855): a bolha cresce da borda até 1,1 do tamanho; o fundo aparece
    // 1,6 vezes mais rápido; o ícone, de 0,3 a 0,8, até 0,9 de opacidade. Quem recebe o clique
    // é a engrenagem inteira (HitTest, 117751).
    readonly property real k: Math.max(0, Math.min(quanto, 1.1))
    Rectangle {
        id: bolha
        objectName: engrenagem.nomeDaBolha
        width: engrenagem.width * engrenagem.k
        height: engrenagem.height * engrenagem.k
        x: engrenagem.origem === Item.Left ? 0
           : engrenagem.origem === Item.Right ? engrenagem.width - width : (engrenagem.width - width) / 2
        y: engrenagem.origem === Item.Top ? 0
           : engrenagem.origem === Item.Bottom ? engrenagem.height - height : (engrenagem.height - height) / 2
        radius: Math.min(width, height) / 2
        // Uma bolha: o fundo sem a opacidade escolhida (mod: BgSolid, 2771-2776).
        readonly property real opacidade: Math.min(1, engrenagem.quanto * 1.6)
        color: Qt.alpha(engrenagem.aparencia.solidBackground, engrenagem.aparencia.solidBackground.a * opacidade)

        // O acender sob o mouse, sobre o fundo e sob a borda (mod: 108842-108846, Fg(0.12 * opacidade)).
        Rectangle {
            objectName: "brilhoDaEngrenagem"
            anchors.fill: parent
            radius: parent.radius
            visible: engrenagem.sobOMouse
            color: Qt.alpha((engrenagem.aparencia.solidText ?? engrenagem.aparencia.text), 0.12 * parent.opacidade)
        }
        // A borda sobre o fundo, com a opacidade da bolha (mod: 108849-108856).
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: "transparent"
            border.width: 1
            border.color: Qt.alpha(engrenagem.aparencia.edge, engrenagem.aparencia.edge.a * parent.opacidade)
        }

        // O texto, cortado pela bolha enquanto ela cresce (DrawText com CLIP, 108860-108862).
        Item {
            anchors.fill: parent
            clip: true
            visible: engrenagem.texto !== ""
            Text {
                id: textoDaBolha
                anchors.centerIn: parent
                text: engrenagem.texto
                opacity: 0.9 * Math.max(0, Math.min(1, (engrenagem.quanto - 0.3) / 0.5))
                color: engrenagem.aparencia.solidText ?? engrenagem.aparencia.text
                font.family: engrenagem.aparencia.textFont || interDaBolha.font.family
                font.pixelSize: Math.round(engrenagem.aparencia.textSize)
                font.weight: Font.DemiBold
            }
        }
        FontLoader {
            id: interDaBolha
            source: "fontes/InterVariable.ttf"
        }

        Icone {
            anchors.centerIn: parent
            visible: engrenagem.texto === ""
            opacity: 0.9 * Math.max(0, Math.min(1, (engrenagem.quanto - 0.3) / 0.5))
            nome: "settings"
            cor: engrenagem.aparencia.solidText ?? engrenagem.aparencia.text
            tamanho: Math.round(15 * engrenagem.aparencia.scale)
        }
    }

    MouseArea {
        anchors.fill: parent
        onClicked: engrenagem.clicada()
    }
}
