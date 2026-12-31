// O conteúdo do painel de som, nas três vistas do mod (ControlPanel, View::Main, Output e
// Mixer): o bloco "Som" com o volume da saída, o nome dela e o botão "Mixer" (Layout, 78528, e
// o desenho, 88504); a lista de saídas (78397 e DrawOutputs, 88908); e o mixer, com o
// dispositivo e cada aplicativo (78404 e DrawMixer, 88963). As vistas têm o cabeçalho com a
// seta de volta para o bloco (90536-90550). Controle deslizante em 83494. Em pixels a 100%.
import QtQuick
import "gurim.js" as Gurim

Item {
    id: som

    // SoundModel: volume, muted, percentText, level, outputs, streams e os pedidos.
    required property QtObject dados
    // As cores da ilha: texto e fundo; e o realce, a cor de destaque do Plasma
    // (LookModel.accentColor; mod: Accent, 2890).
    property color cor: "white"
    property color fundo: "black"
    property color destaque: "#0A85FF"
    // O vidro com "luz e sombra": o controle de volume é a linha fina (Barra.luz), o da Central.
    // shortcut: o painel de som aberto sozinho fica com a barra grossa; trocar quando o mod disser como o desenha.
    property bool luz: false
    // Um toque em um controle: o painel aberto pelo mouse parado passa a ficar aberto.
    signal tocado()
    // A seta de volta antes do título do bloco: a página de som aberta sozinha pelo ícone de
    // volume volta à Central inteira.
    property bool comVolta: false
    signal voltou()
    // "som" (o bloco), "saidas" ou "mixer". A cada abertura do painel, o bloco (mod: 76046).
    property string vista: "som"
    property bool aberto: true
    onAbertoChanged: if (aberto && !soAsVistas) vista = "som"
    // Só o bloco, na página inicial da Central: a saída e o "Mixer" pedem a vista à Central.
    property bool soOBloco: false
    signal abriu(string vista)
    // Só as vistas, na página de som da Central: a seta delas volta à página inicial (voltou).
    property bool soAsVistas: false
    // Os aplicativos à vista no mixer, abaixo do dispositivo; com mais, a lista rola (no mod,
    // kMaxMixerApps, 44621, é quantos ele lê).
    readonly property int aplicativosAVista: 8

    readonly property int alturaDoBloco: 92      // kSoundHeight (14917)
    readonly property int alturaDaSaida: 40      // kRowHeight (44619)
    readonly property int alturaDoAplicativo: 46 // kMixerRowHeight (44620)
    readonly property var saidaEmUso: dados.outputs.find(saida => saida.isDefault) ?? null
    // Gurim OS: o microfone em uso, numa linha do bloco abaixo da saída (as duas abrem a lista).
    readonly property var entradaEmUso: (dados.inputs ?? []).find(entrada => entrada.isDefault) ?? null
    readonly property bool comEntradas: (dados.inputs ?? []).length > 0

    function abre(qual) {
        if (soOBloco)
            abriu(qual)
        else
            vista = qual
    }
    function volta() {
        if (soAsVistas)
            voltou()
        else
            vista = "som"
    }

    // O painel da Central de controle tem 340 de largura; o espaço interno é o do painel.
    implicitWidth: 340 - 2 * 16
    implicitHeight: vista === "saidas" ? saidas.height : vista === "mixer" ? mixer.height : bloco.height

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    component Escrito: Text {
        color: som.cor
        font.family: inter.font.family
        font.pixelSize: 12
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    component Cabecalho: CabecalhoDaPagina {
        width: som.width
        cor: som.cor
        destaque: som.destaque
        onTocado: som.tocado()
        onVoltou: som.volta()
    }

    // Uma linha do mixer: o ícone (o clique silencia), o nome sobre o controle e a porcentagem
    // (ou "Mudo") no fim (mod: 78404-78423 e 89019-89036).
    component LinhaDoMixer: Item {
        id: linha

        property string nome
        property real nivel: 0
        property bool mudo: false
        property string porcentagem
        // O desenho do ícone; vazio, o ícone do aplicativo (`icone`) ou, sem ele, a inicial do nome.
        property string glifo
        // O ícone do aplicativo no tema do sistema (image://app/).
        property string icone
        signal iconeClicado()
        signal mudado(real valor)

        width: parent.width
        height: som.alturaDoAplicativo

        Rectangle {
            LuzDoCartao {}
            objectName: "iconeDaLinha"
            x: 4
            anchors.verticalCenter: parent.verticalCenter
            width: 30
            height: 30
            radius: Gurim.raio(15, width, height)
            color: Qt.alpha(som.cor, sobOIcone.hovered ? 0.3 : linha.glifo !== "" || doApp.comIcone ? 0 : 0.16)

            Accessible.role: Accessible.Button
            Accessible.name: linha.mudo ? qsTr("Devolver o som de %1").arg(linha.nome) : qsTr("Silenciar %1").arg(linha.nome)
            Accessible.onPressAction: linha.iconeClicado()

            Icone {
                visible: linha.glifo !== ""
                anchors.centerIn: parent
                nome: linha.glifo
                cor: Qt.alpha(som.cor, linha.mudo ? 0.4 : 0.9)
                tamanho: 16
            }
            // O ícone do aplicativo dentro do círculo, com 5 de folga (mod: 88995-89003; apagado
            // a 0,4 com o som mudo); sem ele, a inicial.
            IconeDoApp {
                id: doApp
                visible: linha.glifo === ""
                anchors.centerIn: parent
                width: parent.width - 10
                height: width
                fonte: linha.icone
                nome: linha.nome
                tinta: som.cor
                fundo: "transparent"
                luz: false
                tamanhoDaLetra: 13
                opacity: linha.mudo ? 0.4 : doApp.comIcone ? 1 : 0.9
            }
            IconeDeVolume {
                visible: linha.mudo
                x: parent.width - 12
                y: parent.height - 12
                nivel: -1
                cor: Gurim.legivel(Qt.rgba(1, 0.27, 0.23, 1))
                tamanho: 14
            }
            HoverHandler {
                id: sobOIcone
            }
            MouseArea {
                anchors.fill: parent
                onPressed: som.tocado()
                onClicked: linha.iconeClicado()
            }
        }
        Escrito {
            x: 46
            y: 6
            width: parent.width - 46 - 6 - 48
            height: 18
            text: linha.nome
            opacity: 0.75
        }
        Escrito {
            objectName: "porcentagemDaLinha"
            anchors.right: parent.right
            anchors.rightMargin: 6
            y: 6
            height: 18
            text: linha.mudo ? qsTr("Mudo") : linha.porcentagem
            opacity: 0.75
        }
        Barra {
            objectName: "volumeDaLinha"
            rodaHabilitada: true
            cor: som.cor
            onTocado: som.tocado()
            x: 46
            y: 24
            width: parent.width - 46 - 6
            height: 18
            valor: linha.mudo ? 0 : linha.nivel
            Accessible.name: qsTr("Volume de %1").arg(linha.nome)
            onMudado: (valor) => linha.mudado(valor)
        }
    }

    // O bloco "Som": o título, a porcentagem (ou "Mudo"), o volume da saída padrão, o nome
    // dela, que abre a lista de saídas, e o botão do mixer.
    Rectangle {
        LuzDoCartao {}
        id: bloco
        objectName: "blocoDeSom"
        visible: som.vista === "som"
        width: parent.width
        height: som.alturaDoBloco + (som.comEntradas ? 28 : 0)
        radius: Gurim.raio(14, width, height)
        color: Qt.alpha(som.cor, 0.08)

        Rectangle {
            LuzDoCartao {}
            objectName: "voltaDoSom"
            visible: som.comVolta
            x: 6
            y: 6
            width: 24
            height: 24
            radius: Gurim.raio(12, width, height)
            color: Qt.alpha(som.cor, sobAVolta.hovered ? 0.14 : 0)

            Accessible.role: Accessible.Button
            Accessible.name: qsTr("Central de controle")
            Accessible.onPressAction: som.voltou()

            Icone {
                anchors.centerIn: parent
                nome: "back"
                cor: som.cor
                tamanho: 14
            }
            HoverHandler {
                id: sobAVolta
            }
            MouseArea {
                anchors.fill: parent
                onPressed: som.tocado()
                onClicked: som.voltou()
            }
        }
        Escrito {
            objectName: "tituloDoSom"
            x: som.comVolta ? 32 : 12
            y: 6
            height: 24
            text: qsTr("Som")
            opacity: 0.95
            font.pixelSize: 13
            font.weight: Font.DemiBold
        }
        Escrito {
            objectName: "porcentagemDoSom"
            anchors.right: parent.right
            anchors.rightMargin: 12
            y: 6
            height: 24
            text: som.dados.muted ? qsTr("Mudo") : som.dados.percentText
            opacity: 0.75
        }
        Barra {
            objectName: "volumeDaSaida"
            rodaHabilitada: true
            cor: som.cor
            fundo: som.fundo
            luz: som.luz
            onTocado: som.tocado()
            x: 12
            y: 34
            width: parent.width - 24
            height: 26
            valor: som.dados.muted ? 0 : som.dados.volume
            comIcone: true
            nivel: som.dados.level
            Accessible.name: qsTr("Volume")
            onMudado: (valor) => som.dados.changeVolume(valor)
            onIconeClicado: som.dados.toggleMute()
        }
        // A saída em uso: o nome (cortado quando longo) e a seta logo depois dele.
        Item {
            objectName: "linhaDaSaida"
            x: 12
            y: 64
            width: botaoDoMixer.x - 8 - x
            height: 24

            Accessible.role: Accessible.Button
            Accessible.name: nomeDaSaida.text
            Accessible.onPressAction: som.abre("saidas")

            Icone {
                anchors.verticalCenter: parent.verticalCenter
                nome: som.saidaEmUso?.glyph ?? "kGlyphSpeakers"
                cor: som.cor
                opacity: nomeDaSaida.opacity
                tamanho: 13
            }
            Escrito {
                id: nomeDaSaida
                objectName: "nomeDaSaida"
                x: 19
                width: Math.min(Math.ceil(implicitWidth), parent.width - 16 - x)
                height: parent.height
                text: som.saidaEmUso ? som.saidaEmUso.name : qsTr("Saída")
                opacity: sobALinha.hovered ? 0.9 : 0.7
            }
            Escrito {
                x: nomeDaSaida.x + nomeDaSaida.width + 5
                height: parent.height
                text: "›"
                opacity: nomeDaSaida.opacity
            }
            HoverHandler {
                id: sobALinha
            }
            MouseArea {
                anchors.fill: parent
                onPressed: som.tocado()
                onClicked: som.abre("saidas")
            }
        }
        // Gurim OS: o microfone em uso, abaixo da saída; o clique abre a mesma lista (Saída e microfone).
        Item {
            objectName: "linhaDaEntrada"
            visible: som.comEntradas
            x: 12
            y: 92
            width: parent.width - 24
            height: 24

            Accessible.role: Accessible.Button
            Accessible.name: nomeDaEntrada.text
            Accessible.onPressAction: som.abre("saidas")

            Icone {
                anchors.verticalCenter: parent.verticalCenter
                nome: som.entradaEmUso?.glyph ?? "microphone"
                cor: som.cor
                opacity: nomeDaEntrada.opacity
                tamanho: 13
            }
            Escrito {
                id: nomeDaEntrada
                objectName: "nomeDaEntrada"
                x: 19
                width: Math.min(Math.ceil(implicitWidth), parent.width - 16 - x)
                height: parent.height
                text: som.entradaEmUso ? som.entradaEmUso.name : qsTr("Microfone")
                opacity: sobAEntradaDoBloco.hovered ? 0.9 : 0.7
            }
            Escrito {
                x: nomeDaEntrada.x + nomeDaEntrada.width + 5
                height: parent.height
                text: "›"
                opacity: nomeDaEntrada.opacity
            }
            HoverHandler {
                id: sobAEntradaDoBloco
            }
            MouseArea {
                anchors.fill: parent
                onPressed: som.tocado()
                onClicked: som.abre("saidas")
            }
        }
        Rectangle {
            LuzDoCartao {}
            id: botaoDoMixer
            objectName: "botaoDoMixer"
            x: parent.width - 12 - width
            y: 64
            width: 64
            height: 24
            radius: Gurim.raio(12, width, height)
            color: Qt.alpha(som.cor, sobOMixer.hovered ? 0.2 : 0.1)

            Accessible.role: Accessible.Button
            Accessible.name: qsTr("Mixer de volume")
            Accessible.onPressAction: som.abre("mixer")

            Escrito {
                anchors.fill: parent
                horizontalAlignment: Text.AlignHCenter
                text: qsTr("Mixer")
                opacity: 0.9
            }
            HoverHandler {
                id: sobOMixer
            }
            MouseArea {
                anchors.fill: parent
                onPressed: som.tocado()
                onClicked: som.abre("mixer")
            }
        }
    }

    // As saídas: o padrão realçado e com a marca; o clique escolhe outro.
    Column {
        id: saidas
        objectName: "vistaDasSaidas"
        visible: som.vista === "saidas"
        width: parent.width

        Cabecalho {
            titulo: qsTr("Saída e microfone")
        }
        Repeater {
            // Pela quantidade, para as linhas não serem refeitas a cada mudança de volume.
            model: som.dados.outputs.length

            Rectangle {
                LuzDoCartao {}
                id: saida
                required property int index
                readonly property var dado: som.dados.outputs[index] ?? ({})

                objectName: "saida" + index
                width: saidas.width
                height: som.alturaDaSaida
                radius: Gurim.raio(10, width, height)
                color: Qt.alpha(som.cor, sobASaida.hovered ? 0.14 : saida.dado.isDefault ? 0.08 : 0)

                Accessible.role: Accessible.RadioButton
                Accessible.name: saida.dado.name ?? ""
                Accessible.checked: saida.dado.isDefault === true
                Accessible.onPressAction: som.dados.chooseOutput(saida.dado.id)

                // O ícone do tipo do dispositivo (mod, 45335-45350).
                Icone {
                    x: (36 - width) / 2
                    anchors.verticalCenter: parent.verticalCenter
                    nome: saida.dado.glyph ?? "kGlyphSpeakers"
                    cor: Qt.alpha(som.cor, 0.95)
                    tamanho: 16
                }
                Escrito {
                    x: 36
                    width: parent.width - 2 * 36
                    height: parent.height
                    text: saida.dado.name ?? ""
                    opacity: 0.95
                }
                // A marca do dispositivo em uso (kGlyphCheck), no destaque.
                Icone {
                    visible: saida.dado.isDefault === true
                    x: parent.width - 36 + (36 - width) / 2
                    anchors.verticalCenter: parent.verticalCenter
                    nome: "check"
                    cor: Gurim.legivel(som.destaque)
                    tamanho: 15
                }
                HoverHandler {
                    id: sobASaida
                }
                MouseArea {
                    anchors.fill: parent
                    onPressed: som.tocado()
                    onClicked: som.dados.chooseOutput(saida.dado.id)
                }
            }
        }
        // As entradas: o microfone que os apps usam (o do Gurim Effects aparece aqui também).
        Escrito {
            objectName: "tituloDasEntradas"
            visible: som.dados.inputs.length > 0
            x: 12
            width: saidas.width - 24
            height: 32
            text: qsTr("Microfone")
            opacity: 0.95
            font.pixelSize: 13
            font.weight: Font.DemiBold
        }
        Repeater {
            // Pela quantidade, para as linhas não serem refeitas a cada mudança de volume.
            model: som.dados.inputs.length

            Rectangle {
                LuzDoCartao {}
                id: entrada
                required property int index
                readonly property var dado: som.dados.inputs[index] ?? ({})

                objectName: "entrada" + index
                width: saidas.width
                height: som.alturaDaSaida
                radius: Gurim.raio(10, width, height)
                color: Qt.alpha(som.cor, sobAEntrada.hovered ? 0.14 : entrada.dado.isDefault ? 0.08 : 0)

                Accessible.role: Accessible.RadioButton
                Accessible.name: entrada.dado.name ?? ""
                Accessible.checked: entrada.dado.isDefault === true
                Accessible.onPressAction: som.dados.chooseInput(entrada.dado.id)

                // O ícone do tipo do dispositivo (mod, 45335-45350).
                Icone {
                    x: (36 - width) / 2
                    anchors.verticalCenter: parent.verticalCenter
                    nome: entrada.dado.glyph ?? "microphone"
                    cor: Qt.alpha(som.cor, 0.95)
                    tamanho: 16
                }
                Escrito {
                    x: 36
                    width: parent.width - 2 * 36
                    height: parent.height
                    text: entrada.dado.name ?? ""
                    opacity: 0.95
                }
                // A marca do dispositivo em uso (kGlyphCheck), no destaque.
                Icone {
                    visible: entrada.dado.isDefault === true
                    x: parent.width - 36 + (36 - width) / 2
                    anchors.verticalCenter: parent.verticalCenter
                    nome: "check"
                    cor: Gurim.legivel(som.destaque)
                    tamanho: 15
                }
                HoverHandler {
                    id: sobAEntrada
                }
                MouseArea {
                    anchors.fill: parent
                    onPressed: som.tocado()
                    onClicked: som.dados.chooseInput(entrada.dado.id)
                }
            }
        }
    }

    // O mixer: o dispositivo primeiro, depois uma linha por aplicativo com som. Com mais
    // aplicativos do que cabem, a roda rola a lista.
    Column {
        id: mixer
        objectName: "vistaDoMixer"
        visible: som.vista === "mixer"
        width: parent.width

        Cabecalho {
            titulo: qsTr("Mixer de volume")
        }
        Flickable {
            id: rolagem
            objectName: "rolagemDoMixer"
            width: parent.width
            height: Math.min(contentHeight, (1 + som.aplicativosAVista) * som.alturaDoAplicativo)
            contentHeight: linhas.height
            clip: true
            // Arrastar é dos controles deslizantes; a lista rola pela roda.
            interactive: false
            readonly property real fim: Math.max(0, contentHeight - height)
            onFimChanged: contentY = Math.min(contentY, fim)

            WheelHandler {
                acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                onWheel: (roda) => {
                    const passo = roda.pixelDelta.y !== 0 ? roda.pixelDelta.y : roda.angleDelta.y / 120 * som.alturaDoAplicativo
                    rolagem.contentY = Math.max(0, Math.min(rolagem.contentY - passo, rolagem.fim))
                }
            }

            Column {
                id: linhas
                width: rolagem.width

                // O dispositivo (mod: a primeira linha, 88977).
                LinhaDoMixer {
                    objectName: "dispositivoNoMixer"
                    nome: som.saidaEmUso ? som.saidaEmUso.name : qsTr("Dispositivo")
                    glifo: "kGlyphHeadphones"
                    nivel: som.dados.volume
                    mudo: som.dados.muted
                    porcentagem: som.dados.percentText
                    onIconeClicado: som.dados.toggleMute()
                    onMudado: (valor) => som.dados.changeVolume(valor)
                }
                Repeater {
                    model: som.dados.streams.length

                    LinhaDoMixer {
                        id: aplicativo
                        required property int index
                        readonly property var dado: som.dados.streams[index] ?? ({})

                        objectName: "aplicativo" + index
                        nome: dado.name ?? ""
                        icone: dado.icon ?? ""
                        nivel: dado.volume ?? 0
                        mudo: dado.muted === true
                        porcentagem: dado.percentText ?? ""
                        onIconeClicado: som.dados.toggleStreamMute(aplicativo.dado.id)
                        onMudado: (valor) => som.dados.changeStreamVolume(aplicativo.dado.id, valor)
                    }
                }
            }
        }
    }
}
