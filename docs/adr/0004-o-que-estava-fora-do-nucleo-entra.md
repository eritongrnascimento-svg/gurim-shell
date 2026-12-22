# O que estava fora do núcleo entra

Em 2026-12-01, com as tarefas do núcleo prontas e verificadas, o usuário pediu para construir também os itens e painéis que a especificação deixava fora do núcleo: clima, anotações, tarefas, atalhos para lembrar, pastas e lugares, prateleira, papéis de parede, letras de música, visualizador de áudio, uso de IA, lançador, comandos, atualizações, timer, cronômetro, Pomodoro e alarmes, uso do processador e da memória, velocidade da rede, unidades USB, lixeira, áreas de trabalho virtuais, idioma do teclado, indicadores de privacidade, relógios de outras cidades, a pílula como barra de progresso, o anel da bateria, komorebi, o botão de energia, o que é copiado em um balão e o aviso das novidades depois de atualizar. Cada um vira uma tarefa própria (issues 62 a 88) e só deixa de ser opção esmaecida quando a função existe.

Equivalentes escolhidos para o que é do Windows:

- **komorebi**: o mosaico do próprio KWin (Meta+T) e as áreas de trabalho do Plasma. Escolha do usuário; o Krohnkite e "sem equivalente" foram descartados.
- **Atualizações** (winget e Windows Update): o PackageKit pelo D-Bus, o mesmo que o Discover usa. A ilha só lista e abre o Discover; instalar pede a senha pelo próprio sistema.
- **Uso de IA**: os mesmos arquivos locais do mod (os logs do Codex em `~/.codex`, e a linha que o usuário põe na barra de status do Claude Code). Nada de conta, senha ou rede.

Continuam fora: a dock, o vidro, a sessão X11, a versão 3.4.0 do mod, os outros seis idiomas, ler backups do Windows, compilar Qt ou Plasma e publicar pacotes. As oito opções sem equivalente no Plasma continuam esmaecidas.

## Consequências

- A regra da decisão 0002 vale para todos: o que depende de um serviço que pode faltar (PackageKit, UDisks2, Klipper, a rede) vira opção esmaecida com o motivo, sem derrubar a ilha.
- O que usa a internet (clima, letras, fotos dos avisos) só acessa a rede com a opção ligada, e os testes nunca usam a rede.
- Os testes nunca desligam, reiniciam, suspendem, ejetam, esvaziam a lixeira, instalam atualizações nem trocam o papel de parede, o layout do teclado ou a área de trabalho da sessão real: tudo isso fica com fontes simuladas, e o que só se vê no Plasma vira roteiro manual.
