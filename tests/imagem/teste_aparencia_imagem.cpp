// A aba Aparência na imagem: para cada valor gravado no arquivo de configuração, as
// cores e as medidas da pílula desenhada fora da tela. Valores esperados: tabela
// "Valores visuais" da especificação.
#include "aplicativo/look_sources_binding.h"
#include "aplicativo/options_binding.h"
#include "apoio/fake_look_sources.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QFile>
#include <QFontDatabase>
#include <QFontInfo>
#include <QImage>
#include <QQuickItem>
#include <QQuickView>
#include <QTemporaryDir>
#include <memory>

static QString nome(QRgb p) { return QColor::fromRgba(p).name(QColor::HexArgb); }

static bool perto(QRgb a, QRgb b, int folga = 2)
{
    return qAbs(qRed(a) - qRed(b)) <= folga && qAbs(qGreen(a) - qGreen(b)) <= folga
        && qAbs(qBlue(a) - qBlue(b)) <= folga && qAbs(qAlpha(a) - qAlpha(b)) <= folga;
}

static int distancia(QRgb a, QRgb b)
{
    return qAbs(qRed(a) - qRed(b)) + qAbs(qGreen(a) - qGreen(b)) + qAbs(qBlue(a) - qBlue(b));
}

#define COMPARA_PIXEL(a, b) QVERIFY2(perto(a, b), qPrintable(nome(a) + " x " + nome(b)))

// Uma ilha inteira, do arquivo de configuração à janela fora da tela.
struct Ilha {
    QTemporaryDir pasta;
    std::unique_ptr<SettingsStore> opcoes;
    IslandModel modelo;
    FakeSystemColors sistema{QColor(0x3D, 0xAE, 0xE9), true};
    FakeWindowColor janela;
    QQuickView view;

    explicit Ilha(const QByteArray &arquivo = {})
    {
        const QString caminho = pasta.filePath(QStringLiteral("ilharc"));
        QFile f(caminho);
        if (f.open(QIODevice::WriteOnly))
            f.write(arquivo);
        f.close();
        opcoes = std::make_unique<SettingsStore>(caminho, padroesDoMod());
        bindLookSources(sistema, janela, modelo);
        bindOptions(*opcoes, modelo);
        modelo.setNow(QTime(14, 5));
        loadIslandSurface(view, &modelo);
        view.show();
    }

    bool pronta() { return view.status() == QQuickView::Ready && QTest::qWaitForWindowExposed(&view); }
    QImage imagem() { return view.grabWindow().convertToFormat(QImage::Format_ARGB32); }
    QRect pilula() const { return view.rootObject()->property("areaDaPilula").toRectF().toRect(); }
    QQuickItem *item(const char *name) const
    {
        return view.rootObject()->findChild<QQuickItem *>(QLatin1String(name));
    }
    QRect area(const char *name) const
    {
        const QQuickItem *i = item(name);
        return i->mapRectToScene(QRectF(0, 0, i->width(), i->height())).toRect();
    }
    // Um ponto do preenchimento: dentro do espaço da ponta, a meia altura, longe do texto e da borda.
    QPoint preenchimento() const { return {pilula().left() + 6, pilula().center().y()}; }

    // O pixel da área que mais se afasta do fundo: a tinta do texto ou do ícone.
    static QRgb tinta(const QImage &imagem, const QRect &area, QRgb fundo)
    {
        QRgb melhor = fundo;
        for (int y = area.top(); y <= area.bottom(); ++y)
            for (int x = area.left(); x <= area.right(); ++x)
                if (distancia(imagem.pixel(x, y), fundo) > distancia(melhor, fundo))
                    melhor = imagem.pixel(x, y);
        return melhor;
    }
};

class TesteAparenciaImagem : public QObject {
    Q_OBJECT
private slots:
    // --- Cores ---

    void cadaConjuntoDeCores_data()
    {
        QTest::addColumn<QByteArray>("arquivo");
        QTest::addColumn<bool>("escuro");
        QTest::addColumn<QColor>("fundo");
        QTest::addColumn<QColor>("texto");
        QTest::addColumn<QColor>("icones");
        const QColor branco(255, 255, 255), preto(0, 0, 0);
        const QColor claro(245, 245, 247), escuroDoClaro(5, 5, 8);
        QTest::newRow("preto") << QByteArray("islandTheme=0") << true << preto << branco << branco;
        QTest::newRow("grafite") << QByteArray("islandTheme=1") << true << QColor(43, 43, 48) << branco << branco;
        QTest::newRow("claro") << QByteArray("islandTheme=2") << true << claro << escuroDoClaro << escuroDoClaro;
        QTest::newRow("destaque") << QByteArray("islandTheme=3") << true << QColor(0x1C, 0x51, 0x6C) << branco << branco;
        QTest::newRow("automatico no escuro") << QByteArray("islandTheme=5") << true << preto << branco << branco;
        QTest::newRow("automatico no claro") << QByteArray("islandTheme=5") << false << claro << escuroDoClaro << escuroDoClaro;
        QTest::newRow("invertido no escuro") << QByteArray("islandTheme=6") << true << claro << escuroDoClaro << escuroDoClaro;
        QTest::newRow("invertido no claro") << QByteArray("islandTheme=6") << false << preto << branco << branco;
        QTest::newRow("cores proprias padrao") << QByteArray("islandTheme=7") << true << QColor(0x1C, 0x1C, 0x1E)
                                               << branco << QColor(0x64, 0xD2, 0xFF);
        // Fundo #203040, texto #FFEE00, ícones #FF4080.
        QTest::newRow("cores proprias escolhidas")
            << QByteArray("islandTheme=7\nislandColorBackground=2109504\nislandColorText=16772608\n"
                          "islandColorIcons=16728192")
            << true << QColor(0x20, 0x30, 0x40) << QColor(0xFF, 0xEE, 0x00) << QColor(0xFF, 0x40, 0x80);
    }

    void cadaConjuntoDeCores()
    {
        QFETCH(QByteArray, arquivo);
        QFETCH(bool, escuro);
        QFETCH(QColor, fundo);
        QFETCH(QColor, texto);
        QFETCH(QColor, icones);
        Ilha ilha(arquivo + "\n");
        ilha.sistema.set(QColor(0x3D, 0xAE, 0xE9), escuro);
        ilha.modelo.look()->advance(1);
        QVERIFY(ilha.pronta());
        const QImage imagem = ilha.imagem();
        if (qEnvironmentVariableIsSet("ILHA_SALVAR_IMAGEM"))
            imagem.save(qEnvironmentVariable("ILHA_SALVAR_IMAGEM") + QLatin1Char('/')
                        + QLatin1String(QTest::currentDataTag()) + QLatin1String(".png"));
        COMPARA_PIXEL(imagem.pixel(ilha.preenchimento()), fundo.rgba());
        // Os traços têm bordas suavizadas; o pixel mais cheio chega perto da cor.
        const QRgb tintaDoTexto = Ilha::tinta(imagem, ilha.area("hora"), fundo.rgba());
        QVERIFY2(perto(tintaDoTexto, texto.rgba(), 12), qPrintable(nome(tintaDoTexto)));
        const QRgb tintaDoIcone = Ilha::tinta(imagem, ilha.area("seta"), fundo.rgba());
        QVERIFY2(distancia(tintaDoIcone, icones.rgba()) < distancia(tintaDoIcone, fundo.rgba()),
                 qPrintable(nome(tintaDoIcone)));
        if (icones != texto)
            QVERIFY2(distancia(tintaDoIcone, icones.rgba()) < distancia(tintaDoIcone, texto.rgba()),
                     qPrintable(nome(tintaDoIcone)));
    }

    void aIlhaSegueACorDoAplicativoEmPrimeiroPlano()
    {
        Ilha ilha("islandWindowColor=1\n");
        QVERIFY(ilha.pronta());
        COMPARA_PIXEL(ilha.imagem().pixel(ilha.preenchimento()), qRgb(0, 0, 0));
        ilha.janela.set(QColor(0xFF, 0x80, 0x00));
        // #FF8000 × 0,55, escurecido até o branco se ler (Gurim OS).
        QTRY_VERIFY(perto(ilha.imagem().pixel(ilha.preenchimento()), qRgb(0x77, 0x3C, 0)));
    }

    void aTrocaDeCoresNaoEInstantaneaETerminaNaCorEscolhida()
    {
        Ilha ilha;
        QVERIFY(ilha.pronta());
        ilha.opcoes->setValue(QStringLiteral("islandTheme"), 2);
        // Logo depois da troca a pílula ainda está quase preta; os tempos da curva são
        // conferidos no teste de cena, sem relógio.
        QVERIFY(qRed(ilha.imagem().pixel(ilha.preenchimento())) < 120);
        QVERIFY(ilha.modelo.look()->changing());
        // Quem avança a troca é o relógio de quadros do desenho.
        QTRY_VERIFY(!ilha.modelo.look()->changing());
        COMPARA_PIXEL(ilha.imagem().pixel(ilha.preenchimento()), qRgb(245, 245, 247));
    }

    void aOpacidadeEDoFundoENaoDoTexto()
    {
        Ilha ilha("islandOpacity=50\n");
        QVERIFY(ilha.pronta());
        const QImage imagem = ilha.imagem();
        const QRgb fundo = imagem.pixel(ilha.preenchimento());
        QVERIFY2(qAlpha(fundo) >= 126 && qAlpha(fundo) < 160, qPrintable(nome(fundo))); // Gurim OS: 50% ou o mínimo legível
        const QRgb texto = Ilha::tinta(imagem, ilha.area("hora"), fundo);
        QVERIFY2(perto(texto, qRgba(255, 255, 255, 255), 12), qPrintable(nome(texto)));
    }

    // --- Medidas da pílula ---

    void aBordaEUmTracoInternoDe1PxComACorDoTextoA10PorCento_data()
    {
        QTest::addColumn<QByteArray>("arquivo");
        QTest::addColumn<QColor>("borda");
        QTest::addColumn<QColor>("dentro");
        QTest::newRow("padrao") << QByteArray() << QColor(26, 26, 26) << QColor(0, 0, 0);
        QTest::newRow("metade") << QByteArray("islandEdge=50") << QColor(13, 13, 13) << QColor(0, 0, 0);
        QTest::newRow("sem borda") << QByteArray("islandEdge=0") << QColor(0, 0, 0) << QColor(0, 0, 0);
        // Claro: (245, 245, 247) com 10% de (5, 5, 8).
        QTest::newRow("claro") << QByteArray("islandTheme=2") << QColor(221, 221, 223) << QColor(245, 245, 247);
    }

    void aBordaEUmTracoInternoDe1PxComACorDoTextoA10PorCento()
    {
        QFETCH(QByteArray, arquivo);
        QFETCH(QColor, borda);
        QFETCH(QColor, dentro);
        Ilha ilha(arquivo + "\n");
        QVERIFY(ilha.pronta());
        const QImage imagem = ilha.imagem();
        const QRect p = ilha.pilula();
        // No trecho reto, entre a ponta redonda e a hora.
        const int x = p.left() + p.height() / 2;
        COMPARA_PIXEL(imagem.pixel(x, p.top()), borda.rgba());
        COMPARA_PIXEL(imagem.pixel(x, p.bottom()), borda.rgba());
        COMPARA_PIXEL(imagem.pixel(x, p.top() + 1), dentro.rgba());
        COMPARA_PIXEL(imagem.pixel(x, p.bottom() - 1), dentro.rgba());
        QCOMPARE(qAlpha(imagem.pixel(x, p.top() - 1)), 0);
        QCOMPARE(qAlpha(imagem.pixel(x, p.bottom() + 1)), 0);
    }

    void aAlturaEOTamanhoMudamAPilula_data()
    {
        QTest::addColumn<QByteArray>("arquivo");
        QTest::addColumn<int>("topo");
        QTest::addColumn<int>("altura");
        QTest::newRow("padrao") << QByteArray() << 6 << 30;
        QTest::newRow("altura 70%") << QByteArray("islandPillHeight=70") << 6 << 21;
        QTest::newRow("altura 130%") << QByteArray("islandPillHeight=130") << 6 << 39;
        QTest::newRow("altura acima da faixa") << QByteArray("islandPillHeight=400") << 6 << 39;
        // A distância da borda é a da aba Posição (islandGap), que o tamanho não muda (mod:
        // margin = GapShown() × DPI, 106758; o kPillTopGap × escala é só a folga da janela).
        QTest::newRow("tamanho 150%") << QByteArray("islandSize=150") << 6 << 45;
        QTest::newRow("tamanho 70%") << QByteArray("islandSize=70") << 6 << 21;
        QTest::newRow("distância da borda 20") << QByteArray("islandGap=20") << 20 << 30;
    }

    void aAlturaEOTamanhoMudamAPilula()
    {
        QFETCH(QByteArray, arquivo);
        QFETCH(int, topo);
        QFETCH(int, altura);
        Ilha ilha(arquivo + "\n");
        QVERIFY(ilha.pronta());
        const QImage imagem = ilha.imagem();
        // Medido na imagem: a faixa opaca da coluna do meio da pílula.
        const int x = ilha.pilula().center().x();
        int primeira = -1, ultima = -1;
        for (int y = 0; y < imagem.height(); ++y)
            if (qAlpha(imagem.pixel(x, y)) == 255) {
                if (primeira < 0)
                    primeira = y;
                ultima = y;
            }
        QCOMPARE(primeira, topo);
        QCOMPARE(ultima - primeira + 1, altura);
    }

    void osCantosVaoDeRetosATotalmenteRedondos()
    {
        // Pílula de 30: raio 15 a 100%, 7,5 a 50%, 0 a 0%.
        // O ponto (2, 2) do canto fica fora do raio 15 e dentro do raio 7,5.
        struct Caso { const char *arquivo; bool canto; bool perto; };
        for (const Caso &caso : {Caso{"islandPillCorners=100\n", false, false},
                                 Caso{"islandPillCorners=50\n", false, true},
                                 Caso{"islandPillCorners=0\n", true, true}}) {
            Ilha ilha(caso.arquivo);
            QVERIFY(ilha.pronta());
            const QImage imagem = ilha.imagem();
            const QRect p = ilha.pilula();
            QVERIFY2((qAlpha(imagem.pixel(p.topLeft())) == 255) == caso.canto, caso.arquivo);
            QVERIFY2((qAlpha(imagem.pixel(p.bottomRight())) == 255) == caso.canto, caso.arquivo);
            QVERIFY2((qAlpha(imagem.pixel(p.topLeft() + QPoint(2, 2))) == 255) == caso.perto, caso.arquivo);
        }
    }

    void oEspacoNasPontasAfastaOConteudoDasPontas_data()
    {
        QTest::addColumn<QByteArray>("arquivo");
        QTest::addColumn<int>("espaco");
        QTest::newRow("padrao") << QByteArray() << 12;
        QTest::newRow("50%") << QByteArray("islandPillEnds=50") << 6;
        QTest::newRow("200%") << QByteArray("islandPillEnds=200") << 24;
    }

    void oEspacoNasPontasAfastaOConteudoDasPontas()
    {
        QFETCH(QByteArray, arquivo);
        QFETCH(int, espaco);
        Ilha ilha(arquivo + "\n");
        QVERIFY(ilha.pronta());
        const QImage imagem = ilha.imagem();
        const QRect p = ilha.pilula();
        // Primeira coluna com tinta de texto, fora das linhas da borda.
        int primeira = -1;
        for (int x = p.left() + 1; x < p.right() && primeira < 0; ++x)
            for (int y = p.top() + 2; y < p.bottom() - 1; ++y)
                if (qRed(imagem.pixel(x, y)) > 128)
                    primeira = x - p.left();
        // Os glifos têm até 2 px de folga lateral.
        QVERIFY2(primeira >= espaco && primeira <= espaco + 2, qPrintable(QString::number(primeira)));
        QCOMPARE(ilha.area("seta").right(), p.right() - espaco);
    }

    void oTamanhoDosIconesEDosTextos()
    {
        Ilha padrao;
        QVERIFY(padrao.pronta());
        QCOMPARE(padrao.item("hora")->property("font").value<QFont>().pixelSize(), 13);
        QCOMPARE(padrao.area("seta").size(), QSize(26, 26));

        Ilha maior("islandIconSize=150\nislandTextSize=150\n");
        QVERIFY(maior.pronta());
        QCOMPARE(maior.item("hora")->property("font").value<QFont>().pixelSize(), 20); // 19,5
        QCOMPARE(maior.area("seta").size(), QSize(39, 39));
        // O desenho do ícone cresce junto: mais tinta na vaga.
        auto tinta = [](Ilha &ilha) {
            const QImage imagem = ilha.imagem();
            const QRect a = ilha.area("seta");
            int claros = 0;
            for (int y = a.top(); y <= a.bottom(); ++y)
                for (int x = a.left(); x <= a.right(); ++x)
                    claros += qRed(imagem.pixel(x, y)) > 128;
            return claros;
        };
        const int tintaPadrao = tinta(padrao), tintaMaior = tinta(maior);
        QVERIFY2(tintaMaior > tintaPadrao * 1.2,
                 qPrintable(QStringLiteral("%1 x %2").arg(tintaMaior).arg(tintaPadrao)));
    }

    // --- Fontes ---

    void aFonteDaIlhaEADoRelogio()
    {
        // Duas famílias do sistema que não sejam a Inter embutida.
        QStringList familias;
        for (const QString &familia : QFontDatabase::families())
            if (!familia.startsWith(QLatin1String("Inter")) && QFontInfo(QFont(familia)).family() == familia
                && QFontDatabase::isSmoothlyScalable(familia) && familias.size() < 2)
                familias << familia;
        if (familias.size() < 2)
            QSKIP("Menos de duas famílias de fonte no sistema.");

        Ilha ilha;
        QVERIFY(ilha.pronta());
        auto familiaDaHora = [&ilha] {
            return QFontInfo(ilha.item("hora")->property("font").value<QFont>()).family();
        };
        QVERIFY2(familiaDaHora().startsWith(QLatin1String("Inter")), qPrintable(familiaDaHora()));
        ilha.opcoes->setValue(QStringLiteral("islandTextFont"), familias.at(0));
        QCOMPARE(familiaDaHora(), familias.at(0));
        ilha.opcoes->setValue(QStringLiteral("islandClockFont"), familias.at(1));
        QCOMPARE(familiaDaHora(), familias.at(1));
        // Continua seminegrito.
        QCOMPARE(ilha.item("hora")->property("font").value<QFont>().weight(), QFont::DemiBold);
        ilha.opcoes->setValue(QStringLiteral("islandClockFont"), QString());
        ilha.opcoes->setValue(QStringLiteral("islandTextFont"), QString());
        QVERIFY2(familiaDaHora().startsWith(QLatin1String("Inter")), qPrintable(familiaDaHora()));
    }

    // --- Realce sob o mouse e dicas ---

    void oItemSobOMouseGanhaUmRealce()
    {
        Ilha ilha;
        QVERIFY(ilha.pronta());
        const QRect p = ilha.pilula();
        const QRect seta = ilha.area("seta");
        // Acima do desenho da seta, dentro do realce: 4 px para dentro da pílula.
        const QPoint noRealce(seta.center().x(), p.top() + 5);
        const QPoint acimaDoRealce(seta.center().x(), p.top() + 2);
        COMPARA_PIXEL(ilha.imagem().pixel(noRealce), qRgb(0, 0, 0));

        QTest::mouseMove(&ilha.view, seta.center());
        // A cor do texto a 16% sobre o preto.
        QTRY_VERIFY(perto(ilha.imagem().pixel(noRealce), qRgb(41, 41, 41)));
        QMetaObject::invokeMethod(ilha.view.rootObject(), "avancar", Q_ARG(QVariant, 5.0)); // já acendeu
        const QImage imagem = ilha.imagem();
        COMPARA_PIXEL(imagem.pixel(acimaDoRealce), qRgb(0, 0, 0));
        // 2 px além da vaga de cada lado, com pontas redondas; a hora fica sem realce.
        COMPARA_PIXEL(imagem.pixel(seta.left() - 2, p.center().y()), qRgb(41, 41, 41));
        COMPARA_PIXEL(imagem.pixel(seta.left() - 4, p.center().y()), qRgb(0, 0, 0));
        COMPARA_PIXEL(imagem.pixel(ilha.area("hora").center().x(), p.top() + 5), qRgb(0, 0, 0));

        ilha.opcoes->setValue(QStringLiteral("islandHoverHighlight"), 0);
        QTRY_VERIFY(perto(ilha.imagem().pixel(noRealce), qRgb(0, 0, 0)));
    }

    // Mod 109033 e 30491-30553: cada item acende e apaga a seu tempo (mola de 0,2 s): passando de um para
    // outro, o de antes apaga enquanto o novo acende. Com as animações parciais ou sem elas, na hora.
    static QList<QQuickItem *> realces(QQuickItem *em)
    {
        QList<QQuickItem *> achados;
        for (QQuickItem *filho : em->childItems()) {
            if (filho->objectName() == QLatin1String("realce") && filho->isVisible())
                achados << filho;
            achados << realces(filho);
        }
        return achados;
    }
    static void avanca(Ilha &ilha, double segundos)
    {
        QMetaObject::invokeMethod(ilha.view.rootObject(), "avancar", Q_ARG(QVariant, segundos));
    }

    void oRealceAcendeEApagaComAMolaEUmPassaParaOOutro()
    {
        Ilha ilha;
        QVERIFY(ilha.pronta());
        ilha.opcoes->setValue(QStringLiteral("islandWeather"), 1);
        QTRY_VERIFY(ilha.item("climaNaPilula")->isVisible());
        const QRect seta = ilha.area("seta");
        QTest::mouseMove(&ilha.view, QPoint(1, 1));
        QTest::mouseMove(&ilha.view, seta.center());
        QVERIFY(realces(ilha.view.rootObject()).isEmpty()); // começa apagado
        avanca(ilha, 0.05);
        QList<QQuickItem *> luzes = realces(ilha.view.rootObject());
        QCOMPARE(luzes.size(), 1);
        const qreal quase = luzes[0]->opacity();
        QVERIFY(quase > 0 && quase < 1);
        avanca(ilha, 0.05);
        QVERIFY(realces(ilha.view.rootObject())[0]->opacity() > quase);
        avanca(ilha, 5);
        QCOMPARE(realces(ilha.view.rootObject())[0]->opacity(), 1.0);
        QQuickItem *daSeta = realces(ilha.view.rootObject())[0];
        // Para outro item: o da seta apaga enquanto o novo acende.
        const QRect outro = ilha.area("climaNaPilula");
        QTest::mouseMove(&ilha.view, outro.center());
        avanca(ilha, 0.05);
        luzes = realces(ilha.view.rootObject());
        QCOMPARE(luzes.size(), 2);
        QVERIFY(daSeta->isVisible() && daSeta->opacity() < 1 && daSeta->opacity() > 0);
        QQuickItem *novo = luzes[0] == daSeta ? luzes[1] : luzes[0];
        QVERIFY(novo->opacity() > 0 && novo->opacity() < 1);
        avanca(ilha, 5);
        QVERIFY(!daSeta->isVisible());
        QCOMPARE(realces(ilha.view.rootObject()).size(), 1);
        // Fora da pílula, apaga.
        QTest::mouseMove(&ilha.view, QPoint(1, 1));
        avanca(ilha, 0.05);
        QVERIFY(realces(ilha.view.rootObject()).size() == 1 && realces(ilha.view.rootObject())[0]->opacity() < 1);
        avanca(ilha, 5);
        QVERIFY(realces(ilha.view.rootObject()).isEmpty());
    }

    void semAsAnimacoesTodasORealceAcendeENaHora_data()
    {
        QTest::addColumn<int>("nivel");
        QTest::newRow("parciais") << 1;
        QTest::newRow("nenhuma") << 2;
    }

    void semAsAnimacoesTodasORealceAcendeENaHora()
    {
        QFETCH(int, nivel);
        Ilha ilha;
        QVERIFY(ilha.pronta());
        ilha.modelo.setAnimations(true, nivel, 100, 0);
        QTest::mouseMove(&ilha.view, QPoint(1, 1));
        QTest::mouseMove(&ilha.view, ilha.area("seta").center());
        avanca(ilha, 0.01);
        QCOMPARE(realces(ilha.view.rootObject()).size(), 1);
        QCOMPARE(realces(ilha.view.rootObject())[0]->opacity(), 1.0);
        QTest::mouseMove(&ilha.view, QPoint(1, 1));
        avanca(ilha, 0.01);
        QVERIFY(realces(ilha.view.rootObject()).isEmpty());
    }

    void aDicaMostraONomeDoIconeSobOMouse()
    {
        Ilha ilha("islandTheme=1\n");
        QVERIFY(ilha.pronta());
        QQuickItem *dica = ilha.item("dica");
        QVERIFY(dica);
        QVERIFY(!dica->isVisible());

        const QRect seta = ilha.area("seta");
        // O mouse chega de fora: a mesma posição do teste anterior não gera movimento.
        QTest::mouseMove(&ilha.view, QPoint(1, 1));
        QTest::mouseMove(&ilha.view, seta.center());
        QTRY_VERIFY(dica->isVisible());
        QCOMPARE(dica->property("text").toString(), QStringLiteral("Minimizar"));
        QMetaObject::invokeMethod(ilha.view.rootObject(), "avancar", Q_ARG(QVariant, 1.0)); // já cresceu
        // Uma bolha 6 abaixo da pílula, centrada no ícone, com 26 de altura e 12 de cada lado do texto.
        const QRect p = ilha.pilula();
        const QRect bolha = ilha.area("dica");
        QCOMPARE(bolha.top(), p.bottom() + 1 + 6);
        QCOMPARE(bolha.height(), 26);
        QVERIFY2(qAbs(bolha.center().x() - seta.center().x()) <= 1, "fora do centro do ícone");
        const QImage imagem = ilha.imagem();
        QVERIFY(imagem.height() > bolha.bottom());
        // Com as cores da ilha (grafite) e o nome em texto claro.
        COMPARA_PIXEL(imagem.pixel(bolha.left() + 6, bolha.center().y()), qRgb(43, 43, 48));
        const QRgb texto = Ilha::tinta(imagem, bolha.adjusted(12, 5, -12, -5), qRgb(43, 43, 48));
        QVERIFY2(qRed(texto) > 180, qPrintable(nome(texto)));
        // A dica não recebe cliques.
        QVERIFY(!islandInputRegion(ilha.view).contains(bolha.center()));

        // Fora do ícone a dica some.
        QTest::mouseMove(&ilha.view, QPoint(p.left() + 3, p.center().y()));
        QTRY_VERIFY(!dica->isVisible());

        // Com as dicas desligadas, não aparece.
        ilha.opcoes->setValue(QStringLiteral("islandTips"), 0);
        QTest::mouseMove(&ilha.view, seta.center());
        QTest::qWait(50);
        QVERIFY(!dica->isVisible());
    }

    void aEngrenagemUsaAsCoresDaIlha()
    {
        Ilha ilha("islandTheme=2\n");
        QVERIFY(ilha.pronta());
        ilha.modelo.showGear();
        ilha.modelo.advanceTime(0.1); // recebe cliques com mais da metade à mostra
        QMetaObject::invokeMethod(ilha.view.rootObject(), "avancar", Q_ARG(QVariant, 1.0)); // já entrou
        QTRY_VERIFY(ilha.view.rootObject()->property("areaDaEngrenagem").toRectF().height() > 0);
        const QRect bolha = ilha.view.rootObject()->property("areaDaEngrenagem").toRectF().toRect();
        QTRY_VERIFY(ilha.imagem().height() > bolha.bottom());
        COMPARA_PIXEL(ilha.imagem().pixel(bolha.left() + 6, bolha.center().y()), qRgb(245, 245, 247));
    }
};

ILHA_TEST_MAIN(TesteAparenciaImagem)
#include "teste_aparencia_imagem.moc"
