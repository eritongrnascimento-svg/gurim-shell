// O Caps Lock de verdade, pelo KModifierKeyInfo (KF6GuiAddons, nível A): no Wayland, o KWin
// informa o estado das travas pelo protocolo keystate. Só o aplicativo o usa (o alvo que
// liga o KF6GuiAddons); não dá para simular nos testes, ver o roteiro manual.
#pragma once

#include "caps_lock_source.h"

#include <KModifierKeyInfo>

class ModifierCapsLock : public CapsLockSource {
public:
    explicit ModifierCapsLock(KModifierKeyInfo &keys, QObject *parent = nullptr)
        : CapsLockSource(parent), m_keys(keys)
    {
        connect(&keys, &KModifierKeyInfo::keyLocked, this, [this](Qt::Key key, bool) {
            if (key == Qt::Key_CapsLock)
                emit changed();
        });
    }
    bool on() const override { return m_keys.isKeyLocked(Qt::Key_CapsLock); }

private:
    KModifierKeyInfo &m_keys;
};
