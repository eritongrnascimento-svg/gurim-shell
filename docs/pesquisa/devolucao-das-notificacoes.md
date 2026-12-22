# Devolução das notificações: o plasmashell retoma o serviço sozinho?

Levantado em 2026-11-28 para a tarefa 03 e a decisão 0003. Máquina: CachyOS, plasma-workspace 6.8.3, Qt 6.12.1, barramento da sessão dbus-broker. Marcas: **[fonte]** lido no código; **[provado]** reproduzido em barramento privado por `devolucao-das-notificacoes.py`; **[inferido]** conclusão sem reprodução.

## Resposta

1. **A pergunta parte de uma premissa falsa: enquanto o plasmashell está rodando, nenhum processo consegue tirar dele o nome `org.freedesktop.Notifications`.** O plasmashell registra o nome sem permitir troca. O pedido da ilha é recusado, ou no máximo fica na fila [fonte + provado].
2. **O plasmashell não retoma sozinho.** Ele pede o nome quando o modelo de notificações é construído (na prática, quando o miniaplicativo de notificações carrega), sem entrar na fila, e não observa o nome ficar livre. Se o pedido dele falhou porque outro processo já era o dono, o nome fica **sem dono** quando esse processo sai, seja por saída limpa, falha ou fim de sessão [fonte + provado]. Um plasmashell novo (reiniciado) pede de novo; se há outro gatilho dentro do mesmo processo, não foi provado (ver abaixo).
3. **Não há mecanismo de devolução por interface pública que o código real do plasmashell atenda sem reiniciá-lo.** O critério "mecanismo proposto e provado" da tarefa não foi cumprido; o que existe está em "Caminhos possíveis".

O modo ligado da decisão 0003, como está escrito ("a ilha assume o serviço no lugar do Plasma e devolve ao sair"), não é realizável com o plasmashell rodando.

## O que o código do Plasma faz [fonte]

plasma-workspace `v6.8.3`, em `invent.kde.org/plasma/plasma-workspace`. Os arquivos citados são idênticos na tag `v6.7.0` (`git diff v6.7.0 v6.8.3` vazio para `server_p.cpp`, `server.cpp`, `serverinfo.cpp`, `notificationsmodel.cpp`, `utils.cpp` e `startkde/waitforname/`; em `shell/main.cpp` a diferença não toca a linha citada).

- `shell/main.cpp:188`: o plasmashell se marca, sem condição, como o único dono legítimo: `qApp->setProperty("_plasma_dbus_master", true)`. `libnotificationmanager/utils.cpp:130-132` lê essa propriedade em `Utils::isDBusMaster()`.
- `libnotificationmanager/server_p.cpp:103-105`: o registro do nome.
  ```cpp
  auto registration = dbusIface->registerService(notificationServiceName(),
      master ? QDBusConnectionInterface::ReplaceExistingService : QDBusConnectionInterface::DontQueueService,
      master ? QDBusConnectionInterface::DontAllowReplacement : QDBusConnectionInterface::AllowReplacement);
  ```
  Para o plasmashell: `ReplaceExistingService` + `DontAllowReplacement`. O Qt (`qtbase` v6.12.1, `src/dbus/qdbusconnectioninterface.cpp:262-264`) traduz em `DBUS_NAME_FLAG_DO_NOT_QUEUE | DBUS_NAME_FLAG_REPLACE_EXISTING`, sem `ALLOW_REPLACEMENT`. Ou seja: toma o nome de quem permite troca, não entra na fila, e ninguém toma dele.
- `server_p.cpp:106-109`: se o pedido falha, `init()` devolve `false` e o servidor fica inválido. Não há nova tentativa.
- `server_p.cpp:97-101`: a reação à perda do nome (`onServiceOwnershipLost`, linhas 426-448) só é conectada quando o processo **não** é o plasmashell. E essa reação só marca o servidor como inválido; não pede o nome de novo.
- `libnotificationmanager/notificationsmodel.cpp:47`: único lugar que chama `Server::self().init()`, na construção do modelo de notificações. Nenhum observador o chama de novo. O pedido acontece, portanto, uma vez por construção do modelo, não no início do processo.
- Quem constrói o modelo: `notificationsmodel.cpp:16-24` cria um novo sempre que o anterior já foi destruído, a pedido de `notifications.cpp:132-134`. Só o miniaplicativo de notificações instancia esse tipo: `applets/notifications/main.qml:174` e `:204`, e `applets/notifications/global/Globals.qml:429`, este um `pragma Singleton` (linha 8). Consequências: o plasmashell só pede o nome quando esse miniaplicativo carrega (normalmente junto com a bandeja, no início); se o miniaplicativo não está carregado, o plasmashell não pede o nome; e, enquanto o singleton viver, o modelo não é reconstruído e o pedido não se repete [inferido: o tempo de vida do singleton dentro do plasmashell não foi observado].
- `libnotificationmanager/serverinfo.cpp:120-124`: o único observador de troca de dono do nome só atualiza o texto "Notificações fornecidas por ..." do miniaplicativo (`applets/notifications/FullRepresentation.qml:639` e `:666`).
- Em `libnotificationmanager` não há `ReleaseName` nem `unregisterService` para este nome: o plasmashell nunca o solta por pedido.
- `/usr/share/dbus-1/services/org.kde.plasma.Notifications.service` (de `startkde/waitforname/`): com o nome sem dono, a primeira chamada de um aplicativo ativa `plasma_waitforname`, que só espera até 60 s (`waiter.h:27`) alguém registrar o nome. Ele não inicia nenhum servidor.

## O que foi reproduzido [provado]

`python3 docs/pesquisa/devolucao-das-notificacoes.py` cria um barramento privado (dbus-daemon, sem diretórios de serviço) para cada caso e confere o resultado; sai com 0 se tudo bate. O "plasmashell" do script é um substituto: um processo que faz um único `RequestName` com as opções acima e não reage a mais nada. O script aborta se o endereço for o do barramento da sessão ou se houver um plasmashell no barramento.

| # | Situação | Resultado |
|---|----------|-----------|
| 1 | Plasmashell é o dono; a ilha tenta tomar | Recusado. Aceitando fila, a ilha fica na fila e o plasmashell continua dono |
| 2 | Ilha é a dona, sem permitir troca, quando o plasmashell inicia | Plasmashell recusado e fora da fila. A ilha sai: nome **sem dono** nos três tipos de saída. Um plasmashell novo consegue o nome |
| 3 | Ilha é a dona, permitindo troca, quando o plasmashell inicia | O plasmashell toma o nome |
| 4 | Ilha na fila, sem permitir troca; o plasmashell cai e é reiniciado | A ilha vira dona; o plasmashell novo é recusado; a ilha sai: nome **sem dono** nos três tipos de saída |
| 5 | Ilha na fila, permitindo troca; o plasmashell cai e é reiniciado | A ilha vira dona enquanto o plasmashell está morto; o plasmashell novo toma o nome de volta |

## Os três casos

Só fazem sentido se a ilha chegou a ser a dona, o que exige que o plasmashell não fosse o dono naquele momento (situações 2 e 4).

- **Saída limpa** (a ilha fecha a conexão): nome sem dono; o plasmashell não retoma [provado, 2 e 4].
- **Falha** (SIGKILL): idêntico. Para o barramento, toda saída é a conexão fechando [provado, 2 e 4].
- **Fim de sessão** (SIGTERM na ilha): idêntico enquanto o barramento vive [provado, 2 e 4]. No encerramento real o barramento morre junto; na sessão seguinte vale a ordem de início: se o plasmashell pede primeiro, a ilha é recusada (1); se a ilha pede primeiro, vale 2 ou 3 conforme permita troca ou não [inferido: a ordem de início real não foi testada].

Com o nome sem dono, as notificações dos aplicativos se perdem: a chamada espera o `plasma_waitforname` e falha [inferido do código; não reproduzido].

## Caminhos possíveis

Nenhum cumpre o modo ligado como está na decisão 0003, e a lista pode não ser completa. A escolha é do orquestrador.

- **Reserva** (situação 5) [provado no substituto]: a ilha entra na fila permitindo troca. Só atende enquanto o plasmashell está morto, e o plasmashell retoma ao voltar. Não atrapalha ninguém, mas não dá a resposta embutida no uso normal.
- **Assumir no início da sessão e devolver reiniciando o plasmashell** (situação 2) [mecânica provada no substituto; o plasmashell real não foi testado]: a ilha precisa ter o nome, sem permitir troca, antes de o plasmashell criar o servidor dele; para devolver, a ilha solta o nome e o plasmashell precisa ser reiniciado (por exemplo `systemctl --user restart plasma-plasmashell.service`), com os painéis sumindo por alguns segundos. Ligar ou desligar a opção com a sessão em uso também exigiria esse reinício. Se a ilha falhar, o nome fica sem dono até alguém reiniciar o plasmashell.
- **Plasma sem o miniaplicativo de notificações** [inferido do código; nada testado]: se o usuário desativa "Notificações" na bandeja do sistema, o plasmashell não deveria pedir o nome, e a ilha poderia assumir e soltar à vontade. A devolução seria reativar o miniaplicativo; se isso faz o plasmashell pedir o nome na mesma sessão depende do tempo de vida do singleton acima. Mexe na configuração do Plasma do usuário, o que as regras de implementação restringem.

## O que não foi provado

- Nada foi executado com o plasmashell real: a regra de segurança proíbe tocar o da sessão. O comportamento dele vem da leitura do código; o barramento privado prova só a mecânica do D-Bus com as mesmas opções.
- O reinício do plasmashell como devolução é uma simulação (processo novo repetindo o pedido).
- Como garantir que a ilha peça o nome antes de o miniaplicativo de notificações carregar no início da sessão.
- Se recarregar o miniaplicativo de notificações (removê-lo e recolocá-lo, ou desativar e reativar na bandeja) faz o plasmashell pedir o nome de novo sem reiniciar. Só o plasmashell real responde.
- A sessão usa dbus-broker e a prova usou dbus-daemon. As regras de `RequestName` são da especificação do D-Bus e não devem diferir, mas isso não foi conferido no dbus-broker.
- O efeito do nome sem dono sobre os aplicativos (espera do `plasma_waitforname`).

Na sessão do usuário só houve leitura (`GetNameOwner`, `ListQueuedOwners`): o dono era o plasmashell antes e depois, sem ninguém na fila.
