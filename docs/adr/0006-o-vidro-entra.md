# O vidro e o desfoque entram

Em 2026-12-02 o usuário pediu o efeito de vidro e o desfoque, que a especificação e a decisão 0004 deixavam de fora. Voltam às Configurações a cor "Vidro", as cinco opções de vidro do mod (vidro, vidro translúcido, luz e sombra, vidro fosco e a força do desfoque) e o modo da barra transparente que mostra o desfoque.

O desfoque do que está atrás da ilha é o do próprio KWin (o efeito Desfoque, pelo protocolo `ext_background_effect_v1`, o único de desfoque que o KWin 6.8 anuncia (conferido com `wayland-info`), que o `KWindowEffects::enableBlurBehind` do KF6 pede para a superfície da ilha, como os painéis do Plasma). A ilha não vê a tela no Wayland, então não desenha o desfoque ela mesma: ela pede a região (a forma da pílula, dos entalhes e dos painéis) e desenha por cima a tinta, a borda de luz e a sombra do mod.

## Consequências

- Como no mod (`LiquidGlassOn`, 29251: só com os efeitos de transparência do Windows, fora da economia de energia), sem o efeito Desfoque do KWin carregado ou com a economia de energia ligada o vidro não aparece e a ilha fica com a cor escolhida. A cor "Vidro" é outra coisa: uma névoa cinza quase opaca, sem desfoque (mod 3224).
- Conferido no Plasma 6.8 real com uma sonda (2026-12-02): o KWin desfoca só a região arredondada pedida numa superfície layer-shell transparente. `KWindowEffects::isEffectAvailable(BlurBehind)` respondeu falso mesmo assim; para saber se o efeito está carregado, ler `org.kde.KWin /Effects isEffectLoaded("blur")`.
- O que o KWin não deixa escolher por janela (por exemplo a força do desfoque, que é uma configuração global do efeito) segue a regra da decisão 0002: opção esmaecida com o motivo, ou o equivalente público mais próximo.
- A ilha só lê se o efeito Desfoque está carregado; nunca o liga, desliga nem configura. (Exceção posterior, da decisão 0008: a opção "Lâmpada mágica" da dock troca o efeito de minimizar, guardando e devolvendo o que estava.)
- Continuam fora: a dock, a sessão X11, a versão 3.4.0 do mod, os outros seis idiomas, ler backups do Windows, compilar Qt ou Plasma e publicar pacotes.
