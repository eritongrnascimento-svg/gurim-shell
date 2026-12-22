// Os pendrives pelo UDisks2 (mod: DrivesThreadProc e EjectThreadProc, 59655 e 59781) contra um
// UDisks2 simulado no barramento privado, que faz as vezes do barramento do sistema (ver
// ilhaRunSystemBusTest). Nada de verdade é montado, desmontado nem ejetado: o simulado só anota
// as chamadas.
#include "apoio/teste_do_sistema.h"
#include "fake_udisks.h"
#include "fontes/udisks_drives.h"

#include <QDBusObjectPath>
#include <QRegularExpression>
#include <QSignalSpy>

namespace {
bool espera(const std::function<bool()> &pronta)
{
    return QTest::qWaitFor(pronta, 3000);
}
} // namespace

class TestePendrivesDoUdisks2 : public QObject {
    Q_OBJECT
private slots:
    // Mod 59669: só os removíveis, ou os USB; o disco do sistema e o loop ficam fora.
    void listaOsPendrivesENaoOsDiscosDoSistema()
    {
        FakeUdisks udisks;
        UdisksDrives fonte(QDBusConnection::systemBus());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QVERIFY2(espera([&] { return !fonte.drives().isEmpty(); }), qPrintable(udisks.unhandled.join(u'\n')));
        QCOMPARE(fonte.drives().size(), 1);
        const DriveInfo d = fonte.drives().first();
        QCOMPARE(d.key, kVolume);
        QCOMPARE(d.label, QStringLiteral("FOTOS"));
        QCOMPARE(d.device, QStringLiteral("sdb1"));
        QCOMPARE(d.size, 16000000000ull);
        QVERIFY(!d.mounted);
    }

    // Um disco externo USB (fixo para o Windows, 59669) e um volume escondido (HintIgnore).
    void umDiscoUsbFixoEntraEUmVolumeEscondidoNao()
    {
        FakeUdisks udisks;
        udisks.usb(QStringLiteral("/org/freedesktop/UDisks2/drives/Externo"), QStringLiteral("/org/freedesktop/UDisks2/block_devices/sdc1"),
                   QString(), 1000000000000ull);
        udisks.objects[QStringLiteral("/org/freedesktop/UDisks2/drives/Externo")][kDisco][QStringLiteral("Removable")] = false;
        udisks.usb(QStringLiteral("/org/freedesktop/UDisks2/drives/Oculto"), QStringLiteral("/org/freedesktop/UDisks2/block_devices/sdd1"),
                   QStringLiteral("X"), 1);
        udisks.objects[QStringLiteral("/org/freedesktop/UDisks2/block_devices/sdd1")][kBloco][QStringLiteral("HintIgnore")] = true;
        UdisksDrives fonte(QDBusConnection::systemBus());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QVERIFY(espera([&] { return fonte.drives().size() == 2; }));
        QCOMPARE(fonte.drives().at(0).device, QStringLiteral("sdb1"));
        QCOMPARE(fonte.drives().at(1).device, QStringLiteral("sdc1"));
    }

    // Mod 111633: a primeira lista não avisa; o que chega depois, sim, uma vez; e o que sai some.
    void quemChegaAvisaEQuemSaiSome()
    {
        FakeUdisks udisks;
        UdisksDrives fonte(QDBusConnection::systemBus());
        QObject cliente;
        QSignalSpy chegou(&fonte, &UdisksDrives::arrived);
        fonte.setWanted(&cliente, true);
        QVERIFY(espera([&] { return fonte.drives().size() == 1; }));
        QCOMPARE(chegou.size(), 0);
        const QString volume = QStringLiteral("/org/freedesktop/UDisks2/block_devices/sde1");
        udisks.usb(QStringLiteral("/org/freedesktop/UDisks2/drives/Novo"), volume, QStringLiteral("NOVO"), 8000000000ull);
        udisks.chega(volume);
        QVERIFY(espera([&] { return fonte.drives().size() == 2; }));
        QCOMPARE(chegou.size(), 1);
        QCOMPARE(chegou.first().first().value<DriveInfo>().label, QStringLiteral("NOVO"));
        // Outra mudança qualquer não o anuncia de novo.
        udisks.setProperty(volume, kArquivos, QStringLiteral("MountPoints"), pontos(QStringLiteral("/run/media/x")));
        QVERIFY(espera([&] { return fonte.drives().last().mounted; }));
        QCOMPARE(chegou.size(), 1);
        udisks.sai(volume);
        QVERIFY(espera([&] { return fonte.drives().size() == 1; }));
        QCOMPARE(chegou.size(), 1);
    }

    // Mod 111634-111640: sem ninguém querendo, a lista esvazia e a próxima começa sem avisos.
    void semNinguemQuerendoEsvaziaENaoPergunta()
    {
        FakeUdisks udisks;
        UdisksDrives fonte(QDBusConnection::systemBus());
        QSignalSpy chegou(&fonte, &UdisksDrives::arrived);
        QTest::qWait(100);
        QCOMPARE(udisks.vezes(QStringLiteral("GetManagedObjects")), 0);
        {
            QObject cliente;
            fonte.setWanted(&cliente, true);
            QVERIFY(espera([&] { return fonte.drives().size() == 1; }));
            fonte.setWanted(&cliente, false);
            QVERIFY(fonte.drives().isEmpty());
            fonte.setWanted(&cliente, true);
            QVERIFY(espera([&] { return fonte.drives().size() == 1; }));
        }
        QCOMPARE(chegou.size(), 0);
    }

    // Mod 59984: a letra abre; aqui o volume montado abre onde está, e o desmontado é montado antes.
    void abrirMontaOQueNaoEstaMontado()
    {
        FakeUdisks udisks;
        UdisksDrives fonte(QDBusConnection::systemBus());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QVERIFY(espera([&] { return fonte.drives().size() == 1; }));
        QString caminho;
        fonte.open(kVolume, [&](const QString &p) { caminho = p; });
        QVERIFY(espera([&] { return !caminho.isEmpty(); }));
        QCOMPARE(caminho, QStringLiteral("/run/media/teste/sdb1"));
        QCOMPARE(udisks.vezes(QStringLiteral("Filesystem.Mount")), 1);
        // Já montado: abre onde está, sem montar de novo.
        QVERIFY(espera([&] { return fonte.drives().first().mounted; }));
        QString denovo;
        fonte.open(kVolume, [&](const QString &p) { denovo = p; });
        QVERIFY(espera([&] { return !denovo.isEmpty(); }));
        QCOMPARE(denovo, caminho);
        QCOMPARE(udisks.vezes(QStringLiteral("Filesystem.Mount")), 1);
        // Um que não existe: sem caminho.
        bool veio = false;
        QString nenhum = QStringLiteral("x");
        fonte.open(QStringLiteral("/nao/existe"), [&](const QString &p) { nenhum = p; veio = true; });
        QVERIFY(veio);
        QVERIFY(nenhum.isEmpty());
    }

    // Mod 59820-59862: desmonta o que está montado e desliga o dispositivo.
    void ejetarDesmontaEDesliga()
    {
        FakeUdisks udisks;
        udisks.setProperty(kVolume, kArquivos, QStringLiteral("MountPoints"), pontos(QStringLiteral("/run/media/teste/FOTOS")));
        UdisksDrives fonte(QDBusConnection::systemBus());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QVERIFY(espera([&] { return !fonte.drives().isEmpty() && fonte.drives().first().mounted; }));
        int resultado = -1;
        fonte.eject(kVolume, [&](bool pode) { resultado = pode; });
        QVERIFY(espera([&] { return resultado >= 0; }));
        QCOMPARE(resultado, 1);
        const QStringList chamadas = udisks.calls.filter(QRegularExpression(QStringLiteral("Unmount|Eject|PowerOff")));
        QCOMPARE(chamadas, (QStringList{kVolume + QStringLiteral(" org.freedesktop.UDisks2.Filesystem.Unmount"),
                                        kPendrive + QStringLiteral(" org.freedesktop.UDisks2.Drive.Eject"),
                                        kPendrive + QStringLiteral(" org.freedesktop.UDisks2.Drive.PowerOff")}));
    }

    // Mod 59846-59862: o sistema nega por um instante; uma recusa só não basta, 3 sim.
    void umaRecusaPassaETresNao()
    {
        FakeUdisks udisks;
        udisks.setProperty(kVolume, kArquivos, QStringLiteral("MountPoints"), pontos(QStringLiteral("/run/media/teste/FOTOS")));
        UdisksDrives fonte(QDBusConnection::systemBus());
        fonte.setRetryDelay(10);
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QVERIFY(espera([&] { return !fonte.drives().isEmpty() && fonte.drives().first().mounted; }));
        udisks.ocupado = 1;
        int resultado = -1;
        fonte.eject(kVolume, [&](bool pode) { resultado = pode; });
        QVERIFY(espera([&] { return resultado >= 0; }));
        QCOMPARE(resultado, 1);
        QCOMPARE(udisks.vezes(QStringLiteral("Filesystem.Unmount")), 2);

        // Em uso o tempo todo: 3 tentativas e "em uso", sem desligar nada.
        udisks.setProperty(kVolume, kArquivos, QStringLiteral("MountPoints"), pontos(QStringLiteral("/run/media/teste/FOTOS")));
        QVERIFY(espera([&] { return fonte.drives().first().mounted; }));
        udisks.calls.clear();
        udisks.ocupado = 99;
        resultado = -1;
        fonte.eject(kVolume, [&](bool pode) { resultado = pode; });
        QVERIFY(espera([&] { return resultado >= 0; }));
        QCOMPARE(resultado, 0);
        QCOMPARE(udisks.vezes(QStringLiteral("Filesystem.Unmount")), 3);
        QCOMPARE(udisks.vezes(QStringLiteral("Drive.Eject")), 0);
        QCOMPARE(udisks.vezes(QStringLiteral("Drive.PowerOff")), 0);
    }

    // Decisão 0002: sem o UDisks2 no barramento, a fonte diz que não está disponível.
    void semOUdisks2NaoEstaDisponivel()
    {
        UdisksDrives sem(QDBusConnection::systemBus());
        QTest::qWait(200);
        QVERIFY(!sem.available());
        QObject cliente;
        sem.setWanted(&cliente, true);
        QTest::qWait(100);
        QVERIFY(sem.drives().isEmpty());
        FakeUdisks udisks;
        QVERIFY(espera([&] { return sem.available(); }));
        QVERIFY(espera([&] { return sem.drives().size() == 1; }));
    }
};

ILHA_SYSTEM_DBUS_TEST_MAIN(TestePendrivesDoUdisks2)
#include "teste_pendrives_do_udisks2.moc"
