// Fonte do sistema: o som. O volume e o mudo da saída padrão, os dispositivos de saída e o
// som de cada aplicativo. Usada pelo item de volume, pelo painel de som e pelo mixer do
// painel "o que está tocando".
#pragma once

#include "modelo/sound_state.h"

#include <QObject>

class SoundSource : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;

    virtual SoundState state() const = 0;

    // Volumes de 0 a 1. Valem para a saída padrão ou para o som do aplicativo `stream`.
    virtual void setVolume(double volume) = 0;
    virtual void setMuted(bool muted) = 0;
    virtual void setDefaultOutput(const QString &id) = 0;
    // A entrada padrão (o microfone que os apps usam).
    virtual void setDefaultInput(const QString &id) { Q_UNUSED(id) }
    virtual void setStreamVolume(quint32 stream, double volume) = 0;
    virtual void setStreamMuted(quint32 stream, bool muted) = 0;
    // O mudo da entrada padrão (o botão do microfone).
    virtual void setMicrophoneMuted(bool muted) = 0;

signals:
    void changed();
};
