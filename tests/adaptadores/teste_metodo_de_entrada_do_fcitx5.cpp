// O modo do método de entrada (mod: AskInputMethod, 59520-59580, e o texto, OnInputMethod,
// 110576-110590: 中/英, あ/A, 가/A) pelo fcitx5, contra um controlador simulado no barramento privado
// (fake_fcitx5.h), que só responde a leituras: o fcitx5 da sessão nunca é chamado nem tem o modo mudado.
#include "apoio/teste.h"
#include "fake_fcitx5.h"
#include "fontes/input_method.h"

namespace {
bool espera(const std::function<bool()> &pronta)
{
    return QTest::qWaitFor(pronta, 3000);
}
} // namespace

class TesteMetodoDeEntradaDoFcitx5 : public QObject {
    Q_OBJECT
private slots:
    // Mod 59548-59552: ativo no método de chinês é o modo da língua; desligado, letras em inglês.
    void leOModoDoMetodoDeChines()
    {
        FakeFcitx5 fcitx;
        InputMethod fonte(QDBusConnection::sessionBus());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QVERIFY2(espera([&] { return fonte.mode().language == u"zh"; }), qPrintable(fcitx.unhandled.join(u'\n')));
        QVERIFY(fonte.mode().native);
        QCOMPARE(fonte.mode().locale, QStringLiteral("zh_CN"));
        // Shift: o fcitx5 desliga o método e volta ao teclado (o método atual passa a ser o do teclado).
        fcitx.estado = 1;
        fcitx.atual = QStringLiteral("keyboard-us");
        QVERIFY(espera([&] { return !fonte.mode().native; }));
        QCOMPARE(fonte.mode().language, QStringLiteral("zh"));
        QVERIFY(fcitx.unhandled.isEmpty());
    }

    // O mesmo para japonês e coreano.
    void leJaponesECoreano()
    {
        FakeFcitx5 fcitx;
        fcitx.grupo = {QStringLiteral("keyboard-us"), QStringLiteral("mozc")};
        fcitx.atual = QStringLiteral("mozc");
        InputMethod fonte(QDBusConnection::sessionBus());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QVERIFY(espera([&] { return fonte.mode().language == u"ja" && fonte.mode().native; }));
        fcitx.grupo = {QStringLiteral("hangul")};
        fcitx.atual = QStringLiteral("hangul");
        QVERIFY(espera([&] { return fonte.mode().language == u"ko" && fonte.mode().native; }));
    }

    // Sem método de CJK no grupo (só teclados), não há modo (mod: o `default` de 110591).
    void semMetodoDeCjkNaoHaModo()
    {
        FakeFcitx5 fcitx;
        fcitx.grupo = {QStringLiteral("keyboard-us")};
        fcitx.atual = QStringLiteral("keyboard-us");
        InputMethod fonte(QDBusConnection::sessionBus());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QVERIFY(espera([&] { return fcitx.calls.size() > 4; }));
        QVERIFY(fonte.mode().language.isEmpty());
    }

    // Sem o fcitx5 no barramento, nada: sem modo, sem erro; e ele aparecendo, o modo vem.
    void semOFcitx5NaoHaModo()
    {
        InputMethod fonte(QDBusConnection::sessionBus());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QTest::qWait(700);
        QVERIFY(fonte.mode().language.isEmpty());
        FakeFcitx5 fcitx;
        QVERIFY(espera([&] { return fonte.mode().language == u"zh"; }));
    }

    // Mod 110475: só pergunta enquanto alguém quer.
    void soPerguntaEnquantoAlguemQuer()
    {
        FakeFcitx5 fcitx;
        InputMethod fonte(QDBusConnection::sessionBus());
        QTest::qWait(700);
        QVERIFY(fcitx.calls.isEmpty());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QVERIFY(espera([&] { return fonte.mode().language == u"zh"; }));
        fonte.setWanted(&cliente, false);
        QVERIFY(fonte.mode().language.isEmpty());
        QTest::qWait(100);
        fcitx.calls.clear();
        QTest::qWait(700);
        QVERIFY(fcitx.calls.isEmpty());
    }
};

ILHA_DBUS_TEST_MAIN(TesteMetodoDeEntradaDoFcitx5)
#include "teste_metodo_de_entrada_do_fcitx5.moc"
