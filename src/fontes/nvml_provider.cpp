#include "gpu_provider.h"

#include <QLibrary>

#include <algorithm>

// Só o que se usa da NVML (nvml.h), com as assinaturas dela; 0 é NVML_SUCCESS.
struct NvmlProvider::Api {
    QLibrary lib{QStringLiteral("libnvidia-ml.so.1")};
    struct Memory {
        unsigned long long total, free, used;
    };
    struct Utilization {
        unsigned gpu, memory;
    };
    int (*init)() = nullptr;
    int (*count)(unsigned *) = nullptr;
    int (*handle)(unsigned, void **) = nullptr;
    int (*memory)(void *, Memory *) = nullptr;
    int (*utilization)(void *, Utilization *) = nullptr;
    int (*name)(void *, char *, unsigned) = nullptr;
    int (*temperature)(void *, int, unsigned *) = nullptr;
    int (*powerUsage)(void *, unsigned *) = nullptr;
    int (*powerLimit)(void *, unsigned *) = nullptr;
};

NvmlProvider::~NvmlProvider()
{
    delete m_api;
}

bool NvmlProvider::load()
{
    if (m_tried)
        return m_ok;
    m_tried = true;
    m_api = new Api;
    Api &a = *m_api;
    if (!a.lib.load())
        return false;
    a.init = reinterpret_cast<int (*)()>(a.lib.resolve("nvmlInit_v2"));
    a.count = reinterpret_cast<int (*)(unsigned *)>(a.lib.resolve("nvmlDeviceGetCount_v2"));
    a.handle = reinterpret_cast<int (*)(unsigned, void **)>(a.lib.resolve("nvmlDeviceGetHandleByIndex_v2"));
    a.memory = reinterpret_cast<int (*)(void *, Api::Memory *)>(a.lib.resolve("nvmlDeviceGetMemoryInfo"));
    a.utilization = reinterpret_cast<int (*)(void *, Api::Utilization *)>(a.lib.resolve("nvmlDeviceGetUtilizationRates"));
    a.name = reinterpret_cast<int (*)(void *, char *, unsigned)>(a.lib.resolve("nvmlDeviceGetName"));
    a.temperature = reinterpret_cast<int (*)(void *, int, unsigned *)>(a.lib.resolve("nvmlDeviceGetTemperature"));
    a.powerUsage = reinterpret_cast<int (*)(void *, unsigned *)>(a.lib.resolve("nvmlDeviceGetPowerUsage"));
    a.powerLimit = reinterpret_cast<int (*)(void *, unsigned *)>(a.lib.resolve("nvmlDeviceGetEnforcedPowerLimit"));
    unsigned count = 0;
    if (!a.init || !a.count || !a.handle || !a.memory || a.init() != 0 || a.count(&count) != 0)
        return false;
    for (unsigned i = 0; i < count; ++i) {
        void *device = nullptr;
        if (a.handle(i, &device) == 0)
            m_devices.append(device);
    }
    m_ok = !m_devices.isEmpty();
    return m_ok;
}

bool NvmlProvider::available()
{
    return load();
}

QList<GpuReading> NvmlProvider::read()
{
    QList<GpuReading> list;
    if (!load())
        return list;
    const Api &a = *m_api;
    for (void *device : std::as_const(m_devices)) {
        Api::Memory memory{};
        if (a.memory(device, &memory) != 0)
            continue;
        GpuReading r;
        r.vramUsed = qint64(memory.used);
        r.vramTotal = qint64(memory.total);
        Api::Utilization util{};
        if (a.utilization && a.utilization(device, &util) == 0)
            r.busy = int(std::min(util.gpu, 100u));
        unsigned value = 0;
        if (a.temperature && a.temperature(device, 0, &value) == 0)
            r.temperature = int(value) * 10;
        unsigned limit = 0;
        if (a.powerUsage && a.powerLimit && a.powerUsage(device, &value) == 0 && a.powerLimit(device, &limit) == 0 && limit > 0)
            r.power = int(100.0 * value / limit + 0.5);
        char name[96] = {};
        if (a.name && a.name(device, name, sizeof(name)) == 0)
            r.name = QString::fromUtf8(name);
        list.append(r);
    }
    return list;
}
