// A dica: o nome do ícone sob o mouse, em uma bolha sob a pílula (opção "dicas").
// Medidas do mod (117109-117113 e 117160-117183), em pixels a 100%.
// O texto quebra a linha em 320 px (a largura do layout, 117018) e a bolha é tão larga quanto o texto
// quebrado (117023-117027, 117111); as linhas do texto (\n) ficam como estão.
// Cresce da borda junto à pílula, com a mola do mod (117160-117183): a bolha vai de um ponto da
// borda ao tamanho inteiro (até 1,1 ao quicar), o fundo aparece 1,6 vezes mais rápido e o texto, de
// 0,3 a 0,8. O item tem sempre o tamanho inteiro (é o que a superfície mede); só a bolha cresce.
import QtQuick

Item {
    id: dica

    required property QtObject aparencia
    property alias text: nome.text
    // No painel superior, a dica é só o nome; os contextos que usam a dica completa
    // continuam com a cápsula padrão.
    property bool somenteTexto: false
    // Quanto está à mostra (TipAmount, 117064), de 0 a 1, um pouco mais ao quicar; e a borda de onde
    // cresce, a junto à pílula (Item.Top, Bottom, Left ou Right; o lado, 117121-117140).
    property real quanto: 1
    property int origem: Item.Top

    width: Math.ceil(nome.contentWidth) + 2 * Math.round(12 * aparencia.scale)
    height: Math.max(Math.ceil(nome.contentHeight) + 2 * Math.round(5 * aparencia.scale),
                     Math.round(26 * aparencia.scale))
    readonly property real k: Math.max(0, Math.min(quanto, 1.1))
    readonly property real opacidade: Math.max(0, Math.min(quanto * 1.6, 1))

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    Rectangle {
        id: bolha
        objectName: "bolhaDaDica"
        width: dica.width * dica.k
        height: dica.height * dica.k
        x: dica.origem === Item.Left ? 0
           : dica.origem === Item.Right ? dica.width - width : (dica.width - width) / 2
        y: dica.origem === Item.Top ? 0
           : dica.origem === Item.Bottom ? dica.height - height : (dica.height - height) / 2
        // Pontas redondas em uma linha; cantos arredondados em mais (mod: 117167).
        radius: dica.somenteTexto ? 0 : Math.min(nome.lineCount > 1 ? Math.round(12 * dica.aparencia.scale) : dica.height / 2,
                         Math.min(width, height) / 2)
        // Uma bolha: o fundo sem a opacidade escolhida.
        color: dica.somenteTexto ? "transparent" : Qt.alpha(dica.aparencia.solidBackground, dica.aparencia.solidBackground.a * dica.opacidade)
        border.width: dica.somenteTexto ? 0 : 1
        border.color: dica.somenteTexto ? "transparent" : Qt.alpha(dica.aparencia.edge, dica.aparencia.edge.a * dica.opacidade)

        Text {
            id: nome
            anchors.centerIn: parent
            width: Math.min(Math.ceil(implicitWidth), Math.round(320 * dica.aparencia.scale))
            wrapMode: Text.Wrap
            color: Qt.alpha(dica.somenteTexto ? dica.aparencia.glassText : (dica.aparencia.solidGlassText ?? dica.aparencia.glassText), 0.9 * Math.max(0, Math.min((dica.quanto - 0.3) / 0.5, 1)))
            font.family: dica.aparencia.textFont || inter.font.family
            font.pixelSize: Math.round(dica.aparencia.textSize)
            font.weight: Font.DemiBold
        }
    }
}
