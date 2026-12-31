#!/usr/bin/env python3
"""Confere catalogo.json contra a especificação do núcleo.

Lê só o arquivo gravado (não o extrator nem o código do mod). Os números
esperados vêm da especificação (.scratch/nucleo-da-ilha/spec.md) e das notas de
pesquisa (docs/pesquisa/mod-codigo-e-windhawk.md), escritos aqui como literais.

Uso: python3 catalogo/testar_catalogo.py [caminho/do/catalogo.json]
Sai com código diferente de zero se algo não confere.
"""
import json
import sys
import unittest
from collections import Counter
from pathlib import Path

CAMINHO = Path(__file__).resolve().parent / "catalogo.json"

# Especificação, "Configurações": abas na ordem do mod; a Dock é a da Ilha (decisão 0008).
ABAS = ["Geral", "Estilo", "Posição", "Esconder", "Aparência", "Ícones", "Animações", "Sistema",
        "Área de trabalho", "Apps e ferramentas", "Central de controle", "Ícones da bandeja",
        "O que está tocando", "Relógio e calendário", "Notificações", "Avisos", "Monitores",
        "Dock", "Sobre", "Assistente de configuração", "Novidades", "Logs"]

# Notas de pesquisa: linhas por aba no mod, sem rótulos (somam 266).
LINHAS_POR_ABA = {
    "Aparência": 30, "Sistema": 28, "O que está tocando": 28, "Central de controle": 27,
    "Relógio e calendário": 20, "Esconder": 19, "Apps e ferramentas": 19, "Avisos": 16,
    "Área de trabalho": 14, "Estilo": 9, "Ícones": 9, "Notificações": 9, "Novidades": 9,
    "Assistente de configuração": 5, "Ícones da bandeja": 5, "Sobre": 5, "Animações": 4,
    "Geral": 3, "Posição": 3, "Logs": 2, "Monitores": 1, "Dock": 1}

# Especificação: a linha da Dock. O vidro voltou (decisão 0006, issue 128).
REMOVIDAS = {"dock:0"}
VIDRO = {"pref:LiquidGlass", "pref:GlassTranslucent", "pref:GlassLight", "pref:Frosted",
         "slider:16"}

# Especificação, tabela de controles deslizantes: chave -> (mín, máx, padrão[, passo]).
FAIXAS = {
    "islandSize": (70, 150, 100), "islandIconSize": (70, 150, 100),
    "islandTextSize": (70, 150, 100), "islandGap": (0, 48, 6),
    "islandPillHeight": (70, 130, 100), "islandPillCorners": (0, 100, 100),
    "islandPillEnds": (50, 200, 100), "islandEdge": (0, 100, 100),
    "islandOpacity": (30, 100, 100), "islandPanelSize": (100, 150, 100),
    "islandAutoHideDelay": (2, 50, 8), "islandLineOpacity": (0, 100, 100),
    "islandActivationWidth": (120, 600, 120), "islandNotchCurve": (0, 200, 75),
    "animationsIsland": (50, 200, 125, 10)}

# Chaves que mais de uma linha lê de propósito: as animações empacotadas, e o
# estilo e o tema repetidos no assistente.
CHAVES_COMPARTILHADAS = {"animationsIsland", "islandBar", "islandTheme"}


def textos(t):
    return isinstance(t, dict) and bool(t.get("en")) and bool(t.get("pt"))


def referencias(expr):
    """(tipo, nome) de tudo o que uma condição consulta."""
    if "all" in expr or "any" in expr:
        for parte in expr.get("all", expr.get("any")):
            yield from referencias(parte)
    elif "not" in expr:
        yield from referencias(expr["not"])
    else:
        for tipo in ("pref", "cond", "fact", "choice"):
            if tipo in expr:
                yield tipo, expr[tipo]
                return
        raise AssertionError(f"condição desconhecida: {expr}")


class Catalogo(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.c = json.loads(CAMINHO.read_text(encoding="utf-8"))
        cls.opcoes = cls.c["options"]
        cls.removidas = cls.c["removed"]["options"]
        # As opções próprias da Ilha (a aba Dock) não contam nos números do mod.
        cls.da_ilha = [o for o in cls.opcoes if o.get("origin") == "ilha"]
        cls.do_mod = [o for o in cls.opcoes if o.get("origin") != "ilha"] + cls.removidas
        cls.titulo_aba = {a["id"]: a["title"]["pt"]
                          for a in cls.c["tabs"] + cls.c["removed"]["tabs"]}

    def conta(self, lista, tipo):
        return sum(o["kind"] == tipo for o in lista)

    # --- Contagens ---------------------------------------------------------

    def test_contagens_do_mod_sao_as_da_especificacao(self):
        self.assertEqual(len(self.do_mod), 266)
        self.assertEqual(self.conta(self.do_mod, "toggle"), 162)
        self.assertEqual(self.conta(self.do_mod, "choice"), 46)
        self.assertEqual(self.conta(self.do_mod, "slider"), 25)
        do_mod = [s for s in self.c["sections"] if s.get("origin") != "ilha"]
        self.assertEqual(len(do_mod) + len(self.c["removed"]["sections"]), 30)
        self.assertEqual(len(self.c["tabs"]) + len(self.c["removed"]["tabs"]), 22)

    def test_restam_265_opcoes_do_mod_sem_a_linha_da_dock(self):
        do_mod = [o for o in self.opcoes if o.get("origin") != "ilha"]
        self.assertEqual({o["id"] for o in self.removidas}, REMOVIDAS)
        self.assertEqual(len(do_mod), 265)
        self.assertFalse(REMOVIDAS & {o["id"] for o in self.opcoes})
        self.assertTrue(VIDRO <= {o["id"] for o in self.opcoes})
        self.assertEqual(self.conta(do_mod, "toggle"), 162)
        self.assertEqual(self.conta(do_mod, "choice"), 46)
        self.assertEqual(self.conta(do_mod, "slider"), 25)

    def test_a_aba_dock_e_da_ilha(self):
        # Decisões 0008 e 0009: 28 opções próprias na aba Dock, com os textos nas duas línguas.
        # Gurim OS: mais uma, o visual do Gurim (gurimLook), na aba Aparência.
        gurim = [o for o in self.da_ilha if o["id"] == "pref:GurimLook"]
        self.assertEqual(len(gurim), 1)
        self.assertEqual((gurim[0]["tab"], gurim[0]["key"], gurim[0]["default"]["value"]), ("Look", "gurimLook", 1))
        glass_style = [o for o in self.da_ilha if o["id"] == "choice:GlassStyle"]
        self.assertEqual(len(glass_style), 1)
        self.assertEqual((glass_style[0]["tab"], glass_style[0]["key"], glass_style[0]["default"]["value"]),
                         ("Look", "islandGlassStyle", 1))
        da_dock = [o for o in self.da_ilha if o["tab"] == "Dock"]
        self.assertEqual(len(da_dock), 34)  # Gurim OS: + dockAppMenu, dockAppMenuWidgets, dockBar, dockDropActivate, dockIndicator, dockLabels
        self.assertEqual({o["tab"] for o in da_dock}, {"Dock"})
        self.assertEqual([o["id"] for o in self.opcoes if o["tab"] == "Dock"],
                         [o["id"] for o in da_dock])
        for o in da_dock:
            self.assertTrue(textos(o["description"]), o["id"])
            self.assertRegex(o["key"], r"^dock[A-Z]", o["id"])
        mapa = {o["id"]: o for o in self.da_ilha}
        # A dock vem desligada, e tudo o mais depende dela.
        self.assertEqual(mapa["pref:DockOn"]["default"]["value"], 1)
        self.assertEqual(mapa["pref:DockOn"]["dimming"][0]["when"], {"fact": "dockNoRoom"})
        for ident, o in mapa.items():
            if ident not in ("pref:DockOn", "pref:GurimLook", "pref:GurimAccentText", "pref:LiquidGlassObsProfile", "pref:SearchFiles", "pref:GurimAdaptiveText"):
                self.assertTrue(o["dimming"], f"{ident}: não depende de nada")

    def test_meta_repete_as_contagens_reais(self):
        mod, ilha = self.c["meta"]["mod"], self.c["meta"]["ilha"]
        self.assertEqual((mod["options"], mod["toggles"], mod["choices"], mod["sliders"]),
                         (266, 162, 46, 25))
        self.assertEqual((mod["rows"], mod["labels"], mod["prefs"], mod["followsRows"]),
                         (291, 25, 205, 126))
        self.assertEqual((ilha["options"], ilha["tabs"], ilha["sections"]), (307, 22, 36))

    def test_linhas_por_aba_batem_com_as_notas_de_pesquisa(self):
        por_aba = Counter(self.titulo_aba[o["tab"]] for o in self.do_mod)
        self.assertEqual(dict(por_aba), LINHAS_POR_ABA)

    # --- Abas, seções e ordem ----------------------------------------------

    def test_abas_na_ordem_do_mod_sem_a_dock(self):
        self.assertEqual([a["title"]["pt"] for a in self.c["tabs"]], ABAS)

    def test_toda_opcao_tem_aba_e_secao_que_existem(self):
        aba_da_secao = {s["id"]: s["tab"] for s in self.c["sections"]}
        abas = {a["id"] for a in self.c["tabs"]}
        for o in self.opcoes:
            self.assertIn(o["tab"], abas, f"{o['id']}: opção sem aba")
            self.assertEqual(aba_da_secao.get(o["section"]), o["tab"],
                             f"{o['id']}: seção fora da aba")

    def test_opcoes_na_ordem_das_abas_e_das_linhas_do_mod(self):
        ordem_aba = {a["id"]: i for i, a in enumerate(self.c["tabs"])}
        posicoes = [(ordem_aba[o["tab"]], o["order"]) for o in self.opcoes]
        self.assertEqual(posicoes, sorted(posicoes))

    # --- Chaves e identificadores -------------------------------------------

    def test_nenhum_identificador_repetido(self):
        repetidos = [i for i, n in Counter(o["id"] for o in self.do_mod).items() if n > 1]
        self.assertEqual(repetidos, [])

    def test_nenhuma_chave_repetida(self):
        for o in self.opcoes:
            self.assertNotRegex(o["key"] or "", r"\W", f"{o['id']}: chave não é um nome")
        chaves = Counter(o["key"] for o in self.opcoes if o["key"])
        chaves.update(p["key"] for p in self.c["otherKeys"] if p["key"])
        repetidas = {k for k, n in chaves.items() if n > 1} - CHAVES_COMPARTILHADAS
        self.assertEqual(repetidas, set())

    # --- Conteúdo de cada tipo ----------------------------------------------

    def test_chaves_tem_chave_padrao_e_nome_nas_duas_linguas(self):
        for o in self.opcoes:
            if o["kind"] != "toggle":
                continue
            self.assertTrue(o["key"] or o.get("storage"), f"{o['id']}: sem chave")
            self.assertIn(o.get("storage", "int"), self.c["meta"]["storageKinds"], o["id"])
            self.assertIsInstance(o["default"]["value"], int, o["id"])
            self.assertTrue(textos(o["name"]), f"{o['id']}: sem nome")

    def test_escolhas_tem_todos_os_valores_com_textos(self):
        for o in self.opcoes:
            if o["kind"] != "choice":
                continue
            valores = o["choice"]["options"]
            self.assertEqual(len(valores), o["choice"]["count"], o["id"])
            self.assertGreaterEqual(len(valores), 2, o["id"])
            self.assertEqual(len({v["value"] for v in valores}), len(valores), o["id"])
            for v in valores:
                self.assertTrue(v["en"] and v["pt"], f"{o['id']}: valor sem texto")
            self.assertTrue(textos(o["name"]), f"{o['id']}: sem nome")
            guarda = o["choice"]["storage"]
            self.assertIn(guarda, self.c["meta"]["storageKinds"], o["id"])
            if guarda == "int":
                # O padrão tem de ser um valor que a Ilha oferece.
                self.assertTrue(o["key"], f"{o['id']}: sem chave")
                oferecidos = {v["value"] for v in valores if "status" not in v}
                self.assertIn(o["default"]["value"], oferecidos, f"{o['id']}: padrão")

    def test_controles_deslizantes_tem_faixa_padrao_e_passo(self):
        for o in self.opcoes:
            if o["kind"] != "slider":
                continue
            s = o["slider"]
            self.assertLess(s["min"], s["max"], o["id"])
            self.assertTrue(s["min"] <= s["default"] <= s["max"], o["id"])
            self.assertGreater(s["step"], 0, o["id"])
            self.assertEqual((s["max"] - s["min"]) % s["step"], 0, o["id"])
            self.assertTrue(o["key"], f"{o['id']}: sem chave")
            self.assertTrue(textos(o["name"]), f"{o['id']}: sem nome")

    def test_faixas_batem_com_a_tabela_da_especificacao(self):
        por_chave = {o["key"]: o["slider"] for o in self.opcoes if o["kind"] == "slider"}
        for chave, esperado in FAIXAS.items():
            s = por_chave[chave]
            self.assertEqual((s["min"], s["max"], s["default"]), esperado[:3], chave)
            if len(esperado) > 3:
                self.assertEqual(s["step"], esperado[3], chave)

    def test_so_as_13_linhas_sem_descricao_no_mod_ficam_sem(self):
        sem = [o["id"] for o in self.opcoes if not o["description"]]
        self.assertEqual(len(sem), 13, sem)
        for o in self.opcoes:
            if o["description"]:
                self.assertTrue(textos(o["description"]), o["id"])

    # --- Regras que esmaecem -------------------------------------------------

    def test_toda_opcao_que_o_mod_esmaece_tem_regra(self):
        com_regra = {o["id"] for o in self.opcoes if o["dimming"]}
        com_regra |= {"pref:" + p["pref"] for p in self.c["otherKeys"] if p["dimming"]}
        faltam = set(self.c["meta"]["dimmedInMod"]) - com_regra - REMOVIDAS
        self.assertEqual(faltam, set())

    def test_casos_tem_condicao_motivo_e_alvo_validos(self):
        meta = self.c["meta"]
        vivas = {o.get("pref") for o in self.opcoes} | {p["pref"] for p in self.c["otherKeys"]}
        escolhas = {o["id"].split(":")[1] for o in self.opcoes if o["kind"] == "choice"}
        nomes = {"pref": vivas, "cond": set(meta["conditions"]), "fact": set(meta["facts"]),
                 "choice": escolhas}
        exprs = [(f"condição {n}", c["expr"]) for n, c in meta["conditions"].items()]
        for o in self.opcoes + self.c["otherKeys"]:
            ident = o.get("id") or o["pref"]
            for caso in o["dimming"]:
                exprs.append((ident, caso["when"]))
                if o.get("origin") != "ilha":
                    self.assertTrue(caso["line"], f"{ident}: caso sem linha do código")
                if caso["reason"] is None:
                    self.assertTrue(caso.get("note"), f"{ident}: sem motivo e sem explicação")
                else:
                    self.assertTrue(textos(caso["reason"]), f"{ident}: motivo incompleto")
                alvo = caso["target"]
                if alvo and alvo["kind"] == "pref":
                    self.assertIn(alvo["pref"], vivas, f"{ident}: alvo inexistente")
                    self.assertEqual(caso["change"], {"toggle": alvo["pref"]}, ident)
                if alvo and alvo["kind"] == "choice":
                    self.assertIn(alvo["choice"], escolhas, f"{ident}: alvo inexistente")
        for onde, expr in exprs:
            for tipo, nome in referencias(expr):
                self.assertIn(nome, nomes[tipo], f"{onde}: {tipo} {nome} não existe")

    # --- Disponibilidade ------------------------------------------------------

    def test_toda_opcao_diz_se_funciona_no_nucleo(self):
        estados = set(self.c["meta"]["availabilityStatuses"])
        for o in self.opcoes:
            d = o["availability"]
            self.assertIn(d["status"], estados, o["id"])
            self.assertIn(d["basis"], ("spec", "inferred"), o["id"])
            if d["status"] != "available":
                self.assertTrue(textos(d["reason"]), f"{o['id']}: esmaecida sem motivo")
                self.assertTrue(d["note"], o["id"])

    def test_opcao_sob_item_fora_do_nucleo_tambem_esta_fora(self):
        # Uma linha que só existe por causa de outra não pode funcionar sem ela.
        estado = {o.get("pref"): o["availability"]["status"] for o in self.opcoes}
        for o in self.opcoes:
            for caso in o["dimming"]:
                w = caso["when"]
                if w == {"pref": w.get("pref"), "on": False} and estado.get(w["pref"]) != "available":
                    self.assertNotEqual(o["availability"]["status"], "available",
                                        f"{o['id']} depende de {w['pref']}, que não funciona")

    # --- Remoções -------------------------------------------------------------

    def test_a_linha_da_dock_do_mod_saiu_e_o_vidro_voltou(self):
        self.assertNotIn("dock:0", [o["id"] for o in self.opcoes])
        tema = next(o for o in self.opcoes if o["id"] == "theme:0")
        nomes = [v["pt"] for v in tema["choice"]["options"]]
        self.assertIn("Vidro", nomes)
        self.assertEqual(len(nomes), 8)
        self.assertEqual(self.c["removed"]["themes"], [])
        mapa = {o["id"]: o for o in self.opcoes}
        # As dependências do mod (46011-46133): o vidro esmaece o resto.
        for ident in ("pref:GlassTranslucent", "pref:GlassLight", "slider:16"):
            self.assertEqual([c["target"] for c in mapa[ident]["dimming"]],
                             [{"kind": "pref", "pref": "LiquidGlass"}])
        self.assertIn({"kind": "pref", "pref": "LiquidGlass"},
                      [c["target"] for c in mapa["pref:BarClear"]["dimming"]])
        self.assertIn({"pref": "LiquidGlass", "on": True},
                      mapa["pref:BarClearDesktop"]["dimming"][0]["when"]["any"])
        self.assertTrue(mapa["pref:BarClear"]["follows"])
        # O desfoque: sem equivalente por janela (decisão 0006), com o motivo próprio.
        forca = mapa["slider:16"]["availability"]
        self.assertEqual(forca["status"], "noEquivalent")
        self.assertIn("KWin", forca["reason"]["pt"])
        self.assertEqual(mapa["pref:Frosted"]["dimming"][0]["target"], {"kind": "kwinEffects"})


if __name__ == "__main__":
    if len(sys.argv) > 1 and not sys.argv[1].startswith("-"):
        CAMINHO = Path(sys.argv.pop(1))
    unittest.main(verbosity=1)
