// O painel dos papéis de parede (mod: WallpaperPanel, 72952-73389): o nome da pasta e o botão
// "Pasta", os botões da transição (o escolhido aceso) e as imagens da pasta, 4 por 3, cortadas
// para encher, com os cantos redondos; a roda vira as páginas e embaixo fica a página, ou por que
// não há nada. O clique numa imagem a põe como papel de parede desta tela. Medidas do mod
// (Layout, 73114-73155) a partir da margem de 10, que é a do painel aqui.
import QtQuick
import Ilha
import "gurim.js" as Gurim

Item {
    id: papeis
    objectName: "painelDosPapeisDeParede"

    // WallpapersModel.
    required property QtObject dados
    property color cor: "white"
    property color destaque: "#0A85FF"
    // O nível das animações (molas::Level).
    property int nivel: 0
    signal tocado()

    // O que se escreve sobre o destaque: branco, ou escuro sobre um claro (mod: AccentInk, 2921).
    readonly property color tinta: Gurim.sobre(destaque)
    // Gurim OS: textos secundários nunca abaixo de 0,75, para ler com nitidez.
    function tom(a) { return Qt.rgba(cor.r, cor.g, cor.b, a >= 0.4 ? Math.max(a, 0.75) : a) }
    // O destaque um pouco mais claro sob o mouse (mod: AccentLit, 2913).
    function destaqueAceso(a, luz) {
        return Qt.rgba(destaque.r + (1 - destaque.r) * 0.12 * luz, destaque.g + (1 - destaque.g) * 0.1 * luz, destaque.b, a)
    }

    // O que está sob o mouse acende e apaga com uma mola de 0,2 s (mod: Hover, 30896); é
    // decoração: das animações parciais em diante, na hora.
    property int luzesMexendo: 0
    readonly property bool animando: luzesMexendo > 0
    function avancar(segundos) {
        luzDaPasta.advance(segundos)
        for (const r of [transicoes, celulas])
            for (let i = 0; i < r.count; ++i) {
                const c = r.itemAt(i)
                if (c)
                    c.luz.advance(segundos)
            }
    }
    component Luz: Mola {
        seconds: 0.2
        level: papeis.nivel >= 1 ? 2 : 0
        readonly property bool mexendo: moving
        onMexendoChanged: papeis.luzesMexendo += mexendo ? 1 : -1
        Component.onDestruction: if (mexendo) papeis.luzesMexendo--
    }

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }
    component Rotulo: Text {
        font.family: inter.font.family
        font.pixelSize: 12 // 12,5 no mod; o Qt só aceita px inteiros
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    readonly property int colunas: 4
    readonly property int celula: 124
    readonly property int alturaDaCelula: 74
    readonly property int vao: 8
    readonly property int largura: colunas * celula + (colunas - 1) * vao
    readonly property int topoDasImagens: 28 + vao + 26 + vao
    readonly property int linhas: Math.max(1, Math.ceil(dados.pictures.length / colunas))
    // O rodapé ocupa o fim da última linha mais 14; o mod deixa meia margem embaixo.
    readonly property int fimDoRodape: topoDasImagens + linhas * (alturaDaCelula + vao) + 14

    implicitWidth: largura
    implicitHeight: fimDoRodape - 5

    // O nome da pasta, ou o que fazer (mod 73297-73304).
    Rotulo {
        objectName: "nomeDaPasta"
        width: pasta.x - papeis.vao
        height: 28
        text: papeis.dados.folder === "" ? qsTr("Escolha a pasta com suas imagens") : papeis.dados.folderName
        color: papeis.tom(0.92)
    }

    // "Pasta": o seletor do sistema (mod 73258-73275 e 73305-73313).
    Rectangle {
        id: pasta
        objectName: "botaoDaPasta"
        x: papeis.largura - width
        width: 96
        height: 28
        radius: height / 2
        color: papeis.destaqueAceso(0.9, luzDaPasta.value)
        Luz {
            id: luzDaPasta
            target: sobreAPasta.containsMouse ? 1 : 0
        }
        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Pasta")
        Accessible.onPressAction: papeis.dados.pickFolder()
        Rotulo {
            anchors.fill: parent
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Pasta")
            color: papeis.tinta
            font.weight: Font.DemiBold
        }
        MouseArea {
            id: sobreAPasta
            anchors.fill: parent
            hoverEnabled: true
            onClicked: {
                papeis.tocado()
                papeis.dados.pickFolder()
            }
        }
    }

    // As transições, a escolhida acesa (mod 73128-73137 e 73314-73328).
    Repeater {
        id: transicoes
        model: [qsTr("Esmaecer"), qsTr("Círculo"), qsTr("Deslizar"), qsTr("Zoom")]
        delegate: Rectangle {
            id: botao
            required property string modelData
            required property int index
            readonly property alias luz: luz
            readonly property bool escolhida: index === papeis.dados.transition
            objectName: "transicao:" + index
            x: index * (width + papeis.vao)
            y: 28 + papeis.vao
            width: Math.floor((papeis.largura - papeis.vao * 3) / 4)
            height: 26
            radius: height / 2
            color: escolhida ? papeis.destaqueAceso(0.9, luz.value) : papeis.tom(0.08 + 0.06 * luz.value)
            Luz {
                id: luz
                target: sobre.containsMouse ? 1 : 0
            }
            Accessible.role: Accessible.RadioButton
            Accessible.name: modelData
            Accessible.checked: escolhida
            Accessible.onPressAction: papeis.dados.chooseTransition(index)
            Rotulo {
                anchors.fill: parent
                horizontalAlignment: Text.AlignHCenter
                text: botao.modelData
                color: botao.escolhida ? papeis.tinta : papeis.tom(0.85)
                font.weight: Font.DemiBold
            }
            MouseArea {
                id: sobre
                anchors.fill: parent
                hoverEnabled: true
                onClicked: {
                    papeis.tocado()
                    papeis.dados.chooseTransition(botao.index)
                }
            }
        }
    }

    // As imagens da página: crescem um pouco sob o mouse, com a borda (mod 73329-73370).
    Repeater {
        id: celulas
        model: papeis.dados.pictures
        delegate: Item {
            id: imagem
            required property var modelData
            required property int index
            readonly property alias luz: luz
            readonly property real cresce: 3 * luz.value
            objectName: "imagem:" + modelData.name
            x: (index % papeis.colunas) * (papeis.celula + papeis.vao)
            y: papeis.topoDasImagens + Math.floor(index / papeis.colunas) * (papeis.alturaDaCelula + papeis.vao)
            width: papeis.celula
            height: papeis.alturaDaCelula
            Luz {
                id: luz
                target: sobre.containsMouse ? 1 : 0
            }
            Accessible.role: Accessible.Button
            Accessible.name: modelData.name
            Accessible.onPressAction: papeis.dados.choose(index)
            Rectangle {
                LuzDoCartao {}
                id: fundo
                x: -imagem.cresce
                y: -imagem.cresce
                width: imagem.width + 2 * imagem.cresce
                height: imagem.height + 2 * imagem.cresce
                radius: Gurim.raio(8, width, height)
                color: papeis.tom(0.08)
            }
            Capa {
                objectName: "miniatura"
                anchors.fill: fundo
                fonte: imagem.modelData.thumb
                raio: 8
            }
            Rectangle {
                anchors.fill: fundo
                visible: luz.value > 0.01
                radius: Gurim.raio(8, width, height)
                color: "transparent"
                border.width: 1.5
                border.color: papeis.tom(0.6 * luz.value)
            }
            MouseArea {
                id: sobre
                anchors.fill: parent
                hoverEnabled: true
                onClicked: {
                    papeis.tocado()
                    papeis.dados.choose(imagem.index)
                }
            }
        }
    }

    // A página (com mais de uma), ou por que não há nada (mod 73371-73388).
    Rotulo {
        objectName: "rodapeDosPapeis"
        y: papeis.fimDoRodape - 22
        width: papeis.largura
        height: 22
        color: papeis.tom(0.5)
        text: papeis.dados.loading && papeis.dados.count === 0 ? qsTr("Lendo…")
            : papeis.dados.folder !== "" && papeis.dados.count === 0 ? qsTr("Nenhuma imagem nesta pasta")
            : papeis.dados.pageCount > 1 ? (papeis.dados.page + 1) + " / " + papeis.dados.pageCount + "   "
                                           + qsTr("(a roda do mouse vira as páginas)")
            : ""
    }

    // A roda vira as páginas (mod: OnWheel, 73008), um dente por vez.
    WheelHandler {
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        onWheel: e => {
            if (e.angleDelta.y !== 0)
                papeis.dados.turnPage(e.angleDelta.y)
        }
    }
}
