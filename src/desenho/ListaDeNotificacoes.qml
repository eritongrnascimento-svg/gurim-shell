// O painel do sino: as notificações, a mais nova primeiro, até a metade da tela; rola
// suavemente (uma mola leva a lista até onde a roda pediu, no nível das animações) e limpa
// uma ou todas. O clique em uma executa a ação padrão dela. Mod: kNotificationsWidth 360 e
// kNotificationHeight 74 (14904); o painel põe 16 de cada lado.
// A engrenagem abre as chaves de "Não incomodar", dos avisos na pílula (e mesmo minimizada) e
// de mostrar o que as notificações dizem (mod: NotificationsPanel, 93700-93752).
import QtQuick
import Ilha
import "gurim.js" as Gurim

Item {
    id: lista

    required property QtObject dados
    property color cor: "white"
    // A altura que o conteúdo pode ter: a metade da tela, sem as margens do painel.
    property real alturaMaxima: 400
    property int nivel: 0
    signal tocado()

    readonly property int alturaDoTitulo: 32
    readonly property int alturaDaNotificacao: 74
    readonly property int quantas: dados.list.length

    property bool engrenagemAberta: false
    readonly property int alturaDasChaves: engrenagemAberta ? chaves.implicitHeight + 8 : 0
    readonly property int topoDaLista: alturaDoTitulo + alturaDasChaves

    implicitWidth: 328
    implicitHeight: Math.min(topoDaLista + Math.max(1, quantas) * alturaDaNotificacao, alturaMaxima)

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }
    component Escrito: Text {
        color: lista.cor
        font.family: inter.font.family
        font.pixelSize: 13
        elide: Text.ElideRight
        verticalAlignment: Text.AlignVCenter
    }
    // O ícone do aplicativo, ou a inicial dele sem ícone (mod: 93607-93629).
    component Inicial: IconeDoApp {
        property string letra: ""
        tinta: lista.cor
        nome: letra
    }

    Escrito {
        id: titulo
        width: parent.width - limparTudo.width - engrenagem.width - 16
        height: lista.alturaDoTitulo
        text: qsTr("Notificações")
        // Gurim OS: o título como rótulo do vidro fino, mono maiúsculo e espaçado.
        font.family: Gurim.ligado() ? Gurim.fonteDoRotulo(inter.font.family) : inter.font.family
        font.capitalization: Gurim.ligado() ? Font.AllUppercase : Font.MixedCase
        font.letterSpacing: Gurim.ligado() ? 1.3 : 0
        font.pixelSize: Gurim.ligado() ? 11.5 : 15
        font.weight: Gurim.ligado() ? Font.Medium : Font.DemiBold
        opacity: Gurim.ligado() ? 0.7 : 1
    }
    Escrito {
        id: limparTudo
        objectName: "limparTudo"
        visible: lista.quantas > 0
        anchors.right: parent.right
        height: lista.alturaDoTitulo
        text: qsTr("Limpar tudo")
        opacity: 0.75
        Accessible.role: Accessible.Button
        Accessible.name: text
        Accessible.onPressAction: lista.dados.clearAll()
        TapHandler {
            onTapped: {
                lista.tocado()
                lista.dados.clearAll()
            }
        }
    }
    Item {
        id: engrenagem
        objectName: "engrenagemDaLista"
        anchors.right: limparTudo.visible ? limparTudo.left : parent.right
        anchors.rightMargin: limparTudo.visible ? 8 : 0
        width: 26
        height: lista.alturaDoTitulo
        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Opções das notificações")
        Accessible.onPressAction: lista.engrenagemAberta = !lista.engrenagemAberta
        Icone {
            anchors.centerIn: parent
            nome: "settings"
            cor: lista.cor
            tamanho: 15
            opacity: lista.engrenagemAberta ? 1 : 0.7
        }
        TapHandler {
            onTapped: {
                lista.tocado()
                lista.engrenagemAberta = !lista.engrenagemAberta
            }
        }
    }

    component Linha: Item {
        id: linha
        property string nome
        property string descricao
        property bool ligada
        property bool inerte: false
        signal alternada()
        width: chaves.width
        height: 40
        opacity: inerte ? 0.65 : 1
        Column {
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width - chave.width - 8
            Escrito { width: parent.width; text: linha.nome }
            Escrito { width: parent.width; text: linha.descricao; font.pixelSize: 11; opacity: 0.6 }
        }
        Chave {
            id: chave
            objectName: "chave:" + linha.objectName
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            nome: linha.nome
            ligada: linha.ligada
            enabled: !linha.inerte
            onAlternada: {
                lista.tocado()
                linha.alternada()
            }
        }
    }
    Column {
        id: chaves
        objectName: "chavesDaLista"
        visible: lista.engrenagemAberta
        y: lista.alturaDoTitulo
        width: parent.width
        Linha {
            objectName: "naoIncomodar"
            nome: qsTr("Não incomodar")
            descricao: lista.dados.doNotDisturbAvailable ? qsTr("Os avisos param; chamadas e lembretes passam")
                                                         : qsTr("Esta versão do Plasma não deixa trocar")
            ligada: lista.dados.doNotDisturb
            inerte: !lista.dados.doNotDisturbAvailable
            onAlternada: lista.dados.toggleDoNotDisturb()
        }
        Linha {
            objectName: "avisosNaPilula"
            nome: qsTr("Avisos na pílula")
            descricao: qsTr("Cada nova abre a pílula por alguns segundos")
            ligada: lista.dados.bannerEnabled
            onAlternada: lista.dados.setOption("bannerEnabled", ligada ? 0 : 1)
        }
        Linha {
            objectName: "mesmoMinimizada"
            nome: qsTr("Mesmo com a pílula minimizada")
            descricao: qsTr("Desligado: só o ícone do app aparece na linha")
            ligada: lista.dados.bannerMinimized
            inerte: !lista.dados.bannerEnabled
            onAlternada: lista.dados.setOption("bannerMinimized", ligada ? 0 : 1)
        }
        Linha {
            objectName: "mostrarConteudo"
            nome: qsTr("Mostrar o conteúdo")
            descricao: qsTr("O título e o texto, na pílula e nesta lista")
            ligada: lista.dados.showContent
            onAlternada: lista.dados.setOption("notificationContent", ligada ? 0 : 1)
        }
    }

    Escrito {
        visible: lista.quantas === 0
        y: lista.topoDaLista
        width: parent.width
        height: lista.alturaDaNotificacao
        horizontalAlignment: Text.AlignHCenter
        text: qsTr("Nenhuma notificação")
        opacity: 0.75
    }

    // A rolagem: a roda move o alvo, e a mola leva a lista até ele. Quem a avança é a
    // superfície dos painéis, no ritmo e na velocidade das animações.
    Mola {
        id: rolagem
        level: lista.nivel
        seconds: 0.25
    }
    readonly property bool animando: rolagem.moving
    function avancar(segundos) {
        rolagem.advance(segundos)
    }
    Flickable {
        id: rolante
        objectName: "rolagemDaLista"
        y: lista.topoDaLista
        width: parent.width
        height: parent.height - lista.topoDaLista
        clip: true
        interactive: false
        contentHeight: lista.quantas * lista.alturaDaNotificacao
        contentY: Math.max(0, Math.min(rolagem.value, contentHeight - height))
        readonly property real fim: Math.max(0, contentHeight - height)
        onFimChanged: if (rolagem.target > fim) rolagem.target = fim

        WheelHandler {
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
            onWheel: (roda) => {
                const passo = roda.pixelDelta.y !== 0 ? roda.pixelDelta.y : roda.angleDelta.y / 120 * lista.alturaDaNotificacao
                rolagem.target = Math.max(0, Math.min(rolagem.target - passo, rolante.fim))
            }
        }

        Column {
            width: rolante.width
            Repeater {
                model: lista.dados.list
                Item {
                    id: notificacao
                    required property var modelData
                    required property int index
                    objectName: "notificacao" + index
                    width: rolante.width
                    height: lista.alturaDaNotificacao
                    Accessible.role: Accessible.Button
                    Accessible.name: modelData.app + ": " + modelData.summary
                    Accessible.onPressAction: lista.dados.activate(modelData.id)

                    Rectangle {
                        LuzDoCartao {}
                        anchors.fill: parent
                        anchors.margins: 3
                        radius: Gurim.raio(14, width, height)
                        color: Qt.alpha(lista.cor, sobOMouse.hovered ? 0.12 : 0.07)
                    }
                    // A foto de quem enviou, ou o ícone do aplicativo (a inicial dele sem ícone); com a
                    // foto, o ícone vai pequeno no canto dela, como no aviso.
                    Inicial {
                        id: foto
                        objectName: "iconeDaNotificacao" + notificacao.index
                        x: 12
                        anchors.verticalCenter: parent.verticalCenter
                        width: 36
                        height: 36
                        letra: notificacao.modelData.initial
                        // Com a foto, o ícone grande some: ela é o que se vê, e os cantos dela deixam o ícone aparecer.
                        fonte: notificacao.modelData.image !== "" ? "" : notificacao.modelData.icon
                        soIcone: notificacao.modelData.image !== ""
                        // Redonda quando o aplicativo pede, senão com cantos de 8, como no aviso.
                        Capa {
                            objectName: "fotoDaNotificacao" + notificacao.index
                            anchors.fill: parent
                            visible: notificacao.modelData.image !== ""
                            fonte: visible ? notificacao.modelData.image : ""
                            raio: notificacao.modelData.imageCircle ? width / 2 : 8
                        }
                    }
                    IconeDoApp {
                        objectName: "iconeNoCantoDaNotificacao" + notificacao.index
                        visible: notificacao.modelData.image !== "" && comIcone
                        width: Math.round(foto.width * 0.45)
                        height: width
                        x: foto.x + foto.width - width + 3
                        y: foto.y + foto.height - height + 3
                        fonte: notificacao.modelData.icon
                        soIcone: true
                    }
                    Column {
                        x: foto.x + foto.width + 10
                        anchors.verticalCenter: parent.verticalCenter
                        width: fechar.x - x - 4
                        Escrito {
                            width: parent.width
                            text: notificacao.modelData.app
                            font.pixelSize: 11
                            opacity: 0.75
                        }
                        Escrito {
                            width: parent.width
                            text: notificacao.modelData.summary
                            font.weight: Font.DemiBold
                        }
                        Escrito {
                            width: parent.width
                            visible: text !== ""
                            text: notificacao.modelData.body
                            opacity: 0.85
                        }
                    }
                    HoverHandler {
                        id: sobOMouse
                    }
                    TapHandler {
                        onTapped: {
                            lista.tocado()
                            lista.dados.activate(notificacao.modelData.id)
                        }
                    }
                    // Limpa esta, só na Ilha.
                    Item {
                        id: fechar
                        objectName: "limpar" + notificacao.index
                        x: parent.width - width - 6
                        anchors.verticalCenter: parent.verticalCenter
                        width: 28
                        height: 28
                        opacity: sobOMouse.hovered ? 1 : 0.7
                        Accessible.role: Accessible.Button
                        Accessible.name: qsTr("Limpar")
                        Accessible.onPressAction: lista.dados.clear(notificacao.modelData.id)
                        Icone {
                            anchors.centerIn: parent
                            nome: "close"
                            cor: lista.cor
                            tamanho: 12
                        }
                        // Uma área que fica com o clique: o da notificação, por baixo, não o recebe.
                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                lista.tocado()
                                lista.dados.clear(notificacao.modelData.id)
                            }
                        }
                    }
                }
            }
        }
    }
}
