// O botão de perfis e o painel dele desenhados fora da tela, com o armazenamento e os perfis
// em pasta temporária: Shift com a roda no botão mostra o próximo perfil, o clique abre o
// painel (236 de largura, mod: kProfilesWidth) e um clique num perfil o aplica.
#include "aplicativo/options_binding.h"
#include "aplicativo/profiles_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QQuickItem>
#include <QQuickView>
#include <QTemporaryDir>
#include <QWheelEvent>

struct Cena {
    QTemporaryDir pasta;
    SettingsStore opcoes{pasta.filePath(QStringLiteral("ilharc")), padroesDoMod()};
    Profiles perfis{&opcoes, profileKeys(), resetKeys()};
    IslandModel modelo;
    QQuickView ilha;
    QQuickView painel;

    Cena()
    {
        bindOptions(opcoes, modelo);
        bindProfiles(perfis, modelo);
        opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        opcoes.setValue(QStringLiteral("islandProfiles"), 1);
        perfis.add();
        perfis.add();
        opcoes.setValue(QStringLiteral("islandSize"), 120); // no Perfil 2, o em uso
        modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 1, 50)));
        loadIslandSurface(ilha, &modelo, QSize(600, 520));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(600, 520);
        loadPanelSurface(painel, &modelo, ilha.rootObject());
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
    QQuickItem *item(const char *nome) const { return procura(ilha.rootObject(), QLatin1String(nome)); }
    void quadros(double segundos) { QMetaObject::invokeMethod(ilha.rootObject(), "avancar", Q_ARG(QVariant, segundos)); }
    static QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
    void roda(int delta, Qt::KeyboardModifiers teclas)
    {
        const QPoint onde = meio(item("perfis"));
        QWheelEvent evento(onde, ilha.mapToGlobal(onde), QPoint(), QPoint(0, delta), Qt::NoButton, teclas,
                           Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(&ilha, &evento);
    }
};

class TestePerfisImagem : public QObject {
    Q_OBJECT
private slots:
    // Mod (StepShiftChoice, 111761, e ApplyShiftChoice, 111803): o nome passa na bolha de texto
    // (ShowTextBubble, 111797 e 111827) sob o botão, e a escolha vale depois de uma pausa.
    void shiftComARodaNoBotaoMostraOProximoPerfilNaBolhaSobOBotao()
    {
        Cena cena;
        QQuickItem *botao = cena.item("perfis");
        QVERIFY(botao && botao->isVisible());
        const qreal largura = botao->width();
        QQuickItem *bolha = cena.item("bolhaDeTexto");
        QVERIFY(!bolha->isVisible());
        cena.roda(-120, {});
        cena.quadros(1);
        QVERIFY(!bolha->isVisible());
        cena.roda(-120, Qt::ShiftModifier);
        cena.quadros(1);
        QVERIFY(bolha->isVisible());
        QCOMPARE(bolha->property("texto").toString(), QStringLiteral("Perfil 1"));
        // O botão não cresce: o nome não fica mais ao lado do ícone.
        QCOMPARE(botao->width(), largura);
        // Centrada no botão, sob a pílula (111915-111920).
        const QRect pilula = cena.ilha.rootObject()->property("pilulaAberta").toRectF().toRect();
        const QRect lugar = bolha->mapRectToScene(QRectF(0, 0, bolha->width(), bolha->height())).toRect();
        QVERIFY2(qAbs(lugar.top() - (pilula.bottom() + 1 + 6)) <= 1, qPrintable(QString::number(lugar.top())));
        const qreal esperado = qMax(qreal(Cena::meio(botao).x()), bolha->width() / 2);
        QVERIFY2(qAbs(lugar.center().x() - esperado) <= 1,
                 qPrintable(QStringLiteral("bolha %1 esperado %2").arg(lugar.center().x()).arg(esperado)));
        cena.modelo.advanceTime(0.8);
        QCOMPARE(cena.opcoes.value(QStringLiteral("islandSize")), QVariant(100));
        cena.quadros(1);
        QCOMPARE(bolha->property("texto").toString(), QStringLiteral("✓ Perfil 1"));
        // 1,6 s do "✓" (110271), e a saída esmaecendo em 0,25 s.
        cena.modelo.advanceTime(1.5);
        QVERIFY(cena.modelo.textBubbleShown());
        cena.modelo.advanceTime(0.2);
        QVERIFY(!cena.modelo.textBubbleShown());
        cena.modelo.advanceTime(0.3);
        QVERIFY(!bolha->isVisible());
    }

    void oCliqueAbreOPainelEUmCliqueNumPerfilOAplica()
    {
        Cena cena;
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, Cena::meio(cena.item("perfis")));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("profiles"));
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        QMetaObject::invokeMethod(cena.painel.rootObject(), "avancar", Q_ARG(QVariant, 5));
        QQuickItem *primeiro = Cena::procura(cena.painel.rootObject(), QStringLiteral("perfil:0"));
        QVERIFY(primeiro);
        // O conteúdo: 236 menos o espaço de 6 dos lados.
        QCOMPARE(primeiro->width(), 224.0);
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(primeiro));
        QCOMPARE(cena.modelo.activeProfile(), 0);
        QCOMPARE(cena.opcoes.value(QStringLiteral("islandSize")), QVariant(100));
        QCOMPARE(cena.modelo.openPanel(), QString());
    }
};

ILHA_TEST_MAIN(TestePerfisImagem)
#include "teste_perfis_imagem.moc"
