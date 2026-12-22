// A fonte de cores do sistema contra um portal de configurações simulado em barramento privado.
#include "apoio/teste.h"
#include "fake_portal_settings.h"
#include "fontes/system_colors_source.h"

#include <QSignalSpy>

class TesteCoresDoSistema : public QObject {
    Q_OBJECT
private slots:
    void leACorDeDestaqueEOModoEscuroAoIniciar()
    {
        // #3DAEE9, o azul do Breeze; 1 = escuro.
        FakePortalSettings portal(QDBusConnection::sessionBus(), 1, {61 / 255.0, 174 / 255.0, 233 / 255.0});
        PortalSystemColors fonte(QDBusConnection::sessionBus());
        QVERIFY(!fonte.available()); // ainda não respondeu
        QSignalSpy mudou(&fonte, &SystemColorsSource::changed);
        QVERIFY(mudou.wait(5000));
        QVERIFY(fonte.available());
        QCOMPARE(fonte.accentColor().rgb(), qRgb(0x3D, 0xAE, 0xE9));
        QVERIFY(fonte.darkMode());
    }

    void leOModoClaro()
    {
        FakePortalSettings portal(QDBusConnection::sessionBus(), 2, {1, 0, 0});
        PortalSystemColors fonte(QDBusConnection::sessionBus());
        QSignalSpy mudou(&fonte, &SystemColorsSource::changed);
        QVERIFY(mudou.wait(5000));
        QVERIFY(!fonte.darkMode());
        QCOMPARE(fonte.accentColor().rgb(), qRgb(255, 0, 0));
    }

    void acompanhaAsMudancas()
    {
        FakePortalSettings portal(QDBusConnection::sessionBus(), 1, {1, 0, 0});
        PortalSystemColors fonte(QDBusConnection::sessionBus());
        QSignalSpy mudou(&fonte, &SystemColorsSource::changed);
        QVERIFY(mudou.wait(5000));

        portal.set(QStringLiteral("accent-color"), QVariant::fromValue(PortalColor{0, 1, 0}));
        QVERIFY(mudou.wait(5000));
        QCOMPARE(fonte.accentColor().rgb(), qRgb(0, 255, 0));

        portal.set(QStringLiteral("color-scheme"), 2u);
        QVERIFY(mudou.wait(5000));
        QVERIFY(!fonte.darkMode());

        // Outra chave do mesmo espaço não é mudança de cor.
        portal.set(QStringLiteral("contrast"), 1u);
        QVERIFY(!mudou.wait(300));
    }

    void corDeDestaqueForaDaFaixaENenhuma()
    {
        FakePortalSettings portal(QDBusConnection::sessionBus(), 0, {-1, -1, -1});
        PortalSystemColors fonte(QDBusConnection::sessionBus());
        QSignalSpy mudou(&fonte, &SystemColorsSource::changed);
        QVERIFY(mudou.wait(5000));
        QVERIFY(fonte.available());
        QVERIFY(!fonte.accentColor().isValid());
        QVERIFY(fonte.darkMode()); // sem preferência: escuro, o padrão da ilha
    }

    // A Ilha inicia com a sessão e pode chegar antes do portal.
    void lePortalQueSobeDepois()
    {
        PortalSystemColors fonte(QDBusConnection::sessionBus());
        QSignalSpy mudou(&fonte, &SystemColorsSource::changed);
        QVERIFY(!mudou.wait(300));
        QVERIFY(!fonte.available());
        FakePortalSettings portal(QDBusConnection::sessionBus(), 2, {0, 0, 1});
        QVERIFY(mudou.wait(5000));
        QVERIFY(fonte.available());
        QCOMPARE(fonte.accentColor().rgb(), qRgb(0, 0, 255));
        QVERIFY(!fonte.darkMode());
    }

    void semPortalFicaIndisponivel()
    {
        PortalSystemColors fonte(QDBusConnection::sessionBus());
        QSignalSpy mudou(&fonte, &SystemColorsSource::changed);
        QVERIFY(!mudou.wait(500));
        QVERIFY(!fonte.available());
        QVERIFY(!fonte.accentColor().isValid());
    }
};

ILHA_DBUS_TEST_MAIN(TesteCoresDoSistema)
#include "teste_cores_do_sistema.moc"
