// O cartão de uma linha do catálogo de opções: nome, a descrição (ou, esmaecida, o
// motivo) e o controle do tipo da linha. A chave fica ao lado do nome; escolhas,
// amostras e controles deslizantes ficam sob ele, como no mod (SettingHeight, 78827).
// Medidas da seção "Configurações" da especificação: espaço interno 12, raio 6.
// Lê e grava pelo catálogo, na hora; esmaecido, o clique pede o que a opção precisa.
import QtQuick
import "gurim.js" as Gurim

Rectangle {
    id: cartao

    required property var dados // uma linha de OptionsCatalog::rows
    required property QtObject catalogo
    // A ilha (IslandModel), para a prévia; sem ela, a prévia fica vazia.
    property QtObject ilha: null
    // Os perfis e o backup (Profiles), para o cartão de perfis e a linha do backup.
    property QtObject perfis: null
    // As telas e as ilhas nelas (Monitors), para o cartão da aba Monitores.
    property QtObject monitores: null

    signal pedeOQuePrecisa()
    // Um seletor (Dialogos.qml): "pasta", "imagem" ou "cor" (as duas últimas, de um ícone).
    signal pedeDialogo(string tipo, string icone)
    // As abas finais: os logs, e os botões e o passo do assistente.
    property QtObject registros: null
    property int passo: 0
    signal pedeAssistente(int botao)

    // A aba Ícones: a lista de pacotes e as grades de ícones têm controles próprios.
    readonly property bool pacotes: dados.id === "choice:IconPack"
    readonly property bool grade: dados.kind === "icons"
    // A prévia da ilha ocupa o cartão inteiro, sem nome.
    readonly property bool previa: dados.kind === "order"
    // Textos do mod que falam do Windows, trocados pelos da Ilha (catálogo: meta.notes). Os
    // curtos, que também aparecem nos motivos e na busca, são trocados no catálogo (kSwaps).
    readonly property var trocas: ({
        "choice:IconPack": {
            description: qsTr("O Fluent vem com a Ilha; Emoji usa os emojis do sistema. Os online (todos de uso livre: MIT, Apache 2.0 ou ISC) usam a internet uma vez, quando escolhidos: cerca de 150 imagens SVG pequenas são baixadas de cdn.jsdelivr.net (um pedido simples por arquivo, nada sobre você ou o seu computador é enviado), guardadas na pasta de dados da Ilha e nunca baixadas de novo. Um ícone que o pacote não tem fica o do Fluent. Sua pasta: uma imagem (PNG, SVG, ICO...) por ícone, com o nome dele")
        },
        // O texto do mod manda ver o painel do item e o README (79935); aqui as instruções vêm
        // inteiras, com o arquivo e a linha deste computador (mod: ClaudeUsageFile e ClaudeUsageLine,
        // 62941 e 62950; README, 892-905).
        "pref:AiClaude": {
            description: qsTr("O que o Claude Code no terminal passa para a linha de status dele. Para a ilha ter os limites, ponha esta linha no script da sua linha de status (o statusLine do Claude Code), depois da linha que lê a entrada com input=$(cat): %1 — ela guarda a entrada no arquivo %2, só seu; o painel do item copia a linha. A ilha nunca muda as configurações do Claude Code. O app de desktop do Claude não deixa os limites neste PC, então ele não aparece aqui")
                .arg(ilha !== null ? ilha.aiUsage.statusLine : "").arg(ilha !== null ? ilha.aiUsage.statusFile : "")
        },
        "choice:IconFolder": {
            description: qsTr("Salvar os ícones coloca na pasta uma imagem de cada ícone, com o nome dele (wifi.svg, battery-5.svg...): troque as que quiser e elas aparecem logo depois"),
            options: {2: qsTr("Salvar os ícones")}
        }
    })
    readonly property var troca: trocas[dados.id] || {}
    // A linha do backup: o nome dá lugar ao que o último exportar, importar ou redefinir
    // fez, e Redefinir pede o segundo clique com "Certeza?" (catálogo: choice:Backup).
    readonly property bool backup: dados.id === "choice:Backup" && perfis !== null
    // Cores próprias difíceis de ler (mod: CustomColorHardToRead, 2872): o nome vira o aviso
    // (79110), o ícone o de alerta (86713), os dois em laranja (86748), e o segmento da cor
    // ruim ganha um anel laranja (86989).
    readonly property bool cores: dados.id === "choice:Colors"
    readonly property bool textoRuim: cores && ilha !== null && ilha.look.customTextHardToRead
    readonly property bool iconesRuins: cores && ilha !== null && ilha.look.customIconsHardToRead
    readonly property bool dificil: textoRuim || iconesRuins
    readonly property color laranja: Gurim.legivel(Qt.rgba(1, 0.62, 0.04, 1))
    // O catálogo não traz o ícone desta linha; o do mod é 0xE790 (86719).
    readonly property string glifo: dificil ? "0xE7BA" : cores ? "0xE790" : dados.glyph || ""
    readonly property string nome: dificil ? qsTr("Difícil de ler: cores parecidas")
        : dados.id === "choice:IconFolder" && icones.folder !== "" ? icones.folder
        : backup && perfis.backupStatus !== "" ? perfis.backupStatus
        : dados.id === "logs:0" && registros && registros.status !== "" ? dados.name + " · " + registros.status
        : dados.id === "appPlaces:0" && catalogo ? (catalogo.revision, catalogo.appPlacesTitle())
        : dados.name
    readonly property var opcoes: (dados.options || []).map(
        o => backup && o.value === 2 && perfis.resetArmed ? Object.assign({}, o, {text: qsTr("Certeza?")})
            : troca.options && troca.options[o.value] ? Object.assign({}, o, {text: troca.options[o.value]})
            : (o.value === 1 && textoRuim) || (o.value === 2 && iconesRuins) ? Object.assign({}, o, {aviso: true}) : o)

    readonly property int espaco: 12
    // O ícone da opção fica antes do nome (mod: label(row, info.glyph...), 87440).
    readonly property int recuo: glifo.length > 0 ? 26 : 0
    readonly property var estado: { catalogo.revision; return catalogo.state(dados.id) }
    readonly property var valor: { catalogo.revision; return catalogo.value(dados.id) }
    readonly property bool esmaecida: estado.dimmed
    readonly property bool aoLado: dados.control === "toggle" || dados.control === "place"
        || (dados.control === "placeholder" && !grade) || dados.id === "logs:0" || dados.control === "about"
    readonly property string escolhida: {
        if (dados.control !== "swatches")
            return ""
        for (var i = 0; i < dados.options.length; i++)
            if (dados.options[i].value === valor)
                return " · " + dados.options[i].text
        return ""
    }

    objectName: "cartao:" + dados.id
    implicitHeight: previa ? controle.height
        : 2 * espaco + (aoLado ? Math.max(textos.height, controle.height) : textos.height + controle.height)
    height: implicitHeight
    radius: Gurim.raio(6, width, height)
    // Sobre o vidro desfocado da janela de Configurações, os cartões deixam o fundo aparecer;
    // a tinta vem do tema claro/escuro do sistema, como os demais painéis da Ilha.
    // vidro fino: o cartão é só um véu claro sobre a tinta da janela, com a borda de 1 px
    color: ilha !== null ? Qt.alpha(ilha.look.text, 0.045) : "#1B1B1B"
    border.color: ilha !== null ? Qt.alpha(ilha.look.text, 0.12) : Gurim.veu(0.06)
    border.width: 1

    // Esmaecida: o clique na linha mostra tudo de que ela precisa. O controle deslizante
    // continua se movendo, valendo para depois (mod, 45973); os demais não respondem.
    MouseArea {
        anchors.fill: parent
        enabled: cartao.esmaecida
        z: cartao.dados.control === "slider" ? 0 : 2
        onClicked: cartao.pedeOQuePrecisa()
    }

    Icone {
        objectName: "icone"
        visible: !cartao.previa
        x: cartao.espaco
        y: textos.y + 2
        tamanho: 16
        nome: cartao.glifo
        cor: cartao.dificil ? cartao.laranja : Gurim.tinta()
        opacity: cartao.esmaecida ? 0.6 : 1
    }

    Column {
        id: textos
        visible: !cartao.previa
        x: cartao.espaco + cartao.recuo
        y: cartao.aoLado ? Math.round((cartao.height - height) / 2) : cartao.espaco
        width: cartao.width - 2 * cartao.espaco - cartao.recuo
            - (cartao.aoLado ? controle.width + cartao.espaco : 0)
        spacing: 2

        Texto {
            objectName: "nome"
            width: parent.width
            wrapMode: Text.WordWrap
            elide: Text.ElideNone
            text: cartao.nome + cartao.escolhida
            color: cartao.dificil ? cartao.laranja : Gurim.tinta()
            opacity: cartao.esmaecida ? 0.6 : 1
        }
        Texto {
            objectName: "sobONome"
            width: parent.width
            wrapMode: Text.WordWrap
            elide: Text.ElideNone
            text: cartao.esmaecida ? cartao.estado.reason : cartao.troca.description || cartao.dados.description
            visible: text.length > 0
            color: cartao.dificil ? cartao.laranja : Gurim.veu(0.75)
            font.pixelSize: 12

            Accessible.role: Accessible.StaticText
            Accessible.name: text
        }
        // O que a fonte da opção não consegue ver (a opção segue ligável): o motivo fica à mostra.
        Texto {
            objectName: "aviso"
            width: parent.width
            wrapMode: Text.WordWrap
            elide: Text.ElideNone
            text: cartao.estado.note || ""
            visible: text.length > 0 && !cartao.esmaecida
            color: cartao.laranja
            font.pixelSize: 12

            Accessible.role: Accessible.StaticText
            Accessible.name: text
        }
        // As escolhas esmaecidas dentro de uma opção que vale (os idiomas sem tradução, o que ainda não existe).
        Texto {
            objectName: "escolhasEsmaecidas"
            width: parent.width
            wrapMode: Text.WordWrap
            elide: Text.ElideNone
            text: qsTr("As escolhas esmaecidas ainda não estão disponíveis")
            visible: !cartao.esmaecida && (cartao.opcoes || []).some(o => o.disabled)
            color: Gurim.veu(0.75)
            font.pixelSize: 12

            Accessible.role: Accessible.StaticText
            Accessible.name: text
        }
    }

    Loader {
        id: controle
        x: cartao.previa ? 0 : cartao.aoLado ? cartao.width - cartao.espaco - width : cartao.espaco
        y: cartao.previa ? 0 : cartao.aoLado ? Math.round((cartao.height - height) / 2) : cartao.espaco + textos.height
        opacity: cartao.esmaecida ? 0.6 : 1
        sourceComponent: cartao.previa ? previaDaIlha : cartao.pacotes ? listaDePacotes : cartao.grade ? gradeDeIcones
            : cartao.dados.control === "toggle" ? chave
            : cartao.dados.control === "slider" ? deslizante
            : cartao.dados.control === "swatches" ? amostras
            : cartao.dados.control === "place" ? gradeDePosicao
            : cartao.dados.control === "bannerPlace" ? telaDosAvisos
            : cartao.dados.control === "appPlaces" ? lugaresPorApp
            : cartao.dados.control === "lyricsApps" ? appsDasLetras
            : cartao.dados.control === "vizApps" ? appsDoVisualizador
            : cartao.dados.control === "profiles" ? perfisDoCartao
            : cartao.dados.control === "monitors" ? monitoresDoCartao
            : cartao.dados.control === "about" ? sobre
            : cartao.dados.id === "logs:0" ? botoesDosLogs
            : cartao.dados.control === "logs" ? textoDosLogs
            : cartao.dados.control === "setup" ? assistente
            : cartao.dados.control === "whatsNew" ? nada
            : cartao.dados.control === "shortcut" ? gravadorDeTeclas
            : cartao.dados.control === "placeholder" ? provisorio : segmentado
    }

    Component {
        id: chave
        Chave {
            objectName: "controle:" + cartao.dados.id
            nome: cartao.dados.name
            ligada: cartao.valor === true
            // Também pelo teclado: esmaecida, a chave mostra o que precisa em vez de ligar.
            onAlternada: cartao.esmaecida ? cartao.pedeOQuePrecisa()
                                          : cartao.catalogo.setValue(cartao.dados.id, !ligada)
        }
    }
    Component {
        id: segmentado
        Segmentado {
            objectName: "controle:" + cartao.dados.id
            width: cartao.width - 2 * cartao.espaco
            nome: cartao.dados.name
            opcoes: cartao.opcoes
            lista: cartao.dados.control === "list"
            valor: cartao.valor
            inerte: cartao.esmaecida
            onEscolhido: valor => cartao.catalogo.setValue(cartao.dados.id, valor)
        }
    }
    Component {
        id: amostras
        Amostras {
            objectName: "controle:" + cartao.dados.id
            width: cartao.width - 2 * cartao.espaco
            nome: cartao.dados.name
            opcoes: cartao.dados.options
            aparencia: cartao.ilha ? cartao.ilha.look : null
            valor: cartao.valor
            inerte: cartao.esmaecida
            onEscolhido: valor => cartao.catalogo.setValue(cartao.dados.id, valor)
        }
    }
    Component {
        id: deslizante
        Deslizante {
            objectName: "controle:" + cartao.dados.id
            width: cartao.width - 2 * cartao.espaco
            nome: cartao.dados.name
            minimo: cartao.dados.min
            maximo: cartao.dados.max
            passo: cartao.dados.step
            padrao: cartao.dados["default"]
            unidade: cartao.dados.unit
            decimos: cartao.dados.tenths
            valor: cartao.valor
            onMovido: valor => cartao.catalogo.setValue(cartao.dados.id, valor)
        }
    }
    Component {
        id: appsDasLetras
        AppsDasLetras {
            objectName: "controle:" + cartao.dados.id
            width: cartao.width - 2 * cartao.espaco
            catalogo: cartao.catalogo
            inerte: cartao.esmaecida
        }
    }
    Component {
        id: appsDoVisualizador
        AppsDoVisualizador {
            objectName: "controle:" + cartao.dados.id
            width: cartao.width - 2 * cartao.espaco
            catalogo: cartao.catalogo
            inerte: cartao.esmaecida
        }
    }
    Component {
        id: lugaresPorApp
        LugaresPorApp {
            objectName: "controle:" + cartao.dados.id
            width: cartao.width - 2 * cartao.espaco
            catalogo: cartao.catalogo
            inerte: cartao.esmaecida
        }
    }
    Component {
        id: telaDosAvisos
        TelaDosAvisos {
            objectName: "controle:" + cartao.dados.id
            nome: cartao.dados.name
            opcoes: cartao.dados.options
            valor: cartao.valor
            inerte: cartao.esmaecida
            onEscolhido: valor => cartao.catalogo.setValue(cartao.dados.id, valor)
        }
    }
    Component {
        id: perfisDoCartao
        PerfisDoCartao {
            objectName: "controle:" + cartao.dados.id
            width: cartao.width - 2 * cartao.espaco
            perfis: cartao.perfis
        }
    }
    Component {
        id: monitoresDoCartao
        MonitoresDoCartao {
            objectName: "controle:" + cartao.dados.id
            width: cartao.width - 2 * cartao.espaco
            monitores: cartao.monitores
            perfis: cartao.perfis
        }
    }
    Component {
        id: gradeDePosicao
        GradeDePosicao {
            objectName: "controle:" + cartao.dados.id
            nome: cartao.dados.name
            lugar: cartao.valor
            inerte: cartao.esmaecida
            onEscolhido: ponto => cartao.catalogo.setValue(cartao.dados.id, ponto)
        }
    }
    Component {
        id: listaDePacotes
        Item {
            objectName: "controle:" + cartao.dados.id
            width: cartao.width - 2 * cartao.espaco
            // 8 de respiro entre a descrição e a lista.
            height: lista.height + 8
            ListaDePacotes {
                id: lista
                y: 8
                width: parent.width
                inerte: cartao.esmaecida
                onPedePasta: cartao.pedeDialogo("pasta", "")
            }
        }
    }
    Component {
        id: gradeDeIcones
        Item {
            objectName: "controle:" + cartao.dados.id
            width: cartao.width - 2 * cartao.espaco
            height: celulas.height + 8
            GradeDeIcones {
                id: celulas
                y: 8
                width: parent.width
                grupo: cartao.dados.id.substring(6) // "icons:<grupo>"
                onPedeImagem: icone => cartao.pedeDialogo("imagem", icone)
                onPedeCor: icone => cartao.pedeDialogo("cor", icone)
            }
        }
    }
    Component {
        id: previaDaIlha
        Previa {
            objectName: "controle:" + cartao.dados.id
            width: cartao.width
            ilha: cartao.ilha
            catalogo: cartao.catalogo
        }
    }
    // Sobre: os sites abrem num clique (a primeira linha, a da versão, não tem link).
    Component {
        id: sobre
        Texto {
            objectName: "controle:" + cartao.dados.id
            visible: !!cartao.dados.url
            width: visible ? implicitWidth : 0
            text: qsTr("Abrir")
            color: Gurim.legivel(Gurim.destaque())
            Accessible.role: Accessible.Link
            Accessible.name: cartao.dados.name
            Accessible.onPressAction: cartao.pedeDialogo("link", cartao.dados.url)
            MouseArea {
                anchors.fill: parent
                onClicked: cartao.pedeDialogo("link", cartao.dados.url)
            }
        }
    }
    // Logs (mod: 89886): Copiar põe o texto na área de transferência; Salvar pede o arquivo.
    Component {
        id: botoesDosLogs
        Row {
            objectName: "controle:" + cartao.dados.id
            spacing: 8
            Botao {
                objectName: "logs:copiar"
                width: 100
                texto: qsTr("Copiar")
                onAcionado: if (cartao.registros) cartao.registros.copy()
            }
            Botao {
                objectName: "logs:salvar"
                width: 100
                texto: qsTr("Salvar")
                principal: true
                onAcionado: cartao.pedeDialogo("logs", "")
            }
        }
    }
    // O texto dos logs como está ao abrir a aba, para ler e selecionar.
    Component {
        id: textoDosLogs
        Flickable {
            width: cartao.width - 2 * cartao.espaco
            height: Math.min(contentHeight, 320)
            contentHeight: logs.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            TextEdit {
                id: logs
                objectName: "controle:" + cartao.dados.id
                width: parent.width
                readOnly: true
                selectByMouse: true
                wrapMode: TextEdit.WrapAnywhere
                text: cartao.registros ? cartao.registros.text() : ""
                color: Gurim.veu(0.75)
                font.family: "monospace"
                font.pixelSize: 11
            }
        }
    }
    // O assistente (mod: 85098-85127): Pular ou Cancelar, onde está, Voltar e o próximo.
    Component {
        id: assistente
        Item {
            objectName: "controle:" + cartao.dados.id
            width: cartao.width - 2 * cartao.espaco
            height: 12 + 32
            Botao {
                id: cancelar
                objectName: "assistente:cancelar"
                y: 12
                width: 100
                texto: cartao.passo === 0 ? qsTr("Pular") : qsTr("Cancelar")
                onAcionado: cartao.pedeAssistente(0)
            }
            Texto {
                objectName: "assistente:onde"
                x: cancelar.width + 8
                anchors.verticalCenter: cancelar.verticalCenter
                text: qsTr("%1 de %2").arg(cartao.passo + 1).arg(6)
                font.pixelSize: 12
                opacity: 0.75
            }
            Botao {
                objectName: "assistente:voltar"
                y: 12
                x: proximo.x - 8 - width
                width: 100
                visible: cartao.passo > 0
                texto: qsTr("Voltar")
                onAcionado: cartao.pedeAssistente(1)
            }
            Botao {
                id: proximo
                objectName: "assistente:proximo"
                y: 12
                x: parent.width - width
                width: 100
                principal: true
                texto: cartao.passo === 0 ? qsTr("Iniciar") : cartao.passo === 5 ? qsTr("Concluir") : qsTr("Avançar")
                onAcionado: cartao.pedeAssistente(2)
            }
        }
    }
    Component {
        id: nada
        Item {}
    }
    // As teclas de um atalho global (mod: SettingKind::Shortcut, 81447): clique, e a próxima combinação
    // com Meta, Ctrl ou Alt fica guardada. Esc desiste; Backspace ou Delete tiram as teclas.
    // shortcut: as combinações que já são atalhos globais do KWin não chegam aqui (ele as pega antes);
    // trocar se a ilha pedir o keyboard-shortcuts-inhibit do Wayland enquanto grava.
    Component {
        id: gravadorDeTeclas
        Rectangle {
            id: teclas
            objectName: "controle:" + cartao.dados.id
            readonly property string escritas: cartao.catalogo.keysText(cartao.valor || 0)
            width: Math.max(180, rotuloDasTeclas.implicitWidth + 28)
            height: 32
            radius: Gurim.raio(16, width, height)
            color: Gurim.veu(activeFocus ? 0.16 : 0.08)
            border.width: activeFocus ? 1 : 0
            border.color: Gurim.destaque()
            opacity: cartao.esmaecida ? 0.6 : 1
            activeFocusOnTab: !cartao.esmaecida

            Accessible.role: Accessible.Button
            Accessible.name: cartao.dados.name + ": " + rotuloDasTeclas.text
            Accessible.onPressAction: if (!cartao.esmaecida) forceActiveFocus()

            Texto {
                id: rotuloDasTeclas
                anchors.centerIn: parent
                text: teclas.activeFocus ? qsTr("Pressione as teclas…") : teclas.escritas || qsTr("Sem teclas")
                opacity: teclas.activeFocus || teclas.escritas === "" ? 0.6 : 1
            }
            MouseArea {
                anchors.fill: parent
                enabled: !cartao.esmaecida
                onClicked: teclas.activeFocus ? teclas.focus = false : teclas.forceActiveFocus()
            }
            Keys.onPressed: event => {
                event.accepted = true
                const semModificador = !(event.modifiers & (Qt.MetaModifier | Qt.ControlModifier | Qt.AltModifier | Qt.ShiftModifier))
                if (semModificador && event.key === Qt.Key_Escape) {
                    focus = false
                } else if (semModificador && (event.key === Qt.Key_Backspace || event.key === Qt.Key_Delete)) {
                    cartao.catalogo.setValue(cartao.dados.id, 0)
                    focus = false
                } else {
                    const combinacao = cartao.catalogo.keysOf(event.key, event.modifiers)
                    if (combinacao > 0) {
                        cartao.catalogo.setValue(cartao.dados.id, combinacao)
                        focus = false
                    }
                }
            }
        }
    }
    // Linhas de tipos especiais que outras tarefas constroem: só o nome, por enquanto.
    Component {
        id: provisorio
        Texto {
            objectName: "controle:" + cartao.dados.id
            text: qsTr("Em construção")
            font.pixelSize: 12
            opacity: 0.75
        }
    }

    // Depois de "Sim, mudar": desfaz o que mudou (mod: DrawNeeds, 86068).
    Texto {
        objectName: "restaurarOQueMudou"
        z: 3
        anchors.right: parent.right
        anchors.rightMargin: 10
        y: 2
        height: 22
        verticalAlignment: Text.AlignVCenter
        visible: cartao.catalogo.restoreOption === cartao.dados.id
        text: qsTr("Restaurar o que mudou")
        color: Gurim.legivel(Gurim.destaque())
        font.pixelSize: 12

        Accessible.role: Accessible.Button
        Accessible.name: text
        Accessible.onPressAction: cartao.catalogo.restoreNeeds()

        MouseArea {
            anchors.fill: parent
            onClicked: cartao.catalogo.restoreNeeds()
        }
    }
}
