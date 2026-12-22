// Substitutos do desfoque do vidro (decisão 0006): o que o KWin faria com a região, e se o efeito
// Desfoque está carregado. Nenhum efeito do KWin é tocado; o falso só anota o pedido de cada janela.
#pragma once

#include "fontes/blur_effect_source.h"
#include "fontes/window_blur.h"

#include <QHash>
#include <QList>
#include <QPair>

class QWindow;

class FakeWindowBlur : public WindowBlur {
public:
    void setRegion(QWindow *window, const QRegion &region) override
    {
        calls.append({window, region});
        regions.insert(window, region);
    }

    // A última região pedida para a janela (vazia: nenhuma, ou o desfoque desligado).
    QRegion regionOf(QWindow *window) const { return regions.value(window); }
    // Quantos pedidos a janela fez.
    int callsOf(QWindow *window) const
    {
        int count = 0;
        for (const auto &call : calls)
            count += call.first == window;
        return count;
    }

    QList<QPair<QWindow *, QRegion>> calls;
    QHash<QWindow *, QRegion> regions;
};

class FakeBlurEffect : public BlurEffectSource {
public:
    explicit FakeBlurEffect(bool loaded = true) : m_loaded(loaded) {}
    bool loaded() const override { return m_loaded; }
    void set(bool loaded)
    {
        m_loaded = loaded;
        emit changed();
    }

private:
    bool m_loaded;
};
