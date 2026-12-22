# 0009: A dock tira o painel do Plasma

Data: 2026-12-04. Muda um ponto da decisão 0008 ("a Ilha nunca mexe nos painéis do Plasma").

## Contexto

Com a dock ligada, o painel do Plasma na borda de baixo sobra: a dock fica logo acima dele, e a tela ganha duas faixas de ícones. O usuário pediu que, ao ligar a dock, o painel seja guardado e desativado, e que volte como estava ao desligar a dock.

O Plasma não tem como desligar um painel. Pelo que a interface de scripts do plasmashell oferece (Plasma 6.8: `hiding`, `remove()`), só há duas saídas: ocultar automático, que traz o painel de volta sempre que o mouse encosta na borda, por baixo da dock; ou remover o painel.

## Decisão

Enquanto a dock está ligada e à mostra, a Ilha **remove** todos os painéis do Plasma e os **devolve iguais** quando a dock é desligada. Vale por padrão; a opção "Tirar os painéis do Plasma" (aba Dock) desliga, e aí a dock fica logo acima do painel de baixo, como na decisão 0008.

- O que é guardado: os grupos do painel em `plasma-org.kde.plasma.desktop-appletsrc` (`[Containments][id]` com os widgets e a bandeja) e em `plasmashellrc` (`[PlasmaViews][Panel id]`), em `~/.local/share/ilha/painel-do-plasma/`. Fora do `ilharc`, para Redefinir, Perfis e Exportar não o apagarem. Um guardado que existe nunca é regravado.
- Como: a Ilha para o plasmashell, espera o processo sair (só então os arquivos dele valem), mexe nos arquivos e o inicia de novo. A área de trabalho pisca por alguns segundos em cada troca.
- Quando devolve: só por escolha do usuário (dock desligada ou a opção desligada), e ao iniciar a Ilha se há um guardado e a dock está desligada. Nunca ao encerrar a Ilha (sair da sessão reiniciaria o plasmashell) nem porque uma tela sumiu por um instante. O desinstalador devolve com `ilha --restaurar-painel`.
- Se, na falta do painel, o Plasma deu os números dele a outro painel ou widget, o painel volta com números novos.
- Todos: qualquer borda e qualquer monitor, também os sem dock e os de uma tela desligada (decisão do usuário em 2026-12-07; antes, só os da borda de baixo das telas da dock). Quem já tinha um guardado de antes disso precisa desligar e religar a dock para os outros painéis saírem.

## Alternativas rejeitadas

- **Ocultar automático**: instantâneo e sem risco, mas o painel reaparece sob a dock.
- **Remover pelo script do plasmashell, com ele rodando**: sem piscar ao ligar, mas o arquivo pode não ter ainda o estado do painel, e não se sabe quando o Plasma o regrava.
- **Recriar o painel por script a partir de uma descrição**: sem reinício, mas não devolve o painel igual (a bandeja e as configurações de cada widget).

## Consequências

- Com a dock ligada por padrão (2026-12-07), os painéis saem já na primeira partida da Ilha, também em quem atualiza sem nunca ter mexido em "Mostrar a dock", e no Redefinir. A troca espera o reinício do plasmashell pedido pelas notificações (decisão 0007).
- A Ilha passa a escrever em dois arquivos de configuração do Plasma. Sem a Ilha e com a dock ligada, o painel fica guardado na pasta acima até alguém rodar `ilha --restaurar-painel`.
- Sem o painel não há bandeja, relógio nem menu do Plasma: quem liga a dock conta com a ilha para isso.
- Depende do formato desses arquivos (conferido no Plasma 6.8.3, e no arquivo que um Plasma 6.6 novo grava, com a bandeja guardada dentro do grupo do painel).
- As opções da dock entram nos Perfis: um perfil trocado sozinho (perfis automáticos) que ligue ou desligue a dock reinicia o plasmashell sem ninguém pedir.
- Não conferido: se o Plasma ainda mostra notificações sem painel nenhum, para quem desligou as notificações da ilha.
- No formato antigo do Plasma, com a bandeja num grupo à parte (`SystrayContainmentId`), a Ilha não tira o painel.
