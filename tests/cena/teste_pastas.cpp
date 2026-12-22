// As pastas e lugares no modelo (mod: FoldersPanel e o que ele usa, 66311-72351): o item entra
// com a opção e abre o painel; os fixados de saída, as colunas lidas numa thread e lidas de novo
// quando a pasta muda, a ordem, os tipos, a busca, fixar e desfixar, os lugares do Plasma, os
// favoritos, as miniaturas do cache e a pergunta dos arquivos arrastados para fora. Tudo em
// pastas temporárias: nada da pasta pessoal real é lido.
#include "aplicativo/folders_binding.h"
#include "aplicativo/folders_kio.h"
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/profiles.h"
#include "modelo/island_model.h"

#include <KIO/RenameDialog>

#include <QApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QSignalSpy>
#include <QTemporaryDir>

class TestePastas : public QObject {
    Q_OBJECT

    struct Ilha {
        QTemporaryDir pasta;
        SettingsStore opcoes{pasta.filePath(QStringLiteral("ilharc")), padroesDoMod()};
        IslandModel modelo;
        FoldersModel *pastas = modelo.folders();
        QString casa = pasta.filePath(QStringLiteral("casa"));
        Ilha()
        {
            for (const char *sub : {"casa/Documentos", "casa/Downloads", "casa/Área de Trabalho", "casa/Imagens", "cache/normal"})
                QDir().mkpath(pasta.filePath(QLatin1String(sub)));
            pastas->setKnownFolders({{QStringLiteral("documents"), casa + QLatin1String("/Documentos")},
                                     {QStringLiteral("downloads"), casa + QLatin1String("/Downloads")},
                                     {QStringLiteral("desktop"), casa + QLatin1String("/Área de Trabalho")},
                                     {QStringLiteral("pictures"), casa + QLatin1String("/Imagens")},
                                     {QStringLiteral("home"), casa}});
            pastas->setPlacesFile(pasta.filePath(QStringLiteral("user-places.xbel")));
            pastas->setThumbnailRoot(pasta.filePath(QStringLiteral("cache")));
            pastas->setVolumes([this] {
                return QList<std::pair<QString, QString>>{{QStringLiteral("Sistema (/)"), casa}};
            });
            pastas->setToday(QDate(2026, 12, 1));
            bindOptions(opcoes, modelo);
            bindFolders(opcoes, modelo);
            bindFoldersKio(*pastas);
            modelo.setLocale(QLocale(QLocale::Portuguese, QLocale::Brazil));
            opcoes.setValue(QStringLiteral("islandFolders"), 1);
        }
        QString em(const QString &relativo) const { return casa + u'/' + relativo; }
        void cria(const QString &relativo, const QByteArray &conteudo = "x")
        {
            QFile f(em(relativo));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(conteudo);
        }
        void abre() { modelo.clickItem(QStringLiteral("folders"), 10); }
        QVariantMap coluna(int i) const { return pastas->columns().value(i).toMap(); }
        QStringList nomes(int i) const
        {
            QStringList saida;
            for (const QVariant &v : coluna(i).value(QStringLiteral("items")).toList())
                saida << v.toMap().value(QStringLiteral("name")).toString();
            return saida;
        }
        QVariantMap item(int i, int linha) const { return coluna(i).value(QStringLiteral("items")).toList().value(linha).toMap(); }
        int linha(int i, const QString &nome) const { return nomes(i).indexOf(nome); }
        bool lida(int i) const { return pastas->columns().size() > i && !coluna(i).value(QStringLiteral("loading")).toBool(); }
    };

private slots:
    // Mod 105789 e 118603: o item sai com islandFolders e abre o painel; a Central também o
    // abre, mesmo sem o item (mod: ControlItem e OpenFromControlCenter, 41157 e 73802).
    void oItemEntraComAOpcaoEAbreOPainel()
    {
        Ilha ilha;
        QVERIFY(ilha.modelo.items().contains(QStringLiteral("folders")));
        ilha.abre();
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("folders"));
        ilha.opcoes.setValue(QStringLiteral("islandFolders"), 0);
        QVERIFY(!ilha.modelo.items().contains(QStringLiteral("folders")));
        QCOMPARE(ilha.modelo.openPanel(), QString());
        ilha.modelo.openFromControlCenter(QStringLiteral("folders"));
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("folders"));
    }

    // Mod 67557: na primeira vez, Área de Trabalho, Documentos, Downloads e Este computador;
    // depois as linhas de adicionar e dos lugares.
    void osFixadosDeSaida()
    {
        Ilha ilha;
        ilha.abre();
        QCOMPARE(ilha.nomes(0), (QStringList{"Área de Trabalho", "Documentos", "Downloads", "Este computador",
                                             "Adicionar pasta", "Locais do Plasma"}));
    }

    // Mod 67346 e 66569: as pastas primeiro, em ordem natural; os arquivos depois. A data
    // aparece ordenando por data; hoje como "Hoje".
    void aPastaAbreNumaColunaAoLado()
    {
        Ilha ilha;
        QDir().mkpath(ilha.em(QStringLiteral("Documentos/pasta 10")));
        QDir().mkpath(ilha.em(QStringLiteral("Documentos/pasta 2")));
        ilha.cria(QStringLiteral("Documentos/b.txt"));
        ilha.cria(QStringLiteral("Documentos/a10.pdf"));
        ilha.cria(QStringLiteral("Documentos/a2.pdf"));
        ilha.cria(QStringLiteral("Documentos/.oculto"));
        ilha.abre();
        ilha.pastas->activate(0, 1);
        QCOMPARE(ilha.coluna(1).value(QStringLiteral("path")).toString(), ilha.em(QStringLiteral("Documentos")));
        QTRY_VERIFY(ilha.lida(1));
        QCOMPARE(ilha.nomes(1), (QStringList{"pasta 2", "pasta 10", "a2.pdf", "a10.pdf", "b.txt"}));
        QCOMPARE(ilha.coluna(0).value(QStringLiteral("opened")).toInt(), 1);
        QVERIFY(ilha.item(1, 0).value(QStringLiteral("navigable")).toBool());
        QVERIFY(!ilha.item(1, 2).value(QStringLiteral("navigable")).toBool());
        // Uma pasta dentro abre a terceira; Voltar a tira.
        ilha.pastas->activate(1, 0);
        QTRY_VERIFY(ilha.lida(2));
        QCOMPARE(ilha.pastas->columns().size(), 3);
        QVERIFY(ilha.nomes(2).isEmpty());
        QVERIFY(ilha.coluna(2).value(QStringLiteral("empty")).toBool());
        ilha.pastas->back();
        QCOMPARE(ilha.pastas->columns().size(), 2);
    }

    // Mod 69877 e 71247: um arquivo criado na pasta à mostra entra sozinho, como chegada.
    void aPastaVigiadaAtualiza()
    {
        Ilha ilha;
        ilha.cria(QStringLiteral("Downloads/um.txt"));
        ilha.abre();
        ilha.pastas->activate(0, 2);
        QTRY_VERIFY(ilha.lida(1));
        QCOMPARE(ilha.nomes(1), QStringList{"um.txt"});
        ilha.cria(QStringLiteral("Downloads/dois.txt"));
        QTRY_COMPARE(ilha.nomes(1), (QStringList{"dois.txt", "um.txt"}));
        QCOMPARE(ilha.coluna(1).value(QStringLiteral("arrivals")).toStringList(), QStringList{ilha.em(QStringLiteral("Downloads/dois.txt"))});
        QFile::remove(ilha.em(QStringLiteral("Downloads/um.txt")));
        QTRY_COMPARE(ilha.nomes(1), QStringList{"dois.txt"});
        // Fechado, a pasta deixa de ser vigiada.
        ilha.modelo.closePanel();
        ilha.cria(QStringLiteral("Downloads/tres.txt"));
        QTest::qWait(500);
        QCOMPARE(ilha.nomes(1), QStringList{"dois.txt"});
    }

    // Mod 67374: os ocultos como o gerenciador de arquivos os mostra; aqui, pasta por pasta, como
    // o Dolphin.
    void osOcultosDeCadaPasta()
    {
        Ilha ilha;
        ilha.cria(QStringLiteral("Documentos/.oculto"));
        ilha.cria(QStringLiteral("Downloads/.escondido"));
        ilha.pastas->setShowHidden([&ilha](const QString &pasta) { return pasta == ilha.em(QStringLiteral("Documentos")); });
        ilha.abre();
        ilha.pastas->activate(0, 1);
        QTRY_VERIFY(ilha.lida(1));
        QCOMPARE(ilha.nomes(1), QStringList{".oculto"});
        ilha.pastas->activate(0, 2);
        QTRY_VERIFY(ilha.lida(1));
        QVERIFY(ilha.nomes(1).isEmpty());
    }

    // O Dolphin 26.08 (ViewProperties): com "o mesmo estilo em todas as pastas" (GlobalViewProps,
    // ligado de saída), as propriedades globais; sem ele, as da pasta (o atributo estendido ou o
    // .directory dela; fora da pasta pessoal, em view_properties/local), se não forem mais antigas
    // que o último "aplicar a todas" (ViewPropsTimestamp); senão, as globais.
    void osOcultosComoODolphin()
    {
        QTemporaryDir raiz;
        const QString casa = raiz.filePath(QStringLiteral("casa")), dados = raiz.filePath(QStringLiteral("dados")),
                      config = raiz.filePath(QStringLiteral("config")), fora = raiz.filePath(QStringLiteral("fora"));
        for (const QString &p : {casa + QLatin1String("/com"), casa + QLatin1String("/sem"), casa + QLatin1String("/velha"),
                                 fora, dados + QLatin1String("/dolphin/view_properties/global"),
                                 dados + QLatin1String("/dolphin/view_properties/local") + fora, config})
            QDir().mkpath(p);
        auto escreve = [](const QString &arquivo, const QByteArray &texto) {
            QFile f(arquivo);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(texto);
        };
        escreve(dados + QLatin1String("/dolphin/view_properties/global/.directory"), "[Settings]\nHiddenFilesShown=false\n");
        escreve(casa + QLatin1String("/com/.directory"), "[Dolphin]\nTimestamp=2026,11,2,10,0,0\n\n[Settings]\nHiddenFilesShown=true\n");
        escreve(casa + QLatin1String("/velha/.directory"), "[Dolphin]\nTimestamp=2026,1,2,10,0,0\n\n[Settings]\nHiddenFilesShown=true\n");
        escreve(dados + QLatin1String("/dolphin/view_properties/local") + fora + QLatin1String("/.directory"),
                "[Dolphin]\nTimestamp=2026,11,2,10,0,0\n\n[Settings]\nHiddenFilesShown=true\n");
        auto mostra = [&](const QString &pasta) { return dolphinShowsHidden(pasta, casa, dados, config); };
        // De saída, as globais em todas.
        QVERIFY(!mostra(casa + QLatin1String("/com")));
        escreve(config + QLatin1String("/dolphinrc"), "[General]\nGlobalViewProps=false\nViewPropsTimestamp=2026,6,1,0,0,0\n");
        QVERIFY(mostra(casa + QLatin1String("/com")));
        QVERIFY(!mostra(casa + QLatin1String("/sem")));
        QVERIFY(!mostra(casa + QLatin1String("/velha")));
        QVERIFY(mostra(fora));
        escreve(dados + QLatin1String("/dolphin/view_properties/global/.directory"), "[Settings]\nHiddenFilesShown=true\n");
        QVERIFY(mostra(casa + QLatin1String("/sem")));
    }

    // Mod 67453: mais de 200, as 200 primeiras e "Mais no gerenciador de arquivos", que abre a pasta.
    void aPastaGrandeECortada()
    {
        Ilha ilha;
        for (int i = 0; i < 205; ++i)
            ilha.cria(QStringLiteral("Imagens/f%1.png").arg(i, 3, 10, QLatin1Char('0')));
        ilha.opcoes.setValue(QStringLiteral("folderPins"), QStringLiteral("pins\nplace:pictures"));
        ilha.abre();
        ilha.pastas->activate(0, 0);
        QTRY_VERIFY(ilha.lida(1));
        const QStringList nomes = ilha.nomes(1);
        QCOMPARE(nomes.size(), 201);
        QCOMPARE(nomes.last(), QStringLiteral("Mais no gerenciador de arquivos"));
        QSignalSpy abrir(ilha.pastas, &FoldersModel::openRequested);
        ilha.pastas->activate(1, 200);
        QCOMPARE(abrir.size(), 1);
        QCOMPARE(abrir[0][0].toUrl(), QUrl::fromLocalFile(ilha.em(QStringLiteral("Imagens"))));
        QCOMPARE(ilha.modelo.openPanel(), QString());
    }

    // Mod 70008: a busca na última pasta, por palavras sem acento ou por tipo.
    void aBuscaNaUltimaPasta()
    {
        Ilha ilha;
        ilha.cria(QStringLiteral("Documentos/Relatório anual.pdf"));
        ilha.cria(QStringLiteral("Documentos/notas.txt"));
        ilha.cria(QStringLiteral("Documentos/outro relatorio.odt"));
        ilha.abre();
        QVERIFY(!ilha.pastas->searchShown());
        ilha.pastas->activate(0, 1);
        QTRY_VERIFY(ilha.lida(1));
        QVERIFY(ilha.pastas->searchShown());
        ilha.pastas->setSearch(QStringLiteral("relatorio"));
        QCOMPARE(ilha.nomes(1), (QStringList{"outro relatorio.odt", "Relatório anual.pdf"}));
        ilha.pastas->setSearch(QStringLiteral("*.pdf"));
        QCOMPARE(ilha.nomes(1), QStringList{"Relatório anual.pdf"});
        ilha.pastas->setSearch(QStringLiteral("zzz"));
        QVERIFY(ilha.nomes(1).isEmpty());
        QVERIFY(!ilha.coluna(1).value(QStringLiteral("empty")).toBool()); // "Nada encontrado"
    }

    // Mod 71451-71478: a ordem pelo menu (a nova por tamanho começa pelos maiores), a direção,
    // os tipos mostrados; a ordem fica para as próximas pastas (folderOrder).
    void aOrdemEOsTipos()
    {
        Ilha ilha;
        ilha.cria(QStringLiteral("Documentos/pequeno.txt"), "1");
        ilha.cria(QStringLiteral("Documentos/grande.txt"), QByteArray(5000, 'x'));
        ilha.cria(QStringLiteral("Documentos/foto.png"), QByteArray(100, 'x'));
        QDir().mkpath(ilha.em(QStringLiteral("Documentos/sub")));
        ilha.abre();
        ilha.pastas->activate(0, 1);
        QTRY_VERIFY(ilha.lida(1));
        const QVariantList menu = ilha.pastas->menuRows();
        auto linhaDoMenu = [&menu](const QString &texto) {
            for (int k = 0; k < menu.size(); ++k)
                if (menu[k].toMap().value(QStringLiteral("text")) == texto)
                    return k;
            return -1;
        };
        ilha.pastas->chooseMenu(1, linhaDoMenu(QStringLiteral("Tamanho")));
        QCOMPARE(ilha.nomes(1), (QStringList{"grande.txt", "foto.png", "pequeno.txt", "sub"})); // pastas por último ao contrário
        QCOMPARE(ilha.item(1, 0).value(QStringLiteral("info")).toString(), QStringLiteral("4,88 kB"));
        QCOMPARE(ilha.pastas->orderWay(1), QStringLiteral("Maiores primeiro"));
        QCOMPARE(ilha.opcoes.value(QStringLiteral("folderOrder")).toInt(), 0x13);
        ilha.pastas->switchDirection(1);
        QCOMPARE(ilha.nomes(1), (QStringList{"sub", "pequeno.txt", "foto.png", "grande.txt"}));
        ilha.pastas->chooseMenu(1, linhaDoMenu(QStringLiteral("Imagens")));
        QCOMPARE(ilha.nomes(1), QStringList{"foto.png"});
        // A próxima pasta aberta já vem por tamanho.
        ilha.modelo.closePanel();
        ilha.abre();
        ilha.pastas->activate(0, 1);
        QTRY_VERIFY(ilha.lida(1));
        QCOMPARE(ilha.coluna(1).value(QStringLiteral("sort")).toInt(), int(FoldersModel::Size));
    }

    // Mod 71595-71620 e 71358: o alfinete fixa a pasta, o "x" a tira, e arrastar muda a ordem;
    // tudo em folderPins.
    void fixarDesfixarEMover()
    {
        Ilha ilha;
        QDir().mkpath(ilha.em(QStringLiteral("Documentos/Projetos")));
        ilha.abre();
        ilha.pastas->activate(0, 1);
        QTRY_VERIFY(ilha.lida(1));
        ilha.pastas->activate(1, 0, QStringLiteral("pin"));
        const QString projetos = ilha.em(QStringLiteral("Documentos/Projetos"));
        QCOMPARE(ilha.opcoes.value(QStringLiteral("folderPins")).toString(),
                 QStringLiteral("pins\nplace:desktop\nplace:documents\nplace:downloads\nplace:thispc\n") + projetos);
        QCOMPARE(ilha.nomes(0).value(4), QStringLiteral("Projetos"));
        QCOMPARE(ilha.pastas->columns().size(), 2); // as outras colunas ficam
        QVERIFY(ilha.item(1, 0).value(QStringLiteral("pinnedHere")).toBool());
        ilha.pastas->movePin(4, 0);
        QCOMPARE(ilha.nomes(0).first(), QStringLiteral("Projetos"));
        QCOMPARE(ilha.coluna(0).value(QStringLiteral("opened")).toInt(), 2); // Documentos desceu
        ilha.pastas->activate(0, 0, QStringLiteral("remove"));
        QCOMPARE(ilha.opcoes.value(QStringLiteral("folderPins")).toString(),
                 QStringLiteral("pins\nplace:desktop\nplace:documents\nplace:downloads\nplace:thispc"));
        // Sem fixado algum não é a primeira vez: não voltam os de saída.
        for (int i = 0; i < 4; ++i)
            ilha.pastas->activate(0, 0, QStringLiteral("remove"));
        QCOMPARE(ilha.nomes(0), (QStringList{"Adicionar pasta", "Locais do Plasma"}));
        // "Adicionar pasta" pede a pasta; a escolhida entra no fim.
        QSignalSpy escolher(ilha.pastas, &FoldersModel::pickFolderRequested);
        ilha.pastas->activate(0, 0);
        QCOMPARE(escolher.size(), 1);
        ilha.pastas->addPin(QUrl::fromLocalFile(projetos));
        QCOMPARE(ilha.nomes(0).first(), QStringLiteral("Projetos"));
    }

    // Os lugares do Plasma: os do Dolphin (user-places.xbel, os ocultos não) e os do mod com par,
    // os já fixados fora; o alfinete fixa, o clique abre.
    void osLugaresDoPlasma()
    {
        Ilha ilha;
        QDir().mkpath(ilha.em(QStringLiteral("Projetos")));
        QFile xbel(ilha.pasta.filePath(QStringLiteral("user-places.xbel")));
        QVERIFY(xbel.open(QIODevice::WriteOnly));
        xbel.write(QStringLiteral(
                       "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<xbel>\n"
                       " <bookmark href=\"%1\"><title>Home</title><info><metadata owner=\"http://www.kde.org\"><isSystemItem>true</isSystemItem></metadata></info></bookmark>\n"
                       " <bookmark href=\"%2\"><title>Meus projetos</title></bookmark>\n"
                       " <bookmark href=\"file:///escondido\"><title>Oculto</title><info><metadata owner=\"http://www.kde.org\"><IsHidden>true</IsHidden></metadata></info></bookmark>\n"
                       " <bookmark href=\"trash:/\"><title>Trash</title></bookmark>\n"
                       " <bookmark href=\"remote:/\"><title>Network</title></bookmark>\n"
                       "</xbel>\n")
                       .arg(QUrl::fromLocalFile(ilha.casa).toString(), QUrl::fromLocalFile(ilha.em(QStringLiteral("Projetos"))).toString())
                       .toUtf8());
        xbel.close();
        ilha.abre();
        ilha.pastas->activate(0, 5);
        const QStringList lugares = ilha.nomes(1);
        QCOMPARE(lugares.mid(0, 5), (QStringList{"Pasta pessoal", "Meus projetos", "Lixeira", "Rede", "Imagens"}));
        QVERIFY(!lugares.contains(QStringLiteral("Documentos"))); // já fixado
        QVERIFY(!lugares.contains(QStringLiteral("Oculto")));
        QVERIFY(lugares.contains(QStringLiteral("Configurações do sistema")));
        // Rede abre pelo endereço; Configurações pelo programa.
        QSignalSpy abrir(ilha.pastas, &FoldersModel::openRequested);
        QSignalSpy rodar(ilha.pastas, &FoldersModel::runRequested);
        ilha.pastas->activate(1, 3);
        QCOMPARE(abrir.value(0).value(0).toUrl(), QUrl(QStringLiteral("remote:/")));
        ilha.abre();
        ilha.pastas->activate(0, 5);
        ilha.pastas->activate(1, ilha.linha(1, QStringLiteral("Configurações do sistema")));
        QCOMPARE(rodar.value(0).value(0).toStringList(), QStringList{"systemsettings"});
        // O alfinete fixa: a pasta pelo caminho, a Rede pelo endereço e o nome.
        ilha.abre();
        ilha.pastas->activate(0, 5);
        ilha.pastas->activate(1, 1, QStringLiteral("pin"));
        ilha.pastas->activate(0, 6);
        ilha.pastas->activate(1, ilha.linha(1, QStringLiteral("Rede")), QStringLiteral("pin"));
        QVERIFY(ilha.opcoes.value(QStringLiteral("folderPins")).toString().endsWith(
            ilha.em(QStringLiteral("Projetos")) + QLatin1String("\nurl:remote:/\tRede")));
        QCOMPARE(ilha.nomes(0).mid(4, 2), (QStringList{"Projetos", "Rede"}));
        // "Este computador" lista as unidades.
        ilha.pastas->activate(0, 3);
        QTRY_VERIFY(ilha.lida(1));
        QCOMPARE(ilha.nomes(1), QStringList{"Sistema (/)"});
    }

    // Mod 70527 e 71557: a estrela põe o arquivo entre os fixados; apagado, ele sai ao ser usado.
    void osFavoritos()
    {
        Ilha ilha;
        ilha.cria(QStringLiteral("Documentos/contrato.pdf"));
        ilha.abre();
        ilha.pastas->activate(0, 1);
        QTRY_VERIFY(ilha.lida(1));
        ilha.pastas->activate(1, 0, QStringLiteral("pin"));
        QVERIFY(ilha.item(1, 0).value(QStringLiteral("favorite")).toBool());
        QCOMPARE(ilha.nomes(0).value(4), QStringLiteral("contrato.pdf"));
        QVERIFY(ilha.opcoes.value(QStringLiteral("folderPins")).toString().endsWith(
            QLatin1String("\nfile:") + ilha.em(QStringLiteral("Documentos/contrato.pdf"))));
        // Copiar o arquivo e o caminho: o visto no botão usado.
        QSignalSpy copiaArquivo(ilha.pastas, &FoldersModel::copyFileRequested);
        QSignalSpy copiaTexto(ilha.pastas, &FoldersModel::copyTextRequested);
        ilha.pastas->activate(1, 0, QStringLiteral("copyPath"));
        QCOMPARE(copiaTexto.value(0).value(0).toString(), ilha.em(QStringLiteral("Documentos/contrato.pdf")));
        QCOMPARE(ilha.pastas->copiedButton(), QStringLiteral("copyPath"));
        ilha.pastas->activate(0, 4, QStringLiteral("copyFile"));
        QCOMPARE(copiaArquivo.size(), 1);
        // Apagado: some da lista quando a pasta muda.
        QFile::remove(ilha.em(QStringLiteral("Documentos/contrato.pdf")));
        QTRY_COMPARE(ilha.nomes(0).value(4), QStringLiteral("Adicionar pasta"));
        QVERIFY(!ilha.opcoes.value(QStringLiteral("folderPins")).toString().contains(QLatin1String("file:")));
    }

    // Mod 67062: a miniatura do cache freedesktop, aceita só se for deste arquivo nesta data; a
    // foto que o Qt lê é a própria; desligada a opção, nenhuma.
    void asMiniaturas()
    {
        Ilha ilha;
        ilha.cria(QStringLiteral("Documentos/filme.mp4"));
        ilha.cria(QStringLiteral("Documentos/velho.mp4"));
        QImage foto(8, 8, QImage::Format_RGB32);
        foto.fill(Qt::red);
        QVERIFY(foto.save(ilha.em(QStringLiteral("Documentos/foto.png"))));
        auto miniatura = [&](const QString &nome, qint64 mtime) {
            const QString caminho = ilha.em(QStringLiteral("Documentos/") + nome);
            const QByteArray uri = QUrl::fromLocalFile(caminho).toEncoded();
            const QString arquivo = ilha.pasta.filePath(QStringLiteral("cache/normal/"))
                + QString::fromLatin1(QCryptographicHash::hash(uri, QCryptographicHash::Md5).toHex()) + QLatin1String(".png");
            // (No QImage: o QImageWriter::setText partiria as chaves no "::".)
            QImage pequena = foto;
            pequena.setText(QStringLiteral("Thumb::URI"), QString::fromUtf8(uri));
            pequena.setText(QStringLiteral("Thumb::MTime"), QString::number(mtime));
            pequena.save(arquivo);
            return arquivo;
        };
        const QString certa = miniatura(QStringLiteral("filme.mp4"),
                                        QFileInfo(ilha.em(QStringLiteral("Documentos/filme.mp4"))).lastModified().toSecsSinceEpoch());
        miniatura(QStringLiteral("velho.mp4"), 1);
        ilha.abre();
        ilha.pastas->activate(0, 1);
        QTRY_VERIFY(ilha.lida(1));
        QCOMPARE(ilha.item(1, ilha.linha(1, QStringLiteral("filme.mp4"))).value(QStringLiteral("thumb")).toUrl(), QUrl::fromLocalFile(certa));
        QCOMPARE(ilha.item(1, ilha.linha(1, QStringLiteral("velho.mp4"))).value(QStringLiteral("thumb")).toUrl(), QUrl());
        // A foto vale por inteiro até a miniatura feita pelo KIO chegar e tomar o lugar dela: o
        // estado final é o que se confere, não a corrida entre os dois.
        QTRY_VERIFY(ilha.item(1, ilha.linha(1, QStringLiteral("foto.png"))).value(QStringLiteral("big")).toUrl()
                        .toString().startsWith(QLatin1String("data:image/png")));
        ilha.opcoes.setValue(QStringLiteral("islandFolderThumbnails"), 0);
        QCOMPARE(ilha.item(1, ilha.linha(1, QStringLiteral("filme.mp4"))).value(QStringLiteral("thumb")).toUrl(), QUrl());
    }

    // Mod 69784 e 71333: perguntado na primeira vez; lembrado, vai para islandFolderDrag e os
    // próximos arrastos já saem movendo. Sem lembrar, vale só para o próximo.
    void aPerguntaDosArrastados()
    {
        Ilha ilha;
        ilha.cria(QStringLiteral("Documentos/a.txt"));
        ilha.abre();
        ilha.pastas->activate(0, 1);
        QTRY_VERIFY(ilha.lida(1));
        QSignalSpy arrastos(ilha.pastas, &FoldersModel::dragRequested);
        ilha.pastas->startDrag(0, 0); // os fixados só mudam de ordem
        ilha.pastas->startDrag(1, 0);
        QVERIFY(ilha.pastas->asking());
        QVERIFY(ilha.pastas->askRemember());
        QCOMPARE(arrastos.size(), 0);
        ilha.pastas->answer(2);
        QVERIFY(!ilha.pastas->asking());
        QCOMPARE(ilha.opcoes.value(QStringLiteral("islandFolderDrag")).toInt(), 2);
        ilha.pastas->startDrag(1, 0);
        QCOMPARE(arrastos.size(), 1);
        QCOMPARE(arrastos[0][0].toString(), ilha.em(QStringLiteral("Documentos/a.txt")));
        QCOMPARE(arrastos[0][1].toInt(), int(Qt::MoveAction));
        QVERIFY(ilha.pastas->dragging());
        ilha.pastas->dragDone();
        // Perguntar sempre: sem lembrar, só o próximo copia.
        ilha.opcoes.setValue(QStringLiteral("islandFolderDrag"), 3);
        ilha.pastas->startDrag(1, 0);
        QVERIFY(ilha.pastas->asking());
        QVERIFY(!ilha.pastas->askRemember());
        ilha.pastas->answer(1);
        QCOMPARE(ilha.opcoes.value(QStringLiteral("islandFolderDrag")).toInt(), 3);
        ilha.pastas->startDrag(1, 0);
        QCOMPARE(arrastos.last()[1].toInt(), int(Qt::CopyAction));
        ilha.pastas->startDrag(1, 0);
        QVERIFY(ilha.pastas->asking());
    }

    // Mod 69498-69545 e 70239-70290: arquivos sobre o painel caem numa pasta (a linha dela, ou a
    // da própria coluna em volta dos arquivos), nunca onde já estão nem dentro de si; no mesmo
    // disco movem, em outro copiam (o Explorador), Ctrl copia e Shift move, dentro do que o
    // arrasto permite. Parados numa pasta, ela abre ao lado (kFolderOpenMs, 69519).
    void ondeOsArquivosCaem()
    {
        Ilha ilha;
        ilha.cria(QStringLiteral("Documentos/a.txt"));
        ilha.cria(QStringLiteral("Downloads/b.txt"));
        QDir().mkpath(ilha.em(QStringLiteral("Documentos/sub")));
        ilha.abre();
        ilha.pastas->activate(0, 1);
        QTRY_VERIFY(ilha.lida(1));
        const QList<QUrl> a{QUrl::fromLocalFile(ilha.em(QStringLiteral("Documentos/a.txt")))};
        const QList<QUrl> b{QUrl::fromLocalFile(ilha.em(QStringLiteral("Downloads/b.txt")))};
        const QList<QUrl> sub{QUrl::fromLocalFile(ilha.em(QStringLiteral("Documentos/sub")))};
        const int ambas = Qt::CopyAction | Qt::MoveAction;
        QCOMPARE(ilha.pastas->filesOver(0, 2, a, ambas), int(Qt::MoveAction)); // Downloads
        QCOMPARE(ilha.pastas->dropColumn(), 0);
        QCOMPARE(ilha.pastas->dropRow(), 2);
        QCOMPARE(ilha.pastas->filesOver(1, 0, a, ambas), int(Qt::MoveAction)); // sub
        QCOMPARE(ilha.pastas->filesOver(1, 1, a, ambas), 0); // a pasta onde já está
        QCOMPARE(ilha.pastas->dropColumn(), -1);
        QCOMPARE(ilha.pastas->filesOver(1, 0, sub, ambas), 0); // em si mesma
        QCOMPARE(ilha.pastas->filesOver(1, 99, b, ambas), int(Qt::MoveAction));
        QCOMPARE(ilha.pastas->dropColumn(), 1);
        QCOMPARE(ilha.pastas->dropRow(), -3);
        QCOMPARE(ilha.pastas->filesOver(1, -1, b, Qt::CopyAction), int(Qt::CopyAction)); // o cabeçalho
        ilha.modelo.setProperty("heldModifiers", int(Qt::ControlModifier));
        QCOMPARE(ilha.pastas->filesOver(1, 1, b, ambas), int(Qt::CopyAction));
        ilha.modelo.setProperty("heldModifiers", int(Qt::ShiftModifier));
        QCOMPARE(ilha.pastas->filesOver(1, 1, b, ambas), int(Qt::MoveAction));
        QCOMPARE(ilha.pastas->filesOver(1, 1, b, Qt::CopyAction), int(Qt::CopyAction));
        ilha.modelo.setProperty("heldModifiers", 0);
        // Uma fonte que só deixa mover apagaria o original sem esperar o KIO: não recebe.
        QCOMPARE(ilha.pastas->filesOver(1, 1, b, Qt::MoveAction), 0);
        // "Este computador" não recebe, mas abre ao lado depois de 0,6 s.
        QCOMPARE(ilha.pastas->filesOver(0, 3, b, ambas), 0);
        QCOMPARE(ilha.pastas->dropRow(), 3);
        QTest::qWait(300);
        QCOMPARE(ilha.coluna(1).value(QStringLiteral("path")).toString(), ilha.em(QStringLiteral("Documentos")));
        QTRY_COMPARE(ilha.coluna(1).value(QStringLiteral("path")).toString(), QStringLiteral("place:thispc"));
        ilha.pastas->filesGone();
        QCOMPARE(ilha.pastas->dropColumn(), -1);
    }

    // Mod 69554-69590 e 70320-70393: soltos numa pasta, vão para ela pelo KIO; a pasta da linha
    // abre ao lado e eles acendem quando aparecem nela; Ctrl+Z desfaz (pelo KIO).
    void soltarMoveOuCopiaPeloKio()
    {
        Ilha ilha;
        ilha.cria(QStringLiteral("Documentos/a.txt"), "conteúdo");
        ilha.abre();
        ilha.pastas->activate(0, 1);
        QTRY_VERIFY(ilha.lida(1));
        const QList<QUrl> a{QUrl::fromLocalFile(ilha.em(QStringLiteral("Documentos/a.txt")))};
        const int ambas = Qt::CopyAction | Qt::MoveAction;
        QSignalSpy saiu(ilha.pastas, &FoldersModel::dragLeft);
        ilha.pastas->filesOver(0, 2, a, ambas);
        QCOMPARE(ilha.pastas->dropFiles(a, ambas), int(Qt::MoveAction));
        QCOMPARE(saiu.value(0).value(0).toBool(), true);
        QCOMPARE(ilha.pastas->dropColumn(), -1);
        QCOMPARE(ilha.coluna(1).value(QStringLiteral("path")).toString(), ilha.em(QStringLiteral("Downloads")));
        QTRY_VERIFY(QFile::exists(ilha.em(QStringLiteral("Downloads/a.txt"))));
        QVERIFY(!QFile::exists(ilha.em(QStringLiteral("Documentos/a.txt"))));
        QTRY_VERIFY(ilha.coluna(1).value(QStringLiteral("dropped")).toMap().contains(ilha.em(QStringLiteral("Downloads/a.txt"))));
        ilha.pastas->undo();
        QTRY_VERIFY(QFile::exists(ilha.em(QStringLiteral("Documentos/a.txt"))));
        QVERIFY(!QFile::exists(ilha.em(QStringLiteral("Downloads/a.txt"))));
        // Com Ctrl, copiado: os dois ficam.
        ilha.modelo.setProperty("heldModifiers", int(Qt::ControlModifier));
        ilha.pastas->filesOver(0, 2, a, ambas);
        QCOMPARE(ilha.pastas->dropFiles(a, ambas), int(Qt::CopyAction));
        QTRY_VERIFY(QFile::exists(ilha.em(QStringLiteral("Downloads/a.txt"))));
        QVERIFY(QFile::exists(ilha.em(QStringLiteral("Documentos/a.txt"))));
        // Fora de uma pasta, nada.
        ilha.pastas->filesOver(-1, -1, a, ambas);
        QCOMPARE(ilha.pastas->dropFiles(a, ambas), 0);
        QCOMPARE(saiu.last().value(0).toBool(), false);
    }

    // Mod 117508-117599 e 119109-119120: arquivos parados 0,6 s no item das pastas abrem o painel
    // delas sem tomar os cliques; com eles no painel, fica; saídos dele sem soltar, fecha (do item
    // sem chegar ao painel, 0,3 s depois); soltos numa pasta, fica até um clique fora.
    void arquivosNoItemAbremOPainel()
    {
        Ilha ilha;
        ilha.cria(QStringLiteral("Downloads/b.txt"));
        const QList<QUrl> b{QUrl::fromLocalFile(ilha.em(QStringLiteral("Downloads/b.txt")))};
        const int ambas = Qt::CopyAction | Qt::MoveAction;
        ilha.modelo.filesOverItem(QStringLiteral("folders"), 10);
        QCOMPARE(ilha.modelo.filesOnItem(), QStringLiteral("folders"));
        QCOMPARE(ilha.modelo.openPanel(), QString());
        QTRY_COMPARE(ilha.modelo.openPanel(), QStringLiteral("folders"));
        QVERIFY(ilha.modelo.panelQuiet());
        // Do item para o painel: fica, mesmo sem o mouse nele.
        ilha.modelo.filesOverItem(QString(), 0);
        ilha.pastas->filesOver(0, 1, b, ambas);
        QTest::qWait(400);
        ilha.modelo.advanceTime(1);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("folders"));
        ilha.pastas->filesGone();
        QCOMPARE(ilha.modelo.openPanel(), QString());
        // Do item para fora.
        ilha.modelo.filesOverItem(QStringLiteral("folders"), 10);
        QTRY_COMPARE(ilha.modelo.openPanel(), QStringLiteral("folders"));
        ilha.modelo.filesOverItem(QString(), 0);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("folders"));
        QTRY_COMPARE(ilha.modelo.openPanel(), QString());
        // Soltos numa pasta: o painel fica, como aberto por clique.
        ilha.modelo.filesOverItem(QStringLiteral("folders"), 10);
        QTRY_COMPARE(ilha.modelo.openPanel(), QStringLiteral("folders"));
        ilha.modelo.filesOverItem(QString(), 0);
        ilha.pastas->filesOver(0, 1, b, ambas);
        QCOMPARE(ilha.pastas->dropFiles(b, ambas), int(Qt::MoveAction));
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("folders"));
        QVERIFY(!ilha.modelo.panelQuiet());
        QTRY_VERIFY(QFile::exists(ilha.em(QStringLiteral("Documentos/b.txt"))));
    }

    // O diálogo de conflito do KDE: com o nome já lá, nada é substituído sem perguntar; cancelado,
    // os dois arquivos ficam como estavam.
    void umNomeQueJaExistePergunta()
    {
        Ilha ilha;
        ilha.cria(QStringLiteral("Documentos/a.txt"), "novo");
        ilha.cria(QStringLiteral("Downloads/a.txt"), "velho");
        ilha.abre();
        const QList<QUrl> a{QUrl::fromLocalFile(ilha.em(QStringLiteral("Documentos/a.txt")))};
        ilha.pastas->filesOver(0, 2, a, Qt::CopyAction | Qt::MoveAction);
        ilha.pastas->dropFiles(a, Qt::CopyAction | Qt::MoveAction);
        KIO::RenameDialog *pergunta = nullptr;
        QTRY_VERIFY((pergunta = [] {
            for (QWidget *w : QApplication::topLevelWidgets())
                if (auto *d = qobject_cast<KIO::RenameDialog *>(w); d && d->isVisible())
                    return d;
            return static_cast<KIO::RenameDialog *>(nullptr);
        }()));
        pergunta->cancelPressed();
        QTest::qWait(300);
        auto conteudo = [&](const QString &relativo) {
            QFile f(ilha.em(relativo));
            return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
        };
        QCOMPARE(conteudo(QStringLiteral("Documentos/a.txt")), QByteArray("novo"));
        QCOMPARE(conteudo(QStringLiteral("Downloads/a.txt")), QByteArray("velho"));
    }

    // Mod 66963-67091: as linhas à mostra sem miniatura no cache a pedem uma vez; o KIO a faz
    // (PreviewJob) e ela aparece na linha. Fechado o painel, as pedidas desistem.
    void asMiniaturasFeitasPeloKio()
    {
        Ilha ilha;
        QImage foto(300, 200, QImage::Format_RGB32);
        foto.fill(Qt::red);
        QVERIFY(foto.save(ilha.em(QStringLiteral("Documentos/foto.png"))));
        ilha.cria(QStringLiteral("Documentos/nada.txt"));
        QSignalSpy pedidas(ilha.pastas, &FoldersModel::thumbnailsWanted);
        QSignalSpy desistidas(ilha.pastas, &FoldersModel::thumbnailsCancelled);
        ilha.abre();
        ilha.pastas->activate(0, 1);
        QTRY_VERIFY(ilha.lida(1));
        QCOMPARE(pedidas.size(), 1);
        QCOMPARE(pedidas[0][0].toStringList(), (QStringList{ilha.em(QStringLiteral("Documentos/foto.png")),
                                                            ilha.em(QStringLiteral("Documentos/nada.txt"))}));
        const int linha = ilha.linha(1, QStringLiteral("foto.png"));
        QTRY_VERIFY(ilha.item(1, linha).value(QStringLiteral("thumb")).toUrl().toString().startsWith(QLatin1String("data:image/png;base64,")));
        QCOMPARE(ilha.item(1, linha).value(QStringLiteral("big")), ilha.item(1, linha).value(QStringLiteral("thumb")));
        ilha.pastas->scroll(1, 1, 10);
        QCOMPARE(pedidas.size(), 1); // uma vez só
        ilha.modelo.closePanel();
        QCOMPARE(desistidas.size(), 1);
    }

    // Mod 70576 e 67709: o ícone e a cor de um fixado ficam em folderLooks; desfixado, saem.
    void oIconeEACorDeUmFixado()
    {
        Ilha ilha;
        ilha.abre();
        ilha.pastas->activate(0, 1, QStringLiteral("edit"));
        QCOMPARE(ilha.coluna(1).value(QStringLiteral("lookPin")).toString(), QStringLiteral("place:documents"));
        ilha.pastas->setLook(QStringLiteral("place:documents"), 0xE734, 0xFF453A);
        QCOMPARE(ilha.opcoes.value(QStringLiteral("folderLooks")).toString(), QStringLiteral("place:documents\tE734\tFF453A"));
        QCOMPARE(ilha.item(0, 1).value(QStringLiteral("glyph")).toInt(), 0xE734);
        QCOMPARE(ilha.item(0, 1).value(QStringLiteral("color")).toInt(), 0xFF453A);
        ilha.pastas->closeLook();
        QCOMPARE(ilha.pastas->columns().size(), 1);
        ilha.pastas->activate(0, 1, QStringLiteral("remove"));
        QCOMPARE(ilha.opcoes.value(QStringLiteral("folderLooks")).toString(), QString());
    }

    // Mod 99011-99037 e 99178: os fixados, os ícones e a ordem vão no backup e voltam com ele;
    // Redefinir desliga o item, mas os mantém; um perfil não os guarda.
    void oBackupERedefinir()
    {
        Ilha velha;
        velha.abre();
        velha.pastas->activate(0, 0, QStringLiteral("remove"));
        velha.pastas->setLook(QStringLiteral("place:documents"), 0xE734, -1);
        velha.opcoes.setValue(QStringLiteral("folderOrder"), 0x13);
        const Profiles perfisDaVelha(&velha.opcoes, profileKeys(), resetKeys());
        Ilha nova;
        Profiles perfisDaNova(&nova.opcoes, profileKeys(), resetKeys());
        QVERIFY(perfisDaNova.restoreBackup(perfisDaVelha.backupText()));
        nova.abre();
        QCOMPARE(nova.nomes(0).first(), QStringLiteral("Documentos"));
        QCOMPARE(nova.item(0, 0).value(QStringLiteral("glyph")).toInt(), 0xE734);
        perfisDaNova.resetSettings();
        QVERIFY(!nova.modelo.items().contains(QStringLiteral("folders")));
        QCOMPARE(nova.opcoes.value(QStringLiteral("folderOrder")).toInt(), 0x13);
        QVERIFY(nova.opcoes.value(QStringLiteral("folderLooks")).toString().startsWith(QLatin1String("place:documents\tE734")));
        QVERIFY(!profileKeys().contains(QStringLiteral("folderPins")));
        QVERIFY(nova.opcoes.value(QStringLiteral("folderPins")).toString().startsWith(QLatin1String("pins\nplace:documents")));
    }
};

int main(int argc, char **argv) { return ilhaRunKioTest<TestePastas, QApplication>(argc, argv); }
#include "teste_pastas.moc"
