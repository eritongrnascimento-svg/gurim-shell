// O aviso: a notificação nova que sai da pílula por alguns segundos, com a foto de quem
// enviou quando houver; ou um aviso da própria ilha (de estado, do Caps Lock, o lembrete de
// um evento), com o seu ícone num círculo colorido. O clique executa a ação padrão (no
// lembrete, abre o calendário no dia); o "x" fecha; a seta ignora o aplicativo por um
// minuto. Mod: kBannerWidth 380 e kBannerHeight 70 (27718), com os 16 de cada lado do painel,
// tudo na escala do tamanho do aviso (islandBannerSize) e na largura escolhida.
// Um texto longo, sob o mouse, abre em até três linhas; com islandBannerMarquee (e as
// animações todas), rola numa linha só (mod: BannerTextScrolls, 74684).
// Com a ilha cuidando das notificações, uma mensagem que aceita resposta mostra, sob o mouse, o
// campo de responder (mod: kBannerReplyHeight 46, 27739): Enter manda, Shift+Enter é nova
// linha. Escrevendo, o aviso não some.
import QtQuick

Item {
    id: aviso

    required property QtObject dados
    property color cor: "white"
    // O nível das animações (molas::Level): só com todas o texto rola.
    property int nivel: 0
    // Fechando, continua com o que dizia até sumir.
    property var ultimo: ({})
    readonly property var dado: dados.bannerShown ? dados.banner : ultimo
    onDadoChanged: if (dados.bannerShown) ultimo = dado
    readonly property bool daIlha: (dado.glyph || "") !== ""

    readonly property real escala: dados.bannerScale
    // As margens do painel em volta, na mesma escala.
    readonly property int espaco: Math.round(16 * escala)
    function px(valor) { return Math.round(valor * escala) }
    readonly property bool sobOMouse: mouse.hovered
    readonly property bool escrevendo: resposta.activeFocus || resposta.text !== ""
    readonly property bool respondendo: aviso.dado.kind === "notification" && aviso.dado.reply === true
                                        && (sobOMouse || escrevendo)
    // O mouse ou a resposta seguram o tempo do aviso.
    readonly property bool segura: sobOMouse || escrevendo
    onSeguraChanged: dados.pointerOnBanner = segura
    onEscrevendoChanged: dados.replying = escrevendo
    // Outra notificação no aviso: a resposta começa vazia.
    readonly property var idAtual: dado.id || 0
    // O que se escrevia vai com o aviso se uma chamada, um alarme ou um lembrete tomar o lugar
    // dele, e volta com ele (mod: IslandToast::draft, 107710 e 107951).
    onIdAtualChanged: {
        resposta.text = ""
        resposta.focus = false
    }
    readonly property bool rola: dados.bannerMarquee && nivel === 0

    // Painéis na largura da ilha: pelo menos a largura da pílula (mod: BannerRect, 107053).
    property real larguraMinima: 0
    implicitWidth: Math.max(Math.round(dados.bannerWidth * escala), Math.round(larguraMinima)) - 2 * espaco
    // Os botões de um aviso da ilha (o Parar de um alarme, o Repetir de um timer): uma fileira
    // embaixo, as larguras iguais, 32 de altura e 8 entre eles (mod: BannerActionRect, 107594).
    readonly property var acoes: dado.actions || []
    readonly property int alturaDoTexto: Math.max(px(38), textos.implicitHeight)
    implicitHeight: alturaDoTexto + (acoes.length > 0 ? px(8) + px(32) : 0)

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }
    component Escrito: Text {
        color: aviso.cor
        font.family: inter.font.family
        font.pixelSize: aviso.px(13)
        elide: Text.ElideRight
        verticalAlignment: Text.AlignVCenter
    }
    component Botao: Item {
        id: botao
        property string icone
        property string nome
        signal clicado()
        width: aviso.px(26)
        height: aviso.px(26)
        anchors.verticalCenter: parent.verticalCenter
        Accessible.role: Accessible.Button
        Accessible.name: nome
        Accessible.onPressAction: clicado()
        Rectangle {
            LuzDoCartao {}
            anchors.fill: parent
            radius: width / 2
            color: Qt.alpha(aviso.cor, area.containsMouse ? 0.18 : 0.1)
        }
        Icone {
            anchors.centerIn: parent
            nome: botao.icone
            cor: aviso.cor
            tamanho: aviso.px(12)
        }
        // Fica com o clique: o do aviso, por baixo, não o recebe.
        MouseArea {
            id: area
            anchors.fill: parent
            hoverEnabled: true
            onClicked: botao.clicado()
        }
    }

    // Enter manda; Shift+Enter fica como nova linha no campo.
    function enviar(evento) {
        if (evento.modifiers & Qt.ShiftModifier) {
            evento.accepted = false
            return
        }
        const texto = resposta.text
        resposta.text = ""
        resposta.focus = false
        dados.replyToBanner(texto)
    }

    Accessible.role: Accessible.Button
    Accessible.name: (dado.app ? dado.app + ": " : "") + (dado.summary || "")
    Accessible.onPressAction: dados.clickBanner()

    HoverHandler {
        id: mouse
    }
    TapHandler {
        onTapped: aviso.dados.clickBanner()
    }

    // A foto de quem enviou, o ícone do aplicativo (a inicial dele sem ícone) ou o ícone do aviso
    // da ilha (mod: 107144-107175).
    Rectangle {
        LuzDoCartao {}
        id: foto
        objectName: "fotoDoAviso"
        width: aviso.px(36)
        height: aviso.px(36)
        y: Math.round((aviso.px(38) - height) / 2)
        radius: width / 2
        color: aviso.daIlha && (aviso.dado.color || "") !== "" ? aviso.dado.color
            : imagem.visible || (doApp.visible && doApp.comIcone) ? "transparent" : Qt.alpha(aviso.cor, 0.16)
        clip: true
        IconeDoApp {
            id: doApp
            objectName: "iconeDoAplicativoDoAviso"
            anchors.fill: parent
            visible: !imagem.visible && !aviso.daIlha
            fonte: aviso.dado.icon || ""
            nome: aviso.dado.app || ""
            tinta: aviso.cor
            fundo: "transparent"
            luz: false
            tamanhoDaLetra: aviso.px(16)
        }
        Icone {
            objectName: "iconeDoAviso"
            anchors.centerIn: parent
            visible: aviso.daIlha
            nome: aviso.dado.glyph || ""
            cor: (aviso.dado.color || "") !== "" ? "white" : aviso.cor
            tamanho: aviso.px(18)
        }
        // Redonda quando o aplicativo pede, senão com cantos de 8 na escala (mod: 107144-107164).
        Capa {
            id: imagem
            objectName: "imagemDoAviso"
            anchors.fill: parent
            visible: !aviso.daIlha && (aviso.dado.image || "") !== ""
            fonte: visible ? aviso.dado.image : ""
            raio: aviso.dado.imageCircle ? width / 2 : aviso.px(8)
        }
    }
    // Com a foto, o ícone do aplicativo pequeno no canto dela: 45% do lado, 3 para fora (mod: 107165-107172).
    IconeDoApp {
        objectName: "iconeNoCantoDoAviso"
        readonly property real fora: aviso.px(3)
        visible: imagem.visible && comIcone
        width: Math.round(foto.width * 0.45)
        height: width
        x: foto.x + foto.width - width + fora
        y: foto.y + foto.height - height + fora
        fonte: aviso.dado.icon || ""
        soIcone: true
    }
    Column {
        id: textos
        x: foto.width + aviso.px(10)
        y: Math.max(0, Math.round((aviso.px(38) - implicitHeight) / 2))
        width: botoes.x - x - aviso.px(6)
        Rolante {
            objectName: "tituloDoAviso"
            width: parent.width
            text: (aviso.dado.summary || "") !== "" ? aviso.dado.summary : (aviso.dado.app || "")
            color: aviso.cor
            font.family: inter.font.family
            font.pixelSize: aviso.px(13)
            font.weight: Font.DemiBold
            rolando: aviso.sobOMouse && aviso.nivel === 0
        }
        Rolante {
            objectName: "textoRolanteDoAviso"
            width: parent.width
            visible: aviso.rola && text !== ""
            text: aviso.dado.body || ""
            color: aviso.cor
            font.family: inter.font.family
            font.pixelSize: aviso.px(13)
            opacity: 0.85
            rolando: aviso.sobOMouse
        }
        Escrito {
            objectName: "textoDoAviso"
            width: parent.width
            visible: !aviso.rola && text !== ""
            text: aviso.dado.body || ""
            opacity: 0.85
            wrapMode: Text.Wrap
            maximumLineCount: aviso.sobOMouse ? 3 : 1
        }
        // O campo de responder.
        Item {
            width: parent.width
            height: aviso.respondendo ? aviso.px(46) : 0
            visible: aviso.respondendo
            Rectangle {
                LuzDoCartao {}
                objectName: "campoDeResposta"
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                height: Math.min(Math.max(aviso.px(30), resposta.implicitHeight + aviso.px(12)), aviso.px(40))
                radius: aviso.px(8)
                color: Qt.alpha(aviso.cor, 0.1)
                clip: true
                Escrito {
                    anchors.fill: resposta
                    verticalAlignment: Text.AlignTop
                    visible: resposta.text === ""
                    // O rascunho de antes da chamada aparece como dica; o foco o traz para o campo.
                    text: (aviso.dado.draft || "") !== "" ? aviso.dado.draft.replace(/\n/g, " ")
                        : (aviso.dado.placeholder || "") !== "" ? aviso.dado.placeholder : qsTr("Responder")
                    opacity: 0.75
                }
                TextEdit {
                    id: resposta
                    objectName: "resposta"
                    anchors.fill: parent
                    anchors.margins: aviso.px(6)
                    color: aviso.cor
                    font.family: inter.font.family
                    font.pixelSize: aviso.px(13)
                    wrapMode: TextEdit.Wrap
                    selectByMouse: true
                    onTextChanged: aviso.dados.replyDraft = text
                    onActiveFocusChanged: if (activeFocus && text === "") {
                        text = aviso.dados.takeBannerDraft()
                        cursorPosition = text.length
                    }
                    Accessible.role: Accessible.EditableText
                    Accessible.name: qsTr("Responder")
                    Keys.onReturnPressed: (evento) => aviso.enviar(evento)
                    Keys.onEnterPressed: (evento) => aviso.enviar(evento)
                    // O campo fica com o clique (o do aviso, por baixo, não o recebe).
                }
            }
        }
    }
    Row {
        id: botoes
        anchors.right: parent.right
        height: aviso.px(38)
        spacing: aviso.px(6)
        Botao {
            objectName: "ignorarAplicativo"
            visible: aviso.dado.kind === "notification"
            icone: "chevron-up"
            nome: qsTr("Ignorar este aplicativo por um minuto")
            onClicado: aviso.dados.ignoreBannerApp()
        }
        Botao {
            objectName: "fecharAviso"
            icone: "close"
            nome: qsTr("Fechar")
            onClicado: aviso.dados.closeBanner()
        }
    }
    Row {
        id: fileiraDeAcoes
        y: aviso.alturaDoTexto + aviso.px(8)
        width: parent.width
        spacing: aviso.px(8)
        visible: aviso.acoes.length > 0
        Repeater {
            model: aviso.acoes
            Rectangle {
                LuzDoCartao {}
                id: acao
                required property var modelData
                required property int index
                objectName: "acaoDoAviso" + index
                width: (fileiraDeAcoes.width - fileiraDeAcoes.spacing * (aviso.acoes.length - 1)) / aviso.acoes.length
                height: aviso.px(32)
                radius: height / 2
                color: Qt.alpha(aviso.cor, areaDaAcao.containsMouse ? 0.26 : 0.16)
                Accessible.role: Accessible.Button
                Accessible.name: modelData.text
                Accessible.onPressAction: aviso.dados.pressBannerAction(index)
                Escrito {
                    anchors.fill: parent
                    anchors.leftMargin: aviso.px(6)
                    anchors.rightMargin: aviso.px(6)
                    horizontalAlignment: Text.AlignHCenter
                    text: acao.modelData.text
                    font.weight: Font.DemiBold
                }
                MouseArea {
                    id: areaDaAcao
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: aviso.dados.pressBannerAction(acao.index)
                }
            }
        }
    }
}
