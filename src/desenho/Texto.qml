// Texto das Configurações: Inter embutida, branco, 13 px.
import QtQuick
import "gurim.js" as Gurim

Text {
    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    color: Gurim.tinta()
    font.family: inter.font.family
    font.pixelSize: 13
    elide: Text.ElideRight
}
