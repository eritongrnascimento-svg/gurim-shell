// Os apps usando a localização (mod: AppsUsing, 58833, ConsentInUse, 58814, o registro de apps do Windows)
// pelo GeoClue2, contra um org.freedesktop.GeoClue2 simulado no barramento privado, que faz as vezes do
// barramento do sistema (ver ilhaRunSystemBusTest). Nenhuma posição existe e o GeoClue2 do usuário nunca é chamado.
#include "apoio/teste_do_sistema.h"
#include "fake_geoclue.h"
#include "fontes/location_privacy.h"

#include <QSignalSpy>

class TestePrivacidadeDaLocalizacao : public QObject {
    Q_OBJECT
private slots:
    // Decisão 0002: sem o GeoClue2 instalado, a localização fica sem observar e diz por quê (e a ilha nem chega a
    // ativá-lo: só pergunta pelo nome).
    void semOGeoclueDizOMotivo()
    {
        LocationPrivacy fonte(QDBusConnection::systemBus());
        QTRY_VERIFY(!fonte.available());
        QVERIFY(!fonte.unavailable().isEmpty());
        QObject ilha;
        fonte.setWanted(&ilha, true);
        QTest::qWait(100);
        QVERIFY(fonte.apps().isEmpty());
        QVERIFY(!fonte.available());
    }

    // Mod 58833-58891: os apps com o uso ativo; um cliente que só existe (não ativo) não conta.
    void listaOsAppsAtivosQuandoOManagerDizQueEstaEmUso()
    {
        FakeGeoClue geoclue;
        geoclue.cliente(1, QStringLiteral("org.exemplo.mapas"), true);
        geoclue.cliente(2, QStringLiteral("clima"), false);
        geoclue.cliente(3, QStringLiteral("navegador"), true);
        geoclue.emUso(true);
        LocationPrivacy fonte(QDBusConnection::systemBus());
        QTRY_VERIFY(fonte.available());
        QVERIFY(fonte.apps().isEmpty()); // ninguém quer ainda: não leu
        QObject ilha;
        fonte.setWanted(&ilha, true);
        QTRY_COMPARE(fonte.apps().size(), 2);
        // Sem o .desktop, o nome é o id.
        QVERIFY(fonte.apps().contains(QStringLiteral("org.exemplo.mapas")));
        QVERIFY(fonte.apps().contains(QStringLiteral("navegador")));
        // Só lê: nenhum cliente é pedido nem apagado.
        for (const QString &chamada : std::as_const(geoclue.calls))
            QVERIFY2(!chamada.contains(QLatin1String("GetClient")) && !chamada.contains(QLatin1String("CreateClient")), qPrintable(chamada));
    }

    // Em uso, o app começa e para: segue os avisos de propriedade do Manager e dos clientes.
    void seguiOQueComecaEAcaba()
    {
        FakeGeoClue geoclue;
        geoclue.cliente(1, QStringLiteral("mapas"), false);
        LocationPrivacy fonte(QDBusConnection::systemBus());
        QObject ilha;
        fonte.setWanted(&ilha, true);
        QTRY_VERIFY(fonte.available());
        QVERIFY(fonte.apps().isEmpty());

        geoclue.ativa(1, true);
        geoclue.emUso(true);
        QTRY_COMPARE(fonte.apps(), QStringList{QStringLiteral("mapas")});

        geoclue.ativa(1, false);
        geoclue.emUso(false);
        QTRY_VERIFY(fonte.apps().isEmpty());

        // O último que quer sai: esvazia.
        geoclue.ativa(1, true);
        geoclue.emUso(true);
        QTRY_COMPARE(fonte.apps().size(), 1);
        fonte.setWanted(&ilha, false);
        QVERIFY(fonte.apps().isEmpty());
    }

    // Em uso, mas sem clientes que se possa ler: a localização acende sem saber qual app.
    void emUsoPorQuemNaoSeSabe()
    {
        FakeGeoClue geoclue;
        geoclue.emUso(true);
        LocationPrivacy fonte(QDBusConnection::systemBus());
        QObject ilha;
        fonte.setWanted(&ilha, true);
        QTRY_COMPARE(fonte.apps().size(), 1);
        QVERIFY(!fonte.apps().first().isEmpty());
    }

    // O serviço que sai do barramento deixa de estar disponível (ninguém o instalou).
    void oServicoQueSaiDeixaDeEstarDisponivel()
    {
        LocationPrivacy fonte(QDBusConnection::systemBus());
        {
            FakeGeoClue geoclue;
            QTRY_VERIFY(fonte.available());
        }
        QTRY_VERIFY(!fonte.available());
    }
};

ILHA_SYSTEM_DBUS_TEST_MAIN(TestePrivacidadeDaLocalizacao)
#include "teste_privacidade_da_localizacao.moc"
