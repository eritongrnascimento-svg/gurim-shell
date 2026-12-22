// O idioma do teclado na ilha (mod: InputMethodJob, 59436, o texto, OnInputMethod, 110576, o item,
// 105752, e KeyboardPanel, 64362): o texto na pílula só com a opção (desligada de saída, 120778) e
// mais de um layout, o painel com a lista, a troca pelo clique, "Configurações de idioma" e a bolha
// de uma troca com a ilha minimizada. Contra um org.kde.keyboard simulado no barramento privado:
// nenhum layout do teclado de verdade é trocado e o serviço da sessão nunca é chamado.
#include "../adaptadores/evdev_de_teste.h"
#include "../adaptadores/fake_fcitx5.h"
#include "../adaptadores/fake_keyboard_layouts.h"
#include "aplicativo/keyboard_binding.h"
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "modelo/island_model.h"

#include <QSignalSpy>
#include <QTemporaryDir>

namespace {
const QList<KeyboardLayoutInfo> tres{{QStringLiteral("us"), QString(), QStringLiteral("English (US)")},
                                      {QStringLiteral("br"), QStringLiteral("pt"), QStringLiteral("Portuguese (Brazil)")},
                                      {QStringLiteral("de"), QString(), QStringLiteral("German")}};
}

class TesteIdiomaDoTeclado : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        KeyboardLayouts fonte{QDBusConnection::sessionBus(), evdevDeTeste()};
        InputMethod entrada{QDBusConnection::sessionBus()};
        // Quantas vezes "Configurações de idioma" pediu para abrir (o simulado do aplicativo).
        int configuracoes = 0;
        Ilha(const QString &arquivo, int ligada = 1, bool principal = true)
            : opcoes(arquivo, padroesDoMod())
        {
            opcoes.setValue(QStringLiteral("islandNetwork"), 0);
            opcoes.setValue(QStringLiteral("islandVolume"), 0);
            opcoes.setValue(QStringLiteral("islandInputMethod"), ligada);
            bindOptions(opcoes, modelo);
            bindKeyboard(fonte, entrada, opcoes, modelo, principal, [this] { ++configuracoes; });
        }
        bool temItem() { return modelo.items().contains(QStringLiteral("inputMethod")); }
        KeyboardModel *teclado() { return modelo.keyboard(); }
        QVariantMap linha(int i) { return teclado()->rows().value(i).toMap(); }
    };
    QString arquivoNovo()
    {
        static int n = 0;
        return m_pasta.filePath(QStringLiteral("ilharc%1").arg(++n));
    }

private slots:
    // Mod 101393: o texto vem com a opção e mais de um layout; com um só, ou nenhum, o item não existe.
    void oItemSoExisteComAOpcaoEMaisDeUmLayout()
    {
        FakeKeyboardLayouts servico(tres);
        Ilha desligada(arquivoNovo(), 0);
        QTest::qWait(150);
        QVERIFY(!desligada.temItem());
        // Desligada, nada é lido do serviço.
        QVERIFY(servico.calls.isEmpty());
        desligada.opcoes.setValue(QStringLiteral("islandInputMethod"), 1);
        QTRY_VERIFY(desligada.temItem());
        desligada.opcoes.setValue(QStringLiteral("islandInputMethod"), 0);
        QVERIFY(!desligada.temItem());
        QCOMPARE(desligada.teclado()->count(), 0);

        Ilha ilha(arquivoNovo());
        QTRY_VERIFY(ilha.temItem());
        servico.mudaALista({tres.at(0)}, 0);
        QTRY_VERIFY(!ilha.temItem());
        servico.mudaALista(tres, 0);
        QTRY_VERIFY(ilha.temItem());
    }

    // Mod 110591-110598: o texto é o código da língua do layout em maiúsculas (do evdev.xml), e segue o
    // que o usuário troca pelo teclado.
    void oTextoEOLayoutAtualEmMaiusculas()
    {
        FakeKeyboardLayouts servico(tres);
        Ilha ilha(arquivoNovo());
        QTRY_COMPARE(ilha.teclado()->text(), QStringLiteral("EN"));
        servico.trocaPara(1);
        QTRY_COMPARE(ilha.teclado()->text(), QStringLiteral("PT"));
        servico.trocaPara(2);
        QTRY_COMPARE(ilha.teclado()->text(), QStringLiteral("DE"));
    }

    // Sem língua no evdev.xml, o nome do layout é a reserva (o de exibição, se há).
    void semLinguaOTextoEONomeDoLayout()
    {
        FakeKeyboardLayouts servico({{QStringLiteral("xx"), QString(), QStringLiteral("Sem língua")}, {QStringLiteral("yy"), QStringLiteral("zz"), QString()}});
        Ilha ilha(arquivoNovo());
        QTRY_COMPARE(ilha.teclado()->text(), QStringLiteral("XX"));
        servico.trocaPara(1);
        QTRY_COMPARE(ilha.teclado()->text(), QStringLiteral("ZZ"));
    }

    // Decisão 0002: sem o serviço, nenhum item; com ele, aparece.
    void semOServicoNaoHaItem()
    {
        Ilha ilha(arquivoNovo());
        QTest::qWait(150);
        QVERIFY(!ilha.temItem());
        QVERIFY(!ilha.fonte.available());
        FakeKeyboardLayouts servico(tres);
        QTRY_VERIFY(ilha.temItem());
    }

    // Mod 118392: o clique abre a lista (também pelo mouse parado, 118062), com os layouts; o atual
    // marcado, o idioma em cima e o nome do layout embaixo (64496 e 64502).
    void oPainelListaOsLayouts()
    {
        FakeKeyboardLayouts servico(tres);
        servico.atual = 1;
        Ilha ilha(arquivoNovo());
        QTRY_VERIFY(ilha.temItem());
        ilha.modelo.clickItem(QStringLiteral("inputMethod"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("keyboard"));
        QCOMPARE(ilha.teclado()->count(), 3);
        QCOMPARE(ilha.linha(0).value(QStringLiteral("language")).toString(), QStringLiteral("English (US)"));
        QCOMPARE(ilha.linha(0).value(QStringLiteral("name")).toString(), QStringLiteral("us"));
        QVERIFY(!ilha.linha(0).value(QStringLiteral("current")).toBool());
        QVERIFY(ilha.linha(1).value(QStringLiteral("current")).toBool());
        QCOMPARE(ilha.linha(1).value(QStringLiteral("language")).toString(), QStringLiteral("Portuguese (Brazil)"));
        // Outro clique no item fecha.
        ilha.modelo.clickItem(QStringLiteral("inputMethod"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        // Sem a opção, o clique não abre nada.
        ilha.opcoes.setValue(QStringLiteral("islandInputMethod"), 0);
        ilha.modelo.clickItem(QStringLiteral("inputMethod"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QString());
    }

    // Mod 64548-64565: o clique numa linha fecha o painel e pede o layout; o atual é o que o serviço diz depois.
    void clicarNaLinhaTrocaOLayoutEFechaOPainel()
    {
        FakeKeyboardLayouts servico(tres);
        Ilha ilha(arquivoNovo());
        QTRY_VERIFY(ilha.temItem());
        ilha.modelo.clickItem(QStringLiteral("inputMethod"), 10);
        ilha.teclado()->activate(2);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QTRY_COMPARE(servico.pedidos, QList<uint>{2});
        QTRY_COMPARE(ilha.teclado()->text(), QStringLiteral("DE"));
        QVERIFY(ilha.linha(2).value(QStringLiteral("current")).toBool());
        // Uma linha que não existe não pede nada.
        ilha.teclado()->activate(9);
        QTest::qWait(100);
        QCOMPARE(servico.pedidos.size(), 1);
    }

    // Mod 64549-64552: "Configurações de idioma" fecha o painel e abre as configurações do sistema (aqui, só anotado).
    void aUltimaLinhaAbreAsConfiguracoesDeIdioma()
    {
        FakeKeyboardLayouts servico(tres);
        Ilha ilha(arquivoNovo());
        QTRY_VERIFY(ilha.temItem());
        ilha.modelo.clickItem(QStringLiteral("inputMethod"), 10);
        ilha.teclado()->openSettings();
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QCOMPARE(ilha.configuracoes, 1);
        QVERIFY(servico.pedidos.isEmpty());
    }

    // Mod 40520 e 41149: o botão "Idioma do teclado" da Central abre o painel do item (com o item à vista).
    void oBotaoDaCentralAbreOPainel()
    {
        FakeKeyboardLayouts servico(tres);
        Ilha ilha(arquivoNovo());
        QTRY_VERIFY(ilha.temItem());
        ilha.opcoes.setValue(QStringLiteral("controls"), QStringLiteral("keyboardLanguage"));
        ilha.modelo.controlCenter()->launch(QStringLiteral("keyboardLanguage"));
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("keyboard"));
        ilha.modelo.closePanel();
        // Com um layout só não há o que listar.
        servico.mudaALista({tres.at(0)}, 0);
        QTRY_VERIFY(!ilha.temItem());
        ilha.modelo.controlCenter()->launch(QStringLiteral("keyboardLanguage"));
        QCOMPARE(ilha.modelo.openPanel(), QString());
    }

    // O painel fecha quando o item some (volta a um layout só, ou a opção desligada).
    void oPainelFechaQuandoOItemSome()
    {
        FakeKeyboardLayouts servico(tres);
        Ilha ilha(arquivoNovo());
        QTRY_VERIFY(ilha.temItem());
        ilha.modelo.clickItem(QStringLiteral("inputMethod"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("keyboard"));
        servico.mudaALista({tres.at(0)}, 0);
        QTRY_COMPARE(ilha.modelo.openPanel(), QString());
        servico.mudaALista(tres, 0);
        QTRY_VERIFY(ilha.temItem());
        ilha.modelo.clickItem(QStringLiteral("inputMethod"), 10);
        ilha.opcoes.setValue(QStringLiteral("islandInputMethod"), 0);
        QCOMPARE(ilha.modelo.openPanel(), QString());
    }

    // Mod 110614-110633: a troca com a mesma lista é dita uma vez, "PT  português (Brasil)"; lista
    // nova e o item que aparece não são troca; a bolha só sai com a ilha minimizada, e só na principal.
    void aTrocaEDitaNaBolhaComAIlhaMinimizada()
    {
        FakeKeyboardLayouts servico(tres);
        Ilha ilha(arquivoNovo());
        QTRY_VERIFY(ilha.temItem());
        QSignalSpy dita(ilha.teclado(), &KeyboardModel::announced);
        // Com a pílula aberta, a troca é anunciada ao modelo mas nenhuma bolha sai.
        servico.trocaPara(1);
        QTRY_COMPARE(dita.size(), 1);
        QCOMPARE(dita.at(0).at(0).toString(), QStringLiteral("PT  português (Brasil)"));
        QVERIFY(!ilha.modelo.textBubbleShown());
        // Minimizada, a bolha sai com o texto.
        ilha.modelo.clickArrow();
        QVERIFY(ilha.modelo.minimized());
        servico.trocaPara(2);
        QTRY_COMPARE(dita.size(), 2);
        QVERIFY(ilha.modelo.textBubbleShown());
        QCOMPARE(ilha.modelo.textBubble(), QStringLiteral("DE  Deutsch (Deutschland)"));
        // A lista que muda (um layout tirado) não é troca.
        servico.mudaALista({tres.at(0), tres.at(1)}, 0);
        QTRY_COMPARE(ilha.teclado()->count(), 2);
        QCOMPARE(dita.size(), 2);
    }

    void aBolhaESoDaIlhaPrincipal()
    {
        FakeKeyboardLayouts servico(tres);
        Ilha outra(arquivoNovo(), 1, false);
        QTRY_VERIFY(outra.temItem());
        outra.modelo.clickArrow();
        QVERIFY(outra.modelo.minimized());
        servico.trocaPara(1);
        QTRY_COMPARE(outra.teclado()->text(), QStringLiteral("PT"));
        QVERIFY(!outra.modelo.textBubbleShown());
    }

    // Mod 110626-110633: o nome nativo da língua, com o país, depois do texto; se já começa pelo texto, sem repeti-lo.
    void aBolhaDizOTextoEONomeNativo()
    {
        KeyboardModel modelo;
        modelo.setInputMode({QStringLiteral("ja"), QStringLiteral("ja"), false});
        QSignalSpy falada(&modelo, &KeyboardModel::announced);
        modelo.setInputMode({QStringLiteral("ja"), QStringLiteral("ja"), true});
        QCOMPARE(falada.size(), 1);
        QCOMPARE(falada.at(0).at(0).toString(), QStringLiteral("あ  日本語"));
        modelo.setInputMode({QStringLiteral("ko"), QStringLiteral("ko"), true});
        // O texto mudou de あ para 가, com o mesmo modo: dita de novo.
        QCOMPARE(falada.size(), 2);
        QCOMPARE(falada.at(1).at(0).toString(), QStringLiteral("가  한국어"));
    }

    // Mod 110581-110590, 110626-110629: com o fcitx5 no barramento, o texto é o modo (中/英, あ/A, 가/A),
    // mesmo com um layout só; o modo trocado diz "Letras em inglês" na bolha. Sem o fcitx5, nada disso.
    void oModoDoMetodoDeEntradaVemDoFcitx5()
    {
        FakeKeyboardLayouts servico({tres.at(0)});
        Ilha ilha(arquivoNovo());
        QTest::qWait(150);
        QVERIFY(!ilha.temItem()); // um layout só e nenhum fcitx5
        FakeFcitx5 fcitx;
        QTRY_VERIFY(ilha.temItem());
        QCOMPARE(ilha.teclado()->text(), QStringLiteral("中"));
        ilha.modelo.clickArrow();
        QVERIFY(ilha.modelo.minimized());
        QSignalSpy dita(ilha.teclado(), &KeyboardModel::announced);
        fcitx.estado = 1; // Shift: letras em inglês
        fcitx.atual = QStringLiteral("keyboard-us");
        QTRY_COMPARE(ilha.teclado()->text(), QStringLiteral("英"));
        QTRY_COMPARE(dita.size(), 1);
        QCOMPARE(ilha.modelo.textBubble(), QStringLiteral("英  Letras em inglês"));
        fcitx.estado = 2;
        fcitx.atual = QStringLiteral("pinyin");
        QTRY_COMPARE(ilha.teclado()->text(), QStringLiteral("中"));
        QTRY_COMPARE(dita.size(), 2);
        QTRY_VERIFY(ilha.modelo.textBubble().startsWith(QStringLiteral("中  ")));
        QVERIFY(ilha.modelo.textBubble().contains(QStringLiteral("中文")));
        // Japonês e coreano.
        fcitx.grupo = {QStringLiteral("mozc")};
        fcitx.atual = QStringLiteral("mozc");
        QTRY_COMPARE(ilha.teclado()->text(), QStringLiteral("あ"));
        fcitx.estado = 1;
        fcitx.atual = QStringLiteral("keyboard-us");
        QTRY_COMPARE(ilha.teclado()->text(), QStringLiteral("A"));
        fcitx.grupo = {QStringLiteral("hangul")};
        fcitx.estado = 2;
        fcitx.atual = QStringLiteral("hangul");
        QTRY_COMPARE(ilha.teclado()->text(), QStringLiteral("가"));
        QVERIFY(servico.pedidos.isEmpty()); // nenhum layout foi trocado
    }
};

ILHA_DBUS_TEST_MAIN(TesteIdiomaDoTeclado)
#include "teste_idioma_do_teclado.moc"
