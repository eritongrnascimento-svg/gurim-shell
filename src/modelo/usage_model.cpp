#include "usage_model.h"

#include "molas/spring.h"

#include <QLocale>
#include <QVariantMap>

#include <QElapsedTimer>

#include <algorithm>
#include <cmath>

namespace {
const QColor kBlue(int(0.35 * 255 + 0.5), int(0.62 * 255 + 0.5), 255); // mod: ColorF(0.35, 0.62, 1.0), 50801
const QColor kOrange(255, int(0.45 * 255 + 0.5), int(0.2 * 255 + 0.5)); // mod: ColorF(1.0, 0.45, 0.2), 50817

QVariantMap tile(const QString &label, const QString &value)
{
    return {{QStringLiteral("label"), label}, {QStringLiteral("value"), value}};
}

// "23%", ou um traço sem a medida (mod: percent, 50618).
QString percent(int value)
{
    return value < 0 ? QStringLiteral("–") : QString::number(value) + QLatin1Char('%');
}

QString mhz(int value)
{
    return value < 0 ? QStringLiteral("–") : QString::number(value) + QStringLiteral(" MHz");
}

// "6.3 GB", "414 MB" (mod: BytesText, 50593).
QString bytesText(qint64 bytes)
{
    if (bytes < 0)
        return QStringLiteral("–");
    if (bytes >= 1000LL * 1024 * 1024)
        return QString::asprintf("%.1f GB", bytes / (1024.0 * 1024 * 1024));
    return QString::asprintf("%lld MB", bytes / (1024 * 1024));
}

// "4.5MB/s", ou um traço antes da primeira medida (mod: NetRateText, 50607).
QString netRateText(const QList<float> &history, bool peak)
{
    if (history.isEmpty())
        return QStringLiteral("–");
    return formatRate(peak ? *std::max_element(history.begin(), history.end()) : history.last()) + QStringLiteral("B/s");
}

QVariantList floats(const QList<float> &values)
{
    QVariantList list;
    for (float value : values)
        list << value;
    return list;
}

QVariantMap graph(const QString &label, const QColor &color, const QList<float> &values, double top)
{
    return {{QStringLiteral("label"), label}, {QStringLiteral("color"), color}, {QStringLiteral("values"), floats(values)},
            {QStringLiteral("top"), top}};
}

// Cada um até o seu pico, nunca menos de 64 KB/s: uma linha de poucos bytes não deve parecer cheia
// (mod: 50803-50811).
double netTop(const QList<float> &history)
{
    float peak = 64 * 1024;
    for (float rate : history)
        peak = std::max(peak, rate * 1.15f);
    return peak;
}
} // namespace

void UsageModel::setOptions(bool cpu, bool ram, bool vram, bool net)
{
    if (cpu == m_cpu && ram == m_ram && vram == m_vram && net == m_net)
        return;
    m_cpu = cpu;
    m_ram = ram;
    m_vram = vram;
    m_net = net;
    emit optionsChanged();
    emit valuesChanged();
    emit demandChanged();
}

void UsageModel::setForApp(bool on)
{
    if (on == m_forApp)
        return;
    m_forApp = on;
    emit optionsChanged();
    emit valuesChanged();
    emit demandChanged();
}

void UsageModel::setForBar(bool usage, bool gpu, bool net)
{
    if (usage == m_barUsage && gpu == m_barGpu && net == m_barNet)
        return;
    m_barUsage = usage;
    m_barGpu = gpu;
    m_barNet = net;
    emit demandChanged();
}

void UsageModel::setForMenu(bool on)
{
    if (on == m_menu)
        return;
    m_menu = on;
    emit demandChanged();
}

QVariantList UsageModel::meters() const
{
    const UsageDetails &u = m_details;
    const QLocale locale;
    auto row = [](const char *key, const QString &name, int percent, const QString &detail) {
        return QVariantMap{{QStringLiteral("key"), QLatin1String(key)}, {QStringLiteral("name"), name},
                           {QStringLiteral("percent"), percent}, {QStringLiteral("detail"), detail}};
    };
    auto gigabytes = [&locale](qint64 bytes, int decimals) { return locale.toString(double(bytes) / (1 << 30), 'f', decimals); };
    QVariantList rows;
    rows << row("cpu", tr("CPU"), u.cpu, u.cpuMhz > 0 ? tr("%1 GHz").arg(locale.toString(u.cpuMhz / 1000.0, 'f', 1)) : QString());
    // Uma placa que não diz o quanto trabalha (a Intel integrada) não ganha uma linha vazia.
    if (u.gpu >= 0)
        rows << row("gpu", tr("Placa de vídeo"), u.gpu, u.gpuTemperature > 0 ? tr("%1 °C").arg(u.gpuTemperature / 10) : u.gpuName);
    rows << row("ram", tr("Memória"), u.ram,
                u.ramTotal > 0 ? tr("%1 de %2 GB").arg(gigabytes(u.ramUsed, 1), gigabytes(u.ramTotal, 0)) : QString());
    if (u.diskTotal > 0)
        rows << row("disk", tr("Disco"), int(std::lround(100.0 * u.diskUsed / u.diskTotal)),
                    tr("%1 GB livres").arg(gigabytes(u.diskTotal - u.diskUsed, 0)));
    return rows;
}

QString UsageModel::cpuText() const
{
    return m_details.cpu < 0 ? QStringLiteral("–") : QString::number(m_details.cpu) + QLatin1Char('%');
}

double UsageModel::now() const
{
    if (m_clock)
        return m_clock();
    static const QElapsedTimer start = [] {
        QElapsedTimer timer;
        timer.start();
        return timer;
    }();
    return start.nsecsElapsed() / 1e9;
}

void UsageModel::setAnimations(int level, int speed)
{
    m_level = level;
    m_speed = std::max(speed, 1);
}

double UsageModel::changeSeconds() const
{
    return m_level >= 1 ? 0 : kChangeSeconds * 100.0 / m_speed;
}

// Até onde vai a mudança de um valor (0 a 1; 1 quando acabou; mod: UsageChange, 74828).
float UsageModel::change(int index) const
{
    const double length = changeSeconds();
    return m_changedAt[index] >= 0 && length > 0 ? float(std::clamp((now() - m_changedAt[index]) / length, 0.0, 1.0)) : 1.0f;
}

double UsageModel::shown(int index) const
{
    return m_from[index] < 0 ? m_to[index] : m_from[index] + (m_to[index] - m_from[index]) * easeInOutCubic(change(index));
}

void UsageModel::setDetails(const UsageDetails &details)
{
    const bool newMeasure = details.measuredAt != m_shownAt;
    bool startsShift = false;
    m_details = details;
    // Mod 101564-101583: a memória de vídeo em megabytes; contando de onde está agora (ainda contando,
    // talvez), e os desconhecidos de uma vez.
    const double values[3] = {double(details.cpu), double(details.ram),
                              details.vramUsed < 0 ? -1.0 : details.vramUsed / (1024.0 * 1024)};
    bool changed = false;
    for (int i = 0; i < 3; ++i) {
        if (values[i] == m_to[i])
            continue;
        changed = true;
        const double from = m_from[i] < 0 || m_to[i] < 0 ? m_to[i] : shown(i);
        m_from[i] = from;
        m_to[i] = values[i];
        m_changedAt[i] = from < 0 || values[i] < 0 ? -1 : now();
    }
    if (m_open && newMeasure) {
        m_shownAt = details.measuredAt;
        // (Os gráficos da rede andam com a medida deles.)
        if (m_kind != Net) {
            m_shiftAt = now();
            startsShift = true;
        }
    }
    if (changed || startsShift)
        emit valuesChanged();
    emit panelChanged();
    emit metersChanged();
}

void UsageModel::setNet(const NetUsage &net)
{
    const bool grew = net.down.size() > 0 && net != m_netData;
    m_netData = net;
    if (m_open && m_kind == Net && grew) {
        m_shiftAt = now(); // mod: RefreshNet, 50408
    }
    emit valuesChanged();
    emit panelChanged();
}

void UsageModel::setKind(int kind)
{
    kind = std::clamp(kind, 0, 3);
    if (kind == m_kind)
        return;
    m_kind = kind;
    emit panelChanged();
    emit demandChanged();
}

void UsageModel::setPanelOpen(bool open)
{
    if (open == m_open)
        return;
    m_open = open;
    if (open) {
        m_shownAt = m_details.measuredAt;
        m_shiftAt = -1;
    }
    emit panelChanged();
    emit demandChanged();
}

QString UsageModel::valueText(int index) const
{
    if (index < 0 || index > 2 || m_to[index] < 0)
        return QStringLiteral("–");
    const double value = shown(index);
    if (index < 2)
        return QString::number(std::lround(value)) + QLatin1Char('%');
    if (value < 1000)
        return QString::number(std::lround(value)) + QLatin1Char('M');
    return QString::asprintf("%.1fG", value / 1024);
}

QVariantList UsageModel::usages() const
{
    QVariantList list;
    const struct {
        const char *kind;
        const char *name;
        const char *icon;
        bool on;
    } all[] = {{"cpu", "CPU", "component", m_cpu}, {"ram", "RAM", "smartcard", m_ram}, {"gpu", "VRAM", "desktop", m_vram}};
    const bool every = !optionsOn(); // mod 105700: sem nenhum escolhido, o app em foco mostra os três
    for (int i = 0; i < 3; ++i)
        if (all[i].on || every)
            list << QVariantMap{{QStringLiteral("kind"), QString::fromLatin1(all[i].kind)},
                                {QStringLiteral("name"), QString::fromLatin1(all[i].name)},
                                {QStringLiteral("icon"), QString::fromLatin1(all[i].icon)},
                                {QStringLiteral("text"), valueText(i)}};
    return list;
}

QString UsageModel::netUp() const
{
    return QStringLiteral("↑ ") + (m_netData.upText.isEmpty() ? QStringLiteral("–") : m_netData.upText);
}

QString UsageModel::netDown() const
{
    return QStringLiteral("↓ ") + (m_netData.downText.isEmpty() ? QStringLiteral("–") : m_netData.downText);
}

QString UsageModel::netTip() const
{
    return tr("Velocidade da rede (envio e recebimento)"); // mod: 110743
}

QString UsageModel::title() const
{
    switch (m_kind) {
    case Cpu: return tr("Processador");
    case Ram: return tr("Memória");
    case Net: return tr("Rede");
    default: return m_details.gpuName.isEmpty() ? QStringLiteral("GPU") : m_details.gpuName;
    }
}

QVariantList UsageModel::tabs() const
{
    return {QStringLiteral("CPU"), QStringLiteral("RAM"), QStringLiteral("VRAM"), tr("Rede")}; // mod: 50705
}

QVariantList UsageModel::graphs() const
{
    switch (m_kind) {
    case Net:
        return {graph(tr("Recebendo"), kBlue, m_netData.down, netTop(m_netData.down)), graph(tr("Enviando"), kOrange, m_netData.up, netTop(m_netData.up))};
    case Gpu: {
        QVariantList list{graph(tr("Utilização"), kBlue, m_details.history[2], 100)};
        if (!m_details.history[3].isEmpty())
            list << graph(tr("Temperatura"), kOrange, m_details.history[3], 100);
        return list;
    }
    default:
        return {graph(tr("Utilização"), kBlue, m_details.history[m_kind == Cpu ? 0 : 1], 100)};
    }
}

QVariantList UsageModel::tiles() const
{
    const UsageDetails &u = m_details;
    switch (m_kind) {
    case Cpu:
        return {tile(tr("Uso"), percent(u.cpu)), tile(tr("Frequência"), mhz(u.cpuMhz)),
                tile(tr("Núcleos / threads"), QString::number(u.cores) + QStringLiteral(" / ") + QString::number(u.threads)),
                tile(tr("Frequência base"), mhz(u.cpuBaseMhz))};
    case Ram:
        return {tile(tr("Em uso"), bytesText(u.ramUsed)), tile(tr("Total"), bytesText(u.ramTotal)), tile(tr("Em cache"), bytesText(u.ramCached)),
                tile(tr("Disponível"), bytesText(u.ramAvailable)),
                tile(tr("Confirmada"), bytesText(u.commitUsed) + QStringLiteral(" / ") + bytesText(u.commitLimit)),
                tile(tr("Utilização"), percent(u.ram))};
    case Gpu: {
        QVariantList list{tile(tr("Uso"), percent(u.gpu)),
                          tile(tr("Memória"), bytesText(u.vramUsed) + (u.vramTotal > 0 ? QStringLiteral(" / ") + bytesText(u.vramTotal) : QString()))};
        if (u.gpuTemperature >= 0)
            list << tile(tr("Temperatura"), QString::asprintf("%.0f °C", u.gpuTemperature / 10.0));
        if (u.gpuPower > 0)
            list << tile(tr("Energia"), QString::asprintf("%.0f%%", u.gpuPower / 10.0));
        if (u.gpuFan >= 0 && u.gpuTemperature >= 0)
            list << tile(tr("Ventoinha"), QString::number(u.gpuFan) + QStringLiteral(" RPM"));
        list << tile(tr("Memória compartilhada"),
                     bytesText(u.sharedUsed) + (u.sharedTotal > 0 ? QStringLiteral(" / ") + bytesText(u.sharedTotal) : QString()));
        return list;
    }
    default:
        return {tile(tr("Recebendo"), netRateText(m_netData.down, false)), tile(tr("Enviando"), netRateText(m_netData.up, false)),
                tile(tr("Pico recebendo (1 min)"), netRateText(m_netData.down, true)),
                tile(tr("Pico enviando (1 min)"), netRateText(m_netData.up, true))};
    }
}

// Quanto os gráficos ainda têm de andar, de 1 a 0 (mod: m_shift, 50581, e AnimateContents, 50495, com o
// passo na velocidade escolhida; sem animações saltam).
double UsageModel::shift() const
{
    if (m_shiftAt < 0 || m_level >= 2)
        return 0;
    return std::clamp(1 - (now() - m_shiftAt) * m_speed / 100.0 / kShiftSeconds, 0.0, 1.0);
}

bool UsageModel::animating() const
{
    if (shift() > 0)
        return true;
    for (int i = 0; i < 3; ++i)
        if (m_changedAt[i] >= 0 && change(i) < 1)
            return true;
    return false;
}
