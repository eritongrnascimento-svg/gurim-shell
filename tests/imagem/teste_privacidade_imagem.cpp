// Os indicadores de privacidade desenhados fora da tela (mod: PillGroup::Privacy, 105761, o desenho,
// 109851-109891, a dica, 110916, e o clique, 118403): um ícone por coisa em uso, nas cores do macOS
// (laranja, verde e azul), os anéis da câmera quando ela começa, a dica com os apps e o clique que pede a página
// das Configurações. Só o pedido: quem abre as Configurações é o aplicativo, e aqui nada do sistema é tocado.
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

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

    Cena(int ligada = 1)
    {
        opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        opcoes.setValue(QStringLiteral("islandVolume"), 0);
        opcoes.setValue(QStringLiteral("islandPrivacy"), ligada);
        bindOptions(opcoes, modelo);
        loadIslandSurface(ilha, &modelo, QSize(800, 600));
        ilha.resize(800, 120);
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
    }
    void usa(const QString &microfone, const QString &camera, const QString &localizacao)
    {
        modelo.privacy()->setUse({microfone, camera, localizacao});
        cresce(2);
    }
    static QQuickItem *procura(QQuickItem *em, const QString &nome)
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
    QQuickItem *naIlha(const QString &nome) const { return procura(ilha.rootObject(), nome); }
    static QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
    void avanca(double segundos)
    {
        modelo.advanceTime(segundos);
        QMetaObject::invokeMethod(ilha.rootObject(), "avancar", Q_ARG(QVariant, segundos));
    }
    // Só a pílula cresce (as molas), sem passar o tempo dos anéis.
    void cresce(double segundos)
    {
        for (int i = 0; i < 10; ++i)
            QMetaObject::invokeMethod(ilha.rootObject(), "avancar", Q_ARG(QVariant, segundos / 10));
    }
    // O pixel mais colorido do item: a cor do ícone sobre o brilho dele.
    QColor corDe(QQuickItem *item)
    {
        const QImage quadro = ilha.grabWindow();
        const QPoint origem = item->mapToScene(QPointF(0, 0)).toPoint();
        QColor melhor;
        int forca = -1;
        for (int y = 0; y < int(item->height()); ++y)
            for (int x = 0; x < int(item->width()); ++x) {
                const QColor cor = quadro.pixelColor(origem + QPoint(x, y));
                const int saturacao = qMax(cor.red(), qMax(cor.green(), cor.blue())) - qMin(cor.red(), qMin(cor.green(), cor.blue()));
                if (saturacao > forca) {
                    forca = saturacao;
                    melhor = cor;
                }
            }
        return melhor;
    }
};

class TestePrivacidadeImagem : public QObject {
    Q_OBJECT
private slots:
    // Mod 101394 e 105761-105771: o item só com a opção e algo em uso; um espaço de ícone para cada um, e a dica
    // (kPillGroupInfo, 110916) diz os apps.
    void oItemSoComAOpcaoEAlgoEmUso()
    {
        Cena cena;
        QQuickItem *item = cena.naIlha(QStringLiteral("privacidade"));
        QVERIFY(item);
        QVERIFY(!item->isVisible());
        cena.usa(QStringLiteral("Discord"), QString(), QString());
        QTRY_VERIFY(item->isVisible());
        const double vaga = cena.modelo.look()->iconSlot();
        QCOMPARE(item->width(), vaga);
        QCOMPARE(item->property("nome").toString(), QStringLiteral("Microfone: Discord"));
        cena.usa(QStringLiteral("Discord"), QStringLiteral("Zoom"), QStringLiteral("mapas"));
        QCOMPARE(item->width(), 3 * vaga + 2 * cena.modelo.look()->itemSpacing());
        QVERIFY(Cena::procura(item, QStringLiteral("privacidade-microphone")));
        QVERIFY(Cena::procura(item, QStringLiteral("privacidade-camera")));
        QVERIFY(Cena::procura(item, QStringLiteral("privacidade-location")));
        cena.usa(QString(), QString(), QString());
        QTRY_VERIFY(!item->isVisible());
        // Sem a opção, nada, mesmo em uso.
        cena.usa(QString(), QStringLiteral("Zoom"), QString());
        QTRY_VERIFY(item->isVisible());
        cena.opcoes.setValue(QStringLiteral("islandPrivacy"), 0);
        QTRY_VERIFY(!item->isVisible());
    }

    // Mod 109856-109861: o microfone laranja, a câmera verde e a localização azul.
    void asCoresSaoAsDoMacOs()
    {
        Cena cena;
        cena.usa(QStringLiteral("Discord"), QStringLiteral("Zoom"), QStringLiteral("mapas"));
        QQuickItem *microfone = cena.naIlha(QStringLiteral("privacidade-microphone"));
        QQuickItem *camera = cena.naIlha(QStringLiteral("privacidade-camera"));
        QQuickItem *localizacao = cena.naIlha(QStringLiteral("privacidade-location"));
        QTRY_VERIFY(microfone && microfone->isVisible());
        cena.avanca(5); // sem anéis: só o ícone e o brilho
        const QColor laranja = cena.corDe(microfone);
        const QColor verde = cena.corDe(camera);
        const QColor azul = cena.corDe(localizacao);
        QVERIFY2(laranja.red() > laranja.green() && laranja.green() > laranja.blue() + 30, qPrintable(laranja.name()));
        QVERIFY2(verde.green() > verde.red() + 40 && verde.green() > verde.blue() + 30, qPrintable(verde.name()));
        QVERIFY2(azul.blue() > azul.red() + 80 && azul.blue() > azul.green(), qPrintable(azul.name()));
    }

    // Mod 109867-109887: quando a câmera começa, anéis saem do ícone dela por 4,8 s; depois, só o ícone.
    void osAneisSaemQuandoACameraComeca()
    {
        Cena cena;
        cena.usa(QStringLiteral("Discord"), QString(), QString());
        cena.usa(QStringLiteral("Discord"), QStringLiteral("Zoom"), QString());
        QQuickItem *anel = cena.naIlha(QStringLiteral("anel-camera"));
        QTRY_VERIFY(anel && anel->isVisible());
        cena.avanca(0.8);
        QVERIFY(anel->isVisible());
        QVERIFY(anel->width() > 0);
        cena.avanca(4.5);
        QTRY_VERIFY(!anel->isVisible());
    }

    // Mod 118403-118415: o clique num ícone pede a página dele.
    void oCliquePedeAPagina()
    {
        Cena cena;
        cena.usa(QStringLiteral("Discord"), QStringLiteral("Zoom"), QString());
        QQuickItem *camera = cena.naIlha(QStringLiteral("privacidade-camera"));
        QTRY_VERIFY(camera && camera->isVisible());
        QSignalSpy pediu(cena.modelo.privacy(), &PrivacyModel::settingsRequested);
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, Cena::meio(camera));
        QCOMPARE(pediu.size(), 1);
        QCOMPARE(pediu.first().first().toString(), QStringLiteral("camera"));
        QQuickItem *microfone = cena.naIlha(QStringLiteral("privacidade-microphone"));
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, Cena::meio(microfone));
        QCOMPARE(pediu.size(), 2);
        QCOMPARE(pediu.last().first().toString(), QStringLiteral("microphone"));
    }
};

ILHA_TEST_MAIN(TestePrivacidadeImagem)
#include "teste_privacidade_imagem.moc"
