// O lançador de apps desenhado fora da tela (mod: LauncherPanel, 68833-69306, e o ícone, 105892): o
// ícone na pílula com a opção, o painel com a caixa de buscar com o foco, as linhas sob "Favoritos" e
// "Todos os apps", a busca que filtra, as setas e o Enter, a estrela, o botão da pasta, a roda e a
// barra. Os apps são dados de mentira no modelo e abrir é só um registro: nada é aberto.
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QImage>
#include <QWheelEvent>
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
    QStringList abertos, mostrados;

    explicit Cena(int apps = 3, bool lidos = true)
    {
        bindOptions(opcoes, modelo);
        opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        opcoes.setValue(QStringLiteral("islandVolume"), 0);
        opcoes.setValue(QStringLiteral("islandLauncher"), 1);
        modelo.launcher()->setStarter([this](const LauncherApp &a) {
            abertos << a.id;
            return true;
        });
        modelo.launcher()->setFileShower([this](const LauncherApp &a) {
            mostrados << a.file;
            return true;
        });
        if (lidos) {
            QList<LauncherApp> lista;
            for (int i = 0; i < apps; ++i) {
                LauncherApp a;
                a.id = QStringLiteral("app%1.desktop").arg(i + 100);
                a.name = i == 0 ? QStringLiteral("Álbum") : i == 1 ? QStringLiteral("Beta") : QStringLiteral("App %1").arg(i + 100);
                a.file = i == 1 ? QString() : QStringLiteral("/usr/bin/app%1").arg(i);
                lista << a;
            }
            modelo.launcher()->setApps(lista);
        }
        loadIslandSurface(ilha, &modelo, QSize(800, 600));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(1280, 800);
        loadPanelSurface(painel, &modelo, ilha.rootObject());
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
    QQuickItem *linha(const QString &id) const { return noPainel(QStringLiteral("linhaDoLancador:") + id); }
    static QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
    void avanca(double segundos)
    {
        modelo.advanceTime(segundos);
        QMetaObject::invokeMethod(ilha.rootObject(), "avancar", Q_ARG(QVariant, segundos));
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, segundos));
    }
    void abre()
    {
        QQuickItem *botao = naIlha(QStringLiteral("lancadorDeApps"));
        QVERIFY(botao && botao->isVisible());
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio(botao));
        QCOMPARE(modelo.openPanel(), QStringLiteral("launcher"));
        (void)QTest::qWaitForWindowExposed(&painel);
        avanca(5);
    }
    void digita(const QByteArray &texto)
    {
        for (const char c : texto)
            QTest::keyClick(&painel, c);
        avanca(5);
    }
    // A linha vista pelo nome: o texto dela.
    QStringList nomesVistos() const
    {
        QStringList nomes;
        coleta(noPainel(QStringLiteral("rolagemDoLancador")), nomes);
        nomes.sort();
        return nomes;
    }
    static void coleta(QQuickItem *em, QStringList &nomes)
    {
        for (QQuickItem *filho : em->childItems()) {
            if (filho->objectName().startsWith(QLatin1String("linhaDoLancador:")))
                nomes << procura(filho, QStringLiteral("nomeDoApp"))->property("text").toString();
            else
                coleta(filho, nomes);
        }
    }
    void roda(QQuickItem *onde, int passos)
    {
        const QPointF p = onde->mapToScene(QPointF(onde->width() / 2, onde->height() / 2));
        QWheelEvent e(p, painel.mapToGlobal(p), QPoint(), QPoint(0, 120 * passos), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(&painel, &e);
    }
};

class TesteLancadorDeAppsImagem : public QObject {
    Q_OBJECT
private slots:
    // Mod 105892 e 110768: o ícone só com a opção, com a dica "Apps".
    void oIconeSoComAOpcao()
    {
        Cena cena;
        QQuickItem *icone = cena.naIlha(QStringLiteral("lancadorDeApps"));
        QTRY_VERIFY(icone->isVisible());
        QCOMPARE(icone->property("nome").toString(), QStringLiteral("Apps"));
        cena.opcoes.setValue(QStringLiteral("islandLauncher"), 0);
        QTRY_VERIFY(!icone->isVisible());
    }

    // Mod 69111-69158: o painel de 360 (336 e a margem de 12), a caixa de 36 com o foco, a vista de 160 a
    // 440 sempre da mesma altura, "Todos os apps" sobre as linhas de 40.
    void oPainelTemACaixaComOFocoEAsLinhas()
    {
        Cena cena;
        cena.abre();
        QQuickItem *conteudo = cena.noPainel(QStringLiteral("painelDoLancador"));
        QVERIFY(conteudo);
        QCOMPARE(conteudo->implicitWidth(), 336.0);
        const double sala = conteudo->property("sala").toDouble();
        QVERIFY(sala >= 160 && sala <= 440);
        QCOMPARE(conteudo->implicitHeight(), 44 + sala);
        QVERIFY(cena.painel.rootObject()->property("pedeOTeclado").toBool());
        QTRY_VERIFY(cena.noPainel(QStringLiteral("buscaDoLancador"))->hasActiveFocus());
        QCOMPARE(cena.noPainel(QStringLiteral("caixaDoLancador"))->height(), 36.0);
        QCOMPARE(cena.nomesVistos(), (QStringList{QStringLiteral("App 102"), QStringLiteral("Beta"), QStringLiteral("Álbum")}));
        QCOMPARE(cena.linha(QStringLiteral("app100.desktop"))->height(), 40.0);
        QVERIFY(cena.noPainel(QStringLiteral("tituloDoLancador")));
        QCOMPARE(cena.noPainel(QStringLiteral("tituloDoLancador"))->height(), 30.0);
        // A mesma altura, qualquer que seja a busca.
        cena.digita("zzz");
        QCOMPARE(conteudo->implicitHeight(), 44 + sala);
        QCOMPARE(cena.noPainel(QStringLiteral("semApps"))->property("text").toString(), QStringLiteral("Nenhum app encontrado"));
    }

    // Mod 69235: lendo a primeira vez, "Carregando...".
    void aPrimeiraLeituraMostraCarregando()
    {
        Cena cena(0, false);
        cena.abre();
        QCOMPARE(cena.noPainel(QStringLiteral("semApps"))->property("text").toString(), QStringLiteral("Carregando..."));
    }

    // Mod 68944 e 68921-68936: o que se digita filtra (sem acentos); Enter abre o primeiro e fecha; as
    // setas escolhem a seguinte; Esc limpa antes de fechar.
    void aBuscaAsSetasOEnterEOEsc()
    {
        Cena cena;
        cena.abre();
        QTRY_VERIFY(cena.noPainel(QStringLiteral("buscaDoLancador"))->hasActiveFocus());
        cena.digita("alb");
        QCOMPARE(cena.nomesVistos(), (QStringList{QStringLiteral("Álbum")}));
        QTest::keyClick(&cena.painel, Qt::Key_Escape);
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("launcher"));
        QCOMPARE(cena.noPainel(QStringLiteral("buscaDoLancador"))->property("text").toString(), QString());
        QCOMPARE(cena.nomesVistos().size(), 3);
        QTest::keyClick(&cena.painel, Qt::Key_Down);
        QCOMPARE(cena.modelo.launcher()->selected(), 1);
        QTest::keyClick(&cena.painel, Qt::Key_Return);
        QCOMPARE(cena.abertos, (QStringList{QStringLiteral("app101.desktop")}));
        QCOMPARE(cena.modelo.openPanel(), QString());
        // De novo, sem nada digitado, Esc fecha.
        cena.abre();
        QTest::keyClick(&cena.painel, Qt::Key_Escape);
        QCOMPARE(cena.modelo.openPanel(), QString());
    }

    // Mod 69289, 69173 e 68885: a estrela do favorito (e a lista fica onde está), o botão da pasta só nos
    // que têm programa, o clique na linha abre.
    void aEstrelaAPastaEOClique()
    {
        Cena cena;
        cena.abre();
        QQuickItem *primeira = cena.linha(QStringLiteral("app100.desktop"));
        QVERIFY(primeira);
        QTest::mouseMove(&cena.painel, Cena::meio(primeira));
        QTRY_VERIFY(Cena::procura(primeira, QStringLiteral("estrela"))->isVisible());
        QVERIFY(Cena::procura(primeira, QStringLiteral("pasta"))->isVisible());
        QQuickItem *estrela = Cena::procura(primeira, QStringLiteral("estrela"));
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(estrela));
        QCOMPARE(cena.modelo.launcher()->favorites(), (QStringList{QStringLiteral("app100.desktop")}));
        cena.avanca(5);
        // Agora "Favoritos" e "Todos os apps": a mesma linha também sob o primeiro título.
        QCOMPARE(cena.nomesVistos().size(), 4);
        QTRY_VERIFY(cena.linha(QStringLiteral("app101.desktop")));
        // Sem programa (o do meio), sem botão da pasta.
        QQuickItem *beta = cena.linha(QStringLiteral("app101.desktop"));
        QTest::mouseMove(&cena.painel, Cena::meio(beta));
        QTRY_VERIFY(Cena::procura(beta, QStringLiteral("estrela"))->isVisible());
        QVERIFY(!Cena::procura(beta, QStringLiteral("pasta"))->isVisible());
        // A pasta de um com programa mostra o programa e fecha.
        QQuickItem *app102 = cena.linha(QStringLiteral("app102.desktop"));
        QTest::mouseMove(&cena.painel, Cena::meio(app102));
        QTRY_VERIFY(Cena::procura(app102, QStringLiteral("pasta"))->isVisible());
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(Cena::procura(app102, QStringLiteral("pasta"))));
        QCOMPARE(cena.mostrados, (QStringList{QStringLiteral("/usr/bin/app2")}));
        QCOMPARE(cena.modelo.openPanel(), QString());
        // O clique no nome abre.
        cena.abre();
        QQuickItem *outra = cena.linha(QStringLiteral("app101.desktop"));
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, outra->mapToScene(QPointF(80, 20)).toPoint());
        QCOMPARE(cena.abertos, (QStringList{QStringLiteral("app101.desktop")}));
        QCOMPARE(cena.modelo.openPanel(), QString());
    }

    // Mod 68902, 68919 e 32235: muitos apps rolam com a roda, as teclas levam a escolhida à vista, e a
    // barra aparece.
    void muitosAppsRolamEATeclasAcompanham()
    {
        Cena cena(60);
        cena.abre();
        QQuickItem *rolante = cena.noPainel(QStringLiteral("rolagemDoLancador"));
        QVERIFY(cena.noPainel(QStringLiteral("barraDoLancador"))->isVisible());
        QCOMPARE(rolante->property("contentY").toDouble(), 0.0);
        QTest::mouseMove(&cena.painel, Cena::meio(rolante));
        cena.roda(rolante, -1);
        cena.avanca(5);
        QCOMPARE(rolante->property("contentY").toDouble(), 60.0);
        // End vai à última, e ela fica à vista; Home volta à primeira (com o título à vista).
        QTest::keyClick(&cena.painel, Qt::Key_End);
        cena.avanca(5);
        QCOMPARE(cena.modelo.launcher()->selected(), 59);
        const double fim = cena.noPainel(QStringLiteral("painelDoLancador"))->property("fim").toDouble();
        QVERIFY(fim > 0);
        QCOMPARE(rolante->property("contentY").toDouble(), fim);
        QTest::keyClick(&cena.painel, Qt::Key_Home);
        cena.avanca(5);
        QCOMPARE(cena.modelo.launcher()->selected(), 0);
        QCOMPARE(rolante->property("contentY").toDouble(), 0.0);
        QTest::keyClick(&cena.painel, Qt::Key_PageDown);
        QCOMPARE(cena.modelo.launcher()->selected(), cena.modelo.launcher()->pageRows(cena.noPainel(QStringLiteral("painelDoLancador"))->property("sala").toDouble(), 40));
        // Com algo digitado, Home e End movem o cursor, não a escolha.
        cena.digita("app");
        QTest::keyClick(&cena.painel, Qt::Key_End);
        QCOMPARE(cena.modelo.launcher()->selected(), 0);
    }
};

ILHA_TEST_MAIN(TesteLancadorDeAppsImagem)
#include "teste_lancador_de_apps_imagem.moc"
