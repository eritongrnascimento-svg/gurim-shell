# Ilha

Uma ilha no topo da tela para o KDE Plasma: uma pílula com relógio, notificações, mídia e ícones da bandeja. É uma réplica, para o Plasma, da ilha do mod **Mac Island & Dock by caliberda** (Windhawk, versão 3.1.1), com o vidro (o desfoque é o do KWin) e uma dock na borda de baixo.

![Capa da Gurim Shell mostrando a Central de Controle](docs/imagens/capturas/capa-gurim-shell.webp)

Com os padrões, no estilo Fixo com três entalhes (cada imagem mostra a faixa do topo de uma tela de 2560 px cortada em duas: a metade esquerda em cima e a direita embaixo):

![A Ilha com os padrões: três entalhes pretos no topo da tela](docs/imagens/ilha.png)

Com o vidro ligado, os entalhes ficam translúcidos e desfocam o que está atrás:

![A Ilha com o vidro ligado](docs/imagens/ilha-vidro.png)

## Capturas da Gurim Shell

Renderizações da interface feitas pelo teste visual fora da sessão do usuário; rede, áudio e dispositivos usam dados simulados.

![Central de Controle da Gurim Shell no tema escuro com papel de parede Gaturamo](docs/imagens/capturas/gurim-shell-central-escuro.webp)

![Central de Controle da Gurim Shell no tema claro](docs/imagens/capturas/gurim-shell-central-claro.webp)

## O que ela oferece hoje

- **Três estilos:** a pílula solta (Ilha), a Barra de ponta a ponta e o Fixo, que reserva uma faixa no topo como um painel. Em qualquer um a ilha pode se dividir em até três entalhes colados à borda (esquerda, meio e direita), e encolher numa linha fina quando não está em uso.
- **Itens da pílula:** relógio e data, calendário com eventos e feriados, clima, o que está tocando (capa, título, botões e visualizador), notificações, ícones da bandeja, uso de CPU, memória e rede, áreas de trabalho, lixeira, microfone, área de transferência, anotações, tarefas, atalhos, timer (com cronômetro, Pomodoro e alarmes), lançador de apps, pastas, pendrives, privacidade (microfone e câmera em uso), botão de tema e botão de energia.
- **Painéis:** cada item abre o seu painel sob ele. A Central de controle reúne Wi-Fi, Bluetooth, "Não incomodar", brilho, som com mixer por aplicativo, modo de energia e os quadrados que você escolher.
- **Notificações:** a ilha mostra os avisos com o ícone do app, a foto de quem enviou e a resposta embutida, e guarda a lista no sino. Por padrão ela assume o serviço de notificações no lugar do Plasma (veja abaixo).
- **Aparência:** temas de cor, cores próprias, vidro com o desfoque do KWin, pacotes de ícones (o embutido, emojis, oito baixados da internet e a sua própria pasta) e as animações de mola do mod.
- **Configurações:** uma janela com 21 abas e cerca de 260 opções, com perfis, backup, um assistente opcional e os textos em português e inglês. As opções ficam em `~/.config/ilharc`, com os nomes de chave do mod.

### As Configurações

As abas principais, com os padrões. No alto de cada uma fica a miniatura da ilha, onde se arrastam os itens de um entalhe para outro.

| | |
|---|---|
| **Geral:** perfis, backup e idioma ![Aba Geral](docs/imagens/configuracoes-geral.png) | **Estilo:** Ilha, Fixa ou Barra, e os entalhes ![Aba Estilo](docs/imagens/configuracoes-estilo.png) |
| **Aparência:** cores, opacidade e vidro ![Aba Aparência](docs/imagens/configuracoes-aparencia.png) | **Ícones:** os pacotes ![Aba Ícones](docs/imagens/configuracoes-icones.png) |
| **Central de controle:** os botões dela na pílula ![Aba Central de controle](docs/imagens/configuracoes-central.png) | **Notificações:** quem cuida delas e como aparecem ![Aba Notificações](docs/imagens/configuracoes-notificacoes.png) |

Os padrões não são os do mod: a Ilha vem no estilo Fixo com três entalhes e com boa parte dos itens ligados.

### O que ela muda no seu sistema

- **Notificações do Plasma.** Com "A ilha cuida das notificações e dos sons" ligada (o padrão), a Ilha toma o serviço de notificações. Para isso ela reinicia o plasmashell uma vez, e os painéis somem por alguns segundos. Desligar a opção ou desinstalar devolve o serviço ao Plasma, com outro reinício; se a bandeja do sistema estiver sem o miniaplicativo de Notificações, a Ilha o recoloca. Se a Ilha cair, ninguém mostra notificações até ela voltar.
- **Painéis do Plasma.** A dock vem ligada e, com ela, a Ilha guarda e remove todos os painéis do Plasma, de qualquer borda e monitor, o que reinicia o plasmashell. Para tê-los de volta, desligue "Mostrar a dock" ou "Tirar os painéis do Plasma" na aba Dock; desinstalar também os devolve. Se a Ilha não abrir, rode `~/.local/bin/ilha --restaurar-painel`.
- **Rede.** Numa instalação nova ela baixa o pacote de ícones padrão (de cdn.jsdelivr.net). O clima só é buscado depois que você escolhe a cidade no painel dele. As letras das músicas (lrclib.net) vêm desligadas.
- **Atalhos.** Ela registra atalhos globais no KDE, como Meta+N para as notificações.

Ela não liga, desliga nem configura efeitos do KWin, e não grava no `kwinrc`.

### O que não foi conferido

Atualizar pacotes pelo PackageKit, o uso com mais de um monitor, o início da sessão com a Ilha assumindo as notificações e a desinstalação só foram exercitados por testes automáticos, não numa sessão de verdade. 

## Instalar

Requisitos: sessão Wayland do Plasma 6.6 ou mais novo (Qt 6.10, KDE Frameworks 6.24).

```sh
./instalar.sh
```

O script:

1. identifica a distribuição (Arch e derivadas, Fedora, openSUSE, Debian, Ubuntu e KDE neon), lista os pacotes que faltam e pergunta antes de usar `sudo` para instalá-los;
2. para, dizendo a versão encontrada e a mínima, se o Qt ou o KDE Frameworks forem antigos demais;
3. compila e instala em `~/.local`, sem root;
4. liga o início automático com a sessão (`ilha.service`, do systemd do usuário), que reinicia a Ilha se ela travar.

A compilação da instalação fica em `build/instalacao`; para usar outra pasta, defina `ILHA_DIR_COMPILACAO`.

Para remover tudo o que foi instalado:

```sh
./instalar.sh --desinstalar
```

Outras opções: `./instalar.sh --ajuda`.

Fora de uma sessão Wayland a Ilha encerra com uma mensagem e não é reiniciada.

## Desenvolver

Um comando configura, compila e roda todos os testes:

```sh
cmake --workflow --preset testes
```

A compilação fica em `build/`, ignorada pelo git. Os testes não abrem janelas nem tocam a sessão: rodam fora da tela, e os de D-Bus em um barramento privado sem nenhum serviço real.

| Pasta | O que há |
|---|---|
| `src/modelo/` | Modelo da ilha: descreve a cena, sem desenhar nem falar com o sistema |
| `src/molas/` | Molas: a função de mola do mod e as constantes de animação |
| `src/desenho/` | Componentes Qt Quick e a fonte Inter embutida |
| `src/fontes/` | Fontes do sistema: um adaptador por assunto, sobre D-Bus |
| `src/armazenamento/` | Armazenamento: as opções em `~/.config/ilharc`, com os nomes de chave do mod |
| `src/catalogo/` e `catalogo/` | O catálogo das opções: extraído do código do mod por `catalogo/extrair_catalogo.py`, com os padrões próprios em `catalogo/regras_manuais.py` |
| `src/icones/` | Os pacotes de ícones: o embutido e os baixados |
| `src/agendas/` | As agendas do calendário |
| `src/idioma/` e `traducoes/` | Os textos em inglês, traduzidos à mão |
| `src/aplicativo/` | As ligações entre as opções, as fontes do sistema e o modelo |
| `src/kwin/` | O script do KWin que relata as janelas à Ilha |
| `src/plasmashell/` | O script que recoloca Notificações na bandeja do Plasma |
| `tests/armazenamento/` | Testes do armazenamento, sempre em pasta temporária |
| `src/main.cpp` | O aplicativo: superfície layer-shell e região de entrada |
| `tests/cena/` | Testes da cena |
| `tests/imagem/` | Testes de imagem, desenhada fora da tela |
| `tests/adaptadores/` | Testes de adaptador contra serviços simulados em barramento D-Bus privado |
| `tests/aplicativo/` | O executável visto de fora |
| `tests/instalador/` | `instalar.sh` em uma pasta pessoal temporária, com `sudo` e gerenciadores de pacotes substituídos |

Para acrescentar um teste, crie uma pasta em `tests/`, inclua-a em `tests/CMakeLists.txt` e use `ilha_add_test` ou `ilha_add_dbus_test` (documentadas nesse arquivo), com `ILHA_TEST_MAIN` ou `ILHA_DBUS_TEST_MAIN` de `tests/apoio/teste.h`. Testes que não são em C++ entram com `add_test`.

As decisões de projeto estão em `docs/adr/` e os termos em `GLOSSARY.md`.

## Licença e créditos

GPL-3.0; veja `LICENSE`.

Esta **Gurim Shell** é um fork da **Ilha para KDE Plasma**, criada por Heber Freitas. Essa Ilha é uma adaptação para Plasma do mod **Mac Island & Dock**, criado por caliberda para Windhawk. Portanto, a linhagem é: Mac Island & Dock (caliberda) → Ilha para KDE Plasma (Heber Freitas) → Gurim Shell / Ilha do Gurim. O código derivado mantém a licença GPL-3.0 e os avisos de copyright aplicáveis. A página oficial do mod original é https://windhawk.net/mods/mac-island-dock; o cabeçalho do mod identifica caliberda como autor e preserva o crédito de m417z pelo trecho derivado de “Taskbar tray auto-hide”.

Este snapshot é a fonte da série **0.3.0**, empacotada pelo Gurim OS como **0.3.0~gurim6**. O manifesto da ISO Gurim OS 0.5.5 e o sistema em que ela foi conferida registram essa mesma versão. O pacote identifica a base Git `9f6e79e` mais alterações locais; o build não gravou um hash completo da árvore-fonte, então a correspondência exata binário/fonte não é reproduzível apenas pelo metadado do pacote.

A fonte Inter, embutida em `src/desenho/fontes/`, é distribuída sob a SIL Open Font License 1.1 (`src/desenho/fontes/LICENSE.txt`).
