#include "pulse_sound_source.h"

#include <PulseAudioQt/Client>
#include <PulseAudioQt/Context>
#include <PulseAudioQt/Server>
#include <PulseAudioQt/Sink>
#include <PulseAudioQt/SinkInput>
#include <PulseAudioQt/Source>

using namespace PulseAudioQt;

namespace {
Sink *defaultSink()
{
    return Context::instance()->server()->defaultSink();
}

// A entrada padrão, se for um microfone: sem ele, o servidor pode apontar o monitor de uma saída.
Source *defaultMicrophone()
{
    Source *source = Context::instance()->server()->defaultSource();
    return source && source->properties().value(QStringLiteral("device.class")).toString() != QLatin1String("monitor")
        ? source
        : nullptr;
}

SinkInput *streamOf(quint32 index)
{
    for (SinkInput *input : Context::instance()->sinkInputs())
        if (input->index() == index)
            return input;
    return nullptr;
}

// De 0 a 1 para a escala do servidor, sem passar do máximo que uma interface deve pedir.
qint64 toServer(double volume)
{
    return qBound(minimumVolume(), qRound64(volume * normalVolume()), maximumUIVolume());
}
}

PulseSoundSource::PulseSoundSource(QObject *parent) : SoundSource(parent)
{
    m_notify.setSingleShot(true);
    m_notify.setInterval(0);
    connect(&m_notify, &QTimer::timeout, this, &SoundSource::changed);
    const auto notify = [this] { m_notify.start(); };

    const auto watch = [this, notify](VolumeObject *object) {
        connect(object, &VolumeObject::volumeChanged, this, notify);
        connect(object, &VolumeObject::mutedChanged, this, notify);
        connect(object, &PulseObject::nameChanged, this, notify);
        connect(object, &PulseObject::propertiesChanged, this, notify);
        // Quem sai some das listas só depois do aviso de remoção.
        connect(object, &QObject::destroyed, this, notify);
    };
    const auto watchSink = [this, watch, notify](Sink *sink) {
        watch(sink);
        connect(sink, &Device::descriptionChanged, this, notify);
        notify();
    };
    const auto watchInput = [this, watch, notify](SinkInput *input) {
        watch(input);
        connect(input, &Stream::clientChanged, this, notify);
        connect(input, &Stream::virtualStreamChanged, this, notify);
        notify();
    };

    // Ligar ao servidor só lê: nada aqui muda volume, mudo ou dispositivo.
    Context *context = Context::instance();
    connect(context, &Context::stateChanged, this, notify);
    connect(context, &Context::sinkAdded, this, watchSink);
    connect(context, &Context::sinkRemoved, this, notify);
    connect(context, &Context::sinkInputAdded, this, watchInput);
    connect(context, &Context::sinkInputRemoved, this, notify);
    connect(context->server(), &Server::defaultSinkChanged, this, notify);
    // As entradas, para o botão do microfone.
    connect(context, &Context::sourceAdded, this, [watch, notify](Source *source) {
        watch(source);
        notify();
    });
    connect(context, &Context::sourceRemoved, this, notify);
    connect(context->server(), &Server::defaultSourceChanged, this, notify);
    for (Sink *sink : context->sinks())
        watchSink(sink);
    for (Source *source : context->sources())
        watch(source);
    for (SinkInput *input : context->sinkInputs())
        watchInput(input);
}

SoundState PulseSoundSource::state() const
{
    SoundState state;
    Context *context = Context::instance();
    const Sink *current = defaultSink();
    state.available = context->isValid() && current;
    if (!state.available)
        return state;
    state.volume = double(current->volume()) / normalVolume();
    state.muted = current->isMuted();
    if (const Source *microphone = defaultMicrophone()) {
        state.microphone = true;
        state.microphoneMuted = microphone->isMuted();
    }
    for (const Sink *sink : context->sinks())
        state.outputs.append({sink->name(), sink->description(), sink == current,
                              soundOutputGlyph(sink->formFactor(), sink->name())});
    const Source *microfone = defaultMicrophone();
    for (const Source *source : context->sources()) {
        // O "monitor" de cada saída não é microfone.
        if (source->name().endsWith(QLatin1String(".monitor")))
            continue;
        state.inputs.append({source->name(), source->description(), source == microfone, QStringLiteral("microphone")});
    }
    for (const SinkInput *input : context->sinkInputs()) {
        // Os fluxos internos do servidor (medidores, laços) não são som de aplicativo.
        if (input->isVirtualStream())
            continue;
        SoundStream stream;
        stream.id = input->index();
        const Client *client = input->client();
        stream.name = client && !client->name().isEmpty() ? client->name() : input->name();
        // O ícone que o aplicativo informa ("brave-browser"); o iconName() do PulseAudioQt nem sempre
        // o traz (visto no Plasma real: o Brave ficava com a inicial).
        stream.icon = input->properties().value(QStringLiteral("application.icon_name")).toString();
        if (stream.icon.isEmpty() && client)
            stream.icon = client->properties().value(QStringLiteral("application.icon_name")).toString();
        if (stream.icon.isEmpty())
            stream.icon = input->iconName();
        if (client) {
            stream.binary = client->properties().value(QStringLiteral("application.process.binary")).toString();
            stream.pid = client->properties().value(QStringLiteral("application.process.id")).toLongLong();
        }
        stream.volume = double(input->volume()) / normalVolume();
        stream.muted = input->isMuted();
        state.streams.append(stream);
    }
    return state;
}

void PulseSoundSource::setVolume(double volume)
{
    if (Sink *sink = defaultSink())
        sink->setVolume(toServer(volume));
}

void PulseSoundSource::setMuted(bool muted)
{
    if (Sink *sink = defaultSink())
        sink->setMuted(muted);
}

void PulseSoundSource::setDefaultOutput(const QString &id)
{
    for (Sink *sink : Context::instance()->sinks())
        if (sink->name() == id)
            sink->setDefault(true);
}

void PulseSoundSource::setDefaultInput(const QString &id)
{
    for (Source *source : Context::instance()->sources())
        if (source->name() == id)
            source->setDefault(true);
}

void PulseSoundSource::setStreamVolume(quint32 stream, double volume)
{
    if (SinkInput *input = streamOf(stream))
        input->setVolume(toServer(volume));
}

void PulseSoundSource::setStreamMuted(quint32 stream, bool muted)
{
    if (SinkInput *input = streamOf(stream))
        input->setMuted(muted);
}

void PulseSoundSource::setMicrophoneMuted(bool muted)
{
    if (Source *microphone = defaultMicrophone())
        microphone->setMuted(muted);
}
