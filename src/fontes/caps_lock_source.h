// Fonte do sistema: o Caps Lock, ligado ou não. Usada pelo aviso do Caps Lock.
#pragma once

#include <QObject>

class CapsLockSource : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    virtual bool on() const = 0;
signals:
    void changed();
};
