// A prateleira no modelo (mod: g_shelf, AddToShelf, PruneShelf e ShelfPanel, 67765-68575): o item
// só com a opção e com arquivos; o caminho guardado (o mais novo primeiro, o limite escolhido),
// num arquivo só dela, fora do backup, dos perfis e do Redefinir; ao abrir saem os que sumiram;
// arrastar para fora pergunta, copia ou move como as pastas; a bolha de texto no lugar da
// engrenagem. Arquivos de verdade, numa pasta temporária.
#include "aplicativo/lists_binding.h"
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "modelo/island_model.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QSignalSpy>
#include <QTemporaryDir>

class TestePrateleira : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        ShelfModel *prateleira = modelo.shelf();
        Ilha(const QString &arquivo, SettingsStore &daPrateleira) : opcoes(arquivo, padroesDoMod())
        {
            bindOptions(opcoes, modelo);
            bindShelf(daPrateleira, modelo);
            opcoes.setValue(QStringLiteral("islandNetwork"), 0);
            opcoes.setValue(QStringLiteral("islandVolume"), 0);
            opcoes.setValue(QStringLiteral("islandShelf"), 1);
        }
    };
    QString arquivoNovo(const char *nome = "ilharc")
    {
        static int n = 0;
        return m_pasta.filePath(QStringLiteral("%1%2").arg(QLatin1String(nome)).arg(++n));
    }
    // Um arquivo de verdade na pasta temporária.
    QString cria(const QString &nome)
    {
        const QString caminho = m_pasta.filePath(nome);
        QFile f(caminho);
        if (f.open(QIODevice::WriteOnly))
            f.write("x");
        return caminho;
    }
    static QList<QUrl> urls(const QStringList &caminhos)
    {
        QList<QUrl> saida;
        for (const QString &c : caminhos)
            saida << QUrl::fromLocalFile(c);
        return saida;
    }
    static QStringList nomes(const ShelfModel *p)
    {
        QStringList saida;
        for (const QVariant &v : p->files())
            saida << v.toMap().value(QStringLiteral("name")).toString();
        return saida;
    }

private slots:
    // Mod 101449 e 118582: o item só com a opção ligada e algo na prateleira; o clique abre o
    // painel, que fecha quando ela esvazia (FollowShelf, 75781).
    void oItemSoComArquivosEOPainelFechaVazio()
    {
        SettingsStore daPrateleira(QString(), shelfOptions());
        Ilha ilha(arquivoNovo(), daPrateleira);
        QVERIFY(!ilha.modelo.items().contains(QStringLiteral("shelf")));
        QVERIFY(ilha.modelo.shelfWanted());
        const QString a = cria(QStringLiteral("a.txt"));
        QCOMPARE(ilha.prateleira->add(urls({a})), 1);
        QVERIFY(ilha.modelo.items().contains(QStringLiteral("shelf")));
        ilha.modelo.clickItem(QStringLiteral("shelf"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("shelf"));
        ilha.prateleira->remove(a);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QVERIFY(!ilha.modelo.items().contains(QStringLiteral("shelf")));
        // Desligada: nem o item nem o painel.
        ilha.prateleira->add(urls({a}));
        ilha.modelo.clickItem(QStringLiteral("shelf"), 10);
        ilha.opcoes.setValue(QStringLiteral("islandShelf"), 0);
        QVERIFY(!ilha.modelo.items().contains(QStringLiteral("shelf")));
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QVERIFY(!ilha.modelo.shelfWanted());
    }

    // Mod: AddToShelf (67817) e Shelf (67791-67812): o mais novo primeiro, o repetido vem para a
    // frente, só o caminho; até o limite, e um limite menor tira os mais antigos.
    void guardaOCaminhoNoLimite()
    {
        const QString arquivo = arquivoNovo("ilhaprateleirarc");
        const QString a = cria(QStringLiteral("a.txt")), b = cria(QStringLiteral("b.png")), c = cria(QStringLiteral("c.pdf"));
        QDir().mkpath(m_pasta.filePath(QStringLiteral("pasta")));
        {
            SettingsStore daPrateleira(arquivo, shelfOptions());
            Ilha ilha(arquivoNovo(), daPrateleira);
            Ilha outra(arquivoNovo(), daPrateleira);
            QSignalSpy chegaram(ilha.prateleira, &ShelfModel::added);
            QCOMPARE(ilha.prateleira->add(urls({a, b})), 2);
            QCOMPARE(chegaram.count(), 1);
            QCOMPARE(nomes(ilha.prateleira), (QStringList{"b.png", "a.txt"}));
            QCOMPARE(ilha.prateleira->add(urls({a, m_pasta.filePath(QStringLiteral("pasta"))})), 2);
            QCOMPARE(nomes(ilha.prateleira), (QStringList{"pasta", "a.txt", "b.png"}));
            QVERIFY(ilha.prateleira->files().first().toMap().value(QStringLiteral("folderItem")).toBool());
            QCOMPARE(ilha.prateleira->files().at(1).toMap().value(QStringLiteral("folder")).toString(), m_pasta.path());
            // O que não é arquivo daqui não entra: endereço da web, caminho com quebra de linha ou
            // longo demais (kShelfPathMost, 67774).
            QCOMPARE(ilha.prateleira->add({QUrl(QStringLiteral("https://kde.org/")),
                                           QUrl::fromLocalFile(QStringLiteral("/tmp/um\nnome")),
                                           QUrl::fromLocalFile(QStringLiteral("/") + QString(1100, u'x'))}),
                     0);
            QCOMPARE(nomes(outra.prateleira), nomes(ilha.prateleira));
            // Até 5 (kShelfLimits[0]): os mais antigos saem.
            ilha.opcoes.setValue(QStringLiteral("islandShelfLimit"), 0);
            QStringList muitos;
            for (int i = 0; i < 7; ++i)
                muitos << cria(QStringLiteral("n%1").arg(i));
            ilha.prateleira->add(urls(muitos));
            QCOMPARE(nomes(ilha.prateleira), (QStringList{"n6", "n5", "n4", "n3", "n2"}));
            ilha.prateleira->add(urls({c}));
            QCOMPARE(ilha.prateleira->count(), 5);
            QCOMPARE(nomes(ilha.prateleira).first(), QStringLiteral("c.pdf"));
        }
        // Guardado: um caminho por linha.
        SettingsStore daPrateleira(arquivo, shelfOptions());
        QCOMPARE(daPrateleira.value(QStringLiteral("shelf")).toString().split(u'\n').size(), 5);
        Ilha depois(arquivoNovo(), daPrateleira);
        QCOMPARE(nomes(depois.prateleira).first(), QStringLiteral("c.pdf"));
        // 10 por padrão (kShelfLimitNormal, 27804).
        QCOMPARE(depois.prateleira->limit(), 10);
    }

    // Mod 67769 e kBackupValues (99011): a prateleira não vai a perfil, backup nem Redefinir.
    void foraDoBackupDosPerfisEDoRedefinir()
    {
        const QString chave = QStringLiteral("shelf");
        for (const OptionSpec &o : padroesDoMod())
            QVERIFY(o.key != chave);
        for (const OptionSpec &o : listOptions())
            QVERIFY(o.key != chave);
        QVERIFY(!profileKeys().contains(chave));
        QVERIFY(!resetKeys().contains(chave));
        QVERIFY(shelfFile() != listsFile());
    }

    // Mod: OnOpen e PruneShelf (68035, 67856): ao abrir saem os que sumiram do lugar; sem
    // nenhum, o painel fica aberto e vazio (AfterPrune, 75796), sem o item na pílula.
    void abrirTiraOsQueSumiram()
    {
        SettingsStore daPrateleira(QString(), shelfOptions());
        Ilha ilha(arquivoNovo(), daPrateleira);
        const QString a = cria(QStringLiteral("fica.txt")), b = cria(QStringLiteral("some.txt"));
        ilha.prateleira->add(urls({a, b}));
        QFile::remove(b);
        ilha.modelo.clickItem(QStringLiteral("shelf"), 10);
        QCOMPARE(nomes(ilha.prateleira), QStringList{"fica.txt"});
        QCOMPARE(daPrateleira.value(QStringLiteral("shelf")).toString(), a);
        ilha.modelo.closePanel();
        QFile::remove(a);
        ilha.modelo.clickItem(QStringLiteral("shelf"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("shelf"));
        QCOMPARE(ilha.prateleira->count(), 0);
        QVERIFY(!ilha.modelo.items().contains(QStringLiteral("shelf")));
    }

    // Mod: Draw (68109-68125): a miniatura do cache (só a que diz ser deste arquivo nesta data),
    // a própria foto, ou o ícone do tipo; sem islandFolderThumbnails, só o ícone.
    void aMiniaturaOuOIcone()
    {
        SettingsStore daPrateleira(QString(), shelfOptions());
        Ilha ilha(arquivoNovo(), daPrateleira);
        ilha.prateleira->setThumbnailRoot(m_pasta.filePath(QStringLiteral("cache")));
        QVERIFY(QDir().mkpath(m_pasta.filePath(QStringLiteral("cache/normal"))));
        const QString filme = cria(QStringLiteral("filme.mp4")), velho = cria(QStringLiteral("velho.mp4"));
        QImage foto(8, 8, QImage::Format_RGB32);
        foto.fill(Qt::red);
        const QString png = m_pasta.filePath(QStringLiteral("foto.png"));
        QVERIFY(foto.save(png));
        auto miniatura = [&](const QString &caminho, qint64 mtime) {
            const QByteArray uri = QUrl::fromLocalFile(caminho).toEncoded();
            const QString arquivo = m_pasta.filePath(QStringLiteral("cache/normal/"))
                + QString::fromLatin1(QCryptographicHash::hash(uri, QCryptographicHash::Md5).toHex()) + QLatin1String(".png");
            QImage pequena = foto;
            pequena.setText(QStringLiteral("Thumb::URI"), QString::fromUtf8(uri));
            pequena.setText(QStringLiteral("Thumb::MTime"), QString::number(mtime));
            pequena.save(arquivo);
            return arquivo;
        };
        const QString certa = miniatura(filme, QFileInfo(filme).lastModified().toSecsSinceEpoch());
        miniatura(velho, 1);
        ilha.prateleira->add(urls({filme, velho, png}));
        auto campo = [&](const QString &nome, const char *qual) {
            for (const QVariant &v : ilha.prateleira->files())
                if (v.toMap().value(QStringLiteral("name")).toString() == nome)
                    return v.toMap().value(QLatin1String(qual));
            return QVariant();
        };
        QCOMPARE(campo(QStringLiteral("filme.mp4"), "thumb").toUrl(), QUrl::fromLocalFile(certa));
        QCOMPARE(campo(QStringLiteral("velho.mp4"), "thumb").toUrl(), QUrl());
        QCOMPARE(campo(QStringLiteral("velho.mp4"), "icon").toString().isEmpty(), false);
        QCOMPARE(campo(QStringLiteral("foto.png"), "thumb").toUrl(), QUrl::fromLocalFile(png));
        ilha.opcoes.setValue(QStringLiteral("islandFolderThumbnails"), 0);
        QCOMPARE(campo(QStringLiteral("filme.mp4"), "thumb").toUrl(), QUrl());
    }

    // Mod: DragOut (68365-68414): copiado ou movido como escolhido; movido, ou sumido do lugar,
    // sai da prateleira. O painel aberto pelo mouse parado fica enquanto o arquivo sai (68051).
    void arrastarParaFora()
    {
        SettingsStore daPrateleira(QString(), shelfOptions());
        Ilha ilha(arquivoNovo(), daPrateleira);
        ilha.opcoes.setValue(QStringLiteral("islandFolderDrag"), 1);
        const QString a = cria(QStringLiteral("um.txt")), b = cria(QStringLiteral("dois.txt"));
        ilha.prateleira->add(urls({a, b}));
        ilha.opcoes.setValue(QStringLiteral("islandHoverOpen"), 1);
        ilha.modelo.hoverItem(QStringLiteral("shelf"), 10);
        ilha.modelo.advanceTime(0.5);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("shelf"));
        QVERIFY(ilha.modelo.panelQuiet());
        ilha.modelo.hoverItem(QString(), 0);

        QSignalSpy pedidos(ilha.prateleira, &ShelfModel::dragRequested);
        ilha.prateleira->startDrag(a);
        QCOMPARE(pedidos.count(), 1);
        QCOMPARE(pedidos.at(0).at(0).toString(), a);
        QCOMPARE(pedidos.at(0).at(1).toInt(), int(Qt::CopyAction));
        QVERIFY(ilha.prateleira->dragging());
        ilha.modelo.advanceTime(2);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("shelf"));
        ilha.prateleira->dragDone(Qt::CopyAction);
        QVERIFY(!ilha.prateleira->dragging());
        QCOMPARE(ilha.prateleira->count(), 2);
        ilha.modelo.advanceTime(1);
        QCOMPARE(ilha.modelo.openPanel(), QString());

        // Movidos: o app que recebe tira do lugar, e ele sai da prateleira.
        ilha.opcoes.setValue(QStringLiteral("islandFolderDrag"), 2);
        ilha.prateleira->startDrag(b);
        QCOMPARE(pedidos.last().at(1).toInt(), int(Qt::MoveAction));
        ilha.prateleira->dragDone(Qt::MoveAction);
        QCOMPARE(nomes(ilha.prateleira), QStringList{"um.txt"});
        // Copiado, mas sumiu do lugar mesmo assim: sai também.
        ilha.opcoes.setValue(QStringLiteral("islandFolderDrag"), 1);
        ilha.prateleira->startDrag(a);
        QFile::remove(a);
        ilha.prateleira->dragDone(Qt::CopyAction);
        QCOMPARE(ilha.prateleira->count(), 0);
        // Já sumido ao começar: sai sem arrasto (68396).
        const QString c = cria(QStringLiteral("tres.txt"));
        ilha.prateleira->add(urls({c}));
        QFile::remove(c);
        const qsizetype antes = pedidos.count();
        ilha.prateleira->startDrag(c);
        QCOMPARE(pedidos.count(), antes);
        QCOMPARE(ilha.prateleira->count(), 0);
    }

    // Mod 68373-68380 e 68274-68292, com islandFolderDrag (43240): 0 pergunta e lembra (nas
    // configurações), 3 pergunta sempre e vale só para o próximo.
    void aPerguntaComoNasPastas()
    {
        SettingsStore daPrateleira(QString(), shelfOptions());
        Ilha ilha(arquivoNovo(), daPrateleira);
        const QString a = cria(QStringLiteral("p.txt"));
        ilha.prateleira->add(urls({a}));
        QSignalSpy pedidos(ilha.prateleira, &ShelfModel::dragRequested);
        ilha.prateleira->startDrag(a);
        QVERIFY(ilha.prateleira->asking());
        QVERIFY(ilha.prateleira->askRemember());
        QCOMPARE(pedidos.count(), 0);
        ilha.prateleira->answer(2);
        QVERIFY(!ilha.prateleira->asking());
        QCOMPARE(ilha.opcoes.value(QStringLiteral("islandFolderDrag")).toInt(), 2);
        ilha.prateleira->startDrag(a);
        QCOMPARE(pedidos.last().at(1).toInt(), int(Qt::MoveAction));
        ilha.prateleira->dragDone(Qt::IgnoreAction);

        ilha.opcoes.setValue(QStringLiteral("islandFolderDrag"), 3);
        ilha.prateleira->startDrag(a);
        QVERIFY(ilha.prateleira->asking());
        QVERIFY(!ilha.prateleira->askRemember());
        ilha.prateleira->answer(1);
        QCOMPARE(ilha.opcoes.value(QStringLiteral("islandFolderDrag")).toInt(), 3);
        ilha.prateleira->startDrag(a);
        QCOMPARE(pedidos.last().at(1).toInt(), int(Qt::CopyAction));
        ilha.prateleira->dragDone(Qt::CopyAction);
        ilha.prateleira->startDrag(a);
        QVERIFY(ilha.prateleira->asking());
        // Reaberto, sem a pergunta (OnOpen, 68042).
        ilha.modelo.clickItem(QStringLiteral("shelf"), 10);
        QVERIFY(!ilha.prateleira->asking());
    }

    // Mod 68306-68311: o clique abre o arquivo e fecha o painel.
    void oCliqueAbreEFecha()
    {
        SettingsStore daPrateleira(QString(), shelfOptions());
        Ilha ilha(arquivoNovo(), daPrateleira);
        const QString a = cria(QStringLiteral("abre.txt"));
        ilha.prateleira->add(urls({a}));
        ilha.modelo.clickItem(QStringLiteral("shelf"), 10);
        QSignalSpy abertos(ilha.prateleira, &ShelfModel::openRequested);
        ilha.prateleira->open(a);
        QCOMPARE(abertos.count(), 1);
        QCOMPARE(abertos.at(0).at(0).toUrl(), QUrl::fromLocalFile(a));
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QCOMPARE(ilha.prateleira->count(), 1);
    }

    // Mod: ShowTextBubble (110250) e HideShelfBubble (117569): 1,6 s e depois 0,25 s esmaecendo;
    // escondida só se o texto é o dela.
    void aBolhaDeTexto()
    {
        SettingsStore daPrateleira(QString(), shelfOptions());
        Ilha ilha(arquivoNovo(), daPrateleira);
        IslandPart &parte = ilha.modelo;
        parte.showTextBubble(QStringLiteral("Solte"));
        QVERIFY(parte.textBubbleShown());
        ilha.modelo.advanceTime(1.5);
        QVERIFY(parte.textBubbleShown());
        ilha.modelo.advanceTime(0.2);
        QVERIFY(!parte.textBubbleShown());
        QCOMPARE(parte.textBubble(), QStringLiteral("Solte"));
        ilha.modelo.advanceTime(0.3);
        QCOMPARE(parte.textBubble(), QString());
        parte.showTextBubble(QStringLiteral("Solte"));
        parte.hideTextBubble(QStringLiteral("outro"));
        QVERIFY(parte.textBubbleShown());
        parte.hideTextBubble(QStringLiteral("Solte"));
        QVERIFY(!parte.textBubbleShown());
        ilha.modelo.advanceTime(0.3);
        QCOMPARE(parte.textBubble(), QString());
    }
};

ILHA_TEST_MAIN(TestePrateleira)
#include "teste_prateleira.moc"
