// Ilha: conta à Ilha, por D-Bus, o estado das janelas (decisão 0002).
//
// Quem carrega este script é a própria Ilha, ao iniciar (src/fontes/kwin_window_state.h).
// A cada mudança ele chama io.github.ilha /Janelas io.github.ilha.Janelas.Informar com um
// texto JSON:
//   v        1, a versão deste formato
//   windows  janelas comuns, à mostra na área de trabalho atual: {x, y, w, h, max, full, pid, id, title}
//            id: o internalId da janela, o que os pedidos da Ilha (abaixo) usam para achá-la
//   screens  monitores, com a área que os painéis deixam livre: {name, x, y, w, h, ax, ay, aw, ah}
//   mouse    o nome do monitor com o mouse; vazio sem workspace.cursorPos
//   active   a janela ativa: {app, title, x, y, w, h, max, full, pid, normal, desk}, ou null;
//            normal: janela comum de aplicativo, desk: a área de trabalho
//   mosaic   o mosaico do KWin em cada monitor (issue 86; mod: KomorebiState, 64612), só quando o
//            KWin o oferece: {name, x, y, w, h, desktop, desktops, layout, monocle}
//            desktop: o id da área de trabalho mostrada; desktops: todas, {id, name, windows} (windows:
//            há janela dela neste monitor; mod: KomorebiWorkspace, 64584); layout: o nome do layout
//            que os blocos formam, na lista do mod (kKomorebiLayouts, 64743: Columns, Rows, Grid,
//            BSP, VerticalStack, HorizontalStack, UltrawideVerticalStack, RightMainVerticalStack),
//            Custom para outros, "" sem bloco nenhum (o mosaico desligado); monocle: uma janela
//            deste monitor está tomando-o todo (toggle-monocle); saved: a forma que o monitor tinha
//            antes de desligar o mosaico, monoId: o id da janela do monocle (a Ilha os guarda e os
//            devolve em `restore` quando o script recarrega)
//   boot     true só no primeiro relato de cada carga do script
//
// Pedidos da Ilha ao script (decisão 0005): o script pergunta io.github.ilha.Janelas.Pedir e a
// Ilha só responde quando tem um pedido (ou, sem nenhum, um "[]" de tempos em tempos); o script
// executa e pergunta de novo. A resposta é um texto JSON: uma lista de {op, ...}. Cada `op` é
// uma entrada de `operacoes` mais abaixo; uma que o script não conhece é ignorada, e uma que
// falha não para o laço.
//   activate  {id}  traz a janela de internalId `id` para a frente (restaura se minimizada)
//   mosaicLayout  {screen, layout}  monta no monitor `screen` os blocos do layout (nome da lista do
//                 mod; mod: workspace-layout, 64939)
//   mosaicTiling  {screen, on}  liga ou desliga o mosaico do monitor: desligado, tira os blocos
//                 (lembrando o layout), ligado, põe o lembrado ou Columns (mod: workspace-tiling)
//   mosaicAll     {on}  o mesmo em todos os monitores (os botões iniciar, parar e recarregar do mod,
//                 40751)
//   restore   {saved, mono}  devolve o que o script guardava (a forma de cada monitor e o monocle)
//   monocle   {screen}  a janela em foco do monitor toma-o todo, ou volta (mod: toggle-monocle)
// As da própria Ilha vão também: ela as reconhece pelo pid (o script não o sabe, e o nome
// muda numa cópia renomeada).
// Coordenadas globais do compositor, em pixels lógicos.
//
// Do KWin são usados (confira aqui se um Plasma novo quebrar o script):
//   workspace: windowList(), activeWindow, currentDesktop, currentDesktopForScreen(tela) (se houver), desktops, screens, clientArea(), cursorPos,
//              windowAdded, windowRemoved, windowActivated, currentDesktopChanged, screensChanged, desktopsChanged,
//              cursorPosChanged, activeWindow (escrita: ativar uma janela),
//              rootTile(tela, área) (Plasma 6.8; antes, tilingForScreen(tela).rootTile)
//   desktop:   id, name
//   bloco (Tile): tiles, layoutDirection (1 horizontal, 2 vertical; Tile::LayoutDirection),
//              split(direção), remove(), childTilesChanged (o nome dele no KWin 6.8; tilesChanged, se um outro
//              o tiver), layoutDirectionChanged, layoutModified, windowAdded, windowRemoved
//   tela:      name, geometry
//   janela:    internalId, normalWindow, desktopWindow, dock, skipTaskbar, demandsAttention, minimized, hidden, resourceClass,
//              desktopFileName, caption, pid,
//              frameGeometry, fullScreen, maximizeMode, desktops, onAllDesktops,
//              frameGeometryChanged, fullScreenChanged, maximizedChanged, minimizedChanged,
//              desktopsChanged, captionChanged, demandsAttentionChanged, skipTaskbarChanged;
//              minimized (escrita: restaurar e minimizar), setMaximize(), closeWindow()
//   KWin.MaximizeArea e callDBus()

var SERVICO = "io.github.ilha";
var CAMINHO = "/Janelas";
var INTERFACE = "io.github.ilha.Janelas";
var MAXIMIZADA = 3; // KWin::MaximizeFull

var ultimoRelato = "";

function retangulo(g) {
    return {x: Math.round(g.x), y: Math.round(g.y), w: Math.round(g.width), h: Math.round(g.height)};
}

function naAreaDeTrabalhoAtual(janela) {
    var areas = janela.desktops || [];
    // No Wayland, lista vazia: em todas as áreas de trabalho.
    if (janela.onAllDesktops || areas.length === 0)
        return true;
    for (var i = 0; i < areas.length; i++) {
        if (areas[i].id === workspace.currentDesktop.id)
            return true;
    }
    return false;
}

function conta(janela) {
    return janela.normalWindow && !janela.minimized && !janela.hidden && naAreaDeTrabalhoAtual(janela);
}

function maximizada(janela) {
    if (janela.maximizeMode !== undefined)
        return janela.maximizeMode === MAXIMIZADA;
    // Sem a propriedade: ocupa a área de maximizar inteira.
    var area = workspace.clientArea(KWin.MaximizeArea, janela);
    var g = janela.frameGeometry;
    return g.x === area.x && g.y === area.y && g.width === area.width && g.height === area.height;
}

function descreve(janela) {
    var d = retangulo(janela.frameGeometry);
    d.max = maximizada(janela);
    d.full = janela.fullScreen === true;
    d.pid = janela.pid || 0;
    d.id = String(janela.internalId || "");
    d.title = String(janela.caption || "");
    return d;
}

// Só o nome da tela com o mouse vai no relato: andar dentro dela não chama a Ilha.
function telaDoMouse() {
    var p = workspace.cursorPos;
    if (!p)
        return "";
    var nome = "";
    workspace.screens.forEach(function (tela) {
        var g = tela.geometry;
        if (p.x >= g.x && p.x < g.x + g.width && p.y >= g.y && p.y < g.y + g.height)
            nome = String(tela.name || "");
    });
    return nome;
}

var ultimoMouse = "";

// O mosaico do KWin (issue 86): os blocos de cada monitor, no lugar do estado do komorebi.

var HORIZONTAL = 1; // Tile::LayoutDirection: Floating 0, Horizontal 1, Vertical 2
var VERTICAL = 2;

// Os layouts que a Ilha monta, na lista do mod (kKomorebiLayouts, 64743; o Scrolling não tem
// equivalente: os blocos do KWin não rolam). Cada molde é [direção, filhos...], 1 um bloco, um
// vetor outro layout dentro; o desenho de cada um é o do ícone do mod (DrawKomorebiIcon, 64868).
var MOLDES = {
    Columns: ["H", 1, 1, 1],
    Rows: ["V", 1, 1, 1],
    Grid: ["V", ["H", 1, 1], ["H", 1, 1]],
    BSP: ["H", 1, ["V", 1, ["H", 1, 1]]],
    VerticalStack: ["H", 1, ["V", 1, 1]],
    HorizontalStack: ["V", 1, ["H", 1, 1]],
    UltrawideVerticalStack: ["H", 1, 1, ["V", 1, 1]],
    RightMainVerticalStack: ["H", ["V", 1, 1], 1]
};

// A forma dos blocos que cada monitor tinha antes de o mosaico ser desligado (para ligar de volta), a
// de um layout ou a que o usuário desenhou (sem os tamanhos, que o KWin não deixa lembrar daqui).
var guardado = {};
// O id da janela que um monocle tomou em cada monitor.
var monocleDe = {};
var jaInformou = false;
// Os blocos cujos sinais já ouvimos.
// shortcut: não esquece os blocos desfeitos; são poucos, e a lista só cresce com o uso do editor.
var ouvidos = [];

function raizDoMosaico(tela) {
    // O KWin 6.8 pede a área de trabalho também (sem ela: "Insufficient arguments"; conferido no Plasma real).
    if (workspace.rootTile)
        return workspace.rootTile(tela, areaDoMonitor(tela));
    if (workspace.tilingForScreen) {
        var gerente = workspace.tilingForScreen(tela);
        return gerente ? gerente.rootTile : null;
    }
    return null;
}

// A forma dos blocos: 1 um bloco, ou [direção, formas dos filhos...].
function forma(bloco) {
    var filhos = bloco.tiles || [];
    if (filhos.length === 0)
        return 1;
    var f = [bloco.layoutDirection === HORIZONTAL ? "H" : bloco.layoutDirection === VERTICAL ? "V" : "?"];
    for (var i = 0; i < filhos.length; i++)
        f.push(forma(filhos[i]));
    return f;
}

function ehPilha(f, direcao) {
    return Array.isArray(f) && f[0] === direcao && f.length >= 3 && f.slice(1).every(function (x) { return x === 1; });
}

// Alternando as direções, com dois filhos em cada divisão (a árvore do BSP), e quantos níveis.
function niveisDoBsp(f, direcao) {
    if (f === 1)
        return 0;
    if (f.length !== 3 || f[0] === "?" || f[0] === direcao)
        return -1;
    var a = niveisDoBsp(f[1], f[0]), b = niveisDoBsp(f[2], f[0]);
    return a < 0 || b < 0 ? -1 : 1 + Math.max(a, b);
}

// O nome do layout (mod: o "Default" do estado, 64697) a partir da forma; "" sem blocos.
function nomeDoLayout(f) {
    if (f === 1)
        return "";
    var d = f[0], filhos = f.slice(1);
    if (filhos.every(function (x) { return x === 1; }))
        return d === "H" ? "Columns" : d === "V" ? "Rows" : "Custom";
    var outra = d === "H" ? "V" : "H";
    if (d !== "?" && filhos.length >= 2 && filhos.every(function (x) { return ehPilha(x, outra) && x.length === filhos[0].length; }))
        return "Grid";
    if (d === "H" && f.length === 3 && filhos[0] === 1 && ehPilha(filhos[1], "V"))
        return "VerticalStack";
    if (d === "V" && f.length === 3 && filhos[0] === 1 && ehPilha(filhos[1], "H"))
        return "HorizontalStack";
    if (d === "H" && f.length === 4 && filhos[0] === 1 && filhos[1] === 1 && ehPilha(filhos[2], "V"))
        return "UltrawideVerticalStack";
    if (d === "H" && f.length === 3 && ehPilha(filhos[0], "V") && filhos[1] === 1)
        return "RightMainVerticalStack";
    if (niveisDoBsp(f, "") >= 3)
        return "BSP";
    return "Custom";
}

function limparBlocos(raiz) {
    // Cada bloco que sai deixa o outro no lugar dele: o laço termina quando a raiz fica só.
    for (var i = 0; i < 64 && raiz.tiles && raiz.tiles.length > 0; i++)
        raiz.tiles[0].remove();
}

// Divide o bloco `bloco` (sem filhos) como o molde diz.
function montar(bloco, molde) {
    var direcao = molde[0] === "H" ? HORIZONTAL : VERTICAL;
    bloco.split(direcao);
    // Dividir o último filho na direção da raiz põe mais um ao lado dele.
    for (var i = 3; i < molde.length; i++)
        bloco.tiles[bloco.tiles.length - 1].split(direcao);
    for (var j = 1; j < molde.length; j++) {
        if (molde[j] !== 1)
            montar(bloco.tiles[j - 1], molde[j]);
    }
}

function telaPeloNome(nome) {
    var achada = null;
    workspace.screens.forEach(function (tela) {
        if (String(tela.name || "") === String(nome))
            achada = tela;
    });
    return achada;
}

function montaForma(tela, molde) {
    var raiz = raizDoMosaico(tela);
    if (!raiz)
        return;
    limparBlocos(raiz);
    montar(raiz, molde);
    guardado[String(tela.name || "")] = molde;
}

function monta(tela, layout) {
    if (MOLDES.hasOwnProperty(layout))
        montaForma(tela, MOLDES[layout]);
}

function ligaOuDesliga(tela, ligado) {
    var raiz = raizDoMosaico(tela);
    if (!raiz)
        return;
    var nome = String(tela.name || "");
    var atual = forma(raiz);
    if (ligado && atual === 1)
        montaForma(tela, guardado[nome] || MOLDES.Columns);
    else if (!ligado && atual !== 1) {
        // Uma direção que o script não entende ("?") não se monta de volta: fica o último guardado.
        if (JSON.stringify(atual).indexOf('"?"') < 0)
            guardado[nome] = atual;
        limparBlocos(raiz);
    }
}

function naTela(janela, tela) {
    var g = janela.frameGeometry, t = tela.geometry;
    var cx = g.x + g.width / 2, cy = g.y + g.height / 2;
    return cx >= t.x && cx < t.x + t.width && cy >= t.y && cy < t.y + t.height;
}

// A janela que um monocle tomou no monitor, se ainda toma.
function janelaDoMonocle(nome) {
    var id = monocleDe[nome], achada = null;
    if (id === undefined)
        return null;
    workspace.windowList().forEach(function (janela) {
        if (String(janela.internalId) === id && maximizada(janela))
            achada = janela;
    });
    if (!achada)
        delete monocleDe[nome];
    return achada;
}

function ouvirBlocos(bloco) {
    if (ouvidos.indexOf(bloco) < 0) {
        ouvidos.push(bloco);
        ["childTilesChanged", "tilesChanged", "layoutDirectionChanged", "layoutModified", "windowAdded", "windowRemoved"].forEach(function (sinal) {
            if (bloco[sinal])
                bloco[sinal].connect(informar);
        });
    }
    (bloco.tiles || []).forEach(ouvirBlocos);
}

// A área de trabalho mostrada num monitor (o objeto): a dele, se este KWin as dá por monitor.
function areaDoMonitor(tela) {
    return (workspace.currentDesktopForScreen && workspace.currentDesktopForScreen(tela)) || workspace.currentDesktop;
}

// A área de trabalho mostrada num monitor: a dele, se este KWin as dá por monitor
// (currentDesktopForScreen), senão a de todos.
function areaDaTela(tela) {
    if (workspace.currentDesktopForScreen) {
        var area = workspace.currentDesktopForScreen(tela);
        if (area)
            return String(area.id);
    }
    return String(workspace.currentDesktop.id);
}

// O relato do mosaico, ou null se este KWin não o oferece.
function relatoDoMosaico() {
    if (!workspace.desktops || !(workspace.rootTile || workspace.tilingForScreen))
        return null;
    var janelas = workspace.windowList().filter(function (j) { return j.normalWindow && !j.minimized && !j.hidden; });
    return workspace.screens.map(function (tela) {
        var nome = String(tela.name || "");
        var s = retangulo(tela.geometry);
        s.name = nome;
        s.desktop = areaDaTela(tela);
        var daqui = janelas.filter(function (j) { return naTela(j, tela); });
        s.desktops = workspace.desktops.map(function (area) {
            return {id: String(area.id), name: String(area.name || ""), windows: daqui.some(function (j) {
                var nas = j.desktops || [];
                return j.onAllDesktops || nas.length === 0 || nas.some(function (n) { return n.id === area.id; });
            })};
        });
        var raiz = raizDoMosaico(tela);
        s.layout = raiz ? nomeDoLayout(forma(raiz)) : "";
        s.monocle = janelaDoMonocle(nome) !== null;
        // O que o script só guarda em memória volta à Ilha, que o reenvia (restore) se o script recarregar.
        if (guardado[nome])
            s.saved = guardado[nome];
        if (s.monocle)
            s.monoId = monocleDe[nome];
        if (raiz)
            ouvirBlocos(raiz);
        return s;
    });
}

function informar() {
    ultimoMouse = telaDoMouse();
    var relato = {v: 1, windows: [], screens: [], active: null, mouse: ultimoMouse};
    workspace.windowList().forEach(function (janela) {
        if (conta(janela))
            relato.windows.push(descreve(janela));
    });
    workspace.screens.forEach(function (tela) {
        var s = retangulo(tela.geometry);
        s.name = String(tela.name || "");
        var livre = retangulo(workspace.clientArea(KWin.MaximizeArea, tela, workspace.currentDesktop));
        s.ax = livre.x;
        s.ay = livre.y;
        s.aw = livre.w;
        s.ah = livre.h;
        relato.screens.push(s);
    });
    // Os apps abertos, para a dock (decisão 0008): toda janela comum que a barra de tarefas mostraria,
    // também as minimizadas e as de outras áreas de trabalho (`here` diz se está na atual). A lista
    // `windows`, que a ilha usa, não muda.
    relato.apps = [];
    workspace.windowList().forEach(function (janela) {
        if (!janela.normalWindow || janela.skipTaskbar === true)
            return;
        relato.apps.push({id: String(janela.internalId || ""), app: String(janela.desktopFileName || ""),
                          cls: String(janela.resourceClass || ""), title: String(janela.caption || ""),
                          min: janela.minimized === true, att: janela.demandsAttention === true,
                          here: naAreaDeTrabalhoAtual(janela), pid: janela.pid || 0});
    });
    // Os painéis do Plasma (as janelas do tipo dock do plasmashell), para o aviso da aba Dock (decisão
    // 0008). Só entra no relato quando há algum.
    var paineis = [];
    workspace.windowList().forEach(function (janela) {
        if (janela.dock === true && String(janela.resourceClass || "") === "plasmashell")
            paineis.push(retangulo(janela.frameGeometry));
    });
    if (paineis.length > 0)
        relato.panels = paineis;
    var ativa = workspace.activeWindow;
    if (ativa) {
        relato.active = descreve(ativa);
        relato.active.app = String(ativa.desktopFileName || ativa.resourceClass || "");
        relato.active.title = String(ativa.caption || "");
        relato.active.normal = ativa.normalWindow === true;
        relato.active.desk = ativa.desktopWindow === true;
    }
    // Um nome do KWin que não exista nesta versão derruba só o mosaico, não o relato inteiro.
    try {
        var mosaico = relatoDoMosaico();
        if (mosaico)
            relato.mosaic = mosaico;
    } catch (erro) {
    }
    var texto = JSON.stringify(relato);
    if (texto === ultimoRelato)
        return;
    ultimoRelato = texto;
    // O primeiro relato deste script: o que ele guarda ainda está vazio, e a Ilha responde com restore.
    if (!jaInformou) {
        relato.boot = true;
        jaInformou = true;
        texto = JSON.stringify(relato);
    }
    // Sem a Ilha no barramento a chamada se perde, e tudo bem: ela recarrega o script ao voltar.
    callDBus(SERVICO, CAMINHO, INTERFACE, "Informar", texto);
}

function acompanhar(janela) {
    ["frameGeometryChanged", "fullScreenChanged", "maximizedChanged", "minimizedChanged",
     "desktopsChanged", "captionChanged", "demandsAttentionChanged", "skipTaskbarChanged"].forEach(function (sinal) {
        if (janela[sinal])
            janela[sinal].connect(informar);
    });
}

workspace.windowList().forEach(acompanhar);
workspace.windowAdded.connect(function (janela) {
    acompanhar(janela);
    informar();
});
["windowRemoved", "windowActivated", "currentDesktopChanged", "currentDesktopForScreenChanged", "screensChanged", "desktopsChanged"].forEach(function (sinal) {
    if (workspace[sinal])
        workspace[sinal].connect(informar);
});
if (workspace.cursorPosChanged) {
    workspace.cursorPosChanged.connect(function () {
        if (telaDoMouse() !== ultimoMouse)
            informar();
    });
}
informar();

// Os pedidos da Ilha. Cada um recebe o objeto do pedido.
var operacoes = {
    // Mod: ActivateApp (118622), que também restaura a janela minimizada.
    activate: function (pedido) {
        workspace.windowList().forEach(function (janela) {
            if (janela.normalWindow && String(janela.internalId) === String(pedido.id)) {
                if (janela.minimized)
                    janela.minimized = false;
                workspace.activeWindow = janela;
            }
        });
    },
    // A dock (decisão 0008): o clique no app em foco minimiza a janela, e o menu a fecha.
    minimize: function (pedido) {
        workspace.windowList().forEach(function (janela) {
            if (janela.normalWindow && String(janela.internalId) === String(pedido.id))
                janela.minimized = true;
        });
    },
    close: function (pedido) {
        workspace.windowList().forEach(function (janela) {
            if (janela.normalWindow && String(janela.internalId) === String(pedido.id) && janela.closeWindow)
                janela.closeWindow();
        });
    },
    // O que a Ilha guardou do script anterior: {saved: {monitor: forma}, mono: {monitor: id}}.
    restore: function (pedido) {
        Object.keys(pedido.saved || {}).forEach(function (nome) {
            if (Array.isArray(pedido.saved[nome]))
                guardado[nome] = pedido.saved[nome];
        });
        Object.keys(pedido.mono || {}).forEach(function (nome) {
            if (typeof pedido.mono[nome] === "string")
                monocleDe[nome] = pedido.mono[nome];
        });
    },
    // Mod: workspace-layout (KomorebiMenuCommand, 64939).
    mosaicLayout: function (pedido) {
        var tela = telaPeloNome(pedido.screen);
        if (tela)
            monta(tela, pedido.layout);
    },
    // Mod: workspace-tiling enable e disable (64944).
    mosaicTiling: function (pedido) {
        var tela = telaPeloNome(pedido.screen);
        if (tela)
            ligaOuDesliga(tela, pedido.on === true);
    },
    // Mod: komorebic start, stop e stop && start (KomorebiCommands, 40753).
    mosaicAll: function (pedido) {
        workspace.screens.forEach(function (tela) {
            ligaOuDesliga(tela, pedido.on === true);
        });
    },
    // Mod: toggle-monocle (64947), na janela em foco do monitor (ou na primeira dele).
    monocle: function (pedido) {
        var tela = telaPeloNome(pedido.screen);
        if (!tela)
            return;
        var nome = String(tela.name || "");
        var tomada = janelaDoMonocle(nome);
        if (tomada) {
            tomada.setMaximize(false, false);
            delete monocleDe[nome];
            return;
        }
        var alvo = workspace.activeWindow && conta(workspace.activeWindow) && naTela(workspace.activeWindow, tela)
            ? workspace.activeWindow : null;
        workspace.windowList().forEach(function (janela) {
            if (!alvo && conta(janela) && naTela(janela, tela))
                alvo = janela;
        });
        if (alvo) {
            // Antes de maximizar: o relato que o KWin pede ao maximizar já o conta.
            monocleDe[nome] = String(alvo.internalId);
            alvo.setMaximize(true, true);
        }
    }
};

function receber(resposta) {
    var pedidos = [];
    try {
        pedidos = JSON.parse(String(resposta));
    } catch (erro) {
    }
    (Array.isArray(pedidos) ? pedidos : []).forEach(function (pedido) {
        // Um pedido que falha não para o laço: a Ilha ficaria sem o script.
        try {
            if (pedido && operacoes.hasOwnProperty(pedido.op))
                operacoes[pedido.op](pedido);
        } catch (erro) {
        }
    });
    // O que os pedidos mudaram no mosaico vai à Ilha sem esperar um sinal do KWin (um relato igual
    // ao último não sai de novo).
    try {
        informar();
    } catch (erro) {
    }
    pedir();
}

// Sem a Ilha a chamada falha sem chamar `receber`: o laço para, e a Ilha, ao voltar, recarrega o script.
function pedir() {
    callDBus(SERVICO, CAMINHO, INTERFACE, "Pedir", receber);
}
pedir();
