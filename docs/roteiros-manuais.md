# Roteiros manuais

O que só dá para conferir no compositor real. Quem executa é o usuário, na sessão Wayland do Plasma; os testes automáticos nunca abrem janelas.

Cada roteiro diz o que fazer e o que deve acontecer. Anote o resultado e a versão do Plasma.

## Preparação

Compile sem instalar e inicie a Ilha de um terminal:

```sh
cmake --workflow --preset testes
build/src/ilha
```

Para encerrar, Ctrl+C no terminal.

Cuidados ao conferir (valem em dobro com mouse e teclado simulados, como na verificação de 2026-12-01, em que estes quatro tropeços aconteceram):

- Use janelas de teste abertas só para isto, num arquivo de rascunho, e confira qual janela está em foco antes de digitar: um clique que erra o alvo deixa o foco na área de trabalho, e o texto vai para o KRunner.
- Os passos em que o clique **atravessa** a Ilha (7.13, 8.9 e os de clique fora) entregam o clique ao que está por baixo, inclusive aos botões de fechar e de menu de uma janela: ponha ali uma janela de teste, não uma sua.
- Salve o rascunho e feche as janelas de teste (confira que fecharam) antes de encerrar o que simula a entrada: com o texto alterado, o editor pergunta se salva e fica esperando, também quando recebe o sinal de encerrar.

## 1. A pílula no topo da tela (tarefa 02)

1. Inicie a Ilha.
2. Deve aparecer uma pílula preta no topo central da tela, com a hora em branco, a 6 px da borda de cima, com 30 px de altura e pontas totalmente redondas.
3. Espere o minuto virar: a hora muda sozinha.
4. Abra uma janela e maximize-a: no estilo Ilha a janela passa por baixo da pílula, sem parar abaixo dela.

Com um painel do Plasma no topo da tela: a pílula deve ficar logo abaixo do painel, não sobre ele. (A superfície usa zona reservada 0, que respeita os painéis. Se o esperado for ficar sobre o painel, registre aqui; a tarefa 12 decide a posição.)

## 2. O clique atravessa a área vazia em volta da pílula (tarefa 02)

A superfície da Ilha é um pouco maior que a pílula (pelo menos 120 px de largura e 40 px de altura, com folga para a linha e para a animação); só a pílula recebe cliques.

1. Deixe uma janela maximizada sob a Ilha, com algo clicável no topo (as abas de um navegador, por exemplo).
2. Clique na faixa de 6 px entre a borda de cima da tela e a pílula, na direção do meio da pílula: o clique deve chegar à janela de baixo.
3. Clique logo à esquerda e logo à direita da pílula, na mesma altura dela: o clique deve chegar à janela de baixo.
4. Clique na pílula: a janela de baixo não deve receber o clique.
5. Espere o minuto virar entre 9:59 e 10:00 (a pílula alarga) ou rode a Ilha perto dessa hora, e repita o passo 3 junto da nova ponta: a região de entrada deve acompanhar a largura.

## 3. Início com a sessão e reinício após falha (tarefa 02)

Este roteiro instala a Ilha de verdade em `~/.local`.

1. Rode `./instalar.sh` e responda à pergunta sobre os pacotes, se houver.
2. A pílula deve aparecer assim que o script terminar.
3. `systemctl --user status ilha.service` deve mostrar o serviço ativo.
4. Rode `pkill -SEGV -x ilha`: a pílula some e volta em cerca de um segundo.
5. Encerre a sessão e entre de novo: a pílula aparece sozinha.
6. Rode `./instalar.sh --desinstalar`: a pílula some; `~/.local/bin/ilha` e `~/.local/share/systemd/user/ilha.service` não existem mais, nem o atalho `~/.config/systemd/user/graphical-session.target.wants/ilha.service` (criado pelo `systemctl enable`, fora da lista de arquivos instalados); ao entrar de novo na sessão a pílula não volta.

## 4. O script de instalação nas outras distribuições (tarefa 02)

Os testes automáticos trocam o gerenciador de pacotes por um substituto, então os nomes dos pacotes não foram conferidos contra repositórios reais. Em um contêiner ou máquina de cada distribuição (Arch, Fedora, openSUSE, Debian, Ubuntu, KDE neon, e uma com Plasma 6.6):

1. Rode `./instalar.sh --so-dependencias` e confirme: todos os pacotes listados devem existir e instalar.
2. Rode `./instalar.sh --prefixo /tmp/ilha-teste`: deve compilar e instalar.
3. Em uma distribuição com Qt abaixo de 6.10, o script deve parar dizendo a versão encontrada e a mínima.

Os nomes marcados "a confirmar" na especificação foram conferidos em contêineres (tarefa 30, commit 88ba615): todos existem no openSUSE Tumbleweed, no Debian sid, no Ubuntu 26.04 e 26.10 e no KDE neon, incluindo os do KHolidays e do KCalendarCore, do Qt Multimedia e do Linguist. O Arch precisava de `pkgconf` (o contêiner base não tem pkg-config), já acrescentado. O script rodou até o fim no Arch (atual, e nos instantâneos com KF 6.26 e com Plasma 6.7.5), no Fedora 45, no openSUSE, no Debian sid (Plasma 6.7.4), no Ubuntu 26.10 (Plasma 6.7.5) e no neon. No Arch, o pacman pergunta qual backend do Qt Multimedia e qual jack instalar: Enter aceita o padrão. O zypper precisa de um terminal de verdade. Os pacotes acrescentados depois (GeoClue, os plugins de imagem do KDE e o libheif) foram conferidos em 2026-12-03 no Fedora 45, no openSUSE Tumbleweed, no Debian sid e no Ubuntu 26.04; no openSUSE o libheif é `libheif1`, e no Debian e no Ubuntu o HEIC pede também o `libheif-plugin-libde265`. Em 2026-12-03 o instalador e a suíte rodaram em contêineres limpos (Arch, Fedora 45, openSUSE Tumbleweed, Debian sid): faltavam na lista o KIO, a libpulse e a libpipewire, que o CMake exige (o instalador sozinho não compilava), e os pacotes de uso dos formatos de imagem do Qt, do estilo dos seletores do KDE e das miniaturas; todos acrescentados, e numa segunda rodada o instalador compilou e instalou sozinho nas quatro, sem nenhum opcional pulado. O HEIC abre no Arch, no Debian e no Ubuntu; no Fedora e no openSUSE não, porque o `libheif` deles vem sem decodificador HEVC (no Fedora, o `libheif-freeworld` do RPM Fusion). Em 2026-12-07 o piso baixou para o KDE Frameworks 6.24, e o instalador compilou e instalou sozinho no Ubuntu 26.04 (KF 6.24.0, Qt 6.10.2, LayerShellQt 6.6.4). O KDE neon não foi testado (a imagem pública é do Plasma 5). O instalador compila sem os testes (`BUILD_TESTING=OFF`): para a suíte, configure outra pasta com os testes ligados e tenha o `dbus-run-session` (no Fedora, o pacote `dbus-daemon`). Nos contêineres ficaram falhando, sem causa apurada: `osBotoesDoSeletorSeguemOIdiomaDaIlha` ("Icon theme breeze-internal not found"), `teste_barra_imagem` sem o locale pt_BR gerado ("3 Oct" em vez de "3 out"), `teste_icones` sem fonte de emoji colorido e `teste_lancador_de_apps_imagem` (conta os apps do sistema).

## 5. A engrenagem e a janela de Configurações (tarefa 05)

Este roteiro grava em `~/.config/ilharc`, o arquivo de configuração da Ilha.

1. Inicie a Ilha e clique com o botão direito na pílula: uma bolha preta com uma engrenagem deve aparecer 6 px abaixo dela, centrada. Ela entra crescendo da borda de cima (junto à pílula) em cerca de um terço de segundo, passando um nadinha do tamanho antes de assentar; o ícone aparece depois do fundo. Confira que a borda de baixo não é cortada no instante em que passa do tamanho (a janela tem 10% de folga para isso, como no mod).
2. Sem mexer no mouse, espere: a bolha some sozinha depois de 4 segundos, nem antes, encolhendo para a borda de cima e esmaecendo em cerca de um quinto de segundo (não some de uma vez). Clique com o botão direito de novo aos 3 s: os 4 s recomeçam, sem a bolha entrar de novo.
   - Clique com o botão direito logo depois que a bolha começar a sair: ela entra de novo do começo, crescendo.
   - Mostre a bolha e deixe o mouse parado sobre ela por 10 s: ela fica. Tire o mouse: ela some cerca de 1,5 s depois.
   - Com o mouse sobre a engrenagem, a bolha acende (um véu claro de 12% sobre o fundo, dentro da borda, como no mod, 108842-108846); tire o mouse e ela apaga. Na primeira metade da entrada, quando ela ainda não recebe o mouse, não acende.
   - Engrenagem e bolha de texto são uma bolha só: com a engrenagem à mostra, arraste um arquivo até a pílula (prateleira ligada, roteiro 51): o texto "Solte para pôr na prateleira" ocupa o lugar da engrenagem sem a bolha entrar de novo, e some 1,6 s depois do último movimento (não nos 4 s da engrenagem). Com o texto à mostra, clique com o botão direito na pílula: a engrenagem volta no lugar do texto, também sem entrar de novo, e fica 4 s. Com o mouse parado onde estava a engrenagem, o texto não a segura (só a engrenagem segura).
   - A borda da bolha de texto (Caps Lock, prateleira, saída de som) é a da engrenagem: um fio claro de 1 px sobre o fundo, com a opacidade da bolha, esmaecendo junto com ela ao sair (mod: 108847-108853, 110323-110329); o texto aparece no meio da entrada (de 0,3 a 0,8) e não fica mais fraco que 90% depois. Compare lado a lado com a engrenagem: mesma cor de fundo e de borda.
   - Na aba Animações, desligue as animações: a bolha passa a aparecer e sumir de uma vez. Com "Quantas" em "Parciais", ela entra sem passar do tamanho. Ligue de novo com a velocidade em 50%: entrar e sair ficam mais lentos, e a saída é cortada aos 0,25 s, como no mod.
   - Com a linha ligada (aba Esconder, "Esconder como linha"), mostre a bolha e tire o mouse da ilha: a engrenagem não segura a ilha (como no mod): ela vira linha na hora de sempre e a engrenagem fica, agora por cima da linha, a 6 px da borda de cima da tela (onde a pílula estaria), até os seus 4 s. Com o mouse sobre a engrenagem a ilha fica aberta, e a linha não abre enquanto o mouse está na engrenagem. Clique na engrenagem sobre a linha: abrem as Configurações e a linha continua linha.
   - Com a ilha em pé numa lateral ou embaixo, faça o mesmo: a engrenagem sai por cima da linha, na borda onde ela está.
   - Estilo Barra: clique com o botão direito na barra, longe dos ícones: as Configurações abrem direto, sem engrenagem.
   - Estilo Barra, a bolha de texto (arraste um arquivo até a barra, ou ligue o Caps Lock com a opção ligada): sai sob a barra, no meio dela, crescendo do alto para baixo (também com a barra embaixo, onde ela sai acima da barra e cresce para baixo, como a janela de bolha do mod, 110332-110334), sem receber o mouse: um clique sobre ela chega à janela de baixo. Com a barra em pé, sai ao lado dela, no meio da altura da tela. É a mesma superfície da barra, mais alta enquanto a bolha está à mostra, e não uma janela à parte como no mod: confira que não há risco nem sombra em volta, que a barra não reserva mais espaço e que as janelas maximizadas não se movem com a bolha.
   - Com o calendário aberto por clique no relógio, clique com o botão direito na pílula: o calendário continua aberto e a bolha aparece por cima dele, no alto, junto à pílula (no mod o painel sai de trás da ilha). Anote se ela ficar escondida atrás do painel: a ordem das superfícies na mesma camada é do compositor (ver o roteiro 10). Clique na bolha: abrem as Configurações (anote se o calendário fecha). Mostre de novo e clique no painel ao lado dela: o clique vai ao calendário.
   - Rode `kwriteconfig6 --file ilharc --group "<default>" --key islandHoverOpen 1` (abrir painéis com o mouse parado). Pare o mouse no relógio, clique com o botão direito ali e não mexa mais o mouse. A bolha fica os 4 s e o calendário não abre. Tire o mouse da pílula e volte ao relógio: o calendário abre em menos de meio segundo e a bolha some esmaecendo, como no mod.
   - Com a bolha à mostra, clique no relógio: o calendário abre e a bolha some esmaecendo. No fim, volte o `islandHoverOpen` com `--delete`.
   - Clique na bolha e, sem esperar, clique de novo nela: no primeiro décimo de segundo da saída (a metade dela, a 125%) o clique ainda vale e chama as Configurações de novo, como no mod; depois, um clique onde ela estava não faz nada. O mesmo logo ao mostrar: no primeiro décimo de segundo da entrada ela ainda não recebe o clique.
3. Com a bolha à mostra e uma janela por baixo, clique na folga entre a pílula e a bolha e ao lado da bolha: o clique deve chegar à janela de baixo. Clique na bolha: a janela de baixo não deve receber o clique.
4. Clique na engrenagem: a bolha some e abre a janela "Configurações da Ilha". Ela deve ser uma janela comum, com a decoração do KWin, na barra de tarefas, que pode ser movida, redimensionada, maximizada e fechada; não deve ficar presa ao topo da tela como a pílula.
5. Redimensione a janela: abaixo de 900 px de largura a barra lateral vira uma coluna estreita só com o ícone da aba; acima, volta a mostrar os nomes das abas.
6. Abra a aba "Relógio e calendário" e clique na chave "Segundos": ela fica azul e a pílula passa a mostrar os segundos na hora, alargando. Clique de novo: os segundos somem.
7. Com a chave ligada, feche a janela, encerre a Ilha (Ctrl+C) e inicie de novo: a pílula já deve abrir com os segundos. `grep clockSeconds ~/.config/ilharc` deve mostrar `clockSeconds=1`.
8. Com a Ilha e a janela de Configurações abertas, rode em outro terminal `kwriteconfig6 --file ilharc --group "<default>" --key clockSeconds 0`: os segundos somem da pílula e a chave desliga, sem reiniciar. Repita com `1`.
9. Clique com o botão direito na pílula e na engrenagem com a janela de Configurações já aberta: ela deve vir para a frente, sem abrir uma segunda. (No Wayland o compositor pode só destacar a janela na barra de tarefas; registre o que acontecer.)
10. Com a janela de Configurações em foco, aperte Tab até a chave ganhar um contorno e aperte Espaço: a chave alterna.

## 6. A seta, a linha e o mouse de verdade (tarefa 04)

Os testes automáticos simulam o mouse dentro do Qt. Falta conferir, no compositor, que a região de entrada acompanha a forma e que o mouse real chega à linha.

Este roteiro grava em `~/.config/ilharc`. As opções da linha ainda não têm lugar na janela de Configurações: mude-as com `kwriteconfig6`, com a Ilha rodando (ela relê o arquivo na hora). Ao terminar, apague as quatro chaves com o comando do último passo.

Com os padrões (a ilha não esconde sozinha):

1. Inicie a Ilha. No fim da pílula, depois da hora, deve haver uma seta apontando para cima.
2. Clique na seta: a pílula encolhe, sem quicar, até uma linha cinza de 72 × 5 px encostada na borda de cima da tela, no meio. A hora e a seta somem.
3. Com uma janela maximizada por baixo, clique onde a pílula estava (abaixo da linha): o clique deve chegar à janela de baixo.
4. Leve o mouse até a borda de cima da tela, sobre a linha: ela cresce para 96 × 8 px, com um pequeno quique, e não abre. Tire o mouse: volta a 72 × 5.
5. Empurre o mouse contra a borda de cima até uns 20 px ao lado da linha (a faixa que responde tem 120 px de largura e 8 de altura): a linha cresce do mesmo jeito.
6. Clique na linha: ela abre em pílula, passando um pouco do tamanho e voltando. A hora e a seta reaparecem no fim da abertura.
7. Sem mover o mouse depois do clique, espere dois segundos e mova-o para baixo, para dentro da pílula e depois para fora: nada deve mudar (a ilha fica aberta), e depois que o mouse sai da faixa de cima os cliques na folga de 6 px voltam a chegar à janela de baixo (roteiro 2, passo 2).
8. Repita os passos 2 a 6 algumas vezes seguidas, inclusive clicando na linha antes de a animação terminar: o movimento deve ser contínuo, sem saltos, e nenhuma parte da pílula deve aparecer cortada nas laterais ou embaixo.
9. Observe o uso de CPU com a ilha parada (aberta ou em linha): não deve haver redesenho contínuo.
10. Clique com o botão direito na pílula e, com a engrenagem à mostra, clique na seta: a pílula vira linha e a engrenagem fica, por cima da linha, até os seus 4 s (como no mod; ver o roteiro 5).

Escondendo sozinha:

11. Rode `kwriteconfig6 --file ilharc --group "<default>" --key islandAutoHide 1` e tire o mouse da pílula: em pouco menos de um segundo (8 décimos) ela vira linha.
12. Leve o mouse à linha, sem clicar: a ilha abre. Deixe o mouse parado na borda de cima por alguns segundos: ela continua aberta. Desça para a pílula: continua aberta. Tire o mouse: vira linha de novo depois da espera.
13. Com a ilha aberta e o mouse nela, clique na seta: vira linha na hora e não reabre sozinha com o mouse parado onde a seta estava. Leve o mouse à linha: abre.
14. Rode o mesmo comando com `--key islandAutoHideDelay 30`: a espera passa a três segundos.
15. Rode com `--key islandLineClick 1`: o mouse na linha só a faz crescer; o clique abre.
16. Rode com `--key islandArrowPins 1`: a seta vira um alfinete vazado. Clique nele: fica riscado, e a ilha não esconde mais com o mouse longe. Clique de novo: volta a esconder depois da espera.
17. Para voltar aos padrões: `for k in islandAutoHide islandAutoHideDelay islandLineClick islandArrowPins; do kwriteconfig6 --file ilharc --group "<default>" --key $k --delete; done`.

## 7. Estilos Fixo e Barra: a faixa reservada (tarefa 09)

Os testes automáticos conferem a cena (quais superfícies, âncoras, zona e tamanho em cada estilo) e o desenho. O que o KWin faz com a zona reservada só dá para ver aqui. Nada disto foi executado em um compositor.

Este roteiro grava em `~/.config/ilharc`. O estilo ainda pode não ter lugar na janela de Configurações: mude as opções com `kwriteconfig6`, com a Ilha rodando. Abreviação usada abaixo:

```sh
op() { kwriteconfig6 --file ilharc --group "<default>" --key "$1" "$2"; }
```

Para ler a área de maximização (receita de `docs/pesquisa/plasma-capacidades.md`; o script é carregado só para a leitura e descarregado em seguida):

```sh
cat > /tmp/ilha-area.js <<'EOF'
const a = workspace.clientArea(KWin.MaximizeArea, workspace.activeScreen, workspace.currentDesktop);
print("ilha-area", a.x, a.y, a.width, a.height);
EOF
area() {
    id=$(qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.loadScript /tmp/ilha-area.js ilha-area)
    qdbus6 org.kde.KWin /Scripting/Script$id org.kde.kwin.Script.run
    sleep 1; journalctl --user -n 30 --no-pager | grep ilha-area | tail -1
    qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.unloadScript ilha-area
}
```

Faça em uma tela sem painel do Plasma no topo, e anote à parte o que acontece com um painel no topo (passo 12).

Estilo Ilha:

1. Inicie a Ilha com os padrões e rode `area`: anote x, y, largura e altura (o "antes"). Maximize uma janela: ela passa por baixo da pílula.

Estilo Fixo:

2. Rode `op islandBar 2`. A pílula deve continuar no mesmo lugar (a 6 px da borda de cima) e com a mesma aparência. Se ela descer 42 px, a superfície da ilha não está ignorando a faixa reservada: registre.
3. Rode `area`: o y deve ser o de antes mais 42 e a altura a de antes menos 42, exatamente (em escala 100%). Largura e x iguais.
4. A janela maximizada deve ter encolhido sozinha e parar logo abaixo da faixa, na largura inteira da tela, sem ficar nada dela sob a pílula.
5. Clique na faixa de 42 px, à esquerda e à direita da pílula: o clique deve chegar à área de trabalho (ou ao que estiver atrás), nunca ser engolido. A faixa não deve mostrar nada: nem cor, nem sombra, nem entrada na barra de tarefas ou no Alt+Tab.
6. Clique na seta da pílula: ela vira linha e a faixa é devolvida (`area` volta ao "antes"; a janela maximizada cresce). Clique na linha: a faixa volta (`area` como no passo 3).
7. Rode `op islandAutoHide 1`: a faixa é devolvida mesmo com a pílula aberta, como no mod. Volte com `op islandAutoHide 0`.
8. Rode `op islandBar 0`: `area` volta exatamente ao "antes" e a janela maximizada volta a passar sob a pílula. Repita a troca 0 → 2 → 0 algumas vezes: a faixa nunca deve dobrar (84) nem sobrar.

Estilo Barra:

9. Rode `op islandBar 1`: uma barra preta de 28 px de altura ocupa a largura inteira do topo, sem cantos redondos e sem distância da borda, com a hora à direita, a 12 px da ponta, e sem a seta. Na borda de baixo há uma linha clara de 1 px, quase invisível. `area`: y de antes mais 28, altura de antes menos 28.
10. Rode `op islandBarAlign 1` (hora à esquerda, a 12 px), `2` (no meio) e `3` (à direita); `0` volta ao automático (à direita).
11. Clique com o botão direito na barra, longe dos ícones: as Configurações abrem direto, sem engrenagem (como no mod); só a bolha de texto (Caps Lock, prateleira) aparece 6 px abaixo da barra, no meio, crescendo do alto para baixo, sem receber o mouse (passo 2 do roteiro 5, estilo Barra).
12. Com um painel do Plasma no topo: registre onde ficam a barra e a faixa. O esperado pelo protocolo é a faixa ser reservada abaixo do painel e a barra ser desenhada sobre o painel (a superfície da ilha ignora as zonas dos outros). Se for assim, a tarefa 12 (Posição) precisa decidir o que fazer.
13. Rode `op islandBarInnerCorners 1`, `2` e `3`: logo abaixo da barra, nas duas pontas da tela, aparecem cantos pretos arredondados para dentro (raios 8, 14 e 22), como os cantos de uma tela redonda. A janela maximizada continua parando a 28 px (os cantos ficam sobre ela) e cliques nos cantos chegam à janela (a de teste: o clique acerta o que ela tiver ali, como os botões de menu e de fechar).
14. Rode `op islandBarSide 1`: a barra vai para a lateral esquerda, com 46 px de largura e a altura inteira da tela, a hora embaixo (automático), e os cantos de dentro no topo e no pé, voltados para a tela. `area`: x de antes mais 46, largura de antes menos 46, y e altura de antes. `op islandBarAlign 1` leva os itens para cima, `2` para o meio.
    Os itens ligados (volume, o que está tocando, a Central, a bandeja...) ficam de cima para baixo, na ordem, de pé e no meio da largura; o relógio tem duas linhas: a hora e, sob ela, o dia e o mês em letra menor e mais apagada (com `op islandClockFormat 2`, o AM ou o PM vai para a linha da data). Passe o mouse num ícone: a dica aparece ao lado da barra, na altura dele, sem a barra piscar nem o ícone perder o mouse (o clique nele continua abrindo o painel). Clique na hora: o calendário abre ao lado da barra, a 8 px dela, na altura da hora, e fecha com Esc. Clique no volume: o painel de som abre do mesmo jeito. Mande uma notificação (`notify-send Teste Olá`): o aviso aparece ao lado da barra, no meio da altura da tela.
    Com um painel do Plasma embaixo (o padrão), registre o pé da barra: o esperado pelo protocolo é ela ir até a borda de baixo da tela, por cima ou por baixo do painel, e não parar acima dele. Com `op clockSeconds 1` a hora da barra em pé continua sem segundos.
15. Rode `op islandBarSide 2`: o mesmo na lateral direita, com os painéis, a dica e o aviso saindo para a esquerda. `area`: x de antes, largura de antes menos 46. O botão direito mostra a engrenagem ao lado da barra, junto ao topo.
16. Volte ao topo (`op islandBarSide 0`) e rode `op islandBarClear 1`: o fundo, a linha e os cantos somem; fica só a hora sobre o papel de parede. A faixa continua reservada (`area` como no passo 9) e o clique na barra não chega à área de trabalho.
17. `op islandBarClearDesktop 1`: a barra só fica transparente sem janela maximizada no monitor; conferido no roteiro 11.
18. Troque entre os três estilos várias vezes (`op islandBar 0`, `1`, `2`) com uma janela maximizada: a ilha muda de forma na hora, sem sumir e sem precisar reiniciar, e `area` acompanha (antes, menos 28, menos 42).
19. Encerre a Ilha (Ctrl+C) no estilo Barra ou Fixo: `area` volta ao "antes".

Itens nos cantos e a Barra em pé escondida (issue 56):

20. Com a Barra no topo (`op islandBarSide 0`), rode `op islandClockCenter 1`: a hora vai para o meio da tela, com os outros itens em volta dela. `op islandBarCorners 1`: os itens antes da hora encostam na ponta da esquerda (a 12 px) e os depois dela na da direita; a hora continua no meio da tela, mesmo com `op islandBarAlign 1` ou `3`. Ligue e desligue o microfone em uso (ou outro item que vem e vai): os itens podem trocar de lado da hora.
21. `op islandBarFixedSides 1`: cada item fica do lado da hora em que a ordem o põe (aba Aparência, arrastando com Ctrl), e não troca de lado quando um item entra ou sai. `op islandClockCenter 0`: as duas opções não mudam mais nada.
22. `op islandBarSide 1` e `op islandHideClock 1`; esconda a barra com o atalho da Ilha: fica uma pílula pequena com a hora (sem AM ou PM), larga como a barra e no meio da lateral; o mouse nela traz a barra de volta.
23. Para voltar aos padrões: `for k in islandBar islandBarSide islandBarAlign islandBarInnerCorners islandBarClear islandBarClearDesktop islandClockCenter islandBarCorners islandBarFixedSides islandHideClock islandClockFormat; do kwriteconfig6 --file ilharc --group "<default>" --key $k --delete; done; rm /tmp/ilha-area.js`.

## 8. A aparência com o Plasma de verdade (tarefa 07)

Este roteiro grava em `~/.config/ilharc`. Só lê as cores do sistema; quem as muda é você, nas Configurações do Sistema. Enquanto a aba Aparência não existe na janela de Configurações (tarefa 06), cada opção é mudada com `kwriteconfig6 --file ilharc --group "<default>" --key <chave> <valor>`; a ilha muda sem reiniciar.

1. `--key islandTheme 1`: a pílula passa de preta a grafite em cerca de meio segundo, sem salto. Repita com `2` (claro, texto escuro) e `0` (preto).
2. `--key islandTheme 3`: a pílula fica na cor de destaque do Plasma, escurecida. Em Configurações do Sistema → Cores e temas → Cores, troque a cor de destaque: a pílula acompanha em cerca de meio segundo. Se ela ficar preta, o portal não respondeu: rode `busctl --user call org.freedesktop.portal.Desktop /org/freedesktop/portal/desktop org.freedesktop.portal.Settings ReadAll as 1 org.freedesktop.appearance` e anote a saída.
3. `--key islandTheme 5`: troque o tema global entre Breeze e Breeze Escuro: a pílula fica preta no escuro e clara no claro. Com `6`, o contrário.
4. `--key islandTheme 7`: fundo `#1C1C1E`, hora branca, seta azul clara. `--key islandColorBackground 16711680` (vermelho, `0xFF0000` em decimal) muda o fundo.
5. `--key islandOpacity 50` com uma janela clara por baixo: o fundo deixa ver a janela; a hora e a seta continuam opacas.
6. Volte a `islandTheme 0` e `islandOpacity 100`. Olhe a pílula de perto sobre um fundo claro: há um traço fino mais claro em volta dela. `--key islandEdge 0` o apaga.
7. `--key islandSize 150`: a pílula cresce inteira (45 de altura; a distância da borda continua a da opção dela, 6 px, como no mod) e continua centrada; a região que recebe cliques acompanha. `--key islandPillHeight 70`, `islandPillCorners 0` (cantos retos), `islandPillEnds 200`, `islandIconSize 150`, `islandTextSize 70`: cada um muda só o que diz.
8. `--key islandTextFont "Noto Serif"` (ou outra fonte instalada): a hora muda de fonte. `--key islandClockFont "Hack"`: a hora passa a essa. Com as duas vazias (`--key islandTextFont ""`), volta a Inter.
9. Passe o mouse sobre a seta: aparece um realce cinza arredondado atrás dela e, 6 px abaixo da pílula, uma bolha com "Minimizar", centrada na seta. A bolha não recebe cliques: clique nela com uma janela por baixo. `--key islandHoverHighlight 0` tira o realce; `--key islandTips 0` tira a bolha.
10. Para voltar aos padrões: `for k in islandTheme islandColorBackground islandOpacity islandEdge islandSize islandPillHeight islandPillCorners islandPillEnds islandIconSize islandTextSize islandTextFont islandClockFont islandHoverHighlight islandTips; do kwriteconfig6 --file ilharc --group "<default>" --key $k --delete; done`.

## 9. As Configurações completas (tarefa 06)

Este roteiro grava em `~/.config/ilharc`. Abra as Configurações pela engrenagem.

1. A barra lateral mostra a busca e 20 abas, de "Geral" a "Logs", sem "Dock". Com uma tela só não há "Monitores"; ligue uma segunda tela com a janela aberta: "Monitores" aparece depois de "Avisos", e some ao desligar a tela.
2. Com a janela baixa, role a lista de abas com a roda do mouse: todas as abas devem ser alcançáveis. Role também a página de uma aba longa ("O que está tocando").
3. Alargue a janela até os cartões passarem de 1000 px (cerca de 1320 px de janela): as chaves e os controles pequenos passam a ficar em duas colunas; estreitando, voltam a uma.
4. Aba "Estilo": clique em "Fixa" no controle em pílula; o botão fica azul e `grep islandBar ~/.config/ilharc` mostra `islandBar=2`. A ilha muda de estilo na hora; volte a "Ilha" para seguir.
5. Em "Curvas dos entalhes", arraste o controle deslizante: o valor muda de 5 em 5 e um botão redondo com uma seta aparece à direita; clique nele: volta a 75% e o botão some.
6. "Esconder cada entalhe sozinho" aparece esmaecida com "Precisa dos entalhes (estilo Fixa)  › o que mudar". Clique na linha: abre um quadro de borda azul sob o cartão listando o que muda. Clique em "Sim, mudar": os entalhes ganham um valor, a chave liga e o cartão mostra "Restaurar o que mudou" no canto. Clique nele: tudo volta.
7. Aba "Aparência": clique em uma amostra de cor; ela ganha o anel azul e o nome ao lado de "Cores" muda. A ilha muda de cor na hora.
8. Aba "Ícones": a lista de pacotes tem um por linha; os pacotes "Windows" e "Windows 10" do mod não aparecem (não existem aqui; spec, Ícones).
9. Uma opção de item fora do núcleo (por exemplo, em "Apps e ferramentas") aparece esmaecida com "Ainda não disponível"; o clique abre o quadro só com esse motivo e o botão "Fechar".
10. Digite "segundos" na busca: o título vira "Busca" e aparecem opções de várias abas; a chave "Segundos" funciona dali. Esc ou o "×" limpa a busca e volta à aba.
11. Com a janela abaixo de 900 px, a busca passa para o topo da página.
12. Percorra a janela só com o teclado (Tab, Espaço, setas no controle deslizante): cada controle deve mostrar o foco. Registre o que não for alcançável.
13. Confira a aparência contra as capturas do README do mod: cores, espaçamentos e o tamanho das letras dos cartões. Os ícones das abas e dos cartões ainda são provisórios (tarefa 14) e a prévia da ilha é um cartão "Em construção" (tarefa 13).

## 10. O painel do calendário no compositor (tarefa 15)

Os testes automáticos desenham o painel fora da tela e simulam o mouse e o teclado dentro do Qt. Falta conferir, no compositor: a ordem das duas superfícies (a dos painéis e a da ilha), o foco, o clique fora e o Esc.

A superfície dos painéis cobre a tela toda enquanto um painel está aberto por clique: é assim que o clique fora chega à Ilha (o Wayland não avisa cliques em outras janelas). Por isso o clique fora fecha o painel e **não** chega à janela de baixo. No mod, só o painel aberto pelo mouse parado no item deixa o foco com o aplicativo em uso (linha 30598); aqui nenhum painel toma o foco ao abrir, e o Esc só chega à Ilha depois de um clique no painel.

Abrir e fechar:

1. Com um editor de texto em uso e o cursor piscando nele, clique na hora da pílula. Um painel preto deve sair de trás da pílula: primeiro para os lados, um instante depois para baixo, sem quicar, até ficar a 8 px da pílula, centrado nela, com 284 × 400 px, cantos de raio 26 e uma borda fina mais clara. A hora na pílula não deve sumir nem piscar durante o movimento (se o painel passar **por cima** da pílula em vez de sair de trás dela, anote: a ordem das superfícies na mesma camada é do compositor).
2. O painel mostra a hora grande com segundos, a data por extenso ("Sábado, 3 de outubro de 2026"), o mês com hoje em um círculo vermelho e duas setas. A hora grande muda a cada segundo.
3. Sem clicar em mais nada, digite: o texto deve continuar entrando no editor (o painel não tomou o foco).
4. Clique nas setas: o mês muda; o painel continua aberto.
5. Depois de ter clicado no painel, aperte Esc: o painel fecha, primeiro para cima, depois para dentro da pílula. Anote se, sem ter clicado no painel, o Esc o fecha (o esperado aqui é que não: o Esc vai para o editor).
6. Abra de novo e clique em um ponto qualquer fora do painel e da pílula: o painel fecha. Anote se o clique também chegou à janela de baixo (o esperado é que não).
7. Abra de novo e clique na hora da pílula: o painel fecha. Clique na seta de minimizar com o painel aberto: o painel fecha e a ilha vira linha.
8. Com o painel fechado, clique em uma janela qualquer longe da pílula: o clique chega a ela normalmente (a superfície dos painéis saiu da tela). Confira também o roteiro 2.
9. Com `kwriteconfig6 --file ilharc --group "<default>" --key islandAutoHide 1`: com o painel aberto e o mouse longe, a ilha não vira linha; fechado o painel, vira depois da espera.

Com o mouse parado no item:

10. Rode `kwriteconfig6 --file ilharc --group "<default>" --key islandHoverOpen 1`. Passe o mouse rápido pela hora: nada abre. Pare o mouse na hora por meio segundo: o painel abre.
11. Com esse painel aberto, clique em uma janela ao lado dele: o clique deve chegar à janela (só o painel recebe cliques) e o painel fecha cerca de 0,6 s depois de o mouse ter saído da pílula e do painel.
12. Abra de novo com o mouse parado, leve o mouse da pílula ao painel (passando pela folga de 8 px): o painel continua aberto. Clique em uma seta do mês e tire o mouse: agora ele fica aberto, e fecha com o clique fora.

O relógio:

13. Com os padrões, a pílula mostra dia da semana, dia, mês e hora ("sáb 3 out  20:01"). Mude cada chave com o mesmo comando e confira na hora: `islandClockFormat` 2 ("8:01 PM") e 1 (24 horas); `clockSeconds` 1; `clockWeekday` 0; `clockDate` 0; `clockYear` 1; `islandDateOrder` 2 ("out 3") e 3 ("2026 out 3 sáb"); `islandMonthNumber` 1 ("3/10"); `islandClock` 0 (só a data); `islandLanguage` 1 (inglês: "Sat Oct 3", e o painel em inglês) e 2 (português).
14. Para voltar aos padrões: `for k in islandAutoHide islandHoverOpen islandClock islandClockFormat clockSeconds clockWeekday clockDate clockYear islandDateOrder islandMonthNumber islandLanguage; do kwriteconfig6 --file ilharc --group "<default>" --key $k --delete; done`.

## 11. Esconder por janela: o script do KWin, tela cheia e o atalho (tarefa 11)

Nada disto foi rodado contra o KWin: os testes automáticos usam um KWin simulado. Este roteiro é a primeira vez que o script é carregado de verdade.

O que ele faz na sua sessão: ao iniciar, a Ilha pede ao KWin (D-Bus, `org.kde.KWin /Scripting`) que carregue `src/kwin/ilha-janelas/contents/code/main.js` com o nome `ilha-janelas`. Nada é gravado no `kwinrc`; o script vale até o KWin reiniciar ou até ser descarregado. O passo 4 registra o atalho Meta+J no KGlobalAccel (grava em `~/.config/kglobalshortcutsrc`). O roteiro grava em `~/.config/ilharc`. A limpeza está no fim.

Defina a função do roteiro 7 (`op`) ou use `kwriteconfig6 --file ilharc --group "<default>" --key <chave> <valor>`. Deixe aberto, em outro terminal, o que o script manda:

```sh
dbus-monitor "interface='io.github.ilha.Janelas'"
```

O script chega e informa:

1. Inicie `build/src/ilha`. No terminal dela não pode aparecer "o KWin não carregou o script das janelas". `qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.isScriptLoaded ilha-janelas-em-uso` deve responder `true`.
   Se responder `false` ou o aviso aparecer: registre a mensagem. A hipótese a conferir é a assinatura de `loadScript(arquivo, nome)` seguida de `start()` no seu Plasma (`qdbus6 org.kde.KWin /Scripting`).
   Encerre a Ilha com Ctrl+C e inicie de novo (o script antigo continua carregado no KWin): `isScriptLoaded` deve continuar `true` e um novo `Informar` deve chegar. Se o KWin recusar o nome enquanto desfaz a cópia antiga, a Ilha tenta de novo por 1,5 s; se o aviso aparecer mesmo assim, registre.
2. No `dbus-monitor` deve ter chegado um `Informar` com um texto JSON: `"v":1`, uma entrada em `windows` por janela comum à mostra (`x`, `y`, `w`, `h`, `max`, `full`), uma em `screens` por monitor (com `ax`, `ay`, `aw`, `ah`: a área livre de painéis) e `active` com `app` e `title` da janela ativa. Confira: as superfícies da própria Ilha e os painéis do Plasma **não** aparecem em `windows`; uma janela minimizada ou em outra área de trabalho também não.
   Se nada chegar: `journalctl --user -b -g ilha-janelas` (ou `-g kwin_scripting`) mostra o erro do script. Os nomes da API do KWin que ele usa estão listados no começo do `main.js`; o erro dirá qual deles não existe nesta versão.
3. Mova, maximize, minimize, ponha em tela cheia e feche uma janela, troque de janela ativa e de área de trabalho: cada mudança manda um novo `Informar`, com `max` e `full` certos. Arrastar uma janela manda vários por segundo; registre se a Ilha ou o KWin ficam lentos.

Vira linha só quando uma janela atrapalha (estilo Ilha):

4. `op islandAutoHide 1` e `op islandHideWhen 1`. Sem janela maximizada: a ilha fica aberta, mesmo com o mouse longe. Maximize uma janela: em 0,8 s a ilha vira linha. Restaure a janela: a ilha volta sozinha. Com a janela maximizada, leve o mouse à linha: a ilha abre; tire o mouse: volta a linha.
5. Com uma janela maximizada em **outro** monitor (se houver), a ilha fica aberta.
6. `op islandHideWhen 2`. Arraste uma janela pequena para baixo da pílula: a ilha vira linha; arraste para longe: volta. Com um painel do Plasma no topo, repita: a regra deve valer quando a janela toca a pílula onde ela está de fato (abaixo do painel). Se não valer, registre a altura do painel e o `ay` informado no passo 2.
7. Minimize a ilha pela seta com uma janela no caminho e depois tire a janela: a ilha **continua** linha (quem minimizou foi você).

Tela cheia:

8. Ponha um vídeo ou o navegador em tela cheia (F11): a ilha some em 0,2 s e não recebe o mouse no topo da tela. Saia da tela cheia: volta.
9. `op islandOverFullscreen 1` e repita: a ilha fica à mostra por cima do aplicativo em tela cheia (a superfície passa para a camada de cima de todas). `op islandOverFullscreen 0`: volta a sumir. Registre se a troca de camada vale na hora ou só depois de reiniciar a Ilha.

O atalho:

10. `op islandMinimizeKey 1` (desligada por padrão, como no mod). Em Configurações do Sistema → Teclado → Atalhos deve aparecer "Ilha" com "Minimizar e restaurar a ilha" em Meta+J. Aperte Meta+J: a ilha vira linha; de novo: volta. Se Meta+J já for de outro programa aberto, a Ilha fica sem a tecla e um aviso diz de quem ela é (a conferência pelo `allShortcutInfos` está no roteiro 36): registre.
11. `op islandMinimizeShortcut 1611` (Ctrl+Alt+K: `(2+4)×256 + 75`): Meta+J para de valer e Ctrl+Alt+K passa a valer, sem reiniciar.
12. `op islandBar 1` e aperte o atalho: a barra some por inteiro e a janela maximizada ocupa a faixa que ela reservava; de novo: volta, e a janela desce.
13. `op islandMinimizeKey 0`: o atalho deixa de funcionar e some das Configurações do Sistema.

A barra transparente e as cores:

14. Ainda no estilo Barra: `op islandBarClear 1` e `op islandBarClearDesktop 1`. Sem janela maximizada a barra é transparente; maximize uma janela: ganha o fundo; restaure: volta a ser transparente.
15. `op islandBar 0`, `op islandWindowColor 1`: a pílula toma a cor do ícone do aplicativo em primeiro plano (azul com o Dolphin, laranja com o Firefox…), mudando em meio segundo ao trocar de janela. Aplicativo com ícone cinza ou sem ícone: a cor do tema. Só o ícone é seguido; a cor da barra de título o KWin não informa a scripts.

A linha:

16. `op islandHideWhen 0`, `op islandLineOpacity 30`: a linha fica bem mais apagada. `op islandLineFade 1`: deixe a ilha em linha por 30 s sem o mouse: a linha some em 2 s; leve o mouse ao topo, no meio: ela volta (e a ilha abre).
17. `op islandActivationWidth 600`: com a ilha em linha, o mouse a 250 px do meio da tela, junto à borda de cima, já a traz de volta; com 120 (o padrão) não.

Sem o script:

18. Com a Ilha rodando, descarregue o script: `qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.unloadScript ilha-janelas-em-uso`. A ilha continua funcionando com o último estado. Reinicie o KWin (`kwin_wayland --replace &` em um terminal, se você costuma fazer isso; senão pule): a Ilha deve recarregar o script sozinha (passo 1).
19. Para ver a Ilha sem o script: encerre-a, descarregue o script (o comando do passo 18), renomeie por um instante `src/kwin/ilha-janelas/contents/code/main.js` e inicie `build/src/ilha`: com `islandHideWhen 1` a ilha esconde com o mouse longe (como `0`), e nas Configurações (botão direito → engrenagem) "Quando esconder", "Transparente só na área de trabalho" e "Cores seguindo o app da frente" ficam esmaecidas com "O script do KWin da Ilha não respondeu". Desfaça a troca de nome.

Limpeza:

20. Encerre a Ilha (Ctrl+C) e rode:
    ```sh
    qdbus6 org.kde.KWin /Scripting org.kde.kwin.Scripting.unloadScript ilha-janelas-em-uso
    for k in islandAutoHide islandHideWhen islandOverFullscreen islandMinimizeKey islandMinimizeShortcut islandBar islandBarClear islandBarClearDesktop islandWindowColor islandLineOpacity islandLineFade islandActivationWidth; do kwriteconfig6 --file ilharc --group "<default>" --key $k --delete; done
    ```
    Encerrada com Ctrl+C a Ilha não descarrega o script sozinha (o `./instalar.sh --desinstalar` descarrega). Se "Ilha" continuar em Configurações do Sistema → Atalhos, remova por lá.
21. Depois de `./instalar.sh` de verdade: `ls ~/.local/share/kwin/scripts/ilha-janelas` mostra `metadata.json` e `contents/`; "Ilha: estado das janelas" aparece em Configurações do Sistema → Gerenciamento de janelas → Scripts do KWin, desligado (não precisa ligar: a Ilha o carrega). `./instalar.sh --desinstalar` remove a pasta e o script deixa de estar carregado (`isScriptLoaded` responde `false`).

## 12. O som com o servidor de verdade (tarefa 17)

Os testes automáticos exercitam o item de volume e o painel de som só contra uma fonte de som simulada: nenhum teste lê nem muda o som da sessão. Este roteiro confere o adaptador real (KF6PulseAudioQt, sobre o PulseAudio do PipeWire).

**Atenção: os passos de 3 em diante mudam o volume, o mudo e o dispositivo de saída de verdade.** Antes de começar, anote o volume e o dispositivo de saída em uso para devolvê-los no fim. Deixe o miniaplicativo de volume do Plasma à vista para comparar, e um aplicativo tocando algo (um vídeo no navegador, por exemplo).

Só leitura:

1. Inicie a Ilha. À esquerda da hora deve aparecer o alto-falante do pacote de ícones, com ondas conforme o volume (no Fluent embutido: uma até 33%, duas acima), sem ondas no zero e com um xis quando mudo. **Iniciar a Ilha não pode mudar o volume nem o mudo:** compare com o que o Plasma mostrava antes.
2. Mude o volume e o mudo pelo miniaplicativo do Plasma ou pelas teclas de volume: o desenho na pílula acompanha na hora. Com `kwriteconfig6 --file ilharc --group "<default>" --key islandVolumePercent 1`, a porcentagem aparece ao lado do ícone e é a mesma do Plasma. Com `--key islandVolume 0` o item some; com `1`, volta.

Roda e botão do meio:

3. Com o mouse sobre o ícone de volume, gire a roda um dente para cima e um para baixo: o volume sobe e desce 2% por dente, sem passar de 0% nem de 100%. Sobre a hora, a roda não muda o volume. Sem a porcentagem ao lado do ícone, cada dente mostra o nível ("52%") na bolha de texto da ilha, centrada sob o ícone, por 1,6 s a partir do último dente (mod: 120033); com "porcentagem do volume" ligada, não aparece bolha. Com um touchpad, anote se o volume muda de modo suave ou aos saltos.
4. Com o volume mudo, gire a roda para cima: o mudo sai.
5. Se o volume estiver acima de 100% (o Plasma permite com "Aumentar o volume máximo"), a roda para cima não deve baixá-lo para 100%; para baixo, desce 2% por dente.
6. Clique com o botão do meio no ícone: fica mudo (xis no desenho, mudo no Plasma). Outro clique devolve o som.
7. Com dois dispositivos de saída ou mais (fones e alto-falantes, por exemplo), segure Shift e gire a roda sobre o ícone, um dente, e solte o Shift: o dispositivo de saída padrão passa para o seguinte (roda para baixo) ou o anterior (para cima), e o som que está tocando muda de dispositivo. Confira no Plasma qual ficou. **Anote se nada acontece:** a superfície da ilha não recebe o foco do teclado, e não foi possível conferir fora do compositor se o KWin entrega o Shift junto com a roda. Anote também se, com Shift, a roda passa a mudar o volume em vez do dispositivo.

Painel de som:

8. Clique no ícone de volume: abre um painel de 340 px de largura sob a pílula, com o bloco "Som" (a porcentagem à direita e um controle deslizante com o alto-falante na ponta). O nome do dispositivo abre a lista "Saída de som" (o padrão realçado e com a marca); "Mixer" abre o "Mixer de volume", com uma linha por aplicativo: um círculo com a inicial, o nome, a porcentagem e um controle deslizante (as vistas e a escolha com Shift e a roda em detalhe no roteiro 37).
9. Arraste o controle do bloco "Som": o volume do sistema acompanha, e o painel continua aberto. Clique no alto-falante dentro do controle: fica mudo, a porcentagem vira "Mudo" e o controle esvazia; outro clique devolve.
10. Clique em outro dispositivo da lista: ele passa a ser o padrão (confira no Plasma) e o som muda para ele. Volte ao anterior.
11. Arraste o controle de um aplicativo: só o volume dele muda (confira na aba "Aplicativos" do miniaplicativo do Plasma). Clique no círculo do aplicativo: ele fica mudo ("Mudo" no lugar da porcentagem, um xis vermelho no círculo); outro clique devolve.
12. Com o painel aberto, comece a tocar algo em outro aplicativo e depois feche esse aplicativo: a linha dele aparece e some sozinha, e o painel muda de altura. Anote os nomes que aparecem para cada aplicativo e se algum som que não é de aplicativo entra na lista.
13. Ligue ou desligue um dispositivo de saída (fones Bluetooth ou USB) com o painel aberto: a lista acompanha.
14. Opcional, pois interrompe por um instante o som de tudo que estiver tocando: reinicie o servidor de som com `systemctl --user restart pipewire-pulse`. O ícone some da pílula enquanto não há servidor e volta sozinho. A Ilha não pode cair.

No fim, devolva o volume e o dispositivo anotados e rode `for k in islandVolume islandVolumePercent; do kwriteconfig6 --file ilharc --group "<default>" --key $k --delete; done`.

## 13. Os ícones e a aba Ícones (tarefa 14)

Este roteiro grava em `~/.config/ilharc` e, nos passos 4 a 7, em `~/.local/share/ilha/pacotes` e `~/.local/share/ilha/meus-icones`. Os passos 4 e 5 usam a internet (cdn.jsdelivr.net). Substitui o passo 8 e a observação sobre ícones provisórios do passo 13 do roteiro 9.

1. Na pílula, a seta é um "v" invertido de traço fino; com "A seta de minimizar mantém a ilha aberta" ligada (aba Esconder, com a linha ligada) vira um alfinete, e um alfinete riscado enquanto mantém. O alto-falante do volume é o do pacote, com ondas conforme o volume e o mudo. A engrenagem sob a ilha, as setas do calendário, as abas e os cartões das Configurações têm ícones de traço fino, nítidos também com a tela em escala fracionária (125%, 150%).
2. Aba "Ícones": a lista tem onze linhas, "Fluent (embutido)" primeiro e com contorno azul, depois "Emoji", oito pacotes "(online)" e "Sua pasta…"; à direita de cada uma, o autor, a licença e quantos dos 217 ícones o pacote tem. O "Fluent (embutido)" mostra 217/217 (o mouse é um substituto: o Fluent não tem um mouse de 24 px). Não há "Windows" nem "Windows 10".
3. Clique em "Emoji": os ícones da ilha e das grades viram emojis, só a forma, na cor dos ícones. Nenhum ícone vira um quadrado cheio ou um quadrado vazio: os emojis que a fonte desenha como um ladrilho (Central de controle 🎛, Wi-Fi 📶, tocar/pausar, setas, informações) e os que a fonte não tem saem com o ícone do Fluent; os outros (sino, volume, lupa) são emojis. "Cores dos ícones" deixa de estar esmaecida; escolha "As próprias": os emojis ficam coloridos, e a Central de controle e o Wi-Fi voltam a ser emojis. Confira se o sistema tem uma fonte de emojis coloridos (Noto Color Emoji); sem ela os emojis saem em uma cor só. Volte a "Como a ilha".
4. Antes de clicar em um pacote online, confira que nada foi baixado: `ls ~/.local/share/ilha` não mostra `pacotes`. Clique em "Lucide (online)": a linha enche da esquerda para a direita com "Baixando… N%" e, ao fim, mostra a lixeira; os ícones da ilha mudam para os do Lucide. `ls ~/.local/share/ilha/pacotes/lucide-1.40.0 | wc -l` mostra cerca de 190 arquivos. Repita com cada um dos outros sete pacotes online: todos baixam até o fim, sem "Não veio tudo", e trocam os ícones.
5. Escolha "Fluent (embutido)" e de novo "Lucide (online)": a troca é imediata, sem "Baixando". Feche a Ilha (`systemctl --user restart ilha` ou encerre e abra): continua no Lucide, sem baixar. Sem internet, clique em outro pacote online: a linha diz "Não veio tudo: clique para tentar de novo" e os ícones continuam os do Fluent; a lixeira aparece também nessa linha e apaga o que chegou a vir.
6. Clique na lixeira do Lucide: a pasta `lucide-1.40.0` some, a escolha volta a "Fluent (embutido)" e a lixeira desaparece.
7. Clique em "Sua pasta…": abre o seletor de pastas do KDE, já em `~/.local/share/ilha/meus-icones`. Escolha uma pasta vazia: a linha passa a mostrar o nome da pasta e fica escolhida; a linha "Sua pasta" abaixo mostra o caminho e seus três botões deixam de estar esmaecidos.
8. Clique em "Salvar os ícones": a pasta ganha 217 arquivos `.svg`, um por ícone (`wifi.svg`, `battery-5.svg`...). "Abrir" mostra a pasta no Dolphin. Substitua `chevron-up.svg` por outra imagem com o mesmo nome (ou ponha um `chevron-up.png` depois de apagar o `.svg`): a seta da pílula muda em um instante, sem reiniciar. Clique em "Salvar os ícones" de novo: o arquivo trocado continua o seu.
9. Nas grades (seis grupos: Status, O que está tocando, Central de controle, Itens da pílula, Painéis e botões, Configurações), clique em um ícone: abre o seletor de arquivos do KDE; escolha uma imagem: a célula passa a mostrá-la e ganha um "x" no canto. Clique no pincel (canto de cima, à esquerda): abre o seletor de cores do KDE; a cor escolhida vale só para aquele ícone. O "x" devolve o ícone do pacote. Faça isso com "chevron-up" e confira a seta da pílula a cada passo.
10. Cancele cada um dos três seletores uma vez: nada muda.
11. Percorra a aba com o teclado: cada linha de pacote, cada célula, pincel e "x" recebe o foco (contorno ou ícone azul) e responde a Espaço.
12. Para voltar aos padrões: `for k in islandIconPack islandIconFolder islandIconFiles islandIconColors; do kwriteconfig6 --file ilharc --group "<default>" --key $k --delete; done`; apague `~/.local/share/ilha/pacotes` e `~/.local/share/ilha/meus-icones` se ainda existirem.

## 14. Entalhes (tarefa 10)

O que os testes não veem: várias superfícies layer-shell ao mesmo tempo, as dos lados ancoradas nos cantos da tela, e a faixa única do estilo Fixo.

Use as funções `op` e `area` do roteiro 7. A janela de Configurações também serve (aba Estilo): "Entalhes", "Linha que abre a ilha", "Curvas dos entalhes", "Esconder cada entalhe sozinho" e "Esconder o entalhe vazio". Faça em uma tela sem painel do Plasma no topo e anote à parte o que acontece com um painel no topo.

Estilo Ilha:

1. Rode `op islandPillNotches 1`. A pílula vira um entalhe no meio da borda de cima: colado à borda (sem os 6 px de distância), reto em cima, com cantos redondos embaixo e, de cada lado, uma curva côncava que o liga à borda, como o recorte de um MacBook. Hora e seta continuam nele. Compare com a captura "três entalhes" do README do mod (`https://i.imgur.com/iJUrPeu.png`), que foi feita com a curva a 100%.
2. Rode `op islandPillNotches 2`. Aparecem dois entalhes, um em cada canto de cima da tela, encostados na lateral: o da esquerda tem a hora e a seta; o da direita tem só o ícone de volume (sem servidor de som, ou com `op islandVolume 0`, fica vazio e pequeno: 56 px de largura). No canto, a curva de fora não existe: em vez dela há uma curva que desce pela lateral da tela, logo abaixo do entalhe. Confira que os dois encostam mesmo no canto, sem fresta de 1 px.
3. Rode `op islandPillNotches 3`. Três entalhes: o da esquerda vazio e pequeno, o do meio com a hora e a seta, o da direita com o volume. O ícone de volume aparece só nesse. Uma janela maximizada passa por baixo dos três.
4. Clique entre os entalhes e nas curvas ao lado deles: o clique deve chegar à janela de baixo. Só o corpo de cada entalhe recebe cliques.
5. Rode `op islandNotchCurve 0` (retângulos, sem curva alguma), `100` (curvas maiores; é a da captura do mod), `200` (cantos de baixo no máximo e curvas largas, de quase 70 px, ao lado) e volte com `op islandNotchCurve 75`. A forma muda na hora.
6. Clique na seta: os três viram linha juntos, cada um com a sua linha colada à borda. O mouse em qualquer uma das linhas (ou o clique nela) traz os três de volta.
7. Rode `op islandNotchOpen 3` e clique na seta: só a linha do entalhe da direita aparece; nos outros dois lugares não há linha e o clique passa para a janela de baixo. A linha da direita abre os três. `op islandNotchOpen 0` volta a mostrar todas.
8. Rode `op islandNotchEach 1`: cada entalhe ganha a sua seta e vira linha sozinho; a linha de um só abre esse um. Volte com `op islandNotchEach 0`.
9. Rode `op islandVolume 0` (o volume tem o seu próprio passo no 11) e `op islandNotchHideEmpty 1`: os entalhes vazios dos cantos somem; fica o do meio. Rode `op islandNotchSides 0000021`: o relógio vai para o entalhe da direita, que volta com a hora e a seta, e o do meio some. Clique na seta: a linha aparece no meio (o entalhe do sino, único caminho de volta) e na direita. `op islandNotchSides ""`, `op islandNotchHideEmpty 0` e `op islandVolume 1` voltam ao padrão. A posição de cada item por arrasto é da tarefa 13.
10. Clique com o botão direito em um entalhe: a engrenagem aparece sob esse entalhe e abre as Configurações. Em um entalhe de canto ela deve ficar inteira dentro da tela.
11. Com `op islandAutoHide 1`, deixe o mouse longe: os três viram linha juntos depois da espera; o mouse parado sobre um deles segura os três abertos.
    Clique na hora: o painel do calendário sai de trás do entalhe do relógio, sob a hora, e enquanto está aberto os entalhes não viram linha. Repita com `op islandPillNotches 2` (o relógio no canto esquerdo): o painel deve sair do canto, sem passar da lateral da tela.
    Com três entalhes, clique no ícone de volume: o painel de som sai de trás do entalhe da direita, sem passar da lateral da tela, e enquanto fecha continua saindo dele (não pula para o do meio). Com o mouse sobre o ícone, a dica "Volume" aparece inteira sob esse entalhe. Com `op islandNotchHideEmpty 1` e `op islandVolume 0`, o entalhe da direita some; com `op islandVolume 1`, volta. Volte com `op islandNotchHideEmpty 0`.

Estilo Fixo:

12. Rode `op islandAutoHide 0`, `op islandBar 2` e `op islandNotches 3` (o estilo Fixo guarda a sua própria escolha; a do estilo Ilha, `islandPillNotches`, fica como estava). Rode `area`: o y deve ser o de "antes" mais 30 e a altura a de antes menos 30, exatamente: a altura de uma só ilha, sem os 6 px de distância. Se forem 90 px, cada entalhe está reservando a sua faixa: registre.
13. A janela maximizada para logo abaixo dos entalhes, na largura inteira da tela.
14. Clique na seta: os três viram linha e a faixa é devolvida (`area` volta ao "antes"). Clique numa linha: os três voltam e a faixa é reservada de novo (`area`: os mesmos 30 px do passo 12), sem mudar opção alguma. Repita com o mouse sobre a linha (`op islandAutoHide 1` não serve aqui: escondendo sozinha, a ilha não reserva). Repita sem entalhes (`op islandNotches 0`): seta, `area` no "antes"; clique na linha, `area` de novo com a faixa da pílula. Com `op islandNotchEach 1`, a faixa só é devolvida quando o último entalhe vira linha.
15. Com `op islandNotchHideEmpty 1` os entalhes vazios somem e a faixa continua com 30 px (`area` não muda).
16. Rode `op islandPillHeight 130`: os entalhes ficam mais altos (39 px) e a faixa acompanha (`area`: menos 39). Com `op islandNotches 0` a faixa passa a 51 (a pílula de 39 e 6 de cada lado). Volte com `op islandPillHeight 100`.
17. Troque `op islandBar 0` e `op islandBar 2` algumas vezes: cada estilo volta com a sua quantidade de entalhes, sem superfície sobrando na tela nem faixa dobrada. `op islandBar 1`: a Barra nunca tem entalhes.
18. Com um painel do Plasma no topo: registre onde ficam os entalhes nos dois estilos (no estilo Ilha o esperado pelo protocolo é ficarem abaixo do painel; no Fixo, sobre ele). A tarefa 12 (Posição) decide o que fazer.
19. Para voltar aos padrões: `for k in islandBar islandNotches islandPillNotches islandNotchCurve islandNotchOpen islandNotchEach islandNotchHideEmpty islandNotchSides islandAutoHide islandPillHeight; do kwriteconfig6 --file ilharc --group "<default>" --key $k --delete; done`.

## 15. O que está tocando com reprodutores de verdade (tarefa 18)

Os testes automáticos exercitam o adaptador MPRIS só contra reprodutores simulados em um barramento privado, e o item e o painel só contra uma fonte de mídia simulada: nenhum teste controla um reprodutor da sessão. Este roteiro confere o adaptador real e o que só o compositor mostra.

**Atenção: os passos de 4 em diante tocam, pausam e trocam a música do reprodutor, e os passos 12 e 13 mudam volumes de verdade.** Anote o volume do sistema antes para devolvê-lo no fim. Use dois reprodutores com MPRIS, por exemplo o Elisa (ou o VLC) e um vídeo no Firefox.

Só leitura:

1. Com nada tocando, inicie a Ilha: não há item de mídia na pílula. Comece a tocar uma música no reprodutor: depois do relógio aparece a nota (a ordem usual do mod; a tarefa 13 a deixa mudar). Pause: a nota fica. Feche o reprodutor: a nota some.
2. Com `kwriteconfig6 --file ilharc --group "<default>" --key mediaTitle 1`, a nota dá lugar à capa (18 px) e ao título, cortado com reticências em 150 px. Confira que a capa é a do álbum (de arquivo local e de um site, no Firefox). Com `islandMediaTitleLimit 250` o título cabe mais largo; com `islandMediaMarquee 1`, um título longo rola enquanto toca e para quando pausa. Com `islandMediaCoverOnly 1`, só a capa.
3. Com `islandMediaAlways 1` e nada tocando, a nota fica na pílula; o clique nela abre o painel com "Nada tocando".

Controles:

4. Com `mediaButtons 1`, aparecem anterior, tocar/pausar e próxima à direita do item; cada um age no reprodutor, e tocar vira pausar enquanto toca. Com `islandMediaPlayOnly 1`, só tocar/pausar.
5. Gire a roda sobre o item: muda o volume do sistema, 2% por dente. Com `islandMediaWheel 1`, a roda para baixo passa para a próxima música e para cima volta à anterior, uma vez por dente mesmo girando rápido. Anote como fica com um touchpad.
6. Clique no item: abre o painel de 400 px com a capa, a música, o artista, o nome do aplicativo, a linha do tempo com o tempo decorrido e o que falta, e os três controles. A linha do tempo anda enquanto toca; clique no meio dela e a música pula para o meio. Um título ou artista longo rola.
7. Clique na capa: o aplicativo vem para a frente. **No Wayland o KWin pode recusar trazer a janela** (o pedido vai pelo `Raise` do MPRIS, e o aplicativo precisa de um aviso de ativação). Anote, para cada reprodutor, se a janela veio para a frente, só piscou na barra de tarefas ou nada aconteceu.

Vários aplicativos:

8. Toque nos dois reprodutores: aparecem fichas, "Automático" e uma por aplicativo (com a inicial do nome no lugar do ícone). No Automático, o painel e a pílula seguem o último que começou a tocar. Escolha a ficha do outro: os controles passam a valer para ele. Feche o escolhido: volta ao Automático.
9. Com uma só aba do Firefox tocando, conte as fichas: o `plasma-browser-integration`, o `playerctld` e o KDE Connect também registram nomes MPRIS, e a mesma música pode aparecer em duas fichas. Liste com `qdbus6 | grep mpris` e anote quais nomes aparecem para cada caso.
9a. Com a extensão Plasma Integration no navegador (Brave, Chrome ou Firefox) e uma só aba tocando, `qdbus6 | grep mpris` mostra dois nomes, o do navegador (`org.mpris.MediaPlayer2.brave.instance…`) e o `org.mpris.MediaPlayer2.plasma-browser-integration`, mas o painel mostra uma ficha só (ou nenhuma, se for o único reprodutor), como o miniaplicativo de mídia do Plasma: o reprodutor do navegador fica escondido enquanto a integração diz, em `kde:pid`, que é dele. Confira no passo 10 que o volume do aplicativo ainda aparece para essa ficha (o nome que sobra é do processo da integração, não do navegador: o casamento vai pelo programa ou pelo nome). Desligue a extensão: a ficha do navegador volta.

Ao vivo:

9b. Abra uma transmissão ao vivo (uma live da Twitch ou do YouTube) no navegador: o painel mostra capa, título e controles, mas sem a linha do tempo, sem o tempo decorrido e sem o que falta (o navegador manda uma duração inválida, `mpris:length` = 9223372036854775807; confira com `qdbus6 org.mpris.MediaPlayer2.<nome> /org/mpris/MediaPlayer2 org.mpris.MediaPlayer2.Player.Metadata`). Troque para um vídeo gravado: a linha do tempo volta. Faça isso com cada uma das aparências do painel.

Volumes e mixer:

10. Com o reprodutor tocando, o painel mostra o volume do aplicativo (com a inicial dele) e o do dispositivo (o alto-falante). Anote se o volume do aplicativo aparece para cada reprodutor: ele é achado pelo processo, pelo programa ou pelo nome, e algum navegador pode não casar.
11. O mixer começa recolhido; clique em "Mixer de volume": ele lista todos os aplicativos com som, inclusive os que não têm controle de mídia (um jogo, uma chamada). Feche e reabra o painel: está recolhido de novo.
12. Arraste o volume do aplicativo e confira na aba "Aplicativos" do miniaplicativo de volume do Plasma que só ele mudou. Arraste o do dispositivo e confira o volume do sistema.
13. Clique no círculo de um aplicativo no mixer: ele fica mudo; outro clique devolve.

No fim, devolva o volume anotado e rode `for k in mediaTitle islandMediaTitleLimit islandMediaMarquee islandMediaCoverOnly islandMediaAlways mediaButtons islandMediaPlayOnly islandMediaWheel; do kwriteconfig6 --file ilharc --group "<default>" --key $k --delete; done`.

## 16. A Central de controle com as redes de verdade (tarefa 25)

Os testes automáticos exercitam a Central contra fontes simuladas, e os adaptadores (KF6NetworkManagerQt e KF6BluezQt) contra um NetworkManager e um BlueZ simulados em um barramento privado. Este roteiro confere os adaptadores com o NetworkManager e o BlueZ da máquina e o que só o compositor mostra.

**Atenção: os passos 5 a 11 mudam o Wi-Fi, as conexões guardadas e o Bluetooth de verdade.** Tenha outra forma de voltar à rede (cabo, ou a senha anotada) e deixe o miniaplicativo de redes e o de Bluetooth do Plasma à vista para comparar.

Só leitura:

1. Inicie a Ilha. À esquerda do volume aparece o ícone da Central (dois controles deslizantes). **Iniciar a Ilha não pode mudar o Wi-Fi nem o Bluetooth:** compare com o Plasma. Com `kwriteconfig6 --file ilharc --group "<default>" --key islandNetwork 0` o ícone some; com `1`, volta.
2. Clique no ícone: abre sob ele um painel de 340 px com quatro blocos largos (Wi-Fi com o nome da rede, Bluetooth com o dispositivo conectado ou "Ligado", e "Não incomodar" e "Luz noturna" esmaecidos com "Ainda não disponível"), quatro quadrados esmaecidos (Projetar, Transmitir, Legendas, Acessibilidade), o bloco "Som" e a engrenagem no canto de baixo. A engrenagem fecha o painel e abre as Configurações.
3. Clique no bloco Wi-Fi (fora do círculo): a página "Wi-Fi" lista as redes do Plasma, a mais forte primeiro, com o sinal em quatro degraus, o cadeado nas protegidas e a rede em uso em azul com "Desconectar" e "Esquecer". Com uma placa de rede com fio, a primeira linha é "Cabo de rede · Conectado · 1 Gbps" (a velocidade do `nmcli -f CAPABILITIES.SPEED device show <placa>`) ou "· desconectado". A seta volta à página inicial.
4. A página "Bluetooth" lista só os dispositivos pareados (os do Plasma), os conectados em azul; fones e caixas conectados têm "Desconectar". Num computador sem Bluetooth, o bloco fica esmaecido com "Sem adaptador de Bluetooth"; sem Wi-Fi, "Sem adaptador de Wi-Fi" (e, com cabo, o bloco ainda abre a página com a linha do cabo).

Mudam o estado:

5. Clique no círculo do bloco Wi-Fi: o Wi-Fi desliga (confira no Plasma) e o círculo fica cinza com "Desligado"; outro clique religa. A chave na página Wi-Fi faz o mesmo.
6. Na lista, clique em uma rede guardada que não é a atual: a Ilha pede a conexão guardada, "Conectando…" aparece na linha e, conectada, ela vira a azul.
7. Clique em uma rede protegida nunca usada: abre a página da senha. **Clique no campo e digite:** anote se o teclado chega ao campo (o painel pede o teclado só sob demanda). Digite uma senha errada e "Conectar" (ou Enter): depois da tentativa, o motivo aparece ao lado do botão ("Senha incorreta"). Anote o motivo que aparece e o que o Plasma mostra; anote também se o Plasma abre o seu próprio pedido de senha por cima. Digite a certa: conectada, a página volta para a lista.
8. Passe o mouse em uma rede guardada e clique em "Esquecer": ela some de `nmcli connection show` na hora, sem perguntar de novo (o mod pergunta "Esquecer mesmo?"; aqui é um clique só).
9. "Desconectar" na rede em uso: a placa desconecta (o NetworkManager pode reconectar sozinho a outra rede guardada).
10. No Bluetooth, clique em fones ou caixa pareados e desligados: "Conectando…" e depois "Desconectar". O botão desconecta. Clique em um teclado ou mouse pareado: anote o que acontece.
11. A chave da página Bluetooth (ou o círculo do bloco) desliga o adaptador: confira no Plasma que o Bluetooth ficou desligado, e que `rfkill list bluetooth` **não** mostra "Soft blocked: yes" (a Ilha desliga pelo adaptador, não pelo rfkill). Religue.
    Depois desligue o Bluetooth **pelo miniaplicativo do Plasma** (que usa o rfkill) e tente religar pela Ilha: o esperado é não religar, pois a Ilha não mexe no rfkill. Anote o que o bloco mostra nesse caso ("Desligado"? sem adaptador?) e religue pelo Plasma.

Página aberta sozinha:

12. Clique no ícone de volume: o painel de som abre sozinho, com uma seta antes de "Som". A seta troca o painel pela Central inteira, no mesmo lugar. Na Central, clique no título "Som": abre a mesma página, e a seta volta à página inicial.
13. Com três entalhes (`op islandPillNotches 3`, do roteiro 7), o ícone da Central fica no entalhe da direita, antes do volume, e a Central sai de trás dele sem passar da lateral da tela.
14. Opcional: `systemctl restart NetworkManager` (pede senha de administrador) com a Central aberta: as listas esvaziam e voltam sozinhas; a Ilha não pode cair.

No fim, rode `kwriteconfig6 --file ilharc --group "<default>" --key islandNetwork --delete` e devolva o Wi-Fi e o Bluetooth como estavam.

## 17. Animações configuráveis (tarefa 08)

O que os testes não veem: o movimento no compositor de verdade, no ritmo da tela, e quantos quadros a ilha desenha com um limite.

Use a função `op` do roteiro 7, ou a aba Animações das Configurações ("Animações", "Quantas", "Velocidade" e "Quadros por segundo"). As quatro opções ficam juntas em `animationsIsland` (1 + ligado + nível × 2 + quadros × 8 + velocidade × 32); os valores abaixo já vêm somados.

1. Padrão: `op animationsIsland 4002` (todas, 125%, o ritmo da tela). Clique na seta e na linha algumas vezes: a pílula abre quicando um pouco (passa do tamanho e volta) e minimiza sem quicar. Abra o calendário: o painel sai para os lados e logo depois desce.
2. Parciais: `op animationsIsland 4004`. A pílula abre sem passar do tamanho, ainda animando. Troque o tema na aba Aparência (ou o modo claro e escuro do Plasma, com "Automático"): as cores trocam na hora, sem se misturar.
3. Nenhuma: `op animationsIsland 4006`. Abrir, minimizar, a linha crescendo sob o mouse, o calendário abrindo e fechando: tudo salta para o fim, sem quadros no meio. O painel aparece inteiro de uma vez (sem o instante esticado só para os lados). Com "Apagar a linha depois de" em 30 s, a linha some de uma vez.
4. Desligadas: `op animationsIsland 4001`. O mesmo que "nenhuma". Na aba Animações, "Quantas" e "Velocidade" ficam esmaecidas com "Precisa de “Animações” ligado" ("Quadros por segundo" não: no mod também não).
5. Velocidade: `op animationsIsland 1602` (50%): tudo leva o dobro do tempo de 100%. `op animationsIsland 6402` (200%): metade. Na aba, o controle vai de 50 a 200 de 10 em 10.
6. Limite de quadros, numa tela de 120 Hz ou mais: `op animationsIsland 4026` (30 por segundo). Abrir e minimizar ficam visivelmente aos saltos, mas levam o mesmo tempo que no ritmo da tela. `4018` (60) e `4010` (90) ficam no meio. Para contar os quadros: pare o serviço (`systemctl --user stop ilha`) e rode em um terminal `QSG_RENDER_TIMING=1 QT_FORCE_STDERR_LOGGING=1 ilha 2>&1 | grep --line-buffered "Frame prepared"` (sem `QT_FORCE_STDERR_LOGGING=1` o registro vai para o journal, não para o terminal). Cada linha começa com `[window 0x…]`: conte só as da janela da pílula (a que aparece ao clicar na seta), de cada clique até 1,5 s depois. No ritmo da tela (`4002`), abrir e minimizar dão cerca de meio segundo de quadros da tela (de 80 a 100 numa tela de 200 Hz); com 30, de 12 a 15; com 60, de 25 a 30; com 90, de 35 a 45. Registre os números. Volte com `systemctl --user start ilha`.
7. Mude a velocidade arrastando o controle com a pílula em movimento: a animação muda de ritmo sem saltar.
8. Volte ao padrão com `kwriteconfig6 --file ilharc --group "<default>" --key animationsIsland --delete`.

## 18. Posição (tarefa 12)

O que os testes não veem: as âncoras e margens da superfície no compositor, a ilha sobre os painéis do Plasma, o arrastar com o mouse de verdade e os painéis abrindo para cima ou para o lado.

Grava em `~/.config/ilharc`. Use a função `op` do roteiro 7 ou a janela de Configurações (aba Posição; "Mover a pílula arrastando" e "Em pé nas laterais" ficam na aba Estilo). Faça com o painel do Plasma embaixo (o padrão) e repita os passos 2 e 3 com ele no topo.

1. Aba Posição: a linha "Posição" tem uma grade de 54 × 32 à direita, com nove pontos e o do meio de cima azul. Clique em cada um dos nove: a pílula vai na hora para o canto ou o meio da borda correspondente, a 6 px das bordas da tela (no meio da tela, no meio). Nas bordas de cima e de baixo e nos cantos ela continua deitada; no meio da esquerda e da direita fica em pé, com 46 px de largura e só o relógio (sem segundos nem data).
2. Com a pílula embaixo (meio de baixo e os dois cantos de baixo): ela fica logo acima do painel do Plasma, sem cobri-lo. Clique no relógio: o calendário abre para cima, a 8 px da pílula, sem sair da tela. Com o volume, o painel de som também abre para cima.
3. Com a pílula em pé (meio da esquerda e da direita): clique no relógio; o calendário abre ao lado, para o meio da tela, no meio da altura da pílula. Clique com o botão direito: a engrenagem aparece ao lado da pílula, para o meio da tela.
4. Com a linha ligada (aba Esconder, "Esconder como linha"), deixe a ilha virar linha em cada lugar: embaixo, a linha fica na borda de baixo; em pé, a linha fica em pé, colada à lateral; e o mouse nela traz a ilha de volta. No meio da tela a ilha não vira linha.
5. "Distância da borda": arraste o controle até 48: a pílula se afasta de todas as bordas, em qualquer lugar da grade; volte a 6.
6. Ligue "Mover a pílula arrastando" (aba Estilo). Arraste a pílula pela tela: ela segue o mouse sem tremer nem disparar. Anote se ela dá um salto no primeiro movimento (a superfície passa a cobrir a tela no começo do arraste). Solte a menos de uns 64 px de um canto ou do meio de uma borda: encaixa nele, e o ponto azul da grade acompanha. Solte longe de tudo: fica ali, e a grade mostra um ponto azul fora dos nove. Um clique simples no relógio continua abrindo o calendário.
7. Com a ilha em um lugar solto (passo 6), feche e abra a Ilha (`systemctl --user restart ilha`): ela volta ao mesmo lugar. Anote se, com o painel do Plasma embaixo, um lugar solto perto da borda de baixo encosta no painel (as margens contam da tela inteira).
8. Estilo Fixo sem entalhes, pílula no meio de baixo: maximize uma janela; ela para acima da faixa da ilha. Com a pílula em pé à direita, a janela maximizada para à esquerda da faixa de 58 px. No meio da tela nada é reservado.
9. Escolha a Barra, e depois entalhes no estilo Ilha: a grade e "Distância da borda" ficam esmaecidas, com "A barra fica no topo" / "Os entalhes ficam no topo" e "Desligado no estilo barra" / "Desligado com os entalhes (estilo Fixa)" sob o nome; clicar na grade não muda nada. "Posição e ícones por app" fica esmaecida com os entalhes e, no Fixo e na Barra, com "ainda não disponível".
10. Posição e ícones por app (estilo Ilha, sem entalhes): use outro app (o Kate, por exemplo) e volte às Configurações; ele aparece em "Adicionar um app usado há pouco". Clique nele: entra na lista com a grade, um interruptor por item da pílula (mod: AppItemChip; aceso aparece com o app em foco, apagado fica escondido; os que estão desligados para todos nascem apagados), as escolhas "Segundos", "Dia da semana", "Dia e mês", "Ano" e um "×". Escolha o canto de baixo, à esquerda, apague "Volume" e ligue "Segundos". Ligue também um item desligado para todos (por exemplo "Botão de anotações") e apague "Bandeja". Ponha o Kate em primeiro plano: a ilha vai para o canto de baixo, sem o volume e sem a bandeja, com o botão de anotações, com segundos; troque para outro app: volta ao lugar e aos itens de todos (sem as anotações). Com o Kate na frente e o arrastar ligado, arraste a pílula: o lugar novo fica sendo o do Kate. O "×" o tira da lista. Rode também de uma cópia renomeada (por exemplo `ilha-teste`): nem ela nem a `ilha` aparecem em "Adicionar um app usado há pouco", mesmo depois de abrir painéis e de deixar as Configurações na frente (tarefa 34).
11. Posição e ícones por app, o resto (issue 117; mod 90364-90397, 101322-101349, 74956, 44150-44276). Com o Kate na lista da aba Posição: a lista mostra "Relógio no meio", "Botões da mídia", "Capa e título", uma tira com os itens do app e as setas ‹ e › de cada um, e dois controles, "Borda" e "Tamanho". Mova o "Tamanho" para 130%: com o Kate na frente a ilha cresce; outro app, volta ao tamanho de todos; leve o controle de volta ao valor de todos e o tamanho próprio some. Faça o mesmo com a "Borda". Na tira, passe o volume para trás do relógio com ‹: com o Kate na frente a pílula troca a ordem; "Ordem de todos" desfaz. Com uma mídia tocando, desligue "Botões da mídia" e ligue "Capa e título" no Kate: só o Kate muda. Ligue "Relógio no meio" (na Barra). Com o Kate com os itens próprios, ligue nele um botão da Central na pílula que esteja desligado para todos (por exemplo o de bloquear) e a mídia desligada para todos: com o Kate na frente aparecem. Estilos Fixo e Barra: o título vira "Ícones por app (estilo Fixo)" ou "(Barra)", cada estilo com a sua lista (um app adicionado na Barra não aparece no Fixo), sem grade, "Borda" nem "Tamanho"; ícones, relógio, mídia e ordem valem com o app na frente. Texto antigo: um `ilharc` com `appPlaces` guardado antes desta versão continua valendo; os grupos que vieram depois da escolha do app seguem o que está ligado para todos. Diferenças do mod: a ordem do app se muda pelas setas, não arrastando; arrastar um item na própria pílula com o app na frente muda a ordem de todos; levar o controle ao valor de todos apaga o valor próprio.
11. Com a pílula já levada a um canto de baixo, escolha a Barra no topo, na esquerda e na direita: em cada uma a barra encosta na sua borda de ponta a ponta, sem afastamento. Volte ao estilo Ilha: a pílula volta ao canto.
12. Estilo Fixo, pílula no meio de baixo, com o painel do Plasma embaixo: a pílula fica dentro da sua faixa (com `area`, a área termina 42 px acima do painel; a pílula fica entre o fim da área e o painel, a 6 px de cada um), sem cobrir o painel do Plasma. Clique no relógio: o calendário abre para cima, a 8 px da pílula. Clique na seta e na linha algumas vezes: a linha fica logo acima do painel do Plasma, e a pílula, reaberta, volta à faixa; anote se ela aparece por um instante sobre o painel antes de subir (a área livre vem do script do KWin, um pouco depois de a faixa mudar). Repita com a área de trabalho vazia (todas as janelas minimizadas, nenhuma maximizada) e também logo depois de `systemctl --user restart ilha` no Fixo embaixo: o script só reenvia a área livre quando uma janela, a tela ou a área de trabalho muda; se a pílula ficar sobre o painel (ou a linha 42 px acima dele) até outra janela se mexer, registre. Com a pílula em pé à direita, o calendário continua no meio da altura dela. Com o Fixo ligado, troque o lugar sem desligá-lo (`op placeY 1000`, `op placeY 0`, `op placeX 1000; op placeY 500`, de volta a `op placeX 500; op placeY 1000`), sem passar o mouse na pílula: a cada troca a faixa vai para a borda nova (`area`) e a pílula fica nela, também da lateral para baixo (issue 39). Embaixo, pare o mouse na seta até a dica "Minimizar" aparecer e clique: minimiza no primeiro clique.
13. Com o Kate (passo 10) na frente, clique no relógio e depois dentro do calendário: a ilha continua no canto do Kate, sem o volume e com segundos, enquanto o painel está aberto, e continua lá depois de fechá-lo com Esc. Repita da cópia renomeada do passo 10 (tarefa 34). Clique nas Configurações da Ilha, com o Kate logo atrás: a ilha segue no canto do Kate.
14. Para voltar aos padrões: `for k in placeX placeY appPlaces islandGap islandFreeDrag islandVerticalSides; do kwriteconfig6 --file ilharc --group "<default>" --key $k --delete; done`.

## 19. Ordem dos itens (tarefa 13)

O que os testes não veem: a ilha de verdade mudando enquanto se arrasta na prévia, o Ctrl chegando a uma superfície da ilha que não tem o foco do teclado, e o arrastar de um entalhe para outro, que atravessa superfícies diferentes do compositor.

Grava em `~/.config/ilharc` (`islandOrder` e `islandNotchSides`). Deixe algo tocando, para o item "o que está tocando" aparecer, e o volume e a Central de controle à mostra.

1. Abra as Configurações, aba Estilo: no topo há a prévia, um cartão de 66 px com uma pílula cinza e uma ficha por item na ordem da ilha (aplicativos com notificações, Central de controle, volume, "12:00", sino, nota musical, nessa ordem quando nada foi mudado) e "+ Linha" no fim; embaixo, "Arraste para mudar a ordem · clique para esconder". A prévia também está nas abas Geral a Ícones da bandeja, O que está tocando, Relógio e calendário, Notificações e Avisos, e não em Sobre, Logs nem Novidades.
2. Arraste a ficha do volume para depois da nota, devagar, sem soltar: a ficha segue o mouse, as outras abrem espaço, e a ilha na tela já troca os itens de lugar antes de você soltar. Solte: fica assim. Feche e abra a Ilha (`systemctl --user restart ilha`): a ordem continua.
3. Clique na ficha do volume: o volume sai da ilha e da prévia, e a chave "Volume" das Configurações fica desligada; ligue-a de novo pela chave. Um clique em "12:00" não esconde o relógio.
4. Clique em "+ Linha": uma linha fina aparece na prévia e na ilha, depois do primeiro item, com meia altura da pílula e cinza. Arraste-a entre dois outros itens; um clique nela a tira. Clique "+ Linha" oito vezes: o botão some.
5. Estilo Ilha com entalhes "três" (aba Estilo): a prévia vira a borda da tela com três entalhes, cada um com os seus itens, e a dica diz "Arraste de um entalhe para outro". Arraste o relógio para o entalhe da esquerda: na tela, o relógio passa para o entalhe da esquerda enquanto você arrasta. Com "nos cantos", o mesmo entre os dois.
6. Ctrl + arrastar na ilha (sem entalhes): com outra janela em foco (o Kate, por exemplo), segure Ctrl, ponha o mouse sobre o volume na ilha e arraste-o para depois do relógio: uma marca azul mostra onde ele cai; solte e o volume vai para lá; o painel aberto fecha ao começar. Anote se o Ctrl é visto: a superfície da ilha não recebe o teclado, e no Wayland a tecla pode não chegar até ela. Se nada acontecer, repita com a janela de Configurações em foco e anote se aí funciona.
7. Ctrl + arrastar entre entalhes (três entalhes): segure Ctrl e arraste o volume do entalhe da direita até passar da ponta esquerda dele, em direção ao do meio, e solte: ele vai para o fim do entalhe do meio. Anote se o compositor continua mandando o mouse ao entalhe de origem fora dele (sem isso o item não muda de entalhe).
8. Desligue "Mudar a ordem com Ctrl + arrastar na ilha" (aba Estilo): Ctrl + arrastar não faz mais nada; um clique simples nos itens continua abrindo os painéis.
9. "Relógio no meio" (aba Relógio e calendário): com a ordem volume, nota, relógio, ligue: o relógio vai para entre os itens, onde os dois lados ficam mais parecidos; com "Capa e título na pílula" ligado (aba O que está tocando), ele muda de lado conforme a largura do título. Na prévia, sem entalhes, a ficha do relógio sai (ele vai para o meio sozinho).
10. Para voltar aos padrões: `for k in islandOrder islandNotchSides islandClockCenter islandOrderDrag; do kwriteconfig6 --file ilharc --group "<default>" --key $k --delete; done`.

## 20. Aparências do painel de mídia (tarefa 19)

Os testes desenham por software, fora da tela: as capas saem de cantos retos (a máscara que as arredonda precisa da placa de vídeo), e o movimento da linha ondulada e das trocas de música só se vê no compositor. Este roteiro confere isso com um reprodutor de verdade.

**Atenção: os passos tocam, pausam e trocam a música do reprodutor.** Use um com capas (o Elisa com um álbum que tenha capa, ou o Spotify, que manda a capa por https). Mude as opções com `kwriteconfig6 --file ilharc --group "<default>" --key <chave> <valor>` (ou pela aba O que está tocando das Configurações) e abra o painel clicando no item de mídia.

1. `islandMediaStyle 0` (a usual): a capa de 96 com os cantos redondos (raio 10), sem borda quadrada aparecendo por trás.
2. `islandMediaStyle 1` (Pixel): a capa enche um cartão de cantos bem redondos (28), escurecida por cima na cor da capa; o ícone do aplicativo (a inicial) em cima à esquerda; o título e o artista embaixo, com o tocar grande e claro à direita. Tocando, a linha do tempo ondula e anda devagar para a esquerda; ao pausar, a onda se endireita em meio segundo e o tocar vira círculo (tocando, um quadrado redondo). Os tempos só aparecem com o mouse sobre a linha. Troque para um álbum de outra cor: o cartão e o tocar mudam de tom.
3. `islandMediaStyle 2` (One UI): um cartão bem redondo na cor da capa (escura no tema escuro, clara no claro), a capa pequena (56) à esquerda com a música ao lado, a linha fina com os tempos e os três controles espalhados embaixo.
4. `islandMediaStyle 3` (Windows 11): um cartão de cantos pequenos com borda fina, o nome do aplicativo em cima, a capa (88) à direita, botões pequenos sob a música, a linha na cor de destaque com o botão redondo cinza.
5. `islandMediaStyle 4` (só a capa): a capa grande (256) com os botões numa faixa escura sobre o pé dela e a linha branca no pé da faixa; o título e o artista só aparecem com o mouse sobre a capa. Os cantos da faixa acompanham os da capa.
6. `islandMediaPanelSize 150` com cada aparência: o painel inteiro cresce, os textos continuam nítidos (sem borrar) e os cliques caem nos controles. Numa tela baixa (1366×768 ou menos), o tamanho 200 para antes de o painel passar da tela.
7. Animações: em `animationsIsland 4002` (todas), troque de música com `mediaTitle 1`: na pílula o título de antes sobe e sai enquanto o novo sobe de baixo, a capa de antes esmaece na nova e a largura da pílula acompanha. Em `4004` (parciais) e `4006` (nenhuma) a troca é na hora e a linha do Pixel fica parada (a onda aparece, sem andar).
8. Com `mediaButtons 1` e `islandMediaButtonsSize 200`, os botões da pílula ficam maiores, mas nunca mais altos que a pílula.
9. Com `mediaTitle 1`, uma música de título curto (por exemplo "Wave") mostra "Wave · artista" na pílula.
10. `islandMusicLine 1`: minimize a ilha com a seta enquanto toca. A linha vira uma pílula fina e preta encostada no topo, só com os cantos de baixo redondos, com a capa de 12 à esquerda (a nota, sem capa). Passe o mouse e clique nela: a ilha volta. Pause e espere 3 s: volta a ser a linha cinza de sempre. Com a pílula embaixo (roteiro 18), a pílula fina encosta na borda de baixo, com os cantos de cima redondos; em pé, fica a linha de sempre. Ao lado da capa não há as barras que se mexem do mod (o visualizador está fora do núcleo).
11. Volte ao padrão apagando as chaves usadas com `kwriteconfig6 --file ilharc --group "<default>" --key <chave> --delete`.

## 21. Eventos, agendas e feriados no calendário de verdade (tarefa 16)

Os testes automáticos exercitam os eventos, o lembrete e as agendas contra o relógio da ilha dado à mão, arquivos em pastas temporárias e um servidor HTTP local; nenhum teste fala com a internet nem com as agendas do usuário. Este roteiro confere o que só a sessão real mostra: o teclado no painel, o lembrete depois de suspender, uma agenda online e o seletor de cor (que só o compositor mostra por cima ou por baixo do painel).

Os eventos ficam no valor `events` do `ilharc` e as agendas no valor `agendas`. Antes, guarde uma cópia: `cp ~/.config/ilharc ~/ilharc.antes`.

Eventos e editor:

1. Clique no relógio: sob o mês aparecem "Eventos, <hoje>", "Nenhum evento" e "+  Novo evento". Clique em "+  Novo evento": o editor abre com o título, "Dia todo", a hora 09:00, o sino ligado e a linha "Na pílula, na hora do evento (às 9h no dia todo)". **Digite um título:** anote se o teclado chega ao campo (o painel pede o teclado só sob demanda, como na senha do Wi-Fi do roteiro 16). Desligue o sino: a linha vira "Sem lembrete (o sino liga)".
2. Ponha a hora daqui a dois minutos (as setas, a roda, ou clique no número e use as setas do teclado ou digite) e "Adicionar": a linha do evento aparece com a barra vermelha, a hora e o sino; o dia ganha um ponto no mês. Clique no evento: ele abre no editor com "Salvar". O "x" da linha apaga na hora.
3. Clique em outro dia: o título vira "Eventos, <aquele dia>" e o dia fica em um anel. Clique no título do mês: volta a hoje.

Lembrete:

4. Crie um evento com o sino para daqui a dois minutos e feche o painel. Na hora, a pílula se alarga com o sino, o título e a hora, e fica até o "x". Com a ilha como linha (`islandAutoHide 1`), o lembrete traz a pílula de volta. Clique no texto: abre o calendário no dia do evento. Não há som: anote se fez falta.
5. Crie um evento com o sino para daqui a cinco minutos e **suspenda o computador** por dez minutos. Ao voltar, o lembrete aparece uma vez, com "·  Perdido" e o sino em laranja. Feche-o, feche e reabra a Ilha (`systemctl --user restart ilha`): não aparece de novo.

Agendas:

6. Clique na engrenagem à esquerda das setas: a vista "Agendas" mostra o texto de ajuda, o campo "Link ou caminho do .ics", a cor de hoje e "Ocultar eventos passados depois de". Escreva `http://exemplo.org/a.ics` e "Adicionar": "Só links https ou caminhos de arquivos".
7. Cole o "Endereço secreto no formato iCal" de uma agenda do Google (ou outro link https .ics que você use): a linha mostra "Lendo…" e depois "<N> eventos", com o nome da agenda. Volte ao mês: os dias com evento ficam na cor da agenda, e "Próximos eventos" lista os quatro seguintes. Confira um evento criado em outro fuso (por exemplo, numa agenda de Nova York): ele aparece na hora local.
8. Cole o endereço de uma página comum (`https://kde.org`): "Não é um link .ics". Tire-a pelo "x".
9. Exporte um .ics de um arquivo (por exemplo do KOrganizer ou do Thunderbird) e cole o caminho dele: os eventos aparecem, só para leitura (o clique neles não abre o editor). Edite o arquivo e reabra o calendário: a mudança aparece.
10. Para conferir o limite de 15 minutos, rode `ss -tnp | grep ilha` (ou observe o tráfego) ao abrir e fechar o calendário várias vezes: o link só é baixado de novo depois de 15 minutos.
11. Clique no ponto colorido de uma agenda: o seletor de cor ("Cor da agenda") abre dentro da própria superfície do painel, no meio da tela e por cima do painel, com o resto da tela escurecido; o KWin não mostra uma janela nova (tarefa 31: em janela própria ele ficava por baixo da superfície, sem mouse nem teclado). Confira: arrastar no quadrado e na faixa de matiz muda a cor; clicar no campo "Hex" e digitar `#34c759` muda a amostra; "Cancelar" e Esc fecham só o seletor, sem mudar a cor (o painel continua aberto e responde); um clique fora do seletor também o fecha sem fechar o painel; "OK" aplica a cor ao ponto e aos dias da agenda. Abra o seletor de novo e feche o painel pela pílula: ao reabrir o calendário, o seletor não volta. Os rótulos do seletor seguem o idioma da ilha, mesmo com o sistema em outro: "Cor" (tarefa 38; sem o pacote de traduções do Qt, fica em inglês), "OK" e "Cancelar" (issue 41; vêm do KDE, e sem o catálogo do KDE no idioma ficam em inglês). "Cancelar" aparece inteiro (tarefa 40).

Cor de hoje, passados e cartão:

12. Em "Cor de hoje", "Destaque" usa a cor de destaque do Plasma; "Escolher" abre o mesmo seletor ("Cor de hoje"), com as conferências do passo 11. Com uma cor clara (amarelo), o número de hoje fica escuro. Repita com o calendário em cartão (passo 14), pelo botão "Agendas".
13. Em "Ocultar eventos passados depois de", escolha "1 dia" e vá a um dia de semanas atrás com evento: ele some, e aparece "Mostrar 1 ocultos". O ponto do dia continua no mês.
14. Com `kwriteconfig6 --file ilharc --group "<default>" --key islandCalendarBigDay 1`, o calendário abre como cartão: o dia escolhido grande à esquerda, com a semana, o mês no meio, e à direita o botão "Agendas", os eventos do dia e os próximos. Os botões de alarme e de timer do mod não existem aqui.
15. Com `islandCalendarEvents 0`, o calendário mostra só a hora e o mês; o lembrete do passo 4 continua saindo.

Feriados:

16. Ligue "Feriados no calendário" na aba "Relógio e calendário" das Configurações (o nome da opção ainda diz "acessa a internet", texto do mod; a Ilha não acessa). Desligue a rede: os feriados oficiais do país do sistema aparecem em verde no mês, no dia e em "Próximos feriados". Anote o país detectado (o do idioma do sistema, `locale`) e se os feriados conferem.

No fim, devolva o arquivo: `cp ~/ilharc.antes ~/.config/ilharc`.

## 22. Notificações observadas (tarefa 20)

O que os testes não veem: o plasmashell de verdade aceitando a Ilha como observadora e chamando o objeto dela, o clique chegando ao aplicativo que enviou, o aviso e a lista no compositor, e o plasmashell reiniciado. A Ilha nunca pede o nome `org.freedesktop.Notifications`: o Plasma continua mostrando as notificações dele, e limpar na Ilha não apaga nada no Plasma.

Com a Ilha rodando (`systemctl --user restart ilha`), em um terminal:

1. Confira que o dono do serviço continua o plasmashell: `qdbus6 org.freedesktop.DBus /org/freedesktop/DBus org.freedesktop.DBus.GetConnectionUnixProcessID $(qdbus6 org.freedesktop.DBus /org/freedesktop/DBus org.freedesktop.DBus.GetNameOwner org.freedesktop.Notifications)` e `pidof plasmashell` dão o mesmo número.
2. `notify-send -a Teste "Olá" "Primeira notificação"`: o Plasma mostra o aviso dele, como sempre. A Ilha mostra o dela saindo de trás da pílula, sob ela, com "Olá" e "Primeira notificação" ao lado de um círculo com "T"; some sozinho depois de uns 5 s (o mouse sobre ele o segura). Na pílula, antes dos outros itens, aparece um círculo "T" com um "1" vermelho no canto, e o sino, depois do relógio, ganha um ponto vermelho. Fora do aviso, os cliques continuam indo para as janelas de baixo.
3. Mande outra igual e depois uma de outro aplicativo (`notify-send -a Outro "Oi"`): o "T" passa a "2", e o "O" aparece ao lado dele.
4. A foto de quem enviou: `notify-send -a Teste --hint=string:image-path:<um arquivo .png qualquer> "Com foto"`: o aviso mostra a imagem no lugar da inicial (recortada em quadrado, por ora). Uma mensagem com a foto do contato (por exemplo, do KDE Connect ou de um aplicativo de conversa) também deve mostrar a foto: anote se mostra.
5. A ação padrão: `notify-send -a Teste -A default=Abrir "Com ação" "Clique no aviso"` (o terminal fica esperando). Clique no corpo do aviso da Ilha: o terminal escreve `default` e volta. Repita e clique no "T" da pílula: o mesmo, e o "T" sai da pílula.
6. Mande uma e clique no "x" do aviso: ele fecha. Mande outra de "Teste": o aviso aparece. Agora clique na seta (para cima) do aviso: ele fecha e, por um minuto, as de "Teste" não viram aviso (mas contam na pílula); uma de "Outro" vira. Passado o minuto, as de "Teste" voltam a virar aviso.
7. Clique no sino: abre a lista, a mais nova em cima, e o ponto vermelho sai. Com um painel aberto, uma notificação nova espera ele fechar para virar aviso (tarefa 21).
8. `for i in $(seq 20); do notify-send -a Teste "Número $i"; sleep 0.3; done`, e abra a lista: ela para na metade da altura da tela e rola com a roda, deslizando até o ponto (com "Animações" desligadas na aba Animações, pula direto). O "x" de uma a tira da lista; "Limpar tudo" tira todas. Abra o histórico de notificações do Plasma (o sino da bandeja do Plasma): elas continuam lá.
9. O aplicativo retira a sua: `id=$(notify-send -p -a Teste "Vai sumir")`, depois `gdbus call --session --dest org.freedesktop.Notifications --object-path /org/freedesktop/Notifications --method org.freedesktop.Notifications.CloseNotification $id`: some da lista e da pílula da Ilha. Anote: fechar no aviso ou no histórico do Plasma, ou o aviso do Plasma expirar, não chega à Ilha (o Plasma só repassa o fechamento pedido pelo aplicativo; `server_p.cpp` do plasma-workspace 6.7 e 6.8), e a notificação continua na Ilha até ser lida ou limpa nela.
10. Com o KDE Connect pareado a um celular, se houver: notificações de aplicativos diferentes do celular viram um ícone só, com a contagem somada; desligue "Um ícone por app" (aba Notificações) e elas se separam. Anote o nome que aparece.
11. Entalhes "três" e "Esconder o entalhe vazio" (aba Estilo), com nada na esquerda: o entalhe da esquerda some; mande uma notificação: ele volta com o ícone do aplicativo; limpe tudo na lista: some de novo.
12. Aba Notificações das Configurações: "Notificações (sino)", "Ícones dos apps com notificações" e "Um ícone por app" estão normais (não esmaecidas); desligar as duas primeiras tira o sino e os ícones da pílula.
13. Opcional, reinicia o painel do Plasma: `systemctl --user restart plasma-plasmashell`. Quando ele voltar, mande `notify-send -a Teste "Depois"`: a Ilha mostra o aviso de novo, sem reiniciar.
14. Para voltar aos padrões: `for k in islandBell islandApps islandGroupApps; do kwriteconfig6 --file ilharc --group "<default>" --key $k --delete; done`.

## 23. Bandeja na pílula (tarefa 23)

Depois da tarefa 24, nada fixado deixa só "⋯" na pílula, o botão do meio fixa e o clique direito abre o menu do aplicativo: para os passos 1, 5 e 11, fixe antes os ícones (botão do meio na lista de "⋯") e siga o roteiro 27.

O que os testes não veem: o watcher de verdade (o kded6) e a bandeja do painel do Plasma ao lado da ilha, aplicativos de verdade com os seus ícones do tema, e o que cada um faz com o clique, o botão do meio e a roda. Os testes usam um watcher e itens simulados em barramento privado.

Tenha à mão dois ou três aplicativos com ícone na bandeja (o KDE Connect, o Discord ou o Telegram, o Steam, o Nextcloud...) e o painel do Plasma com a bandeja à mostra. A ilha não grava nada novo; a chave é `islandTray` (aba Ícones da bandeja, "Ícones dos outros apps").

1. Com a ilha parada, anote os ícones da bandeja do painel. Inicie a ilha (`systemctl --user restart ilha`): os ícones dos mesmos aplicativos aparecem na pílula, lado a lado, antes da Central de controle (na ordem usual), com o ícone de cada um. Os que o painel esconde em "Mostrar ícones ocultos" por estarem em segundo plano (Passive) não aparecem na pílula.
2. A bandeja do painel continua igual: os mesmos ícones, e o clique, o menu e a roda neles funcionam como antes. Confira com `qdbus6 org.kde.StatusNotifierWatcher /StatusNotifierWatcher org.kde.StatusNotifierWatcher.RegisteredStatusNotifierItems` que os itens são os mesmos, e com `qdbus6 | grep StatusNotifierHost` que há duas hospedeiras (a do Plasma e a da ilha, `org.kde.StatusNotifierHost-<pid da ilha>`). `qdbus6 --session org.freedesktop.DBus /org/freedesktop/DBus org.freedesktop.DBus.GetNameOwner org.kde.StatusNotifierWatcher` continua dando o kded6.
3. Passe o mouse sobre um ícone na pílula: o nome do aplicativo aparece sob o ícone. Anote se algum nome longo sai cortado. A dica espera o tempo de clique duplo do sistema (Configurações do sistema › Mouse; `DoubleClickInterval` no `kdeglobals`, 400 ms por padrão) antes de aparecer; com uma dica à mostra, passar ao ícone vizinho troca na hora; saindo da pílula e voltando, espera de novo. Mude o intervalo (por exemplo para 1000 ms), reinicie a ilha e confira que a espera acompanha (mod: 119737-119740). A dica do relógio vale mesmo com "Dicas" desligada (117014).
4. Clique em um ícone: o aplicativo faz o mesmo que com o clique no painel (em geral, mostra ou esconde a sua janela). Anote se a janela vem para a frente: o painel do Plasma manda um token de ativação antes do clique (ProvideXdgActivationToken) e a ilha ainda não, então o KWin pode deixá-la atrás das outras. Anote também se algum aplicativo abre algo num lugar estranho da tela: o ponto enviado é o meio do ícone, medido pela superfície da ilha.
5. Botão do meio e roda: em um aplicativo que os usa (o volume de um tocador, o KDE Connect), o resultado é o mesmo do painel.
6. Abra e feche um aplicativo com ícone na bandeja: o ícone entra e sai da pílula. Num que muda de ícone (o Telegram com mensagem nova, o Nextcloud sincronizando): o ícone da pílula muda junto, e o de atenção aparece quando o aplicativo pede atenção.
7. Reinicie o watcher: `qdbus6 org.kde.kded6 /kded org.kde.kded6.unloadModule statusnotifierwatcher` e depois `loadModule statusnotifierwatcher`. Os ícones saem da pílula e voltam quando o watcher volta (alguns aplicativos só se registram de novo depois de reiniciados; o painel do Plasma passa pelo mesmo).
8. Desligue "Ícones dos outros apps" (aba Ícones da bandeja), ou clique na ficha "⋯" da prévia na aba Estilo: os ícones saem da pílula; a bandeja do painel não muda. Ligue de novo.
9. Ícones do tema em uma cor só (os simbólicos, como o do KDE Connect ou o da rede): troque o esquema de cores do Plasma para um claro (Breeze Claro) com a ilha nas cores "Preto". Anote se algum ícone da pílula fica escuro sobre o preto: os ícones pelo nome vêm do tema da sessão, desenhados com as cores do esquema, e não com a cor dos ícones da ilha.
10. Feche a ilha (`systemctl --user stop ilha`): a bandeja do painel segue funcionando, com os mesmos ícones.
11. Limites desta tarefa, para não anotar como erro: o clique direito mostra a engrenagem (o menu do aplicativo é da tarefa 24); um aplicativo que é só menu (ItemIsMenu) recebe o clique em vez de abrir o menu; não há fixar, "⋯" nem lista de lado; os ícones sobrepostos (OverlayIcon) e as animações de atenção não aparecem.

## 24. Central de controle: sistema (tarefa 26)

O que os testes não veem: o KWin, o servidor de notificações do Plasma, o PowerDevil, o UPower e o power-profiles-daemon de verdade respondendo; os atalhos abrindo os programas; a roda e os cliques no compositor. Estes passos mudam o estado real do sistema (luz noturna, "Não incomodar", brilho, perfil de energia, Wi-Fi e Bluetooth); anote como estavam antes e volte ao fim.

Com a Ilha rodando (`systemctl --user restart ilha`):

1. Abra a Central (ícone na pílula). "Não incomodar" e "Luz noturna" não estão mais esmaecidos. Clique no ícone redondo de "Não incomodar": fica azul, "Ligado", e `notify-send Teste "Oi"` não mostra o aviso do Plasma. O miniaplicativo de notificações do Plasma também mostra "Não incomodar" (anote o que ele diz sobre quem o ligou). Clique de novo: desliga.
2. Ligue "Não incomodar" pelo Plasma (miniaplicativo de notificações) e abra a Central: o bloco mostra "Ligado"? Clique no ícone: o Plasma desliga (pelo atalho global "toggle do not disturb" do plasmashell). Anote se a propriedade `Inhibited` acompanha o "Não incomodar" do Plasma: `gdbus call --session --dest org.freedesktop.Notifications --object-path /org/freedesktop/Notifications --method org.freedesktop.DBus.Properties.Get org.freedesktop.Notifications Inhibited`. Com outro programa segurando a inibição (por exemplo, uma apresentação em tela cheia com "Não incomodar" automático), clique para desligar e anote: o atalho do plasmashell pode, em vez de desligar, ligar o "Não incomodar" do próprio Plasma.
3. Luz noturna: com ela desativada nas Configurações do sistema (Tela e monitor › Luz noturna), o bloco fica esmaecido com "Ative nas Configurações do sistema". Ative lá e volte: "Ligada". Clique no ícone: "Desligada" e a cor da tela volta ao normal (o KWin suspende a luz noturna enquanto a Ilha estiver aberta). Clique de novo: volta. Feche a Ilha com a luz suspensa: a luz noturna volta sozinha.
4. Brilho: a seção "Tela" mostra um controle por tela de brilho ajustável (com mais de uma, cada uma sob o seu nome). Arraste: o brilho da tela muda, e o Plasma mostra o aviso de brilho dele (anote se aparece). Num computador sem tela de brilho ajustável (monitor sem DDC/CI), a seção fica esmaecida com "Nenhuma tela permite ajustar o brilho", e a opção "Brilho da tela" da aba Sistema também.
5. Ligue "Brilho da tela (a roda do mouse muda)" na aba Sistema: o ícone do sol aparece na pílula. A roda sobre ele muda o brilho 5% a cada dente, em todas as telas, e a bolha de texto da ilha, centrada sob o sol, diz "Brilho 65%" (o da tela da ilha, também no limite; mod: 104845) por 1,6 s a partir do último dente. O clique abre só a seção do brilho, com a seta de volta para a Central inteira.
6. Bateria (só num notebook): o ícone da bateria aparece na pílula com o nível em dez degraus (com o raio ao carregar); "Porcentagem da bateria ao lado do ícone" põe o número. O clique abre só "Bateria" e "Energia", com a seta de volta. Tire e ponha o carregador: "Na bateria" e "Carregando" se alternam. Com a bateria cheia (ou parada num limite de carga) e o carregador ligado, continua "Carregando", com o raio, como no mod. Nesta máquina de desenvolvimento não há bateria: a seção e o ícone não aparecem, como no mod.
7. Energia: os perfis do power-profiles-daemon ("Eficiência", "Equilibrado", "Desempenho"), o em uso em azul. Clique em outro: `powerprofilesctl get` mostra o novo. Volte ao de antes.
8. O modo avião e os atalhos entram pelo botão "Editar" (roteiro 28). Ou, direto: `kwriteconfig6 --file ilharc --group "<default>" --key controls "network,bluetooth,dnd,nightLight,airplane,darkMode,screenshot,lock,emoji,clipboard,taskManager,calculator,explorer,showDesktop,windowsSettings,project,cast,captions,accessibility,display,sound,battery,powermode"` e reinicie a Ilha.
9. Modo avião: clique no ícone: o Wi-Fi e o Bluetooth desligam ("Ligado"). Clique de novo: voltam os que estavam ligados. Anote o que o miniaplicativo de redes do Plasma mostra (ele também tem um modo avião, que guarda o seu próprio estado).
10. Atalhos, um a um: "Modo escuro" troca para Breeze Escuro (e o quadrado fica azul) e de volta para Breeze Claro (anote: um esquema próprio se perde); "Captura de tela" abre o Spectacle em região; "Bloquear" bloqueia a sessão (pela proteção de tela, `org.freedesktop.ScreenSaver.Lock`, com a Ilha iniciada por `systemctl --user`); "Emojis" abre o seletor de emojis; "Área de transferência" abre o menu do Klipper; "Monitor do sistema"; "Calculadora" (esmaecida com "Não instalado" sem o KCalc); "Gerenciador de arquivos" abre a pasta pessoal no gerenciador padrão; "Mostrar área de trabalho" esconde e devolve as janelas; "Configurações do sistema"; "Projetar" abre as configurações de tela; "Acessibilidade" as de acessibilidade. "Transmitir" e "Legendas" ficam esmaecidos com "Sem equivalente no Plasma".
11. Sem o Plasma: `systemctl --user stop plasma-powerdevil` (o brilho some do Plasma também; reinicie em seguida com `start`): a seção "Tela" fica esmaecida com "O Plasma não informa o brilho", e a Ilha continua; ao voltar o PowerDevil, a seção volta sozinha.
12. Para voltar aos padrões: `for k in controls islandBrightness islandBatteryPercent; do kwriteconfig6 --file ilharc --group "<default>" --key $k --delete; done`.

## 25. Perfis, troca sozinha e backup (tarefa 28)

Os testes automáticos exercitam os perfis, as regras, o backup e Redefinir contra um `ilharc` em pasta temporária, e o botão na pílula fora da tela, com o Shift entregue pelo próprio teste. Este roteiro confere o que só a sessão real mostra: o Shift com a roda numa superfície sem teclado, a troca sozinha com o KWin de verdade e os seletores de arquivo do KDE.

Os perfis ficam nos valores `profiles`, `profileActive`, `profileNextId`, `autoProfiles` e `profile<id>` do `ilharc`. Antes, guarde uma cópia: `cp ~/.config/ilharc ~/ilharc.antes`.

Perfis:

1. Abra as Configurações, aba Geral, cartão "Perfis": "+ salva as configurações atuais como um perfil…". Clique em "+": aparece "Perfil 1" em azul. Mude o estilo para Barra e clique em "+" de novo: "Perfil 2". Clique em "Perfil 1": a ilha volta ao estilo Ilha. Clique em "Perfil 2": Barra de novo (o perfil em uso guardou a mudança).
2. Clique no lápis de "Perfil 2": o nome, "Salvar o atual nele", "Excluir", "Pronto" e as escolhas de estilo. Troque o nome por "Jogos" e tecle Enter: o botão muda.

Troca sozinha:

3. No lápis de "Jogos", abra o Kate e volte às Configurações: aparece "+ org.kde.kate" (ou o nome que o KWin dá ao Kate); clique nele. Aplique "Perfil 1". Traga o Kate para a frente e espere um segundo: a ilha vira Barra. Traga o Dolphin: volta ao estilo Ilha. Com "Depois do app: fica", o Dolphin não desfaz. Passe pelos apps com Alt+Tab sem parar: anote se a ilha pisca entre os perfis.
4. Com o Kate na frente e "Jogos" em uso ("Depois do app: o de antes"), clique na área de trabalho, abra o lançador de aplicativos e depois o painel do Plasma: anote se algum deles conta como outro app e devolve o "Perfil 1" (o script do KWin informa qualquer janela ativa que não seja da Ilha).
5. No lápis de "Perfil 1", ligue "Com o estilo Fixo". Na aba Estilo, escolha Fixo: o "Perfil 1" passa a ser o em uso. Anote se alguma notificação mudou de jeito ao trocar de perfil (só "A ilha cuida das notificações" fica fora dos perfis; o sino e os avisos mudam com eles, como no mod).

Botão na pílula:

6. Ligue "Botão de perfis (trocar de perfil)" na aba "Apps e ferramentas": o ícone de pessoas aparece na pílula, depois do relógio. Clique nele: o painel lista os perfis, o em uso com o visto, "Salvar as configurações atuais" e "Gerenciar perfis". Um clique num perfil o aplica e fecha o painel.
7. **Com outra janela em foco**, segure Shift e role a roda sobre o botão: o nome do próximo perfil aparece na bolha de texto da ilha, centrada sob o botão (o botão não muda de largura; mod: 111797), cada dente recomeça os 1,6 s; ao soltar o Shift ele vira "✓ nome" e é aplicado (o estado do Shift vem do KModifierKeyInfo, como no roteiro 19; sem ele, o perfil vale depois de uma pausa na roda). Anote se o perfil só troca ao soltar o Shift e se o compositor entrega a roda com Shift como horizontal.

Backup e Redefinir:

8. Na linha "Um arquivo com tudo", clique em "Exportar": abre o seletor de arquivo dentro da janela das Configurações, com os botões inteiros; salve em `~/ilha-backup.txt`. O nome da linha vira "✓ Exportado". Abra o arquivo: começa com "Ilha backup", tem os eventos e um `sprofile<id>=` por perfil.
9. Clique em "Redefinir": o botão vira "Certeza?" por 4 s; clique de novo: a ilha volta aos padrões, "✓ Configurações de volta ao padrão", nenhum perfil em azul, e os eventos do calendário e os perfis continuam.
10. Clique em "Importar" e escolha `~/ilha-backup.txt`: tudo volta, "✓ Importado". Importe um arquivo qualquer: "Não é um backup da Ilha", nada muda.

No fim, devolva o arquivo: `cp ~/ilharc.antes ~/.config/ilharc`.

## 26. Avisos (tarefa 21)

O que os testes não veem: os avisos no compositor (num ponto da tela, entrando pela borda, sobre outras janelas), o "Não incomodar" do Plasma de verdade (o do miniaplicativo de notificações e o do botão do meio no sino), a bateria e o Bluetooth reais e o Caps Lock pelo KWin. Com "A ilha cuida das notificações e dos sons" desligada (o padrão), a Ilha nunca pede o nome `org.freedesktop.Notifications`.

Com a Ilha rodando (`systemctl --user restart ilha`), em um terminal:

1. Aba Avisos, "Onde os avisos aparecem": a tela pequena tem o botão "Seguindo o sino" e nove avisos pequenos. Escolha "Em cima à direita" (o nome aparece sob a tela) e mande `notify-send -a Teste "Olá" "Num canto"`: o aviso entra pela direita e para a 16 px da borda direita, logo abaixo da altura da pílula. Repita com "Embaixo" (entra por baixo, a 16 px da borda de baixo), "Esquerda" (entra pela esquerda, no meio da altura) e "Meio" (cresce no meio da tela). Clique fora do aviso enquanto ele está à mostra: o clique chega à janela de baixo. Volte a "Seguindo o sino": ele sai da pílula, como antes.
2. "Tamanho do aviso" 50% e 200%, "Largura do aviso" Estreito e Bem largo, "Cantos do aviso" Como os painéis, Menos redondos e Quadrados: mande uma notificação a cada troca e confira o tamanho, a largura e os cantos.
3. Um texto longo: `notify-send -a Teste "Longo" "$(printf 'uma mensagem bem comprida %.0s' $(seq 12))"`. Sem o mouse, uma linha com reticências; com o mouse em cima, abre em até três linhas e o aviso cresce. Ligue "Textos longos dos avisos rolam sob o mouse" e repita: fica numa linha que rola sob o mouse (com "Animações" reduzidas ou desligadas, volta às três linhas).
4. "Não incomodar" pelo Plasma: ligue-o no miniaplicativo de notificações do painel. O sino da Ilha vira uma lua. `notify-send -a Teste "Quieto"`: a Ilha não mostra o aviso, mas o ponto vermelho e a contagem do aplicativo aparecem, e a notificação está na lista. `notify-send -u critical -a Teste "Urgente"`: esta aparece mesmo assim. Desligue no miniaplicativo: o sino volta.
5. O botão do meio no sino: clique com o botão do meio (a roda) no sino. O "Não incomodar" liga (o miniaplicativo do Plasma mostra) e o sino vira lua; de novo, desliga. Repita depois de ligá-lo pelo miniaplicativo do Plasma e anote se o botão do meio consegue desligá-lo.
6. A engrenagem da lista: clique no sino e na engrenagem ao lado de "Limpar tudo". As chaves "Não incomodar", "Avisos na pílula", "Mesmo com a pílula minimizada" e "Mostrar o conteúdo" aparecem. Desligue "Mostrar o conteúdo" e mande uma notificação: o aviso e a lista dizem "Nova notificação" e "Conteúdo oculto", sem foto. Desligue "Avisos na pílula": nada de aviso, só a contagem. Ligue de volta as duas.
7. Minimizada: com a pílula como linha (a seta), mande uma notificação: sem aviso. Ligue "Mesmo com a pílula minimizada" na engrenagem e repita: o aviso sai.
8. A fila: `notify-send -u critical -a Telefone "Chamando"` e logo `notify-send -a Teste "Depois"`: a chamada continua à mostra e "Depois" só aparece quando ela some (uns 5 s) ou é fechada no "x".
9. Avisos de estado: ligue "Avisos de status" na aba Avisos. Num notebook, ligue o carregador: aparece "Carregando" com a porcentagem. Desligue e, se der, deixe a bateria cair abaixo de 20% e de 10%: "Bateria fraca", uma vez cada. Conecte fones Bluetooth já pareados: aparece o nome deles e "Conectado", uma vez. Ligue e desligue o "Não incomodar": "Não incomodar · Ativado" e "Desativado". Desligue a chave de cada um e confira que ele não aparece mais.
10. Caps Lock: ligue "Aviso do Caps Lock". Aperte Caps Lock: a bolha de texto "⇪  Caps Lock ligado" sai sob a pílula, no lugar da engrenagem (a mesma bolha dela, com a borda sobre o fundo), fica 1,6 s e some esmaecendo; aperte de novo: "⇪  Caps Lock desligado". Não é um aviso (nada sai da pílula nem entra na fila de avisos). Com a chave desligada, nada. Com a ilha afastada (tela cheia), nada. Com entalhes: com dois, a bolha sai sob o entalhe do sino; com um ou três, sob o do meio (mod: 110236-110238). Reinicie a Ilha com o Caps Lock ligado e anote se aparece a bolha ao iniciar (não deveria).
11. O lembrete de um evento: crie um evento com lembrete para daqui a dois minutos (relógio, calendário, "+"). Na hora, ele sai como aviso com o sino, o título e a hora, e fica até ser fechado, também com o "Não incomodar" ligado. Clique nele: abre o calendário no dia do evento.
12. Para voltar aos padrões: `for k in bannerEnabled bannerMinimized notificationContent islandBannerMarquee islandBannerSize islandBannerWidth islandBannerCorners islandBannerPlace islandStatusNotices islandNoticeCharger islandNoticeLowBattery islandNoticeBluetooth islandNoticeDnd islandCapsLock; do kwriteconfig6 --file ilharc --group "<default>" --key $k --delete; done`, e desligue o "Não incomodar" se ficou ligado.

## 27. Bandeja completa (tarefa 24)

O que os testes não veem: os menus dos aplicativos de verdade (com.canonical.dbusmenu), com os seus submenus preenchidos na hora e os seus ícones; as duas superfícies (a ilha e o painel) no compositor durante um arrastar; e o que fica gravado entre uma sessão e outra. Os testes usam um aplicativo com menu simulado em barramento privado e uma bandeja simulada.

Tenha à mão aplicativos com menu na bandeja: um Qt (o KDE Connect, o Nextcloud), um Electron ou libappindicator (o Discord, o Steam, o Telegram) e, se houver, um que é só menu (ItemIsMenu, como o applet de rede do NetworkManager fora do Plasma). Prefira itens inofensivos do menu ("Configurações", "Sobre"); não escolha "Sair" de um aplicativo que você esteja usando. A ilha grava os fixados em `trayPinned` e a ordem em `trayOrder` (um Id por linha); as opções estão na aba Ícones da bandeja.

1. Inicie a ilha (`systemctl --user restart ilha`) com `trayPinned` vazio: só "⋯" aparece no lugar da bandeja, nenhum ícone. É o comportamento do mod (nada fixado).
2. "Ícones não fixados" em "Na pílula" (o padrão): clique em "⋯": os ícones abrem ao lado dele, na pílula, até 12 (ou o número de "Ícones de outros apps antes de rolar"). Com mais aplicativos que isso, a roda sobre eles mostra os outros, dois por degrau, sem que a roda chegue ao aplicativo. Clique em um: ele recebe o clique e a lista fecha; com "Manter a lista aberta", ela fica. Clique em "⋯" de novo: fecha.
3. Botão do meio em um ícone da lista: ele vai para a pílula, à direita de "⋯". Botão do meio nele de novo: volta para a lista. Pare o mouse sobre um ícone por dois segundos: um alfinete azul aparece no canto; clicado, fixa (ou solta) do mesmo jeito.
4. "Ícones não fixados" em "Grade": "⋯" abre um painel sob a pílula com os não fixados, em tantas colunas quanto "Colunas da grade". Em "Com nomes": uma lista com o nome de cada um, até 12 por coluna. Nos dois: o clique vai ao aplicativo e fecha o painel, o botão do meio e o alfinete fixam, e embaixo aparece como fixar.
5. Clique direito em um ícone (na pílula ou na lista): o menu do aplicativo abre sob ele, desenhado pela ilha, no lugar da engrenagem. Compare com o menu do mesmo ícone no painel do Plasma: os mesmos itens, na mesma ordem, com as marcas e os rádios nos mesmos lugares, os desativados esmaecidos, os separadores, e a seta nos que abrem um submenu. Anote ícones dos itens (a ilha não os desenha) e atalhos de teclado (não aparecem).
6. Abra um submenu (por exemplo "Dispositivos" no KDE Connect): ele abre no lugar, com o nome dele no alto e a seta de volta. Anote se algum chega vazio: alguns aplicativos só preenchem o submenu depois de pedido, e a ilha o pede de novo quando o aplicativo avisa.
7. Escolha um item inofensivo: o aplicativo faz o mesmo que pelo painel, e o menu fecha. Um item que liga e desliga (a marca) muda no aplicativo, e o menu, aberto de novo, mostra a marca nova. Feche o menu clicando fora ou com Esc: nada é escolhido.
8. Um aplicativo que é só menu (ItemIsMenu): o clique comum também abre o menu. Um sem menu nenhum: o clique direito pede a ele o seu próprio menu (ContextMenu); anote onde ele aparece na tela.
9. Arraste um ícone fixado para outro lugar entre os fixados: uma marca azul mostra onde vai cair e ele fica lá. Com "Mover a pílula arrastando" ligado, arrastar um ícone não move a pílula; arrastar fora dos ícones continua movendo. Segure Ctrl: o arrastar é o do grupo inteiro da bandeja, como antes.
10. Arraste um fixado para baixo, para fora da pílula: ele volta à lista. Com a Grade ou a lista Com nomes aberta, arraste um ícone dela até a pílula: ele fica fixado onde caiu. Anote se o arrastar entre as duas superfícies (o painel e a ilha) se perde no meio.
11. Com dois aplicativos Electron ou Chromium abertos (o Discord e o Slack, por exemplo), fixe só um: anote se o outro também vai para a pílula. A chave de fixar é o Id que o aplicativo anuncia, e alguns desses anunciam o mesmo Id.
12. Reinicie a ilha, e depois o aplicativo de um ícone fixado: os fixados e a ordem continuam. `grep tray ~/.config/ilharc` mostra `trayPinned` e `trayOrder` com os Ids dos aplicativos, separados por `\n`. Com dois perfis (roteiro 25), fixe ícones diferentes em cada um e troque: os fixados da pílula trocam junto.
13. Limites desta tarefa, para não anotar como erro: um ícone fixado não fica ao lado de outro grupo da pílula (o relógio, o volume): solto fora da bandeja, ele vai ao fim dos fixados (o mod guarda esse lugar em `trayAnchors`); os ícones dos itens do menu e os atalhos não aparecem; os submenus abrem no lugar, não ao lado; o botão do meio fixa em vez de mandar o SecondaryActivate ao aplicativo.

## 28. Central de controle: Editar (tarefa 27)

O que os testes não veem: o arraste com o mouse de verdade no painel layer-shell, as fichas e os botões na pílula no compositor, e os painéis abertos pelos botões nos entalhes. Os passos 5 e 6 mudam o estado real (Wi-Fi, luz noturna, sessão bloqueada); anote como estavam e volte ao fim.

Com a Ilha rodando (`systemctl --user restart ilha`):

1. Abra a Central e clique em "Editar" (no rodapé, à esquerda da engrenagem). Cada controle ganha um "-" no canto; embaixo, "Adicionar controles" lista os que faltam, três por linha; a engrenagem dá lugar a "Concluído". Clicar num controle não liga nem abre nada.
2. Clique no "-" de "Não incomodar": ele sai e os outros fecham o espaço. Clique na ficha "Modo avião": ele entra no fim. Feche a Ilha e reinicie-a (`systemctl --user restart ilha`): a lista continua como ficou (`kreadconfig6 --file ilharc --group "<default>" --key controls`).
3. Arraste "Luz noturna" sobre "Wi-Fi": ela segue o mouse por cima dos outros e, sobre o Wi-Fi, toma o lugar dele; solte e ela fica ali. Anote se o arraste fica suave e se algum controle pisca ao trocar de lugar (as fileiras são refeitas a cada troca). Arraste também uma seção ("Som") entre os blocos.
4. "Concluído" volta à Central de sempre. Feche e abra: ela abre fora do modo "Editar".
5. Adicione "Calendário", "Notificações" e "O que está tocando". Clique em "Calendário": o calendário abre (no mesmo lugar onde estava a Central; no mod ele sai de onde o relógio fica). "Notificações" abre a lista mesmo com o sino desligado na aba Notificações. "O que está tocando" só abre com algo tocando. Com entalhes (estilo Fixo com três entalhes), anote de qual entalhe cada painel sai.
6. Aba Central de controle, seção "Botões da central na pílula": ligue "Wi-Fi / rede", "Luz noturna" e "Bloquear". Os três ícones aparecem na pílula, cada um no seu lugar, e também como fichas na prévia da ordem, onde podem ser arrastados (e, com Ctrl, na própria pílula). O Wi-Fi abre só a página do Wi-Fi, com a seta de volta para a Central inteira; um segundo clique fecha. A luz noturna liga e desliga ali mesmo e fica acesa enquanto ligada. O cadeado bloqueia a sessão. Desligue as opções: os ícones saem, e o painel do Wi-Fi aberto fecha junto.
7. "Hotspot móvel", "Teclado virtual" e (sem o KCalc) "Calculadora" ficam esmaecidos nessa seção, com o motivo; "Transmitir", "Legendas", "Teclado touch" e "Menu Win+X" com "Sem equivalente no Plasma".
8. Para voltar aos padrões: `for k in controls pillNetwork pillNightLight pillLock; do kwriteconfig6 --file ilharc --group "<default>" --key $k --delete; done`.

## 29. Monitores (tarefa 29)

**Esta máquina tem um só monitor.** Os testes automáticos cobrem as ilhas de cada arranjo com telas simuladas (`teste_monitores`), a aba Monitores fora da tela (`teste_configuracoes`), o deslize da pílula (`teste_posicao_imagem`) e o script do KWin com um `workspace` de mentira. Este roteiro precisa de duas telas de verdade (um segundo monitor, ou uma TV pelo HDMI); com uma só, faça apenas o passo 1 e o 9. Não use `kscreen-doctor` para simular telas: ligue e desligue o cabo ou use as Configurações do sistema.

As escolhas ficam em `islandAllMonitors`, `islandFollowMouse`, `islandMonitor`, `notifyMainIsland`, `notifyScreens` e `monitorProfiles` do `ilharc`, com o nome do conector (`DP-1`, `HDMI-A-1`). Antes, guarde uma cópia: `cp ~/.config/ilharc ~/ilharc.antes`.

1. Com uma tela só, abra as Configurações: não há aba Monitores. Ligue a segunda tela com a Ilha aberta: a aba aparece depois de Avisos, sem reiniciar a Ilha.
2. Aba Monitores: "Onde a ilha aparece" com três botões e, embaixo, o mapa. Confira que o mapa tem as telas no arranjo das Configurações do sistema (lado a lado, uma acima da outra, tamanhos proporcionais), com os números 1 e 2, e "Ilha principal" na tela da ilha. Anote qual tela o Qt chama de principal (a ilha nasce nela).
3. "Num monitor": clique na outra tela do mapa. A pílula some da tela de antes e, na nova, entra pelo lado de onde veio e desliza até o seu lugar. Anote se a superfície pisca, se aparece um quadro na posição errada e quanto tempo leva. Com um painel aberto (o calendário), clique de novo no mapa: a ilha só muda depois que o painel fecha.
4. "Segue o mouse": leve o mouse para a outra tela e pare: depois de meio segundo a ilha vai para ela, deslizando. Passe o mouse rápido pela outra tela e volte: a ilha não vai. Anote se o KWin avisa a troca de tela na hora (o script manda `mouse` no relato só quando a tela muda).
5. Na aba Estilo, ligue os entalhes e volte à aba Monitores: "Segue o mouse" fica esmaecido com "Segue o mouse fica indisponível com entalhes na ilha principal."; a ilha fica na tela escolhida. Desligue os entalhes.
6. "Em todos os monitores": cada tela ganha a sua ilha; o mapa marca "Ilha" na outra. Abaixo do mapa, um cartão "Monitor N · ilha principal" e um "Monitor M". Envie `notify-send Teste "na principal"`: o aviso sai só da principal (o padrão). No cartão da outra, ligue "Mostra as notificações" e envie outra: sai das duas. Desligue na principal: sai só da outra; o sino e os ícones dos aplicativos continuam nas duas.
7. Crie um perfil com o estilo Barra (aba Geral, "+") e volte ao estilo Ilha com outro perfil em uso. No cartão da outra tela, escolha o perfil da Barra: a outra tela vira Barra e a principal continua Ilha. Escolha "Igual à principal": volta. Ligue o botão de perfis e, na pílula da outra tela, aplique um perfil que tenha "Num monitor": a ilha dessa tela some sem derrubar a Ilha (`journalctl --user -u ilha` sem falha). Volte a "Em todos os monitores". Arraste a pílula na outra tela com o perfil próprio: anote que o lugar volta ao do perfil ao reiniciar a Ilha (limite conhecido).
8. Ainda em todos os monitores, desligue a segunda tela (cabo ou Configurações do sistema) com a Ilha aberta: a ilha dela some e nada fica na tela que restou. Ligue de novo: a ilha dela volta, com o mesmo perfil e a mesma escolha de notificações. Desligue a tela da ilha principal: a principal vai para a que restou. Anote qualquer aviso no `journalctl --user -u ilha`.
9. Com o estilo Ilha e um painel do Plasma em cima (ou embaixo), arraste a pílula para perto dele e solte: ela fica onde foi solta, sem pular a espessura do painel (as margens agora contam da área livre). Abra um painel da ilha nesse lugar: ele sai da pílula, não deslocado.

Para desfazer: `cp ~/ilharc.antes ~/.config/ilharc`.

## 30. A ilha cuida das notificações (tarefa 22)

**Aviso: este roteiro tira as notificações do Plasma.** Para a Ilha cuidar delas, você tira "Notificações" da bandeja do sistema do Plasma; enquanto isso, o Plasma não mostra notificação nenhuma, e se a Ilha sair ou cair, ninguém as mostra até ela voltar. Para devolver ao Plasma, siga o passo 10 (no pior caso, `systemctl --user restart plasma-plasmashell.service`, com os painéis sumindo por alguns segundos, ou sair da sessão e entrar de novo). A Ilha nunca tira o serviço do Plasma sozinha nem reinicia o plasmashell.

O que os testes não veem: o plasmashell real (se ele solta e retoma o nome quando o miniaplicativo sai e volta), o foco do teclado no campo de responder no compositor, os sons no dispositivo e aplicativos de verdade.

Para saber quem cuida das notificações agora, em um terminal:

```sh
gdbus call --session --dest org.freedesktop.DBus --object-path /org/freedesktop/DBus --method org.freedesktop.DBus.GetNameOwner org.freedesktop.Notifications
gdbus call --session --dest org.freedesktop.Notifications --object-path /org/freedesktop/Notifications --method org.freedesktop.Notifications.GetServerInformation
```

O segundo diz `('Plasma', ...)` ou `('Ilha', ...)`; com o nome sem dono, o primeiro dá erro (não rode o segundo nesse caso: ele espera até 60 s).

1. Com a Ilha rodando (`systemctl --user restart ilha`) e o Plasma como sempre: aba Notificações, "A ilha cuida das notificações e dos sons" está esmaecida com "O Plasma está cuidando das notificações: tire “Notificações” da bandeja do sistema do Plasma para a ilha cuidar delas". O dono é o Plasma.
2. Clique com o botão direito na bandeja do sistema do Plasma, "Configurar bandeja do sistema", "Entradas", e desative "Notificações". Confira o dono. Anote se o nome ficou sem dono na hora (esperado pela pesquisa: **não**, o plasmashell continua dono até reiniciar). Se continuar com o Plasma, saia da sessão e entre de novo (ou `systemctl --user restart plasma-plasmashell.service`) e confira de novo: agora deve estar sem dono, e a opção da Ilha não está mais esmaecida.
3. Ligue "A ilha cuida das notificações e dos sons". O dono passa a ser a Ilha (`GetServerInformation` diz `Ilha`).
4. Sons: `notify-send -a Teste "Som"`: o aviso sai e toca o som de mensagem do tema do KDE. `notify-send -a Teste -h string:sound-name:bell "Sino"`: toca o sino. `notify-send -a Teste -h boolean:suppress-sound:true "Quieta"`: nenhum som. Uma notificação de um aplicativo do KDE (por exemplo, a de captura do Spectacle) toca uma vez só, o som dele.
5. Responder: em outro terminal, `gdbus monitor --session --dest org.freedesktop.Notifications`. Mande uma mensagem que aceita resposta:
   ```sh
   gdbus call --session --dest org.freedesktop.Notifications --object-path /org/freedesktop/Notifications --method org.freedesktop.Notifications.Notify Teste 0 "" "Ana" "Oi, tudo bem?" '["default","Abrir","inline-reply","Responder"]' '{"x-kde-reply-placeholder-text": <"Responder a Ana">}' -1
   ```
   Ponha o mouse no aviso: aparece o campo "Responder a Ana". Clique nele (o aviso não executa a ação nem some) e escreva "Tudo", Shift+Enter, "e você?", Enter. O monitor mostra `NotificationReplied` com o número e `'Tudo\ne você?'`, e o aviso some. Anote se as letras foram para o campo e não para a janela de baixo. Se tiver um aplicativo de mensagens com resposta (KDE Connect com SMS, um cliente de chat), responda uma mensagem de verdade pelo aviso.
6. Clique em uma notificação com "default" (a do passo 5): o monitor mostra `ActionInvoked` com `'default'`. Limpe uma notificação na lista do sino: `NotificationClosed` com o motivo 2. Com um aplicativo de verdade aberto atrás de outras janelas, clique no aviso dele: anote se a janela dele vem para a frente (a Ilha ainda não manda o `ActivationToken` do Wayland, e o KWin pode só piscar a janela).
7. "Não incomodar": botão do meio no sino. O sino vira lua; `notify-send -a Teste "Quieto"` não mostra aviso nem toca. `notify-send -u critical -a Teste "Chamando"` aparece e toca. Ligue "Chamadas e alarmes em silêncio no Não incomodar" (aba Notificações) e repita a crítica: aparece, sem som. Desligue o "Não incomodar".
8. Sair e cair: `systemctl --user stop ilha` e confira o dono: sem dono (o Plasma não está pedindo, porque o miniaplicativo saiu). `systemctl --user start ilha`: a Ilha volta a ser a dona. `pkill -KILL -x ilha`: o systemd a reinicia em um segundo, e ela volta a ser a dona.
9. O Plasma retoma: com a Ilha dona, reative "Notificações" na bandeja do Plasma (passo 2 ao contrário). Anote se o dono passou ao Plasma na hora; se não, reinicie o plasmashell como no passo 2 e confira: o Plasma fica com o nome mesmo com a Ilha rodando, e a Ilha volta a só observar (as notificações aparecem no Plasma e na Ilha, sem campo de responder).
10. Para devolver tudo: desligue "A ilha cuida das notificações e dos sons", reative "Notificações" na bandeja do Plasma, e confira que o dono é o Plasma; se não for, `systemctl --user restart plasma-plasmashell.service`. Para voltar aos padrões: `for k in islandOwnsNotifications islandDndSilent; do kwriteconfig6 --file ilharc --group "<default>" --key $k --delete; done`.

## 31. Idiomas: inglês, português e o do sistema (tarefa 30)

Os testes automáticos cobrem a escolha do idioma, a tradução dos textos (o teste `traducoes_completas` falha com um texto sem tradução), as datas do calendário em inglês e as abas fora da tela. Este roteiro confere a troca na sessão de verdade, com o reinício da Ilha. Antes, guarde uma cópia: `cp ~/.config/ilharc ~/ilharc.antes`.

1. Com o Plasma em português e a Ilha no padrão (Automático), abra as Configurações: tudo em português. Em Geral, "Idioma da ilha": English, Português e Automático ativos; 中文, Deutsch, Español, Русский, 日本語 e Tiếng Việt esmaecidos.
2. Escolha English. A Ilha fecha e volta sozinha em um ou dois segundos, com as Configurações abertas e em inglês (abas, opções, motivos "Not available yet", títulos). Confira `systemctl --user status ilha` antes e depois: o serviço continua ativo e com o mesmo PID (a Ilha se substitui no mesmo processo), sem reinício contado pelo systemd. Repita rodando a Ilha à mão num terminal, fora do systemd: ela volta no mesmo terminal.
3. Na pílula, abra o calendário: o mês em inglês ("October 2026"), os dias da semana em inglês, e "Events, October 3" no título do dia. Os feriados em inglês, se a sua região tiver.
4. Clique com o botão direito numa notificação, num ícone da bandeja, num item da central de controle: os textos da Ilha em inglês (os dos aplicativos ficam como eles mandam).
5. Escolha Automático: a Ilha reinicia em português. Mude o idioma do Plasma para inglês (Configurações do sistema → Região e idioma), saia da sessão e entre de novo: a Ilha vem em inglês. Volte o Plasma para português.
6. Opcional, só com uma sessão X11 instalada: nela, rode `LANG=en_US.UTF-8 ilha` num terminal: a mensagem de que ela só funciona no Wayland aparece em inglês.

Para desfazer: `cp ~/ilharc.antes ~/.config/ilharc`.

## 32. Sobre, Novidades e Logs (tarefa 30)

Os testes cobrem o texto dos logs, o Copiar e o Salvar numa pasta temporária, e os cartões das três abas. Este roteiro confere a área de transferência, o seletor de arquivo e os links de verdade.

1. Aba Sobre: "Ilha 0.1.0", a licença GPL-3.0 e "Mac Island & Dock por caliberda". Três linhas com "Abrir": cada uma abre o site no navegador padrão (island.caliberda.com.br, caliberda.com.br, o Instagram). Não há linha "Bugs e ideias" (ela iria para o GitHub do mod).
2. Aba Novidades: "Avisar das novidades depois de atualizar" ligada (o aviso é o da seção 42). "Idioma das notas": English mostra as notas da 0.1.0 em inglês, Português de volta; a Ilha continua no idioma dela. Feche e abra a Ilha: as notas voltam ao idioma da Ilha (a escolha não é guardada, como no mod).
3. Antes de abrir a aba Logs, anote o que há em `~/` e em `~/.config` com `ls -lt ~ ~/.config | head`. Abra a aba Logs: o texto começa com "Ilha 0.1.0", a distribuição, o kernel, a versão do Qt, "wayland", "Monitors N, islands M", as configurações e as últimas linhas de log. Confira de novo com `ls -lt`: nada novo foi gravado.
4. Clique em Copiar: o nome vira "Os logs da ilha · copiado". Cole num editor de texto: o mesmo texto.
5. Clique em Salvar: abre o seletor de arquivos do KDE para salvar, com a extensão .txt. Cancele: nada é gravado. Salve em `~/ilha-logs.txt`: o nome vira "· salvo" e o arquivo tem o texto. Apague o arquivo depois.
6. Salve numa pasta sem permissão de escrita (por exemplo `/` ): o nome vira "· não foi possível salvar".

## 33. Assistente de configuração (tarefa 30)

Os testes cobrem os passos, o resumo, o Cancelar e o Concluir fora da tela. Este roteiro confere o efeito na ilha (desde a issue 131 as Configurações não abrem mais sozinhas na primeira vez). Antes, guarde uma cópia: `cp ~/.config/ilharc ~/ilharc.antes`.

1. Simule a primeira vez: `kwriteconfig6 --file ilharc --group "<default>" --key setupDone --delete` e reinicie a Ilha (`systemctl --user restart ilha`). Passados uns 10 segundos, nenhuma janela de Configurações abre sozinha. Abra as Configurações à mão, aba "Assistente de configuração": está no passo "Boas-vindas à Ilha", com "1 de 6", Pular e Iniciar.
2. Iniciar: "Estilo", com Ilha, Fixa e Barra. Clique em Barra: a pílula vira barra na hora. "Mais opções em: Estilo, Posição".
3. Avançar: "Itens na pílula". Essencial deixa só relógio, bateria, central, volume, sino e o que está tocando; Dia a dia acrescenta os apps com notificações e a capa; Tudo liga o resto (os que ainda não existem não aparecem). Manter como está volta aos itens de antes.
4. Avançar: "Esconder e notificações". Sempre visível, a linha com o mouse longe e a linha com janela maximizada mudam a pílula na hora (maximize uma janela para ver). No estilo Barra, a terceira opção não aparece.
5. Avançar: "Aparência", com "Como o Plasma", Claro e Escuro. Avançar: "Tudo pronto" resume o que foi escolhido.
6. Cancelar: a pílula volta ao estilo e aos itens de antes, e as Configurações vão para a aba Geral. Reinicie a Ilha: `setupDone` fica 1 (`kreadconfig6 --file ilharc --group "<default>" --key setupDone` dá 1).
7. Abra a aba do assistente à mão, escolha Barra e conclua: a Barra fica.

Para desfazer: `cp ~/ilharc.antes ~/.config/ilharc`.

## 34. Tamanho dos painéis e painéis na largura da ilha (tarefa 55)

Os testes medem o painel a 100% e a 130%, os cliques no painel crescido, a soma com o tamanho do painel de mídia e a largura mínima, fora da tela. Este roteiro confere a nitidez e o encaixe na tela de verdade.

1. Aparência, "Tamanho dos painéis" em 150%. Abra o calendário, a Central, o som, a mídia e a lista de notificações: cada painel cresce inteiro (textos, ícones, espaço interno e cantos). Os textos continuam nítidos; anote se algum ícone fica borrado.
2. Ainda a 150%, clique nos controles de cada painel (setas do mês, chaves da Central, o volume): os cliques caem onde estão desenhados.
3. Numa tela baixa (1366×768 ou menos), a 150%: anote se a Central ou o calendário com eventos passam da borda de baixo da tela (o mod limita a altura do painel, `Panel::MaxHeight`; aqui só a lista de notificações tem limite).
4. "Tamanho do painel de mídia" em 150% com "Tamanho dos painéis" em 130%: o painel de mídia fica maior que os outros, sem passar da tela.
5. A 150%, abra o editor de evento do calendário e uma lista de escolha (as agendas): os diálogos e as listas que se abrem por cima ficam no tamanho de 100% (anote se incomodam).
6. Deixe a pílula larga (muitos itens, ou "Tamanho" da ilha em 150%) e ligue "Painéis na largura da ilha": um painel mais estreito que a pílula (o som, por exemplo) abre da largura dela, com o conteúdo no meio. Uma notificação nova também sai da largura da pílula, e o texto se quebra nessa largura. No estilo Barra, os painéis continuam caindo do item, na largura própria.
7. "Cantos" da pílula em 0%: os painéis abrem com cantos retos; na Barra e nos entalhes, continuam redondos.

## 35. Opções de esconder: seta, zona, só o relógio e o atalho dos cliques (issue 54)

Os testes cobrem o modelo e o desenho fora da tela. Este roteiro confere o mouse de verdade, as janelas sob a pílula pequena e o atalho no KGlobalAccel. Antes, guarde uma cópia: `cp ~/.config/ilharc ~/ilharc.antes`.

1. Aba Esconder, desligue "Seta de minimizar no fim da pílula": a seta some e a pílula encolhe. Ligue de novo: ela volta.
2. Ligue "Esconder como linha" e "Zona da borda tão larga quanto a pílula". Deixe a pílula virar linha e passe o mouse junto à borda, perto da ponta de onde a pílula aberta ia: ela abre (sem a opção, só a faixa de 120 px no meio abre).
3. Ligue "Só o relógio ao esconder". Deixe o mouse longe: em vez da linha, fica uma pílula pequena preta com a hora, no lugar da pílula. Passe o mouse nela: a ilha abre. Clique na seta: fica a linha (o minimizar do usuário mostra a linha).
4. Com a pílula pequena à mostra, arraste uma janela para cima do lugar da pílula: ela vira a linha; tire a janela: a pílula pequena volta (em até um décimo de segundo).
5. Ligue "Relógio colado na borda da tela": a pílula pequena fica fina, encostada na borda, só com os cantos de longe da borda redondos.
6. Estilo Barra no topo, atalho de minimizar ligado (Meta+J), na área de trabalho vazia: o atalho fecha a barra na pílula pequena no meio do topo. O mouse nela traz a barra de volta. Com uma janela sob a barra (uma maximizada sobe até a borda e a cobre), ela some por inteiro.
7. O atalho dos cliques: a gravação de teclas ainda não existe, então grave Ctrl+Alt+K à mão: `kwriteconfig6 --file ilharc --group "<default>" --key islandShortcut1 1611` (1611 = (2|4)<<8 | 'K') e reinicie a Ilha. Ligue "Atalho: deixar os cliques passarem pela pílula". Em Configurações do Sistema → Atalhos → Ilha aparece "Deixar os cliques passarem pela pílula" com Ctrl+Alt+K.
8. Aperte Ctrl+Alt+K: aparece, na bolha de texto da ilha (no meio dela, não um aviso; mod: 104574), "Cliques passam pela pílula". Ponha uma janela sob a ilha e clique na pílula: o clique chega à janela de baixo, em todo o retângulo da superfície (sobre a hora e a seta também). O mouse sobre a ilha não a abre, e ela não vira linha sozinha.
9. Aperte Ctrl+Alt+K de novo: "A pílula volta a receber cliques" na mesma bolha, e os cliques na pílula voltam a abrir os painéis. Confira que na parte transparente da superfície, fora da pílula, o clique continua passando.
10. Com os cliques passando, desligue a opção nas Configurações: os cliques voltam na hora, e o atalho some da lista do Plasma.
11. Tela cheia sem "Ficar sobre apps em tela cheia": com a ilha afastada, clique onde ela estava: o clique chega ao aplicativo (a superfície sem região de entrada fica transparente ao mouse, e não com a máscara vazia, que valeria a superfície inteira).

Para desfazer: `cp ~/ilharc.antes ~/.config/ilharc`.

## 36. Meta+N, Meta+A e outras opções das notificações (tarefa 58)

Os testes cobrem, fora da tela e com atalhos, rede e gerenciador de arquivos simulados, o que cada opção faz. Este roteiro confere o KGlobalAccel, o Spectacle, o Dolphin e a rede de verdade. Use o `op` da seção 4 e guarde antes uma cópia: `cp ~/.config/ilharc ~/ilharc.antes`.

Para ver as teclas que o KGlobalAccel deu à Ilha (só consulta, não muda nada): `qdbus6 --literal org.kde.kglobalaccel /component/ilha org.kde.kglobalaccel.Component.allShortcutInfos`. Cada ação aparece com o nome (`notificacoes`, `central`, `minimizar`, `deixarOsCliquesPassarem`) seguido das teclas, como número: 268435534 é Meta+N, 268435521 é Meta+A, 268435530 é Meta+J. Troque `ilha` pelo nome de outro componente (`plasmashell`, `kwin`) para ver as dele. Uma ação que não aparece, ou aparece sem número, está sem tecla; o erro "No such object path '/component/ilha'" quer dizer que nenhuma ação da Ilha tem tecla. Antes do passo 1, veja quem tem Meta+N e Meta+A: `qdbus6 org.kde.kglobalaccel /kglobalaccel org.kde.KGlobalAccel.allComponents` lista os componentes; o `allShortcutInfos` de cada um mostra as teclas. Só conta como dono um componente ativo (`qdbus6 org.kde.kglobalaccel /component/<nome> org.kde.kglobalaccel.Component.isActive` dá `true`); a tecla de um programa que não está aberto fica com a Ilha, como no mod.

1. `op islandWinN 1`. Se Meta+N está livre (ou só é de um componente inativo): em Configurações do Sistema → Teclado → Atalhos, "Ilha" deve ter "Abrir as notificações da ilha" em Meta+N, e `allShortcutInfos` da Ilha mostra `notificacoes` com 268435534. Aperte Meta+N: a lista do sino sai do meio da pílula; de novo: fecha. Com a ilha minimizada, Meta+N a traz de volta já com a lista. Se Meta+N é de outro componente ativo: um aviso sai da pílula, "Meta+N é de outro programa — Em uso por <componente>: <ação>", e `allShortcutInfos` da Ilha **não** mostra 268435534 (`notificacoes` ausente ou sem número); Meta+N continua fazendo só o que o outro programa faz. Registre qual era.
2. `op islandWinA 1`. Com Meta+A livre, Meta+A abre a Central de controle; com só a página do Wi-Fi aberta (pelo botão dele na pílula), Meta+A mostra a Central inteira; de novo: fecha. Num Plasma em que Meta+A é do `plasmashell` ("Percorrer as atividades"): o aviso "Meta+A é de outro programa — Em uso por plasmashell" sai, e `allShortcutInfos` da Ilha **não** mostra 268435521 em `central`, enquanto o do `plasmashell` continua com ele. Aperte Meta+A: só a troca de atividade acontece; a Central não abre.
3. Em tela cheia (F11 num vídeo), Meta+N e Meta+A não abrem nada. `op islandWinN 0` e `op islandWinA 0`: as duas ações da Ilha ficam sem tecla (`allShortcutInfos` sem 268435534 nem 268435521). Repita os passos 1 e 2 com o atalho de minimizar (`op islandMinimizeKey 1`, Meta+J, ação `minimizar`): se Meta+J é de outro componente ativo, o aviso sai e `minimizar` fica sem 268435530.
4. `op islandFoldApps 1`, com notificações não lidas de algum app: no lugar dos ícones dos apps fica uma seta "›". Uma notificação nova faz os ícones saírem por 3 s; o mouse na seta os traz, e eles ficam enquanto o mouse está neles, voltando 1,2 s depois que ele sai; o clique na seta também os traz. A pílula cresce e encolhe junto, sem pular.
5. `op islandScreenshotFolder 1`. Tire uma captura com o Spectacle que salve sozinha. Clique no aviso dela: o Dolphin abre com a imagem selecionada. Com a opção desligada, o clique faz o de sempre do Spectacle. Se com a opção ligada o clique também fizer o de sempre, o Spectacle da máquina não manda a captura em `x-kde-urls`: registre.
6. `op bannerWebPictures 1`. Mande uma notificação com foto na internet: `notify-send -h string:image-path:https://<um PNG qualquer na web> "Foto" "da internet"`. A notificação sai na hora e a foto aparece logo depois, no aviso e na lista. `op bannerWebPictures 0` e repita: sem foto, e nada é baixado (`ss -tp | grep ilha` não mostra conexão nova).

Para desfazer: `cp ~/ilharc.antes ~/.config/ilharc`.

## 37. As vistas do som, a bolha de texto da saída e a cor de destaque (tarefa 59)

Os testes desenham as três vistas, a rolagem do mixer e a bolha fora da tela, contra uma fonte de som simulada. Este roteiro confere com o servidor de som e o compositor de verdade. **Os passos 3, 4 e 7 mudam o dispositivo de saída, o volume e o mudo de verdade:** anote o dispositivo e o volume em uso antes e devolva-os no fim.

1. Clique no ícone de volume: o painel mostra só o bloco "Som", com o controle e, embaixo, o nome do dispositivo em uso seguido de "›" e o botão "Mixer". Nada mais.
2. Clique no nome do dispositivo: o painel troca para "Saída de som", com a seta de volta, um alto-falante em cada linha e a marca na cor de destaque do Plasma no dispositivo em uso. A seta volta ao bloco. Feche e abra de novo o painel: ele reabre no bloco.
3. Na lista, escolha outro dispositivo: ele passa a ser o padrão (confira no Plasma); volte ao anterior.
4. Clique em "Mixer": a primeira linha é a do dispositivo (fones no desenho, o nome dele e o volume do sistema), depois uma por aplicativo tocando. O controle da primeira linha muda o volume do sistema; o ícone dela silencia o sistema.
5. Com mais de oito aplicativos tocando (abas do navegador com vídeo, por exemplo), o mixer mostra o dispositivo e oito, e a roda do mouse rola a lista até o último. Anote se o touchpad rola de modo suave e se a roda sobre um controle deslizante rola a lista (no mod, ela mudava o volume daquele aplicativo).
6. Abra a Central inteira: o bloco "Som" é o mesmo; o nome do dispositivo e o "Mixer" abrem a vista no lugar da página inicial, e a seta volta para ela.
7. Com dois dispositivos ou mais, segure Shift e gire a roda sobre o ícone de volume: os nomes passam na bolha de texto da ilha (a mesma da engrenagem e do Caps Lock, centrada sob o ícone, como no mod, 111797), sem trocar nada; cada passo recomeça os 1,6 s dela e, entre dois nomes, a bolha só troca o texto, sem entrar de novo. Solte o Shift: o dispositivo mostrado passa a ser o padrão e a bolha mostra "✓ nome" por 1,6 s e some esmaecendo (111827). **Anote se a troca só acontece depois de uma pausa na roda, mesmo com o Shift seguro** (o estado das teclas vem do KWin; sem ele, a escolha vale depois de 0,8 s parada). Anote também se a bolha de um nome longo fica cortada na borda (ela deve ficar inteira dentro da superfície, deslocada se não couber centrada) e se a pílula se move quando a bolha aparece. Confira a borda da bolha: um fio claro sobre o fundo, como o da engrenagem, sem duplicar o contorno. Na aba Animações, com as animações desligadas, a bolha entra e sai de uma vez.
8. Em Configurações do sistema, Cores e temas, Cores, troque a cor de destaque (um amarelo claro, por exemplo) com o painel de som ou a Central abertos: a marca da saída, os blocos ligados, a chave do Wi-Fi e o perfil de energia escolhido mudam de cor na hora; sobre o amarelo, o desenho dos blocos ligados fica escuro. Volte à cor anterior.

## 38. O mês do calendário desliza (tarefa 61)

Os testes conferem, fora da tela e quadro a quadro, a posição e a transparência dos dois meses a meio do deslize e o recorte. Este roteiro confere a fluidez na tela de verdade. Use o `op` da seção 4 e guarde antes uma cópia: `cp ~/.config/ilharc ~/ilharc.antes`.

1. Abra o calendário pelo relógio e clique na seta "›": o mês à mostra sai para a esquerda sumindo e o seguinte entra pela direita, com um pouco de pulo no fim, em menos de meio segundo; o título desliza com os dias, as iniciais da semana e as setas ficam paradas. Nada dos meses aparece nas margens do painel. Na seta "‹", o contrário.
2. Clique várias vezes seguidas na seta: o mês que sai é sempre o que estava à mostra, sem piscar. Com outro mês à mostra, clique no título: o mês de hoje entra deslizando do lado certo.
3. `op islandCalendarBigDay 1`: no cartão, o mês do meio desliza do mesmo jeito.
4. Animações parciais (`op animationsIsland 4004`): o mês desliza sem pulo. Desligadas (`op animationsIsland 4001`): troca na hora. Com as animações de volta (`op animationsIsland 4002`), feche o painel no meio de um deslize e abra de novo: o mês de hoje aparece parado.

Para desfazer: `cp ~/ilharc.antes ~/.config/ilharc`.

## 39. Microfone, claro e escuro, app em foco e tempo até o próximo na pílula (issue 57)

Os testes cobrem o modelo e o desenho fora da tela, com fontes simuladas. Este roteiro confere o servidor de som, o esquema de cores, o script do KWin e o calendário de verdade. O script `ilha-janelas` mudou (marca a área de trabalho e o que não é janela comum): instale a versão nova antes dos passos 3 a 6. Antes, guarde uma cópia: `cp ~/.config/ilharc ~/ilharc.antes`, e anote o esquema de cores em uso (Configurações do Sistema → Cores).

1. Aba Sistema, ligue "Botão do microfone (silenciar)": um microfone aparece depois do relógio. Clique nele: ele fica riscado e o microfone padrão fica mudo (o ícone do microfone na bandeja do Plasma também muda; `pactl get-source-mute @DEFAULT_SOURCE@` dá "yes"). Clique de novo, e com o botão do meio: volta e silencia. Silencie pelo Plasma: o ícone da pílula acompanha. Sem nenhum microfone (desligue o de USB), o botão some.
2. Ligue "Botão de modo claro e escuro": um círculo meio cheio antes do microfone. Clique: o Plasma vai para o Breeze Escuro (ou para o Breeze Claro, se já estava escuro) e o círculo dá meia volta. Sem `plasma-apply-colorscheme`, a opção fica esmaecida com "Não instalado". Volte o esquema anotado ao fim.
3. Aba Área de trabalho, ligue "O app em foco neste monitor (ícone e nome)": o ícone e o nome do aplicativo ativo aparecem (o nome do .desktop, como "Dolphin"). Troque de janela: o nome acompanha. Abra o menu de aplicativos do Plasma: o app em foco não vira "plasmashell". Clique na área de trabalho: "Área de trabalho", com o símbolo dela. Anote se o ícone de algum app não aparece.
4. Ligue "Com o título da janela": o Dolphin mostra "Dolphin · Documentos"; um navegador mostra o título da página sem o " — Firefox" do fim. Um título longo termina em "…" e aparece inteiro na dica.
5. Com dois monitores (issue 90): ative uma janela no outro monitor. A ilha deste monitor continua mostrando o app que estava em foco aqui (como o mod, CheckFocusedApp). Feche essa janela, minimize-a ou arraste-a para o outro monitor: o item sai (confira também o título mudando, com "Com o título da janela", enquanto o foco está no outro monitor). Mudar de área de trabalho virtual também o tira.
6. Clique no app em foco (issue 90): a janela dele vem para a frente e fica ativa (o mod: ActivateApp). Teste com a janela minimizada logo antes do clique (ela deve voltar), com a janela atrás de outra e com duas janelas do mesmo app (vem a que estava em foco). Na área de trabalho, o clique não faz nada. Confira no `journalctl --user -b` que o script `ilha-janelas` não registrou erro de JavaScript e que, com a ilha fechada e aberta de novo, o clique continua funcionando (o script é recarregado). Um pedido leva menos de meio segundo; se nunca funcionar, anote a mensagem do KWin sobre `callDBus` com resposta (decisão 0005).
7. Aba Relógio, ligue "Tempo até o próximo" e crie um evento com hora daqui a 20 minutos: aparece o nome dele, pequeno, sobre "em 20 min", depois do relógio (com entalhes, no da esquerda). A cada minuto conta um a menos; na hora, "começando agora"; um minuto depois, some. Um evento de uma agenda .ics também conta; um de dia inteiro, não; um a mais de 12 horas, não. Clique no item: o calendário abre no dia do evento, saindo do item (com entalhes, do da esquerda).
8. O assistente de configuração, "Itens na pílula": Dia a dia mostra o tempo até o próximo (com um evento nas próximas horas); Tudo também o botão de claro e escuro e o microfone.

Para desfazer: `cp ~/ilharc.antes ~/.config/ilharc` e o esquema de cores anotado.

## 40. Aviso de cores próprias difíceis de ler (issue 60)

Os testes desenham o aviso fora da tela. Este roteiro confere a janela de Configurações de verdade. As cores vão à mão com o `op` da seção 4, para dar os valores exatos (o seletor dos botões Fundo, Texto e Ícones é o da seção 41). Guarde antes uma cópia: `cp ~/.config/ilharc ~/ilharc.antes`.

1. Abra as Configurações, aba Aparência, linha "Cores próprias": o ícone de paleta antes do nome, em branco.
2. `op islandColorText 2894894` (0x2C2C2E, quase o fundo 0x1C1C1E): o nome vira "Difícil de ler: cores parecidas", o ícone vira o triângulo de alerta, os dois em laranja, e o botão "Texto" ganha um anel laranja. Se nada mudar, reinicie a Ilha e anote.
3. `op islandColorText 16777215` e `op islandColorIcons 2894894`: o aviso continua, e o anel passa para o botão "Ícones".
4. `op islandColorIcons 6607615` (o azul padrão): o aviso some e o nome volta a "Cores próprias", em branco. Anote se o ícone de paleta e o de alerta ficam do mesmo tamanho e se o laranja se lê bem sobre o cartão.

Para desfazer: `cp ~/ilharc.antes ~/.config/ilharc`.

## 41. O seletor das cores próprias (issue 91)

Os testes abrem o seletor dentro da janela, fora da tela, e conferem a cor inicial e a gravação. Este roteiro confere o seletor de verdade, no estilo do KDE. Antes: `cp ~/.config/ilharc ~/ilharc.antes`.

1. Abra as Configurações, aba Aparência, linha "Cores próprias", e clique em "Fundo": o seletor de cor abre dentro da janela, com o título "Escolha a cor do fundo da ilha", já no cinza quase preto do fundo (#1C1C1E). Cancele: nada muda.
2. Clique em "Texto", escolha um cinza escuro (por exemplo #2C2C2E) e aceite: o tema passa para "Minhas cores" (a amostra marcada na linha "Cores"), o texto da ilha fica cinza na hora e a linha vira "Difícil de ler: cores parecidas", em laranja, com o anel no botão "Texto".
3. Clique de novo em "Texto": o seletor abre no cinza escolhido. Escolha branco e aceite: o aviso some.
4. Clique em "Ícones", escolha um amarelo e aceite: os ícones da pílula ficam amarelos. Anote se os botões do seletor cabem inteiros e se ele se lê bem nos temas claro e escuro do Plasma.

Para desfazer: `cp ~/ilharc.antes ~/.config/ilharc`.

## 42. O aviso das novidades depois de atualizar (issue 62)

Os testes cobrem a regra (uma vez por versão, nunca na primeira partida) e o aviso no modelo. Este roteiro confere o aviso na pílula e o clique. A versão avisada fica no `ilharc`, na chave `whatsNewTold`. Antes: `cp ~/.config/ilharc ~/ilharc.antes` e a função `op` da seção 4.

1. `op whatsNewTold 0.0.1` e `systemctl --user restart ilha.service`. Uns 10 s depois de a pílula aparecer, sai dela o aviso "Ilha <versão>" / "Veja o que há de novo nesta versão", com o megafone em azul. Ele não some sozinho, nem com o mouse longe.
2. Clique no aviso: as Configurações abrem na aba Novidades.
3. Reinicie a Ilha: o aviso não volta (a chave `whatsNewTold` tem a versão de agora).
4. `op whatsNewTold 0.0.1`, reinicie e, quando o aviso sair, clique no "x": ele some e as Configurações não abrem. Reinicie: não volta.
5. Aba Novidades, desligue "Avisar das novidades depois de atualizar", `op whatsNewTold 0.0.1` e reinicie: nada de aviso. Religue e reinicie: o aviso sai.
6. Com dois monitores: o aviso sai só da ilha principal.
7. Primeira partida: `kwriteconfig6 --file ilharc --group "<default>" --key setupDone --delete`, `op whatsNewTold 0.0.1` e reinicie: em 10 s nenhuma janela abre e sai o aviso das novidades (o assistente por fazer não o segura mais, issue 131).

O mod tem dois botões no aviso, "Novidades" e "Depois"; aqui o clique no aviso é o "Novidades" e o "x" é o "Depois". Anote se faltam os botões.

Para desfazer: `cp ~/ilharc.antes ~/.config/ilharc`.

## 43. Clima na pílula e no painel (issue 64)

Os testes cobrem a fonte com respostas do Open-Meteo gravadas em arquivo (`tests/adaptadores/dados/`), o modelo e o desenho fora da tela com a fonte simulada, e os conjuntos de ícones do clima com um servidor local. Este roteiro confere o serviço de verdade, os desenhos dos conjuntos e o visual no Plasma. Use o `op` da seção 4 e guarde a configuração antes (`cp ~/.config/ilharc ~/ilharc.antes`). Ele usa a internet: o Open-Meteo (`geocoding-api.open-meteo.com` e `api.open-meteo.com`) e o jsDelivr.

1. Antes de ligar o clima, confira que nada do clima foi baixado: `ls ~/.local/share/ilha/pacotes` não mostra `meteocons-*` nem `weather-icons-*`.
2. Aba Apps e ferramentas, ligue "Clima (acessa a internet)": uma nuvem aparece na pílula, depois do relógio. Clique nela: o painel abre na busca. Clique no campo (o painel só recebe o teclado depois de um clique nele), digite "Campinas" e Enter: "Procurando…", e em poucos segundos o painel mostra "Campinas, São Paulo  NN°C" (a temperatura de agora), o nascer e o pôr do sol, duas linhas de detalhes, sete dias ("Hoje", "Amanhã", depois os dias da semana) e as horas de hoje a partir de "Agora". A pílula passa a mostrar o céu e a temperatura. Compare com o site do Open-Meteo para a mesma cidade.
3. Clique no alfinete ao lado da cidade e procure "Xyzzyqwerty": "Cidade não encontrada", e o clima de Campinas continua à mostra. Esc fecha a busca.
4. Clique num dia: as horas passam a ser dele, de meia-noite em diante. Gire a roda sobre as horas: elas passam de duas em duas; a barrinha de baixo acompanha.
5. Ligue "Detalhes em cartões": oito cartões (sensação, umidade, vento, UV, chance de chuva, pressão, nuvens, céu) no lugar das duas linhas.
6. "Unidade de temperatura": "°F" mostra °F na pílula e no painel e o vento em mph; "Plasma" segue o sistema de medidas de Configurações do sistema, Região e idioma.
7. "Ícones do clima": "Pacote de ícones" usa os ícones da aba Ícones; "Meteocons (coloridos)" baixa uma vez os desenhos coloridos (`ls ~/.local/share/ilha/pacotes/meteocons-svg-static-0.1.0` mostra 11 arquivos) e o emoji fica até eles chegarem; "Weather Icons" baixa os de traço, na cor dos ícones da ilha. Os dois conjuntos não aparecem na aba Ícones. Confira o tamanho e o alinhamento do céu ao lado da temperatura na pílula, e nos cartões dos dias.
8. Com o clima à mostra, desligue o Wi-Fi (ou tire o cabo) por uns minutos: a pílula e o painel mantêm o último clima, sem erro. Volte a rede: o clima volta a ser buscado em até cinco minutos (o mod tenta de novo em 15 s, 30 s, 1, 2 e 5 min). Reiniciada sem rede, a ilha mostra a nuvem até a rede voltar (o mod também não guarda o clima em disco).
9. Desligue "Clima (acessa a internet)": o item some, o painel fecha e nada mais é pedido ao Open-Meteo.

Para desfazer: `cp ~/ilharc.antes ~/.config/ilharc` e, se quiser, apague as pastas dos conjuntos em `~/.local/share/ilha/pacotes/`.

## 44. Timer, cronômetro, Pomodoro e alarmes (issues 63 e 93)

Os testes cobrem o modelo com um relógio falso (os fins, as fases do Pomodoro, os alarmes nos dias deles, o tempo até o próximo, a linha minimizada, o som do alarme que repete até o Parar, os botões dos avisos, dois acabando juntos, o salto da hora, a volta da ilha e a hora de guardar as durações) e o desenho fora da tela (o painel, o tempo na pílula, as Live Activities, as rodas com a roda do mouse, o arrasto e os algarismos, um alarme novo, o Parar no aviso e o anel na pílula pequena). Este roteiro confere o tempo de verdade, os sons, o teclado e o visual no Plasma. Use o `op` da seção 4 e guarde a configuração antes (`cp ~/.config/ilharc ~/ilharc.antes`). Deixe o volume do sistema baixo: alguns passos tocam sons.

1. Aba Apps e ferramentas, ligue "Timer, cronômetro e Pomodoro": o ícone do timer aparece na pílula. Clique nele: o painel abre com as abas Timer, Cronômetro, Pomodoro e Alarmes, a de Timer com três rodas (horas, minutos, segundos) e os atalhos 1, 5, 10 e 25 min. Gire a roda do mouse um dente sobre os minutos: anda um passo só (para cima, o número menor, como no mod); num mouse de roda livre ou num touchpad, um passo a cada dente inteiro, não um por pedaço. Arraste uma roda para cima e para baixo: um passo a cada linha, e dá a volta; descendo os minutos de 0:05:00 por zero, os segundos ficam em 01 (a duração tem um segundo ao menos, como no mod). O atalho aceso apaga quando a duração não é mais a dele. Feche e abra o painel: a duração continua a escolhida.
2. Escolha 1 min e Iniciar: o anel laranja aparece com "1:00" e "Timer" e vai se fechando; a pílula passa a mostrar "Timer" sobre o tempo, sem mudar de largura a cada segundo. Pausar: o tempo para e o botão vira "Continuar". Continue, feche o painel e espere o fim com ele fechado: toca o som de informação do tema de sons do Plasma e sai o aviso "Acabou o tempo" com "1:00" e os botões "Repetir" e "Parar" embaixo, que fica até ser fechado; o item volta ao ícone. "Repetir" começa o timer de novo com 1:00; no próximo fim, "Parar" só fecha.
3. Aba Cronômetro, Iniciar: os centésimos correm suaves; Pausar e Zerar.
4. Aba Pomodoro: ponha o foco e a pausa em 0:01:00 e Iniciar. No fim do foco, o aviso "Hora da pausa" com "Parar" e "OK", e o anel verde; "OK" fecha e a pausa segue; no fim da pausa, "De volta ao foco" e "Foco · 1 ✓" sob o tempo; "Parar" zera o Pomodoro. Cancelar também zera as rodadas.
5. Aba Alarmes: "Nenhum alarme ainda". "+ Adicionar alarme": as rodas da hora e do minuto respondem à roda do mouse e ao arrasto. Clique no nome (o painel só recebe o teclado depois de um clique nele), digite "Teste", ponha a hora dois minutos à frente, deixe os sete dias acesos e Salvar. Na hora, toca o som de alarme do tema (alarm-clock-elapsed), de novo e de novo, e sai o aviso "Teste" com a hora e o botão "Parar". "Parar" fecha o aviso e o som para na hora. Repita e não aperte nada: o som para sozinho depois de um minuto, e o aviso fica. Repita e feche pelo "x": o som para também. Com "Não incomodar" e "Chamadas e alarmes em silêncio no Não incomodar" ligados, o aviso sai sem som.
6. O lápis edita o alarme: só o sábado aceso mostra "sáb" sob as bolinhas. O sino desliga o som ("· sem som"), a lixeira apaga, a chave desliga. Um alarme sem nenhum dia aceso toca uma vez e se desliga sozinho.
7. Reinicie a Ilha (`systemctl --user restart ilha`): os alarmes e as durações continuam lá. Exporte um backup pelas Configurações, apague os alarmes e importe o backup: eles voltam.
8. Aba Relógio, ligue "Tempo até o próximo": com um alarme ligado nas próximas 12 horas, a pílula mostra o nome dele e "em N min", e o clique abre o painel do timer na aba Alarmes. Com o item do timer desligado e um timer correndo (inicie antes de desligar o item), mostra "Timer" e "em N min", e o clique abre a aba Timer. "Conta até os alarmes", "Conta até o fim do timer" e "Conta até a próxima parte do Pomodoro" tiram cada um.
9. Aba Esconder, "Timer na linha minimizada" ligado: com um timer correndo, minimize a ilha pelo atalho: a linha vira uma pílula pequena com o anel laranja e o tempo, que diminui a cada segundo, também com janelas embaixo. Com "Só o relógio ao esconder" e "Esconder na linha até o mouse chegar nela", escondida sozinha: a hora e o tempo lado a lado. Desligue a opção: volta a linha. Na Barra escondida pelo atalho, com "Só o relógio ao esconder", o anel e o tempo ficam ao lado da hora; com entalhes ou em pé, nada muda.
10. Com duas telas e a ilha em todos os monitores, um timer iniciado numa ilha aparece também na outra, e o aviso do fim sai uma vez só, na principal.
11. Os algarismos: com o painel aberto na aba Timer, clique (sem arrastar) na roda dos minutos: ela ganha um contorno na cor de destaque. Digite "12": a roda mostra 12 e o contorno passa aos segundos; digite "7" e Enter: 0:12:07. Clique numa roda, digite um algarismo e Esc: volta ao de antes. Tab passa à roda seguinte; as setas para cima e para baixo andam um passo. Confira que o teclado chega à roda depois do clique (como chega ao nome do alarme): é o que só se vê no compositor. No alarme novo com o relógio em 12 horas, digite "08" na hora com PM aceso: fica 8 PM.
12. Live Activities: com um timer, o Pomodoro e o cronômetro correndo, clique no tempo da pílula: o painel abre com uma linha por um que corre (o que acaba primeiro em cima, o cronômetro por último), cada uma com o anel (ou o ícone), o nome sobre o tempo e os botões redondos de cancelar e de pausar; embaixo, o próximo alarme ligado do dia com a chave, e "Mostrar tudo", que mostra o painel inteiro na aba do clicado. Cancele um por um: com o último, o painel fecha. O clique no ícone (nada correndo) abre o painel inteiro.
13. Dois no mesmo segundo: ponha o timer e o foco em 0:01:00 e inicie os dois juntos: a pílula mostra os dois lado a lado ("Timer" e "Foco"); no fim, um som só e o aviso "Acabou o tempo"; fechado, vem "Hora da pausa".
14. Salto da hora: com um timer de 5 min correndo, mude a hora do sistema (só se puder; nas Configurações do Plasma, Data e hora, sem acerto automático) uma hora para a frente: o timer continua do ponto em que estava. Suspenda o computador com um timer correndo e volte depois do fim: o aviso "Acabou o tempo" sai ao voltar (o timer conta a suspensão, como o do mod). Desfaça a mudança da hora.
15. Trocar o idioma: com um timer, o cronômetro e o Pomodoro (na pausa, uma rodada feita) correndo, troque o idioma nas Configurações: a Ilha recomeça e os três continuam de onde estavam, com a rodada e a pausa; um alarme marcado para o minuto da troca ainda toca.
16. Gire uma roda e feche o painel sem fazer mais nada; reinicie a Ilha: a duração girada ficou guardada (as voltas da roda só se gravam ao fechar o painel, os arrastos ao soltar, os atalhos e os algarismos na hora).

Fica diferente do mod: a troca de aba não desliza a página.

Para desfazer: `cp ~/ilharc.antes ~/.config/ilharc`.

## 45. Anotações na pílula e no painel (issues 67 e 94)

Os testes cobrem o modelo, o arquivo das listas, o backup e o painel fora da tela, inclusive o pedido do teclado e as linhas crescendo e encolhendo. Este roteiro confere o teclado, a área de transferência, as animações e o visual no Plasma. Use o `op` da seção 4 e guarde a configuração antes (`cp ~/.config/ilharc ~/ilharc.antes`; `cp ~/.config/ilhalistasrc ~/ilhalistasrc.antes` se ele já existir).

1. Aba Apps e ferramentas, ligue "Botão de anotações": a anotação aparece na pílula. Clique nela: o painel abre com "Anotações", "Tópicos", a caixa vazia ("Escreva sua anotação aqui…"), "0 / 2000", o botão "Adicionar anotação  (Ctrl+Enter)" e "Nenhuma anotação ainda".
2. Com um editor de texto de teste em foco (o KWrite com um arquivo num rascunho, o cursor no texto), clique no botão de anotações na pílula e, sem clicar no painel, escreva duas linhas com Enter entre elas: o texto entra na caixa do painel, com a borda na cor de destaque, e não no editor. Ctrl+Enter: a anotação vai para a lista com a data e a hora no formato do idioma, crescendo de nada até o tamanho dela (um leve quique), e a caixa esvazia. O título passa a "Anotações  ·  1".
3. Clique em "Tópicos" e escreva "leite", Enter, "café", Enter, Enter: as duas linhas ganham "• " e o segundo Enter acaba com os tópicos.
4. Escreva algo pela metade, clique fora (o painel fecha) e abra de novo: o rascunho continua na caixa.
5. Clique numa anotação: ela vai para a caixa, com a borda na cor de destaque, e os botões viram "Cancelar" e "Salvar". Esc larga a edição sem fechar o painel; o Esc seguinte fecha o painel.
6. Clique no botão de copiar de uma anotação: o ícone vira um visto por um instante; cole num editor (Ctrl+V no Kate) e confira o texto inteiro, com as quebras de linha.
7. Clique no "x": a anotação encolhe esmaecendo e só então sai da lista e do arquivo (`grep -c 'um trecho dela' ~/.config/ilhalistasrc` dá 1 antes e 0 depois); as de baixo sobem junto.
7a. Feche o painel (Esc ou clique fora) e escreva no editor: o texto vai para o editor, e não para a ilha. Com `kwriteconfig6 --file ilharc --group "<default>" --key islandHoverOpen 1` (desfaça com `--delete` no fim), pare o mouse no botão de anotações: o painel abre, e o que se digita continua indo para o editor até um clique no painel.
7b. Abra a Central de controle, "Editar", adicione "Anotações" e "Tarefas" e saia do modo de edição. Com o botão de anotações desligado na pílula, clique em "Anotações" na Central: o painel das anotações abre no lugar da Central, já recebendo o que se digita. O mesmo com "Tarefas".
7c. Aba Animações, nível "nenhuma": adicionar e apagar uma anotação muda a lista na hora, sem crescer nem encolher. Volte ao nível de antes.
8. Com duas telas e a ilha nas duas (aba Monitores), uma anotação escrita numa aparece na outra.
9. Reinicie a ilha (`systemctl --user restart ilha`): as anotações continuam. Configurações, Backup: exporte, apague uma anotação, importe: ela volta. Redefinir não apaga as anotações.
10. Desligue "Botão de anotações": o item some e o painel, se aberto, fecha.

Para desfazer: `cp ~/ilharc.antes ~/.config/ilharc` e `cp ~/ilhalistasrc.antes ~/.config/ilhalistasrc` (ou apague `~/.config/ilhalistasrc`, se ele não existia).

## 46. Tarefas na pílula e no painel (issues 68 e 94)

Os testes cobrem o modelo, o arquivo das listas, o backup e o painel fora da tela, inclusive o pedido do teclado, a letra que abre a caixa e as linhas crescendo, encolhendo e deslizando. Este roteiro confere o teclado, as animações e o visual no Plasma. Guarde a configuração antes, como na seção 45.

1. Aba Apps e ferramentas, ligue "Botão de tarefas": o visto aparece na pílula. Clique nele: o painel abre com "+  Nova tarefa", "0 em andamento" (em verde-água) e "Nada pendente".
2. Clique em "Nova tarefa": a caixa abre com "O que precisa ser feito?" e o cursor nela. Escreva e Enter: a tarefa entra no topo, crescendo de nada (as de baixo descem deslizando), e a caixa fecha. Crie mais duas.
2a. Com um editor de texto de teste em foco (como no passo 2 da seção 45), feche e abra o painel pelo botão na pílula e, sem clicar nele, digite "Ligar": a caixa "Nova tarefa" abre já com o "L" e o resto, e nada entra no editor. Enter adiciona. Repita começando com uma letra de acento (digite "Água" com o acento agudo antes do A): a caixa abre com "Á". Enter de novo com a caixa fechada não faz nada; Esc fecha o painel, e o que se digita volta a ir para o editor.
2b. Com `kwriteconfig6 --file ilharc --group "<default>" --key islandHoverOpen 1` (desfaça com `--delete` no fim), pare o mouse no botão de tarefas: o painel abre e o que se digita continua indo para o editor; depois de um clique no painel, a letra digitada abre a caixa. Abra o calendário pelo clique na hora com o painel de tarefas aberto: o que se digita volta a ir para o editor (o calendário só recebe o teclado depois de um clique nele, issue 50).
3. Clique no círculo de uma: o visto verde enche, o título é riscado e, num instante, ela desliza para o topo de "Concluídas  ·  1", apagada, e as outras deslizam para o lugar dela. Clique no círculo de outra e de novo logo em seguida: ela fica onde está.
4. Clique no círculo de uma concluída: ela desliza de volta ao fim das em andamento.
5. Passe o mouse numa tarefa: aparecem a data, o lápis e a lixeira. O lápis abre a caixa com o título ("Editar tarefa" no alto, "Salvar  (Enter)"); Esc fecha só a caixa, o Esc seguinte fecha o painel. A lixeira apaga: a tarefa encolhe esmaecendo, as de baixo sobem, e só então ela sai do arquivo.
5a. Aba Animações, nível "nenhuma": marcar, criar e apagar mudam a lista na hora, sem deslizar. Velocidade 50%: tudo mais lento. Volte ao que era. O botão "Tarefas" da Central está no passo 7b da seção 45.
6. Conclua onze tarefas: só as dez últimas ficam em "Concluídas".
7. Reinicie a ilha: as tarefas continuam. Exporte o backup, apague uma tarefa, importe: ela volta. Redefinir não apaga as tarefas.
8. Desligue "Botão de tarefas": o item some e o painel, se aberto, fecha.

Para desfazer: como na seção 45.

## 47. Letras das músicas (issue 65)

Os testes cobrem a fonte com respostas do lrclib escritas à mão no formato dele (`tests/adaptadores/dados/lrclib-*.json`) e servidas por um servidor local, o modelo com a fonte simulada (a linha seguindo a posição, os pulos, só músicas, os apps desligados) e o desenho fora da tela. Este roteiro confere o serviço de verdade, um reprodutor MPRIS de verdade e o visual no Plasma. Use o `op` da seção 4 e guarde a configuração antes (`cp ~/.config/ilharc ~/ilharc.antes`). Ele usa a internet: `lrclib.net`.

1. Com "Letras das músicas (acessa a internet: lrclib.net)" desligada, toque uma música conhecida no Elisa ou no Spotify: nada de letra, e a lista "Apps que buscam letras" continua vazia ("Um app aparece aqui quando tocar algo").
2. Aba O que está tocando, ligue a opção. Em poucos segundos a linha cantada agora aparece na pílula, depois da mídia, e muda junto com a voz (um quarto de segundo antes). Entre as linhas e em pausa, o item sai. A lista "Apps que buscam letras" passa a mostrar o app (pelo nome do `.desktop`), ligado.
3. Pule para o meio da música pela linha do tempo do painel de mídia, e depois volte ao começo: a linha da pílula acompanha na hora, nos dois sentidos.
4. Clique na linha da pílula: o painel das letras abre com o título, o artista e todas as linhas, a de agora maior e acesa, mantida no meio enquanto a música anda; "Letra do lrclib.net" embaixo. Clique numa linha: a música vai até ela. Gire a roda: a lista rola, e volta para a linha de agora na próxima linha.
5. "Tamanho da letra na pílula" (Pequena, Média, Grande) e "Comprimento da linha na pílula": "Curta" corta as linhas longas com "…"; fora de "Segue a linha", a largura não muda a cada linha até uma pausa. "Cor da letra": "A do texto", "Destaque do Plasma" (a cor de destaque das Configurações do sistema) e "Personalizar…", que abre o seletor de cor e só passa a valer depois de escolher.
6. Ligue "Capa e título na pílula" e "A letra substitui o nome da música": enquanto uma linha é cantada, ela fica no lugar do título (sem o artista); entre as linhas o título volta, e o item próprio da letra não aparece.
7. Ligue "Letras como um ícone": só o ícone na pílula enquanto a música tem letra; o clique abre o painel. Desligue o ícone e ponha a Barra de lado (em pé): a linha não aparece (não cabe de través, como no mod); confira que não sobra um espaço ou um entalhe vazio enquanto uma linha é cantada.
8. Toque um vídeo do YouTube no navegador e um áudio curto (menos de 45 s): o painel diz que as letras só são buscadas para músicas. Atenção: o MPRIS não diz se é vídeo, então um videoclipe com título e artista de música é procurado.
9. Na lista "Apps que buscam letras", desligue o app: "Desligado: nada é enviado", e o painel diz que as letras estão desligadas para ele. Para conferir que nada sai: `ss -tnp | grep ilha`, com outra música tocando nesse app, não mostra conexão nova ao `lrclib.net`.
10. Com a letra à mostra, desligue o Wi-Fi e troque de música: "Não deu para acessar o lrclib.net"; volte a rede: a letra é buscada de novo em até um minuto.
11. Desligue a opção: o item some, o painel fecha e nada mais vai ao lrclib.net.

Para desfazer: `cp ~/ilharc.antes ~/.config/ilharc`.

## 48. Visualizador de áudio (issue 66)

Os testes cobrem o modelo com uma fonte de níveis falsa e as barras desenhadas fora da tela. Nenhum teste ouve o som de verdade: este roteiro confere a fonte "monitor" da saída no PipeWire, o movimento e o visual no Plasma. Guarde a configuração antes (`cp ~/.config/ilharc ~/ilharc.antes`). Tenha um player tocando música (Elisa, Spotify ou o navegador) e, se houver, outro programa que faça som sem MPRIS.

1. Aba O que está tocando, ligue "Visualizador de áudio (barras que se mexem com o som)". As outras linhas do visualizador deixam de estar esmaecidas. Se todas ficarem esmaecidas com "O servidor de som não deixa ouvir a saída", anote a saída de `pactl info | grep -i 'server name'` e de `pactl list short sources | grep monitor` e pare aqui.
2. Toque uma música: as sete barras aparecem na pílula (no lugar da prévia), a do meio a mais alta, subindo com a batida e as do lado um instante depois, como uma onda. Pause: as barras ficam paradas embaixo e, em até 3 s sem som e sem o player dizer que toca, o item sai.
3. Abaixe o volume do sistema até quase zero e depois aumente: em uns segundos as barras voltam a se mexer tanto quanto antes (seguem o mais alto dos últimos segundos).
4. Com a música tocando, abra o som na bandeja do Plasma e veja se a Ilha aparece entre os aplicativos que gravam, e se o indicador de microfone em uso acende no painel. Anote o que aparecer. Com um fone Bluetooth, anote se ele muda de perfil (não deveria: só a saída é ouvida).
5. "Sensibilidade do visualizador": em 300% as barras batem no alto quase o tempo todo; em 25% mal se mexem.
6. "Altura das barras", "Largura das barras" e "Espaço entre as barras": cada um muda as barras na hora e o item fica mais largo ou mais estreito na pílula; em 200% de altura, as barras não passam da pílula.
7. "Cor do visualizador": "A dos ícones", "Destaque do Plasma" (a cor de destaque das Configurações do Sistema), "Arco-íris" (cada barra de uma cor, girando devagar), "Personalizar…" (abre o seletor; Cancelar não muda nada; OK aplica a cor e marca Personalizar) e "A da capa" (a cor da capa, clara, mesmo com uma capa escura).
8. Ligue "Barras suaves (como no iPhone)": as barras balançam macias, sem os pulos da batida.
9. Clique nas barras: o painel do que está tocando abre debaixo delas.
10. Minimize a ilha (Meta+J): com "O que está tocando na linha" ligado, a pílula fina mostra a capa e as barras menores ao lado, se mexendo. Sem essa opção, nada se mexe com a ilha minimizada e `top -p $(pidof ilha)` mostra o uso do processador caindo.
11. "Apps que trazem o visualizador": depois de uns 5 s tocando, o player aparece na lista, desligado. Ligue-o e toque som em outro programa (um vídeo no navegador): as barras não vêm. Volte ao player: vêm. Desligue todos: qualquer som as traz de novo.
12. Troque a saída padrão (fone e alto-falante) com a música tocando: as barras continuam seguindo o som na saída nova.
13. Desligue o visualizador: o item sai e, em `pactl list short source-outputs`, nada da Ilha continua ouvindo.

Para desfazer: `cp ~/ilharc.antes ~/.config/ilharc`.

## 49. Atalhos do teclado para lembrar (issue 69)

Os testes cobrem o modelo (a lista, o filtro, a leitura do arquivo no formato do whkdrc, o limite de 300), o arquivo das listas, o backup, a leitura dos atalhos do Plasma contra um KGlobalAccel falso no barramento privado e o painel fora da tela, com teclas e cliques de verdade. Este roteiro confere o teclado e o KGlobalAccel de verdade, a escolha do arquivo e o visual no Plasma. Guarde a configuração antes, como na seção 45.

1. Aba Apps e ferramentas, ligue "Botão de atalhos do teclado": o teclado aparece na pílula. Clique nele: o painel abre com a caixa "Digite para filtrar os atalhos…" (borda na cor de destaque), "Adicione os atalhos que você quer lembrar", e embaixo "+  Novo atalho", "Do Plasma" e "Importar arquivo".
2. Com um editor de texto de teste em foco (como no passo 2 da seção 45), feche e abra o painel pelo botão na pílula e, sem clicar nele, digite: o texto vai para a caixa de filtrar, e nada entra no editor.
3. "+  Novo atalho": a caixa das teclas diz "Pressione as teclas (Tab continua)…". Aperte Ctrl+Shift+T (solte), depois Ctrl+K (solte): aparecem as teclinhas "Ctrl + Shift + T , Ctrl + K". Backspace tira a última combinação. Tab vai para "O que ele faz"; escreva e Enter: o atalho entra no fim da lista, e o painel cresce para a direita se o texto for comprido.
4. Aperte combinações que o Plasma já usa (Meta+E, Alt+Tab, Meta sozinho): o KWin as pega antes da ilha, e elas não são gravadas (o Meta sozinho pode abrir o lançador). Depois delas, Esc ainda desiste do formulário, e Ctrl+K (soltando) ainda grava "Ctrl+K" sozinho, sem um Meta ou Alt preso. Confira que "Digitar" troca a caixa por uma de escrever ("Como Ctrl+Shift+S, ou Ctrl+K, Ctrl+S"), onde "Meta+E" pode ser escrito; "Gravar" volta. Aperte Shift+1 gravando: o nome que aparece é o do símbolo do teclado ("!"), e não "1" como no Windows.
5. Clique num atalho da lista: o formulário abre com as teclas e o texto dele, o foco no texto e "Salvar"; mude e salve. Passe o mouse num atalho: a linha acende devagar e o "x" aparece; o "x" apaga na hora. Esc com o formulário aberto só o fecha; o seguinte fecha o painel.
6. "Do Plasma": em um instante, "N atalhos importados" embaixo, e a lista ganha os atalhos globais com o nome do programa ("KWin: …", "Volume do áudio: …"), comparáveis com Configurações do sistema → Atalhos. Clique de novo: "0 atalhos importados" (só entram os que faltam). Filtre por "kwin janela": só os do KWin com "janela".
7. Crie `~/.config/teste-atalhos.txt` com as linhas `alt + shift + h : mover para a esquerda` e `# comentário`. "Importar arquivo": a escolha de arquivo abre dentro da ilha, por cima do painel, em `~/.config`, com o filtro "whkdrc, *.txt"; escolha o arquivo: "1 atalhos importados" e "Alt+Shift+H" na lista. Cancelar a escolha não muda nada. Apague o arquivo de teste.
8. Abra a Central de controle, "Editar", adicione "Atalhos" e saia do modo de edição. Com o botão de atalhos desligado na pílula, clique em "Atalhos" na Central: o painel abre no lugar da Central, já recebendo o que se digita.
9. Reinicie a ilha: os atalhos continuam. Exporte o backup, apague um atalho, importe: ele volta. Redefinir não apaga os atalhos.
10. Desligue "Botão de atalhos do teclado": o item some e o painel, se aberto, fecha.

Para desfazer: como na seção 45.

## 50. Pastas e lugares (issues 70 e 98)

Os testes cobrem o modelo e o painel em pastas temporárias, com cliques e teclas fora da tela; o soltar com eventos de arrastar e soltar do Qt mandados à janela; e o KIO de verdade (copiar, mover, o diálogo de conflito, o desfazer e a miniatura de uma foto) num barramento privado, com a pasta pessoal e as pastas XDG temporárias. Nenhum teste abre o gerenciador de arquivos, arrasta de outro app pelo Wayland, faz miniatura de vídeo ou PDF ou lê o cache de miniaturas real: este roteiro confere isso no Plasma. Guarde a configuração antes (`cp ~/.config/ilharc ~/ilharc.antes`) e crie uma pasta de teste: `mkdir -p ~/ilha-teste/sub/dentro && cp /usr/share/wallpapers/*/contents/images/*.jpg ~/ilha-teste/; echo oi > ~/ilha-teste/nota.txt`.

1. Configurações, aba Área de trabalho: "Pastas e locais (seus atalhos)", "Miniaturas dos arquivos" e "Arquivos arrastados para fora" deixam de estar esmaecidas. Ligue a primeira: o ícone de pasta aparece na pílula, com o nome "Pastas e locais".
2. Clique no ícone: o painel abre com Área de Trabalho, Documentos, Downloads e Este computador, depois "Adicionar pasta" e "Locais do Plasma"; as linhas entram subindo uma depois da outra.
3. Clique em Downloads: a coluna ao lado lista as pastas primeiro e os arquivos depois, em ordem natural (2 antes de 10); em cima aparecem Voltar e a busca. Digite sem clicar na busca: o texto vai para ela e a lista filtra; teste "*.pdf". O primeiro Esc limpa a busca; o segundo fecha o painel.
4. "Adicionar pasta": o seletor abre; escolha `~/ilha-teste` e ela entra no fim dos fixados. Abra-a: as fotos têm miniatura (a própria foto, ou a do cache). Copie para lá um vídeo e um PDF que o Dolphin nunca mostrou e abra a pasta de novo: em pouco tempo eles ganham miniatura (feita pelo KIO, sem travar a ilha), e ao abrir a pasta no Dolphin depois, a dele já está no cache. Num disco de rede (sshfs, smb), nenhuma é pedida. Pare o mouse numa foto: em meio segundo a miniatura grande aparece ao lado. Desligue "Miniaturas dos arquivos": só os ícones do tipo. Uma pasta com centenas de fotos abre sem travar a ilha.
5. Com a pasta aberta, num terminal: `touch ~/ilha-teste/novo.txt`; em menos de um segundo ele entra subindo na lista. `rm ~/ilha-teste/novo.txt`: ele sai.
6. O botão "Nome" abre o menu: Tamanho ordena começando pelos maiores e mostra o tamanho no fim de cada linha; a seta ao lado inverte, e parado nela a dica diz "Menores primeiro / Pelo tamanho". Feche e abra outra pasta: ela já vem por tamanho. "Imagens" mostra só as fotos e o ícone do botão vira um funil.
7. Abra `sub` e depois `dentro`: com a quarta coluna, a primeira desliza para fora; Voltar a traz de volta deslizando.
8. Sob o mouse, um arquivo mostra a estrela, copiar e o link. A estrela o põe entre os fixados (até 40). Copiar e colar no Dolphin (Ctrl+V) copia o arquivo; o link copia o caminho (cole no Kate). O botão usado mostra um visto por um instante.
9. Arraste `nota.txt` para uma pasta aberta no Dolphin: na primeira vez a pergunta aparece sob as colunas. Escolha "Copiados" com "Lembrar" marcado e arraste de novo: o arquivo é copiado e o original fica; em Configurações, "Arquivos arrastados para fora" mostra "Copiar". Troque para "Mover", arraste para o Dolphin e confira que o original saiu da pasta de teste. Anote se outros apps (Kate, navegador, Telegram) recebem o arquivo, e se algum que só copia deixa o original ao mover.
10. Arraste um fixado para outra posição: a ordem fica. O lápis de um fixado abre "Ícone e cor": escolha um ícone e uma cor e a linha muda na hora; o último círculo abre o seletor de cor; "Restaurar padrão" volta ao de sempre. Feche a ilha (`pkill ilha`), abra de novo: ordem, ícone e cor ficaram.
11. "Locais do Plasma": aparecem os lugares do Dolphin (Pasta pessoal, Rede, Lixeira e os que você adicionou nele; os ocultos não), as Configurações do Sistema e páginas delas (Tela, Som, Bluetooth, Energia...). Lixeira e Rede abrem no Dolphin; Tela abre a página de telas das Configurações do Sistema. Anote uma página que não abra. O alfinete fixa qualquer um deles.
12. "Este computador": lista "/" e as unidades montadas; conecte um pendrive, abra de novo e confira que ele aparece.
13. "Abrir no gerenciador de arquivos" abre a pasta da coluna no Dolphin e fecha o painel.
14. Central de controle, Editar: "Pastas e locais" pode entrar entre os botões e abre o painel, mesmo com o item fora da pílula.
15. Abra o painel parando o mouse no ícone, sem clicar (com o painel ao parar o mouse ligado): as teclas continuam no app de antes.
16. Backup: exporte, desfixe tudo, importe: os fixados, os ícones e a ordem voltam. "Redefinir" desliga o item, mas os fixados, os ícones e a ordem continuam (como no mod).
17. Os ocultos: com o Dolphin em "Lembrar o estilo de exibição de cada pasta" (Configurar o Dolphin → Modo de exibição → Geral), mostre os ocultos (Ctrl+H) só em `~/ilha-teste`: no painel, `~/ilha-teste` mostra os arquivos com ponto e as outras pastas não. Volte o Dolphin para "o mesmo estilo em todas as pastas": vale o que está nele para todas.
18. Soltar no painel (issue 98): abra `~/ilha-teste` no painel clicando no ícone e, do Dolphin, arraste `nota.txt` de outra pasta sobre a linha de Downloads: ela acende, sem os botões, e o cursor mostra mover. Pare ali: em 0,6 s Downloads abre ao lado. Solte: o arquivo sai da pasta de antes e aparece em Downloads acendendo e apagando; o progresso, se demorar, sai nas notificações do Plasma. Abaixo das linhas de uma coluna, a coluna inteira fica contornada e o arquivo vai para a pasta dela. Sobre a pasta onde ele já está, nada acende.
19. Segure Ctrl ao soltar: copia (os dois ficam); Shift: move. Anote se o Ctrl e o Shift mudam o que acontece (pelo Wayland, a ilha só sabe das teclas pelo KModifierKeyInfo). De outro disco (um pendrive), sem tecla: copia. Arraste de um app que só deixa mover (anote qual, se achar): as pastas não acendem e nada é solto, para o app não apagar o original antes de o KIO terminar.
20. Solte numa pasta um arquivo com um nome que já existe lá: o diálogo de conflito do KDE pergunta (Substituir, Pular, Renomear...); Cancelar deixa os dois como estavam. Anote se o diálogo aparece por cima do painel e se o primeiro clique nele é aceito.
21. Ctrl+Z com o painel aberto desfaz o último soltar (o arquivo movido volta, o copiado sai). Solte outro e desfaça pelo Dolphin (Editar → Desfazer): o desfazer do KIO é o mesmo para os dois.
22. Soltar no item (issue 98): com o painel fechado, arraste um arquivo do Dolphin e pare sobre o ícone de pasta da pílula: ele acende e, em 0,6 s, o painel das pastas abre sem tirar o foco do Dolphin. Leve o arquivo até uma pasta do painel e solte: ele vai para ela e o painel fica aberto até um clique fora. Repita sem soltar: tirando o arquivo do ícone sem chegar ao painel, ele fecha em 0,3 s; tirando do painel, fecha na hora. Nada é solto no próprio ícone.

Para desfazer: `cp ~/ilharc.antes ~/.config/ilharc && rm -r ~/ilha-teste`.

## 51. Prateleira de arquivos (issue 71)

Os testes cobrem o modelo (o caminho guardado, o mais novo primeiro, o limite, os que somem do lugar, a pergunta de copiar ou mover), o arquivo só da prateleira (fora do backup, dos perfis e do Redefinir), o soltar na pílula com eventos de arrastar e soltar do Qt mandados à janela, e o painel fora da tela, com cliques e a roda de verdade. Só o compositor real mostra o arrastar e soltar do Wayland entre a superfície de camada da ilha e as janelas do KWin. Guarde a configuração antes, como na seção 45. Use arquivos de teste, por exemplo `mkdir ~/teste-prateleira`, dois arquivos de texto vazios e uma foto copiada para lá.

1. Aba Área de trabalho, ligue "Prateleira de arquivos": nada muda na pílula (o item só aparece com arquivos). "A prateleira guarda" deixa de estar esmaecida, com 10.
2. No Dolphin, arraste um arquivo de teste até a pílula: ao chegar, a bolha "Solte para pôr na prateleira" cresce sob a pílula, no lugar da engrenagem, com a mesma mola dela (passa um nadinha do tamanho e assenta, sem ser cortada embaixo), e some sozinha em pouco mais de 1,5 s, mesmo com o arquivo ainda em cima. Com a engrenagem à mostra (botão direito antes de arrastar), o texto toma o lugar dela sem a bolha entrar de novo, e some 1,6 s depois, não nos 4 s da engrenagem; o mouse parado onde ela estava não a segura. Na Barra, a bolha sai sob a barra, do alto para baixo (roteiro 5). O cursor do arrasto mostra copiar (não mover). Tire o arquivo da pílula sem soltar: nada muda.
3. Arraste de novo e solte na pílula: a bolha "Na prateleira: 1", e o item da caixa com "1" ao lado aparece na pílula. O arquivo continua no Dolphin, no mesmo lugar. Passe o mouse no item: a dica "Prateleira" e "Arquivos: 1" em duas linhas. Com "Pastas e locais" ligada, passe o arquivo sobre o ícone de pasta da pílula: lá a bolha vai embora, o cursor mostra que não solta e, parado, o painel das pastas abre (seção 50, passo 22); solto ali, nada entra na prateleira.
4. Selecione o outro arquivo e a foto e solte os dois juntos: "Na prateleira: 3". Clique no item: o painel "Prateleira" com "Limpar tudo", cada arquivo com o nome em cima e a pasta embaixo; a foto com a miniatura (com "Miniaturas dos arquivos" ligada), os outros com o ícone do tipo. O último solto vem primeiro.
5. Segure um arquivo no painel e arraste para uma pasta aberta no Dolphin: na primeira vez aparece embaixo "Arquivos arrastados para fora da ilha são:" com "Copiados" e "Movidos" e "Lembrar minha escolha" marcado. Escolha "Copiados" e arraste de novo: o painel não fecha enquanto o arquivo está no ar, o Dolphin recebe uma cópia, e o arquivo continua na prateleira. Arraste também para a área de trabalho e para o campo de anexo de um navegador.
6. Em Área de trabalho → "Arquivos arrastados para fora", escolha "Mover" e arraste um arquivo para outra pasta no Dolphin: ele sai do lugar de antes e da prateleira. Ligue "Abrir painéis com o mouse" e abra o painel parando o mouse no item: o arrasto também funciona, e o painel só fecha depois do soltar, com o mouse fora.
7. Passe o mouse numa linha: ela acende devagar e o "x" aparece, vermelho com o mouse nele; o clique tira o arquivo da prateleira, não do disco. Clique numa linha (sem arrastar): o arquivo abre no app padrão e o painel fecha.
8. Apague pelo Dolphin um arquivo que está na prateleira e abra o painel: ele não está mais lá. Apague todos e abra pelo item (antes de a contagem mudar): o painel mostra a caixa e "Solte arquivos na pílula para guardá-los aqui, depois arraste para outro app", e o item sai da pílula.
9. Escolha "A prateleira guarda: 5" e solte 7 arquivos de uma vez: ficam os 5 últimos. Com mais de 7 (limite 10 ou mais), o painel mostra 7 linhas e a roda rola uma linha a cada meio dente.
10. Reinicie a ilha: os arquivos continuam na prateleira (`~/.config/ilhaprateleirarc`). Exporte o backup: ele não tem a prateleira. Redefinir não a apaga.
11. "Limpar tudo": a prateleira esvazia, o painel fecha e o item sai. Desligue "Prateleira de arquivos": soltar na pílula não faz nada e a bolha não aparece.

Para desfazer: como na seção 45, e apague `~/teste-prateleira` e `~/.config/ilhaprateleirarc`.

## 52. Papéis de parede de uma pasta (issue 72)

Os testes cobrem o modelo (as imagens da pasta na ordem do Dolphin, até 300, as páginas de 12, a roda no item, uma troca de cada vez, a pasta guardada), o painel e a transição desenhados fora da tela, e a troca pelo plasmashell contra um plasmashell simulado que roda o script recebido. Nunca trocaram o papel de parede de verdade. Só o Plasma real mostra a superfície da transição entre a área de trabalho e as janelas, o círculo redondo (no desenho por software dos testes ele é um quadrado) e o papel de parede trocado por baixo dela. Guarde a configuração antes, como na seção 45, e anote o papel de parede de cada tela: `grep -B2 -A6 'Wallpaper\]\[org.kde.image\]\[General\]' ~/.config/plasma-org.kde.plasma.desktop-appletsrc > ~/papeis.antes` (o `Image=` de cada área de trabalho). Use uma pasta de teste: `mkdir ~/papeis-teste` e copie para lá umas 14 fotos de tamanhos diferentes (uma em pé, uma pequena, nomes como `f2.jpg` e `f10.jpg`).

1. Aba Área de trabalho, ligue "Papéis de parede de uma pasta (com transição)": "Transição do papel de parede" deixa de estar esmaecida, com "Círculo". O ícone de imagem aparece na pílula; passe o mouse: a dica "Papel de parede (a roda: o próximo)".
2. Clique no ícone: o painel abre com "Escolha a pasta com suas imagens", o botão "Pasta" na cor de destaque e "Esmaecer", "Círculo" (aceso), "Deslizar" e "Zoom". Clique em "Pasta" e escolha `~/papeis-teste`: o nome da pasta aparece, as imagens chegam em 4 colunas, cortadas para encher, de cantos redondos, `f2` antes de `f10`; embaixo, "1 / 2   (a roda do mouse vira as páginas)". A roda sobre o painel vira para a página 2 e volta. Passe o mouse numa imagem: ela cresce um pouco, com a borda.
3. Clique numa imagem: o painel fecha e um círculo da imagem cresce a partir do ícone na pílula, em 0,7 s, sobre a área de trabalho (os ícones dela ficam cobertos) mas por baixo das janelas abertas e do painel do Plasma. Depois de pouco mais de 1 s ela some e o papel de parede é a imagem, sem aparecer o antigo nem o fim da transição do próprio Plasma. Durante a transição a ilha não se esconde nem vira linha (a superfície não conta como janela sobre ela), e os cliques nas janelas e na área de trabalho continuam passando. Confira com o grep do começo: só a área de trabalho desta tela, na atividade atual, mudou (`Image=file:///home/.../papeis-teste/...`).
4. Com duas telas, abra o painel pela ilha da outra tela (aba Monitores, em todos os monitores) e escolha outra imagem: só aquela tela muda, e a transição acontece nela.
5. Escolha "Esmaecer", "Deslizar" (entra da direita, de 40% a inteira) e "Zoom" (de um pouco maior até o tamanho) no painel e troque de imagem com cada uma. Na aba Área de trabalho, a transição escolhida aparece em "Transição do papel de parede".
6. Nas configurações da área de trabalho do Plasma, troque o "Posicionamento" para "Ajustada" (com uma cor de fundo) e troque pela ilha a foto pequena e a em pé: durante a transição a imagem já fica no lugar e com a cor em volta como o Plasma a mostra depois (sem pular no fim). Volte o posicionamento.
7. Com o painel fechado, gire a roda sobre o ícone para baixo: a próxima imagem da pasta entra; para cima, a anterior; da última volta à primeira. Girando rápido, uma troca de cada vez (as do meio são puladas).
8. Aba Animações, desligue as animações: escolher uma imagem troca o papel de parede direto, sem a superfície. Religue.
9. Escolha uma pasta sem imagens: "Nenhuma imagem nesta pasta". Reinicie a ilha e gire a roda no ícone com essa pasta: o painel abre.
10. Na Central de controle, editar, adicione "Papel de parede": o botão abre o mesmo painel.
11. Reinicie a ilha: a pasta continua escolhida. Exporte o backup: ele tem a pasta (`wallpaperFolder`). Redefinir não a apaga e um perfil não a guarda.
12. Opcional (o painel e a área de trabalho do Plasma somem por um momento): `systemctl --user stop plasma-plasmashell`, abra as Configurações da ilha: as duas opções ficam esmaecidas com "O plasmashell não está rodando", e a ilha continua. Volte com `systemctl --user start plasma-plasmashell`: as opções voltam.

Para desfazer: como na seção 45; volte cada tela ao `Image=` anotado em `~/papeis.antes` (`plasma-apply-wallpaperimage <arquivo>`, ou pelas configurações da área de trabalho) e apague `~/papeis-teste`.

## 53. Pendrives (issue 73)

Os testes cobrem a fonte (os volumes de discos removíveis ou USB pelo UDisks2, a chegada, montar e abrir, desmontar e desligar, as três tentativas) contra um UDisks2 simulado no barramento privado, o modelo (o ícone, a lista, os ejetados que ficam 4 s, o aviso e o clique nele) e o painel desenhado fora da tela. Nunca montaram, desmontaram nem ejetaram nada de verdade. Só o Plasma real mostra o UDisks2 do sistema, o polkit e o gerenciador de arquivos abrindo. Use um pendrive de teste, sem nada importante nele.

1. Sem nenhum pendrive, aba Área de trabalho: "Ícone dos pendrives na pílula (abrir ou ejetar)" e "Avisar quando um pendrive for conectado" estão ligadas e não esmaecidas. Não há ícone de pendrive na pílula.
2. Conecte o pendrive: o aviso "Pendrive conectado" sai da pílula com o rótulo e o dispositivo, como "FOTOS (sdb1)" (sem rótulo, "Unidade USB (sdb1)"), num círculo na cor de destaque; o ícone de pendrive aparece na pílula e a dica diz "Pendrives". Um pendrive já conectado quando a ilha inicia não avisa.
3. Clique no aviso antes de ele sair: o gerenciador de arquivos abre o pendrive (se ele ainda não estava montado, a ilha o monta antes, sem pedir senha).
4. Clique no ícone: o painel abre, de 330 de largura, com uma linha por volume: o ícone e o nome (como no mod, sem o espaço), e à direita "Abrir" e "Ejetar" (este na cor de destaque). A linha acende sob o mouse. O painel não abre só com o mouse parado no ícone.
5. Clique na linha, fora dos botões, e depois em "Abrir": o painel fecha e o gerenciador de arquivos abre o pendrive.
6. Abra o pendrive num terminal (`cd /run/media/$USER/<rótulo>`) e clique em "Ejetar": a linha cresce, diz "Ejetando…" e depois, em laranja, "Em uso: feche o que está aberto nele"; o pendrive continua montado. Saia da pasta no terminal e clique em "Ejetar" de novo: "Pode remover com segurança", em verde, e a luz do pendrive apaga (o dispositivo foi desligado).
7. Tire o pendrive: se o painel estava aberto, a linha dele fica 4 s com "Pode remover com segurança", a lista fecha sozinha e o ícone some da pílula. Com o painel fechado, o ícone some assim que ele sai.
8. Com dois pendrives (ou um com duas partições), ejete um: o outro continua na lista e a lista não fecha. Ejetar o dispositivo desmonta as duas partições.
9. Desligue "Ícone dos pendrives na pílula": o ícone some, e conectar um pendrive ainda avisa. Desligue também "Avisar quando um pendrive for conectado": nada aparece. Ligue as duas de novo.
10. Na Central de controle, editar, adicione "Pendrives": o botão abre o mesmo painel, com "Nenhum pendrive" quando não há nenhum.
11. Só se o sistema não tem o UDisks2 instalado (raro no Plasma): as duas opções ficam esmaecidas com "O UDisks2 não está rodando" e a ilha continua. Não pare o serviço para testar: o barramento o inicia de novo quando a ilha pergunta.

Para desfazer: nada foi alterado além de montar e desmontar o pendrive de teste; tire-o. Se o ejetar o deixou desligado, tire-o e conecte de novo.

## 54. Áreas de trabalho virtuais (issue 75)

Os testes cobrem a fonte (a lista na ordem do KWin, a atual, trocar, criar, fechar, renomear, a Visão geral, e o KWin que some e volta) contra um VirtualDesktopManager simulado no barramento privado, o modelo (os pontos, a roda de uma em uma, o painel, o nome limpo até 64 caracteres, o aviso e o que ele não avisa) e a pílula. Nenhum deles troca, cria, fecha nem renomeia uma área de verdade: isto só se vê no Plasma. Antes, abra as Configurações do Sistema, "Áreas de trabalho virtuais", e anote quantas há e os nomes; deixe pelo menos três (e uma com nome).

1. Aba Área de trabalho: "Áreas de trabalho virtuais (a roda do mouse troca)" está desligada e não esmaecida (a descrição fala do lápis, sem a menção do Windows 11); na aba Avisos, "Aviso ao trocar de área de trabalho" também (ela depende de "Avisos de status"). Ligue a primeira: os pontos aparecem na pílula, um por área, a atual mais comprida e mais clara (como as páginas do iPhone). Na prévia da ordem, o item "Áreas de trabalho virtuais" aparece e arrasta.
2. Passe o mouse nos pontos: a dica mostra o nome da área atual, ou "Área de trabalho N" se ela não tem nome.
3. Gire a roda sobre os pontos, para baixo: vai à próxima área; para cima, à anterior. Um dente é uma área, também girando rápido; na primeira e na última nada acontece (não dá a volta). A roda aqui não desliza a pílula.
4. Troque de área pelo teclado (Ctrl+F1, Ctrl+F2…, ou o seu atalho): os pontos acompanham. Crie uma área nas Configurações do Sistema: ganha um ponto. Com dez ou mais áreas, os pontos viram "2/12".
5. Clique nos pontos: o painel abre, com uma linha por área (a atual com o destaque), uma linha, "Nova área de trabalho" e "Visão de tarefas". Ele também abre com o mouse parado sobre os pontos, se "Abrir painéis com o mouse parado" está ligada. Clique numa área: a ilha vai a ela e o painel fecha.
6. Sob o mouse, uma linha mostra o lápis e o "x" à direita. Clique no lápis: o nome vira uma caixa na própria linha, com o texto selecionado. Digite "Casa" e Enter: o painel mostra o nome novo e as Configurações do Sistema, "Áreas de trabalho virtuais", também. Esc cancela sem fechar o painel; um clique fora da caixa termina sem salvar e não faz mais nada; o lápis de outra linha passa a renomear a outra. Apague tudo e Enter: volta a "Área de trabalho N". Espaços nas pontas saem, e passar de 64 caracteres não se digita.
7. Clique no "x" de uma área que não é a atual: ela é fechada, as janelas dela vão para a ao lado e você continua na mesma área. Com a área atual, o "x" a fecha e o KWin leva você a uma vizinha. Com uma só área, não há "x".
8. "Nova área de trabalho" cria uma no fim, sem nome, e fecha o painel. "Visão de tarefas" abre a Visão geral do KWin (se ela está desligada em Efeitos da área de trabalho, não acontece nada).
9. Ligue "Avisos de status" e "Aviso ao trocar de área de trabalho" e troque de área: sai da pílula um aviso, "Área de trabalho 2" sobre o nome dela (sem nome, "2 / 4"), que fica um segundo e meio. Minimize a ilha em linha e troque de área: o aviso sai da linha também (como os outros avisos de estado, mesmo com "Avisos mesmo com a pílula minimizada" desligada). Fechar uma área antes da atual não avisa (você continua na mesma). Com mais de um monitor, o aviso sai só na ilha do monitor principal. Desligue a chave: nada aparece.
10. Na Central de controle, editar, adicione "Áreas de trabalho virtuais": o botão abre o mesmo painel.
11. Sem o KWin as duas opções ficam esmaecidas com "O KWin não respondeu sobre as áreas de trabalho". Não pare o KWin para testar: ele é o compositor da sessão.

Para desfazer: renomeie as áreas de volta (ou apague o nome, que volta ao padrão), feche as que criou e volte à área em que estava.

## 55. Lixeira (issue 74)

Os testes cobrem o modelo (o item a partir do tamanho escolhido, a contagem, o texto, a pergunta antes de esvaziar e o fim dela), a fonte do sistema lendo e esvaziando lixeiras em pastas temporárias (especificação freedesktop: `files`, `info`, `directorysizes`, ocultos, links, uma pasta sem permissão de escrita, a vigia e o `trashrc`) e o item e o painel desenhados fora da tela. Nenhum teste lê, esvazia ou abre a lixeira de verdade. Só o Plasma real mostra o ícone da lixeira do tema, o Dolphin abrindo `trash:/`, o `trashrc` que ele vigia e as lixeiras de outros discos. Guarde a configuração antes, como na seção 45. ATENÇÃO: o passo 6 esvazia a lixeira de verdade (a sua e a dos discos montados): confira antes, no Dolphin, que não há nada que você queira guardar nela, ou pule esse passo.

1. Aba Área de trabalho, ligue "Lixeira" (Adiciona a Lixeira à pílula): "A lixeira aparece" deixa de estar esmaecida, com "Sempre". O ícone da lixeira aparece na pílula; com arquivos nela, o número deles fica ao lado do ícone; vazia, só o ícone. Passe o mouse: a dica "Lixeira" e, embaixo, "N itens · tamanho" (ou "Vazia").
2. Crie arquivos de teste e jogue na lixeira: `mkdir -p ~/lixeira-teste && for i in 1 2 3; do head -c 2M /dev/urandom > ~/lixeira-teste/f$i.bin; done && gio trash ~/lixeira-teste/f1.bin ~/lixeira-teste/f2.bin` (ou apague pelo Dolphin). Em pouco menos de 1 s a contagem ao lado do ícone sobe (a dica mostra o tamanho). Restaure um pelo Dolphin: ela desce.
3. Em "A lixeira aparece" escolha "100 MB": com menos que isso na lixeira o ícone some da pílula; jogue na lixeira um arquivo grande (`head -c 150M /dev/zero > ~/lixeira-teste/grande.bin && gio trash ~/lixeira-teste/grande.bin`) e ele volta; tire-o da lixeira e ele some. Escolha "Sempre" de novo. Se o painel da lixeira estiver aberto quando o ícone sai, ele fecha.
4. Clique no ícone: o painel abre com o ícone da lixeira, "Lixeira", "N itens · tamanho" e os botões "Abrir" e "Esvaziar". O painel é contado de novo ao abrir: jogue um arquivo na lixeira com o painel aberto e o texto acompanha.
5. Clique em "Abrir": o painel fecha e o Dolphin abre na lixeira (`trash:/`).
6. Reabra o painel e clique uma vez em "Esvaziar": o botão fica vermelho e diz "Esvaziar? Clique de novo", e nada é apagado (confira no Dolphin). Espere uns 4 s sem clicar: o botão volta ao normal. Clique de novo duas vezes seguidas (pergunta e confirma): o texto vira "Esvaziando…" com uma listra indo e vindo sob ele e o ícone balançando; ao acabar, "✓ Esvaziada" por uns 3 s com o ícone dando um pulo, e depois "Vazia". O ícone da lixeira no Dolphin e no Plasma fica vazio e a contagem some da pílula. Com ela vazia, o botão "Esvaziar" fica apagado e não faz nada.
7. Aba Animações, desligue as animações: esvaziar não balança o ícone nem corre a listra de forma animada, só troca os textos. Religue.
8. Com um disco externo montado, apague um arquivo nele pelo Dolphin: a lixeira dele (`.Trash-1000` na raiz do disco) entra na contagem ao abrir o painel, e "Esvaziar" esvazia as duas.
9. Na Central de controle, editar, adicione "Lixeira": o botão abre o mesmo painel. Em Pílula, a Prévia mostra "Lixeira" entre os itens, e arrastá-la muda o lugar do item.
10. Desligue "Lixeira": o ícone some, o painel fecha se estava aberto, e jogar arquivos na lixeira não gasta nada (a ilha para de vigiar a pasta).

Para desfazer: como na seção 45, e apague `~/lixeira-teste`.

## 56. Relógios de outras cidades (issues 78 e 103)

Os testes cobrem a hora de cada fuso (também na troca do horário de verão, com a hora e o fuso daqui fixos), o dia à frente ou atrás, a ordem e o limite de dois, a lista guardada, os fusos lidos do relógio do Plasma e relidos quando o arquivo muda (um arquivo de teste, só lido; vale no lugar da lista da ilha), o nome dado no editor, a dica que quebra em 320 px sem passar da superfície, o item na pílula (duas linhas por relógio, o globo sem nenhum), a dica do relógio, o clique que abre o editor e o editor no painel do calendário (busca, adicionar, tirar). Falta ver no Plasma real:

1. Aba Relógio e calendário: "Relógios mundiais (os fusos horários que você incluiu no relógio do Plasma)" está desligada e não esmaecida; "Relógios mundiais dentro do relógio" também (ela depende da primeira). Ligue a primeira: na pílula aparece um globo (ainda não há relógio).
2. Passe o mouse no globo: a dica diz "Adicione relógios no painel do calendário (Relógios mundiais)". Clique nele: abre o painel do calendário com o editor no lugar dos eventos, "Nenhum relógio ainda".
3. Digite "tokyo" no campo e clique no resultado (ou Enter): o relógio entra na lista e some o globo; na pílula aparece um item de duas linhas, "Tokyo" pequeno e esmaecido sobre a hora de lá, com " +1" ou " −1" quando o dia lá é outro. Confira a hora com a de outro relógio seu (a do celular, por exemplo). Adicione um segundo; o campo some no limite de dois. O "x" de uma linha tira o relógio.
4. Os relógios são os do relógio digital do Plasma: nas configurações dele (Fusos horários), inclua dois fusos (não só o local). Sem reiniciar a ilha, na hora o item da pílula passa a mostrar esses dois, com o nome da cidade; o editor mostra a lista sem o "x", sem o campo de busca e com o aviso de que ela vem do Plasma. Troque um fuso no Plasma: a ilha acompanha na hora (não no minuto seguinte). Tire todos os fusos do relógio do Plasma: volta a lista da ilha (a do passo 3). Se não há relógio digital no painel, só vale a lista da ilha. Nada é escrito no arquivo do Plasma (`plasma-org.kde.plasma.desktop-appletsrc`): confira que a data de modificação dele não muda.
5. Na lista da ilha, escreva um nome (campo "Nome (opcional)", até 63 letras) antes de escolher a cidade: o item e a dica mostram esse nome; sem nome, a cidade. Passe o mouse num item de relógio: a dica lista os relógios, um por linha, nome e hora, numa bolha de cantos arredondados; com um nome bem comprido a linha quebra em 320 px e a bolha continua inteira, dentro da tela. Passar o mouse parado sobre ele não abre o painel; só o clique.
6. Ligue "Relógios mundiais dentro do relógio": os itens somem da pílula e, ao passar o mouse no relógio, a dica lista os relógios com o dia marcado. Clique no relógio: no calendário há o botão "Relógios mundiais", que abre o mesmo editor. Desligue "Relógios mundiais": o item, a dica e o botão somem.
7. Na Central de controle, editar, adicione "Relógios mundiais": o botão abre o calendário no editor.
8. Troque a hora do sistema para perto de uma mudança de horário de verão de um dos fusos (só se você já faz isso com frequência): a hora do relógio da cidade acompanha. Volte a hora automática depois.
9. Com mais de uma tela, os relógios aparecem em cada ilha e a lista é a mesma.

Para desfazer: tire os relógios no editor e desligue as duas opções; a lista fica no `ilharc` (a chave `worldClockZones`), nada no Plasma.

## 57. Idioma do teclado (issue 76)

Os testes cobrem a fonte (a lista e o atual, trocar, o sinal de um layout trocado pelo teclado, a lista que muda, o serviço que some e volta, e que sem ninguém querendo nada é lido) contra um `org.kde.keyboard` simulado no barramento privado, o modelo (o texto só com mais de um layout, o painel, a troca e as configurações pedidas, a bolha) e a pílula e o painel desenhados fora da tela. Nenhum deles troca o layout do teclado de verdade nem chama o `org.kde.keyboard` da sessão: isto só se vê no Plasma real. Tenha pelo menos dois layouts em Configurações do Sistema, Teclado, Layouts (por exemplo "Português (Brasil)" e "Inglês (EUA)"), e um atalho para trocar (o miniaplicativo de layout do Plasma serve também).

1. Aba Sistema, "Idioma do teclado (como o indicador do Plasma)" está desligada e não esmaecida. Ligue-a: o texto do layout atual aparece na pílula ("PT", "EN": o código ISO 639 da língua do layout, em maiúsculas, como o mod, lido do `/usr/share/X11/xkb/rules/evdev.xml`; só se o xkeyboard-config não diz a língua é que sai o nome do layout, "BR", "US". Dois layouts da mesma língua mostram o mesmo texto, como no mod), em semibold, no tamanho do texto da pílula e centrado num espaço de ícone. Com um só layout instalado, o item não aparece.
2. Passe o mouse no texto: a dica diz "Idioma do teclado". Na prévia da aba Pílula, o item "Idioma do teclado" aparece entre os itens e arrastá-lo muda o lugar dele.
3. Troque o layout pelo atalho do teclado (ou pelo miniaplicativo do Plasma): o texto da pílula acompanha na hora, sem esperar. Ponha ou tire um layout em Configurações do Sistema: o texto some com um só e volta com dois.
4. Clique no texto: o painel abre, com uma linha por layout (o nome do idioma por extenso em cima, o nome curto embaixo, o atual com o destaque e uma marca à direita), uma linha, e "Configurações de idioma". Ele também abre com o mouse parado sobre o texto, se "Abrir painéis com o mouse parado" está ligada.
5. Clique noutro layout: o painel fecha e o teclado passa a esse layout (digite numa janela para conferir; o texto na pílula muda). Clique no atual: só fecha. O layout vale para a sessão toda, não só para o app em foco (no mod, cada janela guarda o seu).
6. Clique em "Configurações de idioma": o painel fecha e abre as Configurações do Sistema na página do Teclado.
7. Minimize a ilha em linha e troque o layout pelo atalho: sai uma bolha na linha com "PT  português (Brasil)" (o texto e o nome da língua na própria língua, com o país se o layout tem um só; só se o texto muda: de "PT" para "PT" não sai), que some em uns 2 segundos. Com a pílula aberta, nenhuma bolha. Com entalhes, ela sai do entalhe do meio (com dois, do entalhe do sino); na Barra, não sai.
8. Troque o layout pelo painel com a ilha minimizada (abre pela linha): a bolha também sai. Se o Plasma está configurado para trocar o layout por janela ou por aplicativo, ela sai a cada troca de janela, porque a ilha não sabe de qual janela vem a troca.
9. Na Central de controle, editar, adicione "Idioma do teclado": o botão abre o mesmo painel (com mais de um layout; com um só, nada abre).
10. Modo de entrada de chinês, japonês e coreano (mod: 中/英, あ/A, 가/A e "Letras em inglês" na bolha), só com o fcitx5 (Fcitx5 de pé na sessão, com um método de chinês, japonês ou coreano no grupo, por exemplo pinyin, mozc ou hangul). Confira, com a opção ligada: o texto da pílula é 中 (ou あ, 가) com o método ativo e 英 (A) com ele desligado (Ctrl+Espaço ou o atalho do fcitx5), mesmo com um layout só; muda em até meio segundo (o fcitx5 não avisa, a ilha pergunta a cada 500 ms, como o mod). Minimizada, a troca de modo diz na bolha "英  Letras em inglês" ao desligar e "中文 (China)" ao ligar. Sem o fcitx5, ou com um grupo só de teclados, o texto volta à língua do layout. A ilha só lê o fcitx5: não troca o modo nem o método. Confira em especial: (a) que `State` devolve 2 com o método ativo e 1 desligado, e que `CurrentInputMethod` volta ao teclado ao desligar (`busctl --user call org.fcitx.Fcitx5 /controller org.fcitx.Fcitx.Controller1 State`, só leitura); (b) que `InputMethodGroupInfo` responde (a ilha lê os nomes do grupo de qualquer argumento de lista de pares). O ibus não é lido: o ibus-daemon fala por um barramento próprio e o modo de cada motor não tem interface pública de leitura; com ibus o texto é só a língua do layout.
11. Sem o serviço de layouts do Plasma (o módulo de teclado do kded não carregado) a opção fica esmaecida com "O Plasma não respondeu sobre o layout do teclado". Não descarregue o módulo para testar: ele cuida do teclado da sessão.

Para desfazer: volte ao layout em que estava e, se mexeu, a lista de layouts nas Configurações do Sistema.

## 58. Indicadores de privacidade (issue 77)

Os testes cobrem cada parte contra a fonte de mentira dela (as gravações de um servidor de som falso, uma árvore de `/proc` numa pasta temporária e um `org.freedesktop.GeoClue2` simulado no barramento privado), o modelo (os ícones por coisa em uso, a dica, os anéis da câmera por 4,8 s, o clique, a opção que esmaece) e a pílula desenhada. Nenhum teste abre o microfone, a câmera ou a localização, nem lê o PipeWire, o PulseAudio ou o GeoClue da sessão: o que só se vê no Plasma de verdade é o que segue. Use sempre um aplicativo seu, de que você sabe o que ele faz; a ilha só lê, nada é guardado nem enviado.

1. Aba Sistema, "Microfone, câmera e localização em uso (e qual app)" está desligada. Ligue-a: sem nada em uso, nada aparece na pílula (como o mod, 101394). Se a opção estiver esmaecida, o motivo vem escrito (o servidor de som, o `/proc` e o GeoClue2 todos sem resposta); com ao menos uma parte observável ela fica ligável e, sob o nome dela, um aviso laranja diz "Sem ver tudo: Localização: ..." (a parte que não acende, com o motivo, e o que uma parte vê só em parte). Sem o GeoClue2 instalado, o aviso da localização tem de aparecer aí (a opção não esmaece).
2. Microfone: abra um gravador (o Gravador de som do KDE, `parecord`, uma chamada de voz) e comece a gravar. Um ícone de microfone laranja, sobre um brilho leve, entra na pílula. Passe o mouse: a dica diz "Microfone: <nome do app>" (vários, separados por vírgula). Pare a gravação: o ícone sai.
3. A ilha não pode acender o microfone sozinha: ligue o visualizador de áudio da ilha (a opção dele) e toque um som. O ícone de microfone não aparece (o visualizador grava o monitor da saída, que não é microfone). Abra o painel de som do Plasma com um microfone ligado: o medidor dele também não acende o ícone. Uma gravação pausada (Zoom com o microfone em mudo no app) não conta.
4. Câmera: abra um app que usa a câmera (Cheese, `ffplay /dev/video0`, uma chamada de vídeo). O ícone de câmera verde entra, e anéis saem dele por uns 5 segundos, um a cada 1,6 (só quando a câmera começa; outro app entrando na câmera não os reinicia). A dica diz "Câmera: <nome do programa>". Num navegador ou num app Flatpak que usa a câmera pelo portal (PipeWire), o app abre a câmera por intermédio do servidor: a dica diz o nome do app (`application.name` do PipeWire; sem ele, o id do Flatpak, depois o programa do pid), não "PipeWire" (issue 105: a ilha lê o registro do PipeWire, só observando). Confira com um navegador numa chamada de vídeo e com um app Flatpak (ex.: `flatpak run org.gnome.Snapshot`), e que a câmera acende só quando o app a usa de fato (nó em uso), não com o app aberto. Se a leitura do PipeWire falhar, o aviso da opção diz "o nome do app que usa a câmera pelo portal ... aparece como PipeWire: o PipeWire não respondeu".
5. Localização: use um app que pede a localização (o clima do Plasma não conta se estiver só com o IP; um app de mapas ou o navegador numa página que pede a posição, depois de permitir). O ícone de localização azul entra, e a dica diz "Localização: <nome do app>" (o nome vem do arquivo `.desktop` do app, ou o id dele). Se o serviço diz que está em uso sem dizer por quem, a dica diz "um aplicativo". Feche o app: o ícone sai (o GeoClue2 demora alguns segundos para soltar o cliente). Sem o GeoClue2 instalado, só a localização fica sem observar; a ilha nunca pede uma posição nem ativa o serviço.
6. Os três ao mesmo tempo: os ícones entram na ordem microfone, câmera, localização, e a dica junta tudo com "  ·  " ("Microfone: Discord  ·  Câmera: Cheese").
7. Clique num ícone (mod: a página de cada coisa, 118403): microfone abre as Configurações do Sistema na página de Som; câmera e localização abrem a página "Permissões de aplicativos" (Flatpak, `kcm_flatpak`) se a instalação tem (`ls /usr/share/applications | grep kcm_flatpak`; nesta máquina de desenvolvimento ela não existe), senão a janela geral (o Plasma não tem uma página por coisa como o Windows). Na Central de controle, editar, adicione "Privacidade": o botão fecha a Central e abre as Configurações do Sistema.
8. Prévia da aba Pílula: o item "Privacidade" aparece entre os itens (só entra na pílula enquanto algo está em uso) e arrastá-lo muda o lugar dele. Com mais de uma tela, os ícones aparecem em cada ilha.
9. Desligue a opção com algo em uso: os ícones somem na hora, e a ilha para de olhar as três fontes.

Para desfazer: pare os apps e desligue a opção; nada fica no Plasma.

## 59. A pílula como barra de progresso (issue 79)

Os testes cobrem a decisão (o que enche, o pior estado e o menor valor de vários trabalhos, os 5 s antes de um download valer, o navegador parado há 30 s pausado, o fim feito e cancelado, as cores, a carga só carregando de fato, o aviso de logo depois de ligar), as fontes (os trabalhos do KDE observados e o progresso no ícone dos apps) contra um `org.kde.JobViewServer` simulado que segue dono do nome e recebe tudo, e o desenho em imagem. Só o Plasma de verdade mostra o que segue. Nenhum passo pede mexer em arquivos do sistema; use cópias e downloads comuns.

1. Aba Sistema, seção do preenchimento: "A pílula enche como uma barra de carregamento com downloads" e "A pílula enche com a carga da bateria enquanto carrega" estão desligadas e não esmaecidas; "Animação do preenchimento" é "Onda líquida" (o padrão do mod). Ligue a dos downloads: as cores, a animação e "Download do navegador parado aparece pausado" deixam de ficar esmaecidas.
2. Copie uma pasta grande (alguns GB) no Dolphin para outro disco: a pílula enche da esquerda para a direita, na cor de "Cópias de arquivos" (verde por padrão), com a linha mais forte na borda de baixo, e esvazia sozinha quando termina (um clarão e um visto no meio, e depois some). Vale logo, sem esperar 5 s. Ponha a ilha em pé na lateral (Estilo): enche de cima para baixo, com a linha do lado que olha a tela.
3. Cancele a cópia no meio (no Plasma, o botão de parar): a pílula escorre de volta para a esquerda em cerca de um segundo, sem o visto. Cancele uma cópia e verifique que nada ficou cheio. Pause a cópia pelo botão de pausa do Plasma: fica amarela e "respira" (a luz vai e volta); retome: volta à cor.
4. Uma cópia que dá erro (copie para um disco cheio, ou para uma pasta sem permissão): fica vermelha e treme ao chegar; some uns 5 s depois (o Plasma não guarda o estado de erro; no mod o botão da barra de tarefas guarda).
5. Um download de arquivo grande em um navegador que mostra o progresso no ícone da barra de tarefas (Chromium, Chrome, Brave, Vivaldi e Edge; o Firefox não manda): a pílula só enche depois de 5 s de download (um progresso curto não conta), na cor de "Downloads e outros apps". Pause o download no navegador: o navegador não diz que pausou, então depois de 30 s parado a pílula fica amarela e respirando (só com "Download do navegador parado aparece pausado" ligada); quando o valor volta a andar, volta à cor. Desligue essa opção e repita: nunca fica amarela.
6. Os três estilos de "Animação do preenchimento" com uma cópia em andamento: "Simples" tem só uma faixa de luz que corre a cada 1,6 s; "Onda líquida" tem a frente ondulando e bolhas subindo; "Brilho e partículas" tem uma luz na frente e pontos que ficam para trás. Em "Animação" com o nível das animações em "Nenhuma", o fim não pisca nem escorre.
7. As cores: em cada uma das três ("Downloads e outros apps", "Cópias de arquivos", "Carga da bateria") escolha Verde, Azul e "Destaque do Windows" (o texto do mod: vale a cor de destaque do Plasma; troque-a nas Configurações do Sistema e a pílula acompanha) e "Personalizar…": o seletor de cor abre na cor de agora, e só depois de escolhida ela passa a valer.
8. Em um notebook (ou com a carga simulada pela UPower do sistema, que não se mexe aqui): ligue "A pílula enche com a carga da bateria enquanto carrega" e ligue o carregador: a pílula enche até a porcentagem da carga, na cor de "Carga da bateria". Com a bateria cheia, ou na tomada com um limite de carga (a bateria na tomada sem carregar), não enche. Um download ou cópia ganha da carga; ao acabar o fim aparece primeiro e depois volta a carga.
9. Com uma tela só em entalhes (três entalhes): a barra corre pelos três como uma só, da esquerda para a direita e enche também os ombros (as curvas entre o corpo e a borda de cima, mod 113398-113417): o primeiro entalhe enche o ombro da direita só quando a barra passa dele, o último o da esquerda assim que começa a encher. Com mais de uma tela, a pílula enche em todas.
10. Logo depois de ligar o computador (menos de 5 minutos ligado), apps que se restauram e dizem um progresso que não têm não enchem a pílula nos primeiros 30 s depois de a ilha abrir. Só vale ver se isso incomoda.
11. O que confirmar no barramento real e os testes não podem: (a) a ilha só observa. `busctl --user list | grep JobViewServer` continua mostrando o plasmashell como dono de `org.kde.JobViewServer` e `org.kde.kuiserver`, com a ilha rodando e a opção ligada, e as notificações de cópia do Plasma continuam aparecendo; `busctl --user monitor` ou `dbus-monitor` não deve mostrar a ilha mandando nada; (b) o barramento da sessão deixa a ilha virar monitor (`BecomeMonitor`, só das chamadas `org.kde.JobViewV3` e `org.kde.JobViewV2`); se não deixar, "Cópias de arquivos" fica esmaecida com "O barramento não deixou observar os trabalhos do Plasma" e os downloads de navegador seguem pelo ícone; (c) as chamadas reais do KIO (`org.kde.JobViewV3.update` com `percent` e `suspended`, `descriptionValue1` com a origem) batem com o que a ilha lê: se o percentual não enche a pílula, anote o que `dbus-monitor "interface='org.kde.JobViewV3'"` mostra numa cópia.

12. (Issue 106.) O "Brilho e partículas" agora é um gradiente radial de verdade (mod 113517-113545): a luz da frente é uma mancha redonda e macia, mais clara no centro e sumindo na borda, sem degraus visíveis de elipses; confira em cima do fundo escuro e do claro. Se aparecer em degraus ou não aparecer, anote (o desenho por GPU usa o mesmo `RadialGradient` que o dos testes por software).
13. (Issue 106.) O aviso: com uma cópia em andamento (ou a carga), faça chegar uma notificação: o preenchimento esvazia logo no começo da saída do aviso (some quando ele passou de um terço do caminho, `1 - aviso * 3`) e volta com o aviso fechado; com o aviso em um ponto da tela (Configurações, onde aparecem os avisos), o preenchimento fica como estava. Em entalhes o mesmo vale nos três.
14. (Issue 106.) O fim "feito" e "cancelado" anda quadro a quadro: o clarão e o visto do feito somem sem um instante a mais parado, e o escorrer do cancelado termina junto com a mola, sem esperar o próximo décimo de segundo. Difícil de ver a olho: só anote se o preenchimento ficar preso depois do fim.
15. (Issue 112.) Os detalhes que faltavam do desenho do mod (113349-113615). (a) Onda líquida: com uma cópia em andamento, a frente do preenchimento é uma linha ondulante com trechos oblíquos (o polígono do mod, treze pontos), não uma escadinha de doze degraus; olhe de perto, com a pílula grande, e confira que a onda corre sem saltos. (b) Com três entalhes e a "Onda líquida" ou o "Brilho e partículas": as bolhas e os pontinhos que ficam para trás da luz aparecem também nas curvas dos ombros (quando passam por elas) e nunca saem da forma do entalhe, nem do canto de baixo; o canto de cima do corpo enche reto, como a forma do entalhe, e não arredondado. (c) A linha forte da borda de baixo só chega a um ombro numa pílula muito baixa com ombro grande (confira com a curva do entalhe no máximo e a altura da pílula mínima); numa normal ela não aparece nos ombros, como no mod. (d) Na Barra, com "Esconder com só o relógio" ligado: com uma cópia em andamento, esconda a Barra (o atalho) e confira que o preenchimento some já no começo do fechamento, antes de ela virar a pílula pequena do relógio (o mod: `1 - clock * 3`, 108528); desfazendo o atalho ele volta quando a Barra reabre. Em pílula solta ou entalhe o preenchimento já cedia à linha, como no mod. Diferença conhecida: a luz radial do "Brilho e partículas" (o gradiente) continua sem ser recortada pela forma nos cantos e nos ombros (o mod recorta); só se vê com a frente colada na ponta.

Para desfazer: desligue as duas opções; nada é gravado fora do `ilharc` (as chaves `islandDownloadFill`, `islandChargeFill`, `islandFill*`), e nada é registrado no Plasma.

## 60. O anel da bateria (issue 80)

Os testes cobrem a carga vinda da UPower em por cento inteiro, as três cores nos limites do mod (acima de 40 verde, de 20 a 40 amarelo, abaixo de 20 vermelho), o comprimento do traço, o anel só no entalhe da bateria (opção 1) ou em todos (opção 2), e a opção esmaecida sem bateria e na Barra. Este roteiro confere o que só se vê no Plasma real. A carga não se mexe aqui: use a do seu notebook como está.

1. Em Configurações, na aba Sistema (seção do preenchimento), "Anel com a carga da bateria" tem três escolhas: "Desligado", "No entalhe da bateria ou na pílula" e "Em todos os entalhes". Num computador sem bateria ela fica esmaecida com "Este computador não tem bateria"; no estilo Barra, com "Não no estilo Barra".
2. Com a pílula solta (sem entalhes) e a escolha "No entalhe da bateria ou na pílula": um traço redondo, de uns 2 px, corre pela borda da pílula começando no meio do topo e indo para a direita, até a parte da carga (50%: meia volta). Confira com o número da bateria do Plasma: o anel e o número devem concordar.
3. A cor: verde acima de 40%, amarelo de 20% a 40%, vermelho abaixo de 20%. Só se vê o vermelho com a bateria baixa de verdade: não descarregue o computador de propósito, só anote se por acaso vir.
4. Com entalhes (o estilo com três entalhes), na escolha 1 o anel aparece só no entalhe onde está a bateria, seguindo a linha dele (da ponta da esquerda, com as curvas dos ombros); na escolha 2 aparece nos três, todos com a mesma carga.
5. Quando a pílula fecha em linha, o anel esmaece junto. Com só o relógio mostrado, o anel não aparece. (Issue 106.) Com um aviso saindo da pílula, o anel some na primeira terça parte da saída (`1 - aviso * 3`, mod 108790) e volta com o aviso fechado.
6. Ao ligar e desligar o carregador a carga muda de um valor a outro sem animação (no mod também): o anel só pula para o novo comprimento. Não há clique nem dica no anel (no mod também não): clicar nele faz o que a pílula faz.

Para desfazer: escolha "Desligado"; só a chave `islandBatteryRing` do `ilharc` muda, e nada é gravado no Plasma.

## 62. O lançador de apps (issue 83)

Os testes cobrem a leitura dos `.desktop` (pastas XDG de mentira: o id e a pasta mais importante, `Hidden`, `NoDisplay`, `OnlyShowIn`, `NotShowIn`, `TryExec`, o nome e o ícone na língua), a ordem por nome, a busca, os favoritos, as setas, as páginas, Home e End, o Enter, a estrela, o botão da pasta, a roda e a barra, com o abrir só anotado. O que só se vê no Plasma: abrir um app de verdade, os ícones do tema, o esmaecer nas pontas da lista (o desenho por software dos testes o corta: a máscara pede sombreadores) e o foco do teclado.

1. Em Configurações, "Apps (lançador)" (aba "Apps e ferramentas") vem desligada. Ligue: um ícone de grade aparece na pílula (também entre os itens da Prévia, "Apps (lançador)"), com a dica "Apps". Desligue: o ícone sai, e um painel aberto fecha.
2. Clique no ícone: o painel cresce de trás da pílula, com a caixa "Buscar apps" no topo, já com o cursor (digite sem clicar), e embaixo "Todos os apps" e uma linha por app, com o ícone do tema e o nome na sua língua (confira um app com nome traduzido, como o gerenciador de arquivos). Conte alguns apps contra o menu de aplicativos do Plasma: devem ser os mesmos, sem os escondidos (`NoDisplay`) e sem os de outro ambiente (`OnlyShowIn`). Um app instalado ou removido com o painel fechado por mais de um minuto aparece ou some na abertura seguinte; com menos de um minuto, a lista é a de antes.
3. Digite "term", "ARQ" ou "navegador": só ficam os que têm a palavra no nome (sem acento nem maiúscula; várias palavras valem todas), os que começam pelo que digitou primeiro. A altura do painel não muda enquanto digita. Esc limpa a caixa; Esc de novo fecha o painel.
4. Teclado: as setas escolhem (a linha acesa), Page Up e Page Down andam uma página, Home e End vão à primeira e à última (com algo digitado só com Ctrl; senão movem o cursor), Enter abre o escolhido. O mouse também escolhe a linha sob ele.
5. A estrela: com o mouse sobre a linha, clique na estrela; ela acende na cor de destaque e a linha vai para "Favoritos" no alto (e continua em "Todos os apps"), sem a lista pular. Feche e abra: o favorito continua; reinicie a ilha: continua (as chaves `launcherFavorites` do `ilharc`, um id de `.desktop` por linha).
6. O botão da pasta (aparece ao lado da estrela, só nos apps que têm um programa no disco): abre o gerenciador de arquivos com o programa selecionado, e o painel fecha. Apps do Flatpak não têm o botão (no mod, os da Store também não).
7. Clique no nome (ou Enter): o app abre e o painel fecha. Confira: (a) a janela do app recebe o foco; (b) um app com `Terminal=true` abre no Konsole; (c) o app abre no próprio escopo (issue 108): com o app aberto, rode `systemd-cgls --user` e veja o app em um `app-*.scope` (por exemplo `app-ilha-...scope`), fora do `ilha.service`; depois `systemctl --user restart ilha` e confirme que o app continua aberto (e a ilha volta sem ele fechar); o mesmo para os atalhos da Central (Calculadora, Captura de tela) e "Configurações de idioma". Se o `.desktop` for de uma pasta fora das de aplicativos do XDG e sem permissão de execução, o KIO recusa abrir (sem janela de erro; só uma linha no log, `journalctl --user -u ilha`).
8. Com muitos apps: a roda rola devagar (uma mola de 0,3 s), a barra fina à direita fica cheia enquanto rola e mais larga sob o mouse, o polegar se arrasta e o clique na trilha anda uma página; as pontas da lista esmaecem onde há mais além (no Plasma real; nos testes, não).
9. Com a tela pequena, o painel tem a mesma altura qualquer que seja a busca, de 160 até 440 e no máximo 62% da tela.

Abertos fora do serviço da ilha (issue 108): abra pela ilha uma pasta da prateleira, a lixeira, um pendrive e o link do Sobre nas Configurações. Em `systemd-cgls --user`, cada app aberto (Dolphin, navegador) fica num `app-*.scope` próprio, fora do `ilha.service`; depois de `systemctl --user restart ilha`, todos continuam abertos.

Para desfazer: desligue "Apps (lançador)"; só as chaves `islandLauncher` e `launcherFavorites` do `ilharc` mudam, e nada é gravado no Plasma. A ilha só lê os `.desktop`; nunca os escreve.

## 63. O uso de IA (issue 82)

Os testes cobrem a leitura dos arquivos de mentira (os limites do Claude Code guardados pela linha de status, o `rate_limits` dos logs do Codex nos três últimos dias, a sessão e a semana pela duração, as versões antigas com `resets_in_seconds`, o arquivo cortado enquanto escrevem), o arquivo do Claude Code feito só do usuário (modo 0600), o olhar que lê de novo quando um arquivo muda e para quando a opção desliga, o valor da pílula, as cores (amarelo de 70%, vermelho de 90%), a dica, o painel, o botão que copia a linha e o minuto que passa. Nenhum teste lê o `~/.codex` nem o `~/.claude` de verdade. O que só se vê no Plasma real, com o Claude Code e o Codex de verdade:

1. Em Configurações, "Uso de IA" (aba "Apps e ferramentas") vem desligada, com "Claude Code (terminal)" e "Codex" esmaecidos sob ela. Ligue: o robô aparece na pílula (também entre os itens da Prévia, "Uso de IA") e as duas opções sob ela acendem, ligadas. A linha de "Claude Code (terminal)" traz as instruções com o arquivo deste computador (`~/.local/share/ilha/claude-status.json`, ou sob o `XDG_DATA_HOME`) e a linha para pôr no script.
2. Codex: use o Codex numa sessão e espere a primeira resposta. A pílula passa a mostrar a porcentagem do limite mais apertado e quanto falta ("37% · 2h10", "12% · 3d 4h"), sem reiniciar a ilha e dentro de uns segundos da resposta. Confira o valor contra o `/status` do Codex. Se o Codex mantém o log em outra pasta, rode a ilha com `CODEX_HOME` apontando para ela (a ilha só lê `$CODEX_HOME/sessions` ou `~/.codex/sessions`).
3. Claude Code: clique no robô. Sob "Claude Code" o painel explica que só o terminal vale e traz o botão "Copiar a linha": clique (diz "✓ Copiada" por dois segundos) e confira com Ctrl+V que a linha é `printf '%s' "$input" > '<o arquivo>'`. Ponha essa linha no script da sua linha de status do Claude Code (`statusLine`, em `~/.claude/settings.json`; a ilha nunca mexe nesse arquivo), depois da linha que lê a entrada com `input=$(cat)`. Na próxima resposta do Claude Code, com um plano Pro ou Max, o painel mostra a sessão de 5 horas e a semana, e a pílula o valor. Sem Pro nem Max o arquivo é escrito mas sem limites: o painel diz que eles vêm "com um plano Pro ou Max, depois da primeira resposta numa sessão" e some o botão.
4. O arquivo do Claude Code só pode ser lido por você: `ls -l ~/.local/share/ilha/claude-status.json` deve mostrar `-rw-------`. Desligue "Claude Code (terminal)": o arquivo para de ser lido (e, num computador onde a opção nunca foi ligada, nem é criado).
5. As cores: o texto do valor é o do tema até 69%, amarelo de 70% a 89%, vermelho de 90% (no painel, o número e a barra; a barra abaixo de 70% usa a cor de destaque). Só se vê no uso real: não gaste os limites de propósito, só anote se por acaso vir.
6. O mouse parado sobre o item abre o painel (como no mod); o clique também. O painel tem 320 de largura, o robô e "Uso de IA" no alto, e por agente: o nome, há quanto tempo foi escrito ("Atualizado há 5 min", à direita), e para cada limite o nome, a porcentagem, a barra de 6 de altura e "Recomeça em 2h10 · 14:30" (com o dia da semana quando não é hoje). A cada minuto o "falta" diminui sozinho, com o painel aberto ou fechado, sem ler arquivo nenhum.
7. Se o app de desktop do Claude ou do Codex estiver instalado (um `claude-desktop.desktop`, `claude.desktop`, `codex.desktop`...), o ícone dele aparece antes do valor; sem o app, só o texto (como no mod). Se nenhum dos `.desktop` esperados bater com o seu pacote, anote o nome do arquivo para entrar na lista.
8. Desligue "Uso de IA": o item sai, um painel aberto fecha, e a ilha deixa de olhar os arquivos (`lsof -p $(pgrep -x ilha) | grep -E 'codex|claude'` não deve achar nada além da leitura em curso).

Para desfazer: desligue "Uso de IA"; só as chaves `islandAiUsage`, `islandAiClaude` e `islandAiCodex` do `ilharc` mudam. A ilha nunca escreve nas configurações do Claude Code nem do Codex: o único arquivo que ela cria é o `claude-status.json` da própria pasta de dados, que você pode apagar.

## 64. Seus comandos (issue 84)

Mod: `UserCommand` 52641, `CommandOpenJob` 52905, `CommandsPanel` 53063, o ícone e os botões 105868, a dica 110777, o soltar 117465-117636, as teclas 104381 e 118698. Os testes cobrem a lista (criar, editar, apagar, pôr na pílula, o que fica guardado e como), o que cada tipo abre pela porta `ProcessLauncher` (um falso: nada é aberto e nenhum comando roda), as teclas gravadas e as que colidem, o que vai à fonte de atalhos, o ícone de cada tipo, o soltar na pílula (eventos de arrastar do Qt mandados à janela) e o painel desenhado fora da tela. Só o que depende do Plasma real fica aqui. Use comandos inofensivos (`true`, uma pasta, um link); nada aqui escreve no Plasma, só nas chaves `islandCommands` (do `ilharc`) e `commands` (do `ilhalistasrc`).

1. Em Configurações, "Seus comandos" (aba "Apps e ferramentas") vem desligada, e agora não está esmaecida. Ligue: o ícone de linha de comando aparece na pílula (e entre os itens da Prévia), com a dica "Seus comandos". Desligue: o ícone e os botões saem, o painel fecha e as teclas dos comandos deixam de valer.
2. Clique no ícone: o painel abre com "+  Novo comando" e a contagem. Com o painel aberto e o formulário fechado, digite uma letra: o formulário abre já com ela no nome. Esc fecha o formulário; outro Esc fecha o painel.
3. Crie "Downloads", tipo "Abrir algo", "O que ele abre" `~/Downloads`: Enter guarda. A linha mostra o ícone de pasta do tema, o nome e `~/Downloads`. Tab e Shift+Tab passam entre nome, o que abre e argumentos; "Escolher..." abre o seletor de arquivos desenhado dentro do painel (não por baixo da ilha), e o arquivo escolhido vai ao campo (e ao nome, se estava vazio, sem a extensão).
4. Rode pelo botão de play da linha: o Dolphin abre a pasta, o botão vira um visto por 1,5 s e o painel continua aberto. Com `firefox` (ou outro programa do PATH) e argumentos, o programa abre com eles; um link `https://kde.org` abre no navegador padrão; um arquivo no app padrão dele; um `.desktop` como app. Com `programa-que-nao-existe`, aparece "Não deu para começar." em vermelho. Em `systemd-cgls --user`, o que abriu fica num `app-*.scope`, fora do `ilha.service` (issue 108): reinicie a ilha com o programa aberto e ele continua.
5. "Rodar uma linha de comando" (issue 109, mod 52942 e 40870-40950): a linha passa pelo shell, como o `cmd /c` do mod. `notify-send oi` roda sem janela (a notificação aparece); `echo oi | tr a-z A-Z && ls ~/Downloads > /dev/null` também (pipe, `&&` e `~` valem). Nada aparece se ela dá certo. Se falha (`ls /nao-existe` ou `false`), abre um Konsole com o que ela imprimiu ("ls: não foi possível acessar ..."), pede Enter para fechar, e o arquivo temporário (`$XDG_RUNTIME_DIR/ilha-comando.*`) some; uma linha que falha sem imprimir nada abre o terminal vazio, só com o aviso. Confira que o Konsole abre à frente e que `ls $XDG_RUNTIME_DIR/ilha-comando.*` não deixa arquivo depois de fechá-lo. Diferença: o mod espera a linha por 60 s e depois desiste de mostrar o que ela imprimiu; aqui o shell espera até ela acabar. Em `systemd-cgls --user`, a linha e o terminal ficam num `app-*.scope`, fora do `ilha.service`.
6. O botão de fixar da linha (e a chave "Botão na ilha" do formulário): o comando ganha um botão na pílula, depois do ícone dos comandos, com o ícone do que abre (o de linha de comando ou o de abrir, se não há) e o nome na dica. O clique roda o comando; a pílula cresce e encolhe junto, sem painel aberto. Ctrl + arrastar leva o grupo todo, como os outros itens.
7. As teclas: no formulário, "Gravar atalho" fica azul, "Pressione as teclas"; aperte `Ctrl+Alt+K`: ela fica no botão (e um x ao lado a tira). `Shift+K` sozinho avisa "use Meta, Ctrl ou Alt com uma tecla" e continua esperando; Esc sozinho desiste de esperar, mas `Ctrl+Esc` grava. Grava qualquer tecla que o mod grava (issue 109, 53375 e 104489): letras, números, F1 a F24, Espaço, Tab, Enter, Backspace, as setas, Home, End, Page Up e Down, Insert, Delete, Print Screen, Pause, a pontuação (`; = , - . / \ [ ] '` e a crase) e as do teclado numérico. Uma sem código no mod (as de volume e mídia) avisa "essa tecla não dá para usar" e continua esperando. Confira cada tipo no Plasma real (a tecla roda o comando e aparece em Configurações do Sistema → Atalhos): em especial `Meta+setas`, `Meta+Print Screen` e as do teclado numérico, que o Plasma pode registrar com outro nome ou não registrar; as com Shift valem pela tecla de baixo num teclado americano (`Ctrl+Shift+;` grava `;` com Shift), e em outro leiaute o Qt pode dizer outra tecla. A ilha vem antes dos comandos (mod 104513 e 52808): se a tecla de um comando passa a ser a de minimizar (ligada), o comando fica sem registro (a lista segue com ela) e volta quando a da ilha desliga. A checagem inversa (104678): uma tecla da ilha (`islandMinimizeShortcut`, `islandShortcut1`) igual à de um comando volta ao valor de antes, com o aviso "já usado por um dos seus comandos" (nada na interface grava essas teclas ainda; teste com `op islandMinimizeShortcut <número>`). Meta+L, Meta+N e Meta+A (se ligados), as teclas de minimizar e de deixar os cliques passarem (se ligadas) e as de outro comando avisam e não valem; o décimo sétimo comando com teclas também. Com o comando guardado, a tecla o roda de qualquer lugar, com o mouse onde estiver; ela aparece em Configurações do Sistema → Atalhos, como "Comando N da ilha" (o N é o lugar na lista dos que têm teclas, na ordem dela: ao apagar um, os de depois sobem). Uma tecla que outro programa já tem (a do Plasma): a ilha fica sem ela e um aviso diz de quem é; na gravação, o formulário diz "... também usa; a ilha fica sem elas".
8. Em cada linha, as teclas aparecem numa teclinha depois do nome, e a dica do botão na pílula leva o nome e, embaixo, as teclas. Editar (o lápis) muda no lugar, sem trocar a ordem; apagar (a lixeira) tira da lista, da pílula e das teclas.
9. Solte arquivos, pastas ou um link da web (arraste do Dolphin e de uma aba do navegador) sobre o ícone dos comandos ou o botão de um: a bolha "Solte para adicionar aos seus comandos" aparece; solto, cada um vira um comando com botão na pílula, com o nome do arquivo sem a extensão, o da pasta, ou o do site sem "www."; a bolha diz "Adicionado aos seus comandos: N" (no máximo 8 por vez). Um já listado só ganha o botão. Com a prateleira ligada (issue 71), sobre o resto da pílula ela toma os arquivos e a bolha é a dela; sobre o ícone dos comandos ou o botão de um, os comandos tomam (o desvio de 117541 que a issue 71 deixou). Um link a prateleira nunca toma: os comandos o tomam em qualquer ponto. Sobre o item das pastas, nenhum dos dois (abre o painel delas). Confira que o arrasto do Dolphin e o do navegador aceitam a ação de ligar (a seta no cursor), e que a bolha não faz a pílula sair de sob o mouse no meio do arrasto (nos testes a pílula se desloca quando a bolha aparece: o arrasto tem de seguir o item).
10. Várias ilhas: o mesmo arquivo guarda os comandos para todas; um criado numa aparece na outra (e o painel aberto na outra os lista). As teclas só são registradas pela ilha principal, uma vez, e enquanto qualquer ilha tiver "Seus comandos" ligado (mod 104590): com um perfil por tela, ligue a opção só no perfil de uma ilha que não é a principal e confira que as teclas valem; desligue nela, ou tire a tela, e elas saem.
11. Com muitos comandos: a roda rola devagar (mola de 0,3 s), a barra fina à direita enche enquanto rola e fica mais larga sob o mouse, o polegar se arrasta e o clique na trilha anda uma página; as pontas da lista esmaecem (no desenho por software dos testes ficam cortadas: confira no real).
12. O ícone de cada tipo (o do tema, achado ao ler a lista): um programa pelo nome (`firefox`, `kate`) tem o do tema de mesmo nome; um `.desktop` o `Icon` dele; uma pasta ou arquivo o do tipo MIME; um link `http(s)` o do navegador; uma linha de comando e o que não se acha ficam com o ícone do tipo.

Para desfazer: desligue "Seus comandos" e apague a linha `commands` do `ilhalistasrc` (ou os comandos, um a um); nada é gravado no Plasma além do que "Atalhos" do KGlobalAccel lembra das teclas (o componente `ilha`).

## 65. As atualizações (issues 85 e 110)

Os testes cobrem a fonte contra um PackageKit simulado (a lista de pacotes com a versão que sai e a que entra e o id completo de cada um, o erro, a desistência, a falta do serviço, o relógio e a frequência), o item e a conta no ponto vermelho, o painel (as caixas de marcar, ignorar, "Atualizar", "Atualizar marcados", os estados de cada linha, "Verificar a cada", a lista que só desenha o que se vê) e o motivo da opção esmaecida. **Nenhum teste e nenhum passo da ilha chamam o PackageKit de verdade**: os testes usam só o falso no barramento privado, e conferem que `UpdatePackages` não sai sem o clique e que, depois dele, sai uma vez com os pacotes certos. A ilha só chama métodos de leitura dele (`CreateTransaction`, `SetHints`, `GetUpdates` e `Resolve`) sozinha; `UpdatePackages` só sai do clique em "Atualizar", "Atualizar marcados" ou "Atualizar tudo" (issue 110, decisão do usuário: a ilha atualiza ela mesma, como o mod com o `winget`); nunca `RefreshCache` nem `InstallPackages`. As assinaturas e os valores dos enums foram conferidos contra os XMLs oficiais do PackageKit 1.4.1 (`/usr/share/dbus-1/interfaces/org.freedesktop.PackageKit*.xml`) e `pk-enum.h`, mas **nenhuma transação de verdade foi aberta**: do passo 10 em diante **atualizar muda o sistema de verdade** (instala pacotes, pede a senha do administrador), e o que segue precisa de um Plasma com o PackageKit (o pacote `packagekit`, que o Discover usa) e do Discover.

1. Sem o PackageKit (`busctl --system list | grep -i packagekit` vazio e `ls /usr/share/dbus-1/system-services | grep -i packagekit` vazio): em Configurações, "Atualizações (winget e Windows Update)" (aba "Apps e ferramentas") fica esmaecida com "O PackageKit não está rodando". Instale o PackageKit e reinicie a ilha: a opção acende. (No Arch, o `packagekit` e o `discover` vêm de pacotes à parte.)
2. Ligue "Atualizações (winget e Windows Update)": o ícone de atualizações aparece na pílula (também entre os itens da Prévia, "Atualizações", e como quadrado da Central de controle). Cerca de 20 segundos depois a ilha pergunta ao PackageKit o que espera; com alguma, um ponto vermelho cresce com quique no canto do ícone, com a conta (de 1 a 9; "9+" de dez em diante). Confira a conta contra o que o Discover diz em "Atualizações" (a ilha lê a lista que o PackageKit já tem: ela nunca atualiza o cache, então uma atualização recém-publicada só entra depois que o Discover ou o `pkcon refresh` atualizarem o cache). Sem nenhuma, nada de ponto.
3. Clique no ícone (ou deixe o mouse parado nele): o painel de 440 de largura abre com o ícone, "Atualizações" e à direita o botão de olhar de novo. Enquanto procura, o título diz "· verificando…" com os pontos andando, e o botão fica apagado. Cada pacote tem o nome, "versão → nova" embaixo e, à direita, o olho e "Atualizar". Com mais de um, cada linha tem uma caixa de marcar à esquerda (a caixa ou o nome marcam) e o título dos pacotes tem "Atualizar tudo", que vira "Atualizar marcados (N)" com alguma marcada. Confira uma versão contra `pacman -Qu` (ou o `apt list --upgradable` ou o `dnf check-update` da sua distribuição).
4. Se o PackageKit não abre a transação (pare o serviço de forma que o barramento não o ative, ou use uma máquina sem ele com o Discover instalado), "Atualizar" cai no que a issue 85 fazia: abre o Discover na página de atualizações (`plasma-discover --mode Update`) e a linha vira "No Discover" (apagada); abrir o painel de novo olha outra vez. Com o PackageKit, ele é quem atualiza: veja os passos 10 a 14.
5. O olho ignora o pacote: ele vai para o fim da lista, sob "Ignorados (não contam)", apagado, e a conta do ponto diminui na hora; o olho riscado vira olho aberto e o mostra de novo. Reinicie a ilha: as ignoradas continuam (chave `updatesIgnored` do `ilharc`, no máximo 64).
6. "Abrir o Discover", no fim da lista, abre o Discover e fecha o painel. Com tudo em dia, a lista diz "Tudo atualizado" e o botão do fim continua lá. Se o PackageKit responde com erro, a lista diz "O PackageKit não conseguiu listar" e traz o botão "Ver no Discover"; sem o serviço, "O PackageKit não está rodando".
7. "Verificar a cada" (1, 3, 6, 12 e 24 h, a escolhida com contorno) vale para todas as ilhas e fica guardada (`updatesCheckEvery`). Escolha 1 h: a ilha olha na hora se a última olhada tem mais de uma hora, senão espera o que falta. O painel aberto depois de mais de meia hora olha de novo ao abrir.
8. Muitos pacotes (uma máquina sem atualizar há meses chega a centenas): a lista rola com a roda e pela barra fina à direita, sem engasgar, e a altura do painel não passa do que a tela deixa. A dica do item, com o mouse parado, é só "Atualizações" (o mod não põe a conta nela).
9. Desligue "Atualizações (winget e Windows Update)": o item sai, um painel aberto fecha e a ilha deixa de olhar o PackageKit (`busctl --system monitor org.freedesktop.PackageKit` não deve mostrar nada vindo da ilha).
10. **Atenção: este passo atualiza pacotes de verdade.** Com duas ou mais esperando, marque duas caixas (a caixa fica com o destaque e o visto; o botão do título vira "Atualizar marcados (2)"; marcar não faz a lista entrar de novo) e clique nele. Confira, com `busctl --system monitor org.freedesktop.PackageKit` aberto antes, que **só então** aparece `UpdatePackages` (e nunca antes do clique, nem ao abrir o painel, nem com a ilha parada), com as flags `2` (só confiáveis; `1 << PK_TRANSACTION_FLAG_ENUM_ONLY_TRUSTED`) e só os ids das marcadas (`nome;versão;arquitetura;dados`). O polkit abre a janela da senha como no Discover (a ilha mandou `SetHints` com `interactive=true`; se a janela não abrir, a transação falha com `NOT_AUTHORIZED` e a linha diz isso).
11. Enquanto a transação anda, as linhas pedidas mostram "Baixando 37%", "Instalando 80%" ou "Atualizando…" (o `Status` 8 é baixar; 9, 10 e 16 são instalar; o `Percentage` 101 é "não sei" e mostra só a palavra), apagadas, sem caixa; as outras seguem com "Atualizar" e um clique nelas no meio não faz nada (uma transação só). Confira o andamento contra o `Percentage` e o `Status` (`busctl --system get-property org.freedesktop.PackageKit <caminho da transação> org.freedesktop.PackageKit.Transaction Percentage`). A linha leva o andamento da transação inteira, não o de cada pacote (o `ItemProgress` não é lido).
12. Acabou bem: a linha diz "Atualizado" (apagada) e o painel aberto de novo olha a lista outra vez; quem sumiu, sumiu, e quem ainda aparece com a mesma versão diz "Feche para concluir" (o estado 5 do mod: um app que termina de atualizar quando fecha; no Plasma, também o que pede reinício). Confira com `pacman -Qu`.
13. Falhou: negue a senha (cancele a janela do polkit) e feche a janela: a linha diz o que o PackageKit disse (`ErrorCode`) e o botão vira "Tentar de novo"; **nada tenta sozinho**, e o clique faz uma transação nova. Confira o que o PackageKit manda ao cancelar (o `UpdatePackages` pode devolver erro, ou a transação acabar com `ErrorCode` e `Finished` falho) e se a linha diz algo que a pessoa entende; relate o texto cru.
14. Várias ilhas ou o painel fechado no meio: a transação continua (a fonte é uma só) e a linha mostra o estado ao reabrir. Matar o `packagekitd` no meio (`systemctl stop packagekit`, só nesta máquina de teste): a linha vira falha, sem esperar para sempre. O que a conferência com o PackageKit real precisa dizer: (a) as flags `2` bastam e `UpdatePackages` aceita os ids de `GetUpdates` como vêm; (b) `Percentage` e `Status` chegam por `PropertiesChanged` na transação (e `interactive=true` basta para o polkit); (c) a chamada `UpdatePackages` pode demorar a responder enquanto a senha é digitada (a ilha espera até 10 minutos); (d) o `Finished` traz `exit` 1 no sucesso; (e) o que o backend `alpm` faz com um pacote do `core` (o `linux`) e com um `pacman -Qu` que pede a base atualizada (`RefreshCache` nunca é chamado, então pode negar).

Diferenças do mod: o mod atualiza no terminal (`winget upgrade`, um depois do outro, e o terminal fica aberto mostrando como foi); aqui é uma transação do PackageKit com a senha do polkit, uma de cada vez, e a linha mostra o andamento no lugar de "No terminal" (estado 4); "Atualizado" e "Tentar de novo" são novos (no mod o terminal diz); "Feche para concluir" é o estado 5. O mod deixa clicar de novo numa linha "No terminal" (abre outro terminal); aqui ela espera acabar.

Para desfazer: desligue a opção; só `islandUpdates`, `updatesIgnored` e `updatesCheckEvery` do `ilharc` mudam. O que o passo 10 instalou se desfaz só pelo gerenciador de pacotes (a ilha não guarda nada disso).

## 66. O balão do que foi copiado (issue 88)

Os testes cobrem o texto do balão (uma linha, sem sequências de espaços, até 32 caracteres e as reticências; o arquivo; os arquivos; a imagem; o conteúdo escondido), o tempo (1,6 s), a repetição em menos de 1 s, a ilha afastada, o entalhe do sino, a opção desligada de saída e esmaecida sem o Klipper, contra um Klipper simulado no barramento privado, com textos inventados. **Nenhum teste e nenhum passo da ilha lê o histórico do Klipper nem a área de transferência da sessão fora de uma cópia nova**, e o que foi copiado não é guardado em disco nem em log. A ilha só chama `getClipboardContents` (ler o item de cima) depois do sinal `clipboardHistoryUpdated`, e só com a opção ligada. O que segue só se vê no Plasma com o Klipper (que roda dentro do plasmashell); **o formato do texto de uma imagem e de arquivos que o Klipper devolve foi lembrado do código dele, não conferido na sessão real** (a introspecção mostrou só os nomes: `getClipboardContents` devolve `s`, e o sinal `clipboardHistoryUpdated` não leva argumentos).

1. Sem o Klipper (por exemplo `busctl --user list | grep klipper` vazio, com o item da bandeja "Área de transferência" desligado em Configurações do Sistema → Informações da bandeja): em Configurações, "Mostrar o que foi copiado (um balão sob a pílula)" (aba "Notificações") fica esmaecida com "O Klipper não está rodando; sem ele a ilha não vê o que foi copiado". Com o Klipper de volta, a opção acende (sem reiniciar a ilha).
2. Opção desligada (como o mod, desligada de saída): copie um texto qualquer em outro app (Ctrl+C): nada aparece, e `busctl --user monitor org.kde.klipper` não mostra nenhuma chamada da ilha.
3. Ligue a opção e copie, em outro app, um texto: sob a pílula (do entalhe do sino, com entalhes) um balão com "Copiado: " e o começo do texto, em uma linha, que some em 1,6 s com a mola de sempre (a mesma bolha do Caps Lock e do brilho). No monitor, a ilha chama só `getClipboardContents`, uma vez por cópia. Um texto de mais de 32 caracteres termina em "…"; quebras de linha e espaços em fila viram um espaço só.
4. Copie o mesmo texto duas vezes em menos de 1 s (Ctrl+C, Ctrl+C): um balão só. Depois de 1 s, outro. Um texto de espaços e quebras de linha: só "Copiado".
5. Em Configurações → Avisos, desligue "mostrar o conteúdo" das notificações (`notificationContent`): o balão diz só "Copiado". Copiar um arquivo no Dolphin com o conteúdo escondido não mostra balão nenhum (como o mod, 111705); com ele à mostra, "Copiado: nome.ext".
6. Copie dois ou mais arquivos no Dolphin (Ctrl+C): "Copiado: N arquivos". Confira o que o Klipper põe de texto para arquivos (o histórico do Klipper mostra as URLs `file://`); se o balão mostrar o texto em vez do arquivo, o formato é outro e o reconhecimento em `IslandModel::copiedBubbleText` precisa mudar.
7. Copie uma imagem (uma captura do Spectacle, "Copiar para a área de transferência", ou botão direito → copiar imagem num navegador): "Imagem copiada". Se aparecer "Copiado: 1920x1080x32 ..." o Klipper escreve o texto da imagem de outro jeito: ajuste o reconhecimento. Diferença do mod: o balão não mostra a própria imagem (o mod também só escreve "Imagem copiada") e não cala a captura do Recorte (o Spectacle não tem o aviso próprio que o Recorte tem; ele já avisa por notificação, e o balão vem junto).
8. Uma senha copiada de um gerenciador (KeePassXC, Bitwarden, que marcam a cópia como secreta): o Klipper não a põe no histórico e não avisa; confira que a ilha não mostra balão (mod: `ExcludeClipboardContentFromMonitorProcessing`, 111694). Se mostrar, é o Klipper avisando mesmo assim: relate.
9. Limpar o histórico do Klipper (item da bandeja → "Limpar histórico") não deve mostrar balão (um texto vazio não é uma cópia).
10. Várias telas: cada ilha mostra o seu balão (no mod, cada janela tem o seu ouvinte). Ilha afastada (janela em tela cheia, Barra escondida): nenhum balão.
11. Com o Klipper configurado para "Ignorar a seleção" ligado (o padrão), selecionar texto com o mouse não faz balão (só Ctrl+C); desligado, cada seleção faz um (o Klipper trata a seleção como cópia).
12. Desligue a opção: a ilha deixa de ler o Klipper (o monitor não mostra mais chamadas dela).

Diferenças do mod: o mod relê a área de transferência até 5 vezes (100 ms) se ela está ocupada; aqui o Klipper já entrega o texto pronto, então não há o que repetir. O mod ignora o que pede para não ser vigiado (111694) lendo um formato da área de transferência; aqui isso é com o Klipper, que não põe essas cópias no histórico. O reconhecimento de arquivos e de imagem é pelo texto que o Klipper devolve, não pelo formato.

Para desfazer: desligue a opção; só `islandClipboard` do `ilharc` muda. A ilha nunca escreve no Klipper nem na área de transferência por causa dela.

## 61. Uso do processador, da memória e da rede (issue 81)

Os testes cobrem as fontes contra um `/proc` e um `/sys` de mentira em pasta temporária (os tempos do `/proc/stat`, o `/proc/meminfo`, o `/proc/cpuinfo` e o cpufreq, a placa AMD pelos `mem_info_vram_*`, a rede pelo `/proc/net/dev` só nas placas de verdade que estão de pé), o modelo (o valor que conta até o novo em 0,8 s, os gráficos que andam um passo em 0,45 s, o que se mede e quando, as abas, os números, a memória de vídeo que esmaece) e a pílula e o painel desenhados. Nenhum teste lê o `/proc` nem o `/sys` do computador. Só o Plasma de verdade diz se os números batem; use o Monitor do Sistema aberto ao lado, e só leia: nada aqui mexe em arquivos do sistema.

1. Aba "Apps e ferramentas": "Uso do processador (CPU)", "Uso da memória (RAM)", "Memória de vídeo em uso (VRAM)" e "Velocidade da rede (envio e recebimento)" estão desligadas. As três primeiras e a da rede não esmaecem; a de VRAM esmaece só sem uma placa AMD e sem a NVML da NVIDIA, com "Só há leitura da memória de vídeo em placas AMD e NVIDIA (esta com a NVML instalada); a Intel integrada não tem memória de vídeo própria" (confira com `ls /sys/class/drm/card*/device/mem_info_vram_total` e `ls /usr/lib/libnvidia-ml.so.1`).
2. Ligue CPU e RAM: dois espaços entram na pílula, o nome pequeno e esmaecido (com um ícone) sobre o valor ("CPU 23%", "RAM 61%"). O primeiro valor chega meio segundo depois de ligar; depois se atualiza a cada 2 s. Compare com o Monitor do Sistema na mesma hora: a CPU bate com o uso total de todos os núcleos; a RAM é o total menos o disponível (`MemAvailable`), como o "Memória em uso" do `free`. Um valor novo não pula: conta até ele em 0,8 s. Com as animações em "Parciais" ou "Nenhuma", salta de uma vez.
3. Faça uma carga alta (compile algo, ou `yes > /dev/null` por uns segundos e pare com Ctrl+C): a CPU sobe e, com o painel aberto, o gráfico acompanha. Se faltar o cpufreq, a frequência sai do `/proc/cpuinfo`; "Frequência base" fica "–" sem `base_frequency` nem `acpi_cppc/nominal_freq` (diferença do mod, que lê a frequência nominal do Windows).
4. Ligue VRAM (só com placa AMD): um terceiro espaço, em megabytes ("850M") ou gigabytes ("1.6G"). Compare com `cat /sys/class/drm/card*/device/mem_info_vram_used` (bytes). Abra um jogo ou o `glxgears`: sobe. Sem a opção, a ilha não lê a placa (o painel aberto na aba VRAM a lê enquanto aberto). Com uma placa NVIDIA e o driver proprietário (`libnvidia-ml.so.1`), o mesmo vale pela NVML: compare com `nvidia-smi --query-gpu=memory.used,memory.total,utilization.gpu,temperature.gpu --format=csv` (em MiB: a ilha mostra o `memory.used`; a energia é o uso sobre o limite). Com uma AMD e uma NVIDIA (notebook), vale a placa com mais memória em uso, como no mod. Com só uma Intel integrada a opção fica esmaecida (diferença do mod: o Windows dá a memória dedicada e a compartilhada da integrada, e o Linux não tem leitura pública delas na Intel; numa APU AMD vale o `mem_info_vram_*`, que é a reserva da BIOS).
5. Clique em um dos espaços: o painel abre na aba dele (CPU, RAM ou VRAM), com quatro abas no topo (CPU, RAM, VRAM, Rede), o título (o nome da placa na VRAM; "GPU" se o driver não diz), um gráfico das últimas 60 medidas e os números em retângulos de duas colunas. Com o painel aberto, a medida passa a ser a cada segundo, os gráficos andam um passo (em 0,45 s) a cada nova, e a primeira vem na hora. Clique em outro espaço com o painel aberto: troca a aba sem fechar; no mesmo: fecha. O mouse parado num espaço também abre o painel. Feche: a ilha para de medir o que só o painel pedia.
6. Os números de cada aba, conferidos contra o Monitor do Sistema: CPU (uso, frequência, núcleos / threads, frequência base); RAM (em uso, total, em cache = `Cached` + `Buffers`, disponível, "Confirmada" = `Committed_AS` / `CommitLimit` do `/proc/meminfo`, utilização); VRAM (uso da placa por `gpu_busy_percent`, memória, temperatura, energia em % do limite, ventoinha, memória compartilhada = GTT; a temperatura, a energia e a ventoinha só aparecem se o driver as dá, e a temperatura ganha um segundo gráfico).
7. Ligue a velocidade da rede: um espaço de duas linhas, "↑ 12K" esmaecido sobre "↓ 3.4M". A primeira medida vem 1 s depois; a largura não muda enquanto os números mudam. A dica diz "Velocidade da rede (envio e recebimento)". Baixe um arquivo grande: o recebido sobe; compare com o gráfico de rede do Monitor do Sistema (a ilha soma só as placas de verdade que estão de pé, sem o `lo`, pontes, `docker0` nem túneis: o tráfego de uma VPN passa pela placa de verdade e conta nela). Clique: o painel abre na aba "Rede", com dois gráficos (recebendo em azul, enviando em laranja, cada um até o seu pico, nunca menos de 64 KB/s) e os picos do último minuto; o botão "Monitor do Sistema" abre o `plasma-systemmonitor`.
8. Desligue o cabo e ligue de novo (ou troque de Wi-Fi): a medida seguinte só conta, sem um pico falso.
9. Na Central de controle, editar, adicione "Uso de CPU, RAM e VRAM": o botão abre o painel na aba da CPU, mesmo sem nenhum dos itens na pílula (o painel mede sozinho enquanto está aberto).
10. Os três números para o app em foco (mod 105700): com CPU, RAM e VRAM desligadas, adicione um app (ex.: o Dolphin) em "Posição e ícones por app": o app nasce com o grupo do uso escondido (como o mod, que esconde no app o que está desligado para todos) e nada aparece. Na linha do app, ligue o interruptor "Uso do sistema" (mod 90364, AppItemChip). Com o Dolphin em foco, a ilha mostra os três espaços (CPU, RAM, VRAM) e mede a placa; com outro app, o grupo some. Ligue "Uso da memória (RAM)": com o Dolphin só a RAM aparece. Apague o interruptor "Uso do sistema" do Dolphin com a RAM ligada: o uso some só com ele em foco. Os outros grupos seguem o lugar próprio do app do mesmo jeito (roteiro da aba Posição, passos 10 e 11); isso vale também nas listas dos estilos Fixo e Barra, e para os botões da Central na pílula, o relógio e a mídia.
11. Prévia da aba Pílula: "Uso de CPU, RAM e VRAM" (sem clique que esconda, porque são três opções, como no mod) e "Velocidade da rede" aparecem entre os itens, e arrastá-los muda o lugar. Com a ilha em pé na lateral, o texto fica na vertical como os outros.
12. Desligue as quatro opções com o painel fechado: a ilha para de ler. Para conferir sem `sudo`, inicie a ilha de dentro do `strace` (`strace -f -e trace=openat -o /tmp/ilha.strace ilha`, que a torna filha dele) e conte `grep -c "/proc/stat" /tmp/ilha.strace` duas vezes com alguns segundos entre elas: com tudo desligado o número não cresce; ligando a CPU, passa a crescer a cada 2 s (a cada segundo com o painel aberto).

Para desfazer: desligue as opções; nada é gravado fora do `ilharc` (as chaves `usageCpu`, `usageRam`, `usageVram` e `islandNetSpeed`).

## 67. O mosaico do KWin no lugar do komorebi (issue 86)

Os testes cobrem o script contra um `workspace` e blocos de mentira no motor de JavaScript do Qt (o relato do mosaico, cada layout montado e lido de volta, ligar e desligar, o monocle, os pedidos que falham), a fonte (o relato vira o estado de cada monitor, os pedidos vão ao script na ordem, o Meta+T chega ao `kglobalaccel` simulado, o foco que segue o mouse escreve num `kwinrc` de teste), o modelo (as bolinhas, o nome e o ícone, o menu, os botões da seção, as cinco opções) e a pílula, o menu e a seção desenhados. **Nenhum teste e nenhum passo da ilha carrega script no KWin real, muda o layout, move janela ou chama um atalho da sessão fora do que está escrito aqui.** O que só o Plasma diz são os nomes da API de scripts do KWin, que foram lidos nos textos da instalação (`libkwin.so.6.8.3`: o aviso "workspace.tilingForScreen() is deprecated: use workspace.rootTile() instead", as propriedades `tiles`, `layoutDirection`, `padding` e os métodos `split`, `remove`, `resizeByPixels`) e não conferidos numa sessão.

Os passos 1 e 2 só leem. Os passos de 3 em diante **mexem nos blocos do seu mosaico e, no 11, na política de foco**: antes, anote o que você tem (abra o editor com Meta+T e tire uma foto da tela; `kreadconfig6 --file kwinrc --group Windows --key FocusPolicy`). Janelas não são movidas por nada aqui: a ilha só monta e desmonta os blocos, como o editor do KWin.

1. Os nomes da API, sem mudar nada. Abra o Console de depuração do KWin (`Alt+F2`, "KWin Debug Console", aba "Console") e rode, um por vez: `print(typeof workspace.rootTile, typeof workspace.tilingForScreen, typeof workspace.currentDesktopForScreen, workspace.desktops.length)`; `var r = workspace.rootTile(workspace.screens[0]); print(r.tiles.length, r.layoutDirection)`; `print(r.split, r.remove)`. Se `rootTile` for `undefined`, o script cai em `tilingForScreen(tela).rootTile` (Plasma antes do 6.8). Se `layoutDirection` de um mosaico de colunas não for `1` (e `2` de linhas), os números `HORIZONTAL` e `VERTICAL` de `main.js` estão trocados e todo layout aparece como "Personalizado". Se `workspace.desktops` não existir, o relato sai sem o mosaico e as cinco opções ficam esmaecidas. Se `currentDesktopForScreen` existir (o nome está na instalação, no aviso "Invalid output passed to currentDesktopForScreen"; não se sabe se os scripts o veem), cada monitor mostra a sua área; se não, todos mostram a mesma, e a bolinha troca a de todos (a ilha troca pelo D-Bus a área "atual", que é a global).
2. O atalho. Sem chamar nada: `qdbus6 org.kde.kglobalaccel /component/kwin org.kde.kglobalaccel.Component.shortcutNames | grep -i tile` deve mostrar `Edit Tiles` (o Meta+T, que a ilha invoca por `invokeShortcut`; ela nunca registra atalho no lugar do KWin) (na máquina de quem escreveu isto, o `kglobalshortcutsrc` tem `Edit Tiles=Meta+T`, e o texto "Toggle Tiles Editor" está no `kwin_wayland`). Se o nome for outro, ajuste `KWinWindowState::openTileEditor`.
3. Configurações → aba "Central de controle", seção das ações: as cinco opções do komorebi não estão mais esmaecidas e dizem KWin: "Mosaico do KWin (iniciar, parar, recarregar)", "KWin: com o atalho do mosaico (Meta+T)", "KWin: com o foco que segue o mouse", "KWin: o layout na pílula (um menu troca)" e "KWin: esconder as áreas de trabalho sem janelas" (esta, esmaecida enquanto a anterior está desligada, com o nome dela no motivo). Nada cita o komorebi.
4. Ligue "KWin: o layout na pílula". Entra um item antes do app em foco (o grupo 42 vem antes do 43 na ordem do mod, depois do botão do mosaico): as bolinhas das áreas de trabalho (a mostrada acesa, as com janelas neste monitor fracas, as vazias de fora, porque "esconder as sem janelas" vem ligada) e o ícone do layout com o nome. Compare com o Meta+T (editor de blocos): sem blocos, o nome é "Flutuante"; com blocos, "Colunas", "Linhas", "Grade", "BSP", "Pilhas", ou "Personalizado" se os blocos que você fez não são de nenhum layout. Mude de área de trabalho (Ctrl+F1..): o nome é o da área mostrada, e as bolinhas seguem. Com dois monitores, cada ilha mostra o do seu.
5. A dica do layout diz "KWin · Colunas" (ou o que for); a de cada bolinha, "KWin · " e o nome da área (ou "Área de trabalho 2" se ela não tem nome). Clique numa bolinha que não é a mostrada: o KWin vai para essa área (pela mesma fonte do painel das áreas de trabalho). Clique na mostrada: nada. Desligue "esconder as sem janelas": as vazias aparecem como anéis.
6. Clique no layout (ou deixe o mouse parado nele): abre o menu com as linhas do mod: os nove layouts, uma linha, "Tiling", "Monocle" e "Pausado". A "Rolagem" e o "Pausado" estão esmaecidos e dizem por que ("Sem equivalente no KWin..."): o KWin não rola os blocos nem tem pausa. A marca está no layout mostrado e no "Tiling" quando há blocos.
7. Escolha "Colunas": o menu fecha e, na tela deste monitor, na área mostrada, os blocos viram três colunas (confira no Meta+T). Repita com cada layout e confira o formato com o ícone ao lado de cada linha: grade 2×2; BSP (uma coluna à esquerda, à direita uma linha em cima e embaixo dela duas colunas); pilha vertical (principal à esquerda, duas à direita); pilha horizontal (principal em cima, duas embaixo); ultrawide (uma coluna estreita, a principal no meio, e à direita duas em linhas); principal à direita (duas à esquerda, a principal à direita). **Confira dois pontos que só o KWin real diz**: o `split` do bloco do KWin põe um irmão quando o pai já tem a mesma direção (é o que monta a terceira coluna), e os blocos novos ficam com tamanhos iguais; se uma coluna sair maior que as outras, o KWin não igualou e falta o passo de `resizeByPixels`. Também confira que a pílula muda sozinha depois de escolher um layout (o script ouve `childTilesChanged`, o nome que a instalação tem para o sinal dos blocos, e pede um relato ao fim de cada pedido). Troque de um layout para outro: os blocos de antes saem sem sobrar nenhum. O nome na pílula muda: o de antes sobe e some enquanto o novo sobe de baixo, e a largura do item cresce ou encolhe com uma mola (com as animações "Parciais" ou "Nenhuma", na hora).
8. "Tiling": com blocos, desliga (tira todos; o nome vira "Flutuante" e a marca sai); de novo, liga com o último layout que havia (ou "Colunas" se a ilha nunca montou um). Os blocos que você desenhou no editor viram "Personalizado" e voltam na forma que tinham (as divisões, sem os tamanhos de cada bloco).
9. "Monocle": a janela em foco deste monitor maximiza (o nome vira "Monocle"); de novo, ela volta. Sem janela em foco no monitor, vale a primeira dele. Se a janela é desmaximizada por fora, o nome volta sozinho.
10. Em Configurações, ligue "Mosaico do KWin (iniciar, parar, recarregar)": um botão entra na pílula (o ícone do komorebi). O clique abre uma seção sozinha com três botões (iniciar, parar, recarregar) e, embaixo, "Mosaico do KWin  ·  Parado" ou só "Mosaico do KWin". Com todos os monitores sem blocos só "iniciar" serve: ele monta Colunas (ou o último layout) em cada monitor; "parar" tira os blocos de todos; "recarregar" para e inicia (fica "Executando…" por uns 3 s). O mesmo botão está na Central, no modo Editar: "Mosaico do KWin" (a seção) e "Layout do mosaico" (o botão que abre o menu).
11. Com "KWin: com o foco que segue o mouse" ligada, "iniciar" muda `FocusPolicy` do `kwinrc` para 1 e pede ao KWin que releia (`reconfigure`); o foco passa a seguir o mouse sem clique. "Parar" volta ao que havia antes (a ilha só desfaz o que ela mesma mudou; se já era 1, não toca). O valor de antes fica no arquivo de estado da ilha (`~/.config/ilhaestadorc`, grupo `Mosaico`, chave `FocusPolicyBefore`), nunca no `kwinrc`: confira que o `kwinrc` não ganha chave nenhuma além do `FocusPolicy`. Confira com `kreadconfig6 --file kwinrc --group Windows --key FocusPolicy` antes, depois de iniciar e depois de parar. Com "KWin: com o atalho do mosaico (Meta+T)" ligada, "iniciar" também abre o editor de blocos do KWin (como o Meta+T); feche-o com o Esc.
12. Sem o script (por exemplo com a ilha rodando e o KWin reiniciado): o item some e "KWin: o layout na pílula" fica esmaecida com "O mosaico do KWin não está disponível"; a seção diz o mesmo e os botões ficam esmaecidos. Com o script de volta, tudo volta.
13. Pelo `journalctl --user -b | grep -i ilha-janelas` não deve haver erro de script; se houver ("ReferenceError", "is not a function"), é o nome da API do passo 1.
14. A política de foco sobrevive a um reinício (issue 114). Com o foco que segue o mouse ligado pelo "iniciar" (o `FocusPolicy` está em 1 e o `ilhaestadorc` guarda o de antes), encerre a ilha de forma normal (o menu dela, ou `SIGTERM`): o `FocusPolicy` volta ao de antes e o `FocusPolicyBefore` some do `ilhaestadorc`. Repita e encerre com `SIGKILL` (a ilha cai): o `FocusPolicy` continua 1 e o `FocusPolicyBefore` continua no estado; abra a ilha de novo: com a opção "KWin: com o foco que segue o mouse" desligada, ou com o mosaico parado, o valor volta sozinho na primeira vez que o script informa (confira com `kreadconfig6`). Com a opção ligada e o mosaico em marcha, nada muda. Desligar a opção nas Configurações com o mosaico em marcha também devolve o valor.
15. O layout e o monocle sobrevivem ao recarregamento do script (issue 114). Monte um layout (ex.: Grade), desligue o "Tiling" (os blocos saem) e ative o "Monocle" numa janela. Faça o script recarregar sem reiniciar a ilha (a ilha o recarrega ao mudar a área livre, por exemplo ao mover ou criar um painel do Plasma). Confira que o nome na pílula continua "Monocle" e que ligar o "Tiling" de novo põe a Grade (e não Colunas). **Confira também** que `internalId` da janela é o mesmo depois do recarregamento (é por ele que o monocle é reconhecido); se mudar, o monocle é esquecido (a janela continua maximizada, só a ilha deixa de saber que é um monocle).
16. Os botões da seção do mosaico (iniciar, parar, recarregar) acendem com a mola do mod (`Hover`, 30896; o fundo vai de 6% a 16% do texto): passe o mouse sobre um que serve e tire; o brilho sobe e desce sem salto, em cerca de 0,2 s. Um botão esmaecido (que não serve) não acende. Com as animações em "Parciais" ou "Nenhuma", muda na hora.

Diferenças do mod, que o KWin não permite igual: o KWin não tem layouts com nome (o nome é o da forma dos blocos; os que não são de nenhum layout são "Personalizado"), nem rolagem, nem pausa (as duas linhas ficam no menu, esmaecidas, com o motivo), nem iniciar e parar de verdade (iniciar monta blocos, parar os tira, e os de um layout voltam na forma que tinham); o mosaico é por área de trabalho e por monitor, e a pílula mostra o da área mostrada; as janelas não são arrumadas sozinhas (quem põe a janela num bloco é o usuário, como sempre no KWin); a seção não mostra a versão do komorebi (o KWin não a dá), nem "Falhou (veja o terminal)" (os pedidos ao script não têm terminal); o whkd vira o Meta+T (o editor de blocos) e o masir, a política de foco do KWin; os botões da seção acendem sob o mouse sem a mola do mod (como os quadrados da Central). A ilha só ouve o relato do script (sem polling); o limite de áreas mostradas é o do KWin (20), não o 9 do komorebi.

Para desfazer: desligue as opções; só `islandKomorebiLayout`, `islandKomorebiHideEmpty`, `pillKomorebi`, `komorebiWhkd` e `komorebiMasir` do `ilharc` mudam. Os blocos montados são do KWin: o Meta+T os edita ou apaga; `FocusPolicy` volta pelo "parar" ou pelas Configurações do Sistema → Comportamento das janelas → Política de foco.

## 69. O botão de energia (issues 87 e 116)

**CUIDADO: cada passo abaixo suspende, hiberna, reinicia, desliga o computador ou encerra a sessão de verdade.** Faça só quando quiser, com o trabalho salvo e os apps fechados; pule o que não quiser testar. Os testes automáticos nunca chamam o login1, o bloqueio nem o encerramento da sessão: usam serviços simulados num barramento privado e conferem o pedido (`Suspend`, `Hibernate`, `Reboot` e `PowerOff` com `interactive` verdadeiro; `Lock`; `logout`), e que nada vai sem a confirmação quando ela vale. O que só se vê no Plasma real:

1. Aba "Sistema": "Botão de desligar (suspender, reiniciar, desligar)" vem desligado; ligue-o. Entra na pílula um ícone de desligar, com a dica "Botão de desligar", e as sete opções filhas (Suspender, Hibernar, Reiniciar, Desligar, Bloquear, Sair e "Perguntar antes de reiniciar, desligar ou sair") deixam de ficar esmaecidas, todas ligadas. Desligue a mãe: o ícone sai e as filhas esmaecem de novo.
2. Clique no ícone: o menu de 236 de largura abre sob ele com seis linhas (ícone e nome), um traço entre Desligar e Bloquear, e a linha sob o mouse acende. Desligue "Hibernar" e "Sair": as linhas somem; desligue as de cima: o traço some junto. Com o mouse parado sobre o ícone o menu abre sozinho (se "abrir com o mouse" estiver ligado).
3. O que o sistema não faz fica esmaecido, sem clique: sem swap (ou sem `resume=`), "Hibernar" fica esmaecida (o mod esconde esta linha; aqui ela fica à vista, esmaecida). Confira o que o sistema diz com uma consulta (ela só pergunta, não age): `busctl --system call org.freedesktop.login1 /org/freedesktop/login1 org.freedesktop.login1.Manager CanHibernate` (e `CanSuspend`, `CanReboot`, `CanPowerOff`); "yes" e "challenge" deixam, "no" e "na" esmaecem a linha. Na aba "Sistema" das Configurações, a opção da ação que o sistema não faz também esmaece, com o motivo ("O sistema não deixa hibernar..."); sem nenhuma ação possível, a opção do botão esmaece também. O mesmo vale para as outras três do login1 se o polkit negar ("no"); "Bloquear" e "Sair" esmaecem se o Plasma não tiver o bloqueio de tela ou o `plasma-shutdown`.
4. **Bloquear** (seguro): clique: o menu fecha e, uns 0,4 s depois, a tela de bloqueio do Plasma aparece. Desbloqueie.
5. **Suspender**: clique: o menu fecha e o computador suspende (o polkit pode pedir a senha se o usuário não tiver permissão). Ao acordar, a ilha segue como estava. Em máquinas que só têm Modern Standby (S0ix), o login1 diz o que existe: o mod, nesse caso, apaga a tela; aqui a linha só fica esmaecida se o sistema disser que não suspende.
6. **Hibernar**: igual, onde há swap e `resume=`.
7. **Reiniciar**: clique na linha: ela NÃO reinicia; abre sob ela a pergunta "Reiniciar agora?", o aviso "Apps com trabalho não salvo podem impedir." e os botões "Cancelar" e "Reiniciar", com a mola de 0,36 s (um quique) e as linhas de baixo descendo; o texto aparece em fade. Clique de novo na mesma linha: a pergunta fecha. Esc fecha a pergunta (o menu fica); com a pergunta aberta, Enter confirma. "Cancelar" fecha a pergunta e nada acontece. O botão "Reiniciar": o menu fecha e, ~0,4 s depois, a ilha pede ao Plasma que encerre a sessão e reinicie (`org.kde.Shutdown`, `logoutAndReboot`): os apps são fechados um a um e um com trabalho não salvo pode segurar (o Plasma mostra a pergunta dele); com tudo salvo, o computador reinicia. Para conferir o "segurar", deixe um editor com um documento descartável não salvo aberto antes do passo e veja se o Plasma pergunta por ele (isto só se vê no Plasma real). Clicar numa outra linha que pergunta (Desligar) abre a pergunta dela do zero.
8. **Desligar** e **Sair**: o mesmo, com "Desligar agora?" / "Desligar" (`logoutAndShutdown`, igual ao Reiniciar: os apps podem segurar) e "Sair agora?" / "Sair". O aviso "Apps com trabalho não salvo podem impedir." aparece nas três perguntas. "Sair" encerra a sessão do Plasma (`org.kde.Shutdown`, `logout`) sem a tela de saída do Plasma: a pergunta é a da ilha.
9. Desligue "Perguntar antes de reiniciar, desligar ou sair": Reiniciar, Desligar e Sair rodam no primeiro clique, sem pergunta.
10. Deixe só uma ação ligada: um clique no ícone a executa direto, sem menu (teste com "Bloquear", a segura); o mouse parado sobre o ícone não abre menu nenhum. Se a única for Reiniciar, Desligar ou Sair e a pergunta estiver ligada, o clique abre o menu para perguntar (e o mouse parado também).
11. Central de controle, editar, "Botão de desligar" na lista dos que se pode adicionar: o botão faz o que o clique no ícone faz (abre o menu ou, com uma só ação, a executa), mesmo com o ícone fora da pílula.
12. Prévia da aba Pílula: o chip "Botão de desligar" aparece entre os itens; um clique o liga e desliga (como a opção) e arrastá-lo muda o lugar do ícone. Com a ilha em pé, o menu sai ao lado do ícone.

Diferenças do mod, de propósito: o mod fecha os apps pelo Windows (`ExitWindowsEx` sem `EWX_FORCE`, 49258-49274), então um app com trabalho não salvo pode impedir; aqui Reiniciar e Desligar encerram a sessão do Plasma antes (`org.kde.Shutdown`, `logoutAndReboot` e `logoutAndShutdown`), com o mesmo efeito, e nunca vão ao `Reboot`/`PowerOff` do `login1` (que fecharia os apps sem perguntar). O `login1` só diz se o sistema reinicia e desliga (`CanReboot`, `CanPowerOff`); sem o `plasma-shutdown`, as duas linhas ficam esmaecidas. O mod esconde "Hibernar" quando o Windows não deixa; aqui a linha fica esmaecida. Não há o "desligar a tela" do Modern Standby (o `login1` informa o que existe).

Para desfazer: desligue as opções; só as chaves `islandPower`, `islandPowerSleep`, `islandPowerHibernate`, `islandPowerRestart`, `islandPowerShutDown`, `islandPowerLock`, `islandPowerSignOut` e `islandPowerConfirm` do `ilharc` mudam.

## Issue 113. A bolha de texto: os detalhes (mod: ShowTextBubble, 110252-110254; SetBrightness, 104836; SetClickThrough, 104574)

1. A dica some quando a bolha aparece: com as dicas ligadas, ponha o mouse sobre o ícone de volume (ou o botão de perfis) até a dica aparecer e gire a roda (volume) ou use Shift com a roda (volume e perfis; o ícone de brilho não tem dica): a dica some na hora e a bolha de texto toma o lugar. Com o mouse parado, a dica não volta ao fim da bolha (o mod não a refaz); ela volta ao mover o mouse para outro item. O mesmo com o Caps Lock, uma cópia, Ctrl+Alt+K e arquivos arrastados sobre a pílula.
2. A superfície não cresce com a bolha do brilho ("Brilho 55%") nem a do volume ("52%"): com a ilha em pé, ou perto da borda da tela, a pílula não se mexe quando a bolha aparece nem quando passa de "Brilho 95%" para "Brilho 100%".
3. Com dois monitores, uma ilha em cada um: a roda sobre o brilho da ilha do monitor externo diz o nível do monitor externo (e a do notebook, o do notebook). Limite: o PowerDevil não diz a saída de cada tela, então a ilha acha a sua pela marca de interna (saídas eDP, LVDS e DSI) ou pelo modelo do monitor no nome da tela do PowerDevil (`Label`); se nenhum casar, vale a primeira tela. Confira o número da bolha contra o controle da tela certa na Central; se vier o da outra, anote o `Label` de cada tela (`qdbus6 org.kde.ScreenBrightness /org/kde/ScreenBrightness/display0`) e o nome da saída. 
4. Com os entalhes ligados (Pílula, "Entalhes": 3), Ctrl+Alt+K: a bolha "Cliques passam pela pílula" sai do entalhe do sino (como o Caps Lock e o copiado), não do primeiro da esquerda.

## Issue 118. A roda do brilho muda só a tela da ilha (mod: SetBrightness, 104836-104845)

1. Com dois monitores, uma ilha em cada um: a roda sobre o sol da ilha do monitor externo muda só o brilho do monitor externo (confira o controle de cada tela na Central); a do notebook, só o do notebook. O outro não se mexe.
2. A bolha diz o nível pedido da tela da ilha, igual ao da roda. Se a tela errada mudar, é o casamento por heurística (issue 113, passo 3): anote o `Label` de cada tela e o nome da saída. Limite: o PowerDevil não publica a saída (só `Label`, `IsInternal`, `Brightness`, `MaxBrightness`), então não há como casar sem heurística.


## Issue 128. O vidro e o desfoque (decisão 0006; mod: GlassLayer, 29851-30400; UpdateGlass, 110389; LiquidGlassOn, 29251)

Só no Plasma 6.8 real, com o papel de parede ou uma janela com detalhes atrás da ilha (um texto, uma foto), para o desfoque se ver. Quem confere é a pessoa, na sessão dela; a Ilha só lê se o efeito está carregado (`qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.isEffectLoaded blur` diz `true`) e nunca o liga, desliga nem configura: o Desfoque se liga e desliga em Configurações do Sistema > Efeitos da Área de Trabalho > Desfoque.

1. **O vidro, e o anel da borda de luz.** Configurações > Aparência, seção do vidro: ligue "Vidro". A pílula fica transparente com o que está atrás desfocado, uma tinta leve da cor do fundo (50%), um brilho no alto e uma borda de luz. O desfoque cobre só a forma da pílula, com os cantos redondos: nenhum retângulo desfocado em volta, nenhuma borda dura fora dela. A borda de luz é um anel de 1 px (mais clara no alto): o miolo da pílula não pode ficar lavado de branco. Os testes automáticos desenham com o renderizador de software; esta é a conferência no desenho da GPU (`Shape.CurveRenderer`), onde o anel com o miolo vazado (`OddEvenFill` com gradiente) ainda não foi visto. O mesmo vale para a sombra (item 5), que só aparece fora da forma.
2. **Segue a forma nas animações.** Passe o mouse e saia da pílula (ela vira linha e volta), abra e feche o calendário, a Central e um aviso, arraste a pílula: o desfoque acompanha cada quadro, sem retângulo antigo ficando para trás. Na linha (minimizada) não há vidro; ele volta com a pílula.
3. **Painéis e entalhes.** Com um painel aberto, o desfoque é o do painel, com os cantos dele; ao fechar, vai embora. Com os entalhes (aba Pílula), cada entalhe tem o seu desfoque, com as curvas dos ombros. Na Barra, o desfoque cobre a Barra inteira, sem cantos de dentro; no estilo Fixo, a pílula.
4. **Duas telas.** Com uma ilha em cada tela, cada uma desfoca só a forma dela; mover a ilha de tela leva o desfoque junto. Se o efeito for desligado e religado, o desfoque volta (passo 9). Limite: no Wayland o KWin que reinicia leva a sessão junto, então a Ilha não refaz o pedido de desfoque a um compositor novo no meio da sessão.
5. **Luz e sombra como no macOS 27.** Ligue "Luz e sombra": sombra suave em volta da pílula, da Barra, dos entalhes e dos painéis (sem cortar na borda da janela), a tinta mais leve (38%), a luz que volta pela base e a borda chanfrada nos painéis grandes. Na Central: cantos de até 22, o círculo ligado branco com o ícone na cor de destaque, os cartões com brilho e borda, e o volume e o brilho viram linhas finas com o ícone na frente (que cresce com o nível, e o sol gira) e um maior no fim; os ícones saltam um instante quando o nível muda.
6. **Translúcido.** Ligue "Vidro translúcido": a tinta fica na metade. Ele e a luz ficam esmaecidos com "Precisa de “Vidro” ligado" enquanto o vidro está desligado.
7. **A barra transparente.** No estilo Barra com o vidro desligado, "Barra transparente" deixa só os itens. Ligue o vidro: ela some das opções com "Não com o Liquid Glass" (e o clique no motivo desliga o vidro, com o "Sim, mudar").
8. **Vidro fosco.** Estilo Barra: ligue "Vidro fosco": a Barra fica com a tinta de 45% e o desfoque atrás. Com a "Barra transparente", só 20% dessa tinta. Estilo Fixa sem entalhes e sem esconder sozinha: a faixa inteira fica tingida e desfocada, e esmaece quando a pílula vira linha. Nos outros casos a opção fica esmaecida com o motivo ("Só com o Vidro desligado..."); com o vidro ligado, o fosco sai.
9. **Sem o efeito Desfoque.** Desligue o Desfoque nos Efeitos da Área de Trabalho (você, não a Ilha): em até uns 5 s o vidro some e a ilha volta à cor escolhida, e a linha do vidro diz "cor lisa: o efeito Desfoque do KWin está desligado". Com o vidro fosco numa Barra, a opção esmaece com "Precisa do efeito Desfoque do KWin: clique para abrir Efeitos da Área de Trabalho", e o clique abre essa página (só abre). Religue o efeito: tudo volta.
10. **Economia de energia.** Ponha o perfil de energia em "Economia" (Central): o vidro cede à cor lisa e a linha diz "cor lisa enquanto a economia de energia está ligada"; volte ao equilibrado e o vidro volta.
11. **A força do desfoque.** O controle "Desfoque do vidro" fica esmaecido com "O KWin define a força do desfoque para todas as janelas (Configurações do Sistema > Efeitos > Desfoque)": a força é do efeito, para todas as janelas. Mude lá e a ilha acompanha, como as demais janelas. O valor guardado (`islandGlassBlur`) segue nos perfis e no backup.
12. **A cor "Vidro".** Aparência > Cores > "Vidro": uma névoa cinza quase opaca (94%), sem desfoque nenhum (é outra coisa), com a amostra a 60%.
13. **Perfis e backup.** Salve um perfil com o vidro ligado, desligue-o, aplique o perfil: volta ligado. "Redefinir" devolve as cinco opções ao padrão (todas desligadas, força 0).

Diferenças do mod, de propósito (decisão 0006 e o que o KWin 6.8 oferece): (a) o desfoque é o do KWin, com a força dele para todas as janelas: o mod soma até 20 px de desfoque por janela (`kGlassBlurMost`, 29059), que aqui não existe; (b) a saturação do vidro translúcido (1,5) e da luz (1,12, ganho 1,03 e viés 0,015; 29970-29989) age no que está atrás, que a Ilha não vê: o KWin 6.8 só aceita a região (`ext_background_effect_v1`; sem `org_kde_kwin_contrast`, conferido), então as cores de trás não ficam mais vivas; (c) o desfoque é tudo ou nada: a região vale enquanto a forma tem ao menos metade da opacidade, onde o mod esmaece o desfoque junto; (d) a borda de luz do entalhe é traçada em oito faixas de altura (o Qt Quick não traça com gradiente); (e) o salto dos ícones das linhas finas usa uma curva parecida com a do mod (exp(-t × 7)), não a exata; (f) o painel de som aberto sozinho (fora da Central) fica com a barra grossa; (g) o quadrado ligado da Central segue com o fundo de destaque do Ilha, sem o círculo branco que o mod desenha com a luz (83469); (h) a sombra do entalhe tem o buraco de um retângulo de cantos redondos, não a forma do entalhe: sob a tinta dos cantos de cima e dos ombros fica um resto dela, que no mod o desfoque esconde (30251-30253).

Para desfazer: desligue as opções; só as chaves `islandLiquidGlass`, `islandGlassTranslucent`, `islandGlassLight`, `islandFrosted`, `islandGlassBlur` e `islandTheme` (o 4 é a cor Vidro) mudam.

## Issue 119. Os ícones dos apps no lugar da inicial (mod: DrawAppIcon, 112003; mixer 88995; lista 93607; mídia 95632 e 96426; aviso 107144; cartões 87286)

Só no Plasma real, com o tema de ícones da sessão. Apps de exemplo: Firefox, Dolphin, Spotify (ou o tocador que você usa) e um app sem ícone no tema (`notify-send -a Zebra` serve). Mande os avisos com `notify-send` na sessão real; se o Plasma é quem cuida dos avisos, a ilha só os observa.

1. **Aviso com o ícone.** `notify-send -a Dolphin -i system-file-manager "Oi" "Tudo bem?"`: o aviso mostra o ícone do tema enchendo o círculo de 36 px, sem a inicial. Sem `-i` mas com `-h string:desktop-entry:org.kde.dolphin`: o ícone do Dolphin (vem do `.desktop`). `notify-send -a Zebra "Oi"`: a inicial "Z".
2. **Aviso com foto.** `notify-send -a Dolphin -i system-file-manager -h string:image-path:/caminho/foto.png "Oi"`: a foto no lugar do círculo e o ícone do Dolphin pequeno no canto de baixo à direita dela (45% do lado, um pouco para fora).
3. **Pílula.** Deixe dois avisos de apps diferentes sem ler: cada app com aviso aparece como o ícone dele no tamanho dos outros ícones da pílula, com a contagem vermelha no canto; o de ícone desconhecido fica com a inicial.
4. **Lista do sino.** Cada aviso mostra o ícone do app no quadrado da esquerda (a inicial sem ícone); o que tem foto mostra a foto com o ícone pequeno no canto.
5. **Mixer do som.** Som > mixer, com dois apps tocando: cada linha mostra o ícone do app dentro do círculo de 30 px; silencie um: o ícone esmaece (40%) e a marca vermelha de mudo aparece; sem ícone, a inicial.
6. **Painel de mídia.** Com o tocador aberto: ao lado do nome do app, o ícone de 14 px (só se existir); no Pixel, o ícone no lugar do nome; no seletor de fontes, o ícone de 16 px em cada ficha, esmaecido (38%) na do que não está tocando; nos volumes do app, o ícone no círculo.
7. **Cartões das configurações.** Configurações > O que está tocando: "Apps que buscam letras" e "Apps que trazem o visualizador" mostram o ícone de 24 px de cada app (esmaecido quando desligado); o app sem ícone no tema mantém o desenho de antes (a nota).
8. **Tema de ícones.** Troque o tema de ícones do Plasma (Breeze, Papirus): ao reabrir a ilha os ícones seguem o tema novo.

Diferenças do mod, de propósito: (a) o app sem ícone mostra a inicial num círculo (o que a issue pede), onde o mod mostra um quadrado cinza arredondado (pílula e lista) ou o desenho da nota/alto-falante; nos cartões das configurações o quadrado de 24 com a nota continua, como no mod; (a2) na lista do sino o ícone fica no quadrado de 36 da esquerda (o desenho da lista da Ilha), e não num ícone de 18 no cabeçalho do cartão como no mod, e com foto o ícone vai pequeno no canto dela como no aviso; (b) o caso "VLC com o ícone de 64 px como capa" (o mod: o VLC 3 não informa a capa e a ilha lê só o título da janela, `fromTitle`) não existe aqui: o MPRIS do VLC traz a capa quando há, e sem ela vale a capa vazia de sempre; (c) o ícone vem do tema pelo nome (ou pelo `.desktop`), sem a nova tentativa com espera crescente do mod (`AppIconRetryAt`): trocar o tema vale ao reabrir.


## Issue 126. Os dez quadrados que faltavam e o "Esquecer mesmo?" (mod: kControls, 40448-40552; OpenFromControlCenter, 73781-73806; OpenTimerTab, 73809; ForgetWifi, 77020-77035; 83774-83795)

Só no Plasma real: o microfone, o teclado do KWin, a rede e o clima de verdade. Faça com o mouse, e cuidado com o passo 9 (esquece uma rede de verdade: use uma que você saiba a senha).

1. **Os quadrados na Central.** Central > Editar > adicione, na ordem do mod: Teclado virtual, Microfone, Clima, Perfis, Próximo evento, Timer, Ícones dos outros apps, Cronômetro, Pomodoro e Alarmes. Nas fichas "Adicionar" eles ficam na ordem do mod, no meio dos que já existiam; na Central, quatro por fileira, no fim da lista.
2. **Teclado virtual.** Com o teclado virtual do Plasma instalado (`plasma-keyboard` ou o Maliit), o quadrado o mostra mesmo sem um campo de texto à vista (chamada `forceActivate` do KWin). Sem ele instalado, nada acontece. Ligue "Teclado virtual" nos botões da pílula (aba Botões): o ícone na pílula faz o mesmo e deixa de dizer "Ainda não disponível".
3. **Microfone.** Aceso (cor de destaque) com a entrada ouvindo; um clique silencia (o ícone vira o riscado e o quadrado apaga) e a Central **fica aberta**; outro clique volta. Confira em Configurações do Sistema > Som que a entrada mudou. Sem microfone nenhum o quadrado fica esmaecido com "Nenhum microfone". Com "Luz e sombra" ligada, o quadrado aceso segue com o fundo de destaque (diferença (g) do vidro).
4. **Clima.** Abre o painel do clima sob o item (ou no meio da pílula), também com o item do clima desligado: ali se escolhe a cidade (a busca acha a posição pela rede). Com o item desligado, o clima não é buscado de novo sozinho.
5. **Perfis.** Abre o painel de perfis.
6. **Timer, Cronômetro, Pomodoro, Alarmes.** Cada um abre o painel do timer na sua aba (a primeira, a segunda, a terceira e a quarta). Com o painel já aberto, o clique em outro quadrado só troca de aba, sem fechar.
7. **Próximo evento.** Com um evento, alarme, timer ou Pomodoro nas próximas 12 horas e o item "tempo até o próximo" ligado, abre o painel do que está por vir, como o clique no item; sem nada por vir (ou com o item desligado), abre o calendário.
8. **Ícones dos outros apps.** Abre a lista dos ícones da bandeja que não estão fixados, qualquer que seja o estilo da bandeja.
9. **Esquecer mesmo?** Central > Wi-Fi, com uma rede salva que não seja a em uso: passe o mouse na linha e clique em "Esquecer": o botão fica vermelho e vira "Esquecer mesmo?", e continua assim com o mouse fora da linha. Clique em qualquer outro lugar (outra rede, a seta de volta) e ele volta a "Esquecer", sem esquecer nada. Clique de novo e, desta vez, em "Esquecer mesmo?": a rede some das conhecidas (confira em Configurações do Sistema > Wi-Fi e rede). Só esta rede.

Diferenças do mod, de propósito: (a) o teclado virtual é o do KWin, não o `osk.exe` (41115); (b) o timer, o cronômetro, o Pomodoro e os alarmes abrem o painel do timer da Ilha, com as abas dele; (c) "Esquecer mesmo?" guarda o nome da rede (o `ssid`), onde o mod guarda o perfil dela, pois no NetworkManager uma rede é um nome.

## Issue 125. Várias telas: minimizar todas, o visualizador e o perfil de cada tela (mod: 118668-118697; m_vizMeter, 113637; SaveOwnProfile, 100214)

Precisa de dois monitores, numa sessão sua com a Ilha instalada; nada aqui mexe em estado do sistema.

1. Em Configurações, aba Monitores, escolha "Em todos os monitores". Ligue a tecla de minimizar (Meta+J). Aperte Meta+J: as ilhas das duas telas viram linha juntas. Aperte de novo: as duas voltam.
2. Deixe uma ilha aberta e a outra na linha e aperte Meta+J: a que estava na linha continua, a aberta vira linha (alguma estava aberta, então todas vão para a linha). Aperte outra vez: as duas voltam.
3. Com o estilo Barra numa das telas: Meta+J esconde a Barra junto com a linha da outra, e a segunda vez traz as duas.
4. Uma ilha longe das bordas (posição no meio da tela) não vira linha nem conta como aberta; as outras seguem o atalho.
5. Visualizador: dê à segunda tela um perfil próprio que liga o visualizador, com o visualizador desligado na principal. Toque música: as barras da segunda tela andam. Desligue o visualizador no perfil dela: as barras somem e a Ilha deixa de ouvir a saída.
6. Perfil de cada tela: arraste a ilha da segunda tela para outro ponto, ou mude a ordem dos itens nela. Abra o perfil dela (aba Perfis): a posição nova está gravada nele. Reinicie a Ilha: a segunda tela volta no lugar novo, e a principal não se mexeu.

Diferença do mod, de propósito: se o perfil da outra tela é também o perfil em uso da principal, a principal regrava a cópia dele a cada mudança dela (como no mod, SaveActiveProfile), e uma mudança feita na outra tela vale só até a próxima mudança da principal.

## Issue 122: de onde cada painel sai

Para o usuário executar no Plasma real (nada disto foi aberto na tela pelo agente).

1. **Atalho do sino.** Com o sino na pílula, aperte o atalho das notificações: a lista cresce de trás do sino, não do meio da pílula. Com o ícone da Central na pílula, o atalho da Central abre sob ele.
2. **Fora da pílula.** Tire o sino da pílula e repita o atalho: a lista sai do meio da pílula.
3. **Central.** Abra a Central e use os quadrados de clima, perfis, timer (e as quatro abas), próximo evento, lista da bandeja e anotações. Com o item na pílula, o painel sai de trás dele; com o item fora da pílula, do meio dela.
4. **Uso.** O quadrado do uso abre sob a vaga da CPU, não a da memória.
5. **Lembrete.** Crie um evento para daqui a um minuto, espere o lembrete e clique nele: o calendário abre sob o relógio, mesmo com o relógio longe do começo da pílula.
6. **Barra.** No estilo Barra deitada, abra pela Central o painel de um item que não está na barra: ele cai do relógio. Sem o relógio na barra, nada abre.
7. **Entalhes.** Com três entalhes, o painel do atalho sai do sino, no entalhe dele.

## Issue 120. As fotos dos avisos com cantos redondos (mod: 107144-107172)

No Plasma real, com o desenho por GPU (o dos testes é por software e mostra a foto quadrada). Use `notify-send`, só na sua sessão.

1. Mande um aviso com foto (`notify-send -h string:image-path:/caminho/foto.png "Ana" "oi"`): a foto sai com cantos arredondados de raio 8 (na escala do aviso), sem quinas retas nem o círculo do ícone aparecendo nos cantos.
2. Mande o mesmo com `-h string:hint-crop:circle`: a foto sai redonda.
3. Nos dois casos o ícone do aplicativo continua pequeno no canto inferior direito da foto (issue 119).
4. Abra a lista de notificações (o sino): as mesmas fotos, com cantos de 8 e redonda, e o ícone pequeno no canto.
5. Mude o tamanho do aviso (Configurações, Avisos): o raio dos cantos acompanha a escala.

Diferença do mod, de propósito: o freedesktop não tem o `hint-crop` do toast do Windows; a Ilha lê a dica `hint-crop` = `circle` (o mesmo nome), que quase nenhum aplicativo manda. Sem ela, a foto sempre tem cantos de raio 8.

## Issue 121. As animações que faltavam (mod: 117064-117183, 109073-109085, 65519, 109584, 94819, 61023)

Rode a Ilha instalada normalmente; nada aqui mexe em estado do sistema. Veja cada uma com as animações em "Todas" e depois em "Parciais" e "Nenhuma" (aba Animações). Em "Todas" a velocidade pode ser baixada para ver melhor.

1. **A dica.** Com as dicas ligadas, pare o mouse sobre a seta ou outro item: a bolha cresce da borda junto à pílula (com a pílula em cima, da borda de cima), passando um pouco do tamanho e assentando, o fundo aparecendo antes do texto. Tire o mouse: ela encolhe em uma fração de segundo, com o nome de antes, e some. Passando de um item com dica para outro, o nome muda na hora, sem crescer de novo. Com a ilha embaixo, em pé à esquerda ou em pé à direita, cresce do lado voltado para a pílula.
2. **O realce sob o mouse.** Passe o mouse de um item a outro (por exemplo, da seta para o volume): o realce do primeiro apaga enquanto o do segundo acende, cada um em cerca de 0,2 s, em vez de pular. Com a lista da bandeja aberta, o "⋯" fica aceso mesmo com o mouse fora.
3. **O app em foco.** Troque de janela com o item ligado: o nome (e o ícone) de antes sobe e sai enquanto o novo sobe de baixo, e a largura do item e dos vizinhos segue o nome novo com uma mola. A primeira janela depois de ligar o item, e a ilha em pé, mudam sem subir.
4. **O clima.** Com o item do clima na pílula, espere a atualização trazer outra temperatura (ou mude de cidade): o clima de antes sobe e sai, o novo sobe de baixo, e a largura segue.
5. **O tocador de mídia.** Abra o painel da música e troque de faixa no player: o tocador inteiro (capa, título, artista, linha do tempo e botões) esmaece e sai 8 px para um lado enquanto o novo entra do outro; o cartão do One UI vai para a cor da capa nova com uma mola. Abrir o painel não faz isso.
6. **O painel do timer.** Troque de aba (Timer, Cronômetro, Pomodoro, Alarmes): a página entra deslizando 24 px do lado da aba escolhida, com a opacidade, e as abas ficam paradas. Em "Mostrar tudo", a página também entra. Só em "Nenhuma" isso some: em "Parciais" ainda desliza.

Em "Parciais" e "Nenhuma", os itens 2 a 5 passam direto (são decorações no mod); a dica e a página do timer só passam direto em "Nenhuma".

Diferenças do mod que sobram, fora do que a issue 121 pedia: o destaque das abas do timer segue com a animação fixa de 180 ms em vez da mola de 0,3 s do mod (m_tabKnob, 61021), e a mistura de cor uniforme sobre o painel de mídia nos estilos usual e compacto (m_tintShown, 96391) não existe na Ilha.

## Issue 123. Entalhes e Barra: o limite, a rolagem e o lado do relógio (mod: 106279-106305, 106444-106521, 106799, 110119-110189, 111392)

Rode a Ilha instalada normalmente; nada aqui mexe em estado do sistema. Para ter itens demais, fixe uns doze ícones na bandeja da pílula (Configurações, Itens, Bandeja: na pílula) e ligue o clima, o uso e os relógios mundiais, ou deixe a escala da pílula em 200%.

1. **A pílula.** Passe do que cabe: ela para a uns 24 px (mais a distância das bordas) das bordas da tela, com as pontas redondas, e nunca fica mais larga que a tela. Gire a roda do mouse sobre ela: os itens deslizam (dois ícones por passo, com uma mola de cerca de 0,35 s), e a ponta que ainda tem itens além dela esmaece na cor da pílula (22 px). No começo só a ponta de trás esmaece, no fim só a da frente.
2. **A roda e o Shift.** Sobre um ícone da bandeja a roda também rola (o aplicativo não a recebe). Sobre o volume, as áreas de trabalho, o papel de parede, o brilho e a música ela segue com o item; com Shift sobre qualquer um (menos o volume e o botão de perfis, que usam o Shift), ou com a roda inclinada para os lados, a pílula rola. Com um aviso aberto na pílula, a roda não rola.
3. **Os painéis.** Com a pílula rolada, abra o painel de um item: ele sai de baixo do item onde ele está agora. Um item rolado para fora da pílula (a Central pedindo o painel de um item que não aparece) abre como se não estivesse na pílula.
4. **Entalhes.** Com três entalhes e itens demais num deles: o corpo cresce até quase tocar o vizinho (8 px entre as curvas), o do meio fica no meio e cada lado tem a sua parte quando todos pedem mais. Rola do mesmo jeito, com as pontas esmaecidas dentro da forma do entalhe. Com o vidro ligado, o desfoque segue o corpo no limite, e a sombra (luz e sombra) não é cortada.
5. **A Barra.** No estilo Barra, com itens demais: eles rolam entre as pontas redondas (14 px de cada lado), sem o alinhamento escolhido, e a roda e as pontas esmaecidas valem como na pílula. Em pé numa lateral também.
6. **O relógio no meio.** Com "relógio no meio" e itens dos dois lados dele: ligue e desligue o microfone em uso (ou a rede, o volume): o relógio não troca de lado enquanto o outro lugar não for claramente melhor (0,6 ícone); na Barra, enquanto os dois lados cabem na metade da tela.
7. **O papel de parede.** Com entalhes e o item do papel de parede num deles, troque a imagem (clique no item e escolha uma, ou a roda sobre ele): o círculo da transição cresce do item, não do meio da pílula.

Diferenças do mod que sobram: a largura da janela é limitada à da tela (a folga de 5% para o quique da pílula, que o mod não tem, não passa dela); com a luz e sombra do vidro ligadas, o limite deixa a folga da sombra dos dois lados quando ela passa dos 24 px do mod (só em escala abaixo de 100%); a mídia não troca de fonte com a roda (a Ilha não tem mais de uma fonte), então Shift ou a roda inclinada sobre ela rolam a pílula; o relógio que muda de lado ainda troca de uma vez, sem os itens deslizarem (o deslizar dos grupos do mod, 106359-106443, não faz parte desta issue).

## Issue 124. O rascunho da resposta e o toque da chamada (mod: 107710, 107951, 108141-108192)

No Plasma real, com a Ilha cuidando das notificações (aba Avisos). Use `notify-send`, só na sua sessão. Volume e saída de som ficam como estão; baixe o volume do sistema por conta própria antes, se quiser.

1. **O toque que repete.** Mande uma chamada: `notify-send -u critical -c call.incoming -h string:sound-name:phone-incoming-call "Ana" "Chamada"`. O aviso sai com o som e o som volta a tocar sem parar. O aviso fica na pílula enquanto toca.
2. **Atender e fechar.** Clique no aviso (atender): o som para na hora. Repita e feche no "x": para também. Repita e deixe passar um minuto: o som para e o aviso sai junto.
3. **Retirada.** Mande a chamada, depois feche a notificação pelo Plasma ou pelo aplicativo que a mandou: o aviso sai e o som para.
4. **Sobre a chamada tocando.** Com ela tocando, mande uma notificação comum: não toca som por cima.
5. **O rascunho.** Mande uma mensagem com resposta (por exemplo, de um aplicativo de conversa; o `notify-send` não faz o campo): ponha o mouse no aviso, escreva "chego em 10 min" no campo e, sem enviar, mande a chamada do item 1. A chamada toma o aviso. Feche a chamada: a mensagem volta antes das outras que esperavam, e sob o mouse o campo mostra o texto de antes, em cinza, como dica. Clique no campo: o texto vira o do campo, com o cursor no fim, e Enter o envia.
6. **Sem escrever.** Com a mesma mensagem sem nada escrito, a chamada tomando o lugar e saindo deixa o campo com a dica de sempre.

Diferença do mod, de propósito: o freedesktop não tem o `<audio loop>` do toast do Windows; só a categoria `call.incoming` repete o som (a crítica de um alarme toca uma vez), e o aviso dela fica por no máximo o minuto do som, não até ser fechado (a Ilha não sabe quando o aplicativo a dispensa).

## Issue 127. Pequenas diferenças do mod (mod: 45335-45350, 83932-83960, 87029-87053, 103485-103525, 103626-103707, 105606-105618, 56755-56839, 54503-54522)

Rode a Ilha instalada normalmente; nada aqui mexe em estado do sistema (para o item 1, só olhe a lista de saídas, sem escolher outra).

1. **O ícone da saída de som.** Abra o painel de som, a lista "Saída de som": uma saída de fones ou headset (Bluetooth, USB) mostra os fones; uma saída HDMI, DisplayPort ou de tevê, o monitor; as outras, o alto-falante. Confira com `pactl list sinks | grep -E "Name|device.form_factor"`. Uma saída que o PipeWire não classifica (sem `device.form_factor` e sem "hdmi" ou "displayport" no nome) fica com o alto-falante.
2. **As amostras das cores.** Configurações, Aparência: cada círculo tem a cor do tema: Preto, Grafite (cinza-azulado escuro), Claro (quase branco), Destaque (a cor de destaque do Plasma bem mais escura, a 55%), Vidro (cinza translúcido), Automático (metade preta à esquerda, metade clara à direita), Automático invertido (ao contrário) e Cores próprias (o fundo escolhido com uma bolinha da cor dos ícones no meio). Troque a cor de destaque do Plasma e as cores próprias: as amostras acompanham.
3. **A data em chinês, japonês e coreano.** Com o idioma da ilha em japonês ou chinês (ou o do sistema em coreano, no automático) e a ordem da data na da região: o relógio mostra "2026年10月3日 土" (com o ano ligado), o dia da semana depois; em coreano "2026년 10월 3일 토". Com "mês em número" fica "2026/10/3 土"; com a ordem "dia mês ano" escolhida, volta ao jeito comum.
4. **A letra no lugar do título.** Com a opção da letra no lugar do título e a largura da letra em algo diferente de "Segue a linha": toque uma música com linhas de tamanhos diferentes. A largura do título fica a da linha mais larga até agora, sem encolher nas curtas; ao voltar o título (ou a letra parar), ela volta ao tamanho do título. Em "Segue a linha", encolhe com a linha.
5. **A música na pílula pequena do relógio.** Com "só o relógio ao esconder" e a linha da música ligadas, deixe a ilha esconder sozinha tocando uma música: a pílula pequena traz a capa e as barras do visualizador antes da hora (e antes do anel, com um timer), e é mais larga o tanto delas. Na Barra escondida pelo atalho, igual. Sem tocar, só a hora; só tocando, a pílula fina da música.
6. **A janela sobre a pílula pequena.** Com a pílula pequena de só o relógio, arraste uma janela até cobrir só a ponta da pílula aberta (longe da pequena, que fica no meio): a hora fica. Cubra a pílula pequena: vira a linha, e volta quando a janela sai.
7. **As letras.** Abra o painel das letras numa música com muitas linhas e gire a roda: a lista anda 60 px por dente, e a linha cantada não a puxa de volta; 3 segundos depois da última volta ela desliza de volta para a linha cantada, no meio. Clicar numa linha leva a música até ela e a lista volta a seguir na hora. Numa tela baixa (ou com a ilha perto da borda de baixo e o painel indo para cima), a lista encurta, até 120 px, em vez de passar da tela.
8. **Gravar teclas.** Painel de atalhos, Adicionar, no gravador: aperte Ctrl+Shift+1 (o que o teclado dá com Shift+1, "!"): grava "Ctrl+Shift+1", não "Ctrl+Shift+!". O mesmo com Shift+; ou Shift+/ num teclado US.

Diferenças do mod que sobram: a tecla física do item 8 vem da posição num teclado US; noutro layout a pontuação com Shift grava a tecla da posição US, onde o mod grava o nome da tecla do layout. O tipo da saída de som usa o `device.form_factor` do PulseAudio mais o nome ("hdmi", "displayport"), não o tipo do Windows. O relógio escondido mede a pílula pequena pelo mesmo desenho dela, não por uma medição à parte como o mod (m_hiddenClockScreen).

## Issue 129. O padrão é o do usuário (diverge do mod 3.1.1 de propósito)

Só com um prefixo de teste ou depois de guardar o seu `~/.config/ilharc` em outro lugar (a Ilha o recria). A dock vem ligada: todos os painéis do Plasma saem, e voltam ao desligá-la.

1. **Instalação sem `ilharc`.** Sem o arquivo, abra a Ilha: a dock está na borda de baixo, sem nenhum painel do Plasma, o estilo é Fixo, a pílula traz os itens ligados (lançador, velocidade da rede, notas, tarefas, atalhos, timer, clima, CPU, RAM, áreas de trabalho, lixeira, microfone, energia, privacidade, botão de tema, visualizador, contagem regressiva e a área de transferência), o relógio no centro, e os entalhes e a ordem são os do usuário (entalhes: 3). Configurações, Ícones: o pacote é Heroicons; Animações: 90 quadros por segundo. Cor e vidro seguem o padrão do mod (cor Preto, sem vidro).
2. **Clima e apps.** O clima está ligado e sem cidade: o painel dele pede "Sua cidade (como Campinas)"; nas letras, o app "brave-browser" está ligado; no visualizador, "brave", "kded6" e "systemsettings" estão escolhidos.
3. **Redefinir.** Mude o estilo para Ilha, desligue o lançador e tire um item de lugar; Configurações, Redefinir (dois cliques): estilo, itens, ordem, entalhes, ícones e animações voltam ao item 1. A cidade do clima e as listas de apps ficam como estavam (o Redefinir não as apaga, como no mod).

Diferença do mod, de propósito: todos os padrões acima. Atenção: o pacote Heroicons é baixado da rede na partida (issue 130); sem rede, os ícones caem no que a Ilha trouxer embutido e a próxima partida tenta de novo.

## Issue 130. Pacote de ícones baixado na partida

1. Instalação sem `ilharc` e sem `~/.local/share/ilha/pacotes` (guarde uma cópia antes), com rede: abra a Ilha. Em instantes os ícones trocam, sem reiniciar, dos embutidos (Fluent) para o Heroicons; `~/.local/share/ilha/pacotes` ganha a pasta do pacote com o arquivo `.completo`. A pílula não trava durante o download.
2. Reinicie: nenhum pedido novo (confira com `ss -tnp | grep ilha` ou deixe a rede desligada: os ícones continuam Heroicons).
3. Apague a pasta do pacote e desligue a rede; reinicie: os ícones embutidos, nenhum erro à mostra (a aba Ícones marca o pacote como não baixado). Ligue a rede e reinicie: baixa de novo.
4. O conjunto de ícones do clima (padrão Weather Icons) já era pedido na partida com o clima ligado; confira que, com o clima ligado e sem a pasta do conjunto, ele também vem na partida.

Diferença do mod, de propósito: o mod só baixa o pacote quando o usuário o escolhe; aqui o pacote configurado é baixado na partida.

## Issue 131. O assistente só abre quando o usuário quer

1. Sem `ilharc` (ou com `setupDone` apagado), abra a Ilha e espere um minuto: nenhuma janela de Configurações abre sozinha, nesta partida nem nas seguintes.
2. Abra as Configurações à mão, aba "Assistente de configuração": o assistente funciona como no roteiro 33.
3. Depois de uma atualização (`op whatsNewTold 0.0.1`), o aviso das novidades sai mesmo com o assistente nunca feito.

Diferença do mod, de propósito: o mod abre as Configurações no assistente na primeira partida (FirstInstall); aqui não.
Diferença do mod, de propósito: todos os padrões acima. Atenção: o pacote Heroicons é baixado da rede; sem rede, os ícones caem no que a Ilha trouxer embutido.

## Issue 132: a ilha assume as notificações do Plasma

Substitui os passos 1 a 3 e 8 a 10 do roteiro da issue 30 (a opção não fica mais esmaecida e o Plasma não precisa perder o miniaplicativo). Só se confere no Plasma real. Atenção: ligar e desligar a opção reinicia o plasmashell, e os painéis somem por alguns segundos. Para ver o dono do nome:

```sh
busctl --user call org.freedesktop.Notifications /org/freedesktop/Notifications org.freedesktop.Notifications GetServerInformation
```

Diz `Plasma` ou `Ilha`; com o nome sem dono, dá erro (não use `notify-send` nesse caso: ele espera até 60 s).

1. **Ligar (o Plasma é o dono).** Com a opção desligada (`op islandOwnsNotifications 0`) e o dono sendo o Plasma, ligue "A ilha cuida das notificações e dos sons" nas Configurações. Os painéis somem e voltam; o dono passa a ser a Ilha (`Ilha`). `notify-send -a Teste "Oi"` aparece só na ilha, sem o popup do Plasma por cima do entalhe. Em `journalctl --user -u plasma-plasmashell.service` há um reinício só. Anote se o plasmashell novo subiu sem popups de notificação e sem erro.
2. **Ligar de novo com a Ilha já dona.** Desligue e ligue a opção sem o Plasma ter tomado o nome: não deve haver reinício na ligada com o nome livre (confira que `systemctl --user show plasma-plasmashell.service -p NRestarts` não sobe, e que o painel não pisca).
3. **Desligar.** Desligue a opção: os painéis somem e voltam, e o dono passa a ser o Plasma (`Plasma`). `notify-send -a Teste "Oi"` volta ao popup do Plasma e a ilha só observa (o sino mostra a notificação).
4. **Login.** Com a opção ligada (padrão), saia e entre na sessão. Se `ilha.service` subiu antes do plasmashell (`systemd-analyze --user critical-chain plasma-plasmashell.service` mostra `ilha.service` antes), o dono é a Ilha sem reinício nenhum. Se o plasmashell ganhou a corrida, a Ilha o reinicia uma vez, uns segundos depois de aparecer; confira em `journalctl --user -u plasma-plasmashell.service` que foi um reinício só, e que depois disso o dono é a Ilha. Anote qual dos dois aconteceu.
5. **Sem laço.** Com um programa de notificações que não seja o plasmashell tomando o nome antes (por exemplo `dunst`, se tiver), ligue a opção: a Ilha não reinicia o plasmashell e a opção mostra a nota "A ilha não conseguiu ficar com as notificações…". Desligar e ligar de novo tenta uma vez mais, nunca em laço.
6. **Desinstalar.** Com a Ilha dona, rode `./instalar.sh --desinstalar`: depois de parar a Ilha, o script reinicia o plasmashell; o dono volta a ser o Plasma e as notificações voltam ao popup dele. Com o plasmashell já dono do nome, o script não reinicia nada.
7. **A Ilha caindo.** Com a Ilha dona, `systemctl --user stop ilha` (ou `kill -9` no processo): o nome fica sem dono e nenhuma notificação aparece, sem reiniciar o plasmashell (decisão 0007). `systemctl --user start ilha` (ou o reinício automático do serviço, depois de uma falha) devolve o nome à Ilha, sem reiniciar o plasmashell, se ninguém o tomou. Anote se o plasmashell, enquanto isso, não pegou o nome sozinho.
8. **Sem systemd (opcional).** Se a unidade `plasma-plasmashell.service` não estiver ativa, o reinício usa `kquitapp6 plasmashell` e `kstart plasmashell`; só dá para conferir em uma sessão sem a unidade. Anote se o plasmashell novo subiu fora do serviço `ilha.service` (para ele não morrer junto com a Ilha).
9. **Recolocar Notificações (issue 134).** Só o plasmashell de verdade mostra se a escrita do script funciona (`writeConfig` não foi experimentada). Antes de cada tentativa, anote a linha `extraItems=` da seção do `org.kde.plasma.systemtray` em `~/.config/plasma-org.kde.plasma.desktop-appletsrc`.
   - **Já está lá.** Com Notificações na bandeja, desligue a opção com a Ilha dona: o plasmashell reinicia e `extraItems` fica igual ao que era (nada escrito).
   - **Falta.** Tire "Notificações" das entradas da bandeja (Configurar bandeja do sistema > Entradas) com a Ilha dona, e desligue a opção: antes do reinício o item volta à lista (`extraItems` termina em `org.kde.plasma.notifications`), nada mais muda na lista, e depois do reinício o ícone de Notificações aparece na bandeja. Confira se a escrita guardou a lista como lista (separada por vírgulas, sem aspas) e se a bandeja mostra os mesmos itens de antes mais Notificações. Se a escrita não pegar, anote como a lista ficou.
   - **Desinstalar.** Repita o "Falta" com `./instalar.sh --desinstalar`: o script conferido é `~/.local/share/ilha/recolocar-notificacoes.js` (instalado junto), a saída não mostra o aviso "não consegui conferir" e o item volta antes do reinício.
   - **Sem bandeja / falha.** Sem o miniaplicativo da bandeja em nenhum painel (ou com o plasmashell recusando o script, por exemplo com os widgets travados), o reinício segue e a opção mostra a nota "…não conseguiu recolocar o miniaplicativo Notificações…" (na desinstalação, o aviso no terminal). Recoloque Notificações à mão.
   - **A Ilha nunca tira.** Ligar a opção (assumir) não mexe em `extraItems`.

## Dock 01. A aba Dock e a dock parada (decisão 0008; `.scratch/dock/issues/01`)

Só se confere no Plasma real: a superfície, o vidro e o aviso do painel. A dock vem ligada: comece por `op dockOn 0` e `op dockHidePanel 0`. `op` é o atalho dos outros roteiros para gravar uma chave no `~/.config/ilharc`.

1. **Desligada.** Com `dockOn` em 0, nada aparece na borda de baixo. Nas Configurações há a aba Dock, entre Monitores e Sobre; só "Mostrar a dock" responde, e as outras linhas dizem "Precisa de “Mostrar a dock” ligado".
2. **Ligar.** Ligue "Mostrar a dock": uma prateleira arredondada aparece centrada na borda de baixo, com os ícones do gerenciador de arquivos e do navegador padrão do sistema, do Konsole e das Configurações do Sistema (os que estiverem instalados), no tema de ícones do sistema. Nenhum painel do Plasma some nem muda.
3. **Abrir.** Clique em cada ícone: o app abre. Clique na folga entre a prateleira e a borda da tela, e ao lado da prateleira: o clique vai para a janela de baixo.
4. **Janelas.** Uma janela maximizada passa por baixo da dock (ela ainda não reserva faixa nem se esconde: issue 04). "Mostrar área de trabalho" não a esconde.
5. **Vidro.** Com o efeito Desfoque do KWin ligado, o que está atrás da prateleira aparece desfocado, só dentro dos cantos redondos. Desligue "Vidro": o fundo fica na cor do tema da ilha, com a opacidade escolhida. Desligue o efeito Desfoque nas Configurações do Sistema com "Vidro" ligado: o fundo fica liso, sem borrão quadrado em volta.
6. **Aparência.** Mexa em tamanho dos ícones, espaço, opacidade do fundo (em 0 fica só a borda), cantos, folga até a borda e fundo desligado: a dock muda na hora e continua centrada.
7. **Largura máxima.** Com a largura máxima em 30% e fixados de sobra (`op dockPinned` com vários ids, um por linha), a prateleira para em 30% da tela e a roda do mouse rola os ícones.
8. **Painel do Plasma.** Com um painel do Plasma na borda de baixo, "Mostrar a dock" mostra a nota "Há um painel do Plasma na borda de baixo (…)". Com o painel sempre visível, a dock fica logo acima dele, sem cobri-lo; com o painel flutuante ou que se esconde, por cima. Tire o painel da borda de baixo: a nota some. Anote se um painel que se esconde sozinho continua sendo visto enquanto está escondido.
9. **Ilha embaixo.** Leve a ilha para a borda de baixo (aba Posição): a dock some dessa tela e "Mostrar a dock" fica esmaecida com "A ilha está na borda de baixo, onde a dock fica". De volta ao topo, a dock volta.
10. **Monitores.** Com duas telas e "Em todos os monitores", há uma dock em cada tela com ilha; "Só no monitor principal" deixa só a da principal. Com a ilha em "segue o mouse", a dock fica parada na principal. Desligue e religue uma tela: a dock dela some e volta, sem ir parar em outra tela.
11. **Perfis e Redefinir.** Um perfil guarda as opções da aba Dock; Redefinir desliga a dock e volta os padrões, sem apagar os fixados (`dockPinned`).

## Dock 02. Apps abertos, ponto e cliques (decisão 0008; `.scratch/dock/issues/02`)

Só se confere no Plasma real: os nomes da API do KWin (`skipTaskbar`, `demandsAttention`, `closeWindow`, `desktopFileName`) só foram exercitados contra um KWin de mentira. Com a dock ligada.

1. **Ponto.** Abra o gerenciador de arquivos (fixado): aparece um ponto sob o ícone dele. Feche a janela: o ponto some.
2. **Não fixados.** Abra um app que não está fixado (o Kate, por exemplo): o ícone dele aparece depois de uma linha fina, com o ponto. Fechado, some com a linha. Duas janelas do mesmo app dão um ícone só.
3. **O ícone certo.** Abra apps de tipos diferentes e anote os que aparecem com a inicial em vez do ícone, ou duplicados ao lado do fixado: um app do Flatpak, um do Electron (VS Code, Discord), um navegador com um PWA instalado, um app antigo do X11 pelo XWayland.
4. **Trazer.** Com duas janelas de apps diferentes, clique no ícone do que está atrás: a janela vem para a frente. Minimize uma janela pelo botão dela e clique no ícone: ela volta.
5. **Minimizar.** Clique no ícone do app que está em foco: a janela é minimizada. Anote se o foco da janela se perde ao clicar na dock (ela não deve tomar o teclado).
6. **Outra área de trabalho.** Com um app em outra área de trabalho virtual, o ícone dele está na dock com o ponto; o clique leva até a área dele.
7. **Só a área atual.** Ligue "Só os apps da área de trabalho atual": o app da outra área some da dock (o fixado fica, sem o ponto), e volta ao trocar para a área dele.
8. **Botão do meio.** Clique com o botão do meio num app aberto: abre outra janela (ou o app traz a que já tem, se for de janela única).
9. **Fora da dock.** Não aparecem: as Configurações da Ilha, os painéis e a área de trabalho do Plasma, menus, e janelas que a barra de tarefas do Plasma também não mostra (a janela do "imagem em imagem" do navegador, por exemplo).
10. **Ponto e linha desligados.** "Ponto sob os apps abertos" e "Linhas separadoras" desligadas tiram o ponto e a linha; os apps abertos continuam lá.
11. **A ilha não mudou.** O item do app em foco na pílula, o esconder com janela maximizada e o mosaico seguem como antes.

## Dock 03: ampliação e pulo

Com a dock ligada e alguns apps fixados.

- [ ] Passar o mouse pela dock: o ícone sob o mouse cresce para cima, os vizinhos crescem menos e se afastam, a prateleira alarga para os dois lados e o vidro acompanha. Ao sair, tudo volta.
- [ ] Clicar no topo de um ícone ampliado (acima da prateleira) vale como clique nele; clicar ao lado da prateleira ou acima dos ícones em repouso passa para a janela de trás.
- [ ] Na aba Dock, ampliação em 100%: nada cresce. Mudar o alcance: a onda pega mais ou menos vizinhos.
- [ ] Clicar num app fechado: o ícone pula até a janela aparecer e para ao fim daquele grupo de pulos; o ponto fica no chão.
- [ ] Abrir um app por fora da dock (pelo menu do Plasma): o ícone dele pula três vezes.
- [ ] Com "pular ao abrir" desligado, nenhum dos dois pula; um app que pede atenção (por exemplo, um terminal com `sleep 5; kdialog --msgbox oi` e o foco em outra janela) ainda pula.
- [ ] Aba Animações em "parcial": a onda continua, o pulo some. Em "nenhuma": o ícone troca de tamanho sem transição. A velocidade e o limite de quadros valem para a dock.
- [ ] Reiniciar a Ilha com apps abertos: nenhum ícone pula na chegada.

## Dock 10: o painel do Plasma sai e volta (decisão 0009)

Antes, guarde cópias: `cp ~/.config/plasma-org.kde.plasma.desktop-appletsrc ~/.config/plasmashellrc ~/copia-do-plasma/`.

- [ ] Com um painel do Plasma embaixo, ligar a dock: a área de trabalho pisca por alguns segundos e o painel some; a dock fica rente à borda. Existe `~/.local/share/ilha/painel-do-plasma/applets`.
- [ ] Desligar a dock: pisca de novo e o painel volta igual (widgets, ordem, bandeja, altura, flutuante). A pasta do guardado some.
- [ ] Com a dock ligada, desligar "Tirar os painéis do Plasma": o painel volta e a dock fica logo acima dele. Religar: o painel sai.
- [ ] Com a dock ligada, sair da sessão e entrar de novo: o painel continua fora, sem piscar na entrada.
- [ ] Encerrar a Ilha com a dock ligada e rodar `ilha --restaurar-painel`: o painel volta.
- [ ] Com mais um painel no topo ou na lateral, e outro num segundo monitor: todos saem e todos voltam.

## Dock 04: esconder

Com a dock ligada. Para não reiniciar o plasmashell a cada teste, deixe "Tirar os painéis do Plasma" como já está.

- [ ] Padrão ("janela por cima"): arrastar uma janela para cima da dock: depois de 0,4 s ela desce para fora da tela. Tirar a janela: ela volta.
- [ ] Com a dock escondida, encostar o mouse na borda de baixo, na largura da dock: ela sobe. Parar o mouse na última linha: ela fica. Sair: ela desce depois da espera.
- [ ] Cliques na janela logo acima da borda (fora das duas últimas linhas) chegam à janela.
- [ ] "O mouse sai": a dock só aparece com o mouse na borda. "Janela maximizada": só se esconde com uma janela maximizada na tela.
- [ ] "Nunca": uma janela maximizada para acima da dock; ao trocar para outro modo, a janela maximizada volta a ocupar a tela toda.
- [ ] Esperas e durações: mudar cada uma e ver o efeito; "borda que traz de volta" em 12 px: a dock vem antes de o mouse tocar a borda.
- [ ] Vídeo em tela cheia: a dock some e a borda não a traz. Com a guarda desligada: a borda a traz por cima do vídeo.
- [ ] Com a dock escondida, clicar num app fechado (trazendo-a pela borda): ela fica até o app abrir e mais 1,5 s.
- [ ] Com a dock escondida, um app pede atenção: o ícone dele sobe sozinho, pula e desce. Em "A dock aparece": a dock inteira sobe por uns 2,5 s. Em "Nada": nada.
- [ ] A ilha, no topo, não muda de lugar em nenhum dos modos.

## Dock 05: lixeira e menu

- [ ] A lixeira aparece no fim da dock, depois de uma linha; vazia e com algo dentro o ícone muda (apague um arquivo de teste seu para ver).
- [ ] Clique: o gerenciador de arquivos abre na lixeira.
- [ ] Botão direito: um menu abre logo acima do ícone, sem cobrir a dock, com "Abrir a lixeira" e "Esvaziar a lixeira". Clique fora ou Esc: fecha.
- [ ] "Esvaziar a lixeira": vira "Clique de novo para esvaziar" e o menu fica; o segundo clique esvazia (só com algo seu que possa ir embora). Com a lixeira vazia a linha fica esmaecida.
- [ ] Com a dock no modo que se esconde e uma janela por cima: com o menu aberto a dock fica.
- [ ] Opção "Lixeira" desligada: o ícone sai.

## Dock 06: menus e lista de janelas

- [ ] Botão direito num app fixado e fechado: "Nova janela" e "Desafixar da dock". Num navegador: também as ações dele (janela anônima, por exemplo); escolher uma a abre.
- [ ] Botão direito num app aberto e não fixado: "Fixar na dock" o põe entre os fixados (some a linha antes dele); fechado o app, o ícone fica. "Desafixar" o tira. Reiniciar a Ilha: os fixados continuam.
- [ ] "Fechar" numa janela de teste: fecha. Com duas janelas de teste do mesmo app: "Fechar todas as janelas" fecha as duas.
- [ ] Clique num app com duas janelas: abre a lista pelos títulos; escolher uma a traz para a frente (indo à área de trabalho dela). Com uma janela só, o clique traz ou minimiza como antes.
- [ ] Clique fora e Esc fecham o menu e a lista.

## Dock 07: arrastar

- [ ] Arrastar um fixado para o lado: ele acompanha o mouse e uma linha mostra onde cai; soltar muda a ordem. Reiniciar a Ilha: a ordem continua.
- [ ] Um clique curto (sem andar 10 px) continua abrindo o app.
- [ ] Arrastar do Dolphin um arquivo de teste seu até a lixeira da dock: o ícone da lixeira destaca; soltar manda o arquivo para a lixeira, e dá para restaurá-lo pelo Dolphin.
- [ ] Com a dock escondida, arrastar um arquivo até a borda: anote se ela volta (pode não voltar: o compositor não avisa a dock durante o arrasto).

## Dock 08: grade de apps

- [ ] O botão dos apps é o primeiro ícone da dock. Clique: a grade cobre a tela, sobre o vidro, com a busca já em foco (digitar sem clicar filtra).
- [ ] Os apps estão em ordem alfabética; a roda do mouse rola a lista.
- [ ] Digitar parte de um nome, sem acentos: só os que casam ficam; Enter abre o primeiro e a grade fecha.
- [ ] Clique num app: abre e a grade fecha. Esc, e o clique fora de um ícone: fecham sem abrir nada.
- [ ] Depois de fechar a grade ou um menu da dock sem abrir nada, a janela que estava em foco volta a receber o teclado.
- [ ] Com o efeito Desfoque do KWin desligado: o fundo fica quase liso e os nomes se leem.
- [ ] Opção "Botão dos apps" desligada: o botão sai da dock.

## Dock 09: lâmpada mágica

Antes: copie `~/.config/kwinrc` e anote, nas Configurações do Sistema, o efeito de minimizar em uso.

- [ ] Ligar "Lâmpada mágica ao minimizar": minimizar uma janela a encolhe com o efeito, sem reiniciar o KWin. Anote para onde ela encolhe.
- [ ] Desligar a opção: o efeito de antes volta; o `kwinrc` fica igual à cópia.
- [ ] Ligada a opção, desligar a dock: o efeito de antes volta. Religar a dock: a lâmpada volta.
- [ ] Ligada a opção, reiniciar a Ilha e depois desligar a opção: volta o efeito de antes de tudo.
- [ ] Desinstalar com a opção ligada: o efeito de antes volta.

## Dock 11: o vidro sempre ligado

- [ ] A dock tem o que está atrás desfocado, uma borda de luz mais forte no alto e à esquerda, e uma sombra leve em volta.
- [ ] Na aba Dock não há mais "Fundo" nem "Vidro". "Opacidade do fundo" em 0%: fica só o vidro; em 100%: a cor cheia, ainda com a borda de luz.
- [ ] Desligar as opções de vidro da ilha não muda a dock.
- [ ] Com o efeito Desfoque do KWin desligado: o fundo da dock fica quase liso, com a borda de luz e a sombra.
- [ ] Com o mouse sobre a dock, o vidro alarga junto com os ícones; escondida, não sobra nada na borda da tela.
