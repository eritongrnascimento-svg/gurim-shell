// Substituto da fonte de som: guarda o estado, aplica cada escrita nele e a anota.
// É contra ele que os testes exercitam todo caminho de escrita; nenhum teste fala com o
// servidor de som de verdade.
#pragma once

#include "fontes/sound_source.h"

#include <QStringList>

class FakeSoundSource : public SoundSource {
public:
    FakeSoundSource()
    {
        m_state.available = true;
        m_state.volume = 0.5;
        m_state.microphone = true;
        m_state.outputs = {{QStringLiteral("alto-falantes"), QStringLiteral("Alto-falantes"), true},
                           {QStringLiteral("fones"), QStringLiteral("Fones de ouvido"), false, QStringLiteral("kGlyphHeadphones")},
                           {QStringLiteral("hdmi"), QStringLiteral("Monitor HDMI"), false, QStringLiteral("kGlyphMonitor")}};
    }

    SoundState state() const override { return m_state; }
    // Cada escrita pedida, na ordem: "volume 0.52", "mudo 1", "saída fones"...
    QStringList writes;

    // O sistema mudou por fora da ilha.
    void set(const SoundState &state)
    {
        m_state = state;
        emit changed();
    }
    void addStream(quint32 id, const QString &name, double volume, bool muted = false)
    {
        SoundStream stream;
        stream.id = id;
        stream.name = name;
        stream.volume = volume;
        stream.muted = muted;
        m_state.streams.append(stream);
        emit changed();
    }

    void setVolume(double volume) override
    {
        writes << QStringLiteral("volume %1").arg(volume);
        m_state.volume = volume;
        emit changed();
    }
    void setMuted(bool muted) override
    {
        writes << QStringLiteral("mudo %1").arg(muted);
        m_state.muted = muted;
        emit changed();
    }
    void setDefaultOutput(const QString &id) override
    {
        writes << QStringLiteral("saída %1").arg(id);
        for (SoundOutput &output : m_state.outputs)
            output.isDefault = output.id == id;
        emit changed();
    }
    void setDefaultInput(const QString &id) override
    {
        writes << QStringLiteral("entrada %1").arg(id);
        for (SoundOutput &input : m_state.inputs)
            input.isDefault = input.id == id;
        emit changed();
    }
    void setStreamVolume(quint32 stream, double volume) override
    {
        writes << QStringLiteral("volume de %1 %2").arg(stream).arg(volume);
        for (SoundStream &s : m_state.streams)
            if (s.id == stream)
                s.volume = volume;
        emit changed();
    }
    void setStreamMuted(quint32 stream, bool muted) override
    {
        writes << QStringLiteral("mudo de %1 %2").arg(stream).arg(muted);
        for (SoundStream &s : m_state.streams)
            if (s.id == stream)
                s.muted = muted;
        emit changed();
    }
    void setMicrophoneMuted(bool muted) override
    {
        writes << QStringLiteral("microfone mudo %1").arg(muted);
        m_state.microphoneMuted = muted;
        emit changed();
    }

private:
    SoundState m_state;
};
