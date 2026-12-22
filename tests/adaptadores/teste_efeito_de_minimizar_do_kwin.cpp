// A Lâmpada Mágica do KWin como efeito de minimizar (issue 09 da dock), contra um /Effects simulado
// no barramento privado e um kwinrc temporário: nenhum efeito da sessão de verdade é trocado.
#include "apoio/teste.h"
#include "fake_dbus_service.h"
#include "fontes/kwin_minimize_effect.h"

#include <KConfig>
#include <KConfigGroup>

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

namespace {
const QString kCaminho = QStringLiteral("/Effects");
const QString kInterface = QStringLiteral("org.kde.kwin.Effects");

// O KWin simulado: conhece os efeitos de `known`, tem carregados os de `loaded`, e anota os pedidos.
struct FakeKwinEffects : FakeDbusService {
    QStringList known{QStringLiteral("magiclamp"), QStringLiteral("squash")};
    QStringList loaded{QStringLiteral("squash")};
    QStringList pedidos; // "loadEffect magiclamp", na ordem
    FakeKwinEffects()
        : FakeDbusService(QDBusConnection::sessionBus(), QStringLiteral("org.kde.KWin"))
    {
        objects[kCaminho][kInterface] = {};
        methods[kInterface + QStringLiteral(".isEffectSupported")] = [this](const QDBusMessage &m) {
            return m.createReply(QVariant(known.contains(m.arguments().value(0).toString())));
        };
        methods[kInterface + QStringLiteral(".isEffectLoaded")] = [this](const QDBusMessage &m) {
            return m.createReply(QVariant(loaded.contains(m.arguments().value(0).toString())));
        };
        methods[kInterface + QStringLiteral(".loadEffect")] = [this](const QDBusMessage &m) {
            const QString nome = m.arguments().value(0).toString();
            pedidos << QStringLiteral("loadEffect ") + nome;
            if (!loaded.contains(nome))
                loaded << nome;
            return m.createReply(QVariant(true));
        };
        methods[kInterface + QStringLiteral(".unloadEffect")] = [this](const QDBusMessage &m) {
            const QString nome = m.arguments().value(0).toString();
            pedidos << QStringLiteral("unloadEffect ") + nome;
            loaded.removeAll(nome);
            return m.createReply();
        };
    }
};

struct Cena {
    QTemporaryDir pasta;
    KwinMinimizeEffect::Files arquivos{pasta.filePath("kwinrc"), pasta.filePath("ilha/efeito-de-minimizar")};
    void grava(const QString &chave, const QString &valor)
    {
        KConfig config(arquivos.kwinrc, KConfig::SimpleConfig);
        config.group(QStringLiteral("Plugins")).writeEntry(chave, valor);
        config.sync();
    }
    // O valor guardado no kwinrc, ou "(sem)" quando a chave não existe.
    QString le(const QString &chave) const
    {
        KConfig config(arquivos.kwinrc, KConfig::SimpleConfig);
        const KConfigGroup plugins = config.group(QStringLiteral("Plugins"));
        return plugins.hasKey(chave) ? plugins.readEntry(chave, QString()) : QStringLiteral("(sem)");
    }
};
} // namespace

class TesteEfeitoDeMinimizarDoKwin : public QObject {
    Q_OBJECT
private slots:
    void ligarGuardaOQueEstavaTrocaOEfeitoEDesligarDevolve()
    {
        FakeKwinEffects kwin;
        Cena c;
        c.grava(QStringLiteral("blurEnabled"), QStringLiteral("true")); // o resto do kwinrc não muda
        KwinMinimizeEffect efeito(QDBusConnection::sessionBus(), c.arquivos, 60000);
        QTRY_VERIFY_WITH_TIMEOUT(efeito.available(), 3000);
        QVERIFY(!efeito.applied());
        efeito.setMagicLamp(true);
        QTRY_VERIFY_WITH_TIMEOUT(kwin.pedidos.size() == 2, 3000);
        QCOMPARE(kwin.pedidos, (QStringList{QStringLiteral("unloadEffect squash"), QStringLiteral("loadEffect magiclamp")}));
        QVERIFY(efeito.applied());
        QCOMPARE(c.le(QStringLiteral("magiclampEnabled")), QStringLiteral("true"));
        QCOMPARE(c.le(QStringLiteral("squashEnabled")), QStringLiteral("false"));
        QCOMPARE(c.le(QStringLiteral("blurEnabled")), QStringLiteral("true"));
        // Desligar: as chaves que não existiam somem de novo, e os efeitos voltam ao que eram.
        kwin.pedidos.clear();
        efeito.setMagicLamp(false);
        QTRY_VERIFY_WITH_TIMEOUT(kwin.pedidos.size() == 2, 3000);
        QCOMPARE(kwin.pedidos, (QStringList{QStringLiteral("unloadEffect magiclamp"), QStringLiteral("loadEffect squash")}));
        QVERIFY(!efeito.applied());
        QCOMPARE(c.le(QStringLiteral("magiclampEnabled")), QStringLiteral("(sem)"));
        QCOMPARE(c.le(QStringLiteral("squashEnabled")), QStringLiteral("(sem)"));
        QCOMPARE(c.le(QStringLiteral("blurEnabled")), QStringLiteral("true"));
        QVERIFY(kwin.unhandled.isEmpty());
    }

    void quemJaUsavaALampadaContinuaComElaDepois()
    {
        FakeKwinEffects kwin;
        kwin.loaded = {QStringLiteral("magiclamp")};
        Cena c;
        c.grava(QStringLiteral("magiclampEnabled"), QStringLiteral("true"));
        c.grava(QStringLiteral("squashEnabled"), QStringLiteral("false"));
        KwinMinimizeEffect efeito(QDBusConnection::sessionBus(), c.arquivos, 60000);
        QTRY_VERIFY_WITH_TIMEOUT(efeito.available(), 3000);
        efeito.setMagicLamp(true);
        QTRY_VERIFY_WITH_TIMEOUT(efeito.applied(), 3000);
        efeito.setMagicLamp(false);
        QTRY_VERIFY_WITH_TIMEOUT(!efeito.applied(), 3000);
        QTest::qWait(50);
        QVERIFY(kwin.loaded.contains(QStringLiteral("magiclamp")));
        QVERIFY(!kwin.pedidos.contains(QStringLiteral("unloadEffect magiclamp")));
        QVERIFY(!kwin.pedidos.contains(QStringLiteral("loadEffect squash")));
        QCOMPARE(c.le(QStringLiteral("magiclampEnabled")), QStringLiteral("true"));
        QCOMPARE(c.le(QStringLiteral("squashEnabled")), QStringLiteral("false"));
    }

    void oQueOUsuarioMudouDepoisFicaComEle()
    {
        FakeKwinEffects kwin;
        Cena c;
        KwinMinimizeEffect efeito(QDBusConnection::sessionBus(), c.arquivos, 60000);
        QTRY_VERIFY_WITH_TIMEOUT(efeito.available(), 3000);
        efeito.setMagicLamp(true);
        QTRY_VERIFY_WITH_TIMEOUT(efeito.applied(), 3000);
        QTRY_VERIFY_WITH_TIMEOUT(kwin.pedidos.size() == 2, 3000);
        // Nas Configurações do Sistema o usuário desligou a lâmpada: a Ilha não a religa nem mexe nela.
        c.grava(QStringLiteral("magiclampEnabled"), QStringLiteral("false"));
        kwin.loaded.removeAll(QStringLiteral("magiclamp"));
        kwin.pedidos.clear();
        efeito.setMagicLamp(false);
        QTRY_VERIFY_WITH_TIMEOUT(!efeito.applied(), 3000);
        QTRY_VERIFY_WITH_TIMEOUT(kwin.pedidos.size() == 1, 3000);
        QCOMPARE(kwin.pedidos, QStringList{QStringLiteral("loadEffect squash")}); // o squash ainda era o da Ilha
        QCOMPARE(c.le(QStringLiteral("magiclampEnabled")), QStringLiteral("false"));
        QCOMPARE(c.le(QStringLiteral("squashEnabled")), QStringLiteral("(sem)"));
    }

    void oGuardadoNuncaERegravadoELigarDeNovoNaoPedeNada()
    {
        FakeKwinEffects kwin;
        Cena c;
        {
            KwinMinimizeEffect efeito(QDBusConnection::sessionBus(), c.arquivos, 60000);
            QTRY_VERIFY_WITH_TIMEOUT(efeito.available(), 3000);
            efeito.setMagicLamp(true);
            QTRY_VERIFY_WITH_TIMEOUT(kwin.pedidos.size() == 2, 3000);
        }
        QFile guardado(c.arquivos.backup);
        QVERIFY(guardado.open(QIODevice::ReadOnly));
        const QByteArray antes = guardado.readAll();
        guardado.close();
        // A Ilha reinicia com a opção ligada: o que está guardado é o de antes de tudo, não o de agora.
        kwin.pedidos.clear();
        KwinMinimizeEffect outra(QDBusConnection::sessionBus(), c.arquivos, 60000);
        outra.setMagicLamp(true);
        QTRY_VERIFY_WITH_TIMEOUT(outra.available(), 3000);
        QTest::qWait(100);
        QVERIFY(kwin.pedidos.isEmpty());
        QVERIFY(guardado.open(QIODevice::ReadOnly));
        QCOMPARE(guardado.readAll(), antes);
    }

    void semOEfeitoOuSemOKWinAOpcaoNaoTrocaNada()
    {
        Cena c;
        {
            FakeKwinEffects kwin;
            kwin.known = {QStringLiteral("squash")};
            KwinMinimizeEffect efeito(QDBusConnection::sessionBus(), c.arquivos, 60000);
            efeito.setMagicLamp(true);
            QTest::qWait(150);
            QVERIFY(!efeito.available() && !efeito.applied());
            QVERIFY(kwin.pedidos.isEmpty());
        }
        KwinMinimizeEffect sozinho(QDBusConnection::sessionBus(), c.arquivos, 60000);
        sozinho.setMagicLamp(true);
        QTest::qWait(150);
        QVERIFY(!sozinho.available() && !sozinho.applied());
        QVERIFY(!QFile::exists(c.arquivos.kwinrc));
    }

    void oKWinQueChegaDepoisRecebeOPedidoQueEsperava()
    {
        Cena c;
        KwinMinimizeEffect efeito(QDBusConnection::sessionBus(), c.arquivos, 50);
        QSignalSpy mudou(&efeito, &KwinMinimizeEffect::changed);
        efeito.setMagicLamp(true);
        QTest::qWait(100);
        QVERIFY(!efeito.applied());
        FakeKwinEffects kwin;
        QTRY_VERIFY_WITH_TIMEOUT(efeito.applied(), 3000);
        QVERIFY(mudou.size() >= 1);
        QTRY_VERIFY_WITH_TIMEOUT(kwin.pedidos.contains(QStringLiteral("loadEffect magiclamp")), 3000);
    }

    void oDesinstaladorDevolveSemAClasse()
    {
        FakeKwinEffects kwin;
        Cena c;
        {
            KwinMinimizeEffect efeito(QDBusConnection::sessionBus(), c.arquivos, 60000);
            QTRY_VERIFY_WITH_TIMEOUT(efeito.available(), 3000);
            efeito.setMagicLamp(true);
            QTRY_VERIFY_WITH_TIMEOUT(kwin.pedidos.size() == 2, 3000);
        }
        QStringList pedidos;
        QVERIFY(KwinMinimizeEffect::giveBack(c.arquivos, [&pedidos](const QString &metodo, const QString &efeito) { pedidos << metodo + QLatin1Char(' ') + efeito; }));
        QCOMPARE(pedidos, (QStringList{QStringLiteral("unloadEffect magiclamp"), QStringLiteral("loadEffect squash")}));
        QVERIFY(!QFile::exists(c.arquivos.backup));
        // Sem nada guardado, não faz nada.
        pedidos.clear();
        QVERIFY(KwinMinimizeEffect::giveBack(c.arquivos, [&pedidos](const QString &, const QString &e) { pedidos << e; }));
        QVERIFY(pedidos.isEmpty());
    }
};

ILHA_TEST_MAIN(TesteEfeitoDeMinimizarDoKwin)
#include "teste_efeito_de_minimizar_do_kwin.moc"
