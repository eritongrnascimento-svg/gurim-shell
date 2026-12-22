// O uso do processador, da memória e da memória de vídeo e a velocidade da rede na ilha (mod: usageCpu,
// usageRam, usageVram e islandNetSpeed, 41563 e 41752; os itens, 105697 e 105802; UsageText, 101591;
// UpdateUsageWatch, 101463; UpdateNetSpeedWatch, 101762; o clique, 118534 e 118642; e o painel,
// UsagePanel, 50381): os dois itens só com as opções (desligadas de saída, 121119-121121 e 120957), um
// espaço para cada um ligado, o valor que conta até o novo em 0,8 s, a fonte que só mede o que alguma
// ilha quer, o painel com uma aba para cada um, e a memória de vídeo esmaecida sem a placa AMD. Contra um
// /proc e um /sys de mentira: nenhum arquivo do sistema é lido, e o monitor do sistema não abre.
#include "aplicativo/options_binding.h"
#include "aplicativo/usage_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "catalogo/options_catalog.h"
#include "modelo/island_model.h"

#include <QSignalSpy>
#include <QTemporaryDir>

class TesteUso : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    QTemporaryDir m_raiz;
    double m_agora = 100;
    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        Ilha(const QString &arquivo, UsageSource &fonte, double *agora)
            : opcoes(arquivo, padroesDoMod())
        {
            opcoes.setValue(QStringLiteral("islandNetwork"), 0);
            opcoes.setValue(QStringLiteral("islandVolume"), 0);
            bindOptions(opcoes, modelo);
            modelo.usage()->setClock([agora] { return *agora; });
            modelo.usage()->setAnimations(0, 100); // as contas do teste são a 100 %
            bindUsage(fonte, modelo);
        }
        bool temItem(const char *nome) { return modelo.items().contains(QLatin1String(nome)); }
        UsageModel *uso() { return modelo.usage(); }
        void liga(const char *opcao, int valor = 1) { opcoes.setValue(QLatin1String(opcao), valor); }
    };
    QString arquivoNovo()
    {
        static int n = 0;
        return m_pasta.filePath(QStringLiteral("ilharc%1").arg(++n));
    }
    static UsageDetails medida(int cpu, int ram, qint64 vram = -1)
    {
        static double quando = 1;
        UsageDetails u;
        u.cpu = cpu;
        u.ram = ram;
        u.vramUsed = vram;
        u.measuredAt = quando++;
        return u;
    }
    static QStringList nomes(const QVariantList &lista, const char *chave)
    {
        QStringList out;
        for (const QVariant &v : lista)
            out << v.toMap().value(QLatin1String(chave)).toString();
        return out;
    }

private slots:
    // Mod 42160, 101371 e 101415: o item do uso existe com qualquer das três, o da rede com a sua; nenhum de saída.
    void osItensSoExistemComAsOpcoes()
    {
        UsageSource fonte(m_raiz.path());
        Ilha ilha(arquivoNovo(), fonte, &m_agora);
        QVERIFY(!ilha.temItem("usage") && !ilha.temItem("netSpeed"));
        ilha.liga("usageRam");
        QVERIFY(ilha.temItem("usage") && !ilha.temItem("netSpeed"));
        ilha.liga("usageRam", 0);
        QVERIFY(!ilha.temItem("usage"));
        ilha.liga("islandNetSpeed");
        QVERIFY(!ilha.temItem("usage") && ilha.temItem("netSpeed"));
    }

    // Mod 105705-105722: um espaço para cada um ligado, na ordem CPU, RAM, VRAM, com o nome curto.
    void umEspacoParaCadaUmLigadoNaOrdemDoMod()
    {
        UsageSource fonte(m_raiz.path());
        Ilha ilha(arquivoNovo(), fonte, &m_agora);
        ilha.liga("usageVram");
        ilha.liga("usageCpu");
        QCOMPARE(nomes(ilha.uso()->usages(), "kind"), (QStringList{QStringLiteral("cpu"), QStringLiteral("gpu")}));
        QCOMPARE(nomes(ilha.uso()->usages(), "name"), (QStringList{QStringLiteral("CPU"), QStringLiteral("VRAM")}));
        ilha.liga("usageRam");
        QCOMPARE(nomes(ilha.uso()->usages(), "name"), (QStringList{QStringLiteral("CPU"), QStringLiteral("RAM"), QStringLiteral("VRAM")}));
        QCOMPARE(nomes(ilha.uso()->usages(), "icon"), (QStringList{QStringLiteral("component"), QStringLiteral("smartcard"), QStringLiteral("desktop")}));
    }

    // Mod 101591-101609 e 101564-101583: "23%", "850M", "1.6G", um traço sem a medida; o valor novo vem contando
    // de onde está, em 0,8 s com o movimento suave; sem animações, de uma vez.
    void oValorContaAteOValorNovo()
    {
        UsageSource fonte(m_raiz.path());
        Ilha ilha(arquivoNovo(), fonte, &m_agora);
        UsageModel *uso = ilha.uso();
        QCOMPARE(uso->valueText(0), QStringLiteral("–"));
        uso->setDetails(medida(20, 40, 850LL * 1024 * 1024));
        QCOMPARE(uso->valueText(0), QStringLiteral("20%")); // o primeiro, de uma vez
        QCOMPARE(uso->valueText(1), QStringLiteral("40%"));
        QCOMPARE(uso->valueText(2), QStringLiteral("850M"));
        QVERIFY(!uso->animating());
        uso->setDetails(medida(60, 40, 1638LL * 1024 * 1024));
        QCOMPARE(uso->valueText(0), QStringLiteral("20%"));
        QVERIFY(uso->animating());
        m_agora += 0.4; // metade do tempo: o meio da curva
        QCOMPARE(uso->valueText(0), QStringLiteral("40%"));
        m_agora += 0.2; // 0,75 do tempo: 1 - (2 - 1,5)^3 / 2 = 0,9375
        QCOMPARE(uso->valueText(0), QStringLiteral("58%"));
        m_agora += 0.2;
        QCOMPARE(uso->valueText(0), QStringLiteral("60%"));
        QCOMPARE(uso->valueText(2), QStringLiteral("1.6G"));
        QVERIFY(!uso->animating());
        // Uma medida que some vai para o traço de uma vez.
        uso->setDetails(medida(-1, 40));
        QCOMPARE(uso->valueText(0), QStringLiteral("–"));
        // As animações desligadas (ou só as parciais, que não contam as decorações): sem contar.
        for (int nivel : {1, 2}) {
            uso->setAnimations(nivel, 100);
            uso->setDetails(medida(10, 40));
            uso->setDetails(medida(90, 40));
            QCOMPARE(uso->valueText(0), QStringLiteral("90%"));
            QVERIFY(!uso->animating());
        }
        // E a velocidade escolhida muda o tempo (mod: AnimationSeconds, 2956).
        uso->setAnimations(0, 200);
        m_agora += 1;
        uso->setDetails(medida(10, 40));
        m_agora += 0.2; // 0,4 s a 200 % é o meio
        QCOMPARE(uso->valueText(0), QStringLiteral("50%"));
    }

    // Mod 105804-105811 e 110742: o enviado sobre o recebido, um traço antes da primeira medida; a dica.
    void aVelocidadeDaRedeDizEnviadoERecebido()
    {
        UsageSource fonte(m_raiz.path());
        Ilha ilha(arquivoNovo(), fonte, &m_agora);
        QCOMPARE(ilha.uso()->netUp(), QStringLiteral("↑ –"));
        QCOMPARE(ilha.uso()->netDown(), QStringLiteral("↓ –"));
        NetUsage rede;
        rede.upText = QStringLiteral("12K");
        rede.downText = QStringLiteral("3.4M");
        rede.up = {12000.0f};
        rede.down = {3400000.0f};
        ilha.uso()->setNet(rede);
        QCOMPARE(ilha.uso()->netUp(), QStringLiteral("↑ 12K"));
        QCOMPARE(ilha.uso()->netDown(), QStringLiteral("↓ 3.4M"));
        QCOMPARE(ilha.uso()->netTip(), QStringLiteral("Velocidade da rede (envio e recebimento)"));
    }

    // Mod 101463-101520 e 101762-101791: a fonte só mede o que alguma ilha quer, uma só para todas.
    void aFonteSoMedeOQueAlgumaIlhaQuer()
    {
        UsageSource fonte(m_raiz.path());
        Ilha desligada(arquivoNovo(), fonte, &m_agora);
        QVERIFY(!fonte.measuring() && !fonte.measuringNet());
        Ilha outra(arquivoNovo(), fonte, &m_agora);
        outra.liga("usageCpu");
        QVERIFY(fonte.measuring() && !fonte.measuringNet());
        desligada.liga("islandNetSpeed");
        QVERIFY(fonte.measuring() && fonte.measuringNet());
        outra.liga("usageCpu", 0);
        QVERIFY(!fonte.measuring() && fonte.measuringNet());
        desligada.liga("islandNetSpeed", 0);
        QVERIFY(!fonte.measuringNet());
        // Uma ilha que sai da cena deixa de contar.
        {
            Ilha passageira(arquivoNovo(), fonte, &m_agora);
            passageira.liga("usageRam");
            QVERIFY(fonte.measuring());
        }
        QVERIFY(!fonte.measuring());
    }

    // Mod 118534-118543 e 118642-118657: o clique abre o painel na aba do item; com ele aberto em outra aba, mostra a
    // dela sem fechar; o mesmo item o fecha. O que se mede o segue (101489-101497): a placa só na aba dela, a cada
    // segundo com o painel aberto, a rede só na dela.
    void oPainelAbreNaAbaDoItemEOQueSeMedeOSegue()
    {
        UsageSource fonte(m_raiz.path());
        Ilha ilha(arquivoNovo(), fonte, &m_agora);
        ilha.liga("usageCpu");
        ilha.liga("usageRam");
        ilha.liga("islandNetSpeed");
        UsageModel *uso = ilha.uso();
        ilha.modelo.clickItem(QStringLiteral("usage:ram"), 50);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("usage"));
        QCOMPARE(uso->kind(), int(UsageModel::Ram));
        QVERIFY(uso->fast() && !uso->wantsGpu());
        ilha.modelo.clickItem(QStringLiteral("usage:cpu"), 50);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("usage"));
        QCOMPARE(uso->kind(), int(UsageModel::Cpu));
        ilha.modelo.clickItem(QStringLiteral("netSpeed"), 80);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("usage"));
        QCOMPARE(uso->kind(), int(UsageModel::Net));
        QVERIFY(!uso->fast() && uso->wantsNet());
        // Pelas abas do próprio painel.
        uso->setKind(UsageModel::Gpu);
        QVERIFY(uso->wantsGpu() && uso->fast());
        ilha.modelo.clickItem(QStringLiteral("netSpeed"), 80); // outra aba aberta: mostra a da rede
        QCOMPARE(uso->kind(), int(UsageModel::Net));
        QVERIFY(!ilha.modelo.openPanel().isEmpty());
        ilha.modelo.clickItem(QStringLiteral("netSpeed"), 80); // a mesma: fecha
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QVERIFY(!uso->panelOpen());
        QVERIFY(!uso->fast());
    }

    // Mod 101773-101777 e 101488: só com a rede ligada o painel aberto nela mede a rede; sem nenhum item do uso, o
    // painel aberto na CPU mede o processador, a cada segundo, e fechado, para.
    void oPainelMedeMesmoSemOItemNaPilula()
    {
        UsageSource fonte(m_raiz.path());
        Ilha ilha(arquivoNovo(), fonte, &m_agora);
        ilha.liga("usageRam");
        ilha.modelo.clickItem(QStringLiteral("usage:ram"), 50);
        ilha.liga("usageRam", 0); // o item sai com o painel aberto: ele segue medindo
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("usage"));
        QVERIFY(fonte.measuring());
        ilha.uso()->setKind(UsageModel::Net);
        QVERIFY(!fonte.measuring() && fonte.measuringNet());
        ilha.modelo.closePanel();
        QVERIFY(!fonte.measuring() && !fonte.measuringNet());
    }

    // Mod 41145 e 73781: o botão do uso na Central abre o painel como o item da CPU.
    void oBotaoDaCentralAbreNaAbaDaCpu()
    {
        UsageSource fonte(m_raiz.path());
        Ilha ilha(arquivoNovo(), fonte, &m_agora);
        ilha.uso()->setKind(UsageModel::Gpu);
        ilha.modelo.openFromControlCenter(QStringLiteral("usage"));
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("usage"));
        QCOMPARE(ilha.uso()->kind(), int(UsageModel::Cpu));
        ilha.uso()->setKind(UsageModel::Ram);
        ilha.modelo.openFromControlCenter(QStringLiteral("usage"));
        QCOMPARE(ilha.uso()->kind(), int(UsageModel::Cpu));
        QVERIFY(!ilha.modelo.openPanel().isEmpty());
    }

    // Mod 118079-118082: o mouse parado no item também abre o painel, na aba dele.
    void oMouseParadoNoItemAbreOPainel()
    {
        UsageSource fonte(m_raiz.path());
        Ilha ilha(arquivoNovo(), fonte, &m_agora);
        ilha.liga("usageCpu");
        ilha.liga("usageVram");
        ilha.liga("islandHoverOpen");
        ilha.modelo.hoverItem(QStringLiteral("usage:gpu"), 60);
        ilha.modelo.advanceTime(0.5);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("usage"));
        QCOMPARE(ilha.uso()->kind(), int(UsageModel::Gpu));
    }

    // Mod 50616-50688 e 50786-50897: o título, os números e os gráficos de cada aba, como o mod os diz.
    void oPainelTemOsNumerosEOsGraficosDeCadaAba()
    {
        UsageSource fonte(m_raiz.path());
        Ilha ilha(arquivoNovo(), fonte, &m_agora);
        UsageModel *uso = ilha.uso();
        UsageDetails u = medida(42, 75, 3LL * 1024 * 1024 * 1024);
        u.cpuMhz = 3200;
        u.cpuBaseMhz = 2400;
        u.cores = 8;
        u.threads = 16;
        u.ramTotal = 16LL * 1024 * 1024 * 1024;
        u.ramUsed = 12LL * 1024 * 1024 * 1024;
        u.ramCached = 414LL * 1024 * 1024;
        u.ramAvailable = 4LL * 1024 * 1024 * 1024;
        u.commitUsed = 5LL * 1024 * 1024 * 1024;
        u.commitLimit = 20LL * 1024 * 1024 * 1024;
        u.gpu = 30;
        u.vramTotal = 8LL * 1024 * 1024 * 1024;
        u.sharedUsed = 100LL * 1024 * 1024;
        u.sharedTotal = 9000LL * 1024 * 1024;
        u.history[0] = {10, 20, 42};
        u.history[1] = {70, 75};
        u.history[2] = {30};
        uso->setDetails(u);
        auto valores = [uso] {
            QStringList out;
            for (const QVariant &v : uso->tiles())
                out << v.toMap().value(QStringLiteral("label")).toString() + QLatin1Char('=') + v.toMap().value(QStringLiteral("value")).toString();
            return out;
        };
        QCOMPARE(uso->tabs(), (QVariantList{QStringLiteral("CPU"), QStringLiteral("RAM"), QStringLiteral("VRAM"), QStringLiteral("Rede")}));
        QCOMPARE(uso->title(), QStringLiteral("Processador"));
        QCOMPARE(valores(), (QStringList{QStringLiteral("Uso=42%"), QStringLiteral("Frequência=3200 MHz"), QStringLiteral("Núcleos / threads=8 / 16"),
                                         QStringLiteral("Frequência base=2400 MHz")}));
        QCOMPARE(uso->graphs().size(), 1);
        QCOMPARE(uso->graphs().at(0).toMap().value(QStringLiteral("values")).toList().size(), 3);
        QCOMPARE(uso->graphs().at(0).toMap().value(QStringLiteral("top")).toDouble(), 100.0);
        uso->setKind(UsageModel::Ram);
        QCOMPARE(uso->title(), QStringLiteral("Memória"));
        QCOMPARE(valores(), (QStringList{QStringLiteral("Em uso=12.0 GB"), QStringLiteral("Total=16.0 GB"), QStringLiteral("Em cache=414 MB"),
                                         QStringLiteral("Disponível=4.0 GB"), QStringLiteral("Confirmada=5.0 GB / 20.0 GB"),
                                         QStringLiteral("Utilização=75%")}));
        // A placa: sem temperatura, um gráfico e os números sem os da temperatura, da energia e da ventoinha;
        // o título é "GPU" sem o nome dela.
        uso->setKind(UsageModel::Gpu);
        QCOMPARE(uso->title(), QStringLiteral("GPU"));
        QCOMPARE(valores(), (QStringList{QStringLiteral("Uso=30%"), QStringLiteral("Memória=3.0 GB / 8.0 GB"),
                                         QStringLiteral("Memória compartilhada=100 MB / 8.8 GB")}));
        QCOMPARE(uso->graphs().size(), 1);
        u.gpuName = QStringLiteral("Radeon RX 6600");
        u.gpuTemperature = 655;
        u.gpuPower = 500;
        u.gpuFan = 1200;
        u.history[3] = {60, 65.5f};
        uso->setDetails(u);
        QCOMPARE(uso->title(), QStringLiteral("Radeon RX 6600"));
        QCOMPARE(valores(), (QStringList{QStringLiteral("Uso=30%"), QStringLiteral("Memória=3.0 GB / 8.0 GB"), QStringLiteral("Temperatura=66 °C"),
                                         QStringLiteral("Energia=50%"), QStringLiteral("Ventoinha=1200 RPM"),
                                         QStringLiteral("Memória compartilhada=100 MB / 8.8 GB")}));
        QCOMPARE(uso->graphs().size(), 2);
        QCOMPARE(uso->graphs().at(1).toMap().value(QStringLiteral("label")).toString(), QStringLiteral("Temperatura"));
        // A rede: recebido e enviado, os picos, e cada gráfico até o seu pico (nunca menos de 64 KB/s).
        uso->setKind(UsageModel::Net);
        QCOMPARE(uso->title(), QStringLiteral("Rede"));
        QCOMPARE(valores(), (QStringList{QStringLiteral("Recebendo=–"), QStringLiteral("Enviando=–"), QStringLiteral("Pico recebendo (1 min)=–"),
                                         QStringLiteral("Pico enviando (1 min)=–")}));
        NetUsage rede;
        rede.down = {1000000.0f, 4500000.0f, 2000000.0f};
        rede.up = {100.0f, 5000.0f, 12000.0f};
        uso->setNet(rede);
        QCOMPARE(valores(), (QStringList{QStringLiteral("Recebendo=2.0MB/s"), QStringLiteral("Enviando=12KB/s"),
                                         QStringLiteral("Pico recebendo (1 min)=4.5MB/s"), QStringLiteral("Pico enviando (1 min)=12KB/s")}));
        QCOMPARE(uso->graphs().at(0).toMap().value(QStringLiteral("top")).toDouble(), double(4500000.0f * 1.15f));
        QCOMPARE(uso->graphs().at(1).toMap().value(QStringLiteral("top")).toDouble(), 64.0 * 1024);
    }

    // Mod 50395-50406 e 50495-50502: uma medida nova faz os gráficos andarem um passo em 0,45 s; sem painel aberto, não; a
    // rede anda com a medida dela.
    void osGraficosAndamUmPassoACadaMedida()
    {
        UsageSource fonte(m_raiz.path());
        Ilha ilha(arquivoNovo(), fonte, &m_agora);
        UsageModel *uso = ilha.uso();
        uso->setDetails(medida(10, 10));
        QCOMPARE(uso->shift(), 0.0);
        QSignalSpy pedidos(uso, &UsageModel::valuesChanged);
        uso->setPanelOpen(true);
        uso->setDetails(medida(10, 10)); // o mesmo valor na pílula: os quadros do gráfico vêm assim mesmo
        QCOMPARE(uso->shift(), 1.0);
        QVERIFY(!pedidos.isEmpty());
        m_agora += 0.225;
        QVERIFY(qAbs(uso->shift() - 0.5) < 1e-9);
        QVERIFY(uso->animating());
        m_agora += 0.3;
        QCOMPARE(uso->shift(), 0.0);
        // Na aba da rede, só a medida da rede os move.
        uso->setKind(UsageModel::Net);
        uso->setDetails(medida(30, 10));
        QCOMPARE(uso->shift(), 0.0);
        NetUsage rede;
        rede.down = {1.0f};
        rede.up = {1.0f};
        uso->setNet(rede);
        QCOMPARE(uso->shift(), 1.0);
        // Sem animações, saltam.
        uso->setAnimations(2, 100);
        QCOMPARE(uso->shift(), 0.0);
    }

    // Mod 50487 e 50820: o botão do painel da rede pede o monitor do sistema (no Windows, o Gerenciador de Tarefas); aqui
    // só o pedido, ninguém o abre.
    void oBotaoDaRedePedeOMonitorDoSistema()
    {
        UsageSource fonte(m_raiz.path());
        Ilha ilha(arquivoNovo(), fonte, &m_agora);
        QSignalSpy pedidos(ilha.uso(), &UsageModel::systemMonitorRequested);
        ilha.uso()->openSystemMonitor();
        QCOMPARE(pedidos.size(), 1);
    }

    // Mod 105700 e 101336-101342: o app em foco com lugar próprio ("a") mostra o grupo do uso, e sem nenhum dos três
    // escolhidos, mostra os três e a placa é medida; com algum escolhido, só os escolhidos; se o app escondeu o grupo
    // (grupo 9: a512) ou é outro, nada.
    void oAppEmFocoMostraOsTresSemNenhumEscolhido()
    {
        UsageSource fonte(m_raiz.path());
        Ilha ilha(arquivoNovo(), fonte, &m_agora);
        ilha.opcoes.setValue(QStringLiteral("appPlaces"), QStringLiteral("500\t0\ta0\tfirefox\n500\t0\ta512\tkate\n"));
        QVERIFY(!ilha.temItem("usage"));
        ilha.modelo.setForegroundApp(QStringLiteral("firefox"));
        QVERIFY(ilha.temItem("usage"));
        QCOMPARE(nomes(ilha.uso()->usages(), "name"), (QStringList{QStringLiteral("CPU"), QStringLiteral("RAM"), QStringLiteral("VRAM")}));
        QVERIFY(ilha.uso()->wantsUsage() && ilha.uso()->wantsGpu());
        ilha.liga("usageRam");
        QCOMPARE(nomes(ilha.uso()->usages(), "name"), (QStringList{QStringLiteral("RAM")}));
        QVERIFY(ilha.uso()->wantsUsage() && !ilha.uso()->wantsGpu());
        ilha.liga("usageRam", 0);
        ilha.modelo.setForegroundApp(QStringLiteral("kate"));
        QVERIFY(!ilha.temItem("usage"));
        QVERIFY(!ilha.uso()->wantsUsage());
        ilha.modelo.setForegroundApp(QStringLiteral("firefox"));
        QVERIFY(ilha.temItem("usage"));
        ilha.modelo.setForegroundApp(QStringLiteral("outro"));
        QVERIFY(!ilha.temItem("usage"));
    }

    // Decisão 0002: a memória de vídeo só se lê nas placas AMD; sem elas a opção esmaece com o motivo, e as outras três
    // seguem ligáveis.
    void aMemoriaDeVideoEsmaeceSemAPlacaAmd()
    {
        QTemporaryDir semPlaca;
        UsageSource sem(semPlaca.path());
        Ilha ilha(arquivoNovo(), sem, &m_agora);
        OptionsCatalog catalogo(&ilha.opcoes);
        bindUsageOptions(sem, catalogo);
        const QVariantMap vram = catalogo.state(QStringLiteral("pref:UsageVram"));
        QVERIFY(vram.value(QStringLiteral("dimmed")).toBool());
        QVERIFY(vram.value(QStringLiteral("reason")).toString().contains(QStringLiteral("AMD")));
        for (const char *id : {"pref:UsageCpu", "pref:UsageRam", "pref:NetSpeed"})
            QVERIFY2(!catalogo.state(QLatin1String(id)).value(QStringLiteral("dimmed")).toBool(), id);
        QTemporaryDir comPlaca;
        QVERIFY(QDir().mkpath(comPlaca.filePath(QStringLiteral("sys/class/drm/card0/device"))));
        QFile arquivo(comPlaca.filePath(QStringLiteral("sys/class/drm/card0/device/mem_info_vram_total")));
        QVERIFY(arquivo.open(QIODevice::WriteOnly));
        arquivo.write("8589934592\n");
        arquivo.close();
        UsageSource com(comPlaca.path());
        OptionsCatalog outro(&ilha.opcoes);
        bindUsageOptions(com, outro);
        QVERIFY(!outro.state(QStringLiteral("pref:UsageVram")).value(QStringLiteral("dimmed")).toBool());
    }
};

ILHA_TEST_MAIN(TesteUso)
#include "teste_uso.moc"
