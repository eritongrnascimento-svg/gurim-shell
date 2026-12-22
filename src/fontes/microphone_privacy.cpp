#include "microphone_privacy.h"

MicrophonePrivacy::MicrophonePrivacy(MicrophoneStreams &streams, qint64 ownPid, QObject *parent)
    : PrivacySource(parent)
    , m_streams(streams)
    , m_ownPid(ownPid)
{
    publish({}, m_streams.available() ? QString() : tr("O servidor de som não respondeu"));
    connect(&m_streams, &MicrophoneStreams::changed, this, [this] { refresh(); });
}

QString MicrophonePrivacy::appOf(const MicrophoneRecording &recording, qint64 ownPid)
{
    if (recording.monitor || recording.corked)
        return {};
    if (ownPid != 0 && recording.pid == ownPid)
        return {};
    // O medidor de nível do painel de som do Plasma e do pavucontrol lê o microfone sem gravar nada.
    if (recording.streamName == QLatin1String("Peak detect"))
        return {};
    return recording.app.isEmpty() ? recording.streamName : recording.app;
}

void MicrophonePrivacy::start()
{
    refresh();
}

void MicrophonePrivacy::stop()
{
}

void MicrophonePrivacy::refresh()
{
    const QString reason = m_streams.available() ? QString() : tr("O servidor de som não respondeu");
    QStringList names;
    if (watching() && reason.isEmpty())
        for (const MicrophoneRecording &recording : m_streams.recordings())
            names << appOf(recording, m_ownPid);
    publish(names, reason);
}
