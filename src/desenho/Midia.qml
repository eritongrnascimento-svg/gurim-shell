// O conteúdo do painel "o que está tocando": as fichas (com dois aplicativos ou mais), o
// tocador (a capa, a música, o artista, o aplicativo, a linha do tempo e os controles) numa
// das cinco aparências do mod, o volume do aplicativo, o do dispositivo e o mixer, que
// começa recolhido. Medidas do mod (MediaPanel::Layout, 95323, e MediaPlayerLayout, 48549),
// em pixels a 100%; o painel tem 400 de largura (kMediaWidth), com o espaço interno de 16, e
// cresce inteiro com o tamanho do painel (islandMediaPanelSize, que o Painel aplica).
import QtQuick
import QtQuick.Shapes
import Ilha
import "gurim.js" as Gurim

Item {
    id: midia

    // MediaModel e SoundModel.
    required property QtObject dados
    required property QtObject som
    property color cor: "white"
    property color fundo: "black"
    // A cor de destaque: a linha do tempo do Windows 11 e os tons do Pixel sem capa.
    property color destaque: "#3d8bfd"
    // O nível das animações (molas::Level).
    property int nivel: 0
    // Um toque em um controle: o painel aberto pelo mouse parado passa a ficar aberto.
    signal tocado()

    readonly property int largura: 400 - 2 * 16
    readonly property bool comFichas: dados.players.length > 1
    // 0 a usual, 1 Pixel, 2 One UI, 3 Windows 11, 4 só a capa.
    readonly property int aparencia: dados.panelStyle
    readonly property bool pixel: aparencia === 1
    readonly property bool temaClaro: fundo.hslLightness > 0.5
    // A cor dos textos e dos controles: os do Pixel, claros sobre o cartão escuro; brancos
    // sobre a capa no "só a capa".
    readonly property color tinta: pixel ? tons.texto : aparencia === 4 ? "white" : cor
    // A cor média da capa ("transparent" sem capa) e a semente dos tons.
    property color corDaCapa: "transparent"
    readonly property bool temCorDaCapa: corDaCapa.a > 0
    readonly property color semente: temCorDaCapa ? corDaCapa : destaque
    // Os tons do Pixel, tirados da capa (mod: MediaArtColorsFrom, 48493).
    readonly property var tons: ({
        sombra: dados.tone(semente, 0.55, 0.3),
        superficie: dados.tone(semente, 0.25, 0.2),
        botao: dados.tone(semente, 0.65, 0.86),
        tintaDoBotao: dados.tone(semente, 0.1, 0.1),
        texto: dados.tone(semente, 0.1, 0.96),
        textoFraco: dados.tone(semente, 0.12, 0.8)
    })
    // No "só a capa", a música e o artista aparecem só com o mouse sobre ela (o da camada de agora).
    property bool sobACapaAgora: false

    // As animações do tocador, que a superfície dos painéis avança: a linha do Pixel
    // ondula enquanto toca (0,8 s para crescer, 0,55 s para endireitar) e anda com as
    // animações todas; o tocar vira quadrado enquanto toca (0,25 s). São decorações: das
    // animações parciais em diante, na hora (mod: SpringDecoration, 3159).
    readonly property int nivelDasDecoracoes: nivel >= 1 ? 2 : 0
    readonly property bool ondulando: pixel && dados.playing && dados.duration > 0
    property real fase: 0
    Mola {
        id: onda
        target: midia.ondulando ? 1 : 0
        seconds: midia.ondulando ? 0.8 : 0.55
        level: midia.nivelDasDecoracoes
    }
    Mola {
        id: formaDoTocar
        target: midia.dados.playing ? 1 : 0
        seconds: 0.25
        level: midia.nivelDasDecoracoes
    }
    // A troca de música (m_mediaBlend, 49006, 94819 e 94923): de 0 a 1 em 0,42 s, só com as animações
    // todas (94813), e nunca ao abrir. `ultimo` é a foto do que o tocador mostrava; ao mudar a música
    // (o título, o artista, a capa, se há uma, ou o aplicativo; 94798), ela vira `anterior`, que sai
    // enquanto o de agora entra. O modelo muda tudo de uma vez (`changed`), então a foto vem de antes.
    property var anterior: null
    property var ultimo: null
    readonly property alias mistura: misturaDaMusica
    readonly property bool misturando: misturaDaMusica.value < 1 || misturaDaMusica.moving
    Mola {
        id: misturaDaMusica
        value: 1
        target: 1
        seconds: 0.42
        level: midia.nivelDasDecoracoes
    }
    // A cor do cartão do One UI (m_tintShown, 94930 e 96377): a da capa de verdade, a última, que vai para a
    // nova com uma mola de 0,55 s (uma decoração); a primeira vez, direto.
    property color corDoTom: "transparent"
    property bool tomPronto: false
    readonly property alias tomR: molaR
    readonly property alias tomG: molaG
    readonly property alias tomB: molaB
    readonly property alias tomA: molaA
    Mola { id: molaR; seconds: 0.55; level: midia.nivelDasDecoracoes; target: midia.corDoTom.r }
    Mola { id: molaG; seconds: 0.55; level: midia.nivelDasDecoracoes; target: midia.corDoTom.g }
    Mola { id: molaB; seconds: 0.55; level: midia.nivelDasDecoracoes; target: midia.corDoTom.b }
    Mola { id: molaA; seconds: 0.55; level: midia.nivelDasDecoracoes; target: midia.corDoTom.a > 0 && midia.dados.artUrl !== "" ? 1 : 0 }
    onCorDaCapaChanged: {
        if (corDaCapa.a <= 0)
            return
        corDoTom = corDaCapa
        if (ultimo !== null)
            ultimo.corDaCapa = corDaCapa // a foto guarda a última de verdade, não o "transparent" de quando a capa muda
        if (!tomPronto) {
            molaR.value = corDaCapa.r
            molaG.value = corDaCapa.g
            molaB.value = corDaCapa.b
            molaA.value = 1
            tomPronto = true
        }
    }
    function foto() {
        return {
            present: dados.present, title: dados.title, artist: dados.artist, artUrl: dados.artUrl,
            appName: dados.appName, appIcon: dados.appIcon, duration: dados.duration, canSeek: dados.canSeek,
            progress: dados.progress, elapsedText: dados.elapsedText, remainingText: dados.remainingText,
            canPrevious: dados.canPrevious, canNext: dados.canNext, canPlayPause: dados.canPlayPause,
            playing: dados.playing, corDaCapa: corDaCapa
        }
    }
    function confere() {
        const agora = foto()
        const antes = ultimo
        if (antes !== null && nivel === 0 && (antes.present !== agora.present || antes.title !== agora.title
                                              || antes.artist !== agora.artist || antes.artUrl !== agora.artUrl
                                              || antes.appName !== agora.appName)) {
            anterior = antes
            misturaDaMusica.value = 0
        }
        ultimo = agora
    }
    Component.onCompleted: ultimo = foto()
    Connections {
        target: midia.dados
        function onChanged() { midia.confere() }
        // A posição anda no relógio da música (a foto dela também).
        function onPositionChanged() {
            if (midia.ultimo !== null) {
                midia.ultimo.progress = midia.dados.progress
                midia.ultimo.elapsedText = midia.dados.elapsedText
                midia.ultimo.remainingText = midia.dados.remainingText
            }
        }
    }
    // Acabou a mistura: a de antes sai de vez (94924-94928).
    onMisturandoChanged: if (!misturando) anterior = null

    readonly property bool animando: onda.moving || formaDoTocar.moving || misturaDaMusica.moving || molaR.moving || molaG.moving || molaB.moving || molaA.moving || (ondulando && nivel === 0)
    function avancar(segundos) {
        onda.advance(segundos)
        formaDoTocar.advance(segundos)
        misturaDaMusica.advance(segundos)
        molaR.advance(segundos)
        molaG.advance(segundos)
        molaB.advance(segundos)
        molaA.advance(segundos)
        // Mod: kSquiggleSpeed, 8 px por segundo, dentro de um comprimento de onda.
        if (ondulando && nivel === 0)
            fase = (fase + 8 * segundos) % 20
    }

    // Onde ficam as partes do tocador em cada aparência, a partir do topo dele (mod:
    // MediaPlayerLayout, 48549, número por número, com o painel de 400 e o espaço de 16; aqui
    // a partir do espaço interno do painel).
    function disposicao(aparencia, comLinha) {
        const largura = 400, pad = 16, dentro = largura - 2 * pad
        const vazio = Qt.rect(0, 0, 0, 0)
        const r = (esquerda, topo, direita, fundo) => Qt.rect(esquerda - pad, topo, direita - esquerda, fundo - topo)
        const d = { card: vazio, strip: vazio, cover: vazio, title: vazio, artist: vazio, app: vazio,
                    timeline: vazio, times: vazio, previous: vazio, playPause: vazio, next: vazio }
        let y = 0
        // Os três botões numa fila, no meio, encolhidos juntos se não couberem.
        const botoes = (topo, lado, play, folga) => {
            const k = Math.min(1, dentro / (lado * 2 + play + folga * 2))
            lado *= k; play *= k; folga *= k
            const faixa = Math.max(lado, play), meio = largura / 2
            d.playPause = r(meio - play / 2, topo + (faixa - play) / 2, meio + play / 2, topo + (faixa + play) / 2)
            d.previous = r(meio - play / 2 - folga - lado, topo + (faixa - lado) / 2, meio - play / 2 - folga,
                           topo + (faixa + lado) / 2)
            d.next = r(meio + play / 2 + folga, topo + (faixa - lado) / 2, meio + play / 2 + folga + lado,
                       topo + (faixa + lado) / 2)
            return faixa
        }
        if (aparencia === 1) {
            // O Pixel (Android 13 a 15): a capa enche um cartão de 184, o ícone do app em cima,
            // a música embaixo com o tocar grande à direita, e a linha ondulada entre os outros.
            const lado = pad - 6, borda = 16, botao = 48, folga = 4
            d.card = r(lado, y, largura - lado, y + 184)
            d.cover = d.card
            d.app = r(lado + borda, y + borda, lado + borda + 24, y + borda + 24)
            const fila = y + 184 - 8 - botao
            d.previous = r(lado + folga, fila, lado + folga + botao, fila + botao)
            d.next = r(largura - lado - folga - botao, fila, largura - lado - folga, fila + botao)
            d.playPause = r(largura - lado - borda - botao, fila - borda - botao, largura - lado - borda, fila - borda)
            const direita = Math.max(lado + borda + 1, largura - lado - borda - botao - borda)
            d.artist = r(lado + borda, fila - borda - 20, direita, fila - borda)
            d.title = r(lado + borda, fila - borda - 44, direita, fila - borda - 20)
            if (comLinha) {
                d.timeline = r(lado + folga + botao + folga, fila, largura - lado - folga - botao - folga, fila + botao)
                d.times = r(lado + folga + botao + folga, fila + botao / 2 + 6,
                            largura - lado - folga - botao - folga, fila + botao / 2 + 20)
            }
            y += 184 + 12
        } else if (aparencia === 2) {
            // O One UI 7: um cartão bem redondo na cor da capa, uma capa pequena à esquerda e
            // a música ao lado, a linha fina com os tempos e os controles espalhados embaixo.
            const lado = pad - 6, borda = 20
            let cy = y + borda
            d.cover = r(lado + borda, cy, lado + borda + 56, cy + 56)
            const esquerda = lado + borda + 56 + 14, direita = Math.max(esquerda + 1, largura - lado - borda)
            d.title = r(esquerda, cy + 6, direita, cy + 30)
            d.artist = r(esquerda, cy + 30, direita, cy + 50)
            cy += 56 + 18
            if (comLinha) {
                d.timeline = r(lado + borda, cy, largura - lado - borda, cy + 4)
                d.times = r(lado + borda, cy + 10, largura - lado - borda, cy + 26)
                cy += 4 + 6 + 16 + 6
            }
            cy += botoes(cy, 48, 56, 36) + 14
            d.card = r(lado, y, largura - lado, cy)
            y = cy + 12
        } else if (aparencia === 3) {
            // O Windows 11: um cartão como os dos seus painéis, o app em cima, a música à
            // esquerda com a capa à direita, botões pequenos sob a música; a linha embaixo.
            const lado = pad - 6, borda = 14, cy = y + borda, esquerda = lado + borda
            d.cover = r(largura - lado - borda - 88, cy, largura - lado - borda, cy + 88)
            const direita = Math.max(esquerda + 1, largura - lado - borda - 88 - 12)
            d.app = r(esquerda, cy, direita, cy + 18)
            d.title = r(esquerda, cy + 24, direita, cy + 46)
            d.artist = r(esquerda, cy + 46, direita, cy + 66)
            const topo = cy + 70, x0 = esquerda - 8
            d.previous = r(x0, topo, x0 + 40, topo + 34)
            d.playPause = r(x0 + 44, topo, x0 + 84, topo + 34)
            d.next = r(x0 + 88, topo, x0 + 128, topo + 34)
            let fundo = Math.max(cy + 88, topo + 34) + 12
            if (comLinha) {
                d.timeline = r(esquerda, fundo + 8, largura - lado - borda, fundo + 12)
                d.times = r(esquerda, fundo + 20, largura - lado - borda, fundo + 36)
                fundo += 40
            }
            d.card = r(lado, y, largura - lado, fundo + borda - 4)
            y = fundo + borda - 4 + 12
        } else if (aparencia === 4) {
            // Só a capa, grande: os botões numa faixa semitransparente sobre o pé dela, a
            // linha ao longo do pé da faixa, a música e o artista em cima (sob o mouse).
            const lado = Math.min(dentro, 256), esquerda = Math.round((largura - lado) / 2)
            d.cover = r(esquerda, y, esquerda + lado, y + lado)
            const faixa = Math.min(64, lado / 2), borda = 14
            d.strip = r(esquerda, y + lado - faixa, esquerda + lado, y + lado)
            d.title = r(esquerda + borda, y + 10, esquerda + lado - borda, y + 32)
            d.artist = r(esquerda + borda, y + 32, esquerda + lado - borda, y + 52)
            if (comLinha)
                d.timeline = r(esquerda + borda, y + lado - 12, esquerda + lado - borda, y + lado - 8)
            botoes(y + lado - faixa + (faixa - 12 - 44) / 2, 40, 44, 20)
            y += lado + 12
        } else {
            // A usual: a capa de 96 com a música, o artista e o app ao lado, a linha do tempo,
            // os controles no meio.
            d.cover = r(pad, y, pad + 96, y + 96)
            d.title = r(pad + 110, y + 14, largura - pad, y + 34)
            d.artist = r(pad + 110, y + 34, largura - pad, y + 54)
            d.app = r(pad + 110, y + 54, largura - pad, y + 74)
            y += 96 + 18
            if (comLinha) {
                d.timeline = r(pad, y, largura - pad, y + 6)
                d.times = r(pad, y + 10, largura - pad, y + 26)
                y += 28
            }
            y += botoes(y, 44, 52, 18) + 12
        }
        // Mod: MediaCoverRadius (48517).
        d.coverRadius = [10, 28, 14, 4, 20][aparencia] ?? 10
        d.bottom = y
        return d
    }
    // O som do aplicativo que toca, como SoundModel::streams o descreve, ou nada.
    readonly property var somDoAplicativo: {
        const lista = som.streams
        for (let i = 0; i < lista.length; ++i)
            if (lista[i].id === dados.stream)
                return lista[i]
        return null
    }

    implicitWidth: largura
    implicitHeight: coluna.height

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    // O tocador numa camada: a música de agora ou a de antes, que sai enquanto a nova entra (mod:
    // DrawPlayer, 96062, desenhado duas vezes, 96480-96509). A de antes mostra o que a música tinha
    // (`d` é então uma foto, e `corDaCapa` a cor da capa dela) e não recebe o mouse.
    component CamadaDoTocador: Item {
        id: camada
        property bool atual: true
        property var d
        property color corDaCapa: "transparent"
        readonly property var l: midia.disposicao(midia.aparencia, d.duration > 0)
        readonly property bool temCorDaCapa: corDaCapa.a > 0
        readonly property color semente: temCorDaCapa ? corDaCapa : midia.destaque
        readonly property var tons: ({
            sombra: midia.dados.tone(semente, 0.55, 0.3),
            superficie: midia.dados.tone(semente, 0.25, 0.2),
            botao: midia.dados.tone(semente, 0.65, 0.86),
            tintaDoBotao: midia.dados.tone(semente, 0.1, 0.1),
            texto: midia.dados.tone(semente, 0.1, 0.96),
            textoFraco: midia.dados.tone(semente, 0.12, 0.8)
        })
        readonly property color tinta: midia.pixel ? tons.texto : midia.aparencia === 4 ? "white" : midia.cor
        readonly property real palavras: midia.aparencia !== 4 || !d.present ? 1 : atual && midia.sobACapaAgora ? 1 : 0
        enabled: atual
        width: parent.width
        height: l.bottom

        Rectangle {
            LuzDoCartao {}
            id: capa
            objectName: "capa"
            x: camada.l.cover.x
            y: camada.l.cover.y
            width: camada.l.cover.width
            height: camada.l.cover.height
            radius: camada.l.coverRadius
            // Sem capa, o cartão do Pixel fica na cor dela (a do destaque, sem capa).
            color: midia.pixel ? camada.tons.superficie : Qt.alpha(midia.cor, 0.1)
            Accessible.role: Accessible.Button
            Accessible.name: qsTr("Mostrar %1").arg(camada.d.appName)

            // A cor média da capa, para os tons do Pixel e do One UI (mod: m_coverColor).
            // (No meio, por baixo da imagem: nos cantos, a capa redonda a deixaria aparecer.)
            Canvas {
                id: amostra
                anchors.centerIn: parent
                width: 8
                height: 8
                readonly property string fonte: camada.d.artUrl
                onFonteChanged: {
                    if (!camada.atual)
                        return
                    midia.corDaCapa = "transparent"
                    if (fonte !== "")
                        loadImage(fonte)
                    requestPaint()
                }
                onImageLoaded: requestPaint()
                onPaint: {
                    if (!camada.atual)
                        return
                    const c = getContext("2d")
                    c.clearRect(0, 0, 8, 8)
                    if (fonte === "" || !isImageLoaded(fonte))
                        return
                    c.drawImage(fonte, 0, 0, 8, 8)
                    const d = c.getImageData(0, 0, 8, 8).data
                    let r = 0, g = 0, b = 0, n = 0
                    for (let i = 0; i < d.length; i += 4) {
                        if (d[i + 3] < 128)
                            continue
                        r += d[i]; g += d[i + 1]; b += d[i + 2]; ++n
                    }
                    if (n > 0)
                        midia.corDaCapa = Qt.rgba(r / n / 255, g / n / 255, b / n / 255, 1)
                }
            }
            Icone {
                visible: !imagem.pronta && !midia.pixel
                anchors.centerIn: parent
                nome: "music"
                cor: Qt.alpha(midia.cor, 0.75)
                tamanho: Math.min(36, parent.height * 0.4)
            }
            Capa {
                id: imagem
                anchors.fill: parent
                fonte: camada.d.artUrl
                raio: capa.radius
            }
            // A sombra do Pixel sobre a capa (mod: a cor da borda a 60%, sem o degradê).
            Rectangle {
                LuzDoCartao {}
                visible: midia.pixel && imagem.pronta
                anchors.fill: parent
                radius: parent.radius
                color: Qt.alpha(camada.tons.sombra, 0.6)
            }
            // Só a capa: a faixa dos botões embaixo e, sob o mouse, a do título em cima.
            Rectangle {
                objectName: "faixa"
                visible: midia.aparencia === 4
                x: camada.l.strip.x - capa.x
                y: camada.l.strip.y - capa.y
                width: camada.l.strip.width
                height: camada.l.strip.height
                bottomLeftRadius: capa.radius
                bottomRightRadius: capa.radius
                color: Qt.rgba(0, 0, 0, 0.42)
            }
            Rectangle {
                visible: midia.aparencia === 4 && camada.palavras > 0
                width: parent.width
                height: camada.l.artist.y + camada.l.artist.height + 10 - capa.y
                topLeftRadius: capa.radius
                topRightRadius: capa.radius
                color: Qt.rgba(0, 0, 0, 0.45 * camada.palavras)
            }
            HoverHandler {
                onHoveredChanged: if (camada.atual) midia.sobACapaAgora = hovered
            }
            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onPressed: midia.tocado()
                onClicked: camada.d.raise()
            }
        }

        Rolante {
            objectName: "musica"
            x: camada.l.title.x
            y: camada.l.title.y
            width: camada.l.title.width
            height: camada.l.title.height
            opacity: camada.palavras
            text: camada.d.present ? camada.d.title : qsTr("Nada tocando")
            rolando: true
            color: camada.tinta
            font.family: inter.font.family
            font.pixelSize: midia.aparencia === 1 || midia.aparencia === 2 ? 16 : midia.aparencia === 3 ? 14 : 15
            font.weight: Font.DemiBold
        }
        Rolante {
            objectName: "artista"
            x: camada.l.artist.x
            y: camada.l.artist.y
            width: camada.l.artist.width
            height: camada.l.artist.height
            opacity: camada.palavras
            text: camada.d.artist
            rolando: true
            color: midia.pixel ? camada.tons.textoFraco : Qt.alpha(camada.tinta, 0.75)
            font.family: inter.font.family
            font.pixelSize: midia.aparencia === 1 || midia.aparencia === 2 ? 14 : midia.aparencia === 3 ? 12 : 13
        }
        // O aplicativo: o nome (a usual e o Windows 11) ou, no Pixel, só o ícone.
        // O ícone de 14 e 5 de folga antes do nome, a 0,8, só se o app tem ícone (mod: 96242-96251).
        Inicial {
            id: iconeAoLadoDoNome
            objectName: "iconeAoLadoDoNome"
            visible: camada.l.app.width > 0 && !midia.pixel && comIcone
            x: camada.l.app.x
            y: camada.l.app.y + Math.round((camada.l.app.height - height) / 2)
            width: 14
            height: 14
            fonte: camada.d.appIcon
            soIcone: true
            opacity: 0.8
        }
        Escrito {
            objectName: "aplicativo"
            visible: camada.l.app.width > 0 && !midia.pixel
            x: camada.l.app.x + (iconeAoLadoDoNome.comIcone ? 19 : 0)
            y: camada.l.app.y
            width: camada.l.app.width - (iconeAoLadoDoNome.comIcone ? 19 : 0)
            height: camada.l.app.height
            text: camada.d.appName
            opacity: 0.75
            font.pixelSize: midia.aparencia === 3 ? 11 : 12
        }
        Inicial {
            objectName: "iconeDoAplicativo"
            visible: midia.pixel
            x: camada.l.app.x
            y: camada.l.app.y
            width: camada.l.app.width
            height: camada.l.app.height
            fonte: camada.d.appIcon
            nome: camada.d.appName
            fundo: Qt.alpha(camada.tons.texto, 0.24)
            tinta: camada.tons.texto
        }

        // A linha do tempo e, embaixo, o decorrido e o que falta (no Pixel, só sob o mouse
        // ou arrastando, como no Android).
        Trilho {
            id: linhaDoTempo
            objectName: "linhaDoTempo"
            visible: camada.d.duration > 0
            x: camada.l.timeline.x
            y: camada.l.timeline.y + camada.l.timeline.height / 2 - height / 2
            width: camada.l.timeline.width
            height: midia.pixel ? camada.l.timeline.height : 14
            espessura: midia.aparencia === 0 ? 6 : 4
            botao: midia.aparencia === 0 ? 1 : midia.aparencia === 3 ? 2 : 0
            ondulado: midia.pixel
            cheio: midia.pixel ? camada.tons.texto : midia.aparencia === 4 ? Qt.rgba(1, 1, 1, 0.95)
                : midia.aparencia === 3 ? midia.destaque : Qt.alpha(midia.cor, 0.9)
            vazio: midia.aparencia === 4 ? Qt.rgba(1, 1, 1, 0.3) : Qt.alpha(midia.cor, midia.aparencia === 0 ? 0.2 : 0.18)
            enabled: camada.d.canSeek
            valor: camada.d.progress
            Accessible.name: qsTr("Linha do tempo")
            onMudado: (valor) => camada.d.seek(valor)
        }
        Item {
            visible: camada.l.times.width > 0 && camada.d.duration > 0
                     && (!midia.pixel || linhaDoTempo.emUso)
            x: camada.l.times.x
            y: camada.l.times.y
            width: camada.l.times.width
            height: camada.l.times.height
            Escrito {
                objectName: "decorrido"
                height: parent.height
                text: camada.d.elapsedText
                color: midia.pixel ? camada.tons.textoFraco : midia.cor
                opacity: midia.pixel ? 1 : 0.7
                font.pixelSize: 11
            }
            Escrito {
                objectName: "restante"
                anchors.right: parent.right
                height: parent.height
                text: camada.d.remainingText
                color: midia.pixel ? camada.tons.textoFraco : midia.cor
                opacity: midia.pixel ? 1 : 0.7
                font.pixelSize: 11
            }
        }

        // Anterior, tocar ou pausar e próxima. O tocar do Pixel é cheio na cor clara da capa,
        // um círculo que vira um quadrado redondo enquanto toca; os do Windows 11 são
        // simples, de cantos pequenos.
        Repeater {
            model: ["anterior", "tocar", "proxima"]

            Rectangle {
                LuzDoCartao {}
                id: controle
                required property string modelData
                readonly property bool tocar: modelData === "tocar"
                readonly property bool cheio: midia.pixel && tocar
                readonly property var r: modelData === "anterior" ? camada.l.previous
                    : modelData === "proxima" ? camada.l.next : camada.l.playPause
                readonly property bool ativo: modelData === "anterior" ? camada.d.canPrevious
                    : modelData === "proxima" ? camada.d.canNext : camada.d.canPlayPause
                readonly property real lado: Math.min(width, height)
                objectName: "controle-" + modelData
                x: r.x
                y: r.y
                width: r.width
                height: r.height
                radius: midia.aparencia === 3 ? 4 : cheio ? lado / 2 - lado / 6 * formaDoTocar.value : lado / 2
                color: cheio ? Qt.alpha(camada.tons.botao, ativo ? 1 : 0.5)
                    : Qt.alpha(camada.tinta, sobOControle.hovered && ativo ? 0.14
                                            : tocar && midia.aparencia === 0 ? 0.08 : 0)
                Accessible.role: Accessible.Button
                Accessible.name: modelData === "anterior" ? qsTr("Anterior")
                    : modelData === "proxima" ? qsTr("Próxima")
                    : camada.d.playing ? qsTr("Pausar") : qsTr("Tocar")
                Accessible.onPressAction: aperta()
                function aperta() {
                    if (modelData === "anterior")
                        camada.d.previous()
                    else if (modelData === "proxima")
                        camada.d.next()
                    else
                        camada.d.playPause()
                }

                Icone {
                    anchors.centerIn: parent
                    nome: controle.modelData === "anterior" ? "previous-track"
                        : controle.modelData === "proxima" ? "next-track"
                        : camada.d.playing ? "pause" : "play"
                    cor: controle.cheio ? camada.tons.tintaDoBotao : camada.tinta
                    tamanho: midia.pixel ? 24 : midia.aparencia === 3 ? 16
                        : controle.tocar ? (midia.aparencia === 2 ? 30 : 26) : (midia.aparencia === 2 ? 24 : 20)
                    opacity: controle.ativo || controle.cheio ? 1 : 0.7
                }
                HoverHandler {
                    id: sobOControle
                }
                MouseArea {
                    anchors.fill: parent
                    onPressed: midia.tocado()
                    onClicked: controle.aperta()
                }
            }
        }
    }

    component Escrito: Text {
        color: midia.cor
        font.family: inter.font.family
        font.pixelSize: 12
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    // O ícone do aplicativo, ou a inicial dele (`nome`) sem ícone (mod: 95632-95659).
    component Inicial: IconeDoApp {
        tinta: midia.cor
    }

    // A linha ondulada do Pixel (mod: SquigglePoints, 48411, com o Android: 20 de
    // comprimento, 1,5 de altura), em pontos a partir da ponta esquerda e do meio da linha:
    // uma curva a cada meio comprimento, a altura sumindo perto do fim do que tocou.
    function pontosDaOnda(largura, progresso, fase, altura) {
        const comprimento = 20, meia = comprimento / 2
        const pontos = []
        if (largura <= 0)
            return pontos
        const p = Math.max(0, Math.min(progresso, 1))
        const fimDaOnda = p > 0.6 ? largura * p : largura * (0.2 + 0.4 * p / 0.6)
        const esmaece = 1.5 * comprimento
        const amplitude = (x, sinal) => sinal * altura * Math.max(0, Math.min((fimDaOnda + esmaece / 2 - x) / esmaece, 1))
        let x = -(Math.max(fase, 0) % comprimento) - meia, sinal = 1, y = amplitude(x, sinal)
        pontos.push(Qt.point(x, y))
        for (let i = 0; x < largura && i < 1024; ++i) {
            sinal = -sinal
            const nx = x + meia, ny = amplitude(nx, sinal)
            // A curva de (x, y) a (nx, ny), com os controles no meio, chata nas pontas.
            for (let k = 1; k <= 6; ++k) {
                const t = k / 6, u = 1 - t
                pontos.push(Qt.point(x + meia * (1.5 * u * u * t + 1.5 * u * t * t + t * t * t),
                                     (u * u * u + 3 * u * u * t) * y + (3 * u * t * t + t * t * t) * ny))
            }
            x = nx
            y = ny
        }
        return pontos
    }

    // O controle do mod no painel de mídia: um trilho cheio até onde está (de 6 na aparência
    // usual, 4 nas outras), com o botão redondo (a usual), o do Windows 11 (um disco com o
    // destaque no meio), a pílula em pé do Pixel ou nenhum; no Pixel, ondulado no que tocou.
    // A área de toque tem a altura inteira do item.
    component Trilho: Item {
        id: trilho
        property real valor: 0
        property real espessura: 6
        property int botao: 1 // 0 nenhum, 1 redondo, 2 Windows 11
        property bool ondulado: false
        property color cheio: Qt.alpha(midia.cor, 0.9)
        property color vazio: Qt.alpha(midia.cor, 0.2)
        // Sob o mouse ou arrastando: os tempos do Pixel aparecem.
        readonly property bool emUso: sobOTrilho.hovered || toque.pressed
        signal mudado(real valor)
        readonly property real fim: width * Math.max(0, Math.min(valor, 1))

        Accessible.role: Accessible.Slider
        Accessible.onIncreaseAction: mudado(Math.min(1, valor + 0.02))
        Accessible.onDecreaseAction: mudado(Math.max(0, valor - 0.02))

        Rectangle {
            visible: !trilho.ondulado
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width
            height: trilho.espessura
            radius: height / 2
            color: trilho.vazio
        }
        Rectangle {
            visible: !trilho.ondulado
            anchors.verticalCenter: parent.verticalCenter
            width: trilho.fim
            height: trilho.espessura
            radius: height / 2
            color: trilho.cheio
        }
        // O Pixel: a onda no que tocou, na cor dos textos; depois dela, reta e fraca (77 de 255).
        Item {
            visible: trilho.ondulado
            anchors.fill: parent
            Rectangle {
                LuzDoCartao {}
                x: trilho.fim
                anchors.verticalCenter: parent.verticalCenter
                width: Math.max(0, trilho.width - trilho.fim)
                height: 2
                radius: 1
                color: Qt.alpha(trilho.cheio, 77 / 255)
            }
            Item {
                objectName: "onda"
                width: trilho.fim
                height: parent.height
                clip: true
                Shape {
                    y: parent.height / 2
                    ShapePath {
                        strokeColor: trilho.cheio
                        strokeWidth: 2
                        fillColor: "transparent"
                        capStyle: ShapePath.RoundCap
                        PathPolyline {
                            path: trilho.ondulado ? midia.pontosDaOnda(trilho.width, trilho.valor, midia.fase,
                                                                        1.5 * onda.value) : []
                        }
                    }
                }
            }
        }
        Rectangle {
            visible: trilho.botao === 1
            x: trilho.fim - width / 2
            anchors.verticalCenter: parent.verticalCenter
            width: 14
            height: 14
            radius: Gurim.raio(7, width, height)
            color: "white"
        }
        Rectangle {
            LuzDoCartao {}
            visible: trilho.botao === 2 && trilho.enabled
            x: trilho.fim - width / 2
            anchors.verticalCenter: parent.verticalCenter
            width: 20
            height: 20
            radius: Gurim.raio(10, width, height)
            color: midia.temaClaro ? "white" : Qt.rgba(0.27, 0.27, 0.27, 1)
            border.width: 1
            border.color: Qt.alpha(midia.cor, 0.1)
            Rectangle {
                anchors.centerIn: parent
                width: sobOTrilho.hovered ? 15 : 12
                height: width
                radius: width / 2
                color: trilho.cheio
            }
        }
        Rectangle {
            visible: trilho.ondulado && trilho.enabled
            x: trilho.fim - 2
            anchors.verticalCenter: parent.verticalCenter
            width: 4
            height: 16
            radius: 2
            color: trilho.cheio
        }
        HoverHandler {
            id: sobOTrilho
        }
        MouseArea {
            id: toque
            anchors.fill: parent
            function levar(x) { trilho.mudado(Math.max(0, Math.min(x / trilho.width, 1))) }
            onPressed: (mouse) => { midia.tocado(); levar(mouse.x) }
            onPositionChanged: (mouse) => { if (pressed) levar(mouse.x) }
        }
    }

    // Uma linha de volume: o ícone (o clique silencia), o controle e a porcentagem.
    component LinhaDeVolume: Item {
        id: linha
        property real valor: 0
        property bool mudo: false
        property string texto: ""
        property alias icone: lugarDoIcone.data
        property int lado: 28
        signal mudado(real valor)
        signal iconeClicado()
        width: midia.largura
        height: lado

        Item {
            id: lugarDoIcone
            width: linha.lado
            height: linha.lado
            MouseArea {
                anchors.fill: parent
                onPressed: midia.tocado()
                onClicked: linha.iconeClicado()
            }
        }
        Trilho {
            objectName: linha.objectName + "Controle"
            x: linha.lado + 10
            width: linha.width - x - 40
            height: linha.lado
            valor: linha.mudo ? 0 : linha.valor
            onMudado: (valor) => linha.mudado(valor)
        }
        Escrito {
            anchors.right: parent.right
            width: 36
            height: parent.height
            horizontalAlignment: Text.AlignRight
            text: linha.mudo ? qsTr("Mudo") : linha.texto
            opacity: 0.75
        }
    }

    Item {
        width: midia.largura
        height: coluna.height

        Column {
            id: coluna
            width: midia.largura

            // As fichas: "Automático" e cada aplicativo, até três por linha.
            Flow {
                id: fichas
                objectName: "fichas"
                visible: midia.comFichas
                width: parent.width
                spacing: 6
                readonly property int colunas: Math.min(midia.dados.players.length + 1,
                                                        Math.max(1, Math.min(3, Math.floor(width / 110))))
                readonly property real larguraDaFicha: Math.floor((width - spacing * (colunas - 1)) / colunas)

                Repeater {
                    model: midia.comFichas ? [{ id: "", name: qsTr("Automático"), icon: "" }].concat(midia.dados.players) : []

                    Rectangle {
                        LuzDoCartao {}
                        id: ficha
                        required property var modelData
                        required property int index
                        readonly property bool escolhida: midia.dados.chosen === modelData.id
                        objectName: "ficha" + index
                        width: fichas.larguraDaFicha
                        height: 30
                        radius: Gurim.raio(15, width, height)
                        color: Qt.alpha(midia.cor, escolhida ? 0.24 : sobAFicha.hovered ? 0.14 : 0.08)

                        Accessible.role: Accessible.RadioButton
                        Accessible.name: modelData.name
                        Accessible.checked: escolhida
                        Accessible.onPressAction: midia.dados.choose(modelData.id)

                        // O Automático (mod: kMediaAutomaticGlyph, embaralhar).
                        Icone {
                            visible: ficha.index === 0
                            x: 10
                            anchors.verticalCenter: parent.verticalCenter
                            nome: "shuffle"
                            cor: midia.cor
                            tamanho: 14
                        }
                        // O ícone do aplicativo, de 16 a 8 da borda, a 0,38 se não toca (mod: 96426-96435).
                        Inicial {
                            visible: ficha.index > 0
                            x: 8
                            anchors.verticalCenter: parent.verticalCenter
                            width: 16
                            height: 16
                            fonte: ficha.modelData.icon
                            nome: ficha.modelData.name
                            opacity: ficha.modelData.playing ? 1 : 0.38
                        }
                        Escrito {
                            x: 29
                            width: parent.width - x - 10
                            height: parent.height
                            text: ficha.modelData.name
                            opacity: ficha.escolhida ? 1 : 0.75
                        }
                        HoverHandler {
                            id: sobAFicha
                        }
                        MouseArea {
                            anchors.fill: parent
                            onPressed: midia.tocado()
                            onClicked: midia.dados.choose(ficha.modelData.id)
                        }
                    }
                }
            }
            Item {
                visible: midia.comFichas
                width: 1
                height: 14
            }

            // O tocador: a capa (o clique traz o aplicativo para a frente), a música, o artista, o
            // aplicativo, a linha do tempo e os controles, onde a aparência os põe. Trocando de música, o
            // de antes esmaece e sai 8 para o lado enquanto o novo entra do outro (m_mediaBlend, 94819;
            // 0,42 s, uma decoração), recortados na área do tocador enquanto isso (96495).
            Item {
                id: tocador
                objectName: "tocador"
                readonly property var l: midia.disposicao(midia.aparencia, midia.dados.duration > 0)
                width: parent.width
                height: l.bottom

                // O cartão (mod: m_card, 96452-96475), um só por baixo das camadas: o do One UI na cor da capa, que vai
                // para a da música nova com uma mola, e o do Windows 11 (um fundo leve e a borda).
                Rectangle {
                    objectName: "cartao"
                    visible: tocador.l.card.width > 0 && !midia.pixel
                    x: tocador.l.card.x
                    y: tocador.l.card.y
                    width: tocador.l.card.width
                    height: tocador.l.card.height
                    radius: midia.aparencia === 2 ? 26 : 8
                    color: Qt.alpha(midia.cor, midia.aparencia === 2 ? 0.07 : 0.05)
                    border.width: midia.aparencia === 3 ? 1 : 0
                    border.color: Qt.alpha(midia.cor, 0.08)
                    Rectangle {
                        objectName: "tintaDoCartao"
                        anchors.fill: parent
                        radius: parent.radius
                        visible: midia.aparencia === 2 && midia.tomA.value > 0.004
                        color: Qt.alpha(midia.dados.tone(Qt.rgba(midia.tomR.value, midia.tomG.value, midia.tomB.value, 1),
                                                         0.35, 0.24 + 0.62 * (midia.temaClaro ? 1 : 0)),
                                        Math.max(0, Math.min(midia.tomA.value, 1)))
                    }
                }
                Item {
                    x: -16
                    y: -2
                    width: 400
                    height: tocador.height + 2
                    clip: midia.misturando
                    CamadaDoTocador {
                        x: 16 + 8 * (1 - midia.mistura.value)
                        y: 2
                        opacity: midia.misturando ? midia.mistura.value : 1
                        layer.enabled: midia.misturando
                        d: midia.dados
                        corDaCapa: midia.corDaCapa
                    }
                    Loader {
                        z: -1
                        active: midia.misturando && midia.anterior !== null
                        sourceComponent: CamadaDoTocador {
                            atual: false
                            x: 16 - 8 * midia.mistura.value
                            y: 2
                            opacity: 1 - midia.mistura.value
                            layer.enabled: true
                            d: midia.anterior
                            corDaCapa: midia.anterior.corDaCapa
                        }
                    }
                }
            }

            // O volume do aplicativo que toca, quando o som dele é achado.
            LinhaDeVolume {
                objectName: "volumeDoAplicativo"
                visible: midia.somDoAplicativo !== null
                valor: midia.somDoAplicativo ? midia.somDoAplicativo.volume : 0
                mudo: midia.somDoAplicativo ? midia.somDoAplicativo.muted : false
                texto: midia.somDoAplicativo ? midia.somDoAplicativo.percentText : ""
                icone: Inicial {
                    width: 28
                    height: 28
                    fonte: midia.dados.appIcon
                    nome: midia.dados.appName
                }
                Accessible.name: qsTr("Volume de %1").arg(midia.dados.appName)
                onMudado: (valor) => midia.som.changeStreamVolume(midia.dados.stream, valor)
                onIconeClicado: midia.som.toggleStreamMute(midia.dados.stream)
            }
            Item {
                visible: midia.somDoAplicativo !== null
                width: 1
                height: 12
            }

            // O volume do dispositivo de saída.
            LinhaDeVolume {
                objectName: "volumeDoDispositivo"
                visible: midia.som.available
                valor: midia.som.volume
                mudo: midia.som.muted
                texto: midia.som.percentText
                icone: IconeDeVolume {
                    anchors.centerIn: parent
                    nivel: midia.som.level
                    cor: midia.cor
                    tamanho: 18
                }
                Accessible.name: qsTr("Volume")
                onMudado: (valor) => midia.som.changeVolume(valor)
                onIconeClicado: midia.som.toggleMute()
            }
            Item {
                width: 1
                height: 12
            }

            // O mixer: todos os aplicativos com som, com ou sem controle de mídia; recolhido a
            // cada abertura do painel.
            Rectangle {
                LuzDoCartao {}
                id: abreOMixer
                objectName: "abreOMixer"
                width: parent.width
                height: 34
                radius: Gurim.raio(10, width, height)
                color: Qt.alpha(midia.cor, sobOMixer.hovered ? 0.14 : 0.06)
                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Mixer de volume")
                Accessible.onPressAction: midia.dados.toggleMixer()

                Escrito {
                    x: 12
                    height: parent.height
                    text: qsTr("Mixer de volume")
                    opacity: 0.8
                }
                Escrito {
                    anchors.right: parent.right
                    anchors.rightMargin: 12
                    height: parent.height
                    text: "›"
                    font.pixelSize: 16
                    rotation: midia.dados.mixerOpen ? 90 : 0
                    opacity: 0.75
                }
                HoverHandler {
                    id: sobOMixer
                }
                MouseArea {
                    anchors.fill: parent
                    onPressed: midia.tocado()
                    onClicked: midia.dados.toggleMixer()
                }
            }
            Item {
                width: 1
                height: 4
            }
            Column {
                objectName: "mixer"
                visible: midia.dados.mixerOpen
                width: parent.width

                Escrito {
                    visible: midia.som.streams.length === 0
                    width: parent.width
                    height: 28
                    horizontalAlignment: Text.AlignHCenter
                    text: qsTr("Nenhum aplicativo com som")
                    opacity: 0.75
                }
                Repeater {
                    // Pela quantidade, para as linhas não serem refeitas a cada mudança de volume.
                    model: midia.dados.mixerOpen ? midia.som.streams.length : 0

                    Item {
                        id: aplicativo
                        required property int index
                        readonly property var dado: midia.som.streams[index] ?? ({})
                        objectName: "aplicativoNoMixer" + index
                        width: parent.width
                        height: 52

                        Escrito {
                            x: 48
                            y: 6
                            width: parent.width - 48 - 40
                            height: 16
                            text: aplicativo.dado.name ?? ""
                            opacity: 0.75
                        }
                        LinhaDeVolume {
                            objectName: "volumeNoMixer" + aplicativo.index
                            y: 12
                            lado: 36
                            valor: aplicativo.dado.volume ?? 0
                            mudo: aplicativo.dado.muted === true
                            texto: aplicativo.dado.percentText ?? ""
                            icone: Inicial {
                                width: 36
                                height: 36
                                fonte: aplicativo.dado.icon ?? ""
                                nome: aplicativo.dado.name ?? ""
                                opacity: aplicativo.dado.muted === true ? 0.5 : 1
                            }
                            Accessible.name: qsTr("Volume de %1").arg(aplicativo.dado.name)
                            onMudado: (valor) => midia.som.changeStreamVolume(aplicativo.dado.id, valor)
                            onIconeClicado: midia.som.toggleStreamMute(aplicativo.dado.id)
                        }
                    }
                }
            }
        }
    }
}
