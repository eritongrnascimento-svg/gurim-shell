// Fonte do sistema: o efeito Desfoque do KWin está carregado? Sem ele o vidro não aparece e a ilha
// fica com a cor escolhida (mod: g_transparencyEffects, 29227 e 29251). O desfoque a ilha só lê: nunca
// o liga, desliga nem configura (decisão 0006). O único efeito do KWin que a Ilha troca é o de
// minimizar, pela opção da dock (kwin_minimize_effect.h).
#pragma once

#include <QObject>

class BlurEffectSource : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    virtual bool loaded() const = 0;
signals:
    void changed();
};
