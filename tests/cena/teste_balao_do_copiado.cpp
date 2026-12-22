// O balão do que foi copiado (mod: OnClipboardChanged, 111682-111759, e a opção islandClipboard, 41606,
// 80336, 97046, 120776): na bolha de texto da ilha (ShowTextBubble, 111758), só com a opção (desligada de
// saída), por um Klipper simulado no barramento privado. Todos os textos são inventados aqui: nenhum
// teste lê a área de transferência nem o histórico do Klipper da sessão.
#include "../adaptadores/fake_klipper.h"
#include "aplicativo/clipboard_binding.h"
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "modelo/island_model.h"

#include <QSignalSpy>
#include <QTemporaryDir>

namespace {
bool espera(const std::function<bool()> &pronta)
{
    return QTest::qWaitFor(pronta, 3000);
}
} // namespace

class TesteBalaoDoCopiado : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        KlipperClipboard fonte{QDBusConnection::sessionBus()};
        explicit Ilha(const QString &arquivo, int ligada = 1)
            : opcoes(arquivo, padroesDoMod())
        {
            opcoes.setValue(QStringLiteral("islandClipboard"), ligada);
            bindOptions(opcoes, modelo);
            bindClipboard(fonte, opcoes, modelo);
        }
    };
    QString arquivoNovo()
    {
        static int n = 0;
        return m_pasta.filePath(QStringLiteral("ilharc%1").arg(++n));
    }
    // Copia e espera o balão (ou o fim da espera, se não vem).
    static QString copia(FakeKlipper &klipper, Ilha &ilha, const QString &texto)
    {
        const int antes = klipper.leituras;
        klipper.copia(texto);
        espera([&] { return klipper.leituras > antes; });
        QTest::qWait(60);
        return ilha.modelo.textBubble();
    }

private slots:
    // Mod 120776: desligada de saída; ligada, o texto vai à bolha como "Copiado: texto" (111733-111735).
    void soComAOpcaoELigada()
    {
        FakeKlipper klipper;
        Ilha desligada(arquivoNovo(), 0);
        QVERIFY(espera([&] { return desligada.fonte.available(); }));
        QCOMPARE(copia(klipper, desligada, QStringLiteral("Olá, mundo")), QString());
        QCOMPARE(klipper.leituras, 0); // sem a opção a ilha nem lê (mod: o ouvinte sai, 111669)
        desligada.opcoes.setValue(QStringLiteral("islandClipboard"), 1);
        QCOMPARE(copia(klipper, desligada, QStringLiteral("Olá, mundo")), QStringLiteral("Copiado: Olá, mundo"));
        QVERIFY(desligada.modelo.textBubbleShown());
        desligada.opcoes.setValue(QStringLiteral("islandClipboard"), 0);
        for (double passo : {1.5, 0.2, 0.3})
            desligada.modelo.advanceTime(passo);
        QCOMPARE(copia(klipper, desligada, QStringLiteral("Outro texto")), QString());
        QVERIFY(klipper.unhandled.isEmpty());
    }

    // Mod 111716-111732: uma linha, sem sequências de espaços, até 32 caracteres e as reticências.
    void oTextoEmUmaLinhaCortadoEm32()
    {
        QCOMPARE(IslandModel::copiedBubbleText(QStringLiteral("  um\n\n   dois \t três"), true), QStringLiteral("Copiado: um dois três"));
        const QString longo = QStringLiteral("0123456789abcdefghijklmnopqrstuvwxyz");
        QCOMPARE(IslandModel::copiedBubbleText(longo, true), QStringLiteral("Copiado: 0123456789abcdefghijklmnopqrstuv…"));
        // Com 32 exatos, sem reticências.
        QCOMPARE(IslandModel::copiedBubbleText(longo.left(32), true), QStringLiteral("Copiado: ") + longo.left(32));
        // Só espaços: "Copiado", sem texto (111734).
        QCOMPARE(IslandModel::copiedBubbleText(QStringLiteral(" \n "), true), QStringLiteral("Copiado"));
    }

    // Mod 111696 e 111734: com o conteúdo das notificações escondido, só "Copiado".
    void comOConteudoEscondidoSoCopiado()
    {
        FakeKlipper klipper;
        Ilha ilha(arquivoNovo());
        ilha.opcoes.setValue(QStringLiteral("notificationContent"), 0);
        QVERIFY(espera([&] { return ilha.fonte.available(); }));
        QCOMPARE(copia(klipper, ilha, QStringLiteral("segredo inventado")), QStringLiteral("Copiado"));
    }

    // Mod 111700-111712: um arquivo, o nome (só com o conteúdo à mostra); vários, quantos.
    void arquivosCopiados()
    {
        QCOMPARE(IslandModel::copiedBubbleText(QStringLiteral("file:///tmp/pasta/relat%C3%B3rio.txt"), true),
                 QStringLiteral("Copiado: relatório.txt"));
        QCOMPARE(IslandModel::copiedBubbleText(QStringLiteral("file:///tmp/a.txt"), false), QString());
        QCOMPARE(IslandModel::copiedBubbleText(QStringLiteral("file:///tmp/a.txt file:///tmp/b.txt file:///tmp/c"), true),
                 QStringLiteral("Copiado: 3 arquivos"));
        QCOMPARE(IslandModel::copiedBubbleText(QStringLiteral("file:///tmp/a.txt\nfile:///tmp/b.txt"), false),
                 QStringLiteral("Copiado: 2 arquivos"));
        // Um texto que só começa parecido não é arquivo.
        QCOMPARE(IslandModel::copiedBubbleText(QStringLiteral("veja file:///tmp/a.txt"), true), QStringLiteral("Copiado: veja file:///tmp/a.txt"));
    }

    // Mod 111737-111745: uma imagem é "Imagem copiada", sem o conteúdo (nem a imagem aparece no balão).
    void imagemCopiada()
    {
        QCOMPARE(IslandModel::copiedBubbleText(QStringLiteral("1920x1080x32 imagem"), true), QStringLiteral("Imagem copiada"));
        QCOMPARE(IslandModel::copiedBubbleText(QStringLiteral("1920x1080x32 imagem"), false), QStringLiteral("Imagem copiada"));
    }

    // Mod 111751-111755: o mesmo copiado de novo em menos de 1 s não vira outro balão; depois disso, sim.
    // O balão dura 1,6 s (110271), e o Klipper vazio (histórico limpo) não é uma cópia.
    void repeticaoVazioEDuracao()
    {
        IslandModel modelo;
        modelo.showCopied(QStringLiteral("a"), true, true, 10.0);
        QVERIFY(modelo.textBubbleShown());
        modelo.advanceTime(2);
        QVERIFY(!modelo.textBubbleShown());
        modelo.showCopied(QStringLiteral("a"), true, true, 10.9);
        QVERIFY(!modelo.textBubbleShown());
        modelo.showCopied(QStringLiteral("b"), true, true, 10.95);
        QVERIFY(modelo.textBubbleShown());
        modelo.advanceTime(2);
        modelo.showCopied(QStringLiteral("b"), true, true, 12.0);
        QVERIFY(modelo.textBubbleShown());
        modelo.advanceTime(1.5);
        QVERIFY(modelo.textBubbleShown());
        modelo.advanceTime(0.2);
        QVERIFY(!modelo.textBubbleShown());
        modelo.showCopied(QString(), true, true, 20.0);
        QVERIFY(!modelo.textBubbleShown());
    }

    // Mod 111683 e ShowsNotices (73632): fora de vista, nada; com entalhes, sai do do sino.
    void foraDeVistaNadaEComEntalhesDoSino()
    {
        IslandModel modelo;
        modelo.setPillNotches(3);
        modelo.showCopied(QStringLiteral("a"), true, true, 1.0);
        const int doSino = modelo.notchOf(IslandModel::Bell);
        QVERIFY(modelo.notch(doSino)->textBubbleShown());
        for (int i = 0; i < 3; ++i)
            QVERIFY(i == doSino || !modelo.notch(i)->textBubbleShown());
        modelo.advanceTime(2);
        modelo.setPillNotches(0);
        modelo.setFullscreen(true);
        modelo.showCopied(QStringLiteral("b"), true, true, 5.0);
        QVERIFY(!modelo.textBubbleShown());
    }

    // Decisão 0002: sem o Klipper a opção esmaece com o motivo, e volta quando ele chega.
    void semKlipperAOpcaoEsmaecida()
    {
        Ilha ilha(arquivoNovo());
        OptionsCatalog catalogo(&ilha.opcoes);
        bindClipboardOptions(ilha.fonte, catalogo);
        const QString id = QStringLiteral("pref:Clipboard");
        QVERIFY(catalogo.state(id).value(QStringLiteral("dimmed")).toBool());
        QVERIFY(catalogo.state(id).value(QStringLiteral("reason")).toString().contains(QStringLiteral("Klipper")));
        FakeKlipper klipper;
        QVERIFY(espera([&] { return !catalogo.state(id).value(QStringLiteral("dimmed")).toBool(); }));
        QVERIFY(catalogo.state(id).value(QStringLiteral("reason")).toString().isEmpty());
    }
};

ILHA_TEST_MAIN(TesteBalaoDoCopiado)
#include "teste_balao_do_copiado.moc"
