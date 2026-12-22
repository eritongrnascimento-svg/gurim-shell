"""Confere que todo texto visível da Ilha tem tradução em cada idioma de traducoes/.

1. Roda o lupdate sobre src/ numa cópia de cada traducoes/ilha_<código>.ts: um texto novo,
   ou mudado, sem tradução faz o teste falhar e aparece na lista.
2. Procura nos arquivos QML e JS textos soltos, fora de qsTr(), que parecem visíveis.

Uso: conferir_traducoes.py <lupdate> <raiz do projeto>
Para acrescentar os textos novos aos .ts: cmake --build build --target atualizar_traducoes
"""
import glob
import os
import re
import shutil
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET

lupdate, raiz = sys.argv[1], sys.argv[2]
fonte = os.path.join(raiz, 'src')
falhas = []

with tempfile.TemporaryDirectory() as pasta:
    for ts in sorted(glob.glob(os.path.join(raiz, 'traducoes', 'ilha_*.ts'))):
        copia = os.path.join(pasta, os.path.basename(ts))
        shutil.copy(ts, copia)
        subprocess.run([lupdate, '-silent', '-locations', 'none', '-no-obsolete',
                        '-extensions', 'cpp,h,qml,js', fonte, '-ts', copia], check=True)
        for contexto in ET.parse(copia).getroot().iter('context'):
            nome = contexto.find('name').text
            for mensagem in contexto.iter('message'):
                traducao = mensagem.find('translation')
                vazia = not (traducao.text or '').strip() and not any(
                    (f.text or '').strip() for f in traducao.iter('numerusform'))
                if traducao.get('type') == 'unfinished' or vazia:
                    falhas.append('%s: sem tradução [%s] %r' % (os.path.basename(ts), nome,
                                                                 mensagem.find('source').text))

# Textos em QML e JS fora de qsTr(): os que têm espaço, acento ou começam com maiúscula.
LITERAL = re.compile(r'"((?:[^"\\]|\\.)*)"')
# O que não é texto visível: nomes de marca e símbolos, e nomes usados como identificador.
PERMITIDOS = {'Bluetooth', '×', '  ×', 'Discover',
              # as pastas de contêiner e de programa da grade (desenho/pastas.js)
              'Wine', 'Bottles', 'Steam', 'Lutris', 'Heroic', 'Heroic Games', 'Android', 'Distrobox', 'Toolbox',
              'DaVinci Resolve', 'itch.io', 'GameHub', 'Minigalaxy'}
for arquivo in sorted(glob.glob(os.path.join(fonte, 'desenho', '*.qml')) + glob.glob(os.path.join(fonte, 'desenho', '*.js'))):
    anterior = ''
    for numero, linha in enumerate(open(arquivo, encoding='utf-8'), 1):
        codigo = linha.strip()
        continua_qstr = codigo.startswith('+ "') and 'qsTr(' in anterior
        anterior = linha if not continua_qstr else anterior
        if codigo.startswith(('//', 'import', 'console.')) or 'objectName' in codigo or continua_qstr:
            continue
        for m in LITERAL.finditer(linha):
            texto, antes = m.group(1), linha[:m.start()]
            if '//' in antes and antes.count('"') % 2 == 0:
                break  # o resto da linha é comentário
            if not re.search(r'[A-Za-zÀ-ú]', texto) or texto in PERMITIDOS or texto.startswith(' ('):
                continue  # separadores, símbolos e filtros de arquivo
            if re.search(r'(qsTr|abreAba)\(\s*$', antes):
                continue  # já traduzido, ou o identificador de uma aba
            if re.match(r'\s*:', linha[m.end():]) or re.search(r'[!=]==\s*$', antes):
                continue  # chave de objeto, ou valor comparado
            if ' ' in texto or re.search(r'[À-ú…“”]', texto) or re.fullmatch(r'[A-Z][a-z]+', texto):
                falhas.append('%s:%d: texto fora de qsTr(): %r' % (os.path.relpath(arquivo, raiz), numero, texto))

for falha in falhas:
    print(falha)
if falhas:
    print('%d texto(s) sem tradução. Rode o alvo atualizar_traducoes e traduza os .ts.' % len(falhas))
    sys.exit(1)
print('traduções: tudo certo')
