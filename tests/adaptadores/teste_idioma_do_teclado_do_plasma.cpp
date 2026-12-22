// O idioma do teclado pelo serviço de layouts do Plasma (mod: InputMethodJob, 59436, os layouts
// instalados, 59576 e 64412, e o pedido de troca, 64563) contra um org.kde.keyboard simulado no
// barramento privado, que avisa só pelos sinais do serviço (layoutChanged e layoutListChanged, nunca
// PropertiesChanged). Nenhum layout de verdade é trocado e o serviço da sessão nunca é chamado: o
// simulado só mexe no índice dele e anota os pedidos.
#include "apoio/teste.h"
#include "evdev_de_teste.h"
#include "fake_keyboard_layouts.h"
#include "fontes/keyboard_layouts.h"

#include <QDBusPendingCall>
#include <QSignalSpy>

namespace {
bool espera(const std::function<bool()> &pronta)
{
    return QTest::qWaitFor(pronta, 3000);
}
const QList<KeyboardLayoutInfo> tres{{QStringLiteral("us"), QString(), QStringLiteral("English (US)")},
                                      {QStringLiteral("br"), QStringLiteral("pt"), QStringLiteral("Portuguese (Brazil)")},
                                      {QStringLiteral("de"), QString(), QStringLiteral("German")}};
} // namespace

class TesteIdiomaDoTecladoDoPlasma : public QObject {
    Q_OBJECT
private slots:
    // Mod 59576 e 64412: a lista na ordem do serviço, os três nomes de cada um e o atual.
    void listaOsLayoutsEOAtual()
    {
        FakeKeyboardLayouts teclado(tres);
        teclado.atual = 1;
        KeyboardLayouts fonte(QDBusConnection::sessionBus(), evdevDeTeste());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QVERIFY2(espera([&] { return fonte.available(); }), qPrintable(teclado.unhandled.join(u'\n')));
        QVERIFY(espera([&] { return fonte.state().layouts.size() == 3; }));
        // Os três nomes do serviço seguem como vieram, e a língua vem do evdev.xml.
        for (int i = 0; i < tres.size(); ++i) {
            QCOMPARE(fonte.state().layouts.at(i).shortName, tres.at(i).shortName);
            QCOMPARE(fonte.state().layouts.at(i).displayName, tres.at(i).displayName);
            QCOMPARE(fonte.state().layouts.at(i).longName, tres.at(i).longName);
        }
        QCOMPARE(fonte.state().layouts.at(0).language, QStringLiteral("en"));
        QCOMPARE(fonte.state().layouts.at(1).language, QStringLiteral("pt"));
        QCOMPARE(fonte.state().layouts.at(1).locale, QStringLiteral("pt_BR"));
        QCOMPARE(fonte.state().layouts.at(2).language, QStringLiteral("de"));
        QCOMPARE(fonte.state().current, 1);
        QVERIFY(teclado.unhandled.isEmpty());
    }

    // Mod 64563: trocar pede ao serviço o índice; o atual muda quando ele avisa.
    void trocarPedeOIndiceESegueOQueOServicoDiz()
    {
        FakeKeyboardLayouts teclado(tres);
        KeyboardLayouts fonte(QDBusConnection::sessionBus(), evdevDeTeste());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QVERIFY(espera([&] { return fonte.state().layouts.size() == 3; }));
        QSignalSpy mudou(&fonte, &KeyboardLayouts::changed);
        fonte.setLayout(2);
        QVERIFY(espera([&] { return fonte.state().current == 2; }));
        QVERIFY(!mudou.isEmpty());
        QCOMPARE(teclado.pedidos, QList<uint>{2});
        // Trocado pelo teclado, sem a ilha: a ilha segue (mod: o que se olha de novo, 110513).
        teclado.trocaPara(0);
        QVERIFY(espera([&] { return fonte.state().current == 0; }));
        // Um índice que não existe nem é pedido.
        fonte.setLayout(7);
        fonte.setLayout(-1);
        QTest::qWait(100);
        QCOMPARE(teclado.pedidos.size(), 1);
    }

    // Conferido no Plasma real (2026-12-02, só leitura): `getLayout` devolve `u` e `setLayout(u)` devolve
    // `b`; o simulado segue isso, e um índice que não existe volta `false`.
    void oSimuladoSegueOsTiposDoServicoDeVerdade()
    {
        FakeKeyboardLayouts teclado(tres);
        auto chama = [](const QString &metodo, const QVariantList &args) {
            QDBusMessage m = QDBusMessage::createMethodCall(QStringLiteral("org.kde.keyboard"), QStringLiteral("/Layouts"),
                                                            QStringLiteral("org.kde.KeyboardLayouts"), metodo);
            m.setArguments(args);
            // Sem bloquear: o simulado vive neste mesmo laço de eventos.
            QDBusPendingCall pendente = QDBusConnection::sessionBus().asyncCall(m);
            QTest::qWaitFor([&] { return pendente.isFinished(); }, 3000);
            return pendente.reply();
        };
        QCOMPARE(chama(QStringLiteral("getLayout"), {}).signature(), QStringLiteral("u"));
        const QDBusMessage trocou = chama(QStringLiteral("setLayout"), {QVariant::fromValue<uint>(2)});
        QCOMPARE(trocou.signature(), QStringLiteral("b"));
        QVERIFY(trocou.arguments().value(0).toBool());
        QVERIFY(!chama(QStringLiteral("setLayout"), {QVariant::fromValue<uint>(9)}).arguments().value(0).toBool());
        QCOMPARE(teclado.atual, 2);
    }

    // Mod 110591-110598: a língua de cada layout e variante, em duas letras, do evdev.xml; sem língua lá,
    // vazia (o texto cai no nome do layout).
    void aLinguaVemDoEvdevXml()
    {
        const LayoutLanguages linguas(evdevDeTeste());
        QCOMPARE(linguas.of(QStringLiteral("br")).language, QStringLiteral("pt"));
        QCOMPARE(linguas.of(QStringLiteral("br")).locale, QStringLiteral("pt_BR"));
        QCOMPARE(linguas.of(QStringLiteral("cn")).language, QStringLiteral("zh"));
        QCOMPARE(linguas.of(QStringLiteral("jp")).language, QStringLiteral("ja"));
        QCOMPARE(linguas.of(QStringLiteral("kr")).language, QStringLiteral("ko"));
        // Vários países: só a língua. Uma língua sem duas letras fica com as três (mod: GetLocaleInfo).
        QCOMPARE(linguas.of(QStringLiteral("ara")).locale, QStringLiteral("ar"));
        QCOMPARE(linguas.of(QStringLiteral("us(haw)")).language, QStringLiteral("haw"));
        // Variante sem língua própria herda a do layout; a que não existe também.
        QCOMPARE(linguas.of(QStringLiteral("us(intl)")).language, QStringLiteral("en"));
        QCOMPARE(linguas.of(QStringLiteral("us(nada)")).language, QStringLiteral("en"));
        QVERIFY(linguas.of(QStringLiteral("xx")).language.isEmpty());
        QVERIFY(linguas.of(QStringLiteral("nao_existe")).language.isEmpty());
        // Sem o arquivo, nenhuma língua e nenhum erro.
        QVERIFY(LayoutLanguages(QStringLiteral("/nao/existe.xml")).of(QStringLiteral("br")).language.isEmpty());
    }

    // O evdev.xml de verdade desta máquina (se houver), com o que o mod mostra para o Brasil.
    void oEvdevXmlDoSistemaDaAsLinguasDeVerdade()
    {
        const QString caminho = QStringLiteral("/usr/share/X11/xkb/rules/evdev.xml");
        if (!QFile::exists(caminho))
            QSKIP("sem o xkeyboard-config");
        const LayoutLanguages linguas(caminho);
        QCOMPARE(linguas.of(QStringLiteral("br")).language, QStringLiteral("pt"));
        QCOMPARE(linguas.of(QStringLiteral("us")).language, QStringLiteral("en"));
        QCOMPARE(linguas.of(QStringLiteral("jp")).language, QStringLiteral("ja"));
        QCOMPARE(linguas.of(QStringLiteral("cn")).language, QStringLiteral("zh"));
    }

    // Um layout posto ou tirado nas Configurações do Sistema muda a lista.
    void aListaMudaPeloSinalDela()
    {
        FakeKeyboardLayouts teclado(tres);
        KeyboardLayouts fonte(QDBusConnection::sessionBus(), evdevDeTeste());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QVERIFY(espera([&] { return fonte.state().layouts.size() == 3; }));
        teclado.mudaALista({tres.at(0)}, 0);
        QVERIFY(espera([&] { return fonte.state().layouts.size() == 1; }));
        QCOMPARE(fonte.state().current, 0);
    }

    // Mod 110475: só lê enquanto alguém quer; sem ninguém a lista esvazia, e ao querer de novo volta.
    void soLeEnquantoAlguemQuer()
    {
        FakeKeyboardLayouts teclado(tres);
        KeyboardLayouts fonte(QDBusConnection::sessionBus(), evdevDeTeste());
        QVERIFY(espera([&] { return fonte.available(); })); // o serviço está lá, sem ler nada
        QTest::qWait(100);
        QVERIFY(fonte.state().layouts.isEmpty());
        QVERIFY(teclado.calls.isEmpty());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QVERIFY(espera([&] { return fonte.state().layouts.size() == 3; }));
        fonte.setWanted(&cliente, false);
        QVERIFY(fonte.state().layouts.isEmpty());
        QVERIFY(fonte.available());
        // Uma troca com ninguém querendo não é lida.
        teclado.calls.clear();
        teclado.trocaPara(1);
        QTest::qWait(100);
        QVERIFY(teclado.calls.isEmpty());
    }

    // Decisão 0002: sem o serviço no barramento, a fonte diz que não está disponível, e a lista vem
    // quando ele aparece.
    void semOServicoNaoEstaDisponivel()
    {
        KeyboardLayouts fonte(QDBusConnection::sessionBus(), evdevDeTeste());
        QObject cliente;
        fonte.setWanted(&cliente, true);
        QTest::qWait(200);
        QVERIFY(!fonte.available());
        QVERIFY(fonte.state().layouts.isEmpty());
        FakeKeyboardLayouts teclado(tres);
        QVERIFY(espera([&] { return fonte.available(); }));
        QVERIFY(espera([&] { return fonte.state().layouts.size() == 3; }));
    }
};

ILHA_DBUS_TEST_MAIN(TesteIdiomaDoTecladoDoPlasma)
#include "teste_idioma_do_teclado_do_plasma.moc"
