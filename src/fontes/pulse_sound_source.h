// A fonte de som de verdade: o servidor PulseAudio (PipeWire) da sessão, pela KF6PulseAudioQt.
// Só o aplicativo a cria. Nenhum teste a liga: os caminhos de escrita são exercitados contra
// a fonte simulada, e a conferência com o servidor real é o roteiro manual do som.
#pragma once

#include "sound_source.h"

#include <QTimer>

class PulseSoundSource : public SoundSource {
    Q_OBJECT
public:
    explicit PulseSoundSource(QObject *parent = nullptr);

    SoundState state() const override;
    void setVolume(double volume) override;
    void setMuted(bool muted) override;
    void setDefaultOutput(const QString &id) override;
    void setDefaultInput(const QString &id) override;
    void setStreamVolume(quint32 stream, double volume) override;
    void setStreamMuted(quint32 stream, bool muted) override;
    void setMicrophoneMuted(bool muted) override;

private:
    // Várias mudanças do servidor de uma vez viram um só aviso.
    QTimer m_notify;
};
