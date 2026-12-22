// O conteúdo do painel da Central de controle: a página inicial com os blocos largos (dois
// por linha), os quadrados (quatro por linha), o som e a engrenagem; e as páginas de Wi-Fi,
// da senha, de Bluetooth e de som, cada uma com a seta de volta para a inicial.
// Medidas do mod (ControlPanel::Layout, 78434): 340 de largura, espaço de 10 entre os
// controles, blocos de 62 com o ícone redondo de 34 a 12 da borda, quadrados de 64, linhas
// de 40 (kRowHeight), campo de senha de 36 e botão "Conectar" de 100 × 32, rodapé de 30.
import QtQuick
import Ilha
import "controles.js" as Controles
import "gurim.js" as Gurim

Item {
    id: central

    // ControlCenterModel: o Wi-Fi, o cabo e o Bluetooth, e os pedidos.
    required property QtObject dados
    // SoundModel, para o bloco de som.
    required property QtObject som
    // O painel aberto: a cada abertura a Central começa na página inicial.
    property bool aberto: true
    property color cor: "white"
    property color fundo: "black"
    // O realce do ligado e do escolhido: a cor de destaque do Plasma (LookModel.accentColor;
    // mod: Accent, 2890), e o que se escreve sobre ela, branco ou escuro sobre um destaque
    // claro (mod: AccentInk, 2921).
    property color destaque: "#0A85FF"
    readonly property color tinta: 0.299 * destaque.r + 0.587 * destaque.g + 0.114 * destaque.b > 0.62
        ? Qt.rgba(0.08, 0.08, 0.08, 1) : "white"
    // O nível das animações (molas::Level).
    property int nivel: 0
    // O vidro com "luz e sombra" (LookModel.glassLightOn; mod: GlassLightOn, 29260): os cantos de até 22, a luz
    // sobre os cartões, o círculo branco do ligado e os controles deslizantes finos. `claro`: o fundo é claro.
    property bool luz: false
    property bool claro: false
    // Mod: ControlRadius (29266): 14, ou até 22 com a luz (uma pílula ou um círculo, se menor).
    function raioDoControle(largura, altura) { return Gurim.raio(luz ? Math.min(22, Math.min(largura, altura) / 2) : 14, largura, altura) }
    // As luzes sob o mouse dos botões do mosaico acendem com uma mola de 0,2 s (mod: Hover, 30896),
    // avançadas todas juntas; decoração: das animações parciais em diante, na hora.
    property var luzes: []
    property int luzesMexendo: 0
    readonly property bool animando: luzesMexendo > 0
    function avancar(segundos) {
        for (const luz of luzes)
            luz.advance(segundos)
    }
    component Luz: Mola {
        id: mola
        seconds: 0.2
        level: central.nivel >= 1 ? 2 : 0
        readonly property bool mexendo: moving
        onMexendoChanged: central.luzesMexendo += mexendo ? 1 : -1
        Component.onCompleted: central.luzes.push(mola)
        Component.onDestruction: {
            if (mexendo)
                central.luzesMexendo--
            const i = central.luzes.indexOf(mola)
            if (i >= 0)
                central.luzes.splice(i, 1)
        }
    }
    // Um toque em um controle: o painel aberto pelo mouse parado passa a ficar aberto.
    signal tocado()
    // A engrenagem: abrir as Configurações.
    signal configuracoes()

    // Aberta sozinha pelo ícone da pílula: "battery" (a bateria e a energia), "display" (o
    // brilho), "wifi" ou "bluetooth" (a página do controle), com a seta de volta para a
    // Central inteira; "komorebi" (o mosaico do KWin, sem a seta: mod, 111503); "" a Central inteira.
    property string so: ""
    // O mosaico do KWin (TilingModel), que a seção dele mostra.
    property QtObject mosaico: null
    signal voltou()

    // "inicio", "wifi", "senha", "bluetooth" ou "som".
    readonly property string paginaInicial: so === "wifi" || so === "bluetooth" ? so : "inicio"
    property string pagina: paginaInicial
    // A rede cuja senha se pede.
    property string redeDaSenha: ""
    onAbertoChanged: {
        dados.cancelForget()
        if (aberto) {
            pagina = paginaInicial
            editando = false
        }
    }
    // Mod 78021 e 89649: outra página ou um clique fora do "Esquecer" desfaz a pergunta dele.
    onPaginaChanged: dados.cancelForget()
    // O botão "Esquecer mesmo?" à espera do segundo toque: um toque em qualquer outro lugar da
    // Central desfaz a pergunta (mod 78021).
    property var botaoDaPergunta: null
    TapHandler {
        gesturePolicy: TapHandler.DragThreshold
        onPressedChanged: if (pressed) {
            const b = central.botaoDaPergunta
            const p = b ? b.mapFromItem(central, point.position.x, point.position.y) : null
            if (!p || p.x < 0 || p.y < 0 || p.x >= b.width || p.y >= b.height)
                central.dados.cancelForget()
        }
    }

    // O modo "Editar", como no iPhone (mod: ControlPanel::SetEditing, 82582): cada controle
    // com um "-", arrastado para outro lugar, e os que faltam embaixo, para adicionar.
    property bool editando: false
    // O controle arrastado, o ponto do mouse e onde ele o pegou (na área dos controles).
    property string arrastado: ""
    property point pontoDoArraste
    property point pegada

    readonly property int espaco: 10
    readonly property int alturaDoBloco: 62
    readonly property int alturaDoQuadrado: 64
    readonly property int alturaDaLinha: 40
    readonly property int alturaDoCabecalho: 36
    readonly property int alturaDoRodape: 30

    implicitWidth: 340 - 2 * 16
    implicitHeight: pagina === "inicio" ? inicio.height
        : pagina === "wifi" ? wifi.height
        : pagina === "senha" ? senha.height
        : pagina === "bluetooth" ? bluetooth.height
        : paginaDeSom.height

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    component Escrito: Text {
        color: central.cor
        font.family: inter.font.family
        font.pixelSize: 12
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    // O sinal do Wi-Fi em quatro degraus, de 0 a 3 (mod: kGlyphWifi).
    function wifi(nivel) {
        return ["wifi-1", "wifi-2", "wifi-3", "wifi"][Math.max(0, Math.min(3, nivel))]
    }

    // O motivo de uma falha ao conectar (NetworkFailure).
    function motivo(falha) {
        switch (falha) {
        case 1: return qsTr("Senha incorreta")
        case 2: return qsTr("Rede não encontrada")
        case 3: return qsTr("A rede não deu um endereço")
        case 4: return qsTr("Não foi possível conectar")
        }
        return ""
    }

    // Um bloco largo: o ícone redondo liga e desliga, o resto abre a página do controle.
    // Esmaecido, mostra o motivo e não responde (mod: DrawTile, 83150).
    component Bloco: Rectangle {
        LuzDoCartao {}
        id: bloco

        property string titulo
        property string subtitulo
        property string icone
        property int nivel: 3
        property bool ativo: false
        property bool esmaecido: false
        // Esmaecido, a página ainda abre (o Wi-Fi sem adaptador ainda mostra o cabo).
        property bool abreEsmaecido: false
        signal iconeClicado()
        signal clicado()

        width: (central.width - central.espaco) / 2
        height: central.alturaDoBloco
        radius: central.raioDoControle(width, height)
        color: Qt.alpha(central.cor, sobOBloco.hovered && !esmaecido ? 0.14 : 0.08)
        opacity: esmaecido ? 0.45 : 1

        Accessible.role: Accessible.Button
        Accessible.name: titulo + ": " + subtitulo
        Accessible.onPressAction: if (!esmaecido || abreEsmaecido) bloco.clicado()

        HoverHandler {
            id: sobOBloco
        }
        MouseArea {
            anchors.fill: parent
            enabled: !bloco.esmaecido || bloco.abreEsmaecido
            onPressed: central.tocado()
            onClicked: bloco.clicado()
        }
        Rectangle {
            LuzDoCartao {}
            objectName: "icone"
            x: 12
            anchors.verticalCenter: parent.verticalCenter
            width: 34
            height: 34
            radius: Gurim.raio(17, width, height)
            // Com a luz, ligado: um círculo branco com o ícone na cor de destaque (mod: 83169-83174).
            readonly property bool branco: bloco.ativo && !bloco.esmaecido && central.luz
            color: branco ? Qt.rgba(1, 1, 1, 0.96) : bloco.ativo && !bloco.esmaecido ? central.destaque : Qt.alpha(central.cor, 0.16)

            Accessible.role: Accessible.CheckBox
            Accessible.name: bloco.titulo
            Accessible.checkable: true
            Accessible.checked: bloco.ativo
            Accessible.onToggleAction: if (!bloco.esmaecido) bloco.iconeClicado()

            Icone {
                anchors.centerIn: parent
                nome: bloco.icone === "wifi" ? central.wifi(bloco.nivel) : bloco.icone
                cor: parent.branco ? central.destaque : bloco.ativo && !bloco.esmaecido ? central.tinta : central.cor
                tamanho: 16
            }
            MouseArea {
                anchors.fill: parent
                enabled: !bloco.esmaecido
                onPressed: central.tocado()
                onClicked: bloco.iconeClicado()
            }
        }
        Escrito {
            x: 12 + 34 + 9
            y: bloco.height / 2 - 17
            width: bloco.width - x - 8
            height: 17
            text: bloco.titulo
            font.pixelSize: 13
            font.weight: Font.DemiBold
            // Um nome longo encolhe em vez de cortado (no mod, rola sob o mouse).
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 10
        }
        Escrito {
            objectName: "subtitulo"
            x: 12 + 34 + 9
            y: bloco.height / 2
            width: bloco.width - x - 8
            // Até duas linhas, encolhendo: o motivo de um bloco esmaecido cabe inteiro.
            height: 26
            verticalAlignment: Text.AlignTop
            wrapMode: Text.WordWrap
            fontSizeMode: Text.Fit
            minimumPixelSize: 9
            text: bloco.subtitulo
            opacity: 0.55
        }
    }

    // Um quadrado: o ícone sobre o nome.
    component Quadrado: Rectangle {
        LuzDoCartao {}
        id: quadrado

        property string titulo
        property string icone
        property bool esmaecido: false
        property string motivo
        // Realçado: o modo escuro em uso (mod: DrawShortcut).
        property bool ativo: false
        signal clicado()

        width: (central.width - 3 * central.espaco) / 4
        height: central.alturaDoQuadrado
        radius: central.raioDoControle(width, height)
        color: ativo && !esmaecido ? central.destaque : Qt.alpha(central.cor, 0.08)
        opacity: esmaecido ? 0.45 : 1

        Accessible.role: Accessible.Button
        Accessible.name: esmaecido ? titulo + ": " + motivo : titulo
        Accessible.onPressAction: if (!esmaecido) quadrado.clicado()

        Icone {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 12
            nome: quadrado.icone
            cor: quadrado.ativo && !quadrado.esmaecido ? central.tinta : central.cor
            tamanho: 18
        }
        Escrito {
            x: 4
            y: 36
            width: parent.width - 8
            height: 20
            horizontalAlignment: Text.AlignHCenter
            text: quadrado.titulo
            font.pixelSize: 11
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 8
            opacity: 0.9
        }
        MouseArea {
            anchors.fill: parent
            enabled: !quadrado.esmaecido
            onPressed: central.tocado()
            onClicked: quadrado.clicado()
        }
    }

    // O topo de uma página: a seta de volta, o título e a chave do controle (mod: DrawHeader).
    component Cabecalho: CabecalhoDaPagina {
        width: central.width
        cor: central.cor
        destaque: central.destaque
        onTocado: central.tocado()
    }

    // Um botão em cápsula numa linha: "Desconectar", "Esquecer".
    component BotaoDaLinha: Rectangle {
        LuzDoCartao {}
        id: botao

        property string texto
        property bool realce: false
        // O "Esquecer mesmo?" à espera do segundo clique: vermelho, com o texto claro (mod 83787).
        property bool pergunta: false
        onPerguntaChanged: if (pergunta)
            central.botaoDaPergunta = botao
        else if (central.botaoDaPergunta === botao)
            central.botaoDaPergunta = null
        signal clicado()

        width: Math.round(rotulo.implicitWidth) + 20
        height: 24
        radius: Gurim.raio(12, width, height)
        color: pergunta ? Qt.rgba(0.86, 0.2, 0.18, sobOBotao.hovered ? 1 : 0.85)
            : realce ? central.destaque : Qt.alpha(central.cor, sobOBotao.hovered ? 0.18 : 0.1)

        Accessible.role: Accessible.Button
        Accessible.name: texto
        Accessible.onPressAction: botao.clicado()

        Escrito {
            id: rotulo
            anchors.centerIn: parent
            text: botao.texto
            font.pixelSize: 11
            color: botao.pergunta ? "white" : botao.realce ? central.tinta : central.cor
        }
        HoverHandler {
            id: sobOBotao
        }
        MouseArea {
            anchors.fill: parent
            onPressed: central.tocado()
            onClicked: botao.clicado()
        }
    }

    // Uma linha de aviso sob a lista: Wi-Fi desligado, sem adaptador, o motivo de uma falha.
    component Aviso: Escrito {
        width: central.width
        height: central.alturaDaLinha
        leftPadding: 12
        rightPadding: 12
        wrapMode: Text.WordWrap
        maximumLineCount: 2
        opacity: 0.55
    }

    // A página inicial: os controles da lista, em fileiras (ControlCenterModel.controlRows);
    // aberta sozinha pela bateria ou pelo brilho, só as seções dela, com a seta de volta.
    Column {
        id: inicio
        objectName: "paginaInicial"
        visible: central.pagina === "inicio"
        width: parent.width
        spacing: central.espaco

        Cabecalho {
            visible: central.so !== "" && central.so !== "komorebi"
            titulo: central.so === "battery" ? qsTr("Bateria") : qsTr("Tela")
            onVoltou: central.voltou()
        }

        // Os controles, e por cima deles, no modo "Editar", quem os arrasta e tira: ele fica
        // fora das fileiras, que são refeitas a cada mudança da lista.
        Item {
            width: parent.width
            height: controles.height
            visible: controles.height > 0

            Column {
                id: controles
                width: parent.width
                spacing: central.espaco

                Repeater {
                    id: fileiras
                    model: central.so === "battery"
                        ? [{ "kind": "section", "items": [{ "key": "battery", "reason": 0 }] },
                           { "kind": "section", "items": [{ "key": "powermode", "reason": 0 }] }]
                        : central.so === "display" ? [{ "kind": "section", "items": [{ "key": "display", "reason": 0 }] }]
                        : central.so === "komorebi" ? [{ "kind": "section", "items": [{ "key": "komorebi", "reason": 0 }] }]
                        : central.dados.controlRows
                    Row {
                        id: fileira
                        required property var modelData
                        objectName: modelData.kind === "button" ? "quadrados" : ""
                        spacing: central.espaco
                        // Uma seção sem fonte some, como no mod; a fileira não deixa o espaço.
                        // Editando, ela aparece só com o nome, para poder sair da lista.
                        visible: modelData.kind !== "section" || central.editando || central.secaoAMostra(modelData.items[0].key)

                        Repeater {
                            model: fileira.modelData.items
                            Item {
                                id: lugar
                                required property var modelData
                                readonly property string chave: modelData.key
                                objectName: "controle:" + chave
                                visible: fileira.modelData.kind !== "section" || central.editando || central.secaoAMostra(chave)
                                width: carga.width
                                height: carga.height
                                // O arrastado segue o mouse, por cima dos outros.
                                readonly property bool erguido: central.arrastado === chave
                                z: erguido ? 2 : 0
                                transform: Translate {
                                    x: lugar.erguido ? central.pontoDoArraste.x - central.pegada.x - fileira.x - lugar.x : 0
                                    y: lugar.erguido ? central.pontoDoArraste.y - central.pegada.y - fileira.y - lugar.y : 0
                                }

                                Loader {
                                    id: carga
                                    readonly property string chave: lugar.chave
                                    readonly property int motivo: lugar.modelData.reason
                                    sourceComponent: fileira.modelData.kind === "tile" ? blocoDaLista
                                        : fileira.modelData.kind === "button" ? quadradoDaLista
                                        : !central.secaoAMostra(lugar.chave) ? secaoSemFonte
                                        : lugar.chave === "display" ? secaoDeBrilho
                                        : lugar.chave === "sound" ? secaoDeSom
                                        : lugar.chave === "battery" ? secaoDeBateria
                                        : lugar.chave === "komorebi" ? secaoDoMosaico
                                        : secaoDeEnergia
                                }
                                // O "-" do modo "Editar" (mod: EditRemove).
                                Rectangle {
                                    LuzDoCartao {}
                                    objectName: "remover"
                                    visible: central.editando
                                    x: -5
                                    y: -5
                                    width: 20
                                    height: 20
                                    radius: Gurim.raio(10, width, height)
                                    color: Qt.alpha(central.cor, 0.85)

                                    Accessible.role: Accessible.Button
                                    Accessible.name: qsTr("Remover %1").arg(Controles.nome(lugar.chave))
                                    Accessible.onPressAction: central.dados.removeControl(lugar.chave)

                                    Icone {
                                        anchors.centerIn: parent
                                        nome: "remove"
                                        cor: central.fundo
                                        tamanho: 12
                                    }
                                }
                            }
                        }
                    }
                }
            }

            MouseArea {
                id: arraste
                anchors.fill: parent
                enabled: central.editando
                // Onde o mouse foi apertado: o controle, e se no "-" dele.
                property var apertado: null

                onPressed: (mouse) => {
                    apertado = central.controleEm(mouse.x, mouse.y, "")
                    mouse.accepted = apertado !== null
                    if (apertado) {
                        central.tocado()
                        central.pegada = apertado.pegada
                    }
                }
                onPositionChanged: (mouse) => {
                    if (!apertado)
                        return
                    if (central.arrastado === "" && Math.abs(mouse.x - apertado.x) <= 5 && Math.abs(mouse.y - apertado.y) <= 5)
                        return
                    central.pontoDoArraste = Qt.point(mouse.x, mouse.y)
                    central.arrastado = apertado.chave
                    // Sobre outro, toma o lugar dele; os outros abrem espaço (mod: 89360).
                    const alvo = central.controleEm(mouse.x, mouse.y, apertado.chave)
                    if (alvo)
                        central.dados.moveControl(apertado.chave, alvo.chave)
                }
                onReleased: {
                    if (apertado && central.arrastado === "" && apertado.noMenos)
                        central.dados.removeControl(apertado.chave)
                    central.arrastado = ""
                    apertado = null
                }
                onCanceled: {
                    central.arrastado = ""
                    apertado = null
                }
            }
        }

        // No modo "Editar": os controles que faltam, três por linha, para adicionar (mod:
        // ControlPanel::Layout, 78646).
        Escrito {
            visible: central.editando && central.dados.addable.length > 0
            width: parent.width
            height: 26
            text: qsTr("Adicionar controles")
            font.weight: Font.DemiBold
            opacity: 0.55
        }
        Grid {
            visible: central.editando && central.dados.addable.length > 0
            width: parent.width
            columns: 3
            spacing: 6

            Repeater {
                model: central.editando ? central.dados.addable : []
                Rectangle {
                    LuzDoCartao {}
                    id: ficha
                    required property string modelData
                    objectName: "adicionar:" + modelData
                    width: (central.width - 2 * 6) / 3
                    height: 34
                    radius: Gurim.raio(10, width, height)
                    color: Qt.alpha(central.cor, sobAFicha.hovered ? 0.14 : 0.08)

                    Accessible.role: Accessible.Button
                    Accessible.name: qsTr("Adicionar %1").arg(Controles.nome(modelData))
                    Accessible.onPressAction: central.dados.addControl(modelData)

                    Icone {
                        id: iconeDaFicha
                        x: 8
                        anchors.verticalCenter: parent.verticalCenter
                        nome: Controles.icone(ficha.modelData)
                        cor: central.cor
                        tamanho: 14
                    }
                    Escrito {
                        x: iconeDaFicha.x + 14 + 6
                        width: ficha.width - x - 6
                        height: ficha.height
                        text: Controles.nome(ficha.modelData)
                        font.pixelSize: 11
                        // Até duas linhas, encolhendo: o nome longo cabe inteiro.
                        wrapMode: Text.WordWrap
                        maximumLineCount: 2
                        fontSizeMode: Text.Fit
                        minimumPixelSize: 8
                    }
                    HoverHandler {
                        id: sobAFicha
                    }
                    MouseArea {
                        anchors.fill: parent
                        onPressed: central.tocado()
                        onClicked: central.dados.addControl(ficha.modelData)
                    }
                }
            }
        }

        // O rodapé: "Editar" e a engrenagem que abre as Configurações; editando, "Concluído".
        Item {
            visible: central.so === ""
            width: parent.width
            height: central.alturaDoRodape

            Rectangle {
                LuzDoCartao {}
                objectName: "editar"
                visible: !central.editando
                width: textoDeEditar.implicitWidth + 24
                height: 30
                radius: Gurim.raio(15, width, height)
                color: Qt.alpha(central.cor, sobOEditar.hovered ? 0.14 : 0.08)

                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Editar")
                Accessible.onPressAction: central.editando = true

                Escrito {
                    id: textoDeEditar
                    anchors.centerIn: parent
                    text: qsTr("Editar")
                }
                HoverHandler {
                    id: sobOEditar
                }
                MouseArea {
                    anchors.fill: parent
                    onPressed: central.tocado()
                    onClicked: central.editando = true
                }
            }
            Rectangle {
                LuzDoCartao {}
                objectName: "concluido"
                visible: central.editando
                anchors.right: parent.right
                width: 110
                height: 30
                radius: Gurim.raio(15, width, height)
                color: Qt.alpha(central.destaque, sobOConcluido.hovered ? 0.85 : 1)

                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Concluído")
                Accessible.onPressAction: central.editando = false

                Escrito {
                    anchors.centerIn: parent
                    text: qsTr("Concluído")
                    color: central.tinta
                    font.weight: Font.DemiBold
                }
                HoverHandler {
                    id: sobOConcluido
                }
                MouseArea {
                    anchors.fill: parent
                    onPressed: central.tocado()
                    onClicked: central.editando = false
                }
            }

            Rectangle {
                LuzDoCartao {}
                objectName: "engrenagem"
                visible: !central.editando
                anchors.right: parent.right
                width: 30
                height: 30
                radius: Gurim.raio(15, width, height)
                color: Qt.alpha(central.cor, sobAEngrenagem.hovered ? 0.14 : 0.08)

                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Configurações")
                Accessible.onPressAction: central.configuracoes()

                Icone {
                    anchors.centerIn: parent
                    nome: "settings"
                    cor: central.cor
                    tamanho: 16
                }
                HoverHandler {
                    id: sobAEngrenagem
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: central.configuracoes()
                }
            }
        }
    }

    // O controle sob o ponto (na área dos controles), menos `fora`: a chave, onde ele foi
    // pego e se no "-" do canto; ou null.
    function controleEm(x, y, fora) {
        for (let i = 0; i < fileiras.count; i++) {
            const f = fileiras.itemAt(i)
            if (!f || !f.visible)
                continue
            for (const l of f.children) {
                if (!l.chave || !l.visible || l.chave === fora)
                    continue
                const p = l.mapFromItem(arraste, x, y)
                if (p.x >= -5 && p.y >= -5 && p.x < l.width && p.y < l.height)
                    return { chave: l.chave, x: x, y: y, pegada: p, noMenos: p.x < 15 && p.y < 15 }
            }
        }
        return null
    }

    // A seção está à mostra: com a fonte dela (no mod, sem ela a seção some).
    function secaoAMostra(chave) {
        return chave === "display" ? central.dados.brightnessShown
            : chave === "sound" ? central.som.available
            : chave === "battery" ? central.dados.batteryShown
            : chave === "komorebi" ? central.mosaico !== null // sem fonte, ela diz isso (mod: 88657)
            : central.dados.powerProfiles.length > 0
    }

    // Por que um controle da lista está esmaecido (ControlCenterModel::ControlReason).
    function porQue(motivo) {
        return motivo === 1 ? qsTr("Sem equivalente no Plasma")
            : motivo === 2 ? qsTr("Ainda não disponível")
            : motivo === 3 ? qsTr("Não instalado") : ""
    }


    // O que cada bloco da lista mostra e faz.
    function bloco(chave, motivo) {
        const d = central.dados
        switch (chave) {
        case "network": {
            const cabo = !d.wifiAvailable && d.wiredConnected
            return { nome: "blocoDeWifi", titulo: cabo ? qsTr("Cabo de rede") : "Wi-Fi", icone: cabo ? "ethernet" : "wifi",
                     nivel: d.wifiName !== "" ? 3 : 0, ativo: d.wifiEnabled, esmaecido: !d.wifiAvailable,
                     abreEsmaecido: d.wiredAvailable, pagina: "wifi",
                     subtitulo: !d.wifiAvailable ? (d.wiredConnected ? qsTr("Conectado") : qsTr("Sem adaptador de Wi-Fi"))
                         : !d.wifiEnabled ? qsTr("Desligado")
                         : d.wifiName !== "" ? d.wifiName
                         : d.wiredConnected ? qsTr("Cabo de rede") : qsTr("Não conectado") }
        }
        case "bluetooth":
            return { nome: "blocoDeBluetooth", titulo: "Bluetooth", icone: "bluetooth", ativo: d.bluetoothPowered,
                     esmaecido: !d.bluetoothAvailable, pagina: "bluetooth",
                     subtitulo: !d.bluetoothAvailable ? qsTr("Sem adaptador de Bluetooth")
                         : !d.bluetoothPowered ? qsTr("Desligado")
                         : d.bluetoothName !== "" ? d.bluetoothName : qsTr("Ligado") }
        case "dnd":
            return { nome: "blocoNaoIncomodar", titulo: qsTr("Não incomodar"), icone: "moon", ativo: d.doNotDisturbOn,
                     esmaecido: !d.doNotDisturbAvailable,
                     subtitulo: !d.doNotDisturbAvailable ? qsTr("O Plasma não oferece este controle")
                         : d.doNotDisturbOn ? qsTr("Ligado") : qsTr("Desligado") }
        case "nightLight":
            return { nome: "blocoLuzNoturna", titulo: qsTr("Luz noturna"), icone: "night-light", ativo: d.nightLightOn,
                     esmaecido: !d.nightLightConfigured,
                     subtitulo: !d.nightLightAvailable ? qsTr("O Plasma não oferece este controle")
                         : !d.nightLightConfigured ? qsTr("Ative nas Configurações do sistema")
                         : d.nightLightOn ? qsTr("Ligada") : qsTr("Desligada") }
        case "airplane":
            return { nome: "blocoModoAviao", titulo: qsTr("Modo avião"), icone: "airplane", ativo: d.airplaneOn,
                     esmaecido: !d.airplaneAvailable,
                     subtitulo: !d.airplaneAvailable ? qsTr("Indisponível") : d.airplaneOn ? qsTr("Ligado") : qsTr("Desligado") }
        }
        return { nome: "blocoHotspot", titulo: qsTr("Hotspot móvel"), icone: "hotspot", esmaecido: true,
                 subtitulo: central.porQue(motivo) }
    }
    function alterna(chave) {
        if (chave === "network") central.dados.toggleWifi()
        else if (chave === "bluetooth") central.dados.toggleBluetooth()
        else if (chave === "dnd") central.dados.toggleDoNotDisturb()
        else if (chave === "nightLight") central.dados.toggleNightLight()
        else if (chave === "airplane") central.dados.toggleAirplane()
    }

    Component {
        id: blocoDaLista
        Bloco {
            readonly property var estado: central.bloco(parent ? parent.chave : "", parent ? parent.motivo : 0)
            objectName: estado.nome
            titulo: estado.titulo
            subtitulo: estado.subtitulo
            icone: estado.icone
            nivel: estado.nivel ?? 3
            ativo: estado.ativo ?? false
            esmaecido: estado.esmaecido
            abreEsmaecido: estado.abreEsmaecido ?? false
            onIconeClicado: central.alterna(parent.chave)
            // Sem página própria, o bloco inteiro liga e desliga.
            onClicado: estado.pagina ? central.pagina = estado.pagina : central.alterna(parent.chave)
        }
    }

    // Uma seção sem fonte, no modo "Editar": só o nome, esmaecido.
    Component {
        id: secaoSemFonte
        Rectangle {
            LuzDoCartao {}
            objectName: "secaoSemFonte"
            width: central.width
            height: central.alturaDaLinha
            radius: central.raioDoControle(width, height)
            color: Qt.alpha(central.cor, 0.08)
            opacity: 0.45
            Escrito {
                x: 12
                width: parent.width - 24
                height: parent.height
                text: Controles.nome(parent.parent ? parent.parent.chave : "") + " · " + qsTr("Indisponível")
            }
        }
    }

    Component {
        id: quadradoDaLista
        Quadrado {
            readonly property string chave: parent ? parent.chave : ""
            objectName: "quadrado:" + chave
            titulo: Controles.nome(chave)
            icone: chave === "microphone" && central.som.microphoneMuted ? "microphone-off" : Controles.icone(chave)
            readonly property bool semMicrofone: chave === "microphone" && !central.som.microphonePresent
            esmaecido: (parent ? parent.motivo !== 0 : false) || semMicrofone
            motivo: semMicrofone ? qsTr("Nenhum microfone") : central.porQue(parent ? parent.motivo : 0)
            // Mod 88446: o do microfone aceso é o que está ouvindo.
            ativo: (chave === "darkMode" && central.dados.darkMode) || (chave === "microphone" && !central.som.microphoneMuted)
            onClicado: central.dados.launch(chave)
        }
    }

    Component {
        id: secaoDeSom
        // O som: o bloco do painel de som; a saída e o "Mixer" abrem a vista na página de som.
        Som {
            objectName: "somDaCentral"
            width: central.width
            luz: central.luz
            dados: central.som
            cor: central.cor
            fundo: central.fundo
            destaque: central.destaque
            soOBloco: true
            onTocado: central.tocado()
            onAbriu: (vista) => {
                paginaDeSom.vista = vista
                central.pagina = "som"
            }
        }
    }

    // O brilho, como o som (mod: 88460): o título "Tela" e um controle por tela; com mais de
    // uma, cada uma sob o seu nome. Sem o PowerDevil, esmaecida com o motivo.
    Component {
        id: secaoDeBrilho
        Rectangle {
            LuzDoCartao {}
            id: secao
            readonly property var telas: central.dados.brightnessDisplays
            readonly property bool varias: telas.length > 1
            objectName: "secaoDeBrilho"
            width: central.width
            height: varias ? 40 + 52 * telas.length : 72
            radius: central.raioDoControle(width, height)
            color: Qt.alpha(central.cor, 0.08)
            opacity: central.dados.brightnessAvailable ? 1 : 0.45

            Escrito {
                x: 12
                y: 6
                height: 24
                text: qsTr("Tela")
                opacity: 0.95
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }
            Escrito {
                objectName: "motivoDoBrilho"
                visible: !central.dados.brightnessAvailable
                x: 12
                y: 34
                width: parent.width - 24
                height: 26
                opacity: 0.55
                text: central.dados.brightnessResponds ? qsTr("Nenhuma tela permite ajustar o brilho")
                                                       : qsTr("O Plasma não informa o brilho")
            }
            Repeater {
                // Pelo número: a lista nova a cada brilho devolvido recriaria a barra no meio do
                // arraste (issue 44).
                model: secao.telas.length
                Item {
                    required property int index
                    readonly property var modelData: secao.telas[index]
                    readonly property real topo: 34 + (secao.varias ? 52 * index + 20 : 0)
                    anchors.fill: parent

                    Escrito {
                        objectName: "nomeDaTela" + index
                        visible: secao.varias
                        x: 12
                        y: parent.topo - 20
                        width: parent.width - 24 - 44
                        height: 18
                        text: modelData.label
                        opacity: 0.75
                    }
                    Escrito {
                        objectName: "brilhoDaTela" + index
                        anchors.right: parent.right
                        anchors.rightMargin: 12
                        y: secao.varias ? parent.topo - 20 : 6
                        height: secao.varias ? 18 : 24
                        text: modelData.percent + "%"
                        opacity: 0.55
                    }
                    Barra {
                        objectName: "barraDeBrilho" + index
                        rodaHabilitada: true
                        luz: central.luz
                        x: 12
                        y: parent.topo
                        width: parent.width - 24
                        height: 26
                        valor: modelData.percent / 100
                        comIcone: true
                        icone: "brightness"
                        cor: central.cor
                        fundo: central.fundo
                        Accessible.name: qsTr("Brilho de %1").arg(modelData.label)
                        onTocado: central.tocado()
                        onMudado: (valor) => central.dados.changeBrightness(index, valor)
                    }
                }
            }
        }
    }

    // O mosaico do KWin (mod: 88637-88682): os três botões, iniciar, parar e recarregar (esmaecidos quando
    // não servem), e embaixo o que se passa com ele. O mod mostra a versão do komorebi; o KWin não a dá.
    Component {
        id: secaoDoMosaico
        Rectangle {
            LuzDoCartao {}
            id: secao
            readonly property QtObject dados: central.mosaico
            objectName: "secaoDoMosaico"
            width: central.width
            height: 82
            radius: central.raioDoControle(width, height)
            color: Qt.alpha(central.cor, 0.08)

            Row {
                x: 12
                y: 10
                spacing: 8
                Repeater {
                    model: ["play", "stop", "reload"]
                    Rectangle {
                        LuzDoCartao {}
                        id: botao
                        required property int index
                        required property string modelData
                        readonly property bool serve: secao.dados !== null && secao.dados.buttons[index] === true
                        objectName: "botaoDoMosaico:" + modelData
                        width: (secao.width - 24 - 16) / 3
                        height: 40
                        radius: Gurim.raio(10, width, height)
                        color: Qt.alpha(central.cor, 0.06 + 0.1 * luz.value)
                        Luz {
                            id: luz
                            target: botao.serve && area.containsMouse ? 1 : 0
                        }
                        Accessible.role: Accessible.Button
                        Accessible.name: index === 0 ? qsTr("Iniciar") : index === 1 ? qsTr("Parar") : qsTr("Recarregar")
                        Accessible.onPressAction: if (serve) secao.dados.runButton(index)
                        Icone {
                            anchors.centerIn: parent
                            nome: botao.modelData
                            cor: Qt.alpha(central.cor, botao.serve ? 0.95 : 0.3)
                            tamanho: 16
                        }
                        MouseArea {
                            id: area
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: {
                                central.tocado()
                                if (botao.serve)
                                    secao.dados.runButton(botao.index)
                            }
                        }
                    }
                }
            }
            Escrito {
                objectName: "textoDoMosaico"
                x: 12
                y: 54
                width: parent.width - 24
                height: 20
                opacity: 0.6
                font.pixelSize: 11
                text: secao.dados !== null ? secao.dados.status : qsTr("O mosaico do KWin não está disponível")
            }
        }
    }

    // A bateria, um bloco com o nível e a carga (mod: 88684).
    Component {
        id: secaoDeBateria
        Bloco {
            objectName: "secaoDeBateria"
            width: central.width
            height: 50
            titulo: central.dados.batteryPercent + "%"
            subtitulo: central.dados.batteryCharging ? qsTr("Carregando") : qsTr("Na bateria")
            icone: central.dados.batteryIcon
            ativo: central.dados.batteryCharging
        }
    }

    // A energia: o título e os perfis lado a lado, o em uso no destaque (mod: 88614).
    Component {
        id: secaoDeEnergia
        Rectangle {
            LuzDoCartao {}
            id: energia
            objectName: "secaoDeEnergia"
            width: central.width
            height: 76
            radius: central.raioDoControle(width, height)
            color: Qt.alpha(central.cor, 0.08)

            Escrito {
                x: 12
                y: 6
                height: 24
                text: qsTr("Energia")
                opacity: 0.95
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }
            Row {
                x: 12
                y: 36
                spacing: 6
                Repeater {
                    model: central.dados.powerProfiles
                    Rectangle {
                        LuzDoCartao {}
                        id: perfil
                        required property int index
                        required property string modelData
                        readonly property bool escolhido: modelData === central.dados.powerProfile
                        objectName: "perfil" + index
                        width: (energia.width - 24 - 6 * (central.dados.powerProfiles.length - 1)) / central.dados.powerProfiles.length
                        height: 30
                        radius: Gurim.raio(15, width, height)
                        color: escolhido ? central.destaque : Qt.alpha(central.cor, sobOPerfil.hovered ? 0.18 : 0.1)

                        Accessible.role: Accessible.RadioButton
                        Accessible.name: nomeDoPerfil.text
                        Accessible.checked: escolhido
                        Accessible.onPressAction: central.dados.chooseProfile(modelData)

                        Escrito {
                            id: nomeDoPerfil
                            objectName: "nomeDoPerfil"
                            anchors.centerIn: parent
                            width: parent.width - 8
                            horizontalAlignment: Text.AlignHCenter
                            fontSizeMode: Text.HorizontalFit
                            minimumPixelSize: 9
                            color: perfil.escolhido ? central.tinta : central.cor
                            text: perfil.modelData === "power-saver" ? qsTr("Eficiência")
                                : perfil.modelData === "balanced" ? qsTr("Equilibrado")
                                : perfil.modelData === "performance" ? qsTr("Desempenho") : perfil.modelData
                        }
                        HoverHandler {
                            id: sobOPerfil
                        }
                        MouseArea {
                            anchors.fill: parent
                            onPressed: central.tocado()
                            onClicked: central.dados.chooseProfile(perfil.modelData)
                        }
                    }
                }
            }
        }
    }

    // O Wi-Fi: o cabo de rede, as redes ao alcance e o que deu errado.
    Column {
        id: wifi
        objectName: "paginaDeWifi"
        visible: central.pagina === "wifi"
        width: parent.width

        Cabecalho {
            titulo: "Wi-Fi"
            comChave: central.dados.wifiAvailable
            ligada: central.dados.wifiEnabled
            onVoltou: central.so === "wifi" ? central.voltou() : central.pagina = "inicio"
            onAlternada: central.dados.toggleWifi()
        }
        // O cabo: conectado e a velocidade, ou desconectado.
        Rectangle {
            LuzDoCartao {}
            objectName: "linhaDoCabo"
            visible: central.dados.wiredAvailable
            width: parent.width
            height: central.alturaDaLinha
            radius: Gurim.raio(10, width, height)
            color: Qt.alpha(central.cor, central.dados.wiredConnected ? 0.08 : 0)

            Icone {
                x: 10
                anchors.verticalCenter: parent.verticalCenter
                nome: "ethernet"
                cor: central.dados.wiredConnected ? central.destaque : Qt.alpha(central.cor, 0.6)
                tamanho: 16
            }
            Escrito {
                objectName: "textoDoCabo"
                x: 36
                width: parent.width - x - 8
                height: parent.height
                opacity: central.dados.wiredConnected ? 0.95 : 0.6
                text: qsTr("Cabo de rede") + " · " + (!central.dados.wiredConnected ? qsTr("desconectado")
                    : qsTr("Conectado") + (central.dados.wiredSpeedText !== "" ? " · " + central.dados.wiredSpeedText : ""))
            }
        }
        Repeater {
            model: central.dados.wifiEnabled ? central.dados.networks.length : 0

            Rectangle {
                LuzDoCartao {}
                id: rede
                required property int index
                readonly property var dado: central.dados.networks[index] ?? ({})

                objectName: "rede" + index
                width: wifi.width
                height: central.alturaDaLinha
                radius: Gurim.raio(10, width, height)
                color: Qt.alpha(central.cor, sobARede.hovered ? 0.14 : rede.dado.connected ? 0.08 : 0)

                Accessible.role: Accessible.Button
                Accessible.name: rede.dado.ssid ?? ""
                Accessible.onPressAction: linhaDaRede.escolher()

                HoverHandler {
                    id: sobARede
                }
                MouseArea {
                    id: linhaDaRede
                    anchors.fill: parent
                    onPressed: central.tocado()
                    function escolher() {
                        if (central.dados.chooseNetwork(rede.dado.ssid)) {
                            central.redeDaSenha = rede.dado.ssid
                            central.pagina = "senha"
                        }
                    }
                    onClicked: escolher()
                }
                // O sinal, no destaque quando conectada.
                Icone {
                    x: 10
                    anchors.verticalCenter: parent.verticalCenter
                    nome: central.wifi(rede.dado.level ?? 0)
                    cor: rede.dado.connected ? central.destaque : central.cor
                    tamanho: 16
                }
                Escrito {
                    x: 36
                    width: botoes.x - x - 6
                    height: parent.height
                    text: rede.dado.ssid ?? ""
                    opacity: 0.95
                }
                Row {
                    id: botoes
                    anchors.right: parent.right
                    anchors.rightMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 6

                    Escrito {
                        visible: rede.dado.connecting === true
                        height: 24
                        text: qsTr("Conectando…")
                        opacity: 0.55
                    }
                    BotaoDaLinha {
                        objectName: "desconectar"
                        visible: rede.dado.connected === true
                        texto: qsTr("Desconectar")
                        onClicado: central.dados.disconnectNetwork(rede.dado.ssid)
                    }
                    // Mod 83774-83795: o primeiro clique pergunta, o segundo esquece; a
                    // pergunta fica à mostra mesmo sem o mouse na linha.
                    BotaoDaLinha {
                        objectName: "esquecer"
                        readonly property bool perguntando: central.dados.forgetAsked === rede.dado.ssid
                        visible: rede.dado.known === true && (sobARede.hovered || rede.dado.connected === true || perguntando)
                        pergunta: perguntando
                        texto: perguntando ? qsTr("Esquecer mesmo?") : qsTr("Esquecer")
                        onClicado: central.dados.forgetNetwork(rede.dado.ssid)
                    }
                    Icone {
                        visible: rede.dado.secured === true
                        anchors.verticalCenter: parent.verticalCenter
                        nome: "lock"
                        cor: Qt.alpha(central.cor, 0.5)
                        tamanho: 12
                    }
                }
            }
        }
        Aviso {
            objectName: "avisoDoWifi"
            visible: text !== ""
            text: !central.dados.wifiAvailable ? qsTr("Sem adaptador de Wi-Fi")
                : !central.dados.wifiEnabled ? qsTr("O Wi-Fi está desligado")
                : central.dados.failure !== 0 && central.dados.failedNetwork !== ""
                    ? qsTr("%1: %2").arg(central.dados.failedNetwork).arg(central.motivo(central.dados.failure))
                : central.dados.networks.length === 0 ? qsTr("Procurando redes…") : ""
        }
    }

    // A senha de uma rede protegida: o campo, "Conectar" e o motivo de uma falha.
    Column {
        id: senha
        objectName: "paginaDaSenha"
        visible: central.pagina === "senha"
        width: parent.width
        spacing: central.espaco

        // Conectada a rede da senha, volta para a lista.
        Connections {
            target: central.dados
            function onChanged() {
                if (central.pagina === "senha" && central.dados.wifiName === central.redeDaSenha)
                    central.pagina = "wifi"
            }
        }
        onVisibleChanged: if (visible) {
            campo.text = ""
            campo.forceActiveFocus()
        }

        Cabecalho {
            titulo: central.redeDaSenha
            onVoltou: central.pagina = "wifi"
        }
        Rectangle {
            LuzDoCartao {}
            width: parent.width
            height: 36
            radius: Gurim.raio(10, width, height)
            color: Qt.alpha(central.cor, 0.1)
            border.width: campo.activeFocus ? 1 : 0
            border.color: central.destaque

            TextInput {
                id: campo
                objectName: "campoDaSenha"
                x: 12
                width: parent.width - 24
                height: parent.height
                verticalAlignment: TextInput.AlignVCenter
                echoMode: TextInput.Password
                color: central.cor
                font.family: inter.font.family
                font.pixelSize: 13
                clip: true
                Accessible.name: qsTr("Senha")
                onAccepted: conectar.clicado()
            }
            Escrito {
                x: 12
                height: parent.height
                visible: campo.text === ""
                text: qsTr("Senha")
                opacity: 0.4
                font.pixelSize: 13
            }
        }
        Item {
            width: parent.width
            height: 32

            Escrito {
                objectName: "estadoDaSenha"
                width: conectar.x - 10
                height: parent.height
                wrapMode: Text.WordWrap
                maximumLineCount: 2
                opacity: 0.7
                text: central.dados.connecting === central.redeDaSenha ? qsTr("Conectando…")
                    : central.dados.failedNetwork === central.redeDaSenha ? central.motivo(central.dados.failure)
                    : ""
            }
            Rectangle {
                id: conectar
                objectName: "conectar"
                signal clicado()
                anchors.right: parent.right
                width: 100
                height: 32
                radius: Gurim.raio(16, width, height)
                color: central.destaque
                opacity: campo.text !== "" ? 1 : 0.5

                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Conectar")
                Accessible.onPressAction: clicado()
                onClicado: if (campo.text !== "") central.dados.connectWithPassword(central.redeDaSenha, campo.text)

                Escrito {
                    anchors.centerIn: parent
                    text: qsTr("Conectar")
                    color: central.tinta
                    font.weight: Font.DemiBold
                }
                MouseArea {
                    anchors.fill: parent
                    onPressed: central.tocado()
                    onClicked: conectar.clicado()
                }
            }
        }
    }

    // O Bluetooth: os dispositivos pareados; o clique conecta ou desconecta.
    Column {
        id: bluetooth
        objectName: "paginaDeBluetooth"
        visible: central.pagina === "bluetooth"
        width: parent.width

        Cabecalho {
            titulo: "Bluetooth"
            comChave: central.dados.bluetoothAvailable
            ligada: central.dados.bluetoothPowered
            onVoltou: central.so === "bluetooth" ? central.voltou() : central.pagina = "inicio"
            onAlternada: central.dados.toggleBluetooth()
        }
        Repeater {
            model: central.dados.bluetoothPowered ? central.dados.devices.length : 0

            Rectangle {
                LuzDoCartao {}
                id: dispositivo
                required property int index
                readonly property var dado: central.dados.devices[index] ?? ({})

                objectName: "dispositivo" + index
                width: bluetooth.width
                height: central.alturaDaLinha
                radius: Gurim.raio(10, width, height)
                color: Qt.alpha(central.cor, sobODispositivo.hovered ? 0.08 : 0)

                Accessible.role: Accessible.Button
                Accessible.name: dispositivo.dado.name ?? ""
                Accessible.onPressAction: central.dados.toggleDevice(dispositivo.dado.address)

                HoverHandler {
                    id: sobODispositivo
                }
                MouseArea {
                    anchors.fill: parent
                    onPressed: central.tocado()
                    onClicked: central.dados.toggleDevice(dispositivo.dado.address)
                }
                Icone {
                    x: 10
                    anchors.verticalCenter: parent.verticalCenter
                    nome: "bluetooth"
                    cor: dispositivo.dado.connected ? central.destaque : central.cor
                    tamanho: 16
                }
                Escrito {
                    x: 36
                    width: parent.width - x - 96
                    height: parent.height
                    text: dispositivo.dado.name ?? ""
                    opacity: 0.95
                }
                // Fones e caixas conectados: o botão que desconecta (como o clique na linha).
                BotaoDaLinha {
                    objectName: "desconectarDispositivo"
                    visible: dispositivo.dado.audio === true && dispositivo.dado.connected === true
                        && dispositivo.dado.connecting !== true
                    anchors.right: parent.right
                    anchors.rightMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    texto: qsTr("Desconectar")
                    onClicado: central.dados.toggleDevice(dispositivo.dado.address)
                }
                Escrito {
                    objectName: "estadoDoDispositivo"
                    visible: !(dispositivo.dado.audio === true && dispositivo.dado.connected === true)
                        || dispositivo.dado.connecting === true
                    anchors.right: parent.right
                    anchors.rightMargin: 8
                    width: 88
                    height: parent.height
                    horizontalAlignment: Text.AlignRight
                    opacity: 0.5
                    text: dispositivo.dado.connecting === true ? qsTr("Conectando…")
                        : dispositivo.dado.connected === true ? qsTr("Conectado") : ""
                }
            }
        }
        Aviso {
            objectName: "avisoDoBluetooth"
            visible: text !== ""
            text: !central.dados.bluetoothAvailable ? qsTr("Sem adaptador de Bluetooth")
                : !central.dados.bluetoothPowered ? qsTr("O Bluetooth está desligado")
                : central.dados.devices.length === 0 ? qsTr("Nenhum dispositivo pareado") : ""
        }
    }

    // A vista das saídas ou a do mixer, aberta pelo bloco de som, com a seta de volta.
    Som {
        id: paginaDeSom
        objectName: "paginaDeSom"
        visible: central.pagina === "som"
        luz: central.luz
        width: parent.width
        dados: central.som
        cor: central.cor
        fundo: central.fundo
        destaque: central.destaque
        soAsVistas: true
        onTocado: central.tocado()
        onVoltou: central.pagina = "inicio"
    }
}
