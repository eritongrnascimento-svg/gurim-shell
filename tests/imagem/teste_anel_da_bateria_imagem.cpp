// O anel da bateria desenhado fora da tela (mod: DrawBatteryRing, 113296-113347, e RingGeometry, 113259):
// um traço na borda da pílula, do meio do topo para a direita, tão comprido quanto a carga; verde acima
// de 40%, amarelo até 20%, vermelho abaixo. Num entalhe segue a linha dele e só aparece no da bateria
// (BatteryRingHere, 75088), ou em todos com a opção 2. A carga entra como a UPower diria; nada real é lido.
#include "apoio/teste.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QImage>
#include <QQuickItem>
#include <QQuickView>

namespace {
enum Tinta { Nenhuma, Verde, Amarelo, Vermelho };

// Os três do mod (113339-113343): (0.19, 0.82, 0.35), (1, 0.84, 0.04), (1, 0.27, 0.23).
Tinta tintaDe(QRgb p)
{
    const int r = qRed(p), g = qGreen(p), b = qBlue(p);
    if (g > 150 && r < 110 && b < 140)
        return Verde;
    if (r > 200 && g > 170 && b < 90)
        return Amarelo;
    if (r > 200 && g < 120 && b < 120)
        return Vermelho;
    return Nenhuma;
}

QQuickItem *procura(QQuickItem *em, const QString &nome)
{
    if (!em)
        return nullptr;
    if (em->objectName() == nome)
        return em;
    for (QQuickItem *filho : em->childItems())
        if (QQuickItem *achado = procura(filho, nome))
            return achado;
    return nullptr;
}

struct Cena {
    IslandModel modelo;
    QQuickView view;

    // `entalhes`: 0 a pílula solta; 1 no meio, 3 três (islandPillNotches).
    Cena(int entalhes = 0, int lugar = 0)
    {
        modelo.setNow(QTime(14, 5));
        modelo.setPillNotches(entalhes);
        loadIslandSurface(view, &modelo, QSize(800, 300), entalhes ? modelo.notch(lugar) : nullptr);
        view.show();
        (void)QTest::qWaitForWindowExposed(&view);
        assenta();
    }
    void assenta() { QMetaObject::invokeMethod(view.rootObject(), "avancar", Q_ARG(QVariant, 5.0)); }
    void anel(int opcao, int carga)
    {
        FillOptions opcoes;
        opcoes.ring = opcao;
        modelo.fill()->setOptions(opcoes);
        modelo.fill()->setCharge(carga >= 0, carga, false);
        assenta();
    }
    // O que se pinta nas três fileiras de cima da pílula (onde o anel passa, longe dos itens), na metade
    // da esquerda e na da direita dela: a tinta que mais aparece.
    Tinta topo(bool direita)
    {
        QQuickItem *pilula = procura(view.rootObject(), QStringLiteral("pilula"));
        const QImage imagem = view.grabWindow().convertToFormat(QImage::Format_ARGB32);
        const QRect area = pilula->mapRectToScene(QRectF(0, 0, pilula->width(), pilula->height())).toRect();
        int conta[4] = {0, 0, 0, 0};
        const int de = direita ? area.center().x() : area.left();
        const int ate = direita ? area.right() : area.center().x();
        for (int y = area.top(); y < area.top() + 3; ++y)
            for (int x = de; x < ate; ++x)
                ++conta[tintaDe(imagem.pixel(x, y))];
        int melhor = Nenhuma;
        for (int t = Verde; t <= Vermelho; ++t)
            if (conta[t] > conta[melhor] || (melhor == Nenhuma && conta[t] > 3))
                melhor = t;
        return conta[melhor] > 3 ? Tinta(melhor) : Nenhuma;
    }
    // Quantos pontos da imagem toda têm uma tinta do anel.
    int tintas()
    {
        const QImage imagem = view.grabWindow().convertToFormat(QImage::Format_ARGB32);
        int n = 0;
        for (int y = 0; y < imagem.height(); ++y)
            for (int x = 0; x < imagem.width(); ++x)
                n += tintaDe(imagem.pixel(x, y)) != Nenhuma;
        return n;
    }
};
}

class TesteAnelDaBateriaImagem : public QObject {
    Q_OBJECT
private slots:
    // Três cargas: a cor muda nos limites do mod (acima de 40 verde, de 20 a 40 amarelo, abaixo vermelho),
    // o traço começa no meio do topo e vai para a direita, e a de 80% não chega à metade da esquerda.
    void tresCargasTresCoresEComprimentos()
    {
        Cena cena;
        cena.anel(1, 80);
        QCOMPARE(cena.topo(true), Verde);
        QCOMPARE(cena.topo(false), Nenhuma);
        cena.anel(1, 30);
        QCOMPARE(cena.topo(true), Amarelo);
        cena.anel(1, 10);
        QCOMPARE(cena.topo(true), Vermelho);
        // 40 ainda é amarelo e 41 é verde; 20 é amarelo e 19 vermelho (mod: > 40 e >= 20).
        cena.anel(1, 40);
        QCOMPARE(cena.topo(true), Amarelo);
        cena.anel(1, 41);
        QCOMPARE(cena.topo(true), Verde);
        cena.anel(1, 20);
        QCOMPARE(cena.topo(true), Amarelo);
        cena.anel(1, 19);
        QCOMPARE(cena.topo(true), Vermelho);
        // Quanto maior a carga, mais traço: a de 10% tem bem menos tinta que a de 80%.
        cena.anel(1, 10);
        const int pouco = cena.tintas();
        cena.anel(1, 80);
        QVERIFY2(cena.tintas() > pouco * 3, qPrintable(QString::number(pouco) + " " + QString::number(cena.tintas())));
    }

    // Desligado, sem bateria ou com o traço da carga vazia, nada se pinta; ligado de novo, volta.
    void desligadoESemBateriaNaoPintam()
    {
        Cena cena;
        cena.anel(0, 80);
        QCOMPARE(cena.tintas(), 0);
        cena.anel(1, -1);
        QCOMPARE(cena.tintas(), 0);
        cena.anel(1, 80);
        QVERIFY(cena.tintas() > 100);
    }

    // Num entalhe o anel segue a forma dele (113310-113321): com a opção 1 só o da bateria o tem; com a 2,
    // todos. O entalhe da bateria é o que o modelo diz (NotchOfGroup).
    void numEntalheSoNoDaBateriaOuEmTodos()
    {
        Cena sem(3, 0);
        const int da = sem.modelo.notchOf(IslandModel::Battery);
        for (int lugar = 0; lugar < 3; ++lugar) {
            Cena cena(3, lugar);
            cena.anel(1, 80);
            QQuickItem *anel = procura(cena.view.rootObject(), QStringLiteral("anelDoEntalhe"));
            QVERIFY(anel);
            QCOMPARE(anel->isVisible(), lugar == da);
            if (lugar == da)
                QVERIFY(cena.tintas() > 50);
            else
                QCOMPARE(cena.tintas(), 0);
            cena.anel(2, 80);
            QVERIFY(anel->isVisible());
            QVERIFY(cena.tintas() > 50);
        }
    }
};

ILHA_TEST_MAIN(TesteAnelDaBateriaImagem)
#include "teste_anel_da_bateria_imagem.moc"
