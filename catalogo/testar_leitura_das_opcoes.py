#!/usr/bin/env python3
"""Toda opção disponível no catálogo é lida por alguém em src/.

Uma opção marcada como disponível cuja chave nenhum código lê aparece pronta nas
Configurações e não muda nada (levantamento de 2026-12-01, issues 54-58). Os
comentários e known_options.h (que só declara as chaves) não contam como leitura.
As chaves pill* são montadas no código a partir de ControlCenterModel::pillActionKeys.

Uso: python3 catalogo/testar_leitura_das_opcoes.py
"""
import json
import re
import sys
from pathlib import Path

RAIZ = Path(__file__).resolve().parent.parent

# Disponíveis e ainda sem leitura: cada issue tira as suas daqui ao construir.
AINDA_SEM_LEITURA = set()


def codigo():
    partes = []
    for arquivo in (RAIZ / "src").rglob("*"):
        if arquivo.suffix in (".cpp", ".h", ".qml", ".js") and arquivo.name != "known_options.h":
            partes.append(re.sub(r"//[^\n]*", "", arquivo.read_text(encoding="utf-8", errors="ignore")))
    return "\n".join(partes)


def main():
    catalogo = json.loads((RAIZ / "catalogo" / "catalogo.json").read_text(encoding="utf-8"))
    texto = codigo()
    pills = re.search(r"kPillActionKeys\[\]\s*=\s*\{(.*?)\};", texto, re.S)
    montadas = {"pill" + k[0].upper() + k[1:] for k in re.findall(r'"(\w+)"', pills.group(1))} if pills else set()
    sem_leitura = set()
    for opcao in catalogo["options"]:
        chave = opcao.get("key")
        if not chave or opcao.get("availability", {}).get("status") != "available" or chave in montadas:
            continue
        if not re.search(r"\b" + re.escape(chave) + r"\b", texto):
            sem_leitura.add(chave)
    erros = []
    for chave in sorted(sem_leitura - AINDA_SEM_LEITURA):
        erros.append(f"disponível e sem leitura em src/: {chave} (leia a chave ou marque a opção como notYet)")
    for chave in sorted(AINDA_SEM_LEITURA - sem_leitura):
        erros.append(f"{chave} já é lida ou não está mais disponível: tire-a de AINDA_SEM_LEITURA")
    for erro in erros:
        print(erro)
    return 1 if erros else 0


if __name__ == "__main__":
    sys.exit(main())
