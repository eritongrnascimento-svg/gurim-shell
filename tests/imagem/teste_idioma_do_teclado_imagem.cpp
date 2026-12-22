// O idioma do teclado desenhado fora da tela (mod: o item, 105752 e 109810, e KeyboardPanel,
// 64362-64567): o texto na pílula só com a opção e mais de um layout, e o painel com os layouts (o
// atual com o destaque e a marca), o clique que troca e "Configurações de idioma". Só o pedido: quem
// troca o layout é a fonte do sistema (testada com um serviço simulado), e aqui nenhum layout de
// verdade é tocado.
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "desenho/panel_view.h"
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
    QQuickView painel;

    Cena(int ligada = 1)
    {
        opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        opcoes.setValue(QStringLiteral("islandVolume"), 0);
        opcoes.setValue(QStringLiteral("islandInputMethod"), ligada);
        bindOptions(opcoes, modelo);
        loadIslandSurface(ilha, &modelo, QSize(800, 600));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(1280, 800);
        loadPanelSurface(painel, &modelo, ilha.rootObject());
    }
    // Os layouts que o Plasma diria: o `atual` é o índice na lista.
    void layouts(const QStringList &curtos, int atual = 0)
    {
        KeyboardState estado;
        estado.available = true;
        for (const QString &curto : curtos)
            estado.layouts.append({curto, QString(), QStringLiteral("Layout ") + curto});
        estado.current = atual;
        modelo.keyboard()->setState(estado);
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
        QQuickItem *item = naIlha(QStringLiteral("idiomaDoTeclado"));
        QVERIFY(item && item->isVisible());
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio(item));
        QCOMPARE(modelo.openPanel(), QStringLiteral("keyboard"));
        (void)QTest::qWaitForWindowExposed(&painel);
        avanca(5);
    }
};

class TesteIdiomaDoTecladoImagem : public QObject {
    Q_OBJECT
private slots:
    // Mod 101393 e 110591: o texto só com a opção e mais de um layout, num espaço de ícone; a dica
    // é "Idioma do teclado" (kPillGroupInfo, 42112).
    void oTextoSoComAOpcaoEMaisDeUmLayout()
    {
        Cena cena;
        QVERIFY(!cena.naIlha(QStringLiteral("idiomaDoTeclado"))->isVisible());
        cena.layouts({QStringLiteral("us")});
        QVERIFY(!cena.naIlha(QStringLiteral("idiomaDoTeclado"))->isVisible());
        cena.layouts({QStringLiteral("us"), QStringLiteral("br")}, 1);
        QQuickItem *item = cena.naIlha(QStringLiteral("idiomaDoTeclado"));
        QTRY_VERIFY(item->isVisible());
        QCOMPARE(item->property("texto").toString(), QStringLiteral("BR"));
        QCOMPARE(item->property("nome").toString(), QStringLiteral("Idioma do teclado"));
        QCOMPARE(item->width(), double(cena.modelo.look()->iconSlot()));
        cena.layouts({});
        QTRY_VERIFY(!item->isVisible());
        cena.layouts({QStringLiteral("us"), QStringLiteral("br")});
        QTRY_VERIFY(item->isVisible());
        // Sem a opção, nenhum texto.
        cena.opcoes.setValue(QStringLiteral("islandInputMethod"), 0);
        QTRY_VERIFY(!item->isVisible());
    }

    // Mod 64434-64451: o painel de 284 (300 e as duas margens de 8), uma linha de 46 por layout, 5 antes
    // de "Configurações de idioma" (34); um clique na linha pede o layout e fecha; a última pede as
    // configurações.
    void oPainelMostraEPede()
    {
        Cena cena;
        cena.layouts({QStringLiteral("us"), QStringLiteral("br"), QStringLiteral("de")}, 1);
        QTRY_VERIFY(cena.naIlha(QStringLiteral("idiomaDoTeclado"))->isVisible());
        cena.abre();
        QQuickItem *conteudo = cena.noPainel(QStringLiteral("painelDoIdiomaDoTeclado"));
        QVERIFY(conteudo);
        QCOMPARE(conteudo->implicitWidth(), 284.0);
        QCOMPARE(conteudo->implicitHeight(), 3 * 46.0 + 5 + 34);
        QQuickItem *us = cena.noPainel(QStringLiteral("layout:us"));
        QQuickItem *br = cena.noPainel(QStringLiteral("layout:br"));
        QQuickItem *de = cena.noPainel(QStringLiteral("layout:de"));
        QQuickItem *ajustes = cena.noPainel(QStringLiteral("configuracoesDeIdioma"));
        QVERIFY(us && br && de && ajustes);
        QCOMPARE(br->y(), 46.0);
        QCOMPARE(ajustes->y(), 3 * 46.0 + 5);
        QCOMPARE(ajustes->height(), 34.0);
        // O atual leva o destaque (o azul do padrão), os outros não.
        const QImage quadro = cena.painel.grabWindow();
        const QColor atual = quadro.pixelColor(Cena::meio(br) + QPoint(60, 0));
        const QColor outro = quadro.pixelColor(Cena::meio(de) + QPoint(60, 0));
        QVERIFY2(atual.blue() > outro.blue() + 20, qPrintable(atual.name() + QLatin1Char(' ') + outro.name()));

        QSignalSpy pediuLayout(cena.modelo.keyboard(), &KeyboardModel::layoutRequested);
        QSignalSpy pediuAjustes(cena.modelo.keyboard(), &KeyboardModel::settingsRequested);
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(de));
        QCOMPARE(pediuLayout.size(), 1);
        QCOMPARE(pediuLayout.first().first().toInt(), 2);
        QCOMPARE(cena.modelo.openPanel(), QString());
        cena.abre();
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(cena.noPainel(QStringLiteral("configuracoesDeIdioma"))));
        QCOMPARE(pediuAjustes.size(), 1);
        QCOMPARE(pediuLayout.size(), 1);
        QCOMPARE(cena.modelo.openPanel(), QString());
    }
};

ILHA_TEST_MAIN(TesteIdiomaDoTecladoImagem)
#include "teste_idioma_do_teclado_imagem.moc"
