# Traduções

Os textos da Ilha são escritos em português no código; cada outro idioma é um arquivo do Qt Linguist aqui, `ilha_<código>.ts`. O CMake acha os arquivos sozinho, compila cada um e o embute no programa: um idioma novo não precisa de mudança no código.

## Acrescentar um idioma

Os códigos são os dos idiomas do mod: `en`, `zh` (chinês simplificado), `de`, `es`, `ru`, `ja` e `vi`.

1. Copie `ilha_en.ts` para `ilha_<código>.ts` e troque `language="en_US"` pelo idioma (por exemplo `de_DE`).
2. Rode `cmake --build build --target atualizar_traducoes` e traduza cada `<translation>` (o Qt Linguist abre o arquivo). Os textos com `%n` têm as formas de plural do idioma.
3. Recompile. Na aba Geral, o idioma deixa de ficar esmaecido; escolhido, a Ilha reinicia nele, e as datas seguem o idioma.

Os nomes e descrições das opções das Configurações vêm do catálogo (`catalogo/catalogo.json`), que tem os textos do mod em inglês e em português; num idioma sem textos lá, as opções aparecem em inglês.

## Conferência

O teste `traducoes_completas` falha quando um texto novo, ou mudado, fica sem tradução em algum `.ts`, e quando um texto visível em QML está fora de `qsTr()`.
