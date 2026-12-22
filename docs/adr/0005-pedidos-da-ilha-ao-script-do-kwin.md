# Pedidos da Ilha ao script do KWin

O script `ilha-janelas` (decisão 0002) só informava. A Ilha precisa também mandar pedidos a ele: trazer uma janela para a frente (o clique no app em foco, issue 90) e, depois, arrumar janelas (o mosaico, issue 86). A ilha não pode fazer isso sozinha: o Wayland não deixa um cliente ativar a janela de outro, e o KWin só aceita `workspace.activeWindow = janela` de dentro de um script.

## Decisão

O script pergunta, a Ilha responde quando tiver o que pedir (long-poll por D-Bus, só com interfaces públicas):

- O script chama `io.github.ilha /Janelas io.github.ilha.Janelas.Pedir` com `callDBus` e um callback. A Ilha segura a resposta (resposta atrasada, `QDBusMessage::setDelayedReply`) até haver um pedido; sem nenhum, responde `[]` a cada 20 s (o KWin desiste da chamada em 25 s).
- A resposta é um texto JSON: uma lista de pedidos `{"op": "...", ...argumentos}`. O script executa cada um (`operacoes[op]` em `main.js`; `op` desconhecido ou texto que não se entende é ignorado) e pergunta de novo.
- Do lado da Ilha, `KWinWindowState::request(QJsonObject)` enfileira um pedido (no máximo 16; a fila se perde se o KWin sai). `WindowStateSource::activate(id)` é o atalho do pedido `activate`.
- As janelas do relato (`windows` e `active`) trazem `id` (o `internalId` do KWin) e `title`, e é por esse `id` que os pedidos as acham.
- Sem a Ilha no barramento a chamada falha sem chamar o callback e o laço do script para; a Ilha, ao voltar, recarrega o script (decisão 0002), que começa de novo.

Pedidos de hoje: `activate {id}`, que restaura a janela se minimizada e a ativa (mod: `ActivateApp`, 118622), e os do mosaico do KWin (issue 86, decisão 0004): `mosaicLayout {screen, layout}`, `mosaicTiling {screen, on}`, `mosaicAll {on}` e `monocle {screen}`, que montam e desmontam os blocos do monitor e tomam o monitor com a janela em foco. Quem precisar de outro acrescenta uma entrada em `operacoes` no script e um método que chame `request`, com o teste dele em `tests/kwin/teste_script_do_kwin.cpp`. Um pedido que falha dentro do script não para o laço (o script volta a perguntar); sem isso o `activate` morreria junto.

## Alternativas descartadas

- O script registrar um atalho global (`registerShortcut`) que a Ilha aciona pelo kglobalaccel: não leva argumentos (qual janela?).
- Chamar um método do KWin direto da Ilha: nenhum é público para ativar uma janela por identificador.
- O script consultar a Ilha de tempos em tempos: gasta o processador sem pedido nenhum e atrasa o clique.

## Consequência

Qualquer programa da sessão pode chamar `Pedir`, mas só rouba a resposta do script (que pergunta de novo); não pode mandar pedidos. `Informar` já aceita só relatos com a forma esperada.
