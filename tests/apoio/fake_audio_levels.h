// Substituto da fonte de níveis de áudio: os testes dizem os picos; nenhum teste ouve o som de
// verdade.
#pragma once

#include "fontes/audio_level_source.h"

class FakeAudioLevels : public AudioLevelSource {
public:
    bool available() const override { return m_available; }
    void setListening(bool on) override { listening = on; }
    bool listening = false;

    void setAvailable(bool on)
    {
        m_available = on;
        emit availableChanged();
    }
    // O som de agora: a saída e os aplicativos.
    void toca(double output, const QHash<quint32, double> &streams = {}) { emit peaks(output, streams); }

private:
    bool m_available = true;
};
