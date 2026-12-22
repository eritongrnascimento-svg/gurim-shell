// O desfoque do que está atrás de uma janela (decisão 0006). O compositor é quem desfoca: a ilha
// só diz a região. O de verdade (src/aplicativo/kde_window_blur.h) usa o KWindowEffects do KF6,
// que pede o desfoque ao KWin pelo protocolo da sessão; os testes passam um falso, que anota a
// região pedida para cada janela.
#pragma once

#include <QRegion>

class QWindow;

class WindowBlur {
public:
    virtual ~WindowBlur() = default;
    // A região da janela (em pixels lógicos, do canto dela) que o compositor desfoca; o resto
    // fica como está. Vazia: nenhuma, e o desfoque da janela é desligado.
    virtual void setRegion(QWindow *window, const QRegion &region) = 0;
};
