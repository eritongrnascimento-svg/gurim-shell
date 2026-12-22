// Os atalhos para lembrar desenhados fora da tela (mod: ShortcutsPanel, 54352-55235): o botão
// na pílula abre o painel com o foco na caixa que filtra; "+  Novo atalho" grava as teclas
// apertadas (até três combinações, Backspace tira a última) ou escritas, Tab segue para o que
// fazem e Enter adiciona; o clique na linha edita; o "x" sob o mouse apaga; "Do Plasma" importa
// do KGlobalAccel (falso aqui). Teclas e cliques de verdade, pela janela.
#include "aplicativo/lists_binding.h"
#include "aplicativo/options_binding.h"
#include "aplicativo/shortcut_binding.h"
#include "apoio/fake_shortcuts.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QFile>
#include <QQuickItem>
#include <QQuickView>
#include <QTemporaryDir>

struct Cena {
    QTemporaryDir pasta;
    SettingsStore opcoes{pasta.filePath(QStringLiteral("ilharc")), padroesDoMod()};
    SettingsStore listas{QString(), listOptions()};
    IslandModel modelo;
    FakeShortcuts plasma;
    QQuickView ilha;
    QQuickView painel;

    Cena()
    {
        bindOptions(opcoes, modelo);
        bindLists(listas, modelo);
        bindShortcut(opcoes, plasma, modelo);
        opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        opcoes.setValue(QStringLiteral("islandVolume"), 0);
        opcoes.setValue(QStringLiteral("islandShortcuts"), 1);
        loadIslandSurface(ilha, &modelo, QSize(800, 600));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(1280, 800);
        loadPanelSurface(painel, &modelo, ilha.rootObject());
    }
    static QQuickItem *procura(QQuickItem *em, const QString &nome)
    {
        if (em->objectName() == nome)
            return em;
        for (QQuickItem *filho : em->childItems())
            if (QQuickItem *achado = procura(filho, nome))
                return achado;
        return nullptr;
    }
    QQuickItem *noPainel(const QString &nome) const { return procura(painel.rootObject(), nome); }
    QQuickItem *naLinha(const QString &teclas, const char *nome) const
    {
        QTest::qWait(20);
        QQuickItem *linha = noPainel(QStringLiteral("atalho:") + teclas);
        return linha ? procura(linha, QLatin1String(nome)) : nullptr;
    }
    static QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
    void abre()
    {
        QQuickItem *botao = procura(ilha.rootObject(), QStringLiteral("atalhos"));
        QVERIFY(botao && botao->isVisible());
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio(botao));
        QCOMPARE(modelo.openPanel(), QStringLiteral("shortcuts"));
        (void)QTest::qWaitForWindowExposed(&painel);
        avanca(5);
    }
    // O painel cresce até o tamanho novo (o formulário aberto) antes do clique seguinte.
    void clica(QQuickItem *i)
    {
        QTest::qWait(20);
        avanca(5);
        QTest::mouseClick(&painel, Qt::LeftButton, {}, meio(i));
        QTest::qWait(20);
        avanca(5);
    }
    void avanca(double segundos) { QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, segundos)); }
    void digita(const QByteArray &texto)
    {
        for (const char c : texto)
            QTest::keyClick(&painel, c);
    }
    // Aperta as teclas juntas, na ordem, e as solta ao contrário.
    void aperta(const QList<Qt::Key> &teclas)
    {
        Qt::KeyboardModifiers mods;
        for (const Qt::Key k : teclas) {
            QTest::keyPress(&painel, k, mods);
            mods |= k == Qt::Key_Control ? Qt::ControlModifier : k == Qt::Key_Shift ? Qt::ShiftModifier
                  : k == Qt::Key_Alt ? Qt::AltModifier : k == Qt::Key_Meta ? Qt::MetaModifier : Qt::NoModifier;
        }
        for (qsizetype i = teclas.size() - 1; i >= 0; --i)
            QTest::keyRelease(&painel, teclas[i], mods);
    }
    QString teclasGravadas() const { return noPainel(QStringLiteral("teclasGravadas"))->property("teclas").toString(); }
    QStringList atalhos()
    {
        QStringList saida;
        for (const QVariant &v : modelo.shortcuts()->shortcuts())
            saida << v.toMap().value(QStringLiteral("keys")).toString() + QStringLiteral(" = ")
                    + v.toMap().value(QStringLiteral("description")).toString();
        return saida;
    }
};

class TesteAtalhosImagem : public QObject {
    Q_OBJECT
private slots:
    // Aberto pelo clique, pede o teclado e o que se digita vai para a caixa que filtra (mod:
    // OnOpen, 54398); sem formulário, Esc fecha o painel.
    void abreComOFiltroEFiltra()
    {
        Cena cena;
        cena.modelo.shortcuts()->add(QStringLiteral("Ctrl+S"), QStringLiteral("Salvar"));
        cena.modelo.shortcuts()->add(QStringLiteral("Meta+L"), QStringLiteral("Bloquear a tela"));
        cena.abre();
        QVERIFY(cena.painel.rootObject()->property("pedeOTeclado").toBool());
        QQuickItem *filtro = cena.noPainel(QStringLiteral("filtroDosAtalhos"));
        QTRY_VERIFY(filtro->hasActiveFocus());
        cena.digita("tela");
        QVERIFY(!cena.noPainel(QStringLiteral("atalho:Ctrl+S")));
        QVERIFY(cena.noPainel(QStringLiteral("atalho:Meta+L")));
        cena.digita("xyz");
        QCOMPARE(cena.noPainel(QStringLiteral("semAtalhos"))->property("text").toString(), QStringLiteral("Nenhum encontrado"));
        QTest::keyClick(&cena.painel, Qt::Key_Escape);
        QCOMPARE(cena.modelo.openPanel(), QString());
        // Aberto de novo, a caixa vem vazia.
        cena.abre();
        QCOMPARE(filtro->property("text").toString(), QString());
    }

    // Mod: Record e OnKeyUp (54649 e 54362), OnKey (54503-54522), Commit (54702).
    void gravaAsTeclasApertadas()
    {
        Cena cena;
        cena.abre();
        QCOMPARE(cena.noPainel(QStringLiteral("semAtalhos"))->property("text").toString(),
                 QStringLiteral("Adicione os atalhos que você quer lembrar"));
        cena.clica(cena.noPainel(QStringLiteral("novoAtalho")));
        QTRY_VERIFY(cena.noPainel(QStringLiteral("gravadorDeTeclas"))->hasActiveFocus());
        // Os modificadores na ordem de sempre, qualquer que seja a de apertar.
        cena.aperta({Qt::Key_Shift, Qt::Key_Control, Qt::Key_T});
        QCOMPARE(cena.teclasGravadas(), QStringLiteral("Ctrl+Shift+T"));
        cena.aperta({Qt::Key_Control, Qt::Key_K});
        cena.aperta({Qt::Key_Meta, Qt::Key_Left});
        QCOMPARE(cena.teclasGravadas(), QStringLiteral("Ctrl+Shift+T, Ctrl+K, Meta+←"));
        // Três no máximo.
        cena.aperta({Qt::Key_A});
        QCOMPARE(cena.teclasGravadas(), QStringLiteral("Ctrl+Shift+T, Ctrl+K, Meta+←"));
        QTest::keyClick(&cena.painel, Qt::Key_Backspace);
        QCOMPARE(cena.teclasGravadas(), QStringLiteral("Ctrl+Shift+T, Ctrl+K"));
        QTest::keyClick(&cena.painel, Qt::Key_Tab);
        QQuickItem *descricao = cena.noPainel(QStringLiteral("descricaoDoAtalho"));
        QTRY_VERIFY(descricao->hasActiveFocus());
        cena.digita("Reabrir");
        QTest::keyClick(&cena.painel, Qt::Key_Return);
        QCOMPARE(cena.atalhos(), QStringList{"Ctrl+Shift+T, Ctrl+K = Reabrir"});
        QVERIFY(!descricao->isVisible());
        QTRY_VERIFY(cena.noPainel(QStringLiteral("filtroDosAtalhos"))->hasActiveFocus());
        // O novo vai para o fim (mod 54732).
        cena.clica(cena.noPainel(QStringLiteral("novoAtalho")));
        cena.aperta({Qt::Key_F5});
        QTest::keyClick(&cena.painel, Qt::Key_Tab);
        QTest::keyClick(&cena.painel, Qt::Key_Return);
        QCOMPARE(cena.atalhos(), (QStringList{"Ctrl+Shift+T, Ctrl+K = Reabrir", "F5 = "}));
    }

    // Esc com o formulário aberto só o fecha; o seguinte fecha o painel. Sem teclas, Adicionar
    // volta às teclas (mod 54720).
    void escFechaOFormularioPrimeiro()
    {
        Cena cena;
        cena.abre();
        cena.clica(cena.noPainel(QStringLiteral("novoAtalho")));
        QTRY_VERIFY(cena.noPainel(QStringLiteral("gravadorDeTeclas"))->hasActiveFocus());
        cena.clica(cena.noPainel(QStringLiteral("descricaoDoAtalho")));
        cena.digita("nada");
        cena.clica(cena.noPainel(QStringLiteral("salvarAtalho")));
        QVERIFY(cena.atalhos().isEmpty());
        QTRY_VERIFY(cena.noPainel(QStringLiteral("gravadorDeTeclas"))->hasActiveFocus());
        QTest::keyClick(&cena.painel, Qt::Key_Escape);
        QVERIFY(!cena.noPainel(QStringLiteral("descricaoDoAtalho"))->isVisible());
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("shortcuts"));
        QTest::keyClick(&cena.painel, Qt::Key_Escape);
        QCOMPARE(cena.modelo.openPanel(), QString());
    }

    // No Plasma o KWin pode engolir o soltar de uma tecla (Alt+Tab): o modificador que a tecla
    // seguinte já não traz não conta como segurado, e Esc ainda desiste.
    void oSoltarEngolidoNaoPrendeAsTeclas()
    {
        Cena cena;
        cena.abre();
        cena.clica(cena.noPainel(QStringLiteral("novoAtalho")));
        QTRY_VERIFY(cena.noPainel(QStringLiteral("gravadorDeTeclas"))->hasActiveFocus());
        QTest::keyPress(&cena.painel, Qt::Key_Alt);
        QTest::keyClick(&cena.painel, Qt::Key_Escape);
        QVERIFY(!cena.noPainel(QStringLiteral("descricaoDoAtalho"))->isVisible());
        cena.clica(cena.noPainel(QStringLiteral("novoAtalho")));
        QTest::keyPress(&cena.painel, Qt::Key_Meta);
        cena.aperta({Qt::Key_Control, Qt::Key_K});
        QCOMPARE(cena.teclasGravadas(), QStringLiteral("Ctrl+K"));
    }

    // Shift+1 grava a tecla, "1", e não o símbolo "!" (mod: o VK, OnKey 54503-54522): o código do
    // teclado (xkb 10) diz qual é; com o Shift solto antes do número, o soltar ainda o acha.
    void shiftComUmNumeroGravaATeclaFisica()
    {
        Cena cena;
        cena.abre();
        cena.clica(cena.noPainel(QStringLiteral("novoAtalho")));
        QTRY_VERIFY(cena.noPainel(QStringLiteral("gravadorDeTeclas"))->hasActiveFocus());
        const auto envia = [&](QEvent::Type tipo, Qt::Key tecla, Qt::KeyboardModifiers mods, quint32 codigo, const QString &texto) {
            QKeyEvent e(tipo, tecla, mods, codigo, 0, 0, texto);
            QCoreApplication::sendEvent(&cena.painel, &e);
        };
        envia(QEvent::KeyPress, Qt::Key_Control, Qt::ControlModifier, 37, QString());
        envia(QEvent::KeyPress, Qt::Key_Shift, Qt::ControlModifier | Qt::ShiftModifier, 50, QString());
        envia(QEvent::KeyPress, Qt::Key_Exclam, Qt::ControlModifier | Qt::ShiftModifier, 10, QStringLiteral("!"));
        QCOMPARE(cena.teclasGravadas(), QStringLiteral("Ctrl+Shift+1"));
        // O Shift sai primeiro: o número solto já vem como "1".
        envia(QEvent::KeyRelease, Qt::Key_Shift, Qt::ControlModifier, 50, QString());
        envia(QEvent::KeyRelease, Qt::Key_1, Qt::ControlModifier, 10, QStringLiteral("1"));
        envia(QEvent::KeyRelease, Qt::Key_Control, Qt::NoModifier, 37, QString());
        QCOMPARE(cena.teclasGravadas(), QStringLiteral("Ctrl+Shift+1"));
        // Tudo solto: a próxima combinação começa limpa.
        cena.aperta({Qt::Key_Control, Qt::Key_K});
        QCOMPARE(cena.teclasGravadas(), QStringLiteral("Ctrl+Shift+1, Ctrl+K"));
    }

    // "Digitar": as teclas escritas, sem os espaços junto do "+" (mod: KeysMode e Commit).
    void asTeclasEscritas()
    {
        Cena cena;
        cena.abre();
        cena.clica(cena.noPainel(QStringLiteral("novoAtalho")));
        QQuickItem *modo = cena.noPainel(QStringLiteral("modoDasTeclas"));
        QCOMPARE(modo->property("texto").toString(), QStringLiteral("Digitar"));
        cena.clica(modo);
        QCOMPARE(modo->property("texto").toString(), QStringLiteral("Gravar"));
        QQuickItem *escrita = cena.noPainel(QStringLiteral("escritaDasTeclas"));
        QTRY_VERIFY(escrita->hasActiveFocus());
        cena.digita("ctrl + alt +t ");
        QTest::keyClick(&cena.painel, Qt::Key_Return);
        QTRY_VERIFY(cena.noPainel(QStringLiteral("descricaoDoAtalho"))->hasActiveFocus());
        cena.digita("terminal");
        QTest::keyClick(&cena.painel, Qt::Key_Return);
        QCOMPARE(cena.atalhos(), QStringList{"ctrl+alt+t = terminal"});
    }

    // O clique na linha a edita, com o foco no que faz; o "x" acende sob o mouse e apaga.
    void editarEApagar()
    {
        Cena cena;
        cena.modelo.shortcuts()->add(QStringLiteral("Meta+E"), QStringLiteral("Arquivos"));
        cena.abre();
        cena.clica(cena.noPainel(QStringLiteral("atalho:Meta+E")));
        QQuickItem *descricao = cena.noPainel(QStringLiteral("descricaoDoAtalho"));
        QTRY_VERIFY(descricao->hasActiveFocus());
        QCOMPARE(descricao->property("text").toString(), QStringLiteral("Arquivos"));
        QCOMPARE(cena.teclasGravadas(), QStringLiteral("Meta+E"));
        QCOMPARE(cena.noPainel(QStringLiteral("salvarAtalho"))->property("texto").toString(), QStringLiteral("Salvar"));
        cena.digita(" do Dolphin");
        cena.clica(cena.noPainel(QStringLiteral("salvarAtalho")));
        QCOMPARE(cena.atalhos(), QStringList{"Meta+E = Arquivos do Dolphin"});

        QQuickItem *x = cena.naLinha(QStringLiteral("Meta+E"), "apagarAtalho");
        QVERIFY(!x->isVisible());
        QTest::mouseMove(&cena.painel, Cena::meio(cena.noPainel(QStringLiteral("atalho:Meta+E"))));
        QTRY_VERIFY(cena.painel.rootObject()->property("conteudoAnimando").toBool());
        cena.avanca(0.05);
        QVERIFY(x->isVisible() && x->opacity() < 1);
        cena.avanca(5);
        QCOMPARE(x->opacity(), 1.0);
        cena.clica(x);
        QVERIFY(cena.atalhos().isEmpty());
    }

    // "Do Plasma": os atalhos globais do KGlobalAccel (falso) entram, e o aviso diz quantos; ao
    // abrir de novo, o aviso some (mod: OnOpen, 54394).
    void importarDoPlasma()
    {
        Cena cena;
        cena.plasma.plasmaShortcuts = {{QStringLiteral("Meta+E"), QStringLiteral("Dolphin: Abrir")},
                                       {QStringLiteral("Ctrl+Alt+T"), QStringLiteral("Konsole: Abrir")}};
        cena.abre();
        cena.clica(cena.noPainel(QStringLiteral("importarDoPlasma")));
        QCOMPARE(cena.atalhos(), (QStringList{"Meta+E = Dolphin: Abrir", "Ctrl+Alt+T = Konsole: Abrir"}));
        QQuickItem *status = cena.noPainel(QStringLiteral("atalhosImportados"));
        QVERIFY(status->isVisible());
        QCOMPARE(status->property("text").toString(), QStringLiteral("2 atalhos importados"));
        cena.modelo.closePanel();
        cena.abre();
        QVERIFY(!status->isVisible());
    }

    // "Importar arquivo": a escolha abre dentro da superfície do painel, na pasta de
    // configurações; o arquivo escolhido é lido como o whkdrc (mod: ImportShortcutsThreadProc).
    void importarUmArquivo()
    {
        Cena cena;
        const QString arquivo = cena.pasta.filePath(QStringLiteral("whkdrc"));
        QFile f(arquivo);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("alt + j : komorebic focus down\n");
        f.close();
        cena.abre();
        cena.clica(cena.noPainel(QStringLiteral("importarArquivo")));
        QObject *escolha = cena.noPainel(QStringLiteral("escolhaDoArquivo"))->property("item").value<QObject *>();
        QVERIFY(escolha);
        QTRY_VERIFY(escolha->property("visible").toBool());
        QTRY_COMPARE(escolha->property("currentFolder").toUrl(), QUrl::fromLocalFile(qEnvironmentVariable("XDG_CONFIG_HOME")));
        // shortcut: a escolha do arquivo pela lista do diálogo do Qt não é dirigida aqui; só o
        // que ela devolve (o arquivo escolhido e "aceito"). O roteiro manual cobre o resto.
        escolha->setProperty("selectedFile", QUrl::fromLocalFile(arquivo));
        QMetaObject::invokeMethod(escolha, "accepted");
        QCOMPARE(cena.atalhos(), QStringList{"Alt+J = komorebic focus down"});
        QCOMPARE(cena.noPainel(QStringLiteral("atalhosImportados"))->property("text").toString(),
                 QStringLiteral("1 atalhos importados"));
    }

    // O painel tem a largura do mais comprido, de 440 até a tela menos 64; acima, o texto quebra
    // e a linha cresce (mod: Layout, 54749-54797).
    void aLarguraSegueOMaisComprido()
    {
        Cena cena;
        cena.modelo.shortcuts()->add(QStringLiteral("F1"), QStringLiteral("curto"));
        cena.abre();
        QQuickItem *conteudo = cena.noPainel(QStringLiteral("painelDosAtalhos"));
        QCOMPARE(conteudo->implicitWidth(), 440.0 - 32);
        cena.modelo.shortcuts()->add(QStringLiteral("F2"), QString(60, u'm'));
        QVERIFY(conteudo->implicitWidth() > 440 - 32);
        cena.modelo.shortcuts()->add(QStringLiteral("F3"), QString(400, u'm'));
        QCOMPARE(conteudo->implicitWidth(), 1280.0 - 64 - 32);
        QTest::qWait(20);
        QVERIFY(cena.noPainel(QStringLiteral("atalho:F3"))->height() > 38);
        QCOMPARE(cena.noPainel(QStringLiteral("atalho:F1"))->height(), 38.0);
    }
};

ILHA_TEST_MAIN(TesteAtalhosImagem)
#include "teste_atalhos_imagem.moc"
