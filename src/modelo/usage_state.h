// O que o sistema diz do processador, da memória, da placa de vídeo e da rede, em valores simples: o que o
// modelo mostra (mod: UsageDetails, 49931, e NetSpeed e as listas g_netDownHistory e g_netUpHistory,
// 50377 e 60296). -1 é "não se sabe", como no mod.
#pragma once

#include <QList>
#include <QMetaType>
#include <QString>

// Quantas medidas os gráficos do painel guardam (mod: kUsageHistory, 49929).
constexpr int kUsageHistory = 60;

struct UsageDetails {
    // Por cento.
    int cpu = -1;
    int cpuMhz = -1;
    int cpuBaseMhz = -1;
    int cores = 0;
    int threads = 0;
    int ram = -1;
    // Em bytes.
    qint64 ramUsed = 0;
    qint64 ramTotal = 0;
    qint64 ramCached = 0;
    qint64 ramAvailable = 0;
    qint64 commitUsed = 0;
    qint64 commitLimit = 0;
    // Gurim OS: o disco do sistema, para o menu de apps.
    qint64 diskUsed = -1;
    qint64 diskTotal = -1;
    QString gpuName;
    int gpu = -1;
    qint64 vramUsed = -1;
    qint64 vramTotal = -1;
    qint64 sharedUsed = -1;
    qint64 sharedTotal = -1;
    // Décimos de grau, rotações por minuto, décimos de por cento do limite de energia.
    int gpuTemperature = -1;
    int gpuFan = -1;
    int gpuPower = -1;
    // As últimas medidas (a mais velha primeiro): processador, memória, placa (em por cento) e a
    // temperatura (em graus); e quando veio a última, em segundos.
    QList<float> history[4];
    double measuredAt = 0;
    bool operator==(const UsageDetails &) const = default;
};
Q_DECLARE_METATYPE(UsageDetails)

// Bytes por segundo, curto: "0K", "120K", "4.5M", "12M", "1.2G" (mod: FormatRate, 60280).
inline QString formatRate(double bytes)
{
    if (bytes >= 1e9)
        return QString::asprintf("%.1fG", bytes / 1e9);
    if (bytes >= 1e7)
        return QString::asprintf("%.0fM", bytes / 1e6);
    if (bytes >= 1e6)
        return QString::asprintf("%.1fM", bytes / 1e6);
    return QString::asprintf("%.0fK", bytes / 1e3);
}

// A velocidade da rede: bytes por segundo recebidos e enviados, uma vez por segundo, a mais nova por
// último (mod: g_netDownHistory e g_netUpHistory, 50377), e o texto curto de cada um ("4.5M").
struct NetUsage {
    QList<float> down;
    QList<float> up;
    QString downText;
    QString upText;
    bool operator==(const NetUsage &) const = default;
};
Q_DECLARE_METATYPE(NetUsage)
