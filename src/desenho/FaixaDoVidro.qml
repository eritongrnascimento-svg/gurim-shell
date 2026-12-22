// A faixa do estilo Fixa com o vidro fosco (islandFrosted; mod: Island::UpdateGlass, 110389-110451):
// a superfície que reserva a faixa fica tingida com a cor do fundo, e o KWin desfoca o que está
// atrás dela. Esmaece como a pílula fecha na linha. Só com o efeito Desfoque carregado e sem o
// vidro; sem entalhes nem esconder sozinha (as opções esmaecem nesses casos, 46011-46106).
import QtQuick

Item {
    id: faixa

    required property QtObject modelo
    // A raiz da superfície da ilha: quanto a pílula está aberta.
    required property QtObject ilha

    readonly property QtObject aparencia: modelo.look
    readonly property bool vidro: aparencia.frostedOn && modelo.fixedStrip && !modelo.away
    readonly property real quanto: Math.max(0, Math.min(ilha.quantoAberta, 1))

    // A forma que o KWin desfoca: a faixa inteira, enquanto ela se vê.
    readonly property var formasDoVidro: vidro && quanto > 0.001
        ? [{x: 0, y: 0, largura: width, altura: height, raio: 0, ombro: -1, esquerda: false, direita: false, opacidade: quanto}]
        : []

    Rectangle {
        anchors.fill: parent
        visible: faixa.vidro
        color: faixa.aparencia.frostedFill
        opacity: faixa.quanto
    }
}
