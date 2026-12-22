// Desenha a ilha em cada estilo fora da tela, em uma tela de 800 × 300, e mede a imagem
// contra as medidas do mod: Barra de 28, de 46 em pé, cantos de dentro de 8, 14 e 22.
#include "apoio/teste.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <cmath>

#include <QFile>
#include <QHash>
#include <QImage>
#include <QQuickItem>
#include <QQuickView>

struct Ilha {
    IslandModel modelo;
    QQuickView view;

    explicit Ilha(int estilo = IslandModel::BarStyle)
    {
        modelo.setNow(QTime(14, 5));
        modelo.setStyle(estilo);
        loadIslandSurface(view, &modelo, QSize(800, 300));
        view.show();
        (void)QTest::qWaitForWindowExposed(&view);
    }

    QImage imagem() { return view.grabWindow().convertToFormat(QImage::Format_ARGB32); }

    // O retângulo que envolve tudo o que foi pintado.
    QRect pintado()
    {
        const QImage image = imagem();
        QRect area;
        for (int y = 0; y < image.height(); ++y)
            for (int x = 0; x < image.width(); ++x)
                if (qAlpha(image.pixel(x, y)) > 0)
                    area |= QRect(x, y, 1, 1);
        return area;
    }

    // A hora, em coordenadas da superfície.
    QRectF hora()
    {
        QQuickItem *item = view.rootObject()->findChild<QQuickItem *>(QStringLiteral("hora"));
        return item->mapRectToScene(QRectF(0, 0, item->width(), item->height()));
    }
    bool temTintaBranca()
    {
        const QImage image = imagem();
        for (int y = 0; y < image.height(); ++y)
            for (int x = 0; x < image.width(); ++x)
                if (qAlpha(image.pixel(x, y)) > 200 && qRed(image.pixel(x, y)) > 200)
                    return true;
        return false;
    }
};

class TesteEstilosImagem : public QObject {
    Q_OBJECT
private slots:
    void aBarraOcupaALarguraDaTelaCom28DeAlturaSemCantosRedondos()
    {
        Ilha ilha;
        QTRY_COMPARE(ilha.view.size(), QSize(800, 28));
        QCOMPARE(ilha.pintado(), QRect(0, 0, 800, 28));
        const QImage image = ilha.imagem();
        for (const QPoint ponto : {QPoint(0, 0), QPoint(799, 0), QPoint(0, 26), QPoint(799, 26), QPoint(300, 14)})
            QCOMPARE(image.pixel(ponto), qRgba(0, 0, 0, 255));
        // Só a barra recebe cliques, e ela inteira.
        QCOMPARE(islandInputRegion(ilha.view), QRegion(0, 0, 800, 28));
    }

    // Mod (linha 108510): uma linha de 1 px, cor do texto a 8%, na borda de dentro.
    void aBarraTemUmaLinhaClaraNaBordaDeDentro()
    {
        Ilha ilha;
        const int cinza = qRed(ilha.imagem().pixel(300, 27));
        QVERIFY2(cinza >= 18 && cinza <= 23, qPrintable(QString::number(cinza))); // 255 × 0,08 = 20
    }

    void aBarraNaoTemASetaDeMinimizar()
    {
        Ilha ilha;
        QQuickItem *seta = ilha.view.rootObject()->findChild<QQuickItem *>(QStringLiteral("seta"));
        QVERIFY(seta);
        QVERIFY(!seta->isVisible());
        ilha.modelo.setStyle(IslandModel::IslandStyle);
        QVERIFY(seta->isVisible());
    }

    // Mod (linha 106522): à esquerda a 12 da ponta, no meio, ou à direita a 12 da ponta.
    void osItensDaBarraFicamAEsquerdaNoMeioOuADireita()
    {
        Ilha ilha;
        QVERIFY(ilha.temTintaBranca());
        QCOMPARE(qRound(ilha.hora().right()), 800 - 12); // automático: no fim
        ilha.modelo.setBarAlign(IslandModel::AlignStart);
        QCOMPARE(qRound(ilha.hora().left()), 12);
        ilha.modelo.setBarAlign(IslandModel::AlignCenter);
        QVERIFY2(qAbs(ilha.hora().center().x() - 400) <= 1, qPrintable(QString::number(ilha.hora().center().x())));
        ilha.modelo.setBarAlign(IslandModel::AlignEnd);
        QCOMPARE(qRound(ilha.hora().right()), 800 - 12);
        // Na altura, a hora fica no meio dos 28.
        QVERIFY2(qAbs(ilha.hora().center().y() - 14) <= 1, qPrintable(QString::number(ilha.hora().center().y())));
    }

    void aBarraNaLateralTem46DeLarguraEAAlturaDaTela()
    {
        Ilha ilha;
        ilha.modelo.setBarSide(IslandModel::BarLeft);
        QTRY_COMPARE(ilha.view.size(), QSize(46, 300));
        QCOMPARE(ilha.pintado(), QRect(0, 0, 46, 300));
        QCOMPARE(islandInputRegion(ilha.view), QRegion(0, 0, 46, 300));
        // A hora cabe deitada, no meio da largura.
        QVERIFY(ilha.hora().left() >= 0 && ilha.hora().right() <= 46);
        QVERIFY2(qAbs(ilha.hora().center().x() - 23) <= 1, qPrintable(QString::number(ilha.hora().center().x())));
    }

    // Mod (linhas 105171 e 106572): em pé, o relógio ocupa uma vaga de 40 ao longo da barra,
    // e esquerda, meio e direita viram em cima, meio e embaixo.
    void naLateralOsItensFicamEmCimaNoMeioOuEmbaixo()
    {
        Ilha ilha;
        ilha.modelo.setBarSide(IslandModel::BarRight);
        QCOMPARE(qRound(ilha.hora().center().y()), 300 - 12 - 20); // automático: no fim
        ilha.modelo.setBarAlign(IslandModel::AlignStart);
        QCOMPARE(qRound(ilha.hora().center().y()), 12 + 20);
        ilha.modelo.setBarAlign(IslandModel::AlignCenter);
        QCOMPARE(qRound(ilha.hora().center().y()), 150);
    }

    // Mod, FillInnerCorner (linha 5006): um quadrado do raio menos um quarto de círculo, na cor
    // da barra, nas duas pontas da borda de dentro.
    void osCantosDeDentroDaBarraDoTopoDescemNasDuasPontas()
    {
        Ilha ilha;
        ilha.modelo.setBarInnerCorners(2); // médios: 14
        QTRY_COMPARE(ilha.view.size(), QSize(800, 42));
        const QImage image = ilha.imagem();
        QCOMPARE(image.pixel(0, 29), qRgba(0, 0, 0, 255));
        QCOMPARE(image.pixel(799, 29), qRgba(0, 0, 0, 255));
        QCOMPARE(qAlpha(image.pixel(12, 40)), 0);
        QCOMPARE(qAlpha(image.pixel(787, 40)), 0);
        QCOMPARE(qAlpha(image.pixel(400, 29)), 0);
        // O canto termina no raio: nada pintado além dele.
        QCOMPARE(qAlpha(image.pixel(15, 29)), 0);
        // Os cantos não recebem cliques.
        QCOMPARE(islandInputRegion(ilha.view), QRegion(0, 0, 800, 28));
    }

    void osCantosDeDentroDaBarraLateralEntramNaTela_data()
    {
        QTest::addColumn<int>("lado");
        QTest::addColumn<QRect>("barra");
        QTest::addColumn<int>("juntoDaBarra");
        QTest::addColumn<int>("longeDaBarra");
        QTest::newRow("esquerda") << int(IslandModel::BarLeft) << QRect(0, 0, 46, 300) << 47 << 52;
        QTest::newRow("direita") << int(IslandModel::BarRight) << QRect(8, 0, 46, 300) << 6 << 1;
    }
    void osCantosDeDentroDaBarraLateralEntramNaTela()
    {
        QFETCH(int, lado);
        QFETCH(QRect, barra);
        QFETCH(int, juntoDaBarra);
        QFETCH(int, longeDaBarra);
        Ilha ilha;
        ilha.modelo.setBarSide(lado);
        ilha.modelo.setBarInnerCorners(1); // pequenos: 8
        QTRY_COMPARE(ilha.view.size(), QSize(54, 300));
        QCOMPARE(islandInputRegion(ilha.view), QRegion(barra));
        const QImage image = ilha.imagem();
        QCOMPARE(image.pixel(barra.center()), qRgba(0, 0, 0, 255));
        QCOMPARE(image.pixel(juntoDaBarra, 0), qRgba(0, 0, 0, 255));
        QCOMPARE(image.pixel(juntoDaBarra, 299), qRgba(0, 0, 0, 255));
        QCOMPARE(qAlpha(image.pixel(longeDaBarra, 6)), 0);
        QCOMPARE(qAlpha(image.pixel(longeDaBarra, 293)), 0);
        QCOMPARE(qAlpha(image.pixel(juntoDaBarra, 150)), 0);
    }

    // Mod (linhas 108444 e 108493): transparente, só os itens; sem cantos e sem a linha da borda.
    void aBarraTransparenteMostraSoOsItens()
    {
        Ilha ilha;
        ilha.modelo.setBarInnerCorners(3);
        QTRY_COMPARE(ilha.view.size(), QSize(800, 50));
        QCOMPARE(ilha.imagem().pixel(0, 29), qRgba(0, 0, 0, 255));
        ilha.modelo.setBarClear(true);
        const QImage image = ilha.imagem();
        QCOMPARE(qAlpha(image.pixel(300, 14)), 0);
        QCOMPARE(qAlpha(image.pixel(300, 27)), 0);
        QCOMPARE(qAlpha(image.pixel(0, 29)), 0);
        QVERIFY(ilha.temTintaBranca());
        // A hora é a única tinta.
        QVERIFY(ilha.hora().toAlignedRect().contains(ilha.pintado()));
        // A barra continua recebendo os cliques.
        QCOMPARE(islandInputRegion(ilha.view), QRegion(0, 0, 800, 28));
    }

    void comJanelaMaximizadaABarraTransparenteSoNaAreaDeTrabalhoVoltaAoNormal()
    {
        Ilha ilha;
        ilha.modelo.setBarClear(true);
        ilha.modelo.setBarClearDesktop(true);
        QCOMPARE(qAlpha(ilha.imagem().pixel(300, 14)), 0);
        ilha.modelo.setWindowMaximized(true);
        QCOMPARE(ilha.imagem().pixel(300, 14), qRgba(0, 0, 0, 255));
    }

    // A pílula fixa é a mesma do estilo Ilha, e cabe na faixa que o modelo reserva com a
    // mesma distância de 6 em cima e embaixo.
    void aPilulaFixaEIgualADoEstiloIlhaECabeNaFaixaReservada()
    {
        Ilha solta(IslandModel::IslandStyle);
        Ilha fixa(IslandModel::FixedStyle);
        QCOMPARE(fixa.view.size(), solta.view.size());
        QCOMPARE(fixa.imagem(), solta.imagem());
        const QRect pilula = fixa.pintado();
        QCOMPARE(pilula.top(), 6);
        QCOMPARE(fixa.modelo.surfaces()[1].exclusiveZone, pilula.bottom() + 1 + 6);
    }

    void trocarDeEstiloRedesenhaNaHora()
    {
        Ilha ilha(IslandModel::IslandStyle);
        const QSize solta = ilha.view.size();
        QVERIFY(solta.width() < 200);
        ilha.modelo.setStyle(IslandModel::BarStyle);
        QTRY_COMPARE(ilha.view.size(), QSize(800, 28));
        ilha.modelo.setStyle(IslandModel::IslandStyle);
        QTRY_COMPARE(ilha.view.size(), solta);
        QCOMPARE(ilha.pintado().top(), 6);
    }

    // Gurim OS: o texto que acompanha o papel de parede (gurimAdaptiveText). Em cada estilo (Ilha, Barra,
    // Fixo, Painel), nos temas claro e escuro, com o vidro fosco do Gurim e sem ele, sobre um papel de
    // parede escuro, um médio e um claro: a hora se lê sobre o que foi pintado atrás dela (contraste do
    // WCAG de 3 ou mais; a conta do modelo mira 4,5). Com ILHA_PREVIA=<pasta>, salva cada caso e
    // grava as medidas em contraste-estilos.txt.
    void oTextoSeLeSobreOPapelDeParedeEmTodosOsEstilos()
    {
        auto lin = [](double v) { return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
        auto relativa = [&](QColor c) { return 0.2126 * lin(c.redF()) + 0.7152 * lin(c.greenF()) + 0.0722 * lin(c.blueF()); };
        auto contraste = [&](QColor a, QColor b) {
            const double x = relativa(a), y = relativa(b);
            return (std::max(x, y) + 0.05) / (std::min(x, y) + 0.05);
        };
        const QString previa = qEnvironmentVariable("ILHA_PREVIA");
        QStringList medidas;
        const QList<std::pair<int, const char *>> estilos = {{IslandModel::IslandStyle, "ilha"}, {IslandModel::BarStyle, "barra"},
                                                            {IslandModel::FixedStyle, "fixo"}, {IslandModel::PanelStyle, "painel"}};
        const QList<std::pair<QColor, const char *>> paredes = {{QColor(0x10, 0x18, 0x24), "parede-escura"},
                                                               {QColor(0x7A, 0x8A, 0x6A), "parede-media"},
                                                               {QColor(0xEC, 0xE6, 0xD6), "parede-clara"}};
        double pior = 100;
        QString piorCaso;
        for (const auto &[estilo, nomeDoEstilo] : estilos)
            for (const bool escuro : {true, false})
                for (const bool fosco : {true, false})
                    for (const auto &[parede, nomeDaParede] : paredes) {
                        Ilha ilha(estilo);
                        LookOptions visual;
                        visual.gurim = true;
                        visual.frosted = fosco;
                        visual.opacity = fosco ? 100 : 70; // sem o fosco, a opacidade do usuário deixa ver o fundo
                        ilha.modelo.look()->setOptions(visual);
                        ilha.modelo.look()->setSystemColors(QColor(0x1F, 0x3F, 0x8F), escuro);
                        ilha.modelo.look()->setGlassEnvironment(true, false);
                        const double luma = 0.299 * parede.redF() + 0.587 * parede.greenF() + 0.114 * parede.blueF();
                        ilha.modelo.look()->setWallpaperBands(luma, luma);
                        ilha.view.setColor(parede);
                        QTest::qWait(450); // a troca de cores anima
                        const QImage foto = ilha.imagem();
                        const QRect hora = ilha.hora().toAlignedRect().adjusted(-3, -2, 3, 2).intersected(foto.rect());
                        // O fundo atrás da hora: a cor que mais aparece no retângulo dela (o texto é minoria).
                        QHash<int, std::pair<int, QColor>> cores;
                        for (int y = hora.top(); y <= hora.bottom(); ++y)
                            for (int x = hora.left(); x <= hora.right(); ++x) {
                                const QColor c = foto.pixelColor(x, y);
                                auto &[n, cor] = cores[(c.red() / 12) << 10 | (c.green() / 12) << 5 | (c.blue() / 12)];
                                ++n;
                                cor = c;
                            }
                        QColor fundo;
                        int maior = 0;
                        for (const auto &[n, cor] : std::as_const(cores))
                            if (n > maior)
                                maior = n, fundo = cor;
                        const QColor tinta = ilha.modelo.look()->text();
                        const double c = contraste(tinta, fundo);
                        const QString caso = QStringLiteral("%1 %2 %3 %4").arg(QLatin1String(nomeDoEstilo),
                            escuro ? QStringLiteral("tema-escuro") : QStringLiteral("tema-claro"),
                            fosco ? QStringLiteral("fosco") : QStringLiteral("opacidade70"), QLatin1String(nomeDaParede));
                        medidas << QStringLiteral("%1: tinta %2 sobre %3 = %4").arg(caso, tinta.name(), fundo.name()).arg(c, 0, 'f', 2);
                        if (c < pior)
                            pior = c, piorCaso = medidas.last();
                        if (!previa.isEmpty())
                            foto.save(previa + QLatin1Char('/') + QString(caso).replace(QLatin1Char(' '), QLatin1Char('_')) + QStringLiteral(".png"));
                    }
        if (!previa.isEmpty()) {
            QFile arquivo(previa + QStringLiteral("/contraste-estilos.txt"));
            if (arquivo.open(QIODevice::WriteOnly | QIODevice::Text))
                arquivo.write(medidas.join(QLatin1Char('\n')).toUtf8() + "\n");
        }
        QVERIFY2(pior >= 3.0, qPrintable(QStringLiteral("pior caso: ") + piorCaso));
    }
};

ILHA_TEST_MAIN(TesteEstilosImagem)
#include "teste_estilos_imagem.moc"
