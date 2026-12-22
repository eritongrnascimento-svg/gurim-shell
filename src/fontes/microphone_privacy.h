// Os apps gravando o microfone, pelas gravações em curso do servidor de som (PulseAudio ou o
// PipeWire dele; a KF6PulseAudioQt lista os `SourceOutput`), no lugar do que o mod pergunta ao
// Windows: as sessões ativas de cada microfone (WatchMicrophones, 59103; PrivacyAudioEvents, 58993,
// avisa quando uma começa ou acaba). O servidor entra por `MicrophoneStreams`: o aplicativo passa o
// de verdade (pulse_microphone_streams.h) e nenhum teste liga o som real.
//
// Não é um app gravando o microfone: o que grava o monitor de uma saída (o visualizador da própria
// ilha, um gravador de tela), a gravação parada (corked), a do próprio processo (mod: 59146,
// `IsSystemSoundsSession`, as sessões do sistema) e o medidor "Peak detect" do painel de som do Plasma.
#pragma once

#include "privacy_source.h"

#include <QList>

// Uma gravação em curso no servidor de som.
struct MicrophoneRecording {
    QString app;        // application.name do cliente
    QString streamName; // o nome do fluxo, se o cliente não tiver nome
    qint64 pid = 0;     // application.process.id, 0 se não disse
    bool monitor = false; // grava o monitor de uma saída, não um microfone
    bool corked = false;  // parada
};

class MicrophoneStreams : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    // Dá para ler as gravações (o servidor respondeu).
    virtual bool available() const = 0;
    virtual QList<MicrophoneRecording> recordings() const = 0;
signals:
    void changed();
};

class MicrophonePrivacy : public PrivacySource {
    Q_OBJECT
public:
    // `ownPid`: o processo da ilha, cujas gravações não contam.
    MicrophonePrivacy(MicrophoneStreams &streams, qint64 ownPid, QObject *parent = nullptr);

    // O nome de quem grava, ou nada se não é um app gravando o microfone (ver acima).
    static QString appOf(const MicrophoneRecording &recording, qint64 ownPid);

protected:
    void start() override;
    void stop() override;

private:
    void refresh();

    MicrophoneStreams &m_streams;
    qint64 m_ownPid;
};
