// A lixeira no modelo (mod: RecycleBinPanel, RecycleBinShown e RecycleBinText, 62549-62855 e
// 60495-60556; o item, 105931; a roda e o clique, 118567): o item entra na pílula a partir do
// tamanho escolhido, a contagem e o tamanho seguem a lixeira, abrir pede o trash:/ ao aplicativo
// e esvaziar só vem depois da confirmação (o segundo clique, dentro de 4 s). A lixeira é uma
// pasta temporária (TrashSource com as pastas dadas): nenhum teste lê, esvazia ou abre a de
// verdade, e o teste confere que a pessoal do usuário nem é a destes.
#include "aplicativo/options_binding.h"
#include "aplicativo/recycle_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "modelo/island_model.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>

class TesteLixeira : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    QString m_raiz;
    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        RecycleBinModel *lixeira = modelo.recycleBin();
        explicit Ilha(const QString &arquivo) : opcoes(arquivo, padroesDoMod())
        {
            bindOptions(opcoes, modelo);
            opcoes.setValue(QStringLiteral("islandNetwork"), 0);
            opcoes.setValue(QStringLiteral("islandVolume"), 0);
            opcoes.setValue(QStringLiteral("islandRecycleBin"), 1);
            lixeira->setDelays(300, 300);
        }
    };
    QString arquivoNovo()
    {
        static int n = 0;
        return m_pasta.filePath(QStringLiteral("ilharc%1").arg(++n));
    }
    void joga(const QString &nome, int bytes)
    {
        QDir().mkpath(m_raiz + QLatin1String("/files"));
        QDir().mkpath(m_raiz + QLatin1String("/info"));
        QFile arquivo(m_raiz + QLatin1String("/files/") + nome);
        QVERIFY(arquivo.open(QIODevice::WriteOnly));
        arquivo.write(QByteArray(bytes, 'x'));
        QFile info(m_raiz + QLatin1String("/info/") + nome + QLatin1String(".trashinfo"));
        QVERIFY(info.open(QIODevice::WriteOnly));
        info.write("[Trash Info]\n");
    }
    int quantosArquivos() const { return int(QDir(m_raiz + QLatin1String("/files")).entryList(QDir::AllEntries | QDir::NoDotAndDotDot).size()); }

private slots:
    void init()
    {
        QDir(m_pasta.filePath(QStringLiteral("lixeira"))).removeRecursively();
        m_raiz = m_pasta.filePath(QStringLiteral("lixeira"));
        // A lixeira pessoal do usuário não é a destes testes.
        qputenv("XDG_DATA_HOME", m_pasta.filePath(QStringLiteral("dados")).toUtf8());
        QCOMPARE(TrashSource::homeRoot(), m_pasta.filePath(QStringLiteral("dados/Trash")));
    }

    void oItemSoApareceLigadoEComOTamanhoEscolhido()
    {
        Ilha ilha(arquivoNovo());
        // Sempre (o padrão do mod: 0 MB), mesmo vazia (60515: 0 >= 0).
        QVERIFY(ilha.modelo.items().contains(QStringLiteral("recycleBin")));
        ilha.opcoes.setValue(QStringLiteral("islandRecycleBin"), 0);
        QVERIFY(!ilha.modelo.items().contains(QStringLiteral("recycleBin")));
        ilha.opcoes.setValue(QStringLiteral("islandRecycleBin"), 1);
        QVERIFY(ilha.modelo.items().contains(QStringLiteral("recycleBin")));

        // 100 MB: só a partir dele (kRecycleMinMegabytes: 0, 100, 500, 1024, 5120).
        ilha.opcoes.setValue(QStringLiteral("islandRecycleMinSize"), 1);
        QVERIFY(!ilha.modelo.items().contains(QStringLiteral("recycleBin")));
        ilha.lixeira->setContents(3, 99 * 1024);
        QVERIFY(!ilha.modelo.items().contains(QStringLiteral("recycleBin")));
        ilha.lixeira->setContents(3, 100 * 1024);
        QVERIFY(ilha.modelo.items().contains(QStringLiteral("recycleBin")));
        // 500 MB, 1 GB e 5 GB: com 600 MB só o de 100 e o de 500 mostram.
        ilha.lixeira->setContents(7, 600 * 1024);
        ilha.opcoes.setValue(QStringLiteral("islandRecycleMinSize"), 2);
        QVERIFY(ilha.modelo.items().contains(QStringLiteral("recycleBin")));
        ilha.opcoes.setValue(QStringLiteral("islandRecycleMinSize"), 3);
        QVERIFY(!ilha.modelo.items().contains(QStringLiteral("recycleBin")));
        ilha.opcoes.setValue(QStringLiteral("islandRecycleMinSize"), 4);
        ilha.lixeira->setContents(7, 5 * 1024 * 1024);
        QVERIFY(ilha.modelo.items().contains(QStringLiteral("recycleBin")));
        // Fora da lista, o mais perto (98272).
        ilha.opcoes.setValue(QStringLiteral("islandRecycleMinSize"), 99);
        QVERIFY(ilha.modelo.items().contains(QStringLiteral("recycleBin")));
        ilha.lixeira->setContents(0, 0);
        QVERIFY(!ilha.modelo.items().contains(QStringLiteral("recycleBin")));
    }

    void oPainelFechaQuandoOItemSai()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcoes.setValue(QStringLiteral("islandRecycleMinSize"), 1);
        ilha.lixeira->setContents(2, 200 * 1024);
        ilha.modelo.clickItem(QStringLiteral("recycleBin"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("recycleBin"));
        ilha.lixeira->setContents(0, 0);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        // Desligar a opção também o fecha.
        ilha.lixeira->setContents(2, 200 * 1024);
        ilha.modelo.clickItem(QStringLiteral("recycleBin"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("recycleBin"));
        ilha.opcoes.setValue(QStringLiteral("islandRecycleBin"), 0);
        QCOMPARE(ilha.modelo.openPanel(), QString());
    }

    void aContagemEOTextoComoNoMod()
    {
        // RecycleBinText (60543): "Vazia", "1 item" e "N itens · tamanho".
        QCOMPARE(RecycleBinModel::describe(0, 0), QStringLiteral("Vazia"));
        QCOMPARE(RecycleBinModel::describe(1, 0), QString::fromUtf8("1 item · 0 bytes"));
        QCOMPARE(RecycleBinModel::describe(12, 300), QString::fromUtf8("12 itens · 300 KB"));
        const QString locale = QString::fromUtf8("%1 itens · %2 MB");
        QVERIFY(RecycleBinModel::describe(2, 1536).startsWith(QString::fromUtf8("2 itens · 1")));
        QVERIFY(RecycleBinModel::describe(2, 1536).endsWith(QStringLiteral("MB")));
        QVERIFY(RecycleBinModel::describe(5, 1536 * 1024).endsWith(QStringLiteral("GB")));
        Q_UNUSED(locale)

        Ilha ilha(arquivoNovo());
        // Ainda não contada: nada sob o título (62638), e a dica só com o nome.
        QCOMPARE(ilha.lixeira->items(), -1);
        QCOMPARE(ilha.lixeira->text(), QString());
        QCOMPARE(ilha.lixeira->tip(), QStringLiteral("Lixeira"));
        QCOMPARE(ilha.lixeira->count(), QString());
        ilha.lixeira->setContents(12, 300);
        QCOMPARE(ilha.lixeira->count(), QStringLiteral("12")); // a contagem ao lado do ícone (102085)
        QCOMPARE(ilha.lixeira->text(), QString::fromUtf8("12 itens · 300 KB"));
        QCOMPARE(ilha.lixeira->tip(), QString::fromUtf8("Lixeira\n12 itens · 300 KB"));
        ilha.lixeira->setContents(0, 0);
        QCOMPARE(ilha.lixeira->count(), QString()); // vazia: nada ao lado
        QCOMPARE(ilha.lixeira->text(), QStringLiteral("Vazia"));
        QVERIFY(!ilha.lixeira->canEmpty()); // 62690
    }

    void aContagemSegueALixeiraEOTamanhoAMuda()
    {
        Ilha ilha(arquivoNovo());
        TrashSource fonte({m_raiz});
        bindRecycleBin(fonte, ilha.modelo);
        bindRecycleWatch(ilha.opcoes, fonte);
        QTRY_COMPARE(ilha.lixeira->items(), 0);
        joga(QStringLiteral("a.txt"), 2048);
        joga(QStringLiteral("b.txt"), 1024);
        QTRY_COMPARE_WITH_TIMEOUT(ilha.lixeira->items(), 2, 5000);
        QCOMPARE(ilha.lixeira->kilobytes(), 3);
        QCOMPARE(ilha.lixeira->count(), QStringLiteral("2"));
        // Esvaziada por fora (outro app): a vigia vê e a contagem volta a zero.
        QFile::remove(m_raiz + QLatin1String("/files/a.txt"));
        QFile::remove(m_raiz + QLatin1String("/files/b.txt"));
        QTRY_COMPARE_WITH_TIMEOUT(ilha.lixeira->items(), 0, 5000);
        // A opção desligada: a fonte deixa de vigiar (101980).
        ilha.opcoes.setValue(QStringLiteral("islandRecycleBin"), 0);
        joga(QStringLiteral("c.txt"), 1024);
        QTest::qWait(TrashSource::kSettleMs + 400);
        QCOMPARE(ilha.lixeira->items(), 0);
    }

    void abrirPedeOTrashEOPainelFecha()
    {
        Ilha ilha(arquivoNovo());
        QSignalSpy abrir(ilha.lixeira, &RecycleBinModel::openRequested);
        ilha.modelo.clickItem(QStringLiteral("recycleBin"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("recycleBin"));
        ilha.lixeira->open();
        QCOMPARE(abrir.size(), 1);
        QCOMPARE(abrir.last().at(0).toUrl(), QUrl(QStringLiteral("trash:/")));
        QCOMPARE(ilha.modelo.openPanel(), QString()); // Close() antes do ShellExecute (62722)
    }

    void oPainelAbrindoPedeUmaContagemNova()
    {
        Ilha ilha(arquivoNovo());
        QSignalSpy conta(ilha.lixeira, &RecycleBinModel::countRequested);
        ilha.modelo.clickItem(QStringLiteral("recycleBin"), 10); // 118572
        QCOMPARE(conta.size(), 1);
        // O botão da Central de controle abre o mesmo painel (mod 40538).
        ilha.modelo.closePanel();
        ilha.modelo.openFromControlCenter(QStringLiteral("recycleBin"));
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("recycleBin"));
    }

    void esvaziarSoDepoisDaConfirmacao()
    {
        Ilha ilha(arquivoNovo());
        TrashSource fonte({m_raiz});
        bindRecycleBin(fonte, ilha.modelo);
        joga(QStringLiteral("a.txt"), 100);
        joga(QStringLiteral("b.txt"), 100);
        fonte.recount();
        QTRY_COMPARE(ilha.lixeira->items(), 2);
        QSignalSpy pedido(ilha.lixeira, &RecycleBinModel::emptyRequested);

        // O primeiro clique só pergunta: nada é apagado (62731).
        ilha.modelo.clickItem(QStringLiteral("recycleBin"), 10);
        ilha.lixeira->emptyClicked();
        QVERIFY(ilha.lixeira->asking());
        QVERIFY(!ilha.lixeira->emptying());
        QCOMPARE(pedido.size(), 0);
        QCOMPARE(quantosArquivos(), 2);
        // Sem o segundo clique a pergunta some sozinha (kAskMs) e nada foi apagado.
        QTRY_VERIFY(!ilha.lixeira->asking());
        QCOMPARE(pedido.size(), 0);
        QCOMPARE(quantosArquivos(), 2);

        // Pergunta e confirma: esvazia.
        ilha.lixeira->emptyClicked();
        QVERIFY(ilha.lixeira->asking());
        ilha.lixeira->emptyClicked();
        QVERIFY(!ilha.lixeira->asking());
        QVERIFY(ilha.lixeira->emptying());
        QCOMPARE(ilha.lixeira->text(), QStringLiteral("Esvaziando…"));
        QVERIFY(!ilha.lixeira->canEmpty()); // não esvazia duas vezes (62727)
        QSignalSpy bem(ilha.lixeira, &RecycleBinModel::emptiedOk);
        QTRY_VERIFY(!ilha.lixeira->emptying());
        QCOMPARE(bem.size(), 1);
        QCOMPARE(pedido.size(), 1);
        QCOMPARE(quantosArquivos(), 0);
        QVERIFY(!ilha.lixeira->failed());
        QVERIFY(ilha.lixeira->justDone());
        QCOMPARE(ilha.lixeira->text(), QString::fromUtf8("✓ Esvaziada"));
        // Alguns segundos dizendo, e volta ao que tem (kDoneMs, 62796).
        QTRY_VERIFY(!ilha.lixeira->justDone());
        QTRY_COMPARE(ilha.lixeira->items(), 0);
        QCOMPARE(ilha.lixeira->text(), QStringLiteral("Vazia"));
        // Vazia, o botão não faz nada (62727).
        ilha.lixeira->emptyClicked();
        QVERIFY(!ilha.lixeira->asking());
    }

    void quandoNaoDaParaEsvaziarDiz()
    {
        Ilha ilha(arquivoNovo());
        ilha.lixeira->setContents(3, 10);
        ilha.lixeira->emptyClicked();
        ilha.lixeira->emptyClicked();
        QVERIFY(ilha.lixeira->emptying());
        ilha.lixeira->emptyFinished(false); // WM_APP_RECYCLE_EMPTIED sem sucesso (62767)
        QVERIFY(ilha.lixeira->failed());
        QCOMPARE(ilha.lixeira->text(), QString::fromUtf8("Não deu para esvaziar"));
        QVERIFY(ilha.lixeira->canEmpty()); // dá para tentar de novo
        // O painel abrindo de novo apaga o aviso (OnOpen, 62587).
        ilha.lixeira->panelOpened();
        QVERIFY(!ilha.lixeira->failed());
    }

    void aPerguntaSomeComOPainelFechado()
    {
        Ilha ilha(arquivoNovo());
        ilha.lixeira->setDelays(60000, 60000);
        ilha.lixeira->setContents(1, 1);
        ilha.modelo.clickItem(QStringLiteral("recycleBin"), 10);
        ilha.lixeira->emptyClicked();
        QVERIFY(ilha.lixeira->asking());
        ilha.modelo.closePanel(); // OnClose (62594)
        QVERIFY(!ilha.lixeira->asking());
    }
};

ILHA_TEST_MAIN(TesteLixeira)
#include "teste_lixeira.moc"
