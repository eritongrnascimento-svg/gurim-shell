# A dock entra

> O ponto "a Ilha nunca mexe nos painéis do Plasma" foi mudado pela decisão 0009: com a dock ligada, os painéis saem e voltam depois.

Em 2026-12-03 o usuário pediu a dock, que a especificação do núcleo e a decisão 0004 deixavam fora. Ela entra como parte da Ilha: desenhada pelo mesmo processo, em superfície própria, com uma aba Dock nas Configurações. Isto substitui o "continua fora: a dock" da decisão 0004; o resto dela vale.

A referência de comportamento é a dock do macOS, não a do mod. A dock do mod é a barra de tarefas do Windows com outra aparência: fixados, prévias de janela e menus são do Windows, não há lixeira nem borda lateral, e a aba Dock do mod é uma linha de texto. Do mod ficam as opções de esconder, ampliação, pulo e aparência, com os mesmos padrões. É a primeira parte da Ilha em que o mod não é a fonte única.

Nada é baixado. O roteiro `macos-plasma.sh`, que deu origem ao pedido, monta a dock com um painel do Plasma, o `icontasks`, o `plasma-drawer` e o tema WhiteSur. A Ilha escreve o seu: os ícones vêm do tema do sistema, o vidro é o da decisão 0006, e a grade de apps em tela cheia é código novo sobre o modelo do lançador que já existe. O `icontasks` e o `plasma-drawer` (ambos GPL-2.0 ou posterior, pelos cabeçalhos dos arquivos) podem ser consultados; a Ilha é GPL-3.0.

## Considered Options

- **De onde vêm os apps abertos.** Escolhido: estender o script do KWin da decisão 0005 (o app de cada janela, minimizada, área de trabalho, pedindo atenção; minimizar e fechar). Nova janela não passa pelo KWin: é abrir o `.desktop` de novo. Descartado: a `libtaskmanager` do Plasma, que vem pronta mas usa o protocolo `org_kde_plasma_window_management`, restrito ao Plasma, contra a decisão 0002.
- **Mira da lâmpada mágica.** O KWin só sabe o retângulo do ícone por esse mesmo protocolo restrito. Sem ele, o efeito mira no ponteiro: certo ao minimizar clicando no ícone da dock, impreciso ao minimizar por fora dela. Aceito assim. Declarar o protocolo só para isso fica como tarefa futura, com a exceção à decisão 0002 registrada na hora.
- **Painéis do Plasma.** A Ilha nunca remove nem altera painéis do usuário (o roteiro apaga todos). Se há um painel na mesma borda, a aba Dock avisa em uma linha. A dock fica logo acima de um painel sempre visível, sem cobri-lo (o usuário trocou o "por cima" inicial em 2026-12-03, porque cobrir um painel em uso atrapalha mais); por cima só de um painel flutuante ou que se esconde, que não reserva faixa.

## Consequências

- A dock vem ligada (decisão do usuário em 2026-12-07; antes vinha desligada); desliga-se na aba Dock. Suas opções entram nos Perfis e no Redefinir como as outras.
- O gerador do catálogo, que só lia o mod, ganha uma lista de opções próprias da Ilha; "Dock" sai das abas removidas.
- A única configuração do sistema que a dock toca é o efeito de minimizar do KWin, e só com a opção da lâmpada mágica ligada; desligar devolve o que estava.
- Os testes seguem a decisão 0004: nunca abrem, minimizam ou fecham janelas da sessão real, nem esvaziam a lixeira, nem trocam efeitos do KWin; tudo com fontes simuladas, e o que só se vê no Plasma vira roteiro manual.
