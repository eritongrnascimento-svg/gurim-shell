// Texto das Configurações: Inter embutida, branco, 13 px.
import QtQuick

Text {
    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    color: "white"
    font.family: inter.font.family
    font.pixelSize: 13
    elide: Text.ElideRight
}
