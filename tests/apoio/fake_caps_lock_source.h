// Substituto do Caps Lock: muda quando o teste manda.
#pragma once

#include "fontes/caps_lock_source.h"

class FakeCapsLockSource : public CapsLockSource {
public:
    bool on() const override { return m_on; }
    void set(bool on)
    {
        m_on = on;
        emit changed();
    }

private:
    bool m_on = false;
};
