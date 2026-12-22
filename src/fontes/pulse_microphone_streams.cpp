#include "pulse_microphone_streams.h"

#include <PulseAudioQt/Client>
#include <PulseAudioQt/Context>
#include <PulseAudioQt/Source>
#include <PulseAudioQt/SourceOutput>

using namespace PulseAudioQt;

namespace {
// A fonte "monitor" de uma saída (o visualizador da ilha e os gravadores de tela leem esta): o
// servidor marca com device.class = monitor, o mesmo teste do botão do microfone.
bool isMonitor(const Source *source)
{
    return source
        && (source->properties().value(QStringLiteral("device.class")).toString() == QLatin1String("monitor")
            || source->name().endsWith(QLatin1String(".monitor")));
}
}

PulseMicrophoneStreams::PulseMicrophoneStreams(QObject *parent) : MicrophoneStreams(parent)
{
    m_notify.setSingleShot(true);
    m_notify.setInterval(0);
    connect(&m_notify, &QTimer::timeout, this, &MicrophoneStreams::changed);
    const auto notify = [this] { m_notify.start(); };

    const auto watch = [this, notify](SourceOutput *output) {
        connect(output, &Stream::corkedChanged, this, notify);
        connect(output, &Stream::clientChanged, this, notify);
        connect(output, &Stream::deviceIndexChanged, this, notify);
        connect(output, &PulseObject::propertiesChanged, this, notify);
        notify();
    };
    // Ligar ao servidor só lê.
    Context *context = Context::instance();
    connect(context, &Context::stateChanged, this, notify);
    connect(context, &Context::sourceOutputAdded, this, watch);
    connect(context, &Context::sourceOutputRemoved, this, notify);
    connect(context, &Context::sourceAdded, this, notify);
    connect(context, &Context::sourceRemoved, this, notify);
    for (SourceOutput *output : context->sourceOutputs())
        watch(output);
}

bool PulseMicrophoneStreams::available() const
{
    return Context::instance()->isValid();
}

QList<MicrophoneRecording> PulseMicrophoneStreams::recordings() const
{
    QList<MicrophoneRecording> out;
    Context *context = Context::instance();
    for (const SourceOutput *output : context->sourceOutputs()) {
        // Os fluxos internos do servidor (laços, medidores) não são app nenhum.
        if (output->isVirtualStream())
            continue;
        MicrophoneRecording recording;
        if (const Client *client = output->client())
            recording.app = client->name();
        recording.streamName = output->name();
        recording.pid = output->properties().value(QStringLiteral("application.process.id")).toString().toLongLong();
        recording.corked = output->isCorked();
        for (const Source *source : context->sources())
            if (source->index() == output->deviceIndex())
                recording.monitor = isMonitor(source);
        out << recording;
    }
    return out;
}
