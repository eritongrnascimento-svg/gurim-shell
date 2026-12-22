// Os papéis de parede no modelo (mod: ListWallpapers, WallpaperPanel e Island::ChangeWallpaper e
// StepWallpaper, 72353-73389 e 111390-111450): o item e o painel com a opção; as imagens da pasta
// na ordem do gerenciador de arquivos, em páginas de 12; a escolhida e a da roda pedidas ao
// aplicativo, uma troca de cada vez; a pasta guardada como no mod (no backup, fora dos perfis e
// do Redefinir). Nenhum papel de parede de verdade muda aqui: só o pedido. Arquivos numa pasta
// temporária.
#include "aplicativo/options_binding.h"
#include "aplicativo/wallpaper_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "modelo/island_model.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

class TestePapeisDeParede : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        WallpapersModel *papeis = modelo.wallpapers();
        explicit Ilha(const QString &arquivo) : opcoes(arquivo, padroesDoMod())
        {
            bindOptions(opcoes, modelo);
            bindWallpapers(opcoes, modelo);
            opcoes.setValue(QStringLiteral("islandNetwork"), 0);
            opcoes.setValue(QStringLiteral("islandVolume"), 0);
            opcoes.setValue(QStringLiteral("islandWallpaper"), 1);
        }
    };
    QString arquivoNovo()
    {
        static int n = 0;
        return m_pasta.filePath(QStringLiteral("ilharc%1").arg(++n));
    }
    // Uma pasta nova com estes arquivos (vazios: a lista só olha o nome).
    QString pastaCom(const QStringList &nomes)
    {
        static int n = 0;
        const QString pasta = m_pasta.filePath(QStringLiteral("fotos%1").arg(++n));
        QDir().mkpath(pasta);
        for (const QString &nome : nomes) {
            if (nome.endsWith(u'/')) {
                QDir().mkpath(pasta + u'/' + nome);
                continue;
            }
            QFile f(pasta + u'/' + nome);
            if (f.open(QIODevice::WriteOnly))
                f.write("x");
        }
        return pasta;
    }
    static QStringList nomes(const QStringList &caminhos)
    {
        QStringList saida;
        for (const QString &c : caminhos)
            saida << c.section(u'/', -1);
        return saida;
    }
    static QStringList nomesDaPagina(const WallpapersModel *p)
    {
        QStringList saida;
        for (const QVariant &v : p->pictures())
            saida << v.toMap().value(QStringLiteral("name")).toString();
        return saida;
    }

private slots:
    // Mod 72361-72404: só as imagens (os tipos do mod e os demais que o Qt lê; sem diferença de maiúsculas), sem pastas,
    // na ordem do Explorador (os números pelo valor: "2" antes de "10").
    void listaAsImagensNaOrdemDoGerenciador()
    {
        const QString pasta = pastaCom({QStringLiteral("foto10.jpg"), QStringLiteral("foto2.PNG"), QStringLiteral("b.webp"),
                                        QStringLiteral("a.jfif"), QStringLiteral("c.bmp"), QStringLiteral("d.jpeg"),
                                        QStringLiteral("leia.txt"), QStringLiteral("e.svg"), QStringLiteral("f.tiff"), QStringLiteral("dentro.jpg/")});
        QCOMPARE(nomes(WallpapersModel::list(pasta)),
                 (QStringList{"a.jfif", "b.webp", "c.bmp", "d.jpeg", "f.tiff", "foto2.PNG", "foto10.jpg"}));
        QCOMPARE(WallpapersModel::list(pasta).first(), pasta + QStringLiteral("/a.jfif"));
        QVERIFY(WallpapersModel::list(QString()).isEmpty());
        QVERIFY(WallpapersModel::list(m_pasta.filePath(QStringLiteral("nao-existe"))).isEmpty());
    }

    // Mod: kWallpaperMax (72363): até 300.
    void ateTrezentas()
    {
        QStringList muitas;
        for (int i = 0; i < 310; ++i)
            muitas << QStringLiteral("f%1.jpg").arg(i);
        const QStringList lista = WallpapersModel::list(pastaCom(muitas));
        QCOMPARE(lista.size(), 300);
        QCOMPARE(nomes(lista).first(), QStringLiteral("f0.jpg"));
        QCOMPARE(nomes(lista).last(), QStringLiteral("f299.jpg"));
    }

    // Mod 105792 e 118606: o item com a opção, e o clique abre o painel; a Central também
    // (ControlId::Wallpaper, 40530 e 41159). Desligada, o item sai e o painel fecha.
    void oItemEOPainelComAOpcao()
    {
        Ilha ilha(arquivoNovo());
        QVERIFY(ilha.modelo.items().contains(QStringLiteral("wallpaper")));
        ilha.modelo.clickItem(QStringLiteral("wallpaper"), 10);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("wallpaper"));
        ilha.opcoes.setValue(QStringLiteral("islandWallpaper"), 0);
        QVERIFY(!ilha.modelo.items().contains(QStringLiteral("wallpaper")));
        QCOMPARE(ilha.modelo.openPanel(), QString());
        ilha.modelo.openFromControlCenter(QStringLiteral("wallpaper"));
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("wallpaper"));
    }

    // Mod: OnOpen e Read (72975, 73058), OnWheel (73008), OnMouseUp (73280) e ChangeWallpaper
    // (111392): a pasta guardada lida ao abrir, 12 por página, a roda vira as páginas; o clique
    // fecha o painel e pede a troca com a transição escolhida; outra só depois de acabar.
    void oPainelLePaginaEEscolhe()
    {
        Ilha ilha(arquivoNovo());
        QStringList fotos;
        for (int i = 1; i <= 14; ++i)
            fotos << QStringLiteral("f%1.png").arg(i);
        const QString pasta = pastaCom(fotos);
        ilha.opcoes.setValue(QStringLiteral("wallpaperFolder"), pasta);
        QCOMPARE(ilha.papeis->transition(), int(WallpapersModel::Circle)); // o padrão do mod (121013)
        ilha.opcoes.setValue(QStringLiteral("islandWallpaperTransition"), 2);
        QCOMPARE(ilha.papeis->transition(), int(WallpapersModel::Slide));

        ilha.modelo.clickItem(QStringLiteral("wallpaper"), 10);
        QTRY_COMPARE(ilha.papeis->count(), 14);
        QVERIFY(!ilha.papeis->loading());
        QCOMPARE(ilha.papeis->folderName(), pasta.section(u'/', -1));
        QCOMPARE(ilha.papeis->pageCount(), 2);
        QCOMPARE(nomesDaPagina(ilha.papeis).size(), 12);
        QCOMPARE(nomesDaPagina(ilha.papeis).first(), QStringLiteral("f1.png"));
        // A própria imagem como miniatura, sem uma no cache.
        QCOMPARE(ilha.papeis->pictures().first().toMap().value(QStringLiteral("thumb")).toUrl(),
                 QUrl::fromLocalFile(pasta + QStringLiteral("/f1.png")));
        // Para baixo, a próxima; não passa da última nem volta antes da primeira.
        QVERIFY(ilha.papeis->turnPage(-120));
        QCOMPARE(nomesDaPagina(ilha.papeis), (QStringList{"f13.png", "f14.png"}));
        QVERIFY(!ilha.papeis->turnPage(-120));
        QVERIFY(ilha.papeis->turnPage(120));
        QVERIFY(!ilha.papeis->turnPage(120));
        QVERIFY(ilha.papeis->turnPage(-120));

        QSignalSpy pedidos(ilha.papeis, &WallpapersModel::changeRequested);
        ilha.papeis->choose(5); // fora da página: nada
        QCOMPARE(pedidos.count(), 0);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("wallpaper"));
        ilha.papeis->choose(1);
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QCOMPARE(pedidos.count(), 1);
        QCOMPARE(pedidos.at(0).at(0).toString(), pasta + QStringLiteral("/f14.png"));
        QCOMPARE(pedidos.at(0).at(1).toInt(), int(WallpapersModel::Slide));
        // Uma de cada vez: a roda durante a troca não pede outra.
        ilha.modelo.wheelWallpaper(1, 10);
        QCOMPARE(pedidos.count(), 1);
        ilha.papeis->changeDone();
        // Depois dela, a roda segue da escolhida e dá a volta (mod 111445).
        ilha.modelo.wheelWallpaper(1, 10);
        QCOMPARE(pedidos.count(), 2);
        QCOMPARE(nomes({pedidos.at(1).at(0).toString()}), QStringList{"f1.png"});
    }

    // Mod: StepWallpaper e WM_APP_WALLPAPER_LIST (111428, 118920): a primeira vez a pasta é lida;
    // para baixo começa pela primeira, para cima pela última; sem imagens, abre o painel.
    void aRodaNoItem()
    {
        {
            Ilha ilha(arquivoNovo());
            ilha.opcoes.setValue(QStringLiteral("wallpaperFolder"),
                                 pastaCom({QStringLiteral("a.jpg"), QStringLiteral("b.jpg"), QStringLiteral("c.jpg")}));
            QSignalSpy pedidos(ilha.papeis, &WallpapersModel::changeRequested);
            ilha.modelo.wheelWallpaper(-1, 10);
            QTRY_COMPARE(pedidos.count(), 1);
            QCOMPARE(nomes({pedidos.at(0).at(0).toString()}), QStringList{"c.jpg"});
            ilha.papeis->changeDone();
            ilha.modelo.wheelWallpaper(-1, 10);
            QCOMPARE(nomes({pedidos.at(1).at(0).toString()}), QStringList{"b.jpg"});
            ilha.papeis->changeDone();
            ilha.modelo.wheelWallpaper(1, 10);
            ilha.papeis->changeDone();
            ilha.modelo.wheelWallpaper(1, 10);
            QCOMPARE(nomes({pedidos.at(3).at(0).toString()}), QStringList{"a.jpg"});
            QCOMPARE(ilha.modelo.openPanel(), QString());
        }
        {
            Ilha ilha(arquivoNovo());
            ilha.opcoes.setValue(QStringLiteral("wallpaperFolder"), pastaCom({QStringLiteral("a.jpg")}));
            QSignalSpy pedidos(ilha.papeis, &WallpapersModel::changeRequested);
            ilha.modelo.wheelWallpaper(1, 10);
            QTRY_COMPARE(pedidos.count(), 1);
            QCOMPARE(nomes({pedidos.at(0).at(0).toString()}), QStringList{"a.jpg"});
        }
        {
            Ilha ilha(arquivoNovo()); // nenhuma pasta escolhida
            ilha.modelo.wheelWallpaper(1, 10);
            QTRY_COMPARE(ilha.modelo.openPanel(), QStringLiteral("wallpaper"));
        }
    }

    // Mod: WM_APP_FOLDER_PICKED (73192), SetStoredString e kBackupValues (99018), e a transição
    // escolhida no painel (73277): a pasta vai para "wallpaperFolder", que o Redefinir não
    // apaga e nenhum perfil guarda; a transição, para islandWallpaperTransition.
    void aPastaEATransicaoGuardadas()
    {
        Ilha ilha(arquivoNovo());
        const QString pasta = pastaCom({QStringLiteral("x.png")});
        QSignalSpy pedeSeletor(ilha.papeis, &WallpapersModel::pickFolderRequested);
        ilha.papeis->pickFolder();
        QCOMPARE(pedeSeletor.count(), 1);
        ilha.papeis->folderPicked(QUrl::fromLocalFile(pasta));
        QCOMPARE(ilha.opcoes.value(QStringLiteral("wallpaperFolder")).toString(), pasta);
        QTRY_COMPARE(ilha.papeis->count(), 1);
        QCOMPARE(ilha.papeis->folder(), pasta);
        ilha.papeis->chooseTransition(3);
        QCOMPARE(ilha.opcoes.value(QStringLiteral("islandWallpaperTransition")).toInt(), 3);
        QCOMPARE(ilha.papeis->transition(), 3);
        QVERIFY(keptKeys().contains(QStringLiteral("wallpaperFolder")));
        QVERIFY(!profileKeys().contains(QStringLiteral("wallpaperFolder")));
        QVERIFY(!resetKeys().contains(QStringLiteral("wallpaperFolder")));
    }
};

ILHA_TEST_MAIN(TestePapeisDeParede)
#include "teste_papeis_de_parede.moc"
