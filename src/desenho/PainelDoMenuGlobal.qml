// Gurim OS: um painel do menu aberto do estilo Painel (MenuGlobalAberto): as linhas, com o separador,
// a marca, o atalho e a seta do submenu, que abre outro painel igual ao lado.
import QtQuick
import "gurim.js" as Gurim

Rectangle {
    id: painel
    objectName: "painelDoMenuGlobal"
    // O texto da linha marcada: escuro sobre um destaque claro (o verde-limão do Gurim), branco sobre um escuro.
    readonly property color sobreODestaque: {
        const c = raiz.aparencia.accentColor
        return 0.299 * c.r + 0.587 * c.g + 0.114 * c.b > 0.6 ? "#14170f" : "white"
    }
    required property Item raiz   // MenuGlobalAberto
    property var linhas: []
    property int aberta: -1   // a linha cujo submenu está aberto
    readonly property bool temaClaro: 0.299 * raiz.aparencia.text.r + 0.587 * raiz.aparencia.text.g
                                      + 0.114 * raiz.aparencia.text.b < 0.5
    // O app pode mudar o menu depois do AboutToShow: o submenu aberto acompanha.
    onLinhasChanged: if (sub.qual >= 0 && linhas[sub.qual])
        sub.setSource("PainelDoMenuGlobal.qml", {raiz: painel.raiz, linhas: linhas[sub.qual].children || []})
    readonly property real larguraDoTexto: {
        let maior = 160
        for (const l of linhas)
            if (!l.separator)
                maior = Math.max(maior, medidor.advanceWidth(l.label || "") + (l.shortcut ? medidor.advanceWidth(l.shortcut) + 40 : 0) + (l.submenu ? 24 : 0))
        return maior
    }
    width: Math.min(larguraDoTexto + 44, 460)
    height: coluna.height + 10
    radius: Gurim.raio(4, width, height)
    // Sem fundo próprio, quem desenha o fundo é a forma animada do menu aberto (MenuGlobalAberto).
    property bool fundoProprio: true
    color: fundoProprio ? Qt.alpha(temaClaro ? raiz.aparencia.background : raiz.aparencia.panelTint, 0.96) : "transparent"
    border.width: fundoProprio ? 1 : 0
    border.color: Qt.alpha(raiz.aparencia.text, 0.12)

    // FontMetrics, não TextMetrics: só ele tem advanceWidth(texto) como função.
    FontMetrics {
        id: medidor
        font.family: raiz.familia
        font.pixelSize: 13
    }

    MouseArea { anchors.fill: parent; hoverEnabled: true } // o clique no painel não fecha

    Column {
        id: coluna
        x: 5
        y: 5
        width: painel.width - 10

        Repeater {
            model: painel.linhas

            Item {
                id: linha
                objectName: "linhaDoMenuGlobal:" + (modelData.label || "")
                required property var modelData
                required property int index
                readonly property bool separador: modelData.separator === true
                readonly property bool ativa: !separador && modelData.enabled !== false
                readonly property bool marcada: ativa && (toque.containsMouse || painel.aberta === index)
                width: coluna.width
                height: separador ? 11 : 26

                Rectangle {
                    visible: linha.separador
                    anchors.verticalCenter: parent.verticalCenter
                    x: 6
                    width: parent.width - 12
                    height: 1
                    color: Qt.alpha(raiz.aparencia.text, 0.12)
                }
                Rectangle {
                    visible: !linha.separador
                    anchors.fill: parent
                    radius: Gurim.raio(4, width, height)
                    color: linha.marcada ? raiz.aparencia.accentColor : "transparent"
                }
                Text {
                    visible: !linha.separador
                    x: 10
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width - 20 - atalho.width
                    elide: Text.ElideRight
                    color: linha.marcada ? painel.sobreODestaque : raiz.aparencia.text
                    opacity: linha.ativa ? 1 : 0.45
                    font.family: raiz.familia
                    font.pixelSize: 13
                    text: (linha.modelData.toggle > 0 ? (linha.modelData.checked ? (linha.modelData.toggle === 2 ? "● " : "✓ ") : "    ") : "")
                          + (linha.modelData.label || "")
                }
                Text {
                    id: atalho
                    visible: !linha.separador
                    anchors.right: parent.right
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    color: linha.marcada ? painel.sobreODestaque : raiz.aparencia.text
                    opacity: linha.marcada ? 0.85 : 0.5
                    font.family: Gurim.ligado() ? raiz.aparencia.labelFont : "monospace"
                    font.pixelSize: linha.modelData.submenu ? 13 : 11
                    text: linha.modelData.submenu ? "›" : (linha.modelData.shortcut || "")
                }
                MouseArea {
                    id: toque
                    anchors.fill: parent
                    hoverEnabled: true
                    enabled: linha.ativa
                    onContainsMouseChanged: {
                        if (!containsMouse)
                            return
                        if (linha.modelData.submenu) {
                            painel.aberta = linha.index
                            raiz.fonte.prepare(linha.modelData.id)
                        } else {
                            painel.aberta = -1
                        }
                    }
                    onClicked: {
                        if (linha.modelData.submenu) {
                            painel.aberta = linha.index
                            raiz.fonte.prepare(linha.modelData.id)
                        } else {
                            raiz.acionar(linha.modelData)
                        }
                    }
                }
            }
        }
    }

    // O submenu aberto, à direita (ou à esquerda, sem espaço).
    Loader {
        id: sub
        active: painel.aberta >= 0 && painel.aberta < painel.linhas.length && painel.linhas[painel.aberta].submenu === true
        readonly property real topo: {
            let y = 5
            for (let i = 0; i < painel.aberta; ++i)
                y += painel.linhas[i].separator ? 11 : 26
            return y - 5
        }
        // Um arquivo carregado pelo nome (o painel abre outro igual a ele), de novo a cada submenu.
        readonly property int qual: active ? painel.aberta : -1
        onQualChanged: {
            if (qual < 0) {
                source = ""
                return
            }
            setSource("PainelDoMenuGlobal.qml", {raiz: painel.raiz, linhas: painel.linhas[qual].children || []})
        }
        onLoaded: {
            const global = painel.mapToItem(painel.raiz, painel.width - 3, 0)
            x = global.x + item.width > painel.raiz.width ? -item.width + 3 : painel.width - 3
            y = Math.min(topo, painel.raiz.height - painel.mapToItem(painel.raiz, 0, 0).y - item.height - 4)
        }
    }
}
