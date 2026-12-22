// Gurim OS: o botão do logo do Gurim (o menu do sistema), no canto esquerdo do estilo Painel. É um
// widget separado do menu global (FaixaDoMenu): a fonte é o SystemMenu, com estado e superfície
// próprios. Abrir este não abre o menu do app em foco, e o contrário também não.
import QtQuick
import QtQuick.Window
import "gurim.js" as Gurim

Item {
    id: botao

    required property QtObject fonte      // SystemMenu
    required property QtObject aparencia  // LookModel
    // O espaço até a faixa do menu global, com a linha fina no meio.
    readonly property int respiro: 17
    // O logo fica a 2 px do canto da tela, mas o clique vale desde o canto (x = 0, y = 0) e pela altura
    // toda da barra: jogar o mouse no canto e clicar sempre abre o menu, como a maçã do macOS.
    readonly property int recuo: 2
    readonly property bool aberto: fonte.openKey === "gurim"

    implicitHeight: 28
    width: recuo + bloco.width + respiro

    // Onde o logo está, para a superfície do menu aberto (o x é o da tela: a barra começa nela).
    function informar() {
        const p = bloco.mapToItem(null, 0, 0)
        fonte.titles = [{key: "gurim", x: p.x, width: bloco.width}]
        fonte.barHeight = botao.height
    }
    Timer {
        id: informarDepois
        interval: 0
        onTriggered: botao.informar()
    }
    onXChanged: informarDepois.start()
    onWidthChanged: informarDepois.start()
    onHeightChanged: informarDepois.start()
    Component.onCompleted: informarDepois.start()

    Rectangle {
        id: bloco
        objectName: "blocoDoMenu:gurim"
        x: botao.recuo
        anchors.verticalCenter: parent.verticalCenter
        height: botao.height - 6
        width: logo.width + 14
        radius: Gurim.raio(4, width, height)
        color: botao.aberto ? Qt.alpha(botao.aparencia.text, 0.14)
             : toque.containsMouse ? Qt.alpha(botao.aparencia.text, 0.07) : "transparent"
    }
    Rectangle {
        objectName: "divisaoDoLogo"
        x: botao.recuo + bloco.width + Math.round((botao.respiro - width) / 2)
        anchors.verticalCenter: parent.verticalCenter
        width: 1
        height: Math.round(botao.height * 0.45)
        color: Qt.alpha(botao.aparencia.text, 0.22)
    }
    Image {
        id: logo
        anchors.centerIn: bloco
        width: 17
        height: 17
        sourceSize: Qt.size(34, 34)
        source: "image://app/gurim-logo"
    }
    MouseArea {
        id: toque
        objectName: "toqueDoLogo"
        // do canto da tela até o meio do respiro, na altura toda da barra
        x: 0
        y: 0
        width: botao.recuo + bloco.width + Math.floor(botao.respiro / 2)
        height: botao.height
        hoverEnabled: true
        onPressed: {
            botao.informar()
            // Cada monitor tem o seu logo: o menu abre na tela deste, não na da ilha principal.
            if (botao.fonte.screen !== undefined)
                botao.fonte.screen = botao.Screen.name
            botao.fonte.open(botao.aberto ? "" : "gurim", bloco.mapToItem(null, 0, 0).x)
        }
    }
}
