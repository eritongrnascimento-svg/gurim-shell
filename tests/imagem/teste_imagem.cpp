// Desenha a superfície da ilha fora da tela e mede a imagem contra a tabela
// "Valores visuais" da especificação.
#include "apoio/teste.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QFontInfo>
#include <QImage>
#include <QQuickItem>
#include <QQuickView>

static bool isBlack(QRgb p) { return qAlpha(p) == 255 && qRed(p) < 8 && qGreen(p) < 8 && qBlue(p) < 8; }
static bool isClear(QRgb p) { return qAlpha(p) == 0; }

class TesteImagem : public QObject {
    Q_OBJECT

    IslandModel m_modelo;
    QQuickView m_view;
    QImage m_imagem;

    // Soma do brilho dentro da pílula: quanto mais tinta de texto, maior.
    static qint64 ink(const QImage &image)
    {
        qint64 total = 0;
        for (int y = 6; y < 36; ++y)
            for (int x = 0; x < image.width(); ++x)
                total += qRed(image.pixel(x, y));
        return total;
    }

    QRect pilula() const { return m_view.rootObject()->property("areaDaPilula").toRectF().toRect(); }

    // A coluna da pílula, da borda da tela até o fim dela. A superfície é maior:
    // tem folga para a linha e para a pílula passar do tamanho ao abrir.
    QImage grab()
    {
        const QImage image = m_view.grabWindow().convertToFormat(QImage::Format_ARGB32);
        return image.copy(pilula().left(), 0, pilula().width(), pilula().bottom() + 1);
    }

private slots:
    void initTestCase()
    {
        m_modelo.setNow(QTime(14, 5));
        loadIslandSurface(m_view, &m_modelo);
        QCOMPARE(m_view.status(), QQuickView::Ready);
        m_view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&m_view));
        m_imagem = grab();
        // Para olhar a imagem medida: ILHA_SALVAR_IMAGEM=/caminho/pilula.png
        if (qEnvironmentVariableIsSet("ILHA_SALVAR_IMAGEM"))
            m_imagem.save(qEnvironmentVariable("ILHA_SALVAR_IMAGEM"));
    }

    void aPilulaTem30DeAlturaEFicaA6DaBorda()
    {
        QCOMPARE(m_imagem.height(), 36);
        // Coluna do meio: o texto muda a cor, não a opacidade.
        const int x = m_imagem.width() / 2;
        for (int y = 0; y < 6; ++y)
            QVERIFY2(isClear(m_imagem.pixel(x, y)), qPrintable(QString::number(y)));
        for (int y = 6; y < 36; ++y)
            QVERIFY2(qAlpha(m_imagem.pixel(x, y)) == 255, qPrintable(QString::number(y)));
        // A primeira e a última linha são a borda: a cor do texto a 10% (tarefa 07).
        for (int y : {6, 35})
            QVERIFY2(qAbs(qRed(m_imagem.pixel(x, y)) - 26) <= 2, qPrintable(QString::number(y)));
        QVERIFY(isBlack(m_imagem.pixel(x, 7)));
        QVERIFY(isBlack(m_imagem.pixel(x, 34)));
    }

    void asPontasSaoTotalmenteRedondas()
    {
        const int w = m_imagem.width();
        // Raio 15: o canto do retângulo é transparente e o centro da ponta é preto.
        for (const QPoint &canto : {QPoint(0, 6), QPoint(1, 7), QPoint(w - 1, 6), QPoint(w - 2, 7),
                                    QPoint(0, 35), QPoint(w - 1, 35)})
            QVERIFY2(isClear(m_imagem.pixelColor(canto).rgba()),
                     qPrintable(QStringLiteral("%1,%2").arg(canto.x()).arg(canto.y())));
        QVERIFY(isBlack(m_imagem.pixel(1, 21)));
        QVERIFY(isBlack(m_imagem.pixel(w - 2, 21)));
        // A 45 graus do centro da ponta (15, 21), o círculo de raio 15 passa em (4.4, 10.4).
        QVERIFY(isClear(m_imagem.pixel(3, 9)));
        QVERIFY(isBlack(m_imagem.pixel(6, 12)));
    }

    void aLarguraAcompanhaAHoraComEspacoInternoDe12()
    {
        // Primeira e última coluna com tinta de texto. Depois da hora vêm 6 de espaço,
        // a vaga de 26 da seta de minimizar e os 12 da ponta (tarefa 04).
        const int fimDaHora = m_imagem.width() - 12 - 26 - 6;
        int primeira = -1, ultima = -1;
        for (int x = 0; x < fimDaHora; ++x)
            for (int y = 6; y < 36; ++y)
                if (qRed(m_imagem.pixel(x, y)) > 128) {
                    if (primeira < 0)
                        primeira = x;
                    ultima = x;
                }
        QVERIFY(primeira >= 0);
        // 12 de espaço interno; os glifos têm até 2 px de folga lateral.
        QVERIFY2(primeira >= 12 && primeira <= 14, qPrintable(QString::number(primeira)));
        const int direita = fimDaHora - 1 - ultima;
        QVERIFY2(direita >= 0 && direita <= 2, qPrintable(QString::number(direita)));
    }

    void aHoraUsaAInterEmbutidaCom13PxSeminegrito()
    {
        auto *hora = m_view.rootObject()->findChild<QQuickItem *>(QStringLiteral("hora"));
        QVERIFY(hora);
        const QFont fonte = hora->property("font").value<QFont>();
        QCOMPARE(fonte.pixelSize(), 13);
        QCOMPARE(fonte.weight(), QFont::DemiBold);
        // A família resolvida, não só a pedida: falha se cair em uma fonte substituta.
        QVERIFY2(QFontInfo(fonte).family().startsWith(QStringLiteral("Inter")),
                 qPrintable(QFontInfo(fonte).family()));

        // O seminegrito deixa mais tinta que o peso normal na mesma hora.
        const qint64 seminegrito = ink(m_imagem);
        QFont normal = fonte;
        normal.setWeight(QFont::Normal);
        hora->setProperty("font", normal);
        const qint64 tintaNormal = ink(grab());
        hora->setProperty("font", fonte);
        QVERIFY2(seminegrito > tintaNormal * 1.05,
                 qPrintable(QStringLiteral("%1 x %2").arg(seminegrito).arg(tintaNormal)));
    }

    void aPilulaCresceQuandoAHoraMuda()
    {
        // Sem depender da largura de cada algarismo: o texto desenhado é o do modelo.
        auto *hora = m_view.rootObject()->findChild<QQuickItem *>(QStringLiteral("hora"));
        m_modelo.setNow(QTime(23, 48));
        QCOMPARE(hora->property("text").toString(), QStringLiteral("23:48"));
        // 12 em cada ponta, mais o espaço de 6 e a vaga de 26 da seta de minimizar.
        QTRY_COMPARE(pilula().width(), qRound(hora->width()) + 24 + 6 + 26);
        m_modelo.setNow(QTime(14, 5));
    }
};

ILHA_TEST_MAIN(TesteImagem)
#include "teste_imagem.moc"
