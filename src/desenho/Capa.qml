// A capa de uma música: a imagem enchendo o lugar sem deformar, com os cantos redondos.
// shortcut: no desenho por software (o dos testes) os cantos ficam retos: a máscara pede
// sombreadores; roteiro manual 20.
import QtQuick
import QtQuick.Effects

Item {
    id: capa
    property string fonte: ""
    property real raio: 0
    readonly property bool pronta: imagem.status === Image.Ready
    readonly property bool redonda: raio > 0 && GraphicsInfo.api !== GraphicsInfo.Software

    Image {
        id: imagem
        anchors.fill: parent
        source: capa.fonte
        fillMode: Image.PreserveAspectCrop
        // O dobro do lugar, para não borrar na tela de densidade dupla.
        sourceSize: Qt.size(2 * Math.ceil(Math.max(capa.width, capa.height)), 2 * Math.ceil(Math.max(capa.width, capa.height)))
        asynchronous: true
        visible: !capa.redonda
    }
    MultiEffect {
        visible: capa.redonda && capa.pronta
        anchors.fill: parent
        source: imagem
        maskEnabled: true
        maskSource: mascara
        maskThresholdMin: 0.5
        maskSpreadAtMin: 1
    }
    Rectangle {
        id: mascara
        anchors.fill: parent
        radius: capa.raio
        visible: false
        layer.enabled: capa.redonda
    }
}
