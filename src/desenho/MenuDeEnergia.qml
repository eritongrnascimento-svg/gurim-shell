// O menu do botão de energia (mod: PowerPanel, 49284-49686): uma linha por ação ligada (suspender,
// hibernar, reiniciar, desligar, bloquear e sair), com o ícone e o nome; bloquear e sair ficam à
// parte, atrás de um traço, quando há linhas acima. Reiniciar, desligar e sair, com a pergunta
// ligada, abrem sob a linha a pergunta ("Reiniciar agora?"), o aviso e os botões "Cancelar" e o da
// ação; o espaço da pergunta abre e fecha com uma mola de 0,36 s e as linhas de baixo dão lugar, e
// o texto aparece em fade (Draw, 49639-49686). O que o sistema não faz fica esmaecido e sem clique.
// Medidas do mod (Layout, 49515-49558) a partir da margem de 6, que é a do painel aqui: 236 de
// largura no total, linhas de 36 e o traço com 9.
import QtQuick
import Ilha
import "gurim.js" as Gurim

Item {
    id: menu
    objectName: "painelDeEnergia"

    // PowerModel.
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

    readonly property int largura: 224 // 236 menos as duas margens de 6
    readonly property int linha: 36
    readonly property int traco: 9
    readonly property int icone: 36
    readonly property int margem: 10 // a de dentro da pergunta
    readonly property int botao: 28
    readonly property int vao: 8
    implicitWidth: largura
    implicitHeight: coluna.height

    // O que está sob o mouse acende e apaga com uma mola de 0,2 s (mod: Hover, 30896); é
    // decoração: das animações parciais em diante, na hora.
    property int luzesMexendo: 0
    readonly property bool animando: luzesMexendo > 0 || sala.moving
    property var luzes: []
    function avancar(segundos) {
        for (const luz of luzes)
            luz.advance(segundos)
        sala.advance(segundos)
    }
    component Luz: Mola {
        seconds: 0.2
        level: menu.nivel >= 1 ? 2 : 0
        readonly property bool mexendo: moving
        onMexendoChanged: menu.luzesMexendo += mexendo ? 1 : -1
        Component.onCompleted: menu.luzes.push(this)
        Component.onDestruction: {
            if (mexendo)
                menu.luzesMexendo--
            const i = menu.luzes.indexOf(this)
            if (i >= 0)
                menu.luzes.splice(i, 1)
        }
    }

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    // A pergunta: a linha que a mostra (continua enquanto fecha) e o quanto abriu (0 a 1, um pouco
    // mais com o quique; mod: m_confirmShown e m_confirmRoom, 49590-49596).
    property int mostrada: -1
    readonly property int perguntando: dados.confirm
    onPerguntandoChanged: {
        if (perguntando >= 0 && perguntando !== mostrada) {
            mostrada = perguntando
            sala.value = 0
        }
    }
    Mola {
        id: sala
        seconds: 0.36
        damping: bounceDamping
        level: menu.nivel
        target: menu.perguntando >= 0 ? 1 : 0
        // Fechada de vez, a pergunta some (mod: AnimateContents, 49392).
        onMovingChanged: if (!moving && menu.perguntando < 0)
            menu.mostrada = -1
    }
    readonly property real sobra: Math.max(0, Math.min(sala.value, 1.1))

    // O aviso em quantas linhas couber, sem cortar (mod: HintHeight, 49493).
    Text {
        id: medida
        visible: false
        width: menu.largura - 2 * menu.margem
        text: menu.dados.hint
        wrapMode: Text.Wrap
        font.family: inter.font.family
        font.pixelSize: 11
    }
    // 4 + a pergunta (19) + o aviso + 8 + os botões + a margem (mod: ConfirmHeight, 49507).
    readonly property real alturaDaPergunta: 4 + 19 + Math.ceil(medida.contentHeight) + 8 + botao + margem

    Column {
        id: coluna
        width: menu.largura

        Repeater {
            model: menu.dados.rows.length
            delegate: Item {
                id: item
                required property int index
                readonly property var dado: menu.dados.rows[index] || ({action: 0, name: "", icon: "more", allowed: false, separator: false})
                readonly property bool vale: dado.allowed
                readonly property bool perguntaAqui: menu.mostrada === dado.action
                width: menu.largura
                height: (dado.separator ? menu.traco : 0) + menu.linha + (perguntaAqui ? menu.alturaDaPergunta * menu.sobra : 0)
                objectName: "acao:" + dado.action
                Accessible.role: Accessible.Button
                Accessible.name: dado.name
                Accessible.onPressAction: if (vale) menu.dados.activate(dado.action)

                Luz {
                    id: luz
                    target: item.vale && sobreALinha.containsMouse ? 1 : 0
                }
                Luz {
                    id: luzDoCancelar
                    target: sobreOCancelar.containsMouse ? 1 : 0
                }
                Luz {
                    id: luzDoConfirmar
                    target: sobreOConfirmar.containsMouse ? 1 : 0
                }

                // O traço entre as ações do sistema e as da sessão (mod 49630-49637).
                Rectangle {
                    visible: item.dado.separator
                    x: 8
                    y: 4
                    width: menu.largura - 16
                    height: 1
                    color: menu.tom(0.10)
                }

                Rectangle {
                    LuzDoCartao {}
                    id: fundo
                    objectName: "linhaDeEnergia:" + item.dado.action
                    y: item.dado.separator ? menu.traco : 0
                    width: menu.largura
                    height: menu.linha
                    radius: Gurim.raio(9, width, height)
                    // 0,09 sob o mouse e 0,12 enquanto pergunta (mod 49616).
                    color: menu.tom(menu.perguntando === item.dado.action ? 0.12 : 0.09 * luz.value)
                    opacity: menu.perguntando === item.dado.action || luz.value > 0.01 ? 1 : 0
                }
                Icone {
                    x: Math.round((menu.icone - width) / 2)
                    y: fundo.y + Math.round((menu.linha - height) / 2)
                    nome: item.dado.icon
                    cor: menu.tom(item.vale ? 0.95 : 0.35)
                    tamanho: 15
                }
                Text {
                    objectName: "nomeDeEnergia:" + item.dado.action
                    x: menu.icone
                    y: fundo.y
                    width: menu.largura - menu.icone - 8
                    height: menu.linha
                    text: item.dado.name
                    color: menu.tom(item.vale ? 0.95 : 0.35)
                    font.family: inter.font.family
                    font.pixelSize: 13
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }
                MouseArea {
                    id: sobreALinha
                    y: fundo.y
                    width: menu.largura
                    height: menu.linha
                    hoverEnabled: true
                    onClicked: {
                        menu.tocado()
                        menu.dados.activate(item.dado.action)
                    }
                }

                // A pergunta, que aparece sob a linha enquanto o espaço abre e esconde o que passa
                // do espaço (mod 49639-49686).
                Item {
                    id: pergunta
                    objectName: "perguntaDeEnergia:" + item.dado.action
                    visible: item.perguntaAqui && height > 0.5
                    y: fundo.y + menu.linha
                    width: menu.largura
                    height: menu.alturaDaPergunta * menu.sobra
                    clip: true
                    opacity: Math.max(0, Math.min((menu.sobra - 0.25) / 0.6, 1))
                    Text {
                        objectName: "textoDaPerguntaDeEnergia:" + item.dado.action
                        x: menu.margem
                        y: 4
                        width: menu.largura - 2 * menu.margem
                        height: 18
                        // A pergunta que fecha continua a sua até sumir.
                        text: menu.dados.question !== "" ? menu.dados.question : lembrada
                        property string lembrada: ""
                        onTextChanged: t => { if (t !== "") lembrada = t }
                        color: menu.tom(0.95)
                        font.family: inter.font.family
                        font.pixelSize: 12 // 12,5 no mod; o Qt só aceita px inteiros
                        font.weight: Font.DemiBold
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideRight
                    }
                    Text {
                        objectName: "avisoDeEnergia:" + item.dado.action
                        x: menu.margem
                        y: 4 + 19
                        width: menu.largura - 2 * menu.margem
                        text: menu.dados.hint
                        wrapMode: Text.Wrap
                        color: menu.tom(0.55)
                        font.family: inter.font.family
                        font.pixelSize: 11
                    }
                    Rectangle {
                        LuzDoCartao {}
                        id: cancelar
                        objectName: "botaoCancelarEnergia:" + item.dado.action
                        x: menu.margem
                        y: menu.alturaDaPergunta - menu.margem - menu.botao
                        width: (menu.largura - 2 * menu.margem - menu.vao) / 2
                        height: menu.botao
                        radius: height / 2
                        color: menu.tom(0.13 + 0.07 * luzDoCancelar.value)
                        Accessible.role: Accessible.Button
                        Accessible.name: cancelarTexto.text
                        Accessible.onPressAction: menu.dados.cancel()
                        Text {
                            id: cancelarTexto
                            anchors.fill: parent
                            text: qsTr("Cancelar")
                            color: menu.tom(0.95)
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            font.family: inter.font.family
                            font.pixelSize: 12
                            font.weight: Font.DemiBold
                        }
                        MouseArea {
                            id: sobreOCancelar
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: {
                                menu.tocado()
                                menu.dados.cancel()
                            }
                        }
                    }
                    Rectangle {
                        LuzDoCartao {}
                        id: confirmar
                        objectName: "botaoConfirmarEnergia:" + item.dado.action
                        x: cancelar.x + cancelar.width + menu.vao
                        y: cancelar.y
                        width: cancelar.width
                        height: menu.botao
                        radius: height / 2
                        color: Qt.rgba(menu.destaque.r, menu.destaque.g, menu.destaque.b, 1 - 0.15 * luzDoConfirmar.value)
                        Accessible.role: Accessible.Button
                        Accessible.name: confirmarTexto.text
                        Accessible.onPressAction: menu.dados.confirmed()
                        Text {
                            id: confirmarTexto
                            objectName: "textoDoConfirmarEnergia:" + item.dado.action
                            anchors.fill: parent
                            text: menu.dados.confirmName !== "" ? menu.dados.confirmName : lembrado
                            property string lembrado: ""
                            onTextChanged: t => { if (t !== "") lembrado = t }
                            color: menu.tinta
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            font.family: inter.font.family
                            font.pixelSize: 12
                            font.weight: Font.DemiBold
                        }
                        MouseArea {
                            id: sobreOConfirmar
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: menu.dados.confirmed()
                        }
                    }
                }
            }
        }
    }

    // Esc fecha a pergunta primeiro, e Enter a confirma (mod: OnKey, 49364); as teclas chegam da
    // superfície (Keys.forwardTo), e sem pergunta o Esc fecha o menu.
    Keys.onPressed: event => {
        if (menu.dados.confirm < 0)
            return
        if (event.key === Qt.Key_Escape) {
            menu.dados.cancel()
            event.accepted = true
        } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
            menu.dados.confirmed()
            event.accepted = true
        }
    }
}
