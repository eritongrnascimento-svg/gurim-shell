// Os atalhos para lembrar no modelo (mod: ShortcutNote e ShortcutsPanel, 54049-55235): o botão
// entra na pílula com a opção e abre o painel; o atalho novo vai para o fim; a caixa filtra
// por todas as palavras, sem ligar para maiúsculas e acentos; importar um arquivo (o formato
// do whkdrc) ou os atalhos do Plasma (um KGlobalAccel falso) acrescenta só os que faltam.
// Tudo guardado no arquivo das listas.
#include "aplicativo/lists_binding.h"
#include "aplicativo/options_binding.h"
#include "aplicativo/shortcut_binding.h"
#include "apoio/fake_shortcuts.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "modelo/island_model.h"

#include <QFile>
#include <QTemporaryDir>

class TesteAtalhos : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        FakeShortcuts plasma;
        ShortcutsModel *atalhos = modelo.shortcuts();
        Ilha(const QString &arquivo, SettingsStore &listas) : opcoes(arquivo, padroesDoMod())
        {
            bindOptions(opcoes, modelo);
            bindLists(listas, modelo);
            bindShortcut(opcoes, plasma, modelo);
            opcoes.setValue(QStringLiteral("islandNetwork"), 0);
            opcoes.setValue(QStringLiteral("islandVolume"), 0);
        }
    };
    QString arquivoNovo(const char *nome = "ilharc")
    {
        static int n = 0;
        return m_pasta.filePath(QStringLiteral("%1%2").arg(QLatin1String(nome)).arg(++n));
    }
    // "teclas = o que faz", na ordem do painel.
    static QStringList lista(const QVariantList &atalhos)
    {
        QStringList saida;
        for (const QVariant &v : atalhos)
            saida << v.toMap().value(QStringLiteral("keys")).toString() + QStringLiteral(" = ")
                    + v.toMap().value(QStringLiteral("description")).toString();
        return saida;
    }
    static double id(const ShortcutsModel *atalhos, const QString &teclas)
    {
        for (const QVariant &v : atalhos->shortcuts())
            if (v.toMap().value(QStringLiteral("keys")).toString() == teclas)
                return v.toMap().value(QStringLiteral("id")).toDouble();
        return 0;
    }

private slots:
    // Mod 118683: o atalho de minimizar vale para as ilhas de todas as telas: com alguma aberta
    // todas vão para a linha, senão todas voltam; a que não pode virar linha (longe das bordas)
    // não conta nem muda; a Barra se esconde.
    void oAtalhoMinimizaEDevolveTodasAsIlhas()
    {
        SettingsStore opcoesA(arquivoNovo(), padroesDoMod()), opcoesB(arquivoNovo(), padroesDoMod());
        SettingsStore opcoesC(arquivoNovo(), padroesDoMod()), opcoesD(arquivoNovo(), padroesDoMod());
        IslandModel a, b, longe, barra;
        bindOptions(opcoesA, a);
        bindOptions(opcoesB, b);
        bindOptions(opcoesC, longe);
        bindOptions(opcoesD, barra);
        opcoesC.setValue(QStringLiteral("placeX"), 500);
        opcoesC.setValue(QStringLiteral("placeY"), 500);
        opcoesD.setValue(QStringLiteral("islandBar"), 1);
        FakeShortcuts plasma;
        opcoesA.setValue(QStringLiteral("islandMinimizeKey"), 1);
        bindShortcut(opcoesA, plasma, a, [&] { return QList<IslandModel *>{&a, &b, &longe, &barra}; });
        QVERIFY(a.openToMinimize() && b.openToMinimize() && barra.openToMinimize());
        QVERIFY(!longe.openToMinimize());
        plasma.press();
        QVERIFY(a.minimized() && b.minimized());
        QVERIFY(!longe.minimized());
        QVERIFY(!barra.openToMinimize()); // escondida
        // Uma das duas já voltou: ainda há ilha na linha e uma aberta, então todas vão para a linha.
        b.setMinimizedAll(false);
        plasma.press();
        QVERIFY(a.minimized() && b.minimized() && !barra.openToMinimize());
        // Todas na linha: todas voltam, e a Barra também.
        plasma.press();
        QVERIFY(!a.minimized() && !b.minimized() && !longe.minimized());
        QVERIFY(barra.openToMinimize());
    }

    // Mod 101381 e OpenListPanel (73816): o item sai com islandShortcuts e abre o painel.
    void oBotaoEntraComAOpcaoEAbreOPainel()
    {
        SettingsStore listas(QString(), listOptions());
        Ilha ilha(arquivoNovo(), listas);
        QVERIFY(!ilha.modelo.items().contains(QStringLiteral("shortcuts")));
        ilha.opcoes.setValue(QStringLiteral("islandShortcuts"), 1);
        QVERIFY(ilha.modelo.items().contains(QStringLiteral("shortcuts")));
        ilha.modelo.clickItem(QStringLiteral("shortcuts"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("shortcuts"));
        ilha.opcoes.setValue(QStringLiteral("islandShortcuts"), 0);
        QVERIFY(!ilha.modelo.items().contains(QStringLiteral("shortcuts")));
        QCOMPARE(ilha.modelo.openPanel(), QString());
    }

    // Mod: Commit (54702), Delete (54477), Load e Save (54595-54609).
    void criarEditarEApagarFicaGuardado()
    {
        const QString arquivoDasListas = arquivoNovo("ilhalistasrc");
        {
            SettingsStore listas(arquivoDasListas, listOptions());
            Ilha ilha(arquivoNovo(), listas);
            Ilha outra(arquivoNovo(), listas);
            ilha.atalhos->add(QStringLiteral("Ctrl+Shift+T"), QStringLiteral("Reabrir a aba"));
            ilha.atalhos->add(QStringLiteral("Meta+E"), QStringLiteral("Arquivos\tDolphin"));
            ilha.atalhos->add(QString(), QStringLiteral("sem teclas")); // nada
            QCOMPARE(lista(ilha.atalhos->shortcuts()),
                     (QStringList{"Ctrl+Shift+T = Reabrir a aba", "Meta+E = Arquivos\tDolphin"}));
            ilha.atalhos->change(id(ilha.atalhos, QStringLiteral("Meta+E")), QStringLiteral("Meta+E"),
                                 QStringLiteral("Gerenciador de arquivos"));
            ilha.atalhos->remove(id(ilha.atalhos, QStringLiteral("Ctrl+Shift+T")));
            QCOMPARE(lista(ilha.atalhos->shortcuts()), QStringList{"Meta+E = Gerenciador de arquivos"});
            QCOMPARE(lista(outra.atalhos->shortcuts()), lista(ilha.atalhos->shortcuts()));
        }
        SettingsStore listas(arquivoDasListas, listOptions());
        Ilha depois(arquivoNovo(), listas);
        QCOMPARE(lista(depois.atalhos->shortcuts()), QStringList{"Meta+E = Gerenciador de arquivos"});
        // Até 300 (mod: kMaxShortcuts, 54058).
        for (int i = 0; i < 305; ++i)
            depois.atalhos->add(QStringLiteral("F%1").arg(i), QString());
        QCOMPARE(depois.atalhos->shortcuts().size(), 300);
    }

    // Mod: MatchesSearch (43900): cada palavra, sem maiúsculas nem acentos, nas teclas ou no texto.
    void aCaixaFiltraPorTodasAsPalavras()
    {
        SettingsStore listas(QString(), listOptions());
        Ilha ilha(arquivoNovo(), listas);
        ilha.atalhos->add(QStringLiteral("Ctrl+S"), QStringLiteral("Salvar a seção"));
        ilha.atalhos->add(QStringLiteral("Meta+L"), QStringLiteral("Bloquear a tela"));
        QCOMPARE(lista(ilha.atalhos->shown(QStringLiteral("SECAO ctrl"))), QStringList{"Ctrl+S = Salvar a seção"});
        QCOMPARE(lista(ilha.atalhos->shown(QStringLiteral(" meta  tela "))), QStringList{"Meta+L = Bloquear a tela"});
        QCOMPARE(ilha.atalhos->shown(QStringLiteral("ctrl tela")).size(), 0);
        QCOMPARE(ilha.atalhos->shown(QString()).size(), 2);
    }

    // Mod: ParseShortcutsFile (54122), TidyKeys (54066) e o que volta do arquivo (54967-55002):
    // só os que faltam entram, e o aviso diz quantos.
    void importarUmArquivoComoOWhkdrc()
    {
        SettingsStore listas(QString(), listOptions());
        Ilha ilha(arquivoNovo(), listas);
        const QString arquivo = m_pasta.filePath(QStringLiteral("whkdrc"));
        QFile f(arquivo);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("\xEF\xBB\xBF.shell pwsh\r\n"
                "# focar\n"
                "[modo]\n"
                "alt + shift + h : komorebic move left # o comentário sai\n"
                "win + oem_minus : komorebic resize-axis horizontal decrease\n"
                "ctrl + left right : com espaço nas teclas, fora\n"
                "alt + q :\n"
                "  super+return:   abrir o terminal\n");
        f.close();
        ilha.atalhos->add(QStringLiteral("Alt+Shift+H"), QStringLiteral("komorebic move left"));
        ilha.atalhos->importFile(QUrl::fromLocalFile(arquivo));
        QCOMPARE(lista(ilha.atalhos->shortcuts()),
                 (QStringList{"Alt+Shift+H = komorebic move left", "Meta+- = komorebic resize-axis horizontal decrease",
                              "Meta+Enter = abrir o terminal"}));
        QCOMPARE(ilha.atalhos->importStatus(), QStringLiteral("2 atalhos importados"));
        ilha.atalhos->importFile(QUrl::fromLocalFile(m_pasta.filePath(QStringLiteral("não existe"))));
        QCOMPARE(ilha.atalhos->shortcuts().size(), 3);
    }

    // No Plasma, os atalhos globais do KGlobalAccel (o falso aqui) entram como o arquivo.
    void importarOsAtalhosDoPlasma()
    {
        SettingsStore listas(QString(), listOptions());
        Ilha ilha(arquivoNovo(), listas);
        ilha.plasma.plasmaShortcuts = {{QStringLiteral("Meta+E"), QStringLiteral("KWin: Mosaico")},
                                       {QStringLiteral("Ctrl+Alt+T"), QStringLiteral("Konsole: Abrir")}};
        ilha.atalhos->add(QStringLiteral("Meta+E"), QStringLiteral("KWin: Mosaico"));
        ilha.atalhos->importFromPlasma();
        QCOMPARE(lista(ilha.atalhos->shortcuts()), (QStringList{"Meta+E = KWin: Mosaico", "Ctrl+Alt+T = Konsole: Abrir"}));
        QCOMPARE(ilha.atalhos->importStatus(), QStringLiteral("1 atalhos importados"));
        // Sem o KGlobalAccel, nada muda e o aviso diz por quê.
        ilha.plasma.plasmaShortcutsMissing = true;
        ilha.atalhos->importFromPlasma();
        QCOMPARE(ilha.atalhos->shortcuts().size(), 2);
        QCOMPARE(ilha.atalhos->importStatus(), QStringLiteral("Os atalhos do Plasma não responderam"));
    }

    // O nome de cada tecla, como no teclado (mod: KeyName, 54293), com Meta no lugar de Win.
    void oNomeDasTeclas()
    {
        SettingsStore listas(QString(), listOptions());
        Ilha ilha(arquivoNovo(), listas);
        ShortcutsModel *a = ilha.atalhos;
        QCOMPARE(a->keyName(Qt::Key_Super_L), QStringLiteral("Meta"));
        QCOMPARE(a->keyName(Qt::Key_Meta), QStringLiteral("Meta"));
        QCOMPARE(a->keyName(Qt::Key_Control), QStringLiteral("Ctrl"));
        QCOMPARE(a->keyName(Qt::Key_AltGr), QStringLiteral("Alt"));
        QCOMPARE(a->keyName(Qt::Key_Left), QStringLiteral("←"));
        QCOMPARE(a->keyName(Qt::Key_Space), QStringLiteral("Espaço"));
        QCOMPARE(a->keyName(Qt::Key_Return), QStringLiteral("Enter"));
        QCOMPARE(a->keyName(Qt::Key_Escape), QStringLiteral("Esc"));
        QCOMPARE(a->keyName(Qt::Key_S), QStringLiteral("S"));
        QCOMPARE(a->keyName(Qt::Key_F11), QStringLiteral("F11"));
        QCOMPARE(a->keyName(Qt::Key_Delete), QStringLiteral("Del"));
        // Escritas (mod: Commit, 54703): sem espaço junto do "+".
        QCOMPARE(ShortcutsModel::tidyWritten(QStringLiteral("Ctrl + K,  Ctrl +S  ")), QStringLiteral("Ctrl+K,  Ctrl+S"));
    }
};

ILHA_TEST_MAIN(TesteAtalhos)
#include "teste_atalhos.moc"
