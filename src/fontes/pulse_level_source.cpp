#include "pulse_level_source.h"

#include <PulseAudioQt/Context>
#include <PulseAudioQt/Server>
#include <PulseAudioQt/Sink>
#include <PulseAudioQt/SinkInput>

#include <pulse/pulseaudio.h>

#include <algorithm>

using namespace PulseAudioQt;

namespace {
constexpr quint64 kOutput = quint64(1) << 32; // a chave do medidor da saída padrão
} // namespace

// Um fluxo de gravação de pico (PA_STREAM_PEAK_DETECT): o servidor manda um número por
// leitura, o mais alto desde a anterior. `stream`: o som de aplicativo ouvido, ou nenhum.
struct PulseLevelSource::Meter {
    pa_stream *stream = nullptr;
    QTimer *tick = nullptr; // parado no silêncio: a primeira leitura com som o acorda
    quint32 source = PA_INVALID_INDEX;
    double peak = 0;
    int stale = 0; // as voltas sem leitura nova: o som parado ou a saída suspensa não deixam o último pico

    static void read(pa_stream *s, size_t, void *userdata)
    {
        auto *meter = static_cast<Meter *>(userdata);
        while (pa_stream_readable_size(s) > 0) {
            const void *data = nullptr;
            size_t length = 0;
            if (pa_stream_peek(s, &data, &length) < 0)
                return;
            if (!data) { // um buraco no fluxo
                if (length)
                    pa_stream_drop(s);
                continue;
            }
            if (length >= sizeof(float))
                meter->peak = std::clamp(double(static_cast<const float *>(data)[length / sizeof(float) - 1]), 0.0, 1.0);
            meter->stale = 0;
            if (meter->peak > 0 && !meter->tick->isActive())
                meter->tick->start();
            pa_stream_drop(s);
        }
    }

    // Mod: kVizStepSeconds (27898): 30 leituras por segundo.
    bool open(pa_context *context, quint32 monitor, quint32 sinkInput)
    {
        source = monitor;
        const pa_sample_spec spec{PA_SAMPLE_FLOAT32NE, 30, 1};
        stream = pa_stream_new(context, "Ilha: visualizador", &spec, nullptr);
        if (!stream)
            return false;
        if (sinkInput != PA_INVALID_INDEX && pa_stream_set_monitor_stream(stream, sinkInput) < 0)
            return false;
        pa_stream_set_read_callback(stream, &Meter::read, this);
        pa_buffer_attr attr{};
        attr.maxlength = uint32_t(-1);
        attr.fragsize = sizeof(float);
        const QByteArray device = QByteArray::number(monitor);
        // Não acorda a saída parada nem a segue para outra: quem segue é rebuild.
        const auto flags = pa_stream_flags_t(PA_STREAM_DONT_MOVE | PA_STREAM_PEAK_DETECT | PA_STREAM_ADJUST_LATENCY
                                             | PA_STREAM_DONT_INHIBIT_AUTO_SUSPEND);
        return pa_stream_connect_record(stream, device.constData(), &attr, flags) >= 0;
    }

    ~Meter()
    {
        if (!stream)
            return;
        pa_stream_set_read_callback(stream, nullptr, nullptr);
        if (pa_stream_get_state(stream) == PA_STREAM_READY || pa_stream_get_state(stream) == PA_STREAM_CREATING)
            pa_stream_disconnect(stream);
        pa_stream_unref(stream);
    }
};

PulseLevelSource::PulseLevelSource(QObject *parent) : AudioLevelSource(parent)
{
    m_rebuild.setSingleShot(true);
    m_rebuild.setInterval(100);
    connect(&m_rebuild, &QTimer::timeout, this, &PulseLevelSource::rebuild);
    m_tick.setInterval(33);
    connect(&m_tick, &QTimer::timeout, this, [this] {
        double output = 0;
        QHash<quint32, double> streams;
        for (const auto &[key, meter] : m_meters) {
            if (++meter->stale > 3)
                meter->peak = 0;
            if (key == kOutput)
                output = meter->peak;
            else
                streams.insert(quint32(key), meter->peak);
        }
        emit peaks(output, streams);
        // O silêncio já foi avisado: nada a contar até a próxima leitura com som.
        if (std::none_of(m_meters.begin(), m_meters.end(), [](const auto &entry) { return entry.second->peak > 0; }))
            m_tick.stop();
    });

    Context *context = Context::instance();
    auto later = [this] { m_rebuild.start(); };
    connect(context, &Context::stateChanged, this, later);
    connect(context, &Context::sinkAdded, this, later);
    connect(context, &Context::sinkRemoved, this, later);
    // Um app que pausa também muda o que há para ouvir.
    auto follow = [this, later](SinkInput *input) { connect(input, &Stream::corkedChanged, this, later); };
    for (SinkInput *input : context->sinkInputs())
        follow(input);
    connect(context, &Context::sinkInputAdded, this, follow);
    connect(context, &Context::sinkInputAdded, this, later);
    connect(context, &Context::sinkInputRemoved, this, later);
    connect(context->server(), &Server::defaultSinkChanged, this, later);
    updateAvailable();
}

PulseLevelSource::~PulseLevelSource() = default;

void PulseLevelSource::setListening(bool on)
{
    if (on == m_listening)
        return;
    m_listening = on;
    rebuild();
}

void PulseLevelSource::updateAvailable()
{
    Context *context = Context::instance();
    const Sink *sink = context->isValid() ? context->server()->defaultSink() : nullptr;
    const bool available = sink && sink->monitorIndex() != PA_INVALID_INDEX && !m_failed;
    if (available == m_available)
        return;
    m_available = available;
    emit availableChanged();
}

void PulseLevelSource::rebuild()
{
    Context *context = Context::instance();
    m_failed = false; // cada arrumação tenta de novo
    // O monitor de cada saída, pelo índice dela.
    QHash<quint32, quint32> monitors;
    if (context->isValid())
        for (const Sink *sink : context->sinks())
            monitors.insert(sink->index(), sink->monitorIndex());
    std::map<quint64, quint32> wanted; // medidor: o monitor que ele ouve
    if (m_listening && context->isValid()) {
        // Com nenhum app tocando não há o que medir: 30 leituras de zero por segundo gastavam à toa, na ilha e no
        // servidor de som.
        const auto inputs = context->sinkInputs();
        const bool playing = std::any_of(inputs.begin(), inputs.end(), [](const SinkInput *input) { return !input->isCorked(); });
        if (const Sink *sink = context->server()->defaultSink(); playing && sink && sink->monitorIndex() != PA_INVALID_INDEX)
            wanted[kOutput] = sink->monitorIndex();
        for (const SinkInput *input : inputs)
            if (const quint32 monitor = monitors.value(input->deviceIndex(), PA_INVALID_INDEX); !input->isCorked() && monitor != PA_INVALID_INDEX)
                wanted[input->index()] = monitor;
    }
    std::erase_if(m_meters, [&wanted](const auto &entry) {
        const auto it = wanted.find(entry.first);
        return it == wanted.end() || it->second != entry.second->source;
    });
    for (const auto &[key, monitor] : wanted) {
        if (m_meters.count(key))
            continue; // (o da saída já aberto conta como sucesso)
        auto meter = std::make_unique<Meter>();
        meter->tick = &m_tick;
        if (!meter->open(context->context(), monitor, key == kOutput ? PA_INVALID_INDEX : quint32(key))) {
            // Sem o medidor da saída, o visualizador esmaece; sem o de um app, fica a saída.
            m_failed = m_failed || key == kOutput;
            continue;
        }
        m_meters[key] = std::move(meter);
    }
    if (m_meters.empty()) {
        m_tick.stop();
        emit peaks(0, {});
    } else if (!m_tick.isActive()) {
        m_tick.start();
    }
    updateAvailable();
}
