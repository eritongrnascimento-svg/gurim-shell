// O efeito Desfoque do KWin carregado ou não (decisão 0006), por org.kde.KWin /Effects
// isEffectLoaded("blur"), contra um /Effects simulado no barramento privado. Só lê: o simulado
// anota as chamadas, e nenhuma delas liga, desliga ou configura um efeito.
#include "apoio/teste.h"
#include "fake_dbus_service.h"
#include "fontes/kwin_blur_effect.h"

#include <QSignalSpy>

namespace {
const QString kCaminho = QStringLiteral("/Effects");
const QString kInterface = QStringLiteral("org.kde.kwin.Effects");

// O KWin simulado: responde isEffectLoaded só para os efeitos da lista.
struct FakeKwinEffects : FakeDbusService {
    QStringList loaded;
    QStringList asked;
    explicit FakeKwinEffects(QStringList efeitos = {QStringLiteral("blur")})
        : FakeDbusService(QDBusConnection::sessionBus(), QStringLiteral("org.kde.KWin")), loaded(std::move(efeitos))
    {
        objects[kCaminho][kInterface] = {};
        methods[kInterface + QStringLiteral(".isEffectLoaded")] = [this](const QDBusMessage &m) {
            const QString name = m.arguments().value(0).toString();
            asked << name;
            return m.createReply(QVariant(loaded.contains(name)));
        };
    }
};
} // namespace

class TesteEfeitoDesfoqueDoKwin : public QObject {
    Q_OBJECT
private slots:
    void perguntaPeloEfeitoBlurEDizSeEstaCarregado()
    {
        FakeKwinEffects kwin;
        KwinBlurEffect efeito(QDBusConnection::sessionBus(), 60000);
        QTRY_VERIFY_WITH_TIMEOUT(efeito.loaded(), 3000);
        QCOMPARE(kwin.asked.first(), QStringLiteral("blur"));
        QVERIFY(kwin.unhandled.isEmpty());
    }

    void semOEfeitoOuSemOKWinNaoHaVidro()
    {
        {
            FakeKwinEffects kwin({QStringLiteral("zoom")});
            KwinBlurEffect efeito(QDBusConnection::sessionBus(), 60000);
            QTRY_VERIFY_WITH_TIMEOUT(!kwin.asked.isEmpty(), 3000);
            QTest::qWait(50);
            QVERIFY(!efeito.loaded());
        }
        // Sem nenhum KWin no barramento: a chamada falha e vale como descarregado.
        KwinBlurEffect sozinho(QDBusConnection::sessionBus(), 60000);
        QTest::qWait(100);
        QVERIFY(!sozinho.loaded());
    }

    // O /Effects não manda sinal de efeito carregado: a pergunta se repete, e o aviso sai quando muda.
    void percebeOEfeitoLigadoEDesligadoDepois()
    {
        FakeKwinEffects kwin({});
        KwinBlurEffect efeito(QDBusConnection::sessionBus(), 50);
        QTRY_VERIFY_WITH_TIMEOUT(!kwin.asked.isEmpty(), 3000);
        QVERIFY(!efeito.loaded());
        QSignalSpy mudou(&efeito, &BlurEffectSource::changed);
        kwin.loaded = {QStringLiteral("blur")};
        QTRY_VERIFY_WITH_TIMEOUT(efeito.loaded(), 3000);
        QCOMPARE(mudou.count(), 1);
        kwin.loaded = {};
        QTRY_VERIFY_WITH_TIMEOUT(!efeito.loaded(), 3000);
        QCOMPARE(mudou.count(), 2);
    }

    // Um KWin que chega depois (a sessão reinicia o compositor) é lido ao chegar.
    void oKWinQueChegaDepoisELido()
    {
        KwinBlurEffect efeito(QDBusConnection::sessionBus(), 60000);
        QTest::qWait(50);
        QVERIFY(!efeito.loaded());
        FakeKwinEffects kwin;
        QTRY_VERIFY_WITH_TIMEOUT(efeito.loaded(), 3000);
    }

    void aIlhaSoLeNuncaMudaOsEfeitosDoKWin()
    {
        FakeKwinEffects kwin;
        KwinBlurEffect efeito(QDBusConnection::sessionBus(), 50);
        QTRY_VERIFY_WITH_TIMEOUT(efeito.loaded(), 3000);
        QTest::qWait(150);
        for (const QString &chamada : std::as_const(kwin.calls))
            QVERIFY2(chamada.contains(QStringLiteral("isEffectLoaded")), qPrintable(chamada));
    }
};

ILHA_DBUS_TEST_MAIN(TesteEfeitoDesfoqueDoKwin)
#include "teste_efeito_desfoque_do_kwin.moc"
