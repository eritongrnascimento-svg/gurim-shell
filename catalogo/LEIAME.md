# Catálogo de opções

`catalogo.json` descreve todas as abas, seções e opções das Configurações, tiradas do código do mod (versão 3.1.1), mais as opções próprias da Ilha (a aba Dock, decisão 0008). É a fonte para a janela de Configurações, para o armazenamento e para os perfis: quem os constrói não precisa voltar ao código do mod.

## Arquivos

- `catalogo.json`: o catálogo. Gerado; não edite à mão.
- `extrair_catalogo.py`: lê `docs/referencia/mac-island-dock-3.1.1.wh.cpp.md` e regrava o catálogo. Com `--check`, falha se o arquivo gravado difere do que seria gerado.
- `regras_manuais.py`: o que no mod é código e não tabela (regras que esmaecem, escolhas irregulares, padrões que não são um literal), as remoções da especificação e a disponibilidade de cada opção no núcleo. Cada entrada cita a linha do código do mod.
- `novidades.json`: as novidades de cada versão da Ilha, para a aba Novidades, uma lista de linhas por idioma (um idioma sem notas mostra as em inglês). Escrito à mão: acrescente a versão nova no topo a cada lançamento, junto com a `VERSION` do `CMakeLists.txt`.
- `testar_catalogo.py`: confere o catálogo gravado contra os números da especificação. Só biblioteca padrão do Python 3.

```
python3 catalogo/extrair_catalogo.py --check
python3 catalogo/testar_catalogo.py
```

## Tabela de ícones

`icones.json` é a tabela de ícones do mod (`kIcons`, 217 linhas em seis grupos), gerada por `extrair_icones.py` do mesmo jeito que o catálogo; não edite à mão.

- `icons`: cada ícone com `code` (o código na fonte do mod), `name` (o nome do arquivo na pasta do usuário), `group`, `packs` (o nome do ícone em cada pacote online), `emoji`, e `embedded`: o arquivo do pacote embutido (Fluent) que o desenha. Onde o Fluent não tem o ícone, `substitute` diz o motivo da troca.
- `settingsOnly`: os ícones que as abas e os cartões das Configurações pedem e que não estão em `kIcons`, cada um com um substituto no Fluent.
- `packs`: o embutido, emoji, os oito online (pasta, endereço no jsDelivr, autor, licença, quantos dos 217 têm) e a pasta do usuário, com o valor guardado em `islandIconPack`.
- `glyphs`: as constantes `kGlyph*` do mod e seus códigos, para os `glyph` do catálogo.

Os substitutos ficam nas tabelas `SUBSTITUTOS` e `FORA_DA_TABELA` do script. Os SVG do pacote embutido ficam em `src/icones/fluent` (origem e versão em `ORIGEM.md` de lá).

```
python3 catalogo/extrair_icones.py --check     confere a tabela, os glifos do catálogo e os arquivos embutidos (sem rede)
python3 catalogo/extrair_icones.py --vendor    baixa os SVG embutidos que faltam (usa a rede)
```

## Formato

- `tabs`: as 22 abas na ordem do mod, cada uma com `title` (`en`, `pt`) e suas `sections`.
- `sections`: as 33 seções, com a aba e o título; `hasLabel` diz se o título aparece como rótulo.
- `options`: as 293 linhas, na ordem das abas e, dentro de cada aba, na ordem do mod (`order`). As 28 da aba Dock são da Ilha (`"origin": "ilha"`, sem linha do código do mod): ficam em `DA_ILHA`, em `regras_manuais.py`, e é lá que se acrescenta uma opção que o mod não tem.
- `otherKeys`: opções guardadas que não têm linha própria (as da página Monitores, as cores próprias, os entalhes de cada estilo).
- `removed`: o que saiu (a linha de texto da aba Dock do mod e a seção dela), para conferência. O vidro voltou (decisão 0006).
- `meta`: contagens do mod e da Ilha, condições com nome, fatos do sistema, o algoritmo do "Sim, mudar" e notas.

Cada opção tem:

| Campo | Conteúdo |
|---|---|
| `id` | `pref:<nome>`, `choice:<nome>`, `slider:<número>` ou `<tipo>:<valor>` para linhas especiais |
| `kind` | `toggle` (chave), `choice` (escolha), `slider` (controle deslizante) ou um tipo especial (`style`, `theme`, `place`, `appPlaces`, `order`, `profiles`, `monitors`, `lyricsApps`, `shortcut`, `icons`, `about`, `logs`, `whatsNew`, `setup`) |
| `tab`, `section`, `order` | onde a linha fica |
| `follows` | a linha fica sob a opção anterior, da qual depende |
| `key`, `default` | a chave de armazenamento com o nome do mod e o valor padrão, com a linha do código |
| `storage` | como o valor é guardado, um dos tipos de `meta.storageKinds`: `int`, `text`, `packed` (animações empacotadas, ver `storageNote`), `intPerStyle` (duas chaves em `keys`), `action` (botões, nada guardado) ou `none`. Nas escolhas fica em `choice.storage`; nas demais linhas, sem o campo, é um inteiro em `key` |
| `name`, `description` | textos do mod em `en` e `pt`; `null` onde o mod não tem |
| `choice.options` | valores da escolha na ordem mostrada: `value` (o que é guardado), `en`, `pt` |
| `slider` | `min`, `max`, `default`, `step`, `unit` |
| `dimming` | regras que esmaecem a opção por causa de outras opções |
| `availability` | se a opção funciona no núcleo |

### Regras que esmaecem (`dimming`)

Lista ordenada de casos. A opção fica esmaecida quando a condição `when` de algum caso vale; o primeiro que vale dá o motivo (`reason`), a opção a que o motivo leva (`target`) e o que "Sim, mudar" faz (`change`). O algoritmo completo do "Sim, mudar" está em `meta.applyNeeds`.

Condições: `{"pref": P, "on": true|false}`, `{"pref": P, "eq"|"ne"|"gt": n}` (P é o nome da opção no mod, campo `pref` das opções e de `otherKeys`), `{"choice": C, "eq": n}`, `{"cond": nome}` (definida em `meta.conditions`), `{"fact": nome}` (estado do sistema, em `meta.facts`), `{"all": [...]}`, `{"any": [...]}`, `{"not": ...}`.

Um caso com `note` registra algo que o mod faz e os dados não exprimem por inteiro (por exemplo, uma opção esmaecida sem motivo).

### Disponibilidade (`availability`)

`status`: `available` (funciona no núcleo), `notYet` (item fora do núcleo: esmaecida com "Ainda não disponível") ou `noEquivalent` (esmaecida com "Sem equivalente no Plasma"). `basis` é `spec` quando a especificação nomeia o item e `inferred` quando a classificação é de quem fez o levantamento e ainda precisa de confirmação. Um valor de escolha indisponível dentro de uma escolha disponível traz seu próprio `status`.

A opção fica esmaecida se `availability.status` não é `available` ou se algum caso de `dimming` vale.
