// O uso do processador, da memória e da placa de vídeo e a velocidade da rede, lidos de arquivos de
// mentira numa pasta temporária no lugar do /proc e do /sys (mod: UsageThreadProc, 50231, e
// OnNetSpeedTimer, 101794, ReadNetworkBytes, 60259): o processador pelos tempos do /proc/stat, a
// memória pelo /proc/meminfo, a frequência e os núcleos, a placa AMD pelos mem_info_vram_*, e a rede
// pelo /proc/net/dev só nas placas de verdade que estão de pé. Nenhum arquivo do sistema é lido.
#include "apoio/teste.h"
#include "fontes/usage_source.h"

#include <QSignalSpy>
#include <QTemporaryDir>

#include <memory>

// A NVML de mentira: nenhum teste abre a biblioteca de verdade nem lê a placa real.
struct NvmlFalsa : GpuProvider {
    bool presente = true;
    QList<GpuReading> placas;
    bool available() override { return presente && !placas.isEmpty(); }
    QList<GpuReading> read() override { return placas; }
};

class TesteUsoDoSistema : public QObject {
    Q_OBJECT

    // Uma pasta nova para cada teste: um não herda os arquivos do outro.
    std::unique_ptr<QTemporaryDir> m_raiz;
    QObject m_cliente;

    void escreve(const QString &caminho, const QString &texto)
    {
        const QString completo = m_raiz->filePath(caminho);
        QDir().mkpath(QFileInfo(completo).path());
        QFile arquivo(completo);
        QVERIFY(arquivo.open(QIODevice::WriteOnly | QIODevice::Truncate));
        arquivo.write(texto.toUtf8());
    }
    // Os tempos do /proc/stat: usuário, nice, sistema, ocioso e o resto, com duas threads.
    void estatistica(int usuario, int sistema, int ocioso, int espera = 0)
    {
        escreve(QStringLiteral("proc/stat"),
                QStringLiteral("cpu  %1 0 %2 %3 %4 0 0 0 0 0\ncpu0 1 0 1 1 0 0 0 0 0 0\ncpu1 1 0 1 1 0 0 0 0 0 0\nintr 12\n")
                    .arg(usuario).arg(sistema).arg(ocioso).arg(espera));
    }
    void memoria(int total, int disponivel)
    {
        escreve(QStringLiteral("proc/meminfo"),
                QStringLiteral("MemTotal:       %1 kB\nMemFree:         100 kB\nMemAvailable:   %2 kB\nBuffers:        1000 kB\nCached:         3000 kB\n"
                               "Committed_AS:   5000000 kB\nCommitLimit:   20000000 kB\n").arg(total).arg(disponivel));
    }
    void placa(const QString &cartao, qint64 usada, qint64 total)
    {
        const QString base = QStringLiteral("sys/class/drm/%1/device/").arg(cartao);
        escreve(base + QStringLiteral("mem_info_vram_used"), QString::number(usada) + QLatin1Char('\n'));
        escreve(base + QStringLiteral("mem_info_vram_total"), QString::number(total) + QLatin1Char('\n'));
    }
    // Uma interface de rede: de verdade (com `device`) ou virtual, de pé ou não.
    void interface(const QString &nome, bool verdadeira, const QString &estado)
    {
        escreve(QStringLiteral("sys/class/net/%1/operstate").arg(nome), estado + QLatin1Char('\n'));
        if (verdadeira)
            QDir().mkpath(m_raiz->filePath(QStringLiteral("sys/class/net/%1/device").arg(nome)));
    }
    void bytes(const QMap<QString, QPair<qint64, qint64>> &placas)
    {
        QString texto = QStringLiteral("Inter-|   Receive                            |  Transmit\n face |bytes    packets errs drop fifo frame compressed multicast|bytes    packets errs drop fifo colls carrier compressed\n");
        for (auto it = placas.begin(); it != placas.end(); ++it)
            texto += QStringLiteral("  %1: %2 10 0 0 0 0 0 0 %3 10 0 0 0 0 0 0\n").arg(it.key()).arg(it.value().first).arg(it.value().second);
        escreve(QStringLiteral("proc/net/dev"), texto);
    }

private slots:
    void init() { m_raiz = std::make_unique<QTemporaryDir>(); }

    // Mod 50267-50278: o processador é o tempo ocupado sobre o total desde a medida de antes; o que
    // esperou o disco conta como ocioso.
    void oProcessadorEOTempoOcupadoDesdeAMedidaDeAntes()
    {
        estatistica(100, 100, 800);
        UsageSource fonte(m_raiz->path());
        fonte.setDemand(&m_cliente, {true, false, false, false});
        estatistica(160, 140, 900); // 100 ocupado e 100 ocioso
        fonte.measure();
        QCOMPARE(fonte.details().cpu, 50);
        estatistica(160, 140, 900 + 20, 60); // 80 ocioso e nenhum ocupado a mais: 0 %
        fonte.measure();
        QCOMPARE(fonte.details().cpu, 0);
        estatistica(260, 140, 920, 60); // 100 ocupado e nenhum ocioso
        fonte.measure();
        QCOMPARE(fonte.details().cpu, 100);
        // Sem tempo novo, a medida de antes fica (mod: 50272).
        fonte.measure();
        QCOMPARE(fonte.details().cpu, 100);
    }

    // Mod 50213-50229 e 50279-50290: as threads, os núcleos, a frequência de agora e a base.
    void osNucleosAsThreadsEAFrequencia()
    {
        estatistica(1, 1, 1);
        escreve(QStringLiteral("proc/cpuinfo"),
                QStringLiteral("processor\t: 0\nphysical id\t: 0\ncore id\t\t: 0\ncpu MHz\t\t: 999.0\n\nprocessor\t: 1\nphysical id\t: 0\ncore id\t\t: 0\ncpu MHz\t\t: 999.0\n"));
        escreve(QStringLiteral("sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq"), QStringLiteral("3000000\n"));
        escreve(QStringLiteral("sys/devices/system/cpu/cpu1/cpufreq/scaling_cur_freq"), QStringLiteral("3400000\n"));
        escreve(QStringLiteral("sys/devices/system/cpu/cpu0/cpufreq/base_frequency"), QStringLiteral("2400000\n"));
        UsageSource fonte(m_raiz->path());
        fonte.setDemand(&m_cliente, {true, false, false, false});
        fonte.measure();
        QCOMPARE(fonte.details().threads, 2);
        QCOMPARE(fonte.details().cores, 1); // as duas threads são do mesmo núcleo
        QCOMPARE(fonte.details().cpuMhz, 3200);
        QCOMPARE(fonte.details().cpuBaseMhz, 2400);
        // Sem o cpufreq, a do /proc/cpuinfo; sem a base do driver, a nominal do ACPI.
        QFile::remove(m_raiz->filePath(QStringLiteral("sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq")));
        QFile::remove(m_raiz->filePath(QStringLiteral("sys/devices/system/cpu/cpu1/cpufreq/scaling_cur_freq")));
        QFile::remove(m_raiz->filePath(QStringLiteral("sys/devices/system/cpu/cpu0/cpufreq/base_frequency")));
        escreve(QStringLiteral("sys/devices/system/cpu/cpu0/acpi_cppc/nominal_freq"), QStringLiteral("2800\n"));
        fonte.measure();
        QCOMPARE(fonte.details().cpuMhz, 999);
        QCOMPARE(fonte.details().cpuBaseMhz, 2800);
    }

    // Mod 50291-50308: em uso é o total menos o disponível, a utilização a parte dele, o cache e a
    // memória confirmada com o limite dela.
    void aMemoriaVemDoMeminfo()
    {
        estatistica(1, 1, 1);
        memoria(16000000, 4000000);
        UsageSource fonte(m_raiz->path());
        fonte.setDemand(&m_cliente, {true, false, false, false});
        fonte.measure();
        const UsageDetails &u = fonte.details();
        QCOMPARE(u.ram, 75);
        QCOMPARE(u.ramTotal, qint64(16000000) * 1024);
        QCOMPARE(u.ramAvailable, qint64(4000000) * 1024);
        QCOMPARE(u.ramUsed, qint64(12000000) * 1024);
        QCOMPARE(u.ramCached, qint64(4000) * 1024); // o cache e os buffers
        QCOMPARE(u.commitUsed, qint64(5000000) * 1024);
        QCOMPARE(u.commitLimit, qint64(20000000) * 1024);
    }

    // Mod 50354-50361 e 49957: as últimas 60 medidas de cada, a mais velha primeiro.
    void osGraficosGuardamAsUltimas60Medidas()
    {
        estatistica(1, 1, 1);
        memoria(1000, 500);
        UsageSource fonte(m_raiz->path());
        fonte.setDemand(&m_cliente, {true, false, false, false});
        for (int i = 0; i < 70; ++i) {
            estatistica(1 + i * 10, 1, 1 + i * 10); // sempre 50 %
            fonte.measure();
        }
        QCOMPARE(fonte.details().history[0].size(), 60);
        QCOMPARE(fonte.details().history[1].size(), 60);
        QCOMPARE(fonte.details().history[0].last(), 50.0f);
        QCOMPARE(fonte.details().history[1].last(), 50.0f);
        QVERIFY(fonte.details().history[2].isEmpty()); // sem a placa, nada
    }

    // Mod 50309-50353: a placa com mais memória de vídeo em uso, só enquanto a memória de vídeo é pedida, com o
    // que o driver diz dela.
    void aPlacaComMaisMemoriaDeVideoEmUso()
    {
        estatistica(1, 1, 1);
        placa(QStringLiteral("card0"), 1000, 4000);
        placa(QStringLiteral("card1"), 3 * 1024 * 1024 * 1024LL, 8 * 1024 * 1024 * 1024LL);
        escreve(QStringLiteral("sys/class/drm/card1/device/gpu_busy_percent"), QStringLiteral("37\n"));
        escreve(QStringLiteral("sys/class/drm/card1/device/mem_info_gtt_used"), QStringLiteral("500\n"));
        escreve(QStringLiteral("sys/class/drm/card1/device/mem_info_gtt_total"), QStringLiteral("9000\n"));
        escreve(QStringLiteral("sys/class/drm/card1/device/product_name"), QStringLiteral("Radeon de Mentira\n"));
        escreve(QStringLiteral("sys/class/drm/card1/device/hwmon/hwmon3/temp1_input"), QStringLiteral("65500\n"));
        escreve(QStringLiteral("sys/class/drm/card1/device/hwmon/hwmon3/fan1_input"), QStringLiteral("1200\n"));
        escreve(QStringLiteral("sys/class/drm/card1/device/hwmon/hwmon3/power1_average"), QStringLiteral("100000000\n"));
        escreve(QStringLiteral("sys/class/drm/card1/device/hwmon/hwmon3/power1_cap"), QStringLiteral("200000000\n"));
        // Uma saída de vídeo (card1-DP-1) não é uma placa.
        placa(QStringLiteral("card1-DP-1"), 99LL * 1024 * 1024 * 1024, 100LL * 1024 * 1024 * 1024);
        UsageSource fonte(m_raiz->path());
        fonte.setDemand(&m_cliente, {true, false, false, false});
        fonte.measure();
        QCOMPARE(fonte.details().vramUsed, qint64(-1)); // ninguém pediu a placa
        QCOMPARE(fonte.details().gpu, -1);
        fonte.setDemand(&m_cliente, {true, true, false, false});
        fonte.measure();
        const UsageDetails &u = fonte.details();
        QCOMPARE(u.vramUsed, 3 * 1024 * 1024 * 1024LL);
        QCOMPARE(u.vramTotal, 8 * 1024 * 1024 * 1024LL);
        QCOMPARE(u.sharedUsed, qint64(500));
        QCOMPARE(u.sharedTotal, qint64(9000));
        QCOMPARE(u.gpu, 37);
        QCOMPARE(u.gpuName, QStringLiteral("Radeon de Mentira"));
        QCOMPARE(u.gpuTemperature, 655); // décimos de grau
        QCOMPARE(u.gpuFan, 1200);
        QCOMPARE(u.gpuPower, 500); // décimos de por cento do limite
        QCOMPARE(u.history[2].last(), 37.0f);
        QCOMPARE(u.history[3].last(), 65.5f);
        // Sem a placa pedida de novo, ela some.
        fonte.setDemand(&m_cliente, {true, false, false, false});
        fonte.measure();
        QCOMPARE(fonte.details().vramUsed, qint64(-1));
    }

    // O nome da placa pelo banco de ids do PCI quando o driver não o diz.
    void oNomeDaPlacaPeloBancoDeIdsDoPci()
    {
        estatistica(1, 1, 1);
        placa(QStringLiteral("card0"), 10, 100);
        escreve(QStringLiteral("sys/class/drm/card0/device/uevent"), QStringLiteral("DRIVER=amdgpu\nPCI_ID=1002:73FF\n"));
        escreve(QStringLiteral("usr/share/hwdata/pci.ids"),
                QStringLiteral("# comentário\n10de  NVIDIA Corporation\n\t73ff  Outra\n1002  Advanced Micro Devices, Inc. [AMD/ATI]\n"
                               "\t73df  Navi 22\n\t73ff  Navi 23 [Radeon RX 6600/6600 XT/6600M]\n\t\t1002 0e3a  Subsistema\n"));
        UsageSource fonte(m_raiz->path());
        fonte.setDemand(&m_cliente, {true, true, false, false});
        fonte.measure();
        QCOMPARE(fonte.details().gpuName, QStringLiteral("Radeon RX 6600/6600 XT/6600M"));
        // Parar e recomeçar esquece tudo, o nome também: ele é lido de novo.
        fonte.setDemand(&m_cliente, {});
        fonte.setDemand(&m_cliente, {true, true, false, false});
        fonte.measure();
        QCOMPARE(fonte.details().gpuName, QStringLiteral("Radeon RX 6600/6600 XT/6600M"));
    }

    // Decisão 0002: sem os arquivos mem_info_vram_* (NVIDIA, Intel, sem placa), o motivo; com eles, nenhum.
    void aMemoriaDeVideoSoSeLeNasPlacasAmd()
    {
        QCOMPARE(UsageSource(m_raiz->path()).vramUnavailable().isEmpty(), false);
        placa(QStringLiteral("card0"), 1, 2);
        QVERIFY(UsageSource(m_raiz->path()).vramUnavailable().isEmpty());
    }

    // Mod 50309-50349: a placa com mais memória em uso, de qualquer fabricante; a NVIDIA vem pela NVML (interface de
    // mentira aqui) com o uso, a temperatura, a energia e o nome.
    void aNvidiaVemPelaNvml()
    {
        NvmlFalsa nvml;
        nvml.placas = {GpuReading{3000, 8000, 42, 655, 70, QStringLiteral("GeForce RTX 3060")}};
        UsageSource fonte(m_raiz->path(), &nvml);
        QVERIFY(fonte.vramUnavailable().isEmpty());
        fonte.setDemand(&m_cliente, {true, true, false, false});
        fonte.measure();
        QCOMPARE(fonte.details().vramUsed, 3000);
        QCOMPARE(fonte.details().vramTotal, 8000);
        QCOMPARE(fonte.details().gpu, 42);
        QCOMPARE(fonte.details().gpuTemperature, 655);
        QCOMPARE(fonte.details().gpuPower, 70);
        QCOMPARE(fonte.details().gpuName, QStringLiteral("GeForce RTX 3060"));
        QCOMPARE(fonte.details().sharedUsed, -1);
    }

    // Uma AMD com mais em uso que a NVIDIA ganha, e o contrário.
    void aPlacaComMaisMemoriaEmUsoGanha()
    {
        NvmlFalsa nvml;
        nvml.placas = {GpuReading{3000, 8000, 42, -1, -1, QStringLiteral("NVIDIA")}};
        placa(QStringLiteral("card0"), 5000, 9000);
        UsageSource fonte(m_raiz->path(), &nvml);
        fonte.setDemand(&m_cliente, {true, true, false, false});
        fonte.measure();
        QCOMPARE(fonte.details().vramUsed, 5000);
        QCOMPARE(fonte.details().vramTotal, 9000);
        nvml.placas = {GpuReading{6000, 8000, 42, -1, -1, QStringLiteral("NVIDIA")}};
        fonte.measure();
        QCOMPARE(fonte.details().vramUsed, 6000);
        QCOMPARE(fonte.details().gpuName, QStringLiteral("NVIDIA"));
    }

    // Sem a placa na demanda a NVML nem é lida; sem NVML nem AMD (a Intel integrada) o motivo diz por quê.
    void semNvmlNemAmdAMemoriaFicaIndisponivel()
    {
        NvmlFalsa nvml;
        nvml.presente = false;
        UsageSource fonte(m_raiz->path(), &nvml);
        QVERIFY(!fonte.vramUnavailable().isEmpty());
        QVERIFY(fonte.vramUnavailable().contains(QStringLiteral("Intel")));
        fonte.setDemand(&m_cliente, {true, true, false, false});
        fonte.measure();
        QCOMPARE(fonte.details().vramUsed, -1);
    }

    // Mod 60259-60277: só as placas de verdade (têm `device`) que estão de pé; o lo, uma ponte, um túnel e uma
    // placa caída não contam.
    void aRedeSoContaAsPlacasDeVerdadeDePe()
    {
        interface(QStringLiteral("enp5s0"), true, QStringLiteral("up"));
        interface(QStringLiteral("wlan0"), true, QStringLiteral("unknown"));
        interface(QStringLiteral("enp6s0"), true, QStringLiteral("down"));
        interface(QStringLiteral("lo"), false, QStringLiteral("unknown"));
        interface(QStringLiteral("docker0"), false, QStringLiteral("up"));
        UsageSource fonte(m_raiz->path());
        bytes({{QStringLiteral("enp5s0"), {1000, 100}}, {QStringLiteral("wlan0"), {2000, 200}}, {QStringLiteral("enp6s0"), {9999999, 9999999}},
               {QStringLiteral("lo"), {7777777, 7777777}}, {QStringLiteral("docker0"), {5555555, 5555555}}});
        fonte.measureNet(10000); // a primeira olhada só conta
        QVERIFY(fonte.net().down.isEmpty());
        bytes({{QStringLiteral("enp5s0"), {1000 + 500000, 100 + 50000}}, {QStringLiteral("wlan0"), {2000 + 500000, 200 + 50000}},
               {QStringLiteral("enp6s0"), {99999999, 99999999}}, {QStringLiteral("lo"), {99999999, 99999999}},
               {QStringLiteral("docker0"), {99999999, 99999999}}});
        QSignalSpy medidas(&fonte, &UsageSource::netMeasured);
        fonte.measureNet(11000); // 1 s depois
        QCOMPARE(medidas.size(), 1);
        QCOMPARE(fonte.net().down, QList<float>{1000000.0f});
        QCOMPARE(fonte.net().up, QList<float>{100000.0f});
        QCOMPARE(fonte.net().downText, QStringLiteral("1.0M"));
        QCOMPARE(fonte.net().upText, QStringLiteral("100K"));
    }

    // Mod 101803-101821: os bytes por segundo pelo tempo que passou; uma placa que sai (os totais encolhem)
    // só conta; 60 medidas no máximo.
    void aVelocidadeVemDoTempoQuePassou()
    {
        interface(QStringLiteral("eth0"), true, QStringLiteral("up"));
        UsageSource fonte(m_raiz->path());
        bytes({{QStringLiteral("eth0"), {0, 0}}});
        fonte.measureNet(1000);
        bytes({{QStringLiteral("eth0"), {3000000, 0}}});
        fonte.measureNet(3000); // 3 MB em 2 s
        QCOMPARE(fonte.net().down.last(), 1500000.0f);
        QCOMPARE(fonte.net().downText, QStringLiteral("1.5M"));
        QCOMPARE(fonte.net().upText, QStringLiteral("0K"));
        bytes({{QStringLiteral("eth0"), {10, 0}}}); // a placa saiu e voltou: os totais encolheram
        fonte.measureNet(4000);
        QCOMPARE(fonte.net().down.size(), 1);
        bytes({{QStringLiteral("eth0"), {1000010, 0}}});
        fonte.measureNet(5000);
        QCOMPARE(fonte.net().down.size(), 2);
        QCOMPARE(fonte.net().down.last(), 1000000.0f);
        for (int i = 0; i < 70; ++i) {
            bytes({{QStringLiteral("eth0"), {2000010 + i * 100, 0}}});
            fonte.measureNet(6000 + i * 1000);
        }
        QCOMPARE(fonte.net().down.size(), 60);
        QCOMPARE(fonte.net().up.size(), 60);
    }

    // Mod 101462 e 101778: só mede enquanto algum cliente quer; sem ninguém, esquece o que sabia.
    void soMedeEnquantoAlgumClienteQuer()
    {
        estatistica(1, 1, 1);
        memoria(1000, 500);
        interface(QStringLiteral("eth0"), true, QStringLiteral("up"));
        bytes({{QStringLiteral("eth0"), {0, 0}}});
        UsageSource fonte(m_raiz->path());
        QSignalSpy medidas(&fonte, &UsageSource::measured);
        QVERIFY(!fonte.measuring() && !fonte.measuringNet());
        QObject outro;
        fonte.setDemand(&m_cliente, {false, false, false, true});
        QVERIFY(fonte.measuringNet() && !fonte.measuring());
        fonte.setDemand(&outro, {true, false, true, false});
        QVERIFY(fonte.measuring() && fonte.measuringNet());
        // A primeira medida vem meio segundo depois de começar (mod: 50257).
        QTRY_VERIFY_WITH_TIMEOUT(medidas.size() >= 1, 2000);
        QCOMPARE(fonte.details().ram, 50);
        fonte.setDemand(&outro, {});
        QVERIFY(!fonte.measuring());
        QCOMPARE(fonte.details().ram, -1); // mod: g_usage = {}, 101546
        QVERIFY(fonte.details().history[0].isEmpty());
        fonte.setDemand(&m_cliente, {});
        QVERIFY(!fonte.measuringNet());
        QVERIFY(fonte.net().down.isEmpty());
        QVERIFY(fonte.net().downText.isEmpty());
    }
};

ILHA_TEST_MAIN(TesteUsoDoSistema)
#include "teste_uso_do_sistema.moc"
