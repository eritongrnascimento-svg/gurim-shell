# Aplicativo próprio em vez de plasmoid

A ilha roda como um processo separado em C++ e Qt Quick, com uma superfície layer-shell por entalhe e por painel, e não como plasmoid dentro do plasmashell. A réplica fiel exige desenhar tudo do zero (o mod desenha a ilha, os painéis e as Configurações à mão, sem conjunto de controles), o que não cabe nas regras de um painel do Plasma; além disso um plasmoid dependeria de interfaces QML privadas que mudam entre versões menores. Os painéis do Plasma do usuário ficam intocados.

## Consequences

- A janela de Configurações usa componentes próprios; do KDE entram só os diálogos de cor, de arquivo e de fonte. Kirigami e o módulo das Configurações do Sistema não são usados.
- Só a sessão Wayland é atendida.
- No estilo Fixo, só uma superfície reserva a faixa: as zonas reservadas de superfícies diferentes se somam (três entalhes de 36 px reservaram 108 px no Plasma 6.8.3), e a de um entalhe de canto só vale com a borda exclusiva declarada. A faixa reservada ocupa a largura inteira da tela, então as janelas maximizadas param abaixo da ilha.
