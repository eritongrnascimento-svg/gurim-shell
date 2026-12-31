// Gurim OS: o menu aberto do estilo Painel, numa superfície do tamanho da tela por cima de tudo
// (como o menu da dock): o clique fora fecha, o Esc fecha, e com um menu aberto passar o mouse por
// outro título da faixa troca o menu. Visual "vidro fino" da Skill: tinta uniforme, borda de 1 px,
// canto de 4 px, o item marcado na cor de destaque e os atalhos em fonte mono.
import QtQuick
import Ilha
import "gurim.js" as Gurim

Item {
    id: raiz

    required property QtObject fonte      // GlobalMenu
    required property QtObject aparencia  // LookModel
    readonly property bool aberto: fonte.openKey !== ""
    // No vidro escuro, o tom escuro é intencional; no tema claro usamos a própria
    // superfície clara da ilha para não combinar texto escuro com fundo preto.
    readonly property bool temaClaro: 0.299 * aparencia.text.r + 0.587 * aparencia.text.g
                                      + 0.114 * aparencia.text.b < 0.5
    readonly property color tintaDoMenu: temaClaro ? aparencia.background : aparencia.panelTint

    focus: true
    Keys.onEscapePressed: fonte.close()
    Keys.onLeftPressed: trocar(-1)
    Keys.onRightPressed: trocar(1)

    FontLoader {
        id: inter
        source: "fontes/InterVariable.ttf"
    }
    readonly property string familia: inter.font.family

    // O título ao lado do aberto (setas do teclado).
    // O menu do logo (o do sistema) é separado do menu global: as setas não entram nem saem dele.
    function trocar(passo) {
        if (fonte.openKey === "gurim")
            return
        const t = fonte.titles.filter(x => x.key !== "gurim")
        for (let i = 0; i < t.length; ++i)
            if (t[i].key === fonte.openKey) {
                const j = (i + passo + t.length) % t.length
                fonte.open(t[j].key, t[j].x)
                return
            }
    }

    // As linhas de cada menu: o do Gurim, o do app e os do menu global.
    readonly property var linhasDoGurim: [
        {acao: "about", label: qsTr("Sobre este computador")},
        {separator: true},
        {acao: "settings", label: qsTr("Configurações do sistema…")},
        {acao: "store", label: qsTr("Gurim Store")},
        {acao: "update", label: qsTr("Gurim Update")},
        {separator: true},
        {acao: "forcequit", label: qsTr("Forçar encerramento…"), shortcut: "Ctrl+Alt+Esc"},
        {separator: true},
        {acao: "suspend", label: qsTr("Suspender")},
        {acao: "restart", label: qsTr("Reiniciar…")},
        {acao: "shutdown", label: qsTr("Desligar…")},
        {separator: true},
        {acao: "lock", label: qsTr("Bloquear a tela"), shortcut: "Meta+L"},
        {acao: "logout", label: qsTr("Encerrar a sessão…")}
    ]
    readonly property var linhasDoApp: [
        {janela: "minimize", label: qsTr("Minimizar")},
        {janela: "maximize", label: qsTr("Maximizar")},
        {separator: true},
        {janela: "close", label: qsTr("Fechar a janela"), shortcut: "Alt+F4"}
    ]
    function linhasDe(chave) {
        if (chave === "gurim")
            return linhasDoGurim
        if (chave === "app")
            return linhasDoApp
        // O "»": os menus que não couberam na faixa, cada um como um submenu.
        if (chave === "mais")
            return fonte.menus.filter(m => !fonte.titles.some(t => t.key === String(m.id)))
        for (const m of fonte.menus)
            if (String(m.id) === chave)
                return m.children
        return []
    }
    function acionar(linha) {
        if (linha.acao)
            fonte.systemAction(linha.acao)
        else if (linha.janela)
            fonte.windowAction(linha.janela)
        else if (linha.id !== undefined)
            fonte.activate(linha.id)
    }

    // Fora do menu: o clique fecha; na faixa, o mouse troca de título.
    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        onPressed: mouse => {
            // Com o menu do logo aberto, um clique em qualquer lugar só o fecha: nunca abre o menu da
            // janela nem o menu global no lugar dele (e o contrário também).
            if (mouse.y < raiz.fonte.barHeight && raiz.fonte.openKey !== "gurim") {
                for (const t of raiz.fonte.titles)
                    if (t.key !== "gurim" && mouse.x >= t.x && mouse.x < t.x + t.width) {
                        raiz.fonte.open(t.key === raiz.fonte.openKey ? "" : t.key, t.x)
                        return
                    }
            }
            raiz.fonte.close()
        }
        // Passar o mouse troca só entre os menus do app; o do logo fica de fora (o caminho do logo até o
        // menu dele passa por cima do nome do app, e trocava para o menu da janela).
        onPositionChanged: mouse => {
            if (mouse.y >= raiz.fonte.barHeight || raiz.fonte.openKey === "gurim")
                return
            for (const t of raiz.fonte.titles)
                if (t.key !== "gurim" && mouse.x >= t.x && mouse.x < t.x + t.width && t.key !== raiz.fonte.openKey)
                    raiz.fonte.open(t.key, t.x)
        }
    }

    // A animação é a dos painéis da ilha (Painel.qml, as mesmas molas): a forma sai de trás do título
    // clicado na barra, abre para os lados logo e desce um instante depois; o conteúdo aparece quando
    // ela já desceu; ao fechar, sobe e, sumido o conteúdo, volta para o título. Trocar de título com
    // um menu aberto não anima de novo, como no macOS. A forma é cortada na borda de baixo da barra:
    // sai de trás dela.
    property int nivel: 0 // molas::Level (aba Animações da ilha)
    // O título do menu à mostra: fica enquanto o menu fecha (a fonte já não tem nenhum aberto).
    property string chave: ""
    Component.onCompleted: chave = fonte.openKey // ela nasce no primeiro clique, já com um menu aberto
    Connections {
        target: raiz.fonte
        function onOpenKeyChanged() {
            if (raiz.fonte.openKey !== "")
                raiz.chave = raiz.fonte.openKey
        }
    }
    readonly property bool aMostra: aberto || lados.moving || baixo.moving
    readonly property bool emMovimento: lados.moving || baixo.moving
    // O bloco do título na barra, de onde a forma sai.
    readonly property rect origem: {
        const b = fonte.barHeight
        for (const t of fonte.titles)
            if (t.key === chave)
                return Qt.rect(t.x, 3, t.width, Math.max(1, b - 6))
        return Qt.rect(fonte.openX, 3, 32, Math.max(1, b - 6))
    }
    readonly property rect alvo: principal.item
        ? Qt.rect(Math.max(4, Math.min(fonte.openX, width - principal.item.width - 4)), fonte.barHeight + 2,
                  principal.item.width, principal.item.height)
        : origem
    Mola {
        id: lados
        target: raiz.aberto ? 1 : 0
        seconds: raiz.aberto ? panelWidthSeconds * 0.9 : panelCloseSeconds
        level: raiz.nivel
    }
    Mola {
        id: baixo
        target: raiz.aberto ? 1 : 0
        seconds: raiz.aberto ? panelHeightSeconds * 0.9 : panelCloseSeconds
        level: raiz.nivel
    }
    property real espera: 0
    onAbertoChanged: {
        if (aberto && nivel < 2 && lados.value <= 0.01 && baixo.value <= 0.01)
            espera = baixo.panelHeightDelay
    }
    function avancar(segundos) {
        if (aberto) {
            lados.advance(segundos)
            const depois = segundos - espera
            espera = Math.max(0, -depois)
            if (depois > 0)
                baixo.advance(depois)
        } else {
            baixo.advance(segundos)
            if (baixo.value <= baixo.panelContentsFrom)
                lados.advance(segundos)
        }
    }
    FrameAnimation {
        running: raiz.aberto || raiz.emMovimento
        onTriggered: raiz.avancar(Math.min(frameTime, 1 / 30))
    }

    Item {
        id: recorte
        objectName: "recorteDoMenuGlobal"
        y: raiz.fonte.barHeight
        width: raiz.width
        height: Math.max(0, raiz.height - y)
        clip: true

        Rectangle {
            id: forma
            objectName: "formaDoMenuGlobal"
            readonly property real tx: Math.max(-0.05, Math.min(lados.value, 1.08))
            readonly property real ty: Math.max(-0.05, Math.min(baixo.value, 1.08))
            readonly property real descida: Math.max(0, Math.min(ty, 1))
            // Nas coordenadas da janela; o recorte começa na borda da barra.
            readonly property real xNaTela: raiz.origem.x + (raiz.alvo.x - raiz.origem.x) * tx
            readonly property real yNaTela: raiz.origem.y + (raiz.alvo.y - raiz.origem.y) * ty
            visible: raiz.aMostra && raiz.chave !== ""
            x: xNaTela
            y: yNaTela - recorte.y
            width: raiz.origem.width + (raiz.alvo.width - raiz.origem.width) * tx
            height: raiz.origem.height + (raiz.alvo.height - raiz.origem.height) * ty
            radius: Gurim.raio(4, width, height)
            color: Qt.alpha(raiz.tintaDoMenu, 0.96)
            border.width: 1
            border.color: Qt.alpha(raiz.aparencia.text, 0.12)
            // Corta o conteúdo só enquanto anima: parado, o submenu abre ao lado, além da forma.
            clip: raiz.emMovimento || !raiz.aberto

            Loader {
                id: principal
                active: raiz.chave !== "" && raiz.aMostra
                x: raiz.alvo.x - forma.xNaTela
                y: raiz.alvo.y - forma.yNaTela
                opacity: Math.max(0, Math.min((forma.descida - baixo.panelContentsFrom) / (1 - baixo.panelContentsFrom), 1))
                enabled: raiz.aberto
                // `menuAberto`, não `raiz`: dentro do painel, `raiz` é a propriedade dele mesmo (e a ligação
                // ficava nula, num laço: o menu não abria).
                sourceComponent: PainelDoMenuGlobal {
                    raiz: principal.menuAberto
                    fundoProprio: false // o fundo é a forma que anima
                    linhas: principal.menuAberto.linhasDe(principal.menuAberto.chave)
                }
                readonly property Item menuAberto: raiz
            }
        }
    }
}
