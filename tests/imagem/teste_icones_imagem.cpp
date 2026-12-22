// Os ícones que a ilha e as Configurações desenham vêm do módulo Ícones: dar uma cor
// própria a um ícone, pelo nome que o mod lhe dá, pinta o lugar onde ele é desenhado.
#include "aplicativo/icons_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "catalogo/options_catalog.h"
#include "desenho/settings_view.h"
#include "desenho/surface_view.h"
#include "icones/icon_resolver.h"
#include "icones/servidor_de_pacotes.h"
#include "modelo/island_model.h"

#include <QDir>
#include <QQmlComponent>
#include <QSignalSpy>

#include <QQuickItem>
#include <QQuickView>
#include <QTemporaryDir>

static const QColor kVermelho(0xFF, 0x00, 0x00);

static QQuickItem *procura(QQuickItem *raiz, const QString &nome)
{
    if (raiz->objectName() == nome)
        return raiz;
    for (QQuickItem *filho : raiz->childItems())
        if (QQuickItem *achado = procura(filho, nome))
            return achado;
    return nullptr;
}

// Quantos pixels vermelhos há na área do item.
static int vermelhos(QQuickView &view, const QString &nome)
{
    QQuickItem *item = procura(view.rootObject(), nome);
    if (!item)
        qFatal("item %s não existe", qPrintable(nome));
    const QImage imagem = view.grabWindow().convertToFormat(QImage::Format_ARGB32);
    // A janela pode ainda não ter o tamanho novo: só o que dela já existe.
    const QRect area = item->mapRectToScene(QRectF(0, 0, item->width(), item->height())).toRect() & imagem.rect();
    int n = 0;
    for (int y = area.top(); y <= area.bottom(); ++y)
        for (int x = area.left(); x <= area.right(); ++x) {
            const QRgb p = imagem.pixel(x, y);
            n += qRed(p) > 90 && qGreen(p) < 40 && qBlue(p) < 40; // traço fino: a suavização clareia
        }
    return n;
}

static const char kSvgCheio[] =
    "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"24\" height=\"24\" viewBox=\"0 0 24 24\">"
    "<rect width=\"24\" height=\"24\"/></svg>";

// As Configurações na aba Ícones, com o armazenamento e o módulo Ícones ligados como no
// aplicativo, tudo em pastas temporárias, e os seletores do KDE desligados.
struct AbaIcones {
    QTemporaryDir pasta;
    ServidorDePacotes servidor{kSvgCheio};
    SettingsStore opcoes{pasta.filePath("ilharc"), padroesDoMod()};
    OptionsCatalog catalogo{&opcoes};
    IconResolver icones{pasta.filePath("dados"), servidor.endereco()};
    QQuickView view;
    std::unique_ptr<QSignalSpy> dialogos;

    AbaIcones()
    {
        bindIcons(opcoes, icones, &catalogo);
        loadSettingsWindow(view, &catalogo, &icones);
        view.rootObject()->setProperty("comDialogos", false);
        dialogos = std::make_unique<QSignalSpy>(view.rootObject(), SIGNAL(dialogoPedido(QString, QString)));
        view.rootObject()->setProperty("abaAtual", 5);
        view.show();
        (void)QTest::qWaitForWindowExposed(&view);
        view.grabWindow();
    }
    QQuickItem *item(const QString &nome)
    {
        QQuickItem *achado = procura(view.rootObject(), nome);
        if (!achado)
            qFatal("item %s não existe", qPrintable(nome));
        return achado;
    }
    // Rola a página até o item e clica no meio dele (ou no ponto dado, dentro dele).
    void clica(const QString &nome, QPointF ponto = QPointF(-1, -1))
    {
        QQuickItem *alvo = item(nome);
        QQuickItem *pagina = item("pagina");
        const qreal y = alvo->mapToItem(pagina, QPointF(0, 0)).y() + pagina->property("contentY").toReal();
        const qreal fim = qMax(0.0, pagina->property("contentHeight").toReal() - pagina->height());
        pagina->setProperty("contentY", qBound(0.0, y - 60, fim));
        view.grabWindow();
        if (ponto.x() < 0)
            ponto = QPointF(alvo->width() / 2, alvo->height() / 2);
        QTest::mouseClick(&view, Qt::LeftButton, {}, alvo->mapToScene(ponto).toPoint());
    }
    QVariant guardado(const char *chave) { return opcoes.value(QLatin1String(chave)); }
};

class TesteIconesImagem : public QObject {
    Q_OBJECT

private slots:
    void aSetaOAlfineteEAEngrenagemSaoIconesDoPacote()
    {
        IconResolver icones;
        IslandModel modelo;
        modelo.setNow(QTime(14, 5));
        QQuickView view;
        loadIslandSurface(view, &modelo, QSize(1920, 1080), nullptr, &icones);
        QCOMPARE(view.status(), QQuickView::Ready);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));

        QCOMPARE(vermelhos(view, "seta"), 0);
        icones.setColor("chevron-up", kVermelho);
        QTRY_VERIFY(vermelhos(view, "seta") > 10);

        // A seta que mantém a ilha aberta é o alfinete; mantendo, o alfinete riscado do mod.
        modelo.setAutoHide(true);
        modelo.setArrowKeepsOpen(true);
        QTRY_COMPARE(vermelhos(view, "seta"), 0);
        icones.setColor("pin", kVermelho);
        QTRY_VERIFY(vermelhos(view, "seta") > 10);
        QTest::mouseClick(&view, Qt::LeftButton, {},
                          procura(view.rootObject(), "seta")->mapToScene(QPointF(13, 13)).toPoint());
        QTRY_COMPARE(vermelhos(view, "seta"), 0);
        icones.setColor("unpin", kVermelho);
        QTRY_VERIFY(vermelhos(view, "seta") > 10);

        // Da pílula desenhada, não da janela: com o mouse na seta, a dica alarga a superfície e o
        // tamanho novo da janela chega um passo depois (issue 95).
        const QPointF meio = view.rootObject()->property("areaDaPilula").toRectF().center();
        QTest::mouseClick(&view, Qt::RightButton, {}, (meio - QPointF(30, 0)).toPoint());
        QVERIFY(modelo.gearVisible());
        QTRY_VERIFY(procura(view.rootObject(), "engrenagem")->isVisible());
        QTRY_COMPARE(view.height(), 6 + 30 + 42);
        QCOMPARE(vermelhos(view, "engrenagem"), 0);
        icones.setColor("settings", kVermelho);
        QTRY_VERIFY(vermelhos(view, "engrenagem") > 10);
    }

    void asAbasEOsCartoesTemOIconeQueOModLhesDa()
    {
        QTemporaryDir pasta;
        SettingsStore opcoes(pasta.filePath("ilharc"), OptionsCatalog::storageOptions());
        OptionsCatalog catalogo(&opcoes);
        IconResolver icones;
        QQuickView view;
        loadSettingsWindow(view, &catalogo, &icones);
        QCOMPARE(view.status(), QQuickView::Ready);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));

        // A aba Aparência (a quinta) tem o ícone "personalize" (mod: 43116-43122).
        QCOMPARE(catalogo.tabs().at(4).toMap().value("id").toString(), QStringLiteral("Look"));
        QCOMPARE(vermelhos(view, "aba4"), 0);
        icones.setColor("personalize", kVermelho);
        QTRY_VERIFY(vermelhos(view, "aba4") > 10);
        QCOMPARE(vermelhos(view, "aba3"), 0);
        // A aba Estilo desenha um ícone fora dos 217, com substituto registrado.
        QVERIFY(!icones.image(catalogo.tabs().at(1).toMap().value("glyph").toString(), 16, Qt::white).isNull());

        // Na aba Esconder, o primeiro cartão com ícone: o do catálogo.
        QCOMPARE(catalogo.tabs().at(3).toMap().value("id").toString(), QStringLiteral("Hide"));
        view.rootObject()->setProperty("abaAtual", 3);
        QString comIcone, glifo;
        for (const QVariant &linha : catalogo.rows(QStringLiteral("Hide"), QString())) {
            glifo = linha.toMap().value("glyph").toString();
            if (!glifo.isEmpty()) {
                comIcone = linha.toMap().value("id").toString();
                break;
            }
        }
        QVERIFY(!comIcone.isEmpty());
        QCOMPARE(vermelhos(view, "cartao:" + comIcone), 0);
        icones.setColor(glifo, kVermelho);
        QTRY_VERIFY(vermelhos(view, "cartao:" + comIcone) > 10);
    }

    void aListaDePacotesMostraOsOnzeComOrigemELicencaEGravaOClicado()
    {
        AbaIcones aba;
        QCOMPARE(aba.catalogo.tabs().at(5).toMap().value("id").toString(), QStringLiteral("Icons"));
        // O embutido primeiro e escolhido; os do Windows não existem.
        QVERIFY(!procura(aba.view.rootObject(), "pacote0"));
        QVERIFY(!procura(aba.view.rootObject(), "pacote1"));
        QQuickItem *anterior = nullptr;
        for (int valor : {3, 2, 4, 5, 6, 7, 8, 9, 10, 11, 12}) {
            QQuickItem *linha = aba.item(QStringLiteral("pacote%1").arg(valor));
            QCOMPARE(linha->width(), 470.0);
            if (anterior)
                QCOMPARE(linha->y() - anterior->y(), 36.0);
            anterior = linha;
        }
        QCOMPARE(aba.item("pacote3")->property("nome").toString(), QStringLiteral("Fluent (embutido)"));
        QCOMPARE(aba.item("pacote3")->property("detalhe").toString(), QStringLiteral("Microsoft · MIT · 217/217"));
        QCOMPARE(aba.item("pacote6")->property("detalhe").toString(), QStringLiteral("Tabler · MIT · 217/217"));
        QVERIFY(aba.item("pacote3")->property("escolhido").toBool());
        QCOMPARE(aba.guardado("islandIconPack"), QVariant(3));
        if (qEnvironmentVariableIsSet("ILHA_SALVAR_IMAGEM"))
            aba.view.grabWindow().save(qEnvironmentVariable("ILHA_SALVAR_IMAGEM"));

        aba.clica("pacote2");
        QCOMPARE(aba.guardado("islandIconPack"), QVariant(2));
        QVERIFY(aba.item("pacote2")->property("escolhido").toBool());
        QVERIFY(!aba.item("pacote3")->property("escolhido").toBool());
        QCOMPARE(aba.servidor.pedidos(), 0);
    }

    void umPacoteOnlineEncheALinhaAoBaixarEALixeiraOApaga()
    {
        AbaIcones aba;
        QVERIFY(!aba.item("apagar5")->isVisible());
        aba.clica("pacote5", QPointF(40, 16));
        QCOMPARE(aba.guardado("islandIconPack"), QVariant(5));
        QTRY_VERIFY_WITH_TIMEOUT(aba.item("pacote5")->property("progresso").toReal() > 0, 20000);
        QTRY_VERIFY_WITH_TIMEOUT(aba.item("apagar5")->isVisible(), 20000);
        QCOMPARE(aba.item("pacote5")->property("nome").toString(), QStringLiteral("Lucide (online)"));
        QCOMPARE(aba.icones.icon("wifi").value("origin").toString(), QStringLiteral("pack"));

        const int pedidos = aba.servidor.pedidos();
        aba.clica("apagar5");
        QTRY_VERIFY(!aba.item("apagar5")->isVisible());
        QCOMPARE(aba.guardado("islandIconPack"), QVariant(3));
        QCOMPARE(aba.icones.icon("wifi").value("origin").toString(), QStringLiteral("embedded"));
        QCOMPARE(aba.servidor.pedidos(), pedidos);
    }

    void osSeisGruposMostramTodosOsIconesECadaUmPodeSerTrocado()
    {
        AbaIcones aba;
        const QHash<QString, int> esperado{{"Status", 59}, {"Media", 11}, {"Controls", 31},
                                           {"Pill", 24}, {"Buttons", 67}, {"Other", 25}};
        for (auto grupo = esperado.begin(); grupo != esperado.end(); ++grupo) {
            QQuickItem *controle = aba.item("controle:icons:" + grupo.key());
            int celulas = 0;
            for (const QVariant &i : aba.icones.icons(grupo.key()))
                celulas += procura(controle, "icone:" + i.toMap().value("name").toString()) != nullptr;
            QCOMPARE(celulas, grupo.value());
        }

        // O clique pede uma imagem; o pincel, uma cor. Quem responde é o seletor do KDE.
        aba.clica("icone:wifi", QPointF(46, 40));
        QCOMPARE(aba.dialogos->count(), 1);
        QCOMPARE(aba.dialogos->last().at(0).toString(), QStringLiteral("imagem"));
        QCOMPARE(aba.dialogos->last().at(1).toString(), QStringLiteral("wifi"));
        aba.clica("pincel:wifi");
        QCOMPARE(aba.dialogos->count(), 2);
        QCOMPARE(aba.dialogos->last().at(0).toString(), QStringLiteral("cor"));
        QVERIFY(!aba.item("x:wifi")->isVisible());

        // O que o seletor de cor devolve: a célula passa a ter o ícone na cor e o "x".
        QCOMPARE(vermelhos(aba.view, "icone:wifi"), 0);
        aba.icones.setColor("wifi", kVermelho);
        QCOMPARE(aba.guardado("islandIconFiles").toString(), QStringLiteral("E701|#FF0000\n"));
        QTRY_VERIFY(vermelhos(aba.view, "icone:wifi") > 10);
        QVERIFY(aba.item("x:wifi")->isVisible());
        if (qEnvironmentVariableIsSet("ILHA_SALVAR_IMAGEM"))
            aba.view.grabWindow().save(qEnvironmentVariable("ILHA_SALVAR_IMAGEM"));

        aba.clica("x:wifi");
        QCOMPARE(aba.guardado("islandIconFiles").toString(), QString());
        QTRY_COMPARE(vermelhos(aba.view, "icone:wifi"), 0);
        QVERIFY(!aba.item("x:wifi")->isVisible());
    }

    void aPastaDoUsuarioEEscolhidaPeloSeletorEOsIconesSaoSalvosNela()
    {
        AbaIcones aba;
        QTemporaryDir minha;
        // Sem pasta, "Sua pasta…" pede o seletor em vez de virar o pacote.
        aba.clica("pacote12", QPointF(40, 16));
        QCOMPARE(aba.dialogos->count(), 1);
        QCOMPARE(aba.dialogos->last().at(0).toString(), QStringLiteral("pasta"));
        QCOMPARE(aba.guardado("islandIconPack"), QVariant(3));
        QVERIFY(aba.catalogo.state("choice:IconFolder").value("dimmed").toBool());

        // O que o seletor de pasta faz ao aceitar.
        aba.icones.chooseFolder(QUrl::fromLocalFile(minha.path()));
        aba.icones.choosePack(IconResolver::Folder);
        QCOMPARE(aba.guardado("islandIconFolder").toString(), minha.path());
        QCOMPARE(aba.guardado("islandIconPack"), QVariant(12));
        QVERIFY(!aba.catalogo.state("choice:IconFolder").value("dimmed").toBool());
        QTRY_COMPARE(aba.item("pacote12")->property("nome").toString(), QDir(minha.path()).dirName());

        // "Salvar os ícones", o terceiro botão da linha da pasta.
        QQuickItem *salvar = procura(aba.item("controle:choice:IconFolder"), "segmento2");
        QVERIFY(salvar);
        aba.clica("cartao:choice:IconFolder",
                  salvar->mapToItem(aba.item("cartao:choice:IconFolder"), QPointF(salvar->width() / 2, 16)));
        QCOMPARE(QDir(minha.path()).entryList(QDir::Files).size(), 217);
        QVERIFY(QFile::exists(minha.filePath("wifi.svg")));

        // Com a pasta como pacote, "Cores dos ícones" deixa de estar esmaecida.
        QVERIFY(!aba.catalogo.state("choice:IconColors").value("dimmed").toBool());
    }

    void osSeletoresDoKdeCarregamSemAbrir()
    {
        // Só cria os três seletores (pasta, imagem, cor); abrir é sempre um clique do usuário.
        IconResolver icones;
        QQmlEngine engine;
        installIcons(&engine, &icones);
        QQmlComponent componente(&engine, QUrl(QStringLiteral("qrc:/ilha/Dialogos.qml")));
        std::unique_ptr<QObject> seletores(componente.create());
        QVERIFY2(seletores, qPrintable(componente.errorString()));
        QVERIFY(seletores->metaObject()->indexOfMethod("abre(QVariant,QVariant)") >= 0);
    }

    void todoIconePedidoPeloCatalogoTemImagem()
    {
        QTemporaryDir pasta;
        SettingsStore opcoes(pasta.filePath("ilharc"), OptionsCatalog::storageOptions());
        OptionsCatalog catalogo(&opcoes);
        catalogo.setMonitorCount(2);
        IconResolver icones;
        int comIcone = 0;
        for (const QVariant &aba : catalogo.tabs()) {
            const QVariantMap a = aba.toMap();
            QVERIFY2(!icones.image(a.value("glyph").toString(), 16, Qt::white).isNull(),
                     qPrintable(a.value("id").toString()));
            for (const QVariant &linha : catalogo.rows(a.value("id").toString(), QString())) {
                const QString glifo = linha.toMap().value("glyph").toString();
                if (glifo.isEmpty())
                    continue;
                ++comIcone;
                QVERIFY2(!icones.image(glifo, 16, Qt::white).isNull(),
                         qPrintable(linha.toMap().value("id").toString()));
            }
        }
        QCOMPARE(comIcone, 196); // 192 sem as quatro chaves do vidro (E771, F4A5, E81E e E771)
    }
};

ILHA_TEST_MAIN(TesteIconesImagem)
#include "teste_icones_imagem.moc"
