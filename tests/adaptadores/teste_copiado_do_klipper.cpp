// O que foi copiado pelo Klipper (mod: AddClipboardFormatListener, 111667, e WM_CLIPBOARDUPDATE, 119079)
// contra um org.kde.klipper simulado no barramento privado, com textos inventados: a fonte só lê o item de
// cima depois do sinal `clipboardHistoryUpdated` e só enquanto alguém quer (mod: UpdateClipboardWatch,
// 111660). O Klipper e a área de transferência da sessão nunca são lidos.
#include "apoio/teste.h"
#include "fake_klipper.h"
#include "fontes/klipper_clipboard.h"

#include <QSignalSpy>

namespace {
bool espera(const std::function<bool()> &pronta)
{
    return QTest::qWaitFor(pronta, 3000);
}
} // namespace

class TesteCopiadoDoKlipper : public QObject {
    Q_OBJECT
private slots:
    // Sem o Klipper no barramento não está disponível; com ele, sim, e some quando ele sai.
    void sabeSeOKlipperEstaNoBarramento()
    {
        KlipperClipboard fonte(QDBusConnection::sessionBus());
        QTest::qWait(150);
        QVERIFY(!fonte.available());
        {
            FakeKlipper klipper;
            QVERIFY(espera([&] { return fonte.available(); }));
        }
        QVERIFY(espera([&] { return !fonte.available(); }));
    }

    // Depois do sinal, lê o item de cima e o entrega, e só então.
    void lerOItemDeCimaDepoisDoSinal()
    {
        FakeKlipper klipper;
        KlipperClipboard fonte(QDBusConnection::sessionBus());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QVERIFY(espera([&] { return fonte.available(); }));
        QSignalSpy copiou(&fonte, &KlipperClipboard::copied);
        QTest::qWait(100);
        // Ligar não lê nada sozinho: só uma cópia nova.
        QCOMPARE(klipper.leituras, 0);
        klipper.copia(QStringLiteral("texto inventado"));
        QVERIFY(espera([&] { return copiou.count() == 1; }));
        QCOMPARE(copiou.first().first().toString(), QStringLiteral("texto inventado"));
        QCOMPARE(klipper.leituras, 1);
        QVERIFY2(klipper.unhandled.isEmpty(), qPrintable(klipper.unhandled.join(u'\n')));
    }

    // Sem quem queira (a opção desligada), o sinal passa sem uma leitura sequer.
    void semQuemQueiraNaoLeNada()
    {
        FakeKlipper klipper;
        KlipperClipboard fonte(QDBusConnection::sessionBus());
        QSignalSpy copiou(&fonte, &KlipperClipboard::copied);
        QVERIFY(espera([&] { return fonte.available(); }));
        klipper.copia(QStringLiteral("não deve ser lido"));
        QTest::qWait(200);
        QCOMPARE(klipper.leituras, 0);
        QVERIFY(copiou.isEmpty());
        {
            QObject cliente;
            fonte.setWanted(&cliente, true);
            QVERIFY(fonte.watching());
        }
        // O cliente acabou: ninguém mais quer.
        QVERIFY(!fonte.watching());
        klipper.copia(QStringLiteral("também não"));
        QTest::qWait(200);
        QCOMPARE(klipper.leituras, 0);
        QVERIFY(copiou.isEmpty());
        QVERIFY(klipper.unhandled.isEmpty());
    }
};

ILHA_TEST_MAIN(TesteCopiadoDoKlipper)
#include "teste_copiado_do_klipper.moc"
