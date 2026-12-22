#!/usr/bin/env python3
"""Extrai o catálogo de opções do código do mod e grava catalogo.json.

Uso:
    python3 catalogo/extrair_catalogo.py            # regrava catalogo.json
    python3 catalogo/extrair_catalogo.py --check    # falha se o arquivo gravado difere

As tabelas regulares do mod (kSpecs, kIslandPrefs, kDescriptions, títulos,
faixas dos controles deslizantes, padrões) são lidas do código. O que no mod é
código procedural (regras que esmaecem, escolhas irregulares) e o que é decisão
deste projeto (disponibilidade no Plasma) vem de regras_manuais.py.
Qualquer coisa não resolvida interrompe a extração: nada é preenchido em silêncio.
"""
import bisect
import json
import re
import sys
from pathlib import Path

import regras_manuais as M

AQUI = Path(__file__).resolve().parent
FONTE = AQUI.parent / "docs/referencia/mac-island-dock-3.1.1.wh.cpp.md"
SAIDA = AQUI / "catalogo.json"

STR = r'L"(?:[^"\\\n]|\\.)*"'
STRS = rf'((?:{STR}\s*)+)'


class Fonte:
    def __init__(self, texto):
        self.texto = texto
        self._quebras = [i for i, c in enumerate(texto) if c == "\n"]

    def linha(self, pos):
        return bisect.bisect_left(self._quebras, pos) + 1

    def trecho(self, inicio, fim, depois_de=0):
        """Do marcador `inicio` até o primeiro `fim` depois dele."""
        a = self.texto.find(inicio, depois_de)
        if a < 0:
            sys.exit(f"marcador não encontrado: {inicio!r}")
        b = self.texto.find(fim, a)
        if b < 0:
            sys.exit(f"fim não encontrado depois de {inicio!r}: {fim!r}")
        return a, self.texto[a:b]


def cstr(literais):
    """Junta literais C adjacentes (L"..." L"...") em um texto."""
    partes = re.findall(r'L"((?:[^"\\\n]|\\.)*)"', literais)
    texto = "".join(partes)
    texto = re.sub(r"\\u([0-9A-Fa-f]{4})", lambda m: chr(int(m.group(1), 16)), texto)
    return texto.replace('\\"', '"').replace("\\\\", "\\")


def sem_comentarios(codigo):
    """Tira comentários // fora de literais, preservando as quebras de linha."""
    saida = []
    for linha in codigo.split("\n"):
        i, dentro = 0, False
        while i < len(linha):
            c = linha[i]
            if dentro:
                i += 2 if c == "\\" else 1
                dentro = dentro and c != '"'
                continue
            if c == '"':
                dentro = True
            elif linha.startswith("//", i):
                linha = linha[:i]
                break
            i += 1
        saida.append(linha)
    return "\n".join(saida)


def nomes_do_enum(corpo):
    corpo = sem_comentarios(corpo)
    corpo = corpo[corpo.index("{") + 1:]
    return [n.strip() for n in corpo.split(",") if n.strip()]


def tr_pares(codigo):
    return [(cstr(a), cstr(b)) for a, b in re.findall(rf"Tr\(\s*{STRS},\s*{STRS}\)", codigo)]


def texto(en, pt):
    return {"en": en, "pt": pt}


def casos_de_switch(corpo):
    """[(rótulos, corpo)] de um switch: rótulos seguidos compartilham o corpo."""
    partes = re.split(r"\n\s*(?:case (\w+)|default):", corpo)
    # partes: [antes, rótulo1, corpo1, rótulo2, corpo2...]; default vem como None.
    grupos, rotulos = [], []
    for rotulo, trecho in zip(partes[1::2], partes[2::2]):
        rotulos.append(rotulo)
        if trecho.strip(" \n{"):
            grupos.append(([r for r in rotulos if r], trecho))
            rotulos = []
    return grupos


def extrair():
    f = Fonte(FONTE.read_text(encoding="utf-8"))
    T = f.texto

    # --- Constantes inteiras e vetores -------------------------------------
    consts = {n: int(v, 0) for n, v in
              re.findall(r"constexpr int (k\w+) = (-?(?:0x[0-9A-Fa-f]+|\d+));", T)}
    vetores = {n: [x.strip() for x in v.split(",") if x.strip()] for n, v in
               re.findall(r"constexpr (?:int|PCWSTR|size_t) (k\w+)\[\w*\] = \{([^}]*)\};", T)}

    def inteiro(expr):
        expr = expr.strip()
        if re.fullmatch(r"-?(0x[0-9A-Fa-f]+|\d+)", expr):
            return int(expr, 0)
        return consts.get(expr)

    # --- Enumerações ---------------------------------------------------------
    prefs_enum = nomes_do_enum(f.trecho("enum class IslandPref {", "\n};")[1])
    secoes_enum = nomes_do_enum(f.trecho("enum SettingSection {", "\n};")[1])[:-1]
    abas_enum = nomes_do_enum(f.trecho("enum SettingTab {", "\n};")[1])[:-1]
    escolhas_enum = nomes_do_enum(f.trecho("enum ChoiceId {", "\n};")[1])[:-1]
    temas_enum = nomes_do_enum(f.trecho("enum class ThemeId {", "\n};")[1])[:-1]
    grupos_icones = nomes_do_enum(f.trecho("enum class IconGroup {", "};")[1])[:-1]
    pacotes_enum = nomes_do_enum(f.trecho("    kIconPackWindows,", "\n};")[1].join(["{", ""]))
    pacotes_enum = [p for p in pacotes_enum if p.startswith("kIconPack") and p != "kIconPacks"]
    consts.update({n: i for i, n in enumerate(pacotes_enum)})
    consts["kIconPacks"] = len(pacotes_enum)

    # --- Padrões: toda leitura Wh_GetIntValue(L"chave", padrão) -------------
    padroes = {}
    for m in re.finditer(r'Wh_GetIntValue\(\s*L"(\w+)",\s*', T):
        i, fundo = m.end(), 0
        while T[i] != ")" or fundo:
            fundo += (T[i] == "(") - (T[i] == ")")
            i += 1
        padroes.setdefault(m.group(1), []).append(
            {"expr": " ".join(T[m.end():i].split()), "linha": f.linha(m.start())})

    def padrao_da_chave(chave, onde):
        if chave in M.PADROES:
            valor, linha, nota = M.PADROES[chave]
            return {"value": valor, "line": linha, "note": nota}
        lidos = padroes.get(chave)
        if not lidos and chave.startswith("pill"):
            # Botões da Central na pílula: lidos em laço, Wh_GetIntValue(info.key, 0).
            return {"value": 0, "line": f.linha(T.index("Wh_GetIntValue(info.key, 0)")),
                    "note": None}
        if not lidos:
            sys.exit(f"{onde}: chave {chave!r} sem leitura Wh_GetIntValue e sem padrão manual")
        # (Releituras que usam como padrão o valor já carregado não dizem o padrão.)
        diretos = [l for l in lidos if not l["expr"].startswith("g_settings.")]
        lidos = diretos or lidos
        valores = {inteiro(l["expr"]) for l in lidos}
        if len(valores) != 1 or None in valores:
            sys.exit(f"{onde}: padrão de {chave!r} não resolvido: {lidos}; "
                     "registre em regras_manuais.PADROES")
        return {"value": valores.pop(), "line": lidos[0]["linha"], "note": None}

    # --- kIslandPrefs --------------------------------------------------------
    pos, corpo = f.trecho("const IslandPrefInfo kIslandPrefs[] = {", "\n};")
    corpo = sem_comentarios(corpo)
    prefs = {}
    for m in re.finditer(
            rf'\{{IslandPref::(\w+),\s*(nullptr|L"\w+"),\s*(\w+),\s*{STRS},\s*{STRS}\}}', corpo):
        nome, chave, glifo, en, pt = m.groups()
        prefs[nome] = {
            "pref": nome,
            "key": None if chave == "nullptr" else chave[2:-1],
            "glyph": glifo,
            "name": texto(cstr(en), cstr(pt)),
            "line": f.linha(pos) + corpo[:m.start()].count("\n"),
        }
    if list(prefs) != prefs_enum:
        # (O mod indexa a tabela pelo valor do enum.)
        sys.exit("kIslandPrefs não está na ordem do enum IslandPref")

    # --- Seções e abas -------------------------------------------------------
    _, corpo = f.trecho("int SettingSectionTab(int section) {", "\n}")
    secao_aba = re.findall(r"kTab\w+", corpo.split("=", 1)[1].split("}")[0])
    _, corpo = f.trecho("PCWSTR SettingSectionTitle(int section, bool english) {", "\n    };")
    titulos_secao = re.findall(rf"\{{{STRS},\s*{STRS}\}}", corpo)
    _, corpo = f.trecho("PCWSTR SettingTabTitle(int tab) {", "\n    };")
    titulos_aba = re.findall(rf"\{{{STRS},\s*{STRS}\}}", corpo)
    _, corpo = f.trecho("WCHAR SettingTabGlyph(int tab) {", "};")
    glifos_aba = [g.strip() for g in corpo.split("{", 2)[2].split(",")]
    assert len(secao_aba) == len(titulos_secao) == len(secoes_enum)
    assert len(titulos_aba) == len(glifos_aba) == len(abas_enum)

    def id_secao(k):
        return k.removeprefix("kSection")

    def id_aba(k):
        return k.removeprefix("kTab")

    # --- Descrições ----------------------------------------------------------
    pos, corpo = f.trecho("static const Description kDescriptions[] = {", "\n    };")
    descricoes = {}
    for m in re.finditer(rf"\{{SettingKind::(\w+),\s*([^,]+?),\s*{STRS},\s*{STRS}\}}", corpo):
        descricoes[(m.group(1), m.group(2).strip())] = {
            "en": cstr(m.group(3)), "pt": cstr(m.group(4)), "line": f.linha(pos + m.start())}
    n_descricoes = len(descricoes)

    # --- Nomes das escolhas e dos controles deslizantes (SettingName) -------
    pos_nome, corpo_nome = f.trecho(
        "std::wstring ControlPanel::SettingName(const SettingEntry& entry) const {",
        "\nstd::wstring ControlPanel::SettingDescription")
    nomes_escolha = {}
    for m in re.finditer(r"id == (kChoice\w+)(\s*&&)?", corpo_nome):
        if m.group(2) or m.group(1) in nomes_escolha:
            continue
        par = re.search(rf"Tr\(\s*{STRS},\s*{STRS}\)", corpo_nome[m.end():])
        if par and corpo_nome[m.end():m.end() + par.start()].count("id ==") == 0:
            nomes_escolha[m.group(1)] = texto(cstr(par.group(1)), cstr(par.group(2)))
    a = corpo_nome.index("case SettingKind::Size:")
    b = corpo_nome.index("case SettingKind::Choice:")
    nomes_slider = tr_pares(corpo_nome[a:b])
    if len(nomes_slider) != len(M.ORDEM_NOMES_SLIDER) + 1:
        sys.exit("os nomes dos controles deslizantes em SettingName mudaram")
    nomes_slider = dict(zip(M.ORDEM_NOMES_SLIDER, nomes_slider))

    # --- Controles deslizantes ----------------------------------------------
    _, corpo = f.trecho("constexpr IslandSlider kIslandSliders[kIslandSliderCount] = {", "\n};")
    faixas = re.findall(r"\{\s*(\w+),\s*(\w+),\s*(\w+),\s*(\w+)\s*\}", corpo.split("=", 1)[1])
    assert len(faixas) == consts["kIslandSliderCount"] == 25
    pos, corpo = f.trecho("int IslandSliderValue(int slider) {", "\n}")
    campo_slider = {consts.get(n, None) if not n.isdigit() else int(n): c for n, c in
                    re.findall(r"slider == (\w+)\)?\s*(?:\{\s*return|\?)\s*([\w.]+)", corpo)}
    campo_slider[0] = re.search(r":\s*([\w.]+);", corpo).group(1)
    _, corpo_load = f.trecho("\nvoid LoadSettings() {", "\n}\n")
    chave_do_campo = dict(re.findall(
        r'(g_settings\.\w+)\s*=[^;]*?Wh_GetIntValue\(\s*L"(\w+)"', corpo_load))
    chave_do_campo.update(M.CAMPOS_FORA_DE_LOADSETTINGS)

    # --- Escolhas ------------------------------------------------------------
    _, corpo = f.trecho("int ChoiceCount(int id) {", "\n}\n")
    contagem = {}
    for rotulos, trecho in casos_de_switch(corpo):
        expr = " ".join(re.search(r"return (.*?);", sem_comentarios(trecho), re.S).group(1).split())
        for r in rotulos:
            if expr in M.CONTAGENS:
                contagem[r] = M.CONTAGENS[expr]
            elif inteiro(expr) is not None:
                contagem[r] = inteiro(expr)
            elif m := re.fullmatch(r"\(int\)std::size\((k\w+)\)", expr):
                contagem[r] = len(vetores[m.group(1)])
            else:
                sys.exit(f"ChoiceCount({r}): expressão não resolvida: {expr}")
    pos_op, corpo = f.trecho("std::wstring ChoiceOption(int id, int index) {", "\n}\n")
    opcoes_auto = {}
    for rotulos, trecho in casos_de_switch(corpo):
        for r in rotulos:
            opcoes_auto[r] = tr_pares(trecho)
    _, corpo = f.trecho("        case Part::ChoiceSegment: {", "StartIslandAnimation();")
    pref_da_escolha = dict(re.findall(
        r"id == (kChoice\w+)\) \{\s*(?://[^\n]*\n\s*)*SetIslandPref\(IslandPref::(\w+),\s*index\)",
        corpo))

    def montar_escolha(k):
        nome = k.removeprefix("kChoice")
        manual = M.ESCOLHAS.get(nome, {})
        esc = {"count": contagem[k]}
        if "options" in manual:
            esc["options"] = [{"value": v, "en": en, "pt": pt} for v, en, pt in manual["options"]]
        else:
            pares = opcoes_auto[k]
            if len(pares) != contagem[k]:
                sys.exit(f"{k}: {len(pares)} textos para {contagem[k]} valores; "
                         "registre em regras_manuais.ESCOLHAS")
            esc["options"] = [{"value": i, "en": en, "pt": pt} for i, (en, pt) in enumerate(pares)]
        if "storage" in manual:
            esc["storage"] = manual["storage"]
            esc["pref"] = manual.get("pref")
        elif k in pref_da_escolha:
            esc["pref"] = pref_da_escolha[k]
            esc["storage"] = "int"
        else:
            sys.exit(f"{k}: onde o valor é guardado? registre em regras_manuais.ESCOLHAS")
        for campo in ("note", "optionNotes", "default", "key", "keys", "storageNote"):
            if campo in manual:
                esc[campo] = manual[campo]
        return esc

    # --- Regras que esmaecem: identificadores citados no código do mod -------
    _, corpo = f.trecho("    static bool MainIslandOnly(IslandPref pref) {", "\n    }\n")
    so_principal = re.findall(r"case IslandPref::(\w+):", corpo)
    pos_pd, corpo_pd = f.trecho("    static bool PrefDisabled(IslandPref pref) {", "\n    }\n")
    citados = set(re.findall(r"pref == IslandPref::(\w+)", corpo_pd))
    for a_, b_ in re.findall(
            r"pref >= IslandPref::(\w+) &&\s*pref <= IslandPref::(\w+)", corpo_pd):
        citados.update(prefs_enum[prefs_enum.index(a_):prefs_enum.index(b_) + 1])
    _, corpo = f.trecho("bool ChoiceDisabled(int id) {", "\n}\n")
    escolhas_citadas = set()
    for rotulos, trecho in casos_de_switch(corpo):
        if "return false;" not in trecho:
            escolhas_citadas.update(r.removeprefix("kChoice") for r in rotulos)
    _, corpo = f.trecho("    static bool SliderDisabled(int slider) {", "\n    }\n")
    sliders_citados = {consts[n] if n in consts else int(n)
                       for n in re.findall(r"slider == (\w+)", corpo)}
    faixa = re.search(r"slider >= (\d+) && slider != (\d+)", corpo)
    sliders_citados.update(
        s for s in range(int(faixa.group(1)), 25) if s != int(faixa.group(2)))
    pos_dr, corpo_dr = f.trecho("std::wstring ControlPanel::DisabledReason(int index) {", "\n}\n")
    pos_dt, corpo_dt = f.trecho(
        "ControlPanel::SettingTarget ControlPanel::DisabledTarget(int index) {", "\n}\n")
    for corpo in (corpo_dr, corpo_dt):
        citados.update(re.findall(r"case IslandPref::(\w+):", corpo))
    citados_no_mod = (
        {f"pref:{p}" for p in citados | set(so_principal)}
        | {f"choice:{c}" for c in escolhas_citadas}
        | {f"slider:{s}" for s in sliders_citados}
        | {"shortcut:0", "shortcut:1", "appPlaces:0", "lyricsApps:0", "lyricsApps:1"})

    # As opções próprias da Ilha (regras_manuais.DA_ILHA) também dão nome aos motivos.
    nomes_da_ilha = {d["pref"]: texto(*d["name"]) for d in M.DA_ILHA}

    def nome_pref(p):
        if p in nomes_da_ilha:
            return nomes_da_ilha[p]
        if p not in prefs:
            sys.exit(f"regra manual cita opção inexistente: {p}")
        return prefs[p]["name"]

    def caso(c):
        """Expande um caso de regras_manuais em dados completos."""
        saida = {"when": c["when"], "line": c.get("line")}
        if "needs" in c:
            n = nome_pref(c["needs"])
            saida["reason"] = texto(f"Needs “{n['en']}” on", f"Precisa de “{n['pt']}” ligado")
            saida["target"] = {"kind": "pref", "pref": c["needs"]}
        elif "needsEither" in c:
            a_, b_ = (nome_pref(p) for p in c["needsEither"])
            saida["reason"] = texto(f"Needs “{a_['en']}” or “{b_['en']}” on",
                                    f"Precisa de “{a_['pt']}” ou “{b_['pt']}” ligado")
            saida["target"] = {"kind": "pref", "pref": c["needsEither"][0]}
        elif "offWhile" in c:
            n = nome_pref(c["offWhile"])
            saida["reason"] = texto(f"Off while “{n['en']}” is on",
                                    f"Desligado enquanto “{n['pt']}” está ligado")
            saida["target"] = {"kind": "pref", "pref": c["offWhile"]}
        else:
            saida["reason"] = texto(*c["reason"]) if c["reason"] else None
            saida["target"] = None
        if "target" in c:
            saida["target"] = c["target"]
        # O que "Sim, mudar" faz com esse alvo (algoritmo em meta.applyNeeds).
        alvo = saida["target"]
        if alvo is None:
            saida["change"] = None
        elif alvo["kind"] == "pref":
            saida["change"] = {"toggle": alvo["pref"]}
        elif alvo["kind"] == "style":
            saida["change"] = {"try": "Bar", "values": [0, 2, 1]}
        elif alvo == {"kind": "choice", "choice": "Notches"}:
            saida["change"] = {"try": "activeNotches", "values": [1, 2, 3, 0]}
        else:
            saida["change"] = None  # só leva à opção; nada muda sozinho
        if "note" in c:
            saida["note"] = c["note"]
        return saida

    def esmaecer(ident):
        casos = []
        if ident.startswith("pref:") and ident[5:] in so_principal:
            casos.append(caso(M.CASO_SO_ILHA_PRINCIPAL))
        casos += [caso(c) for c in M.REGRAS.get(ident, [])]
        return casos

    # --- kSpecs: as linhas das Configurações ---------------------------------
    pos, corpo = f.trecho("static const SettingSpec kSpecs[] = {", "\n        };")
    corpo_limpo = sem_comentarios(corpo)
    linhas = []
    for ordem, m in enumerate(re.finditer(
            r"\{\(int\)SettingKind::(\w+),\s*([^,{}]+?),\s*(kSection\w+)(?:,\s*(\d))?\}",
            corpo_limpo)):
        tipo, valor, secao, segue = m.groups()
        linhas.append({"modKind": tipo, "raw": " ".join(valor.split()), "section": id_secao(secao),
                       "follows": int(segue or 0), "order": ordem,
                       "line": f.linha(pos) + corpo_limpo[:m.start()].count("\n")})
    if corpo_limpo.count("SettingKind::") != len(linhas):
        sys.exit("kSpecs: alguma linha não foi lida")

    aba_da_secao = {id_secao(s): id_aba(a) for s, a in zip(secoes_enum, secao_aba)}
    opcoes, removidas, com_rotulo = [], [], set()
    vistos = set()
    for l in linhas:
        tipo, raw = l["modKind"], l["raw"]
        if tipo == "Label":
            com_rotulo.add(l["section"])
            continue
        o = {"id": None, "kind": None, "modKind": tipo, "tab": aba_da_secao[l["section"]],
             "section": l["section"], "order": l["order"], "follows": l["follows"] != 0,
             "followsLevel": l["follows"], "line": l["line"],
             "key": None, "default": None, "name": None, "description": None}
        chave_desc = (tipo, raw)
        if tipo == "Pref":
            p = prefs[raw.removeprefix("(int)IslandPref::")]
            o.update(id=f"pref:{p['pref']}", kind="toggle", pref=p["pref"], key=p["key"],
                     name=p["name"], glyph=p["glyph"])
            if p["pref"] in M.PREFS_SEM_CHAVE:
                o["storage"] = M.PREFS_SEM_CHAVE[p["pref"]]["storage"]
                o["storageNote"] = M.PREFS_SEM_CHAVE[p["pref"]]["storageNote"]
                o["default"] = M.PREFS_SEM_CHAVE[p["pref"]]["default"]
            else:
                o["default"] = padrao_da_chave(p["key"], o["id"])
        elif tipo == "Choice":
            nome = raw.removeprefix("kChoice")
            esc = montar_escolha(raw)
            o.update(id=f"choice:{nome}", kind="choice", name=nomes_escolha.get(raw),
                     choice=esc)
            if o["name"] is None:
                sys.exit(f"{raw}: nome não encontrado em SettingName")
            if esc.get("pref"):
                p = prefs[esc["pref"]]
                o.update(pref=p["pref"], key=p["key"], glyph=p["glyph"])
                o["default"] = padrao_da_chave(p["key"], o["id"])
            if "key" in esc:
                o["key"] = esc.pop("key")
            if "keys" in esc:
                o["keys"] = esc.pop("keys")
            if "default" in esc:
                o["default"] = {**(o["default"] or {}), **esc.pop("default")}
        elif tipo == "Size":
            n = consts[raw] if raw in consts else int(raw)
            chave_desc = (tipo, raw)
            mn, mx, usual, passo = (consts[c] for c in faixas[n])
            campo = campo_slider[n]
            manual = M.SLIDERS.get(n, {})
            chave = manual.get("key") or chave_do_campo.get(campo)
            if chave is None and "storage" not in manual:
                sys.exit(f"slider {n}: chave de {campo} não encontrada")
            o.update(id=f"slider:{n}", kind="slider", key=chave,
                     name=texto(*nomes_slider[n]),
                     slider={"index": n, "min": mn, "max": mx, "default": usual, "step": passo,
                             "unit": M.UNIDADES_SLIDER[n],
                             **({"tenths": True} if n in M.DECIMOS_SLIDER else {})},
                     default={"value": usual, "line": None, "note": None})
            if "storage" in manual:
                o["storage"] = manual["storage"]
                o["storageNote"] = manual["storageNote"]
            elif chave not in M.PADROES:
                lido = padrao_da_chave(chave, o["id"])
                if lido["value"] != usual:
                    sys.exit(f"slider {n}: padrão lido {lido['value']} difere do usual {usual}")
                o["default"]["line"] = lido["line"]
        else:
            ident = tipo[0].lower() + tipo[1:]
            o.update(id=f"{ident}:{raw.removeprefix('(int)IconGroup::')}", kind=ident)
            o.update(M.ESPECIAIS.get(o["id"], {}))
            if tipo == "Icons":
                chave_desc = (tipo, raw)
        d = descricoes.pop(chave_desc, None)
        if d:
            o["description"] = d
        if o["id"] in vistos:
            sys.exit(f"linha repetida em kSpecs: {o['id']}")
        vistos.add(o["id"])
        o["dimming"] = esmaecer(o["id"])
        if o["id"] in M.REMOVIDAS:
            o["removedBecause"] = M.REMOVIDAS[o["id"]]
            removidas.append(o)
            continue
        o["availability"] = M.disponibilidade(o)
        o.update(M.AJUSTES.get(o["id"], {}))
        for op in o.get("choice", {}).get("options", []):
            estado = M.VALORES_INDISPONIVEIS.get(o["id"], {}).get(op["value"])
            if estado:
                op["status"] = estado
        opcoes.append(o)
    if descricoes:
        sys.exit(f"descrições sem linha em kSpecs: {sorted(descricoes)}")
    faltam = set(M.REMOVIDAS) - {o["id"] for o in removidas}
    if faltam:
        sys.exit(f"remoções que não existem no mod: {faltam}")

    # --- As opções próprias da Ilha (a aba Dock, decisão 0008) -----------------
    # Depois das do mod, na ordem em que foram escritas; sem linha do código do mod.
    n_do_mod = len(opcoes) + len(removidas)
    aba_da_secao_da_ilha = {s: a for s, a, _ in M.SECOES_DA_ILHA}
    for i, d in enumerate(M.DA_ILHA):
        prefixo = {"toggle": "pref", "slider": "slider", "choice": "choice"}[d["kind"]]
        o = {"id": f"{prefixo}:{d['pref']}", "kind": d["kind"], "modKind": None, "origin": "ilha",
             # Gurim OS: uma opção da Ilha numa seção do mod diz a aba e o lugar (tab, order).
             "tab": aba_da_secao_da_ilha.get(d["section"]) or d["tab"], "section": d["section"],
             "order": d.get("order", len(linhas) + i), "follows": d["follows"], "followsLevel": int(d["follows"]),
             "line": None, "key": d["key"],
             "default": {"value": d["default"], "line": None, "note": None},
             "name": texto(*d["name"]), "description": texto(*d["description"]), "pref": d["pref"]}
        if d["kind"] == "slider":
            o["slider"] = d["slider"]
        if d["kind"] == "choice":
            o["choice"] = {"count": len(d["options"]), "storage": "int", "pref": d["pref"],
                           "options": [{"value": v, "en": en, "pt": pt} for v, en, pt in d["options"]]}
        if o["id"] in vistos:
            sys.exit(f"opção da Ilha repetida: {o['id']}")
        vistos.add(o["id"])
        o["dimming"] = [caso(c) for c in d["rules"]]
        o["availability"] = M.disponibilidade(o)
        opcoes.append(o)

    # Erro de digitação nas tabelas manuais não pode passar em silêncio.
    ids = {o["id"] for o in opcoes}
    conhecidos = ids | {o["id"] for o in removidas} | {f"pref:{p}" for p in prefs}
    for nome in ("REGRAS", "FORA_DO_NUCLEO", "SEM_EQUIVALENTE", "DISPONIVEIS_INFERIDAS",
                 "AJUSTES", "VALORES_INDISPONIVEIS", "ESPECIAIS"):
        soltos = set(getattr(M, nome)) - (conhecidos if nome in ("REGRAS", "ESPECIAIS") else ids)
        if soltos:
            sys.exit(f"regras_manuais.{nome} cita o que não existe no catálogo: {sorted(soltos)}")
    soltos = {"choice:" + c for c in M.ESCOLHAS} - conhecidos
    if soltos:
        sys.exit(f"regras_manuais.ESCOLHAS cita escolhas inexistentes: {sorted(soltos)}")

    ordem_aba = {id_aba(a): i for i, a in enumerate(abas_enum)}
    opcoes.sort(key=lambda o: (ordem_aba[o["tab"]], o["order"]))

    # --- Opções guardadas que não têm linha própria --------------------------
    com_linha = {o.get("pref") for o in opcoes + removidas if o.get("origin") != "ilha"}
    outras = []
    for p in prefs.values():
        if p["pref"] in com_linha:
            continue
        item = dict(p)
        if p["pref"] in M.PREFS_SEM_CHAVE:
            item["default"] = M.PREFS_SEM_CHAVE[p["pref"]]["default"]
        else:
            item["default"] = padrao_da_chave(p["key"], p["pref"])
        item["dimming"] = esmaecer(f"pref:{p['pref']}")
        if p["pref"] in M.OUTRAS_REMOVIDAS:
            item["removedBecause"] = M.OUTRAS_REMOVIDAS[p["pref"]]
        outras.append(item)

    # --- Abas e seções -------------------------------------------------------
    removidas_abas = set(M.ABAS_REMOVIDAS)
    secoes = [{"id": id_secao(s), "tab": id_aba(a), "title": texto(cstr(en), cstr(pt)),
               "hasLabel": id_secao(s) in com_rotulo, **M.SECOES.get(id_secao(s), {})}
              for s, a, (en, pt) in zip(secoes_enum, secao_aba, titulos_secao)]
    n_secoes_do_mod = len(secoes)
    secoes += [{"id": s, "tab": a, "title": texto(en, pt), "hasLabel": True, "origin": "ilha"}
               for s, a, (en, pt) in M.SECOES_DA_ILHA]
    abas = [{"id": id_aba(a), "title": texto(cstr(en), cstr(pt)), "glyph": g,
             "sections": [s["id"] for s in secoes if s["tab"] == id_aba(a)
                          and (id_aba(a) in removidas_abas or s["id"] not in M.SECOES_REMOVIDAS)],
             **M.ABAS.get(id_aba(a), {})}
            for a, (en, pt), g in zip(abas_enum, titulos_aba, glifos_aba)]

    # --- Temas (as amostras da linha Cores) ----------------------------------
    _, corpo = f.trecho("PCWSTR ThemeName(int index) {", "\n}\n")
    nomes_tema = {}
    for rotulos, trecho in casos_de_switch(corpo.replace("ThemeId::", "")):
        for r in rotulos or ["Black"]:
            nomes_tema[r] = tr_pares(trecho)[0]
    temas = [{"value": i, "id": t, "en": nomes_tema[t][0], "pt": nomes_tema[t][1]}
             for i, t in enumerate(temas_enum)]
    for o in opcoes:
        if o["id"] == "theme:0":
            o["choice"] = {"storage": "int", "options": [
                {k: v for k, v in t.items() if k != "id"} | {"id": t["id"]}
                for t in temas if t["id"] not in M.TEMAS_REMOVIDOS]}

    todas = [o for o in opcoes + removidas if o.get("origin") != "ilha"]
    assert len(todas) == n_do_mod

    def conta(lista, **filtro):
        return sum(all(o.get(k) == v for k, v in filtro.items()) for o in lista)

    catalogo = {
        "meta": {
            "source": "docs/referencia/mac-island-dock-3.1.1.wh.cpp.md",
            "modVersion": "3.1.1",
            "generatedBy": "catalogo/extrair_catalogo.py",
            "mod": {
                "rows": len(linhas), "labels": len(linhas) - len(todas),
                "options": len(todas), "toggles": conta(todas, kind="toggle"),
                "choices": conta(todas, kind="choice"), "sliders": conta(todas, kind="slider"),
                "sections": n_secoes_do_mod, "tabs": len(abas), "prefs": len(prefs),
                "followsRows": sum(l["follows"] != 0 for l in linhas),
                "descriptions": n_descricoes,
                "themes": len(temas),
            },
            "ilha": {
                "options": len(opcoes), "toggles": conta(opcoes, kind="toggle"),
                "choices": conta(opcoes, kind="choice"), "sliders": conta(opcoes, kind="slider"),
                "sections": sum(s["id"] not in M.SECOES_REMOVIDAS for s in secoes),
                "tabs": sum(a["id"] not in removidas_abas for a in abas),
            },
            "dimmedInMod": sorted(citados_no_mod),
            "applyNeeds": M.SIM_MUDAR,
            "conditions": M.CONDICOES,
            "facts": M.FATOS,
            "availabilityStatuses": M.ESTADOS,
            "storageKinds": M.ARMAZENAMENTOS,
            "textsMentioningGlass": [
                o["id"] for o in opcoes
                if re.search(r"(?i)glass|vidro|frost|fosc|blur|desfo", json.dumps(
                    [o["name"], o["description"], o.get("choice", {}).get("options")],
                    ensure_ascii=False))],
            "textsMentioningWindows": [
                o["id"] for o in opcoes
                if re.search(r"Windows|Win\+|Explorador|Explorer", json.dumps(
                    [o["name"], o["description"], o.get("choice", {}).get("options")],
                    ensure_ascii=False))],
            "notes": M.NOTAS,
        },
        "tabs": [a for a in abas if a["id"] not in removidas_abas],
        "sections": [s for s in secoes if s["id"] not in M.SECOES_REMOVIDAS],
        "options": opcoes,
        "otherKeys": outras,
        "removed": {
            "tabs": [a for a in abas if a["id"] in removidas_abas],
            "sections": [s for s in secoes if s["id"] in M.SECOES_REMOVIDAS],
            "options": removidas,
            "themes": [t for t in temas if t["id"] in M.TEMAS_REMOVIDOS],
        },
    }
    return catalogo


def main():
    texto_json = json.dumps(extrair(), ensure_ascii=False, indent=1) + "\n"
    if "--check" in sys.argv:
        if not SAIDA.exists() or SAIDA.read_text(encoding="utf-8") != texto_json:
            sys.exit("catalogo.json difere do que o extrator gera: rode extrair_catalogo.py")
        print("catalogo.json confere com o código do mod")
        return
    SAIDA.write_text(texto_json, encoding="utf-8")
    print(f"gravado {SAIDA}")


if __name__ == "__main__":
    main()
