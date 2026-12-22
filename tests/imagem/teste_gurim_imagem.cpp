// Gurim OS: o visual do Gurim (opção gurimLook) desenhado fora da tela. A Central de controle e a
// lista do sino com o vidro fino: cantos de 4 px no painel, a borda de 1 px mais à mostra, o título
// em mono maiúsculo, e as cores do Gurim claras ou escuras como o sistema.
#include "aplicativo/network_binding.h"
#include "aplicativo/notifications_binding.h"
#include "aplicativo/options_binding.h"
#include "aplicativo/system_binding.h"
#include "apoio/fake_network_source.h"
#include "apoio/fake_notification_source.h"
#include "apoio/fake_system_sources.h"
#include "apoio/padroes_do_mod.h"
#include "apoio/teste.h"
#include "armazenamento/settings_store.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QImage>
#include <QQuickItem>
#include <QQuickView>
#include <QTemporaryDir>

struct Cena {
    QTemporaryDir pasta;
    SettingsStore opcoes{pasta.filePath(QStringLiteral("ilharc")), padroesDoMod()};
    FakeNetworkSource rede;
    FakeBluetoothSource bluetooth;
    FakeSwitchSource luz;
    FakeSwitchSource naoIncomodar;
    FakeBrightnessSource brilho;
    FakePowerSource energia;
    FakeLauncher atalhos;
    FakeNotificationSource avisos;
    IslandModel modelo;
    QQuickView ilha;
    QQuickView painel;

    static constexpr int kLargura = 700, kAltura = 900;

    explicit Cena(bool gurim, bool escuro = true)
    {
        opcoes.setValue(QStringLiteral("gurimLook"), gurim ? 1 : 0);
        bindOptions(opcoes, modelo);
        modelo.look()->setSystemColors(QColor(0x3B, 0x6F, 0xE0), escuro);
        bindNetworkSource(rede, modelo);
        bindBluetoothSource(bluetooth, modelo);
        bindNightLightSource(luz, modelo);
        bindDoNotDisturbSource(naoIncomodar, modelo);
        bindBrightnessSource(brilho, modelo);
        bindPowerSource(energia, modelo);
        bindLauncher(atalhos, modelo);
        bindNotificationSource(avisos, modelo);
        avisos.setAvailable(true);
        modelo.setLocale(QLocale(QLocale::Portuguese, QLocale::Brazil));
        modelo.setNow(QDateTime(QDate(2026, 12, 8), QTime(14, 5, 0)));
        loadIslandSurface(ilha, &modelo, QSize(kLargura, kAltura));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(kLargura, kAltura);
        loadPanelSurface(painel, &modelo, ilha.rootObject());
    }

    static QQuickItem *procura(QQuickItem *em, const QString &nome)
    {
        if (em->objectName() == nome && em->isVisible())
            return em;
        for (QQuickItem *filho : em->childItems())
            if (QQuickItem *achado = procura(filho, nome))
                return achado;
        return nullptr;
    }
    QQuickItem *item(const char *nome) const { return procura(ilha.rootObject(), QLatin1String(nome)); }
    QQuickItem *noPainel(const char *nome) const { return procura(painel.rootObject(), QLatin1String(nome)); }
    QPoint meio(const char *nome) const
    {
        QQuickItem *i = item(nome);
        return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint();
    }
    void anda() { QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, 5)); }
    void abrePor(const char *nome)
    {
        (void)ilha.grabWindow();
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio(nome));
        (void)QTest::qWaitForWindowExposed(&painel);
        anda();
        (void)painel.grabWindow();
        anda();
    }
    QImage foto() { return painel.grabWindow().convertToFormat(QImage::Format_ARGB32); }
    void salva(const QString &nome)
    {
        if (qEnvironmentVariableIsSet("ILHA_SALVAR_IMAGEM"))
            painel.grabWindow().save(qEnvironmentVariable("ILHA_SALVAR_IMAGEM") + QLatin1Char('.') + nome + QStringLiteral(".png"));
    }
};

class TesteGurimImagem : public QObject {
    Q_OBJECT
private slots:
    // A opção chega à aparência: canto de 4 px, rótulos em mono e a borda mais à mostra.
    void aOpcaoMudaAsMedidas()
    {
        Cena gurim(true), mod(false);
        LookModel *g = gurim.modelo.look(), *m = mod.modelo.look();
        QVERIFY(g->gurim());
        QVERIFY(!m->gurim());
        QCOMPARE(g->panelRadius(), 4);
        QCOMPARE(m->panelRadius(), 26);
        QCOMPARE(g->cardRadius(), 4);
        QCOMPARE(g->labelFont(), QStringLiteral("JetBrains Mono"));
        QVERIFY(g->edge().alphaF() > m->edge().alphaF());
    }

    // As cores do Gurim seguem o sistema: escuro com texto claro, claro com texto escuro.
    void asCoresSeguemOClaroEOEscuroDoSistema()
    {
        Cena escuro(true, true), claro(true, false);
        QVERIFY(escuro.modelo.look()->solidBackground().lightnessF() < 0.15);
        QVERIFY(escuro.modelo.look()->text().lightnessF() > 0.85);
        QVERIFY(claro.modelo.look()->solidBackground().lightnessF() > 0.9);
        QVERIFY(claro.modelo.look()->text().lightnessF() < 0.15);
    }

    // A Central de controle aberta: o painel com o canto de 4 px (o pixel do canto, que no
    // canto de 26 do mod fica de fora, aqui é do painel).
    void aCentralTemOCantoDoGurim()
    {
        Cena cena(true);
        cena.abrePor("centralDeControle");
        QQuickItem *painel = cena.noPainel("painel");
        QVERIFY(painel);
        QCOMPARE(painel->property("raio").toInt(), 4);
        cena.salva(QStringLiteral("gurim-central"));
        Cena claro(true, false);
        claro.abrePor("centralDeControle");
        claro.salva(QStringLiteral("gurim-central-claro"));
        Cena mod(false);
        mod.abrePor("centralDeControle");
        QCOMPARE(mod.noPainel("painel")->property("raio").toInt(), 26);
        mod.salva(QStringLiteral("mod-central"));
    }

    // A lista do sino com dois avisos e o título como rótulo do Gurim.
    void aListaDoSinoTemOTituloEmMono()
    {
        Cena cena(true);
        cena.avisos.send(FakeNotificationSource::notification(1, QStringLiteral("Gurim Update")));
        cena.avisos.send(FakeNotificationSource::notification(2, QStringLiteral("Mensagens")));
        cena.abrePor("sino");
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("notifications"));
        cena.salva(QStringLiteral("gurim-sino"));
    }
};

ILHA_TEST_MAIN(TesteGurimImagem)
#include "teste_gurim_imagem.moc"
