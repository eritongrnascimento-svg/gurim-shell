// Os pendrives desenhados fora da tela (mod: DrivesPanel, 59867-60238, e o ícone, 105797): o ícone na
// pílula só com algum conectado; o painel com cada pendrive (nome, espaço), "Abrir" e "Ejetar", como
// o ejetar foi e "Nenhum pendrive". Só o pedido: quem monta e ejeta é a fonte do sistema (testada
// com um UDisks2 simulado), e aqui nada é montado nem ejetado.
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

    Cena()
    {
        bindOptions(opcoes, modelo);
        opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        opcoes.setValue(QStringLiteral("islandVolume"), 0);
        loadIslandSurface(ilha, &modelo, QSize(800, 600));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(1280, 800);
        loadPanelSurface(painel, &modelo, ilha.rootObject());
    }
    static DriveInfo pendrive(const QString &chave, const QString &rotulo, const QString &dispositivo, qulonglong tamanho)
    {
        DriveInfo d;
        d.key = chave;
        d.label = rotulo;
        d.device = dispositivo;
        d.size = tamanho;
        return d;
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
        QQuickItem *botao = naIlha(QStringLiteral("pendrives"));
        QVERIFY(botao && botao->isVisible());
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio(botao));
        QCOMPARE(modelo.openPanel(), QStringLiteral("drives"));
        (void)QTest::qWaitForWindowExposed(&painel);
        avanca(5);
    }
    QString texto(QQuickItem *dentro, const QString &nome) const
    {
        QQuickItem *i = procura(dentro, nome);
        return i ? i->property("text").toString() : QStringLiteral("(sem %1)").arg(nome);
    }
};

class TestePendrivesImagem : public QObject {
    Q_OBJECT
private slots:
    // Mod 105797 e 42115: o ícone só com pendrives, com a dica "Pendrives".
    void oIconeSoComPendrives()
    {
        Cena cena;
        QVERIFY(!cena.naIlha(QStringLiteral("pendrives"))->isVisible());
        cena.modelo.drives()->setDrives({Cena::pendrive(QStringLiteral("k1"), QStringLiteral("FOTOS"), QStringLiteral("sdb1"), 16000000000ull)});
        QTRY_VERIFY(cena.naIlha(QStringLiteral("pendrives"))->isVisible());
        QCOMPARE(cena.naIlha(QStringLiteral("pendrives"))->property("nome").toString(), QStringLiteral("Pendrives"));
        cena.modelo.drives()->setDrives({});
        QTRY_VERIFY(!cena.naIlha(QStringLiteral("pendrives"))->isVisible());
    }

    // Mod 60049-60089: o painel de 330 (318 e a margem de 6), uma linha de 44 por pendrive com o nome
    // e embaixo o espaço; os dois botões; a linha toda abre, "Abrir" também, "Ejetar" ejeta.
    void oPainelMostraEPedeAbrirEEjetar()
    {
        Cena cena;
        cena.modelo.drives()->setDrives({Cena::pendrive(QStringLiteral("k1"), QStringLiteral("FOTOS"), QStringLiteral("sdb1"), 16000000000ull),
                                         Cena::pendrive(QStringLiteral("k2"), QString(), QStringLiteral("sdc1"), 500000000ull)});
        QTRY_VERIFY(cena.naIlha(QStringLiteral("pendrives"))->isVisible());
        cena.abre();
        QQuickItem *conteudo = cena.noPainel(QStringLiteral("painelDosPendrives"));
        QVERIFY(conteudo);
        QCOMPARE(conteudo->implicitWidth(), 318.0);
        QCOMPARE(conteudo->implicitHeight(), 88.0);
        QQuickItem *um = cena.noPainel(QStringLiteral("pendrive:FOTOS (sdb1)"));
        QQuickItem *dois = cena.noPainel(QStringLiteral("pendrive:Unidade USB (sdc1)"));
        QVERIFY(um && dois);
        QCOMPARE(cena.texto(um, QStringLiteral("nome")), QStringLiteral("FOTOS (sdb1)"));
        QCOMPARE(cena.texto(um, QStringLiteral("segundaLinha")), QString()); // como no mod: só o nome
        QCOMPARE(cena.texto(dois, QStringLiteral("segundaLinha")), QString());
        QQuickItem *abrir = Cena::procura(um, QStringLiteral("abrir"));
        QQuickItem *ejetar = Cena::procura(um, QStringLiteral("ejetar"));
        QVERIFY(abrir && ejetar);
        QCOMPARE(abrir->width(), 64.0);
        QCOMPARE(abrir->height(), 26.0);
        QCOMPARE(ejetar->x() - (abrir->x() + abrir->width()), 6.0);
        QCOMPARE(um->width() - (ejetar->x() + ejetar->width()), 8.0);
        // "Ejetar" é o botão do destaque.
        const QImage quadro = cena.painel.grabWindow();
        const QColor sobreEjetar = quadro.pixelColor(Cena::meio(ejetar) + QPoint(-20, 0));
        QVERIFY2(sobreEjetar.blue() > sobreEjetar.red() + 60, qPrintable(sobreEjetar.name()));

        QSignalSpy pediuEjetar(cena.modelo.drives(), &DrivesModel::ejectRequested);
        QSignalSpy pediuAbrir(cena.modelo.drives(), &DrivesModel::openRequested);
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(ejetar));
        QCOMPARE(pediuEjetar.size(), 1);
        QCOMPARE(pediuEjetar.first().first().toString(), QStringLiteral("k1"));
        QCOMPARE(pediuAbrir.size(), 0);
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("drives"));
        // Ejetando: a linha cresce para 58 e diz o que acontece.
        QTRY_COMPARE(um->height(), 58.0);
        QCOMPARE(cena.texto(um, QStringLiteral("segundaLinha")), QStringLiteral("Ejetando…"));
        QCOMPARE(dois->y(), 58.0);
        cena.modelo.drives()->ejectDone(QStringLiteral("k1"), true);
        QTRY_COMPARE(cena.texto(um, QStringLiteral("segundaLinha")), QStringLiteral("Pode remover com segurança"));
        QCOMPARE(um->property("corDoEstado").value<QColor>(), QColor::fromRgbF(0.2, 0.78, 0.35));
        // "Abrir" fecha o painel e pede o pendrive (a linha toda também).
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(Cena::procura(dois, QStringLiteral("abrir"))));
        QCOMPARE(pediuAbrir.size(), 1);
        QCOMPARE(pediuAbrir.first().first().toString(), QStringLiteral("k2"));
        QCOMPARE(cena.modelo.openPanel(), QString());
    }

    // Mod 60228-60237: a lista aberta sem nenhum diz "Nenhum pendrive"; em uso, a cor da recusa.
    void nenhumPendriveEEmUso()
    {
        Cena cena;
        cena.modelo.openFromControlCenter(QStringLiteral("drives"));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("drives"));
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        cena.avanca(5);
        QQuickItem *conteudo = cena.noPainel(QStringLiteral("painelDosPendrives"));
        QVERIFY(conteudo);
        QCOMPARE(cena.texto(conteudo, QStringLiteral("nenhumPendrive")), QStringLiteral("Nenhum pendrive"));
        QVERIFY(Cena::procura(conteudo, QStringLiteral("nenhumPendrive"))->isVisible());
        QCOMPARE(conteudo->implicitHeight(), 44.0);
        cena.modelo.drives()->setDrives({Cena::pendrive(QStringLiteral("k1"), QStringLiteral("FOTOS"), QStringLiteral("sdb1"), 1000)});
        QTRY_VERIFY(!Cena::procura(conteudo, QStringLiteral("nenhumPendrive"))->isVisible());
        cena.modelo.drives()->eject(QStringLiteral("k1"));
        cena.modelo.drives()->ejectDone(QStringLiteral("k1"), false);
        QQuickItem *linha = cena.noPainel(QStringLiteral("pendrive:FOTOS (sdb1)"));
        QTRY_COMPARE(cena.texto(linha, QStringLiteral("segundaLinha")), QStringLiteral("Em uso: feche o que está aberto nele"));
        QCOMPARE(linha->property("corDoEstado").value<QColor>(), QColor::fromRgbF(1.0, 0.45, 0.3));
    }

    // Mod 59972-59988: o clique na linha, fora dos botões, abre o pendrive.
    void aLinhaTodaAbre()
    {
        Cena cena;
        cena.modelo.drives()->setDrives({Cena::pendrive(QStringLiteral("k1"), QStringLiteral("FOTOS"), QStringLiteral("sdb1"), 1000)});
        QTRY_VERIFY(cena.naIlha(QStringLiteral("pendrives"))->isVisible());
        cena.abre();
        QQuickItem *linha = cena.noPainel(QStringLiteral("pendrive:FOTOS (sdb1)"));
        QSignalSpy pediuAbrir(cena.modelo.drives(), &DrivesModel::openRequested);
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, linha->mapToScene(QPointF(60, 20)).toPoint());
        QCOMPARE(pediuAbrir.size(), 1);
        QCOMPARE(cena.modelo.openPanel(), QString());
    }
};

ILHA_TEST_MAIN(TestePendrivesImagem)
#include "teste_pendrives_imagem.moc"
