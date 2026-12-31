// O painel da lixeira (mod: RecycleBinPanel, 62549-62855): o ícone, o título, o que ela tem (ou
// "Esvaziando…", "Não deu para esvaziar", "✓ Esvaziada") e os botões "Abrir" e "Esvaziar". O
// ícone balança enquanto esvazia e dá um pulo ao acabar; sob o texto corre uma listra; o botão de
// esvaziar fica vermelho e pergunta de novo no primeiro clique. Medidas do mod (Layout, 62810-
// 62827) a partir da margem de 14, que é a do painel aqui: 300 de largura no total.
import QtQuick
import Ilha
import "gurim.js" as Gurim

Item {
    id: lixeira
    objectName: "painelDaLixeira"

    // RecycleBinModel.
    required property QtObject dados
    property color cor: "white"
    property color destaque: "#0A85FF"
    // O nível das animações (molas::Level).
    property int nivel: 0
    signal tocado()

    // Gurim OS: textos secundários nunca abaixo de 0,75, para ler com nitidez.
    function tom(a) { return Qt.rgba(cor.r, cor.g, cor.b, a >= 0.4 ? Math.max(a, 0.75) : a) }

    // O tempo do painel, que anda com os quadros: o balanço, a listra e o pulo (mod: NowSeconds).
    property real relogio: 0
    property real inicioDoEsvaziar: 0
    property real fimDoEsvaziar: -10
    readonly property real duracaoDoPulo: nivel >= 2 ? 0.001 : 0.6 // mod: AnimationSeconds(0.6), 62611
    readonly property real pulo: (relogio - fimDoEsvaziar) / duracaoDoPulo
    readonly property bool pulando: !dados.emptying && pulo >= 0 && pulo < 1

    // O que está sob o mouse acende e apaga com uma mola de 0,2 s (mod: Hover, 30896); é
    // decoração: das animações parciais em diante, na hora.
    property int luzesMexendo: 0
    readonly property bool animando: luzesMexendo > 0 || dados.emptying || pulando
    function avancar(segundos) {
        relogio += segundos
        for (const luz of [luzDoAbrir, luzDoEsvaziar, luzDoPerigo])
            luz.advance(segundos)
    }
    component Luz: Mola {
        seconds: 0.2
        level: lixeira.nivel >= 1 ? 2 : 0
        readonly property bool mexendo: moving
        onMexendoChanged: lixeira.luzesMexendo += mexendo ? 1 : -1
        Component.onDestruction: if (mexendo) lixeira.luzesMexendo--
    }
    Connections {
        target: lixeira.dados
        function onEmptyRequested() { lixeira.inicioDoEsvaziar = lixeira.relogio }
        function onEmptiedOk() { lixeira.fimDoEsvaziar = lixeira.relogio }
    }

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }

    readonly property int largura: 272
    readonly property int icone: 40
    readonly property int altura: 28
    readonly property int vao: 8
    readonly property int topoDosBotoes: icone + 10
    implicitWidth: largura
    implicitHeight: topoDosBotoes + altura

    // O ícone: balança enquanto esvazia (8 graus, 14 rad/s: 62614) e pula uma vez ao acabar
    // (62619).
    Item {
        id: lata
        width: lixeira.icone
        height: lixeira.icone
        rotation: lixeira.dados.emptying && lixeira.nivel < 2 ? 8 * Math.sin((lixeira.relogio - lixeira.inicioDoEsvaziar) * 14) : 0
        scale: lixeira.pulando ? 1 + 0.22 * Math.sin(lixeira.pulo * Math.PI) * (1 - lixeira.pulo) : 1
        Icone {
            anchors.centerIn: parent
            nome: "recycle-bin"
            cor: lixeira.tom(0.95)
            tamanho: 20
        }
    }

    Text {
        id: titulo
        x: lixeira.icone + lixeira.vao
        width: lixeira.largura - x
        height: 20
        text: qsTr("Lixeira")
        color: lixeira.tom(0.95)
        font.family: inter.font.family
        font.pixelSize: 13
        font.weight: Font.DemiBold
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    // O que ela tem, em vermelho quando não deu para esvaziar (mod 62640).
    Text {
        id: linha
        objectName: "linhaDaLixeira"
        x: titulo.x
        y: titulo.height
        width: titulo.width
        height: lixeira.icone - titulo.height
        text: lixeira.dados.text
        color: lixeira.dados.failed ? Gurim.legivel(Qt.rgba(1, 0.45, 0.3, 1)) : lixeira.tom(0.6)
        font.family: inter.font.family
        font.pixelSize: 12 // 11,5 no mod; o Qt só aceita px inteiros
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    // Esvaziando: uma listra curta indo e vindo sob o texto (mod 62645-62664).
    Item {
        id: trilha
        objectName: "listraDaLixeira"
        visible: lixeira.dados.emptying
        x: linha.x
        y: lixeira.icone - 3
        width: linha.width - 8
        height: 3
        Rectangle {
            LuzDoCartao {}
            anchors.fill: parent
            radius: height / 2
            color: lixeira.tom(0.12)
        }
        Rectangle {
            width: parent.width * 0.3
            height: parent.height
            radius: height / 2
            color: lixeira.destaque
            x: (parent.width - width) * (0.5 - 0.5 * Math.cos((lixeira.relogio - lixeira.inicioDoEsvaziar) * 3.2))
        }
    }

    component Botao: Rectangle {
        LuzDoCartao {}
        id: botao
        required property string rotulo
        property string pergunta: ""
        property real perigo: 0
        property bool ativo: true
        property alias luz: luzDoBotao
        signal clicado()
        y: lixeira.topoDosBotoes
        width: (lixeira.largura - lixeira.vao) / 2
        height: lixeira.altura
        radius: height / 2
        // O preenchimento do mod (Fg 0,1 + 0,08 pelo mouse, metade se desligado) e, ao perguntar,
        // o vermelho por cima (62671-62677).
        color: lixeira.tom((0.1 + 0.08 * luzDoBotao.value) * (ativo ? 1 : 0.5))
        Luz {
            id: luzDoBotao
            target: ativo && sobreOBotao.containsMouse ? 1 : 0
        }
        Rectangle {
            LuzDoCartao {}
            anchors.fill: parent
            radius: parent.radius
            color: Qt.rgba(0.9, 0.25, 0.2, (0.85 + 0.15 * luzDoBotao.value) * botao.perigo)
            visible: botao.perigo > 0.01
        }
        Accessible.role: Accessible.Button
        Accessible.name: botao.pergunta !== "" && botao.perigo > 0.5 ? botao.pergunta : botao.rotulo
        Accessible.onPressAction: if (botao.ativo) botao.clicado()
        Text {
            anchors.fill: parent
            text: botao.rotulo
            color: lixeira.tom((botao.ativo ? 0.9 : 0.4) * (1 - botao.perigo))
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.family: inter.font.family
            font.pixelSize: 11
        }
        Text {
            anchors.fill: parent
            visible: botao.pergunta !== "" && botao.perigo > 0.01
            text: botao.pergunta
            color: Qt.rgba(1, 1, 1, botao.perigo)
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.family: inter.font.family
            font.pixelSize: 11
        }
        MouseArea {
            id: sobreOBotao
            anchors.fill: parent
            hoverEnabled: true
            onClicked: {
                lixeira.tocado()
                if (botao.ativo)
                    botao.clicado()
            }
        }
    }

    // "Abrir": o gerenciador de arquivos na lixeira (mod 62687, 62721).
    Botao {
        id: abrir
        objectName: "botaoAbrirLixeira"
        rotulo: qsTr("Abrir")
        onClicado: lixeira.dados.open()
    }
    property alias luzDoAbrir: abrir.luz

    // "Esvaziar": o primeiro clique pergunta, o segundo esvazia (mod 62691, 62726-62739).
    Botao {
        id: esvaziar
        objectName: "botaoEsvaziarLixeira"
        x: abrir.width + lixeira.vao
        rotulo: qsTr("Esvaziar")
        pergunta: qsTr("Esvaziar? Clique de novo")
        ativo: lixeira.dados.canEmpty
        perigo: luzDoPerigo.value
        onClicado: lixeira.dados.emptyClicked()
    }
    property alias luzDoEsvaziar: esvaziar.luz
    // O vermelho vem e vai com uma mola (mod: Hover(HoverKey(6501, 0), m_asking), 62693).
    Luz {
        id: luzDoPerigo
        target: lixeira.dados.asking ? 1 : 0
    }
}
