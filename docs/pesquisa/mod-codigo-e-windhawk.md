# O mod e o Windhawk

Complementa a especificação do núcleo (`.scratch/nucleo-da-ilha/spec.md`), que já traz as medidas, as cores, as molas e a tabela de números de linha. Os números de linha são do arquivo `docs/referencia/mac-island-dock-3.1.1.wh.cpp.md`.

## Como o Windhawk carrega o mod
- Um mod é um arquivo C++ compilado como DLL e carregado nos processos que batem com `@include`. Ciclo de vida: `Wh_ModInit`, `Wh_ModAfterInit`, `Wh_ModSettingsChanged`, `Wh_ModBeforeUninit`, `Wh_ModUninit`.
- Este mod declara `windhawk.exe` e `explorer.exe`. A ilha roda como "tool mod": um processo `windhawk.exe -tool-mod` próprio, com suas janelas (121509-121622). A parte no `explorer.exe` cuida só da barra de tarefas e da dock.
- As configurações do Windhawk (bloco YAML, 1237-2042) são quase todas da dock. Da ilha há só três: `showIsland`, `calendarIcs` (lista de agendas) e `windowsHideTray`.
- A ilha guarda suas próprias opções no armazenamento local do Windhawk (`Wh_GetIntValue` / `Wh_SetIntValue`, texto com `Wh_Get/SetStringValue`), em chaves planas, e arquivos em `Wh_GetModStoragePath`.

## Como o mod desenha
- Direct2D e DirectWrite sobre janelas Win32 em camadas, sem conjunto de controles (28735-28748, 28842).
- Uma janela por `Island`; uma `Island` por entalhe (até 3, 42729) e por monitor extra (120210-120273). Cada painel é uma janela própria (30973).
- A janela de Configurações é uma segunda instância de `ControlPanel`, desenhada à mão (74445, 30984-30991, 111864).

## Tabelas das Configurações
Não há uma tabela única:
- `kSpecs[]` (81391-81819): linhas `{kind, value, section, follows}`; só disposição. `follows` (126 linhas) mantém uma linha sob sua opção-mãe.
- `SettingKind` (46455-46487); `SettingSection`, 30 valores (43025-43062); `SettingTab`, 22 valores (43072-43096); mapa seção→aba (43103-43114); ícones das abas (43116-43122); títulos das abas (80624-80648).
- `kIslandPrefs[]` (41510-41988): 205 linhas `{pref, chave, ícone, inglês, português}`.
- `ChoiceId`, 46 (43132-43215), com `ChoiceCount` (43293), `ChoiceOption` (43431), `ChoiceValue` (43693), como funções com switch.
- `kIslandSliders[25]` `{mín, máx, usual, passo}` (84083-84122); mapa controle→opção (84401-84431).
- Descrições a partir de 79321. Padrões das chaves: segundo argumento de `Wh_GetIntValue` em `LoadSettings` (120743 em diante).
- Esmaecer é código, não dado: `DisabledIndex` chama `PrefDisabled`, `ChoiceDisabled`, `SliderDisabled` (85819-85847); motivo em `DisabledReason` (85142), alvo em `DisabledTarget` (85564); "aplicar o que precisa" em 85883-85975.

Linhas por aba (sem rótulos): Aparência 30, Sistema 28, O que está tocando 28, Central de controle 27, Relógio e calendário 20, Esconder 19, Apps e ferramentas 19, Avisos 16, Área de trabalho 14, Estilo 9, Ícones 9, Notificações 9, Novidades 9, Assistente 5, Ícones da bandeja 5, Sobre 5, Animações 4, Geral 3, Posição 3, Logs 2, Monitores 1, Dock 1.

Vidro: prefs `LiquidGlass`, `GlassTranslucent`, `GlassLight`, `Frosted`, e o controle 16 (desfoque) saem. `BarClear` e `BarClearDesktop` ficam.

## Sombra
Fora do vidro, a ilha e os painéis não têm sombra. A palavra "shadow" aparece em 136 linhas do arquivo, todas em um destes três lugares:
- **Barra de tarefas transparente do Windows** (parte da dock, no `explorer.exe`): 648, 1256, 3343, 4600-4622, 4801-4868, 6461-6595, 6966-6986, 7169-7171, 8192-8366, 9541.
- **Vidro com "Luz e sombra como no macOS 27"** (`islandGlassLight`, removido): a sombra é feita em `GlassLayer::UpdateShadow` (30249-30322) e só é chamada com a luz ligada (`if (m_light)`, 29939-29941); o resto do vidro com luz está em 29049-29735. Textos da opção e suas traduções: 168, 560, 835, 2512-2513, 15843 a 24138, 41906, 80007.
- Um comentário sobre o espaçamento dos pontos do komorebi (106006), sem desenho.

O desenho de um painel sem vidro é só o preenchimento e a borda (31580-31593): `FillRoundedRectangle` com a cor de fundo e um traço de 1 px, meio pixel para dentro, com `Fg(0.10 × EdgeAmount())`. O mesmo vale para a pílula (108764-108775), o aviso (107475-107482) e a bolha da dica (117170-117181). As janelas são `WS_EX_LAYERED` sem `CS_DROPSHADOW` (14668, 30973, 102507, 107452, 117093); os painéis sob a ilha são criados em `Panel::Create` (30970-30982) como `WS_POPUP` em camadas, sem moldura. O `DwmExtendFrameIntoClientArea` de 31002 está em `Panel::CreateWindowed` (30984-31026), que cria uma janela comum (`WS_OVERLAPPEDWINDOW`) com Mica: é a janela de Configurações, cuja moldura e sombra são as do Windows (na Ilha, as do KWin).

## Cores e aparência
- Conjuntos de cores em `ApplyThemeIndex` (3188-3259); `islandTheme` é limitado a 0-7 ao ler (3182). A troca mistura a partir das cores à mostra (3253) em `kThemeChangeSeconds` = 0,45 s (3262), com curva cúbica de entrada e saída (3276-3277); ao iniciar não há mistura (`LoadTheme`, 3180-3185, com `blend` falso por padrão), nem ao montar a aparência de um perfil opção por opção (`ApplyThemeIndex(false)`, 99302 e 99655, com o motivo em 99652-99654); as demais chamadas misturam (97679, 97762, 98089, 98827, 101190, 103085). A duração passa por `AnimationSeconds(…, true)` (2956-2962): zero com as animações em "parciais" ou "nenhuma", e dividida pela velocidade.
- A opacidade vale só para o fundo (`Bg`, 2765-2769); textos e ícones não mudam. As bolhas usam `BgSolid` (2773-2776), sem a opacidade.
- Cores próprias: chaves e padrões em 2815-2818, lidas com máscara de 24 bits (2833). Difíceis de ler: contraste WCAG abaixo de 3 para o texto e de 2 para os ícones (2851-2884); o aviso substitui o nome na linha "Cores próprias" (86712-86715).
- Cor do app da frente (3240-3251): fundo × 0,55, texto branco, ícones brancos sobre cor escura (luminância abaixo de 0,25) ou a cor clareada em 45%.
- Tema claro: `Fg` escurece textos e ícones desenhados com opacidade a partir de 0,35 (2745-2753). A Ilha ainda não desenha textos esmaecidos na pílula, então isso não foi levado.
- Medidas: altura `kPillHeight × PillHeightScale() × escala` e espaço nas pontas `kIslandPadding × escala × islandPillEnds` (105126-105132); raio `metade do menor lado × islandPillCorners`, voltando ao total na linha (108687-108696); ícones `escala × islandIconSize` (74984-74986); textos `escala × islandTextSize` (104962).
- Realce sob o mouse (109073-109085): 4 px para dentro da pílula, 2 além do item de cada lado, pontas redondas, `Fg(0.16)`. Na linha minimizada a borda ganha mais 0,3 de opacidade (108763-108764).
- Dica (117013-117193): bolha a `kGearBubbleGap` (6) da pílula, centrada no item, texto com 12 de cada lado e 5 em cima e embaixo, altura mínima 26, quebra em 320; entra em 0,3 s e sai em 0,15 s (27736-27737). A dica do relógio aparece mesmo com `islandTips` desligado (117014).

## Itens, grupos e painéis
- `IslandItem` (14993-15100), 61 membros. `PillGroup` (41992-42068) é a unidade ordenável: 62 grupos, incluindo os botões `Action*` da Central, e até 8 separadores (42077).
- 26 classes de painel (37336-72955).
- Estilo: `islandBar` 0 Ilha, 1 Barra, 2 Fixo.

## Perfis
- `profiles`: texto, uma linha `id<TAB>nome` por perfil (98425-98456). `profileActive`, `profileNextId` inteiros. Cada perfil em `profile<id>` (98422), uma linha por valor: `i<nome>=<inteiro>` ou `s<nome>=<texto escapado>` (98473-98553). Textos por perfil em `kProfileTexts` (98507-98514): `islandOrder`, `appPlaces`, `controls`, `trayPinned` e outros.

## Ícones
- `kIcons[]` (32627-33315): 217 linhas `{código, nome, grupo, nomes por pacote…, emoji}`. Grupos: Botões 67, Estado 59, Controles 31, Outros 25, Pílula 24, Mídia 11.
- Pacotes online: SVG baixados do jsDelivr (33478-33512).

## O que as capturas de tela mostram
Mostram a configuração de um usuário (vidro ligado, curva a 100%), não os padrões. Pílula, Barra e entalhes medidos em pixels; o resto estimado a olho.
- **Pílula**: cápsula `#000` de cerca de 610×30, pontas totalmente redondas, sem sombra, borda de 1 px mais clara. Ícones de contorno fino, branco; texto ~13 px; espaços de 20-28 px entre itens; ~22 px nas pontas.
- **Barra**: faixa preta de 28 px, colada ao topo, quadrada, itens à direita.
- **Três entalhes**: abas pretas de 30 px coladas em y=0; cada lado livre tem uma curva côncava para a borda de cima (12-20 px mais larga no topo) e canto de baixo convexo de 8-10 px.
- **Configurações**: fundo ~`#0E0E0E`; cartões `#1B1B1B`, raio ~6, borda fina; barra lateral ~290 px com campo de busca em pílula e linhas de ícone + rótulo; linha selecionada `#212121` com barra azul à esquerda; título grande; prévia em pílula cinza `#2B2B2B` com a legenda "Arraste para mudar a ordem · clique para esconder"; cartões com ícone, título, descrição cinza e link azul "Precisa de… ›" nas linhas esmaecidas; controles segmentados em pílula, chaves azuis `#0A85FF`, controles deslizantes azuis com botão branco e seta de restaurar.
- **Aparência**: seções Cores e Vidro; oito amostras redondas, a escolhida com anel azul; controle segmentado Preenchimento/Texto/Ícones com pontos de cor.
- **Ícones**: lista de linhas em pílula de ~470 px (nome à esquerda, origem e licença à direita, lixeira nos baixados); a escolhida com contorno azul.
- **Central de controle**: painel de ~340 px, raio ~24; blocos largos 2×2 com ícone redondo de 36 px (azul quando ligado), título em negrito e estado em cinza; uma fileira de quatro blocos quadrados; rodapé com engrenagem e botão "Editar" em pílula; raio dos blocos ~14, espaços ~10.
- **Calendário**: painel de ~285 px, raio ~26; hora grande (~32 px, seminegrito) e data por extenso; cabeçalho do mês com engrenagem e setas; grade de 7 colunas com hoje em círculo; botão "+ Novo evento" de largura inteira; listas de próximos eventos e feriados.
- **O que está tocando**: painel de ~400 px; capa de 96 px com raio ~10; título, artista e origem; barra de progresso fina e branca com os tempos; controles de contorno; volume do aplicativo (azul) e do sistema (branco) com porcentagem; "Mixer" recolhível.
- **Notificações**: painel quase preto, raio ~22; cabeçalho com engrenagem e "Limpar tudo"; cartão com ícone e nome do aplicativo, hora, título em negrito, corpo cinza, raio ~14.

Imagens: `https://i.imgur.com/` + `5owFniD.png` (Estilo), `Jb3ffUf.png` (Aparência), `vvGbTS3.png` (Ícones), `e2VBmC6.png` (Central), `9eLqY38.png` (pílula), `hndh6lx.png` (Fixo), `EkIJ4Zl.png` (Barra), `iJUrPeu.png` (três entalhes), `IU85vJ4.png` (calendário), `wzCKwo3.png` (tocando), `nmcC43L.png` (notificações).

O texto do autor com todas as opções explicadas, `island.caliberda.com.br/ai/mac-island-help.md`, descreve a versão 3.4.0.
