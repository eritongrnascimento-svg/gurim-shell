#include "usage_source.h"

#include <QStorageInfo>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSet>

#include <algorithm>
#include <cmath>

UsageSource::UsageSource(const QString &root, GpuProvider *nvml, QObject *parent)
    : QObject(parent)
    , m_root(root)
    , m_nvml(nvml)
{
    m_clock.start();
    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        measure();
        // Depois da primeira, a cada 1 s com o painel aberto e a cada 2 s sem ele (mod: 50264).
        if (m_usageRunning)
            m_timer.start(m_demand.fast ? 1000 : 2000);
    });
    m_netTimer.setInterval(1000); // mod: kNetSpeedMs, 27884
    connect(&m_netTimer, &QTimer::timeout, this, [this] { measureNet(qint64(seconds() * 1000)); });
    m_vramUnavailable = probeVram();
}

QByteArray UsageSource::read(const QString &path) const
{
    QFile file(QDir::cleanPath(m_root + QLatin1Char('/') + path));
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

qint64 UsageSource::readNumber(const QString &path, qint64 none) const
{
    bool ok = false;
    const qint64 value = read(path).trimmed().toLongLong(&ok);
    return ok ? value : none;
}

void UsageSource::setDemand(QObject *client, const Demand &demand)
{
    if (demand == Demand()) {
        if (m_clients.remove(client) == 0)
            return;
    } else if (m_clients.value(client) == demand && m_clients.contains(client)) {
        return;
    } else {
        if (!m_clients.contains(client))
            connect(client, &QObject::destroyed, this, [this](QObject *gone) { setDemand(gone, {}); });
        m_clients.insert(client, demand);
    }
    Demand all;
    for (const Demand &one : std::as_const(m_clients)) {
        all.gpu = all.gpu || one.gpu;
        all.usage = all.usage || one.usage || one.gpu;
        all.fast = all.fast || one.fast;
        all.net = all.net || one.net;
    }
    m_demand = all;
    // Mod 101498-101520: o laço começa com o primeiro que quer e sai com o último; a primeira medida
    // vem meio segundo depois, contra os tempos de agora.
    if (all.usage && !m_usageRunning) {
        m_usageRunning = true;
        m_details = {};
        m_gpuDevice.clear();
        m_last = readTimes();
        readCores();
        m_timer.start(500);
    } else if (!all.usage && m_usageRunning) {
        m_usageRunning = false;
        m_timer.stop();
        m_details = {}; // mod: g_usage = {}, 101546
        m_gpuDevice.clear();
        emit measured();
    }
    // Mod 101778-101791: a primeira olhada só conta; a velocidade vem com a seguinte.
    if (all.net && !m_netRunning) {
        m_netRunning = true;
        m_net = {};
        m_netAt = 0;
        measureNet(qint64(seconds() * 1000));
        m_netTimer.start();
    } else if (!all.net && m_netRunning) {
        m_netRunning = false;
        m_netTimer.stop();
        m_net = {};
        emit netMeasured();
    }
}

void UsageSource::wake()
{
    if (m_usageRunning)
        m_timer.start(0);
}

UsageSource::Times UsageSource::readTimes() const
{
    Times times;
    const QList<QByteArray> lines = read(QStringLiteral("proc/stat")).split('\n');
    for (const QByteArray &line : lines) {
        if (!line.startsWith("cpu"))
            continue;
        const QList<QByteArray> fields = line.simplified().split(' ');
        if (fields.value(0) == "cpu" && fields.size() >= 5) {
            // user nice system idle iowait irq softirq steal (guest já está em user e nice).
            qint64 value[8] = {};
            for (int i = 0; i < 8; ++i)
                value[i] = fields.value(i + 1).toLongLong();
            times.idle = value[3] + value[4];
            times.busy = value[0] + value[1] + value[2] + value[5] + value[6] + value[7];
            times.ok = true;
        } else if (fields.value(0).size() > 3 && fields.value(0).at(3) >= '0' && fields.value(0).at(3) <= '9') {
            ++times.threads;
        }
    }
    return times;
}

// Os núcleos e as threads, uma vez (mod: CountCores, 50213): as threads são os cpuN do /proc/stat, os
// núcleos os pares (physical id, core id) do /proc/cpuinfo, ou as threads quando ele não os diz.
void UsageSource::readCores()
{
    m_details.threads = m_last.threads;
    QSet<QString> cores;
    QString physical;
    for (const QByteArray &raw : read(QStringLiteral("proc/cpuinfo")).split('\n')) {
        const qsizetype colon = raw.indexOf(':');
        if (colon < 0)
            continue;
        const QByteArray key = raw.left(colon).trimmed();
        const QString value = QString::fromUtf8(raw.mid(colon + 1)).trimmed();
        if (key == "physical id")
            physical = value;
        else if (key == "core id")
            cores.insert(physical + QLatin1Char('/') + value);
    }
    m_details.cores = cores.isEmpty() ? m_details.threads : int(cores.size());
}

// A frequência de agora (a média das threads) e a base (mod: 50279-50290, pelo Processor Frequency e o
// % Processor Performance): o cpufreq do /sys, e o /proc/cpuinfo sem ele; a base é a que o driver diz
// (base_frequency, ou a nominal do ACPI CPPC).
void UsageSource::readCpuFrequency()
{
    double sum = 0;
    int count = 0;
    for (int cpu = 0; cpu < m_details.threads; ++cpu) {
        const qint64 khz = readNumber(QStringLiteral("sys/devices/system/cpu/cpu%1/cpufreq/scaling_cur_freq").arg(cpu));
        if (khz > 0) {
            sum += khz / 1000.0;
            ++count;
        }
    }
    if (count == 0) {
        for (const QByteArray &line : read(QStringLiteral("proc/cpuinfo")).split('\n')) {
            if (line.startsWith("cpu MHz")) {
                const double mhz = line.mid(line.indexOf(':') + 1).trimmed().toDouble();
                if (mhz > 0) {
                    sum += mhz;
                    ++count;
                }
            }
        }
    }
    m_details.cpuMhz = count > 0 ? int(std::lround(sum / count)) : -1;
    const qint64 base = readNumber(QStringLiteral("sys/devices/system/cpu/cpu0/cpufreq/base_frequency"));
    const qint64 nominal = readNumber(QStringLiteral("sys/devices/system/cpu/cpu0/acpi_cppc/nominal_freq"));
    m_details.cpuBaseMhz = base > 0 ? int(std::lround(base / 1000.0)) : nominal > 0 ? int(nominal) : -1;
}

// A memória (mod: GlobalMemoryStatusEx e K32GetPerformanceInfo, 50291-50308).
void UsageSource::readMemory()
{
    qint64 kb[6] = {-1, -1, -1, -1, -1, -1};
    static const char *const keys[] = {"MemTotal", "MemAvailable", "Cached", "Buffers", "Committed_AS", "CommitLimit"};
    for (const QByteArray &line : read(QStringLiteral("proc/meminfo")).split('\n')) {
        const qsizetype colon = line.indexOf(':');
        if (colon < 0)
            continue;
        const QByteArray key = line.left(colon);
        for (int i = 0; i < 6; ++i)
            if (key == keys[i])
                kb[i] = line.mid(colon + 1).trimmed().split(' ').value(0).toLongLong();
    }
    if (kb[0] <= 0)
        return;
    UsageDetails &u = m_details;
    u.ramTotal = kb[0] * 1024;
    u.ramAvailable = std::max<qint64>(kb[1], 0) * 1024;
    u.ramUsed = u.ramTotal - u.ramAvailable;
    u.ram = int(std::lround(100.0 * u.ramUsed / u.ramTotal));
    u.ramCached = (std::max<qint64>(kb[2], 0) + std::max<qint64>(kb[3], 0)) * 1024;
    u.commitUsed = std::max<qint64>(kb[4], 0) * 1024;
    u.commitLimit = std::max<qint64>(kb[5], 0) * 1024;
}

// Os cartões do driver da placa (card0, card1...), não as saídas (card0-DP-1).
static QStringList drmCards(const QString &root)
{
    static const QRegularExpression card(QStringLiteral("^card\\d+$"));
    return QDir(root + QStringLiteral("/sys/class/drm")).entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name).filter(card);
}

QString UsageSource::probeVram() const
{
    for (const QString &card : drmCards(m_root))
        if (QFileInfo::exists(m_root + QStringLiteral("/sys/class/drm/%1/device/mem_info_vram_total").arg(card)))
            return {};
    if (m_nvml && m_nvml->available())
        return {};
    return tr("Só há leitura da memória de vídeo em placas AMD e NVIDIA (esta com a NVML instalada); a Intel integrada não tem memória de vídeo própria");
}

// O nome da placa: o do driver (product_name) ou o do banco de ids do PCI (pci.ids) pelo vendor:device,
// o do colchete quando há ("Navi 23 [Radeon RX 6600]").
// shortcut: sem nome de fabricante nem de modelo de revendedor, só o do chip; trocar se o usuário o quiser inteiro.
QString UsageSource::gpuName(const QString &device) const
{
    const QString name = QString::fromUtf8(read(device + QStringLiteral("/product_name"))).trimmed();
    if (!name.isEmpty())
        return name;
    QString id;
    for (const QByteArray &line : read(device + QStringLiteral("/uevent")).split('\n'))
        if (line.startsWith("PCI_ID="))
            id = QString::fromLatin1(line.mid(7)).trimmed().toLower();
    const QStringList parts = id.split(QLatin1Char(':'));
    if (parts.size() != 2)
        return {};
    QString found;
    for (const QString &path : {QStringLiteral("usr/share/hwdata/pci.ids"), QStringLiteral("usr/share/misc/pci.ids")}) {
        const QList<QByteArray> lines = read(path).split('\n');
        bool inVendor = false;
        for (const QByteArray &line : lines) {
            if (!line.isEmpty() && line.at(0) != '\t' && line.at(0) != '#')
                inVendor = QString::fromLatin1(line.left(4)).toLower() == parts[0];
            else if (inVendor && line.startsWith('\t') && !line.startsWith("\t\t") && QString::fromLatin1(line.mid(1, 4)).toLower() == parts[1])
                found = QString::fromUtf8(line.mid(7)).trimmed();
        }
        if (!found.isEmpty())
            break;
    }
    const qsizetype open = found.lastIndexOf(QLatin1Char('['));
    const qsizetype close = found.lastIndexOf(QLatin1Char(']'));
    return open >= 0 && close > open ? found.mid(open + 1, close - open - 1) : found;
}

// A placa com mais memória de vídeo em uso (mod: 50309-50349), e a temperatura, a ventoinha e a energia
// do driver (ReadGpuDriverFigures, 50139).
void UsageSource::readGpu()
{
    UsageDetails &u = m_details;
    u.vramUsed = u.vramTotal = u.sharedUsed = u.sharedTotal = -1;
    u.gpu = u.gpuTemperature = u.gpuFan = u.gpuPower = -1;
    if (!m_demand.gpu)
        return;
    QString best;
    qint64 most = -1;
    for (const QString &card : drmCards(m_root)) {
        const QString device = QStringLiteral("sys/class/drm/%1/device").arg(card);
        const qint64 used = readNumber(device + QStringLiteral("/mem_info_vram_used"));
        if (used > most) {
            most = used;
            best = device;
        }
    }
    // A NVIDIA (NVML): se tem mais em uso que a AMD, ganha (mod 50317: a placa com mais memória em uso).
    if (m_nvml && m_nvml->available()) {
        for (const GpuReading &r : m_nvml->read()) {
            if (r.vramUsed <= most)
                continue;
            most = r.vramUsed;
            best = QStringLiteral("nvml");
            u.vramUsed = r.vramUsed;
            u.vramTotal = r.vramTotal;
            u.gpu = r.busy;
            u.gpuTemperature = r.temperature;
            u.gpuPower = r.power;
            u.gpuName = r.name;
        }
        if (best == QLatin1String("nvml")) {
            m_gpuDevice = best;
            return;
        }
    }
    if (best.isEmpty())
        return;
    u.vramUsed = most;
    u.vramTotal = readNumber(best + QStringLiteral("/mem_info_vram_total"));
    u.sharedUsed = readNumber(best + QStringLiteral("/mem_info_gtt_used"));
    u.sharedTotal = readNumber(best + QStringLiteral("/mem_info_gtt_total"));
    const qint64 busy = readNumber(best + QStringLiteral("/gpu_busy_percent"));
    u.gpu = busy >= 0 ? int(std::min<qint64>(busy, 100)) : -1;
    if (best != m_gpuDevice) {
        m_gpuDevice = best;
        u.gpuName = gpuName(best);
    }
    for (const QString &hwmon : QDir(m_root + QLatin1Char('/') + best + QStringLiteral("/hwmon")).entryList({QStringLiteral("hwmon*")}, QDir::Dirs, QDir::Name)) {
        const QString dir = best + QStringLiteral("/hwmon/") + hwmon;
        const qint64 milli = readNumber(dir + QStringLiteral("/temp1_input"));
        if (milli > 0)
            u.gpuTemperature = int(std::lround(milli / 100.0));
        u.gpuFan = int(readNumber(dir + QStringLiteral("/fan1_input")));
        qint64 power = readNumber(dir + QStringLiteral("/power1_average"));
        if (power < 0)
            power = readNumber(dir + QStringLiteral("/power1_input"));
        const qint64 cap = readNumber(dir + QStringLiteral("/power1_cap"));
        if (power >= 0 && cap > 0)
            u.gpuPower = int(std::lround(power * 1000.0 / cap));
        break;
    }
}

void UsageSource::keep(int index, float value)
{
    QList<float> &history = m_details.history[index];
    history.append(value);
    if (history.size() > kUsageHistory)
        history.removeFirst();
}

void UsageSource::measure()
{
    // O processador: o tempo ocupado sobre o total desde a medida de antes (mod: 50267-50278).
    const Times now = readTimes();
    if (now.ok) {
        const qint64 busy = now.busy - m_last.busy;
        const qint64 total = busy + now.idle - m_last.idle;
        if (total > 0 && busy >= 0)
            m_details.cpu = int(std::lround(100.0 * busy / total));
        m_last = now;
    }
    readCpuFrequency();
    readMemory();
    readGpu();
    keep(0, float(std::max(m_details.cpu, 0)));
    keep(1, float(std::max(m_details.ram, 0)));
    if (m_details.gpu >= 0)
        keep(2, float(m_details.gpu));
    if (m_details.gpuTemperature >= 0)
        keep(3, m_details.gpuTemperature / 10.0f);
    if (const QStorageInfo disk(m_root); disk.isValid() && disk.bytesTotal() > 0) {
        m_details.diskTotal = disk.bytesTotal();
        m_details.diskUsed = disk.bytesTotal() - disk.bytesAvailable();
    }
    m_details.measuredAt = seconds();
    emit measured();
}

// Os bytes que as placas de rede de verdade (um cabo, o Wi-Fi, um celular) receberam e enviaram até
// agora; falso quando a tabela não se lê (mod: ReadNetworkBytes, 60259).
bool UsageSource::readNetBytes(quint64 *in, quint64 *out) const
{
    const QByteArray table = read(QStringLiteral("proc/net/dev"));
    if (table.isEmpty())
        return false;
    *in = *out = 0;
    for (const QByteArray &line : table.split('\n')) {
        const qsizetype colon = line.indexOf(':');
        if (colon < 0)
            continue;
        const QString name = QString::fromUtf8(line.left(colon)).trimmed();
        const QString dir = m_root + QStringLiteral("/sys/class/net/") + name;
        // HardwareInterface: a placa tem aparelho por trás (não é o lo, uma ponte, um túnel nem um veth).
        // OperStatus Up: "unknown" é de driver que não diz o estado do cabo.
        const QString state = QString::fromLatin1(read(QStringLiteral("sys/class/net/") + name + QStringLiteral("/operstate"))).trimmed();
        if (!QFileInfo::exists(dir + QStringLiteral("/device")) || (state != QLatin1String("up") && state != QLatin1String("unknown")))
            continue;
        const QList<QByteArray> fields = line.mid(colon + 1).simplified().split(' ');
        *in += fields.value(0).toULongLong();
        *out += fields.value(8).toULongLong();
    }
    return true;
}

void UsageSource::measureNet(qint64 nowMs)
{
    quint64 in = 0, out = 0;
    if (!readNetBytes(&in, &out))
        return;
    // Uma placa que sai faz os totais encolherem: essa olhada só conta (mod: 101803).
    if (m_netAt && nowMs > m_netAt && in >= m_netIn && out >= m_netOut) {
        const double elapsed = (nowMs - m_netAt) / 1000.0;
        const double downRate = (in - m_netIn) / elapsed;
        const double upRate = (out - m_netOut) / elapsed;
        m_net.downText = formatRate(downRate);
        m_net.upText = formatRate(upRate);
        m_net.down.append(float(downRate));
        m_net.up.append(float(upRate));
        if (m_net.down.size() > kUsageHistory) {
            m_net.down.removeFirst();
            m_net.up.removeFirst();
        }
        emit netMeasured();
    }
    m_netIn = in;
    m_netOut = out;
    m_netAt = nowMs;
}
