// As pastas e lugares desenhadas fora da tela (mod: FoldersPanel, 69308-72351), com o mouse e o
// teclado de verdade: o item na pílula abre o painel e pede o teclado; o clique numa pasta abre a
// coluna ao lado, Voltar a tira; o que se digita busca, o Esc limpa antes de fechar; o menu da
// ordem; o alfinete fixa; um fixado arrastado muda de lugar; um arquivo arrastado 6 px sai
// (perguntando na primeira vez) e a superfície deixa o soltar cair embaixo; o mouse parado
// num arquivo mostra a miniatura grande. Tudo numa pasta temporária.
#include "aplicativo/folders_binding.h"
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QDir>
#include <QFile>
#include <QImage>
#include <QMimeData>
#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>
#include <QTemporaryDir>

struct Cena {
    QTemporaryDir pasta;
    SettingsStore opcoes{pasta.filePath(QStringLiteral("ilharc")), padroesDoMod()};
    IslandModel modelo;
    FoldersModel *pastas = modelo.folders();
    QQuickView ilha;
    QQuickView painel;
    QString casa = pasta.filePath(QStringLiteral("casa"));

    Cena()
    {
        for (const char *sub : {"casa/Documentos/Projetos", "casa/Downloads", "casa/Área de Trabalho"})
            QDir().mkpath(pasta.filePath(QLatin1String(sub)));
        pastas->setKnownFolders({{QStringLiteral("documents"), casa + QLatin1String("/Documentos")},
                                 {QStringLiteral("downloads"), casa + QLatin1String("/Downloads")},
                                 {QStringLiteral("desktop"), casa + QLatin1String("/Área de Trabalho")},
                                 {QStringLiteral("home"), casa}});
        pastas->setPlacesFile(pasta.filePath(QStringLiteral("user-places.xbel")));
        pastas->setThumbnailRoot(pasta.filePath(QStringLiteral("cache")));
        pastas->setVolumes([] { return QList<std::pair<QString, QString>>{}; });
        QFile texto(casa + QLatin1String("/Documentos/notas.txt"));
        QVERIFY(texto.open(QIODevice::WriteOnly));
        texto.write("x");
        texto.close();
        QImage foto(64, 48, QImage::Format_RGB32);
        foto.fill(Qt::darkCyan);
        QVERIFY(foto.save(casa + QLatin1String("/Documentos/foto.png")));
        bindOptions(opcoes, modelo);
        bindFolders(opcoes, modelo);
        opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        opcoes.setValue(QStringLiteral("islandVolume"), 0);
        opcoes.setValue(QStringLiteral("islandFolders"), 1);
        modelo.setNow(QDateTime(QDate(2026, 12, 1), QTime(14, 50)));
        loadIslandSurface(ilha, &modelo, QSize(1200, 800));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(1200, 800);
        loadPanelSurface(painel, &modelo, ilha.rootObject());
    }
    static QQuickItem *procura(QQuickItem *em, const QString &nome)
    {
        if (em->objectName() == nome && em->isVisible())
            return em;
        for (QQuickItem *filho : em->childItems())
            if (QQuickItem *achado = procura(filho, nome))
                return achado;
        return nullptr;
    }
    QQuickItem *noPainel(const QString &nome) const { return procura(painel.rootObject(), nome); }
    static QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
    static QPoint em(QQuickItem *i, qreal x) { return i->mapToScene(QPointF(x, i->height() / 2)).toPoint(); }
    void avanca(double segundos = 5)
    {
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, segundos));
    }
    void abre()
    {
        QQuickItem *botao = procura(ilha.rootObject(), QStringLiteral("pastas"));
        QVERIFY(botao);
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio(botao));
        QCOMPARE(modelo.openPanel(), QStringLiteral("folders"));
        (void)QTest::qWaitForWindowExposed(&painel);
        avanca();
    }
    QQuickItem *linha(int coluna, int l) const { return noPainel(QStringLiteral("linha%1_%2").arg(coluna).arg(l)); }
    void clica(QQuickItem *i) { QTest::mouseClick(&painel, Qt::LeftButton, {}, meio(i)); avanca(); }
    // Abre Documentos e espera a leitura.
    void abreDocumentos()
    {
        clica(linha(0, 1));
        QTRY_VERIFY(linha(1, 2));
        avanca();
    }
    QStringList nomes(int coluna) const
    {
        QStringList saida;
        for (const QVariant &v : pastas->columns().value(coluna).toMap().value(QStringLiteral("items")).toList())
            saida << v.toMap().value(QStringLiteral("name")).toString();
        return saida;
    }
};

class TestePastasImagem : public QObject {
    Q_OBJECT
private slots:
    // Mod 118603 e 69455: o clique no item abre o painel e o teclado vem junto.
    void oItemAbreOPainelComOTeclado()
    {
        Cena cena;
        cena.abre();
        QVERIFY(cena.painel.rootObject()->property("pedeOTeclado").toBool());
        QVERIFY(cena.linha(0, 0));
        QVERIFY(!cena.noPainel(QStringLiteral("voltar")));
        cena.abreDocumentos();
        QCOMPARE(cena.nomes(1), (QStringList{"Projetos", "foto.png", "notas.txt"}));
        QVERIFY(cena.noPainel(QStringLiteral("abrirNoGerenciador1")));
        QVERIFY(cena.noPainel(QStringLiteral("caixaDaBusca")));
        // Voltar tira a coluna.
        cena.clica(cena.noPainel(QStringLiteral("voltar")));
        QCOMPARE(cena.pastas->columns().size(), 1);
    }

    // Mod 69436-69464: o que se digita busca na pasta aberta; Esc limpa e só o seguinte fecha.
    void digitarBuscaEEscLimpa()
    {
        Cena cena;
        cena.abre();
        cena.abreDocumentos();
        for (const char c : QByteArray("not"))
            QTest::keyClick(&cena.painel, c);
        QCOMPARE(cena.pastas->search(), QStringLiteral("not"));
        QCOMPARE(cena.nomes(1), QStringList{"notas.txt"});
        QTest::keyClick(&cena.painel, Qt::Key_Escape);
        QCOMPARE(cena.pastas->search(), QString());
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("folders"));
        QTest::keyClick(&cena.painel, Qt::Key_Escape);
        QCOMPARE(cena.modelo.openPanel(), QString());
    }

    // Mod 71433-71478: o botão da ordem abre o menu; "Tamanho" ordena e fecha.
    void oMenuDaOrdem()
    {
        Cena cena;
        cena.abre();
        cena.abreDocumentos();
        cena.clica(cena.noPainel(QStringLiteral("ordem1")));
        const QVariantList menu = cena.pastas->menuRows();
        int tamanho = -1;
        for (int k = 0; k < menu.size(); ++k)
            if (menu[k].toMap().value(QStringLiteral("text")) == QLatin1String("Tamanho"))
                tamanho = k;
        QQuickItem *linhaDoMenu = cena.noPainel(QStringLiteral("menu1_%1").arg(tamanho));
        QVERIFY(linhaDoMenu);
        cena.clica(linhaDoMenu);
        QCOMPARE(cena.pastas->columns().value(1).toMap().value(QStringLiteral("sort")).toInt(), int(FoldersModel::Size));
        QVERIFY(!cena.noPainel(QStringLiteral("menu1_%1").arg(tamanho)));
    }

    // Mod 71595: sob o mouse, o alfinete de uma pasta a fixa.
    void oAlfineteFixa()
    {
        Cena cena;
        cena.abre();
        cena.abreDocumentos();
        QQuickItem *projetos = cena.linha(1, 0);
        QTest::mouseMove(&cena.painel, cena.em(projetos, 20));
        QQuickItem *alfinete = cena.noPainel(QStringLiteral("fixar1_0"));
        QVERIFY(alfinete);
        QTest::mouseMove(&cena.painel, cena.meio(alfinete));
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, cena.meio(alfinete));
        QCOMPARE(cena.nomes(0).value(4), QStringLiteral("Projetos"));
    }

    // Mod 71072 e 71358: um fixado arrastado para cima muda a ordem.
    void arrastarUmFixado()
    {
        Cena cena;
        cena.abre();
        const QPoint de = cena.em(cena.linha(0, 2), 60), para = cena.em(cena.linha(0, 0), 60);
        QTest::mousePress(&cena.painel, Qt::LeftButton, {}, de);
        QTest::mouseMove(&cena.painel, de - QPoint(0, 10));
        QTest::mouseMove(&cena.painel, para);
        QTest::mouseRelease(&cena.painel, Qt::LeftButton, {}, para);
        QCOMPARE(cena.nomes(0).mid(0, 3), (QStringList{"Downloads", "Área de Trabalho", "Documentos"}));
        QVERIFY(cena.opcoes.value(QStringLiteral("folderPins")).toString().startsWith(QLatin1String("pins\nplace:downloads\n")));
    }

    // Mod 69784 e 71333: um arquivo arrastado 6 px pergunta na primeira vez; "Movidos" lembra e
    // o próximo sai direto; enquanto sai, a superfície só fica com o painel.
    void arrastarUmArquivoParaFora()
    {
        Cena cena;
        cena.abre();
        cena.abreDocumentos();
        QSignalSpy arrastos(cena.pastas, &FoldersModel::dragRequested);
        const QPoint de = cena.em(cena.linha(1, 2), 60);
        QTest::mousePress(&cena.painel, Qt::LeftButton, {}, de);
        QTest::mouseMove(&cena.painel, de + QPoint(3, 0));
        QVERIFY(!cena.pastas->asking());
        QTest::mouseMove(&cena.painel, de + QPoint(12, 0));
        QTest::mouseRelease(&cena.painel, Qt::LeftButton, {}, de + QPoint(12, 0));
        QVERIFY(cena.pastas->asking());
        cena.avanca();
        QQuickItem *movidos = cena.noPainel(QStringLiteral("movidos"));
        QVERIFY(movidos);
        cena.clica(movidos);
        QCOMPARE(cena.opcoes.value(QStringLiteral("islandFolderDrag")).toInt(), 2);
        QTest::mousePress(&cena.painel, Qt::LeftButton, {}, de);
        QTest::mouseMove(&cena.painel, de + QPoint(0, 8));
        QCOMPARE(arrastos.size(), 1);
        QCOMPARE(arrastos[0][0].toString(), cena.casa + QLatin1String("/Documentos/notas.txt"));
        QCOMPARE(arrastos[0][1].toInt(), int(Qt::MoveAction));
        const QRectF area = cena.painel.rootObject()->property("areaDeEntrada").toRectF();
        QVERIFY(area.width() < cena.painel.width());
        cena.pastas->dragDone();
        QTest::mouseRelease(&cena.painel, Qt::LeftButton, {}, de + QPoint(0, 8));
        QCOMPARE(cena.painel.rootObject()->property("areaDeEntrada").toRectF(), QRectF(0, 0, cena.painel.width(), cena.painel.height()));
    }

    // Mod 69498-69590 e 71986-72035: arquivos de fora sobre o painel: a pasta sob eles acende, sem
    // os botões da linha; fora das linhas, a coluna da pasta fica contornada; soltos numa pasta,
    // vão para ela (o pedido ao KIO), ela abre ao lado e a fonte ouve "copiado" (quem move é o
    // KIO, nunca ela).
    void soltarArquivosNoPainel()
    {
        Cena cena;
        cena.abre();
        cena.abreDocumentos();
        QFile deFora(cena.pasta.filePath(QStringLiteral("de fora.txt")));
        QVERIFY(deFora.open(QIODevice::WriteOnly));
        deFora.close();
        QMimeData dados;
        dados.setUrls({QUrl::fromLocalFile(deFora.fileName())});
        const Qt::DropActions ambas = Qt::CopyAction | Qt::MoveAction;
        const QPointF downloads = cena.em(cena.linha(0, 2), 60);
        QDragEnterEvent entra(QPointF(downloads).toPoint(), ambas, &dados, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&cena.painel, &entra);
        QDragMoveEvent sobre(QPointF(downloads).toPoint(), ambas, &dados, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&cena.painel, &sobre);
        QVERIFY(sobre.isAccepted());
        QCOMPARE(sobre.dropAction(), Qt::MoveAction);
        QCOMPARE(cena.pastas->dropRow(), 2);
        QVERIFY(cena.linha(0, 2)->property("aceso").toBool());
        QVERIFY(!cena.linha(0, 2)->property("botoes").toBool());
        // Abaixo das linhas de Documentos: a pasta dela.
        const QPointF embaixo = cena.em(cena.linha(1, 2), 60) + QPoint(0, 60);
        QDragMoveEvent naColuna(QPointF(embaixo).toPoint(), ambas, &dados, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&cena.painel, &naColuna);
        QVERIFY(cena.noPainel(QStringLiteral("soltarNaColuna1")));
        QDragMoveEvent devolta(QPointF(downloads).toPoint(), ambas, &dados, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&cena.painel, &devolta);
        QSignalSpy pedidos(cena.pastas, &FoldersModel::dropRequested);
        QDropEvent solta(downloads, ambas, &dados, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&cena.painel, &solta);
        QCOMPARE(pedidos.size(), 1);
        QCOMPARE(pedidos[0][1].toUrl(), QUrl::fromLocalFile(cena.casa + QLatin1String("/Downloads")));
        QCOMPARE(pedidos[0][2].toInt(), int(Qt::MoveAction));
        QCOMPARE(solta.dropAction(), Qt::CopyAction);
        QCOMPARE(cena.pastas->dropRow(), -1);
        QCOMPARE(cena.pastas->columns().value(1).toMap().value(QStringLiteral("path")).toString(),
                 cena.casa + QLatin1String("/Downloads"));
        // Ctrl+Z pede o desfazer.
        QSignalSpy desfazer(cena.pastas, &FoldersModel::undoRequested);
        QTest::keyClick(&cena.painel, Qt::Key_Z, Qt::ControlModifier);
        QCOMPARE(desfazer.size(), 1);
    }

    // Mod 117508-117599: arquivos parados no item das pastas o acendem e, 0,6 s depois, abrem o
    // painel delas, sem tomar os cliques; saídos, ele fecha.
    void arquivosNoItemAbremOPainel()
    {
        Cena cena;
        QMimeData dados;
        dados.setUrls({QUrl::fromLocalFile(cena.casa + QLatin1String("/Documentos/notas.txt"))});
        const QPointF item = Cena::meio(Cena::procura(cena.ilha.rootObject(), QStringLiteral("pastas")));
        QDragEnterEvent entra(QPointF(item).toPoint(), Qt::CopyAction | Qt::MoveAction, &dados, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&cena.ilha, &entra);
        QDragMoveEvent sobre(QPointF(item).toPoint(), Qt::CopyAction | Qt::MoveAction, &dados, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&cena.ilha, &sobre);
        QCOMPARE(cena.modelo.filesOnItem(), QStringLiteral("folders"));
        QVERIFY(!sobre.isAccepted() || sobre.dropAction() == Qt::IgnoreAction); // nada cai no item
        QCOMPARE(cena.modelo.openPanel(), QString());
        QTRY_COMPARE(cena.modelo.openPanel(), QStringLiteral("folders"));
        QVERIFY(cena.modelo.panelQuiet());
        QDragLeaveEvent sai;
        QCoreApplication::sendEvent(&cena.ilha, &sai);
        QCOMPARE(cena.modelo.filesOnItem(), QString());
        QTRY_COMPARE(cena.modelo.openPanel(), QString());
    }

    // Mod 71133: o mouse parado meio segundo numa foto mostra a miniatura grande.
    void aMiniaturaGrande()
    {
        Cena cena;
        cena.abre();
        cena.abreDocumentos();
        QTest::mouseMove(&cena.painel, cena.em(cena.linha(1, 1), 60));
        QVERIFY(!cena.noPainel(QStringLiteral("previa")));
        QTRY_VERIFY(cena.noPainel(QStringLiteral("previa")));
        // Sem miniaturas, nenhuma.
        cena.opcoes.setValue(QStringLiteral("islandFolderThumbnails"), 0);
        QTest::mouseMove(&cena.painel, cena.em(cena.linha(1, 2), 60));
        QTest::mouseMove(&cena.painel, cena.em(cena.linha(1, 1), 60));
        QTest::qWait(700);
        QVERIFY(!cena.noPainel(QStringLiteral("previa")));
    }

    // Mod: RowIn (70212-70232): ao abrir, as linhas entram subindo 6 px e clareando, uma 15 ms
    // depois da outra, em 0,18 s; sem animações, já no lugar.
    void asLinhasEntramSubindo()
    {
        Cena cena;
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, cena.meio(Cena::procura(cena.ilha.rootObject(), QStringLiteral("pastas"))));
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        QQuickItem *primeira = cena.linha(0, 0), *ultima = cena.linha(0, 5);
        QVERIFY(primeira && ultima);
        cena.avanca(0.1);
        const qreal entraPrimeira = primeira->property("entra").toReal(), entraUltima = ultima->property("entra").toReal();
        QVERIFY(entraPrimeira > entraUltima);
        QVERIFY(entraUltima > 0 && entraUltima < 1);
        QVERIFY(ultima->y() > 5 * 30.0 && ultima->y() < 5 * 30.0 + 6);
        cena.avanca(5);
        QCOMPARE(ultima->property("entra").toReal(), 1.0);
        QCOMPARE(ultima->y(), 5 * 30.0);
        // Uma pasta aberta: as linhas dela também.
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, cena.meio(cena.linha(0, 1)));
        QTRY_VERIFY(cena.linha(1, 2));
        QVERIFY(cena.linha(1, 2)->property("entra").toReal() < 1);
        cena.avanca(5);
        QCOMPARE(cena.linha(1, 2)->property("entra").toReal(), 1.0);
    }

    void semAnimacoesJaNoLugar()
    {
        Cena cena;
        cena.modelo.setAnimations(false, 0, 100, 0);
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, cena.meio(Cena::procura(cena.ilha.rootObject(), QStringLiteral("pastas"))));
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        QCOMPARE(cena.linha(0, 5)->property("entra").toReal(), 1.0);
        QCOMPARE(cena.linha(0, 5)->y(), 5 * 30.0);
    }
};

ILHA_TEST_MAIN(TestePastasImagem)
#include "teste_pastas_imagem.moc"
