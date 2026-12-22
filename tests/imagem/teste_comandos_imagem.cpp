// Os comandos do usuário desenhados fora da tela (mod: CommandsPanel, 53063-54047, o ícone e os
// botões, 105868, a dica, 110777, o soltar, 117508-117636 e 117465): o ícone na pílula com a opção, o
// formulário (a letra o abre, Tab passa de campo, Enter guarda, Esc desiste), as linhas com o que
// cada uma faz, rodar com o visto, pôr na pílula, editar, apagar, gravar o atalho com as teclas
// apertadas, e arquivos ou links soltos sobre a pílula (eventos de arrastar e soltar do Qt
// mandados à janela). Abrir é só um registro do pedido: nada é aberto.
#include "aplicativo/commands_binding.h"
#include "aplicativo/lists_binding.h"
#include "aplicativo/options_binding.h"
#include "apoio/fake_shortcuts.h"
#include "apoio/fake_system_sources.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QFile>
#include <QMimeData>
#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QWheelEvent>

struct Cena {
    QTemporaryDir pasta;
    CommandKeysHub teclas; // antes dos modelos: eles ainda o usam ao sumir
    SettingsStore opcoes{pasta.filePath(QStringLiteral("ilharc")), padroesDoMod()};
    SettingsStore listas{pasta.filePath(QStringLiteral("listas")), listOptions()};
    SettingsStore daPrateleira{QString(), shelfOptions()};
    IslandModel modelo;
    FakeShortcuts plasma;
    FakeProcessLauncher abertos;
    QQuickView ilha;
    QQuickView painel;

    explicit Cena(bool prateleira = false)
    {
        opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        opcoes.setValue(QStringLiteral("islandVolume"), 0);
        opcoes.setValue(QStringLiteral("islandCommands"), 1);
        opcoes.setValue(QStringLiteral("islandShelf"), prateleira ? 1 : 0);
        bindOptions(opcoes, modelo);
        bindShelf(daPrateleira, modelo);
        bindCommands(listas, opcoes, plasma, modelo, abertos, true, teclas);
        loadIslandSurface(ilha, &modelo, QSize(800, 600));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(1280, 800);
        loadPanelSurface(painel, &modelo, ilha.rootObject());
    }
    CommandsModel *c() { return modelo.commands(); }
    static QQuickItem *procura(QQuickItem *em, const QString &nome)
    {
        if (!em)
            return nullptr;
        if (em->objectName() == nome)
            return em;
        for (QQuickItem *filho : em->childItems())
            if (QQuickItem *achado = procura(filho, nome))
                return achado;
        return nullptr;
    }
    QQuickItem *naIlha(const QString &nome) const { return procura(ilha.rootObject(), nome); }
    QQuickItem *noPainel(const QString &nome) const { return procura(painel.rootObject(), nome); }
    QQuickItem *linha(const QString &nome) const { return noPainel(QStringLiteral("comando:") + nome); }
    static QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
    void avanca(double segundos)
    {
        modelo.advanceTime(segundos);
        QMetaObject::invokeMethod(ilha.rootObject(), "avancar", Q_ARG(QVariant, segundos));
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, segundos));
    }
    void digita(const QByteArray &texto)
    {
        for (const char c : texto)
            QTest::keyClick(&painel, c);
    }
    void clicaNoPainel(QQuickItem *item)
    {
        QVERIFY(item && item->isVisible());
        QTest::mouseClick(&painel, Qt::LeftButton, {}, meio(item));
        // (As posições do que muda de lugar só se refazem no quadro seguinte.)
        QTest::qWait(30);
    }
    void abre()
    {
        QQuickItem *botao = naIlha(QStringLiteral("comandos"));
        QVERIFY(botao && botao->isVisible());
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio(botao));
        QCOMPARE(modelo.openPanel(), QStringLiteral("commands"));
        (void)QTest::qWaitForWindowExposed(&painel);
        avanca(5);
    }
    // Um comando guardado direto no modelo, sem passar pelo formulário.
    void guarda(const QString &nome, const QString &alvo, bool naPilula = false)
    {
        c()->startTyping(0);
        c()->setName(nome);
        c()->setTarget(alvo);
        c()->setPinOnPill(naPilula);
        QVERIFY(c()->commit());
        avanca(1);
    }
    QString bolha() const
    {
        QQuickItem *b = naIlha(QStringLiteral("bolhaDeTexto"));
        return b && b->isVisible() ? b->property("texto").toString() : QString();
    }

    // O arrasto chegando a um item (pelo nome; a pílula inteira por padrão), como o compositor o
    // entrega; devolve a ação aceita. A bolha que pede para soltar muda de lugar tudo o que está na
    // pílula, e então o arrasto segue o item (o que a pessoa faria com o mouse).
    QMimeData dados;
    Qt::DropActions acoes;
    QPoint ondeEsta;
    Qt::DropAction chega(const QList<QUrl> &urls, Qt::DropActions permitidas, const QString &onde = QStringLiteral("pilula"))
    {
        dados.setUrls(urls);
        acoes = permitidas;
        ondeEsta = meio(naIlha(onde));
        QDragEnterEvent entra(ondeEsta, acoes, &dados, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&ilha, &entra);
        return anda(onde);
    }
    Qt::DropAction anda(const QString &onde)
    {
        ondeEsta = meio(naIlha(onde)) + QPoint(1, 0);
        QDragMoveEvent movido(ondeEsta, acoes, &dados, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&ilha, &movido);
        return movido.isAccepted() ? movido.dropAction() : Qt::IgnoreAction;
    }
    Qt::DropAction solta(Qt::DropActions permitidas)
    {
        QDropEvent solto(QPointF(ondeEsta), permitidas, &dados, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&ilha, &solto);
        return solto.isAccepted() ? solto.dropAction() : Qt::IgnoreAction;
    }
    void sai()
    {
        QDragLeaveEvent saiu;
        QCoreApplication::sendEvent(&ilha, &saiu);
    }
};

class TesteComandosImagem : public QObject {
    Q_OBJECT
private slots:
    // Mod 105868 e 110777: o ícone com a dica "Seus comandos", e um botão para cada comando escolhido,
    // com o nome na dica (as teclas embaixo, se tem); o clique no botão roda, no ícone abre o painel.
    void oIconeEOsBotoesNaPilula()
    {
        Cena cena;
        QQuickItem *icone = cena.naIlha(QStringLiteral("comandos"));
        QTRY_VERIFY(icone->isVisible());
        QCOMPARE(icone->property("nome").toString(), QStringLiteral("Seus comandos"));
        QVERIFY(!cena.naIlha(QStringLiteral("botaoDeComando")));
        const qreal larguraSo = cena.naIlha(QStringLiteral("pilula"))->width();
        cena.guarda(QStringLiteral("Um"), QStringLiteral("true"), true);
        cena.guarda(QStringLiteral("Dois"), QStringLiteral("true"), false);
        QQuickItem *botao = cena.naIlha(QStringLiteral("botaoDeComando"));
        QTRY_VERIFY(botao && botao->isVisible());
        QCOMPARE(botao->property("nome").toString(), QStringLiteral("Um"));
        // Mais largo: o botão ocupa uma vaga (e o espaço entre eles).
        QTRY_VERIFY(cena.naIlha(QStringLiteral("pilula"))->width() > larguraSo);
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, Cena::meio(botao));
        QCOMPARE(cena.abertos.commands.size(), 1);
        QVERIFY(cena.abertos.commands[0].endsWith(QStringLiteral("/true")));
        QCOMPARE(cena.modelo.openPanel(), QString());
        cena.opcoes.setValue(QStringLiteral("islandCommands"), 0);
        QVERIFY(!icone->isVisible());
    }

    // Mod 53811-53841 e 53212: "+ Novo comando" abre o formulário; com ele fechado, a letra digitada
    // o abre já com ela; Tab passa de campo; Enter guarda; a linha aparece com o que faz.
    void oFormularioCriaOComando()
    {
        Cena cena;
        cena.abre();
        QCOMPARE(cena.noPainel(QStringLiteral("quantosComandos"))->property("text").toString(), QStringLiteral("0"));
        QVERIFY(cena.noPainel(QStringLiteral("nenhumComando"))->isVisible());
        QVERIFY(!cena.noPainel(QStringLiteral("formularioDoComando"))->isVisible());
        // A letra abre o formulário com ela.
        QTest::keyClick(&cena.painel, Qt::Key_C);
        QVERIFY(cena.c()->typing());
        QCOMPARE(cena.c()->name(), QStringLiteral("c"));
        cena.digita("alc");
        QTest::keyClick(&cena.painel, Qt::Key_Tab);
        cena.digita("true");
        QTest::keyClick(&cena.painel, Qt::Key_Tab);
        cena.digita("--versao");
        QCOMPARE(cena.c()->name(), QStringLiteral("calc"));
        QCOMPARE(cena.c()->target(), QStringLiteral("true"));
        QCOMPARE(cena.c()->arguments(), QStringLiteral("--versao"));
        // Shift+Tab volta; Enter guarda.
        QTest::keyClick(&cena.painel, Qt::Key_Backtab, Qt::ShiftModifier);
        QTest::keyClick(&cena.painel, Qt::Key_Return);
        QCOMPARE(cena.c()->count(), 1);
        QVERIFY(!cena.c()->typing());
        cena.avanca(1);
        QQuickItem *linha = cena.linha(QStringLiteral("calc"));
        QVERIFY(linha && linha->isVisible());
        QCOMPARE(Cena::procura(linha, QStringLiteral("oQueFazOComando"))->property("text").toString(), QStringLiteral("true --versao"));
        QCOMPARE(cena.noPainel(QStringLiteral("quantosComandos"))->property("text").toString(), QStringLiteral("1"));
        QVERIFY(!cena.noPainel(QStringLiteral("nenhumComando"))->isVisible());
        // Sem o que abrir: o aviso, e o formulário fica.
        cena.clicaNoPainel(cena.noPainel(QStringLiteral("novoComando")));
        QVERIFY(cena.c()->typing());
        cena.clicaNoPainel(cena.noPainel(QStringLiteral("adicionarComando")));
        QCOMPARE(cena.noPainel(QStringLiteral("avisoDoComando"))->property("text").toString(), QStringLiteral("Digite o que ele abre."));
        // Esc desiste do formulário (e o seguinte fecharia o painel).
        QTest::keyClick(&cena.painel, Qt::Key_Escape);
        QVERIFY(!cena.c()->typing());
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("commands"));
        // Linha de comando: o campo de argumentos some, e o tipo vira o do glifo.
        cena.clicaNoPainel(cena.noPainel(QStringLiteral("novoComando")));
        QVERIFY(cena.noPainel(QStringLiteral("caixaDosArgumentos"))->isVisible());
        cena.clicaNoPainel(cena.noPainel(QStringLiteral("tipoLinha")));
        QVERIFY(cena.c()->terminal());
        QTRY_VERIFY(!cena.noPainel(QStringLiteral("caixaDosArgumentos"))->isVisible());
        QVERIFY(!cena.noPainel(QStringLiteral("escolherArquivo"))->isVisible());
    }

    // Mod 54033-54043: rodar (o visto por um instante), pôr na pílula, editar e apagar, cada um pelo
    // seu botão.
    void osBotoesDaLinha()
    {
        Cena cena;
        cena.guarda(QStringLiteral("Um"), QStringLiteral("true"));
        cena.guarda(QStringLiteral("Dois"), QStringLiteral("true"));
        cena.abre();
        QQuickItem *um = cena.linha(QStringLiteral("Um"));
        QVERIFY(um);
        cena.clicaNoPainel(Cena::procura(um, QStringLiteral("rodarComando")));
        QCOMPARE(cena.abertos.commands.size(), 1);
        QCOMPARE(cena.c()->ranId(), cena.c()->commands().at(0).toMap().value(QStringLiteral("id")).toDouble());
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("commands")); // não fecha
        cena.clicaNoPainel(Cena::procura(um, QStringLiteral("fixarComando")));
        QCOMPARE(cena.c()->pinnedButtons().size(), 1);
        QTRY_VERIFY(cena.naIlha(QStringLiteral("botaoDeComando")) && cena.naIlha(QStringLiteral("botaoDeComando"))->isVisible());
        cena.clicaNoPainel(Cena::procura(cena.linha(QStringLiteral("Dois")), QStringLiteral("editarComando")));
        QVERIFY(cena.c()->typing());
        QCOMPARE(cena.c()->name(), QStringLiteral("Dois"));
        cena.digita("!");
        QTest::keyClick(&cena.painel, Qt::Key_Return);
        QCOMPARE(cena.c()->commands().at(1).toMap().value(QStringLiteral("name")).toString(), QStringLiteral("Dois!"));
        cena.avanca(1);
        cena.clicaNoPainel(Cena::procura(cena.linha(QStringLiteral("Um")), QStringLiteral("apagarComando")));
        QCOMPARE(cena.c()->count(), 1);
        QVERIFY(!cena.naIlha(QStringLiteral("botaoDeComando")));
    }

    // Mod 53898-53915 e 53375: o botão do atalho espera as teclas (azul), as apertadas ficam nele;
    // o x as tira.
    void gravarOAtalhoComAsTeclas()
    {
        Cena cena;
        cena.abre();
        cena.clicaNoPainel(cena.noPainel(QStringLiteral("novoComando")));
        cena.clicaNoPainel(cena.noPainel(QStringLiteral("gravarAtalho")));
        QVERIFY(cena.c()->recording());
        QTest::keyClick(&cena.painel, Qt::Key_K, Qt::ShiftModifier);
        QVERIFY(cena.c()->recording());
        QTest::keyClick(&cena.painel, Qt::Key_K, Qt::ControlModifier | Qt::AltModifier);
        QVERIFY(!cena.c()->recording());
        QCOMPARE(cena.c()->shortcutText(), QStringLiteral("Ctrl + Alt + K"));
        QVERIFY(cena.noPainel(QStringLiteral("tirarAtalho"))->isVisible());
        // O foco volta ao formulário: o que se digita vai para o campo.
        cena.digita("abc");
        QCOMPARE(cena.c()->name(), QStringLiteral("abc"));
        cena.clicaNoPainel(cena.noPainel(QStringLiteral("tirarAtalho")));
        QVERIFY(!cena.c()->hasShortcut());
        QVERIFY(!cena.noPainel(QStringLiteral("tirarAtalho"))->isVisible());
        // Esc, enquanto espera as teclas, só desiste de esperar.
        cena.clicaNoPainel(cena.noPainel(QStringLiteral("gravarAtalho")));
        QTest::keyClick(&cena.painel, Qt::Key_Escape);
        QVERIFY(!cena.c()->recording());
        QVERIFY(cena.c()->typing());
    }

    // Mod 53194 e 53233: muitos comandos rolam com a roda (devagar, até o fim) e a barra aparece.
    void aListaRolaComAeRoda()
    {
        Cena cena;
        for (int i = 0; i < 30; ++i)
            cena.guarda(QStringLiteral("C%1").arg(i, 2, 10, QLatin1Char('0')), QStringLiteral("true"));
        cena.abre();
        QQuickItem *barra = cena.noPainel(QStringLiteral("barraDosComandos"));
        QVERIFY(barra && barra->isVisible());
        QQuickItem *rolante = cena.noPainel(QStringLiteral("rolagemDosComandos"));
        QCOMPARE(rolante->property("contentY").toDouble(), 0.0);
        const QPointF p = rolante->mapToScene(QPointF(rolante->width() / 2, rolante->height() / 2));
        QWheelEvent e(p, cena.painel.mapToGlobal(p), QPoint(), QPoint(0, -120 * 3), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(&cena.painel, &e);
        cena.avanca(2);
        QVERIFY(rolante->property("contentY").toDouble() > 100);
    }

    // Mod 117541-117547, 117601-117636 e 117465: arquivos, pastas e links sobre o ícone dos comandos
    // (ou do botão de um), ou sobre o resto da pílula quando a prateleira não os toma: a bolha pede
    // para soltar; solto, cada um vira um comando com botão; a ação é a de ligar, ou a de copiar.
    void soltarNaPilulaCriaComandos()
    {
        Cena cena;
        const QString a = cena.pasta.filePath(QStringLiteral("a.txt"));
        QFile f(a);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.close();
        const QList<QUrl> soltos{QUrl::fromLocalFile(a), QUrl(QStringLiteral("https://www.kde.org/"))};
        QCOMPARE(cena.chega(soltos, Qt::CopyAction | Qt::MoveAction | Qt::LinkAction), Qt::LinkAction);
        cena.avanca(0.5);
        QCOMPARE(cena.bolha(), QStringLiteral("Solte para adicionar aos seus comandos"));
        QVERIFY(cena.modelo.property("pointerOnPill").toBool());
        QCOMPARE(cena.solta(Qt::CopyAction | Qt::MoveAction | Qt::LinkAction), Qt::LinkAction);
        QCOMPARE(cena.c()->count(), 2);
        QCOMPARE(cena.bolha(), QStringLiteral("Adicionado aos seus comandos: 2"));
        QCOMPARE(cena.c()->pinnedButtons().size(), 2);
        QCOMPARE(cena.c()->commands().at(0).toMap().value(QStringLiteral("name")).toString(), QStringLiteral("a"));
        QCOMPARE(cena.c()->commands().at(1).toMap().value(QStringLiteral("name")).toString(), QStringLiteral("kde.org"));
        QVERIFY(!cena.modelo.shelf()->count());
        // Só copiar: copiado; só mover: não.
        cena.sai();
        QCOMPARE(cena.chega({QUrl(QStringLiteral("https://kde.org/x"))}, Qt::CopyAction), Qt::CopyAction);
        cena.sai();
        QCOMPARE(cena.chega({QUrl::fromLocalFile(a)}, Qt::MoveAction), Qt::IgnoreAction);
        cena.sai();
        QVERIFY(!cena.modelo.textBubbleShown() || cena.bolha().isEmpty());
        // De novo o mesmo: nada novo (um já listado com botão), e o soltar é recusado.
        QCOMPARE(cena.chega({QUrl::fromLocalFile(a)}, Qt::LinkAction), Qt::LinkAction);
        QCOMPARE(cena.solta(Qt::LinkAction), Qt::IgnoreAction);
        cena.sai();
        // Desligado, a pílula não os toma.
        cena.opcoes.setValue(QStringLiteral("islandCommands"), 0);
        QCOMPARE(cena.chega({QUrl::fromLocalFile(a)}, Qt::LinkAction), Qt::IgnoreAction);
        cena.sai();
    }

    // Mod 117541-117546: com a prateleira ligada ela toma o que é solto no resto da pílula; sobre o
    // ícone dos comandos (ou o botão de um), os comandos tomam (o desvio que a issue 71 deixou). Um
    // link da web a prateleira não toma: os comandos, onde quer que seja.
    void aPrateleiraTomaOResto()
    {
        Cena cena(true);
        cena.guarda(QStringLiteral("Um"), QStringLiteral("true"), true);
        const QString a = cena.pasta.filePath(QStringLiteral("a.txt"));
        QFile f(a);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.close();
        QQuickItem *icone = cena.naIlha(QStringLiteral("comandos"));
        QQuickItem *botao = cena.naIlha(QStringLiteral("botaoDeComando"));
        QTRY_VERIFY(icone->isVisible() && botao && botao->isVisible());
        const QString noRelogio = QStringLiteral("hora");
        // No resto da pílula: a prateleira (copiar).
        QCOMPARE(cena.chega({QUrl::fromLocalFile(a)}, Qt::CopyAction | Qt::LinkAction, noRelogio), Qt::CopyAction);
        cena.avanca(0.5);
        QCOMPARE(cena.bolha(), QStringLiteral("Solte para pôr na prateleira"));
        cena.sai();
        // Sobre o ícone dos comandos e sobre o botão: os comandos (ligar), e a bolha troca.
        QCOMPARE(cena.chega({QUrl::fromLocalFile(a)}, Qt::CopyAction | Qt::LinkAction, QStringLiteral("comandos")), Qt::LinkAction);
        cena.avanca(0.5);
        QCOMPARE(cena.bolha(), QStringLiteral("Solte para adicionar aos seus comandos"));
        QCOMPARE(cena.anda(QStringLiteral("botaoDeComando")), Qt::LinkAction);
        QCOMPARE(cena.anda(noRelogio), Qt::CopyAction);
        cena.avanca(0.5);
        QCOMPARE(cena.bolha(), QStringLiteral("Solte para pôr na prateleira"));
        QCOMPARE(cena.anda(QStringLiteral("comandos")), Qt::LinkAction);
        QCOMPARE(cena.solta(Qt::CopyAction | Qt::LinkAction), Qt::LinkAction);
        QCOMPARE(cena.c()->count(), 2);
        QCOMPARE(cena.modelo.shelf()->count(), 0);
        cena.sai();
        // Um link: a prateleira não o toma, os comandos sim, também no resto da pílula.
        QCOMPARE(cena.chega({QUrl(QStringLiteral("https://kde.org/"))}, Qt::CopyAction, noRelogio), Qt::CopyAction);
        QCOMPARE(cena.solta(Qt::CopyAction), Qt::CopyAction);
        QCOMPARE(cena.c()->count(), 3);
    }
};

ILHA_TEST_MAIN(TesteComandosImagem)
#include "teste_comandos_imagem.moc"
