// O céu do clima (mod: WeatherSky, 55861, e DrawWeatherPicture, 34986), por islandWeatherIcons:
// 0 o emoji; 1 o ícone do pacote escolhido na aba Ícones; 2 e 3 a imagem dos Meteocons (nas
// cores deles) ou dos Weather Icons (na cor dada), com o emoji enquanto ela não veio.
import QtQuick

Item {
    id: ceu

    property string icone
    property string emoji
    property int escolha: 0
    property color cor: "white"
    property real tamanho: 15

    width: tamanho
    height: tamanho

    readonly property int conjunto: escolha === 2 ? 13 : escolha === 3 ? 14 : 0
    readonly property bool comImagem: {
        icones.revision
        return conjunto > 0 && icone.length > 0 && icones.hasWeatherPicture(icone, conjunto)
    }

    Icone {
        anchors.centerIn: parent
        visible: ceu.escolha === 1
        nome: visible ? ceu.icone : ""
        cor: ceu.cor
        tamanho: ceu.tamanho
    }
    Image {
        anchors.fill: parent
        visible: ceu.comImagem
        sourceSize: Qt.size(Math.ceil(ceu.tamanho * Screen.devicePixelRatio), Math.ceil(ceu.tamanho * Screen.devicePixelRatio))
        source: ceu.comImagem ? icones.weatherSource(ceu.icone, ceu.conjunto, ceu.cor) : ""
    }
    Text {
        anchors.centerIn: parent
        visible: ceu.escolha !== 1 && !ceu.comImagem
        text: ceu.emoji
        color: ceu.cor
        font.pixelSize: Math.max(1, Math.round(ceu.tamanho * 0.85))
    }
}
