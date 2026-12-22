// Os pendrives na ilha (mod: RemovableDrive, DriveJob e DrivesPanel, 59600-60238, e o ícone e o
// aviso, 101397, 105797, 110930 e 118261): o ícone na pílula só com algum conectado e com a
// opção, o painel com abrir e ejetar, os ejetados que ficam alguns segundos dizendo que podem ser
// removidos, e o aviso ao conectar, com o clique que abre o pendrive. Contra um UDisks2 simulado no
// barramento privado (ver ilhaRunSystemBusTest): nada de verdade é montado nem ejetado, e o que abre
// o pendrive no gerenciador de arquivos é só um registro.
#include "../adaptadores/fake_udisks.h"
#include "aplicativo/drives_binding.h"
#include "aplicativo/options_binding.h"
#include "apoio/teste_do_sistema.h"
#include "apoio/padroes_do_mod.h"
#include "modelo/island_model.h"

#include <QSignalSpy>
#include <QTemporaryDir>

class TestePendrives : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        UdisksDrives fonte{QDBusConnection::systemBus()};
        QList<QUrl> abertos;
        Ilha(const QString &arquivo, int icone = 1, int aviso = 1)
            : opcoes(arquivo, padroesDoMod())
        {
            opcoes.setValue(QStringLiteral("islandNetwork"), 0);
            opcoes.setValue(QStringLiteral("islandVolume"), 0);
            opcoes.setValue(QStringLiteral("islandUsbDrives"), icone);
            opcoes.setValue(QStringLiteral("islandUsbNotify"), aviso);
            bindOptions(opcoes, modelo);
            fonte.setRetryDelay(10);
            bindDrives(fonte, opcoes, modelo, true, [this](const QUrl &url) { abertos << url; });
        }
        bool temIcone() { return modelo.items().contains(QStringLiteral("drives")); }
        QVariantMap linha(int i = 0) { return modelo.drives()->rows().value(i).toMap(); }
    };
    QString arquivoNovo()
    {
        static int n = 0;
        return m_pasta.filePath(QStringLiteral("ilharc%1").arg(++n));
    }

private slots:
    // Mod 105797 e 101397: o ícone vem com o primeiro pendrive e sai com o último.
    void oIconeSoExisteComPendrives()
    {
        FakeUdisks udisks;
        Ilha ilha(arquivoNovo());
        QTRY_VERIFY(ilha.temIcone());
        QCOMPARE(ilha.modelo.drives()->count(), 1);
        udisks.sai(kVolume);
        QTRY_VERIFY(!ilha.temIcone());
        const QString novo = QStringLiteral("/org/freedesktop/UDisks2/block_devices/sdf1");
        udisks.usb(QStringLiteral("/org/freedesktop/UDisks2/drives/Outro"), novo, QStringLiteral("OUTRO"), 1000);
        udisks.chega(novo);
        QTRY_VERIFY(ilha.temIcone());
    }

    // Opção `islandUsbDrives`: desligada, sem ícone (e o aviso segue com a sua).
    void semAOpcaoNaoHaIconeMasHaAviso()
    {
        FakeUdisks udisks;
        Ilha ilha(arquivoNovo(), 0, 1);
        QTRY_COMPARE(ilha.modelo.drives()->count(), 1);
        QVERIFY(!ilha.temIcone());
        const QString novo = QStringLiteral("/org/freedesktop/UDisks2/block_devices/sdf1");
        udisks.usb(QStringLiteral("/org/freedesktop/UDisks2/drives/Outro"), novo, QStringLiteral("OUTRO"), 1000);
        udisks.chega(novo);
        QTRY_VERIFY(ilha.modelo.notifications()->bannerShown());
        QVERIFY(!ilha.temIcone());
        // Ligada a opção, o ícone aparece.
        ilha.opcoes.setValue(QStringLiteral("islandUsbDrives"), 1);
        QVERIFY(ilha.temIcone());
    }

    // Mod 111634: sem as duas opções, nada é listado.
    void semAsDuasOpcoesNadaESListado()
    {
        FakeUdisks udisks;
        Ilha ilha(arquivoNovo(), 0, 0);
        QTest::qWait(150);
        QCOMPARE(udisks.vezes(QStringLiteral("GetManagedObjects")), 0);
        QVERIFY(!ilha.fonte.watching());
        ilha.opcoes.setValue(QStringLiteral("islandUsbNotify"), 1);
        QTRY_COMPARE(ilha.modelo.drives()->count(), 1);
        ilha.opcoes.setValue(QStringLiteral("islandUsbNotify"), 0);
        QCOMPARE(ilha.modelo.drives()->count(), 0);
    }

    // Mod 118517: o clique abre a lista; cada pendrive com o nome (rótulo e dispositivo) e o espaço.
    void oPainelListaOsPendrives()
    {
        FakeUdisks udisks;
        Ilha ilha(arquivoNovo());
        QTRY_VERIFY(ilha.temIcone());
        ilha.modelo.clickItem(QStringLiteral("drives"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("drives"));
        QCOMPARE(ilha.modelo.drives()->rows().size(), 1);
        const QVariantMap linha = ilha.linha();
        QCOMPARE(linha.value(QStringLiteral("name")).toString(), QStringLiteral("FOTOS (sdb1)"));
        QVERIFY(linha.value(QStringLiteral("size")).toString().contains(QStringLiteral("GB")));
        QCOMPARE(linha.value(QStringLiteral("state")).toString(), QString());
        // Sem rótulo: "Unidade USB" (mod: DriveName, 59649).
        QCOMPARE(DrivesModel::name({QStringLiteral("k"), QString(), QStringLiteral("sdc1")}), QStringLiteral("Unidade USB (sdc1)"));
        // Não abre pelo mouse parado (não está no HoverPanel, 118050), mas pelo clique, sim.
        ilha.modelo.clickItem(QStringLiteral("drives"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QString());
    }

    // Mod 59983-59988: o pendrive ou "Abrir": a lista fecha e o gerenciador de arquivos abre onde ele está.
    void abrirFechaAListaEAbreOPendrive()
    {
        FakeUdisks udisks;
        Ilha ilha(arquivoNovo());
        QTRY_VERIFY(ilha.temIcone());
        ilha.modelo.clickItem(QStringLiteral("drives"), 10);
        ilha.modelo.drives()->open(ilha.linha().value(QStringLiteral("key")).toString());
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QTRY_COMPARE(ilha.abertos, (QList<QUrl>{QUrl::fromLocalFile(QStringLiteral("/run/media/teste/sdb1"))}));
        QCOMPARE(udisks.vezes(QStringLiteral("Filesystem.Mount")), 1);
    }

    // Mod 60012-60028 e 60122-60135: "Ejetando…", depois "Pode remover com segurança"; um de cada vez.
    void ejetarMostraOEstadoEUmDeCadaVez()
    {
        FakeUdisks udisks;
        udisks.setProperty(kVolume, kArquivos, QStringLiteral("MountPoints"), pontos(QStringLiteral("/run/media/teste/FOTOS")));
        Ilha ilha(arquivoNovo());
        QTRY_VERIFY(ilha.temIcone());
        ilha.modelo.clickItem(QStringLiteral("drives"), 10);
        const QString chave = ilha.linha().value(QStringLiteral("key")).toString();
        QSignalSpy pediu(ilha.modelo.drives(), &DrivesModel::ejectRequested);
        ilha.modelo.drives()->eject(chave);
        QCOMPARE(ilha.linha().value(QStringLiteral("state")).toString(), QStringLiteral("ejecting"));
        QCOMPARE(ilha.linha().value(QStringLiteral("stateText")).toString(), QStringLiteral("Ejetando…"));
        ilha.modelo.drives()->eject(chave);
        QCOMPARE(pediu.size(), 1);
        QTRY_COMPARE(ilha.linha().value(QStringLiteral("state")).toString(), QStringLiteral("removable"));
        QCOMPARE(ilha.linha().value(QStringLiteral("stateText")).toString(), QStringLiteral("Pode remover com segurança"));
        QCOMPARE(udisks.vezes(QStringLiteral("Drive.PowerOff")), 1);
        // O painel segue aberto.
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("drives"));
    }

    // Mod 60193: o que o sistema não solta fica "Em uso: feche o que está aberto nele".
    void emUsoDizOQueFazer()
    {
        FakeUdisks udisks;
        udisks.setProperty(kVolume, kArquivos, QStringLiteral("MountPoints"), pontos(QStringLiteral("/run/media/teste/FOTOS")));
        udisks.ocupado = 99;
        Ilha ilha(arquivoNovo());
        QTRY_VERIFY(ilha.temIcone());
        ilha.modelo.clickItem(QStringLiteral("drives"), 10);
        ilha.modelo.drives()->eject(ilha.linha().value(QStringLiteral("key")).toString());
        QTRY_COMPARE(ilha.linha().value(QStringLiteral("state")).toString(), QStringLiteral("inuse"));
        QCOMPARE(ilha.linha().value(QStringLiteral("stateText")).toString(), QStringLiteral("Em uso: feche o que está aberto nele"));
        QCOMPARE(udisks.vezes(QStringLiteral("Drive.PowerOff")), 0);
    }

    // Mod 59876-59953: o ejetado que sai fica 4 s dizendo que pode remover; a lista fecha depois do último.
    void oEjetadoQueSaiFicaEAListaFecha()
    {
        FakeUdisks udisks;
        udisks.setProperty(kVolume, kArquivos, QStringLiteral("MountPoints"), pontos(QStringLiteral("/run/media/teste/FOTOS")));
        Ilha ilha(arquivoNovo());
        QTRY_VERIFY(ilha.temIcone());
        ilha.modelo.clickItem(QStringLiteral("drives"), 10);
        ilha.modelo.drives()->eject(ilha.linha().value(QStringLiteral("key")).toString());
        QTRY_COMPARE(ilha.linha().value(QStringLiteral("state")).toString(), QStringLiteral("removable"));
        udisks.sai(kVolume);
        QTRY_COMPARE(ilha.modelo.drives()->count(), 0);
        // O ícone fica enquanto a lista está aberta (mod 101401), com a linha do ejetado.
        QVERIFY(ilha.temIcone());
        QCOMPARE(ilha.modelo.drives()->rows().size(), 1);
        QVERIFY(ilha.linha().value(QStringLiteral("gone")).toBool());
        QCOMPARE(ilha.linha().value(QStringLiteral("stateText")).toString(), QStringLiteral("Pode remover com segurança"));
        ilha.modelo.advanceTime(3.9);
        QCOMPARE(ilha.modelo.drives()->rows().size(), 1);
        ilha.modelo.advanceTime(0.2);
        QCOMPARE(ilha.modelo.drives()->rows().size(), 0);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QVERIFY(!ilha.temIcone());
    }

    // Com outro ainda conectado, a lista não fecha quando o ejetado sai da vista.
    void comOutroConectadoAListaFica()
    {
        FakeUdisks udisks;
        const QString outro = QStringLiteral("/org/freedesktop/UDisks2/block_devices/sdf1");
        udisks.usb(QStringLiteral("/org/freedesktop/UDisks2/drives/Outro"), outro, QStringLiteral("OUTRO"), 1000);
        udisks.setProperty(kVolume, kArquivos, QStringLiteral("MountPoints"), pontos(QStringLiteral("/run/media/teste/FOTOS")));
        Ilha ilha(arquivoNovo());
        QTRY_COMPARE(ilha.modelo.drives()->count(), 2);
        ilha.modelo.clickItem(QStringLiteral("drives"), 10);
        ilha.modelo.drives()->eject(kVolume);
        QTRY_COMPARE(ilha.modelo.drives()->rows().value(0).toMap().value(QStringLiteral("state")).toString(), QStringLiteral("removable"));
        udisks.sai(kVolume);
        QTRY_COMPARE(ilha.modelo.drives()->count(), 1);
        QCOMPARE(ilha.modelo.drives()->rows().size(), 2);
        ilha.modelo.advanceTime(4.1);
        QCOMPARE(ilha.modelo.drives()->rows().size(), 1);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("drives"));
    }

    // Mod 59676-59695 e 118261: o aviso "Pendrive conectado" com o nome; o clique abre o pendrive.
    void oAvisoAoConectarEOCliqueAbre()
    {
        FakeUdisks udisks;
        Ilha ilha(arquivoNovo());
        QTRY_VERIFY(ilha.temIcone());
        // Os que já estavam não avisam (mod: ListDrives(0)).
        QVERIFY(!ilha.modelo.notifications()->bannerShown());
        const QString novo = QStringLiteral("/org/freedesktop/UDisks2/block_devices/sdf1");
        udisks.usb(QStringLiteral("/org/freedesktop/UDisks2/drives/Outro"), novo, QStringLiteral("OUTRO"), 1000);
        udisks.chega(novo);
        QTRY_VERIFY(ilha.modelo.notifications()->bannerShown());
        const QVariantMap aviso = ilha.modelo.notifications()->banner();
        QCOMPARE(aviso.value(QStringLiteral("summary")).toString(), QStringLiteral("Pendrive conectado"));
        QCOMPARE(aviso.value(QStringLiteral("body")).toString(), QStringLiteral("OUTRO (sdf1)"));
        QCOMPARE(aviso.value(QStringLiteral("glyph")).toString(), QStringLiteral("drives"));
        ilha.modelo.notifications()->clickBanner();
        QTRY_COMPARE(ilha.abertos, (QList<QUrl>{QUrl::fromLocalFile(QStringLiteral("/run/media/teste/sdf1"))}));
        QVERIFY(!ilha.modelo.notifications()->bannerShown());
    }

    // `islandUsbNotify` desligada: o pendrive entra na lista, sem aviso.
    void semAOpcaoDoAvisoNaoAvisa()
    {
        FakeUdisks udisks;
        Ilha ilha(arquivoNovo(), 1, 0);
        QTRY_VERIFY(ilha.temIcone());
        const QString novo = QStringLiteral("/org/freedesktop/UDisks2/block_devices/sdf1");
        udisks.usb(QStringLiteral("/org/freedesktop/UDisks2/drives/Outro"), novo, QStringLiteral("OUTRO"), 1000);
        udisks.chega(novo);
        QTRY_COMPARE(ilha.modelo.drives()->count(), 2);
        QVERIFY(!ilha.modelo.notifications()->bannerShown());
    }

    // Mod 40524 e 73781: "Pendrives" como botão da Central abre a lista, mesmo sem o ícone.
    void aCentralAbreALista()
    {
        FakeUdisks udisks;
        Ilha ilha(arquivoNovo(), 0, 0);
        ilha.modelo.openFromControlCenter(QStringLiteral("drives"));
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("drives"));
        QCOMPARE(ilha.modelo.drives()->rows().size(), 0);
    }

    // Decisão 0002: sem o UDisks2, as duas opções esmaecem com o motivo.
    void semOUdisks2AsOpcoesEsmaecem()
    {
        Ilha ilha(arquivoNovo());
        OptionsCatalog catalogo(&ilha.opcoes);
        bindDrivesOptions(ilha.fonte, catalogo);
        QTest::qWait(200);
        for (const char *id : {"pref:UsbDrives", "pref:UsbNotify"}) {
            const QVariantMap estado = catalogo.state(QLatin1String(id));
            QVERIFY2(estado.value(QStringLiteral("dimmed")).toBool(), id);
            QCOMPARE(estado.value(QStringLiteral("reason")).toString(), QStringLiteral("O UDisks2 não está rodando"));
        }
        FakeUdisks udisks;
        QTRY_VERIFY(!catalogo.state(QStringLiteral("pref:UsbDrives")).value(QStringLiteral("dimmed")).toBool());
        QVERIFY(!catalogo.state(QStringLiteral("pref:UsbNotify")).value(QStringLiteral("dimmed")).toBool());
    }
};

ILHA_SYSTEM_DBUS_TEST_MAIN(TestePendrives)
#include "teste_pendrives.moc"
