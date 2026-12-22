// Os papéis de parede desenhados fora da tela (mod: WallpaperPanel, 72952-73389, a roda no item,
// 119970, e a transição, 72780-72866): o item na pílula abre o painel com a pasta, as transições
// e as imagens em páginas; o clique numa imagem e a roda no item pedem a troca (só o pedido: quem
// troca é o aplicativo); a superfície da transição desenha cada efeito. Imagens de verdade numa
// pasta temporária; nenhum papel de parede muda.
#include "aplicativo/options_binding.h"
#include "aplicativo/wallpaper_binding.h"
#include "aplicativo/wallpaper_change.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QDir>
#include <QImage>
#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>
#include <QTemporaryDir>

struct Cena {
    QTemporaryDir pasta;
    SettingsStore opcoes{pasta.filePath(QStringLiteral("ilharc")), padroesDoMod()};
    IslandModel modelo;
    QQuickView ilha;
    QQuickView painel;

    Cena()
    {
        bindOptions(opcoes, modelo);
        bindWallpapers(opcoes, modelo);
        opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        opcoes.setValue(QStringLiteral("islandVolume"), 0);
        opcoes.setValue(QStringLiteral("islandWallpaper"), 1);
        loadIslandSurface(ilha, &modelo, QSize(800, 600));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(1280, 800);
        loadPanelSurface(painel, &modelo, ilha.rootObject());
    }
    // Uma pasta com `n` imagens de verdade (f1.png...).
    QString fotos(int n)
    {
        const QString onde = pasta.filePath(QStringLiteral("Fotos de teste"));
        QDir().mkpath(onde);
        for (int i = 1; i <= n; ++i) {
            QImage foto(160, 90, QImage::Format_RGB32);
            foto.fill(QColor::fromHsv(i * 20 % 360, 200, 220));
            foto.save(onde + QStringLiteral("/f%1.png").arg(i));
        }
        return onde;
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
    QQuickItem *naIlha(const QString &nome) const { return procura(ilha.rootObject(), nome); }
    QQuickItem *noPainel(const QString &nome) const { return procura(painel.rootObject(), nome); }
    static QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
    void avanca(double segundos)
    {
        modelo.advanceTime(segundos);
        QMetaObject::invokeMethod(ilha.rootObject(), "avancar", Q_ARG(QVariant, segundos));
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, segundos));
    }
    void abre()
    {
        QQuickItem *botao = naIlha(QStringLiteral("papelDeParede"));
        QVERIFY(botao && botao->isVisible());
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio(botao));
        QCOMPARE(modelo.openPanel(), QStringLiteral("wallpaper"));
        (void)QTest::qWaitForWindowExposed(&painel);
        avanca(5);
    }
    QString texto(const QString &nome) const
    {
        QQuickItem *i = noPainel(nome);
        return i ? i->property("text").toString() : QStringLiteral("(sem %1)").arg(nome);
    }
    void roda(QQuickWindow &janela, QPoint p, int delta)
    {
        QWheelEvent e(p, janela.mapToGlobal(p), QPoint(), QPoint(0, delta), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(&janela, &e);
    }
};

class TestePapeisDeParedeImagem : public QObject {
    Q_OBJECT
private slots:
    // Mod 105792, 110901 e 72952-73389: o item com a dica; o painel com o nome da pasta, "Pasta",
    // as quatro transições (a escolhida acesa) e 12 imagens por página; a roda vira as páginas e
    // o rodapé diz qual; o clique numa imagem fecha o painel e pede a troca.
    void oPainelMostraEscolhe()
    {
        Cena cena;
        const QString pasta = cena.fotos(14);
        cena.opcoes.setValue(QStringLiteral("wallpaperFolder"), pasta);
        QCOMPARE(cena.naIlha(QStringLiteral("papelDeParede"))->property("nome").toString(),
                 QStringLiteral("Papel de parede (a roda: o próximo)"));
        cena.abre();
        QTRY_VERIFY(cena.noPainel(QStringLiteral("imagem:f12.png")));
        QCOMPARE(cena.texto(QStringLiteral("nomeDaPasta")), QStringLiteral("Fotos de teste"));
        QVERIFY(!cena.noPainel(QStringLiteral("imagem:f13.png")));
        QCOMPARE(cena.texto(QStringLiteral("rodapeDosPapeis")), QStringLiteral("1 / 2   (a roda do mouse vira as páginas)"));
        QQuickItem *conteudo = cena.noPainel(QStringLiteral("painelDosPapeisDeParede"));
        QCOMPARE(conteudo->implicitWidth(), 520.0);
        QCOMPARE(conteudo->implicitHeight(), 70 + 3 * 82 + 9.0);
        // Círculo, o padrão do mod, aceso; os outros não.
        QCOMPARE(cena.noPainel(QStringLiteral("transicao:1"))->property("escolhida").toBool(), true);
        QCOMPARE(cena.noPainel(QStringLiteral("transicao:0"))->property("escolhida").toBool(), false);
        // A miniatura (a própria imagem, sem uma no cache) lida.
        QTRY_VERIFY(Cena::procura(cena.noPainel(QStringLiteral("imagem:f1.png")), QStringLiteral("miniatura"))
                        ->property("pronta").toBool());

        cena.roda(cena.painel, Cena::meio(cena.noPainel(QStringLiteral("imagem:f5.png"))), -120);
        QTRY_VERIFY(cena.noPainel(QStringLiteral("imagem:f13.png")));
        QCOMPARE(cena.texto(QStringLiteral("rodapeDosPapeis")), QStringLiteral("2 / 2   (a roda do mouse vira as páginas)"));
        QCOMPARE(conteudo->implicitHeight(), 70 + 82 + 9.0);

        // Uma transição escolhida no painel fica guardada (mod 73277).
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(cena.noPainel(QStringLiteral("transicao:3"))));
        QCOMPARE(cena.opcoes.value(QStringLiteral("islandWallpaperTransition")).toInt(), 3);
        QTRY_VERIFY(cena.noPainel(QStringLiteral("transicao:3"))->property("escolhida").toBool());

        QSignalSpy pedidos(cena.modelo.wallpapers(), &WallpapersModel::changeRequested);
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(cena.noPainel(QStringLiteral("imagem:f14.png"))));
        QCOMPARE(pedidos.count(), 1);
        QCOMPARE(pedidos.at(0).at(0).toString(), pasta + QStringLiteral("/f14.png"));
        QCOMPARE(pedidos.at(0).at(1).toInt(), 3);
        QCOMPARE(cena.modelo.openPanel(), QString());
    }

    // Mod 73258 e 73297-73377: sem pasta, o que fazer; "Pasta" pede o seletor; uma pasta sem
    // imagens diz isso.
    void semPastaESemImagens()
    {
        Cena cena;
        cena.abre();
        QCOMPARE(cena.texto(QStringLiteral("nomeDaPasta")), QStringLiteral("Escolha a pasta com suas imagens"));
        QCOMPARE(cena.texto(QStringLiteral("rodapeDosPapeis")), QString());
        QSignalSpy seletor(cena.modelo.wallpapers(), &WallpapersModel::pickFolderRequested);
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(cena.noPainel(QStringLiteral("botaoDaPasta"))));
        QCOMPARE(seletor.count(), 1);
        const QString vazia = cena.pasta.filePath(QStringLiteral("vazia"));
        QDir().mkpath(vazia);
        cena.modelo.wallpapers()->folderPicked(QUrl::fromLocalFile(vazia));
        QTRY_COMPARE(cena.texto(QStringLiteral("rodapeDosPapeis")), QStringLiteral("Nenhuma imagem nesta pasta"));
        QCOMPARE(cena.texto(QStringLiteral("nomeDaPasta")), QStringLiteral("vazia"));
    }

    // Mod 119970: a roda no item pede a próxima imagem, sem abrir o painel.
    void aRodaNoItemPedeAProxima()
    {
        Cena cena;
        cena.opcoes.setValue(QStringLiteral("wallpaperFolder"), cena.fotos(3));
        QSignalSpy pedidos(cena.modelo.wallpapers(), &WallpapersModel::changeRequested);
        cena.roda(cena.ilha, Cena::meio(cena.naIlha(QStringLiteral("papelDeParede"))), -120);
        QTRY_COMPARE(pedidos.count(), 1);
        QVERIFY(pedidos.at(0).at(0).toString().endsWith(QLatin1String("/f1.png")));
        QCOMPARE(cena.modelo.openPanel(), QString());
    }

    // Mod 72780-72855: cada transição em 200 x 100, com uma imagem vermelha de 64 x 48.
    void cadaTransicao()
    {
        QTemporaryDir pasta;
        const QString foto = pasta.filePath(QStringLiteral("vermelha.png"));
        QImage vermelha(64, 48, QImage::Format_RGB32);
        vermelha.fill(Qt::red);
        vermelha.save(foto);
        QQuickView superficie;
        loadWallpaperSurface(superficie);
        superficie.resize(200, 100);
        superficie.show();
        QVERIFY(QTest::qWaitForWindowExposed(&superficie));
        QQuickItem *raiz = superficie.rootObject();
        raiz->setProperty("imagem", QUrl::fromLocalFile(foto));
        QTRY_COMPARE(raiz->property("estado").toString(), QStringLiteral("pronta"));
        auto quadro = [&](int tipo, double t) {
            raiz->setProperty("tipo", tipo);
            raiz->setProperty("t", t);
            return superficie.grabWindow().convertToFormat(QImage::Format_ARGB32);
        };
        auto vermelho = [](QRgb c) { return qRed(c) > 200 && qGreen(c) < 40 && qAlpha(c) > 240; };

        // Esmaecer: na metade, a cor em volta e a imagem a meia opacidade cada uma, uma sobre a
        // outra, como o mod as desenha (drawPicture, 72813): 75% opaca; no fim, tudo vermelho
        // (recortada para encher).
        QImage q = quadro(0, 0.5);
        QVERIFY2(qAbs(qAlpha(q.pixel(100, 50)) - 191) < 6, qPrintable(QString::number(qAlpha(q.pixel(100, 50)))));
        q = quadro(0, 1);
        QVERIFY(vermelho(q.pixel(0, 0)) && vermelho(q.pixel(199, 99)));

        // Círculo a partir do item (20, 50): na metade já cobre a origem, não o canto mais longe.
        raiz->setProperty("origem", QPointF(20, 50));
        q = quadro(1, 0.5);
        QVERIFY(vermelho(q.pixel(20, 50)));
        QCOMPARE(qAlpha(q.pixel(199, 0)), 0);
        QVERIFY(vermelho(quadro(1, 1).pixel(199, 0)));

        // Deslizar: vem da direita, de 40% a inteira (na metade, 70% em cada camada: 91%).
        q = quadro(2, 0.5);
        QCOMPARE(qAlpha(q.pixel(50, 50)), 0);
        QVERIFY2(qAbs(qAlpha(q.pixel(150, 50)) - 232) < 6, qPrintable(QString::number(qAlpha(q.pixel(150, 50)))));
        QVERIFY(vermelho(quadro(2, 1).pixel(1, 50)));

        // Zoom: maior e transparente no começo, no tamanho no fim.
        QCOMPARE(qAlpha(quadro(3, 0).pixel(100, 50)), 0);
        QVERIFY(vermelho(quadro(3, 1).pixel(0, 0)));

        // Uma imagem menor que a tela, inteira (o modo do Plasma), com a cor em volta.
        raiz->setProperty("modo", 1); // Image.PreserveAspectFit
        raiz->setProperty("fundo", QColor(Qt::blue));
        // (Outro modo relê a imagem no tamanho dele.)
        QTRY_VERIFY(vermelho(quadro(0, 1).pixel(100, 50)));
        QCOMPARE(QColor(quadro(0, 1).pixel(2, 50)), QColor(Qt::blue));
    }

    // Mod (111399-111406): o círculo da troca sai do item do papel de parede, também com entalhes, em que
    // ele está na superfície de um deles; em coordenadas da tela, dentro do corpo desse entalhe.
    void comEntalhesOCirculoSaiDoItemNoEntalhe()
    {
        Cena cena;
        cena.opcoes.setValue(QStringLiteral("islandPillNotches"), 3);
        const QSize tela(800, 600);
        // A ilha inteira não tem o item à mostra: a cena é só de entalhes.
        int achados = 0;
        for (int lugar = 0; lugar < 3; ++lugar) {
            QQuickView entalhe;
            loadIslandSurface(entalhe, &cena.modelo, tela, cena.modelo.notch(lugar));
            entalhe.show();
            (void)QTest::qWaitForWindowExposed(&entalhe);
            const QPointF canto = notchSurfaceTopLeft(lugar, tela, entalhe.rootObject()->width());
            const auto centro = wallpaperItemCenter(entalhe, canto);
            if (!centro)
                continue;
            ++achados;
            // Na altura da pílula, colada à borda de cima, e do lado da tela do entalhe.
            QVERIFY2(centro->y() > 0 && centro->y() < 30, qPrintable(QString::number(centro->y())));
            const QRectF corpo = entalhe.rootObject()->property("pilulaAberta").toRectF().translated(canto);
            QVERIFY2(corpo.contains(*centro), qPrintable(QString::number(centro->x())));
            QCOMPARE(entalhe.rootObject()->property("lugar").toInt(), lugar);
            if (lugar == 0)
                QVERIFY(centro->x() < tela.width() / 2);
            if (lugar == 2)
                QVERIFY(centro->x() > tela.width() / 2);
        }
        QCOMPARE(achados, 1);
    }
};

ILHA_TEST_MAIN(TestePapeisDeParedeImagem)
#include "teste_papeis_de_parede_imagem.moc"
