// O efeito Desfoque do KWin carregado ou não, por org.kde.KWin /Effects isEffectLoaded("blur").
// KWindowEffects::isEffectAvailable(BlurBehind) respondeu falso mesmo com o desfoque funcionando
// (decisão 0006), então a pergunta é esta.
#pragma once

#include "blur_effect_source.h"

#include <QDBusConnection>
#include <QTimer>

class KwinBlurEffect : public BlurEffectSource {
    Q_OBJECT
public:
    // `pollMs`: de quanto em quanto tempo pergunta de novo (o Effects do KWin não manda sinal).
    explicit KwinBlurEffect(const QDBusConnection &bus, int pollMs = 5000, QObject *parent = nullptr);

    bool loaded() const override { return m_loaded; }

private slots:
    void refresh();

private:
    QDBusConnection m_bus;
    QTimer m_poll;
    bool m_loaded = false;
};
