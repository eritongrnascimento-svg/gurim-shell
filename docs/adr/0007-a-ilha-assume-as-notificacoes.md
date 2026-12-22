# A ilha assume as notificações, reiniciando o plasmashell

Decisão do usuário (2026-12-03), que substitui o redesenho do modo ligado da decisão 0003 e a regra "nunca reinicia o plasmashell": com "A ilha cuida das notificações e dos sons" ligada, a própria Ilha tira o serviço de notificações do Plasma e o assume, e a opção passa a vir ligada por padrão. Motivo: só observando, cada notificação aparecia duas vezes (o aviso da ilha e o popup do Plasma, este por cima do entalhe), e tirar o miniaplicativo de notificações à mão não é coisa que se peça ao usuário.

O plasmashell registra o nome `org.freedesktop.Notifications` sem permitir troca e não o retoma sozinho (`docs/pesquisa/devolucao-das-notificacoes.md`); o único caminho é reiniciá-lo. Então:

- Ligada: a Ilha pede o nome na fila, sem permitir troca. Se o plasmashell é o dono, a Ilha o reinicia (uma vez por partida ou por ligada da opção); ela herda o nome enquanto ele está morto, e o plasmashell novo é recusado e fica sem popups (situação 4 da pesquisa). Os painéis somem por alguns segundos.
- Desligada pelo usuário, ou a Ilha desinstalada: ela solta o nome e reinicia o plasmashell, que o pede de novo.
- A Ilha cai ou é encerrada sem devolver: ninguém mostra notificações até ela voltar (o serviço do systemd a reinicia) ou o plasmashell ser reiniciado.
- Se o reinício não dá o nome à Ilha, ela não insiste: fica observando, e a opção mostra o motivo.

Emenda (2026-12-03, decisão do usuário): ao devolver (a opção desligada, a desinstalação), se a bandeja do sistema do Plasma está sem o miniaplicativo de Notificações, a própria Ilha o recoloca antes de reiniciar o plasmashell, pela interface pública de scripts dele (`org.kde.PlasmaShell.evaluateScript`). Sem ele o plasmashell reiniciado não pede o nome e ninguém mostra notificações (visto na máquina do usuário). É a única mudança que a Ilha faz na configuração do Plasma; ela nunca tira o miniaplicativo.

Fora do alcance: o `plasmanotifyrc` e o modo "Não perturbe" do Plasma como truque para esconder os popups.
