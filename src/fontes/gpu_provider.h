// A placa de vídeo que o sysfs não dá: a NVIDIA, só pela NVML (mod: o contador "GPU Adapter Memory" e
// ReadGpuDriverFigures, 50139 e 50309-50349). A interface deixa os testes trocarem a NVML por uma de mentira:
// nenhum teste carrega a biblioteca de verdade nem lê a placa real. Quem a cria é o aplicativo.
#pragma once

#include <QList>
#include <QString>

struct GpuReading {
    qint64 vramUsed = -1; // bytes
    qint64 vramTotal = -1;
    int busy = -1; // por cento
    int temperature = -1; // décimos de grau, como UsageDetails::gpuTemperature
    int power = -1; // por cento do limite
    QString name;
};

class GpuProvider {
public:
    virtual ~GpuProvider() = default;
    // A biblioteca está aí e há ao menos uma placa.
    virtual bool available() = 0;
    virtual QList<GpuReading> read() = 0;
};

// A NVML de verdade: libnvidia-ml.so.1 aberta com dlopen (QLibrary) só se existir, sem dependência de
// compilação (decisão 0002).
class NvmlProvider : public GpuProvider {
public:
    ~NvmlProvider() override;
    bool available() override;
    QList<GpuReading> read() override;

private:
    struct Api;
    bool load();
    bool m_tried = false;
    bool m_ok = false;
    QList<void *> m_devices;
    Api *m_api = nullptr;
};
