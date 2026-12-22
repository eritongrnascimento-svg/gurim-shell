// A fonte de níveis de verdade: o pico do som da saída padrão, pela fonte "monitor" dela, e o
// de cada som de aplicativo, no servidor PulseAudio (PipeWire) da sessão. O contexto é o da
// KF6PulseAudioQt (Context::context()); os fluxos de pico são da libpulse, como o medidor do
// próprio Plasma (plasma-pa, VolumeMonitor). Só o aplicativo a cria: nenhum teste ouve o som de
// verdade; a conferência é o roteiro manual do visualizador.
#pragma once

#include "audio_level_source.h"

#include <QTimer>

#include <map>
#include <memory>

class PulseLevelSource : public AudioLevelSource {
    Q_OBJECT
public:
    explicit PulseLevelSource(QObject *parent = nullptr);
    ~PulseLevelSource() override;

    bool available() const override { return m_available; }
    void setListening(bool on) override;

    struct Meter;

private:
    // Os medidores que faltam entram e os que sobram saem: o da saída padrão (a chave
    // kOutput) e um por som de aplicativo.
    void rebuild();
    void updateAvailable();

    bool m_listening = false;
    bool m_available = false;
    bool m_failed = false;
    std::map<quint64, std::unique_ptr<Meter>> m_meters;
    QTimer m_rebuild; // várias mudanças do servidor viram uma só arrumação
    QTimer m_tick;    // os picos saem 30 vezes por segundo
};
