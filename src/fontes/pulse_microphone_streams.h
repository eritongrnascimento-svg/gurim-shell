// As gravações em curso do servidor de som da sessão (PulseAudio ou o PipeWire dele), pela
// KF6PulseAudioQt: um `SourceOutput` por gravação, com o app dono, o processo, se grava o monitor de
// uma saída e se está parada. Só lê: nada aqui muda volume, mudo nem dispositivo. Só o aplicativo a
// cria; nenhum teste a liga, então nenhum teste alcança o servidor de som (a conferência é o roteiro
// manual dos indicadores de privacidade).
#pragma once

#include "microphone_privacy.h"

#include <QTimer>

class PulseMicrophoneStreams : public MicrophoneStreams {
    Q_OBJECT
public:
    explicit PulseMicrophoneStreams(QObject *parent = nullptr);

    bool available() const override;
    QList<MicrophoneRecording> recordings() const override;

private:
    QTimer m_notify; // várias mudanças do servidor viram um aviso só
};
