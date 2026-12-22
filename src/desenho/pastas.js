// Gurim OS — as pastas automáticas da grade de apps (GurimPad). Junta numa pasta o que é de um
// contêiner (Wine, Bottles, Steam, Lutris, Heroic, Waydroid, Distrobox, Toolbox) e os módulos de um
// mesmo programa (DaVinci Resolve, LibreOffice, os .desktop de uma mesma subpasta de applications/ e
// os programas de uma mesma pasta em /opt). Só vira pasta o que junta dois apps ou mais.
.pragma library

// As regras fixas, na ordem: a primeira que casa decide a pasta.
const REGRAS = [
    {pasta: "Wine", casa: a => a.id.startsWith("wine-") || a.path.indexOf("/applications/wine/") >= 0
        || /(^|[\s\/"'])wine(64)?(\s|$)|WINEPREFIX=/.test(a.exec)},
    {pasta: "Bottles", casa: a => /bottles-cli\b|--command=bottles-cli/.test(a.exec)},
    {pasta: "Steam", casa: a => a.id === "steam.desktop" || /steam:\/\/rungameid\/|\bsteam\s+(-applaunch|--applaunch)\b/i.test(a.exec)
        || /(^|[-_/])steam_app_\d+/i.test(a.id) || /\/applications\/steam\//i.test(a.path)},
    {pasta: "Lutris", casa: a => /lutris:rungame/.test(a.exec)},
    {pasta: "Heroic Games", casa: a => /heroic:\/\/launch|\bheroic-games-launcher\b/i.test(a.exec)
        || /\/applications\/heroic\//i.test(a.path)},
    {pasta: "itch.io", casa: a => /itch:\/\/|\bitch(?:-launcher)?\b/i.test(a.exec) || /^itch[-_]/i.test(a.id)},
    {pasta: "GameHub", casa: a => /\bgamehub\b|com\.github\.tkashkin\.gamehub/i.test(a.exec + " " + a.id)},
    {pasta: "Minigalaxy", casa: a => /\bminigalaxy\b/i.test(a.exec + " " + a.id)},
    {pasta: "Android", casa: a => /^waydroid\./i.test(a.id)},
    {pasta: "Distrobox", casa: a => /distrobox(-enter|\s+enter)\b/.test(a.exec)},
    {pasta: "Toolbox", casa: a => /\btoolbox\s+run\b/.test(a.exec)},
    {pasta: "DaVinci Resolve", casa: a => /^com\.blackmagicdesign\./i.test(a.id) || /^(DaVinci|Blackmagic)\b/i.test(a.name)
        || a.exec.indexOf("/opt/resolve/") >= 0},
    {pasta: "LibreOffice", casa: a => /^libreoffice[\d.]*-/i.test(a.id)},
]

function bonito(nome) {
    const n = String(nome).replace(/[-_]+/g, " ").trim()
    return n ? n.charAt(0).toUpperCase() + n.slice(1) : n
}

// A pasta de um app pelas regras gerais: a subpasta de applications/ (fora as do sistema) ou a
// pasta do programa em /opt.
function pastaGeral(a) {
    const sub = /\/applications\/([^\/]+)\//.exec(a.path)
    if (sub && sub[1] !== "kde4" && sub[1] !== "screensavers")
        return bonito(sub[1])
    const opt = /(?:^|[\s"'])\/opt\/([^\/\s"']+)\//.exec(a.exec)
    if (opt)
        return bonito(opt[1])
    return ""
}

function pastaDe(a) {
    for (const r of REGRAS)
        if (r.casa(a))
            return r.pasta
    // Atalhos marcados como jogos por qualquer loja entram numa pasta automaticamente.
    // A subpasta XDG costuma identificar lojas que ainda não têm uma regra própria.
    if (String(a.categories || "").toLowerCase().split(";").indexOf("game") >= 0
            && a.path.indexOf("/.local/share/applications/") >= 0) {
        const sub = /\/applications\/([^\/]+)\//i.exec(a.path)
        if (sub && !["kde4", "screensavers", "wine"].includes(sub[1].toLowerCase()))
            return bonito(sub[1])
        return qsTr("Outros jogos")
    }
    return pastaGeral(a)
}

function manterPastaComUmJogo(nome) {
    return ["Steam", "Heroic Games", "Lutris", "Bottles", "itch.io", "GameHub", "Minigalaxy",
            qsTr("Outros jogos")].indexOf(nome) >= 0
}

// As categorias do freedesktop (a principal de cada app) com o nome da pasta.
// (As chaves em minúsculas: a comparação também é feita em minúsculas.)
const CATEGORIAS = [
    ["game", qsTr("Jogos")], ["audiovideo", qsTr("Som e vídeo")], ["audio", qsTr("Som e vídeo")], ["video", qsTr("Som e vídeo")],
    ["graphics", qsTr("Gráficos")], ["office", qsTr("Escritório")], ["development", qsTr("Desenvolvimento")],
    ["education", qsTr("Educação")], ["science", qsTr("Ciência")], ["network", qsTr("Internet")], ["settings", qsTr("Configurações")],
    ["system", qsTr("Sistema")], ["utility", qsTr("Utilitários")],
]
function categoriaDe(a) {
    const cats = String(a.categories || "").toLowerCase().split(";")
    for (const [chave, nome] of CATEGORIAS)
        if (cats.indexOf(chave) >= 0)
            return nome
    return qsTr("Outros")
}

// `apps`: a lista da grade em ordem de nome ({id, name, icon, exec, path, categories, folder}).
// `modo`: "auto" (pastas de contêiner e de programa, com dois apps ou mais) ou "categoria" (o que
// não cai numa dessas vai para a pasta da categoria). A pasta que o usuário escolheu (`folder`)
// vale sempre, mesmo com um app só. Devolve as pastas no lugar do seu primeiro app (no modo
// categoria, as pastas primeiro, em ordem de nome): {id: "pasta:Nome", name, source: "pasta",
// icons, apps, propria}.
function agrupar(apps, modo) {
    const grupos = {}
    const proprias = {}
    const de = new Map()
    for (const a of apps) {
        const dado = {id: String(a.id || ""), name: String(a.name || ""), exec: String(a.exec || ""),
                      path: String(a.path || ""), categories: String(a.categories || "")}
        let p = String(a.folder || "")
        if (p) {
            proprias[p] = true
        } else {
            p = pastaDe(dado)
        }
        if (p)
            (grupos[p] = grupos[p] || []).push(a)
        const jogo = String(dado.categories).toLowerCase().split(";").indexOf("game") >= 0
        de.set(a, {p: p, cat: categoriaDe(dado), manter: (jogo && !!p) || manterPastaComUmJogo(p)})
    }
    // Pastas automáticas de um app só se desfazem; no modo categoria, o app vai para a categoria.
    for (const a of apps) {
        const d = de.get(a)
        if (d.p && !proprias[d.p] && grupos[d.p].length < 2 && !d.manter)
            d.p = ""
        if (!d.p && modo === "categoria") {
            d.p = d.cat
            if (grupos[d.p] && grupos[d.p].indexOf(a) < 0 || !grupos[d.p])
                (grupos[d.p] = grupos[d.p] || []).push(a)
        }
    }
    const pasta = nome => {
        const membros = grupos[nome].filter(m => de.get(m).p === nome)
        return {id: "pasta:" + nome, name: nome, source: "pasta", icon: membros[0].icon,
                icons: membros.slice(0, 4).map(m => m.icon), apps: membros, propria: proprias[nome] === true}
    }
    const saida = []
    const postas = {}
    for (const a of apps) {
        const p = de.get(a).p
        if (!p) {
            saida.push(a)
        } else if (!postas[p]) {
            postas[p] = true
            saida.push(pasta(p))
        }
    }
    if (modo === "categoria") {
        const pastas = saida.filter(x => x.source === "pasta").sort((x, y) => x.name.localeCompare(y.name))
        return pastas.concat(saida.filter(x => x.source !== "pasta"))
    }
    return saida
}
