#!/usr/bin/env python3
"""Extrai a tabela de ícones do código do mod e grava catalogo/icones.json.

    python3 catalogo/extrair_icones.py            regrava icones.json
    python3 catalogo/extrair_icones.py --check    falha se o arquivo gravado difere
    python3 catalogo/extrair_icones.py --vendor   baixa para src/icones/fluent os SVG do
                                                  pacote embutido que faltam (usa a rede)

Fonte: kIcons (217 linhas), kOnlineIconPacks e as constantes kGlyph* do mod. O que o mod
não dá (substitutos no pacote embutido e os ícones que as Configurações desenham sem
estarem em kIcons) está nas tabelas manuais abaixo, cada uma com o motivo.
Só biblioteca padrão do Python 3.
"""
import json
import re
import sys
from pathlib import Path

RAIZ = Path(__file__).resolve().parent.parent
MOD = RAIZ / "docs/referencia/mac-island-dock-3.1.1.wh.cpp.md"
SAIDA = RAIZ / "catalogo/icones.json"
CATALOGO = RAIZ / "catalogo/catalogo.json"
EMBUTIDO = RAIZ / "src/icones/fluent"

# O pacote embutido: o mesmo Fluent que o mod baixa, na mesma versão, de onde vêm os nomes.
PACOTE_EMBUTIDO = "fluent"

# Ícones de kIcons sem nome no Fluent, ou cujo nome no Fluent desenha outra coisa: o
# arquivo do Fluent que entra no lugar.
SUBSTITUTOS = {
    "mouse": ("cursor_click", "o Fluent 1.1.343 não tem um mouse de 24 px; o mod deixa o da fonte"),
    "check": ("checkmark", "no Fluent 1.1.343 'check' é um cheque bancário; o mod tem o mesmo erro"),
}

# Glifos que as Configurações desenham (abas e cartões) e que não estão em kIcons: no mod
# saem direto da fonte Segoe Fluent Icons. Código → (nome, arquivo do Fluent, o que é na fonte).
FORA_DA_TABELA = {
    "E8A1": ("style", "oval", "PreviewLink, o ícone da aba Estilo; uma pílula no lugar"),
    "E82F": ("setup", "lightbulb", "Lightbulb, o ícone da aba Assistente de configuração"),
    "E99A": ("ai-usage", "bot", "Robot (kGlyphAiUsage)"),
    "E756": ("commands", "code", "CommandPrompt; o Fluent não tem window_console de 24 px"),
    "E8E4": ("align-left", "text_align_left", "AlignLeft, lado da Barra"),
    "E8E2": ("align-right", "text_align_right", "AlignRight, alinhamento da Barra"),
    "E7B8": ("shelf", "box", "Package, a prateleira"),
}

# Os campos de IconInfo depois do grupo, na ordem da struct (mod: 32607-32626).
CAMPOS = ["ionicons", "lucide", "fluent", "tabler", "phosphor", "material", "bootstrap",
          "iconoir", "heroicons", "emoji", "meteocons", "weathericons"]
# Campo de IconInfo → identificador do pacote aqui.
CAMPO_DO_PACOTE = {"ionicon": "ionicons", "heroicon": "heroicons", "meteocon": "meteocons",
                   "weathericon": "weathericons"}
# Os pacotes da lista (IconPackId), com o valor guardado em islandIconPack, e os dois
# conjuntos só do clima (kWeatherSetMeteocons e kWeatherSetIcons, 33465), com os números
# depois dos da lista; eles são do tipo "weather" e não entram na aba Ícones (33462).
VALOR_DO_PACOTE = {"emoji": 2, "fluent": 3, "ionicons": 4, "lucide": 5, "tabler": 6,
                   "phosphor": 7, "material": 8, "bootstrap": 9, "iconoir": 10,
                   "heroicons": 11, "folder": 12, "meteocons": 13, "weathericons": 14}
NOME_DO_PACOTE = {"fluent": "Fluent", "ionicons": "Ionicons", "lucide": "Lucide",
                  "tabler": "Tabler", "phosphor": "Phosphor", "material": "Material",
                  "bootstrap": "Bootstrap", "iconoir": "Iconoir", "heroicons": "Heroicons",
                  "meteocons": "Meteocons", "weathericons": "Weather Icons"}
# Os conjuntos do clima; os Meteocons são desenhados nas cores deles (DrawWeatherPicture,
# 35010), os outros na cor dos ícones.
DO_CLIMA = {"meteocons": True, "weathericons": False}


def literal(texto):
    """Os literais L"..." vizinhos, juntos, com \\U e \\u resolvidos."""
    junto = "".join(re.findall(r'L"((?:[^"\\]|\\.)*)"', texto))
    return re.sub(r"\\U([0-9A-Fa-f]{8})|\\u([0-9A-Fa-f]{4})|\\x([0-9A-Fa-f]{1,4})",
                  lambda m: chr(int(m.group(1) or m.group(2) or m.group(3), 16)), junto)


def extrair():
    codigo = MOD.read_text(encoding="utf-8")
    linhas = codigo.split("\n")
    inicio = linhas.index("constexpr IconInfo kIcons[] = {")
    fim = linhas.index("};", inicio)
    corpo = re.sub(r"//[^\n]*", "", "\n".join(linhas[inicio + 1:fim]))

    grupos = re.search(r"enum class IconGroup \{([^}]*)\}", codigo).group(1)
    grupos = [g.strip() for g in grupos.split(",") if g.strip() != "Count"]

    icones = []
    for codigo_hex, resto in re.findall(r"\{0x([0-9A-F]{4}),(.*?)\}", corpo, re.S):
        campos = []
        for m in re.finditer(r'IconGroup::(\w+)|nullptr|(?:L"(?:[^"\\]|\\.)*"\s*)+', resto):
            campos.append(m.group(1) if m.group(1) else
                          None if m.group(0) == "nullptr" else literal(m.group(0)))
        nome, grupo, *por_pacote = campos
        valores = dict(zip(CAMPOS, por_pacote + [None] * (len(CAMPOS) - len(por_pacote))))
        emoji = valores.pop("emoji")
        embutido, motivo = valores[PACOTE_EMBUTIDO], None
        if nome in SUBSTITUTOS:
            embutido, motivo = SUBSTITUTOS[nome]
        elif embutido is None:
            sys.exit(f"{nome}: sem nome no pacote embutido e sem substituto registrado")
        icones.append({"code": codigo_hex, "name": nome, "group": grupo,
                       "packs": {p: n for p, n in valores.items() if n},
                       "emoji": emoji, "embedded": embutido, "substitute": motivo})
    sobram = set(SUBSTITUTOS) - {i["name"] for i in icones if i["substitute"]}
    if sobram:
        sys.exit(f"SUBSTITUTOS cita ícones que não precisam de substituto: {sorted(sobram)}")

    # Pacotes online (mod: kOnlineIconPacks, 33478-33512).
    trecho = codigo[codigo.index("constexpr OnlineIconPack kOnlineIconPacks[] = {"):]
    # (Só comentários de linha inteira: as URLs também têm "//".)
    trecho = re.sub(r"(?m)^\s*//[^\n]*", "", trecho[:trecho.index("\n};")])
    pacotes = [{"id": "emoji", "value": VALOR_DO_PACOTE["emoji"], "kind": "emoji",
                "count": sum(1 for i in icones if i["emoji"])}]
    for m in re.finditer(r'\{k\w+,\s*L"([^"]+)",\s*((?:L"[^"]*"\s*)+),\s*L"([^"]+)",\s*'
                         r'&IconInfo::(\w+),\s*L"([^"]+)",\s*L"([^"]+)"\}', trecho):
        pasta, url, final, campo, autor, licenca = m.groups()
        ident = CAMPO_DO_PACOTE.get(campo, campo)
        if ident not in VALOR_DO_PACOTE:
            continue
        pacotes.append({"id": ident, "value": VALOR_DO_PACOTE[ident],
                        "kind": "embedded" if ident == PACOTE_EMBUTIDO
                        else "weather" if ident in DO_CLIMA else "online",
                        "name": NOME_DO_PACOTE[ident], "folder": pasta, "url": literal(url),
                        "ending": final, "by": autor, "license": licenca,
                        # O embutido desenha todos, com os substitutos (o mouse).
                        "count": sum(1 for i in icones if ident in i["packs"]
                                     or (ident == PACOTE_EMBUTIDO and i["embedded"]))})
    for pacote in pacotes:
        if pacote["id"] in DO_CLIMA:
            pacote["colored"] = DO_CLIMA[pacote["id"]]
    pacotes.append({"id": "folder", "value": VALOR_DO_PACOTE["folder"], "kind": "folder"})
    pacotes.sort(key=lambda p: (p["kind"] != "embedded", p["value"]))
    if len(pacotes) != 13:
        sys.exit(f"esperados 13 pacotes (embutido, emoji, oito online, pasta e os dois do clima), "
                 f"lidos {len(pacotes)}")

    constantes = {m.group(1): m.group(2).upper() for m in re.finditer(
        r"constexpr\s+WCHAR\s+(kGlyph\w+)\s*=\s*0x([0-9A-Fa-f]{4})", codigo)}

    codigos = {i["code"] for i in icones}
    extras = [{"code": c, "name": n, "embedded": e, "substitute": motivo}
              for c, (n, e, motivo) in FORA_DA_TABELA.items()]
    repetidos = codigos & set(FORA_DA_TABELA)
    if repetidos:
        sys.exit(f"FORA_DA_TABELA repete códigos de kIcons: {sorted(repetidos)}")

    contagem = {g: sum(1 for i in icones if i["group"] == g) for g in grupos}
    return {
        "meta": {"source": MOD.name, "table": "kIcons", "count": len(icones),
                 "perGroup": contagem, "embeddedPack": PACOTE_EMBUTIDO,
                 "note": "Gerado por extrair_icones.py; não edite à mão."},
        "groups": grupos,
        "packs": pacotes,
        "glyphs": constantes,
        "icons": icones,
        "settingsOnly": extras,
    }


def glifos_do_catalogo(dados):
    """Os códigos que as abas e os cartões das Configurações pedem."""
    catalogo = json.loads(CATALOGO.read_text(encoding="utf-8"))
    pedidos = [t.get("glyph") for t in catalogo["tabs"]]
    pedidos += [o.get("glyph") for o in catalogo["options"]]
    codigos = set()
    for g in pedidos:
        if not g or g == "0":
            continue
        codigos.add(dados["glyphs"][g] if g.startswith("k") else g[2:].upper())
    return codigos


def conferir(dados):
    conhecidos = {i["code"] for i in dados["icons"] + dados["settingsOnly"]}
    soltos = glifos_do_catalogo(dados) - conhecidos
    if soltos:
        sys.exit("glifos do catálogo sem ícone: acrescente em FORA_DA_TABELA: "
                 f"{sorted(soltos)}")


def arquivos_embutidos(dados):
    pacote = next(p for p in dados["packs"] if p["kind"] == "embedded")
    nomes = sorted({i["embedded"] for i in dados["icons"] + dados["settingsOnly"]})
    return pacote, [n + pacote["ending"] for n in nomes]


def baixar(dados):
    import urllib.request
    pacote, arquivos = arquivos_embutidos(dados)
    EMBUTIDO.mkdir(parents=True, exist_ok=True)
    baixados = 0
    for arquivo in arquivos:
        destino = EMBUTIDO / arquivo
        if destino.exists():
            continue
        pedido = urllib.request.Request(pacote["url"] + arquivo,
                                        headers={"User-Agent": "icon-vendor"})
        with urllib.request.urlopen(pedido, timeout=30) as resposta:
            conteudo = resposta.read()
        # Só um desenho SVG pequeno e sem código entra no repositório.
        texto = conteudo.decode("utf-8")
        if not texto.lstrip().startswith("<svg") or "<script" in texto or len(conteudo) > 65536:
            sys.exit(f"{arquivo}: o que veio não é um SVG simples")
        destino.write_bytes(conteudo)
        baixados += 1
    print(f"{baixados} arquivos baixados para {EMBUTIDO} ({len(arquivos)} no pacote embutido)")


def main():
    dados = extrair()
    conferir(dados)
    texto_json = json.dumps(dados, ensure_ascii=False, indent=1) + "\n"
    if "--vendor" in sys.argv:
        baixar(dados)
        return
    if "--check" in sys.argv:
        faltam = [a for a in arquivos_embutidos(dados)[1] if not (EMBUTIDO / a).exists()]
        if faltam:
            sys.exit(f"faltam no pacote embutido ({EMBUTIDO}): {faltam}")
        if not SAIDA.exists() or SAIDA.read_text(encoding="utf-8") != texto_json:
            sys.exit("icones.json difere do que o extrator gera: rode extrair_icones.py")
        print("icones.json confere com o código do mod")
        return
    SAIDA.write_text(texto_json, encoding="utf-8")
    print(f"gravado {SAIDA}")


if __name__ == "__main__":
    main()
