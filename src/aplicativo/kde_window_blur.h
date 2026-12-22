// O desfoque de verdade (decisão 0006): o KWindowEffects do KF6WindowSystem pede ao KWin, pelo
// protocolo da sessão, que desfoque a região atrás da janela, como os painéis do Plasma fazem. Só o
// aplicativo liga este: os testes passam um falso (tests/apoio/fake_window_blur.h).
#pragma once

#include "fontes/window_blur.h"

#include <KWindowEffects>

class KdeWindowBlur : public WindowBlur {
public:
    void setRegion(QWindow *window, const QRegion &region) override
    {
        // Região vazia desliga: ligar com ela vazia desfocaria a janela inteira (a doc do KWindowEffects).
        KWindowEffects::enableBlurBehind(window, !region.isEmpty(), region);
    }
};
