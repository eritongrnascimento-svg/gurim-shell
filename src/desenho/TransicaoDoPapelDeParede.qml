// A imagem chegando como papel de parede de uma tela (mod: WallpaperChangeThreadProc, 72710-72866):
// desenhada como o Plasma a põe (o modo e a cor em volta lidos antes, como o mod lê o
// IDesktopWallpaper, 72715), numa superfície logo acima da área de trabalho e abaixo das janelas,
// que o aplicativo põe na tela e anda (wallpaper_binding.h): `t` de 0 a 1 em 0,7 s, depois o
// papel de parede de verdade troca embaixo dela e ela some (a opacidade da raiz).
// shortcut: no desenho por software (o dos testes) o círculo vira um quadrado em volta dele: a
// máscara pede sombreadores, como a da capa (Capa.qml); roteiro manual 52.
import QtQuick
import QtQuick.Effects

Item {
    id: transicao
    objectName: "transicaoDoPapelDeParede"

    // A imagem, a transição (0 esmaecer, 1 círculo, 2 deslizar, 3 zoom; mod 72370), de onde o
    // círculo cresce (o item na pílula), o modo do Image do Qt que o Plasma usa (FillMode do
    // org.kde.image) e a cor em volta de uma imagem menor que a tela.
    property url imagem
    property int tipo: 1
    property point origem: Qt.point(width / 2, height / 2)
    property int modo: Image.PreserveAspectCrop
    property color fundo: "black"
    property real t: 0
    // "lendo", "pronta" ou "falhou" (sem a imagem, a troca vem sem a transição: mod 72737).
    readonly property string estado: foto.status === Image.Ready ? "pronta"
        : foto.status === Image.Error || (foto.status === Image.Null && imagem != "") ? "falhou" : "lendo"

    // Mod 72798: devagar, depressa e devagar (cúbica).
    readonly property real k: t < 0.5 ? 4 * t * t * t : 1 - Math.pow(-2 * t + 2, 3) / 2
    // Até o canto mais longe da origem (mod 72790).
    readonly property real alcance: Math.hypot(Math.max(origem.x, width - origem.x), Math.max(origem.y, height - origem.y))
    readonly property real raio: alcance * k
    readonly property bool circulo: tipo === 1
    readonly property bool comSombreador: GraphicsInfo.api !== GraphicsInfo.Software

    // Por onde a imagem aparece: a tela toda, ou (no círculo sem sombreadores) o quadrado em
    // volta dele.
    Item {
        id: janela
        visible: !(transicao.circulo && transicao.comSombreador)
        x: transicao.circulo && !transicao.comSombreador ? transicao.origem.x - transicao.raio : 0
        y: transicao.circulo && !transicao.comSombreador ? transicao.origem.y - transicao.raio : 0
        width: transicao.circulo && !transicao.comSombreador ? 2 * transicao.raio : transicao.width
        height: transicao.circulo && !transicao.comSombreador ? 2 * transicao.raio : transicao.height
        clip: transicao.circulo && !transicao.comSombreador

        // A imagem e a cor em volta, do tamanho da tela (mod: drawPicture, 72813); deslizando
        // da direita (72841) ou crescendo do meio (72845).
        Item {
            id: quadro
            objectName: "quadro"
            x: -janela.x + (transicao.tipo === 2 ? (1 - transicao.k) * transicao.width : 0)
            y: -janela.y
            width: transicao.width
            height: transicao.height
            scale: transicao.tipo === 3 ? 1.12 - 0.12 * transicao.k : 1
            opacity: transicao.tipo === 2 ? 0.4 + 0.6 * transicao.k : transicao.circulo ? 1 : transicao.k
            Rectangle {
                anchors.fill: parent
                color: transicao.fundo
            }
            Image {
                id: foto
                anchors.fill: parent
                source: transicao.imagem
                fillMode: transicao.modo
                // Lida já do tamanho da tela, virada como a foto diz (mod 72510).
                sourceSize: Qt.size(Math.ceil(transicao.width * Screen.devicePixelRatio),
                                    Math.ceil(transicao.height * Screen.devicePixelRatio))
                autoTransform: true
                asynchronous: true
                cache: false
            }
        }
    }

    // O círculo de verdade (mod 72824-72838).
    MultiEffect {
        visible: transicao.circulo && transicao.comSombreador
        anchors.fill: parent
        source: janela
        maskEnabled: true
        maskSource: mascara
        maskThresholdMin: 0.5
        maskSpreadAtMin: 1
    }
    Item {
        id: mascara
        anchors.fill: parent
        visible: false
        layer.enabled: transicao.circulo && transicao.comSombreador
        Rectangle {
            x: transicao.origem.x - transicao.raio
            y: transicao.origem.y - transicao.raio
            width: 2 * transicao.raio
            height: width
            radius: transicao.raio
        }
    }
}
