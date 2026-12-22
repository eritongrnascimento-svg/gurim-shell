// O uso do processador, da memória e da placa de vídeo e a velocidade da rede, lidos do /proc e do /sys
// (mod: UsageThreadProc, 50231, que mede o processador pelos tempos do sistema, a memória pelo estado
// dela e a placa pelos contadores de desempenho, e OnNetSpeedTimer, 101794, que lê os bytes das placas
// de rede). No Linux: /proc/stat, /proc/meminfo, /proc/cpuinfo e o cpufreq do /sys; a placa pelos
// arquivos mem_info_vram_* do driver amdgpu ou, na NVIDIA, pela NVML (GpuProvider; a Intel integrada não
// tem memória de vídeo própria: sem nenhuma das duas a memória de vídeo fica indisponível, com o motivo); a rede por /proc/net/dev, só as placas de verdade (as que
// têm `device` em /sys/class/net, como HardwareInterface, 60267) que estão de pé.
//
// Só mede enquanto algum cliente quer (mod: UpdateUsageWatch, 101463, e UpdateNetSpeedWatch, 101762):
// o uso quando um item o mostra ou o painel está aberto, a placa quando a memória de vídeo é mostrada ou
// o painel está nela, a cada segundo com o painel aberto e a cada dois sem ele, e a rede uma vez por
// segundo. Sem ninguém, para e esquece o que sabia. A raiz é de quem constrói: o aplicativo passa "/" e
// os testes uma pasta com arquivos de mentira; nada é escrito.
#pragma once

#include "gpu_provider.h"
#include "modelo/usage_state.h"

#include <QElapsedTimer>
#include <QHash>
#include <QObject>
#include <QTimer>

class UsageSource : public QObject {
    Q_OBJECT
public:
    // `nvml`: quem lê a NVIDIA (do aplicativo; nulo, só o sysfs); a fonte não é dona dela.
    explicit UsageSource(const QString &root = QStringLiteral("/"), GpuProvider *nvml = nullptr, QObject *parent = nullptr);

    // O que um cliente (uma ilha) quer medir.
    struct Demand {
        bool usage = false; // o processador e a memória
        bool gpu = false; // a placa de vídeo também
        bool fast = false; // a cada segundo (o painel aberto)
        bool net = false; // a velocidade da rede
        bool operator==(const Demand &) const = default;
    };
    void setDemand(QObject *client, const Demand &demand);
    // Pede uma medida agora, sem esperar (mod: m_usageWake, 101528: o painel que abre).
    void wake();

    // Medindo agora o uso (o processador e a memória) ou a rede.
    bool measuring() const { return m_usageRunning; }
    bool measuringNet() const { return m_netRunning; }
    const UsageDetails &details() const { return m_details; }
    const NetUsage &net() const { return m_net; }
    // Vazio quando a memória de vídeo se lê; senão, por que não (a opção esmaece, decisão 0002).
    QString vramUnavailable() const { return m_vramUnavailable; }

    // Uma leitura agora (o corpo do laço do mod, 50259-50366) e uma da rede, com a hora em
    // milissegundos (mod: GetTickCount64); públicas para os testes.
    void measure();
    void measureNet(qint64 nowMs);

signals:
    void measured();
    void netMeasured();

private:
    struct Times {
        qint64 idle = 0;
        qint64 busy = 0;
        int threads = 0;
        bool ok = false;
    };
    QByteArray read(const QString &path) const;
    Times readTimes() const;
    qint64 readNumber(const QString &path, qint64 none = -1) const;
    void readCores();
    void readCpuFrequency();
    void readMemory();
    void readGpu();
    QString gpuName(const QString &device) const;
    QString probeVram() const;
    bool readNetBytes(quint64 *in, quint64 *out) const;
    void update();
    void keep(int index, float value);
    double seconds() const { return m_clock.nsecsElapsed() / 1e9; }

    QString m_root;
    GpuProvider *m_nvml;
    QHash<QObject *, Demand> m_clients;
    Demand m_demand;
    UsageDetails m_details;
    NetUsage m_net;
    QString m_vramUnavailable;
    QTimer m_timer;
    QTimer m_netTimer;
    QElapsedTimer m_clock;
    Times m_last;
    bool m_usageRunning = false;
    bool m_netRunning = false;
    quint64 m_netIn = 0;
    quint64 m_netOut = 0;
    qint64 m_netAt = 0;
    QString m_gpuDevice;
};
