// Gurim OS: a faixa da esquerda do estilo Painel (islandBar 3), como a barra de menus do macOS: o
// nome do app em foco em negrito (o menu da janela) e os menus do app (o menu global, GlobalMenu).
// O logo do Gurim (o menu do sistema) é outro widget, BotaoDoSistema.qml, com fonte própria. Um clique abre o menu numa superfície por cima da tela
// (MenuGlobalAberto.qml); com um aberto, passar o mouse por outro título troca o menu.
// Os menus que não cabem ficam no "»", como submenus.
import QtQuick
import QtQuick.Window
import "gurim.js" as Gurim

Item {
    id: faixa

    required property QtObject fonte      // GlobalMenu
    required property QtObject aparencia  // LookModel
    property real larguraMaxima: 800
    // O espaço entre o logo e o nome do app, com a linha no meio.
    readonly property int respiroDoLogo: 17

    implicitHeight: 28
    width: Math.min(linha.width, larguraMaxima)
    clip: true

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    // Os títulos: o do Gurim, o do app e os menus dele.
    readonly property var titulos: {
        const lista = [{key: "app", label: fonte.appName, negrito: true}]
        for (const m of fonte.menus)
            lista.push({key: String(m.id), label: m.label, enabled: m.enabled})
        if (fonte.menus.length > 0)
            lista.push({key: "mais", label: "»"})
        return lista
    }
    // Quantos títulos cabem, sem contar o "»". O nome do app fica sempre.
    property int cabem: 1
    function medir() {
        const menus = repetidor.count - (fonte.menus.length > 0 ? 1 : 0)
        const largura = i => repetidor.itemAt(i) ? repetidor.itemAt(i).width + linha.spacing : 0
        let total = 0
        for (let i = 0; i < menus; ++i)
            total += largura(i)
        if (total - linha.spacing <= larguraMaxima) {
            cabem = menus
            return
        }
        let usado = largura(menus) // o "»"
        let n = 0
        while (n < menus && usado + largura(n) - linha.spacing <= larguraMaxima)
            usado += largura(n++)
        cabem = Math.max(1, n)
    }

    // Onde cada título está, para a superfície do menu aberto (o x é o da tela: a barra começa nela).
    function informar() {
        const lugares = []
        for (let i = 0; i < repetidor.count; ++i) {
            const t = repetidor.itemAt(i)
            if (!t || !t.visible)
                continue
            const p = t.fundo.mapToItem(null, 0, 0)
            lugares.push({key: t.chave, x: p.x, width: t.fundo.width})
        }
        fonte.titles = lugares
        fonte.barHeight = faixa.height
    }
    Timer {
        id: informarDepois
        interval: 0
        onTriggered: {
            faixa.medir()
            linha.forceLayout()
            faixa.informar()
        }
    }
    onLarguraMaximaChanged: informarDepois.start()
    onTitulosChanged: informarDepois.start()
    onXChanged: informarDepois.start()
    Component.onCompleted: informarDepois.start()

    Row {
        id: linha
        height: faixa.height
        spacing: 2

        Repeater {
            id: repetidor
            model: faixa.titulos

            // O logo fica no canto da tela, separado do menu do app por um respiro e uma linha fina:
            // é o menu do sistema, não um título do app.
            Item {
                id: titulo
                objectName: "tituloDoMenu:" + modelData.key
                required property var modelData
                required property int index
                readonly property string chave: modelData.key
                visible: chave === "mais" ? faixa.cabem < index : index < faixa.cabem
                readonly property bool aberto: faixa.fonte.openKey === chave
                readonly property bool ehLogo: modelData.logo === true
                readonly property Item fundo: bloco
                height: faixa.height
                width: bloco.width + (ehLogo ? faixa.respiroDoLogo : 0)
                onWidthChanged: informarDepois.start()

                Rectangle {
                    id: bloco
                    objectName: "blocoDoMenu:" + titulo.chave
                    anchors.verticalCenter: parent.verticalCenter
                    height: faixa.height - 6
                    width: (titulo.ehLogo ? logo.width + 14 : texto.implicitWidth + 18)
                    radius: Gurim.raio(4, width, height)
                    color: titulo.aberto ? Qt.alpha(faixa.aparencia.text, 0.14)
                         : toque.containsMouse ? Qt.alpha(faixa.aparencia.text, 0.07) : "transparent"
                }
                Rectangle {
                    objectName: "divisaoDoLogo"
                    visible: titulo.ehLogo
                    x: bloco.width + Math.round((faixa.respiroDoLogo - width) / 2)
                    anchors.verticalCenter: parent.verticalCenter
                    width: 1
                    height: Math.round(faixa.height * 0.45)
                    color: Qt.alpha(faixa.aparencia.text, 0.22)
                }

                Image {
                    id: logo
                    visible: titulo.modelData.logo === true
                    anchors.centerIn: bloco
                    width: 17
                    height: 17
                    sourceSize: Qt.size(34, 34)
                    source: visible ? "image://app/gurim-logo" : ""
                }
                Text {
                    id: texto
                    visible: !titulo.modelData.logo
                    anchors.centerIn: bloco
                    color: faixa.aparencia.text
                    opacity: titulo.modelData.enabled === false ? 0.45 : 1
                    font.family: inter.font.family
                    font.pixelSize: 13
                    font.weight: titulo.modelData.negrito ? Font.Bold : Font.Medium
                    text: titulo.modelData.label
                }
                MouseArea {
                    id: toque
                    anchors.fill: bloco
                    hoverEnabled: true
                    onPressed: {
                        const p = bloco.mapToItem(null, 0, 0)
                        if (faixa.fonte.screen !== undefined)
                            faixa.fonte.screen = faixa.Screen.name
                        faixa.fonte.open(titulo.aberto ? "" : titulo.chave, p.x)
                    }
                }
            }
        }
    }
}
