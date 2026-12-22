// Os itens da pílula da issue 57 desenhados fora da tela, com fontes simuladas e o
// armazenamento em pasta temporária: cada um aparece no seu lugar da ordem e responde ao
// clique como no mod.
#include "aplicativo/options_binding.h"
#include "aplicativo/sound_binding.h"
#include "aplicativo/system_binding.h"
#include "aplicativo/window_state_binding.h"
#include "apoio/fake_sound_source.h"
#include "apoio/fake_system_sources.h"
#include "apoio/fake_window_state.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QQuickItem>
#include <QQuickView>
#include <QTemporaryDir>

#include <functional>

struct Cena {
    QTemporaryDir pasta;
    SettingsStore opcoes{pasta.filePath(QStringLiteral("ilharc")), padroesDoMod()};
    IslandModel modelo;
    FakeSoundSource som;
    FakeLauncher lancador;
    FakeWindowState janelas;
    WindowStateBinding ligacaoDasJanelas{janelas, modelo};
    QQuickView ilha;

    explicit Cena(const QStringList &ligadas, const std::function<void(IslandModel &)> &antes = {})
    {
        bindOptions(opcoes, modelo);
        modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 1, 50)));
        if (antes)
            antes(modelo);
        bindSoundSource(som, modelo);
        bindLauncher(lancador, modelo);
        ligacaoDasJanelas.setIslandPlace(QRect(0, 0, 1920, 1080), QRect(860, 6, 200, 30));
        opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        opcoes.setValue(QStringLiteral("islandVolume"), 0);
        for (const QString &chave : ligadas)
            opcoes.setValue(chave, 1);
        modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 1, 50)));
        loadIslandSurface(ilha, &modelo, QSize(800, 520));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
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
    static QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
    // O x do item na pílula, para conferir a ordem.
    qreal x(const char *nome) const { return item(nome)->mapToScene(QPointF()).x(); }
    // O relógio de quadros da ilha, sem esperar o tempo real.
    void avanca(double segundos) { QMetaObject::invokeMethod(ilha.rootObject(), "avancar", Q_ARG(QVariant, segundos)); }
};

class TesteItensDaPilulaImagem : public QObject {
    Q_OBJECT
private slots:
    void oMicrofoneDepoisDoRelogioSilenciaNoCliqueENoBotaoDoMeio()
    {
        Cena cena({QStringLiteral("islandMicrophone")});
        QQuickItem *microfone = cena.item("microfone");
        QVERIFY(microfone && microfone->isVisible());
        QVERIFY(cena.x("microfone") > cena.x("hora"));
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, Cena::meio(microfone));
        QCOMPARE(cena.som.writes, (QStringList{"microfone mudo 1"}));
        QCOMPARE(microfone->property("mudo").toBool(), true);
        QTest::mouseClick(&cena.ilha, Qt::MiddleButton, {}, Cena::meio(microfone));
        QCOMPARE(cena.som.writes.last(), QStringLiteral("microfone mudo 0"));
    }

    // O círculo meio cheio dá meia volta quando o esquema troca (mod: m_themeTurn).
    void claroEEscuroTrocaOEsquemaEGiraMeiaVolta()
    {
        Cena cena({QStringLiteral("islandThemeButton"), QStringLiteral("islandMicrophone")});
        QQuickItem *tema = cena.item("tema");
        QVERIFY(tema && tema->isVisible());
        QVERIFY(cena.x("hora") < cena.x("tema") && cena.x("tema") < cena.x("microfone"));
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, Cena::meio(tema));
        QCOMPARE(cena.lancador.launched, (QStringList{"darkMode"}));
        QCOMPARE(cena.item("iconeDoTema")->rotation(), 0.0);
        cena.modelo.controlCenter()->setDarkMode(true); // o sistema trocou
        QMetaObject::invokeMethod(cena.ilha.rootObject(), "avancar", Q_ARG(QVariant, 5));
        QCOMPARE(qRound(cena.item("iconeDoTema")->rotation()), 180);
    }

    // Duas linhas, o nome sobre quanto falta (mod: StackedWidth, até 140), à esquerda nos
    // entalhes; o clique abre o calendário no dia do evento.
    void oTempoAteOProximoMostraONomeSobreQuantoFaltaEAbreOCalendario()
    {
        Cena cena({QStringLiteral("islandCountdown")}, [](IslandModel &modelo) {
            modelo.calendar()->showDate(QDate(2026, 10, 3));
            modelo.calendar()->addEvent(QStringLiteral("Reunião com o time de design"), 20 * 60 + 30, false);
        });
        QQuickItem *contagem = cena.item("tempoAteOProximo");
        QVERIFY(contagem && contagem->isVisible());
        QVERIFY(cena.x("tempoAteOProximo") > cena.x("hora"));
        QCOMPARE(cena.item("tempoDaContagem")->property("text").toString(), QStringLiteral("em 29 min"));
        QCOMPARE(cena.item("nomeDaContagem")->property("text").toString(), QStringLiteral("Reunião com o time de design"));
        QVERIFY(contagem->width() <= 140 && contagem->width() >= 30);
        QVERIFY(cena.item("tempoDaContagem")->property("truncated").toBool() == false);
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, Cena::meio(contagem));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("calendar"));
    }

    // O ícone e o nome; com o título, até 280 de largura e o resto em "…"; a área de trabalho
    // com o símbolo dela.
    void oAppEmFocoMostraIconeENomeEOTituloCortado()
    {
        Cena cena({QStringLiteral("islandFocusedApp")});
        ForegroundApp terminal;
        terminal.appId = QStringLiteral("terminal");
        terminal.title = QStringLiteral("um título de janela bem comprido, que não cabe inteiro na pílula de jeito nenhum");
        terminal.geometry = QRect(100, 100, 800, 600);
        cena.janelas.setForeground(terminal);
        QQuickItem *app = cena.item("appEmFoco");
        QVERIFY(app && app->isVisible());
        QVERIFY(cena.x("appEmFoco") > cena.x("hora"));
        QCOMPARE(cena.item("nomeDoAppEmFoco")->property("text").toString(), QStringLiteral("terminal"));
        QVERIFY(cena.item("iconeDoAppEmFoco")->isVisible());
        cena.avanca(5);
        const qreal soONome = app->width();
        QVERIFY(soONome < 22 + 140 + 6 + 1);

        cena.opcoes.setValue(QStringLiteral("islandFocusedTitle"), 1);
        cena.avanca(5);
        QVERIFY(cena.item("nomeDoAppEmFoco")->property("text").toString().startsWith(QStringLiteral("terminal · um título")));
        QCOMPARE(app->width(), 22.0 + 280 + 6);
        QVERIFY(cena.item("nomeDoAppEmFoco")->property("truncated").toBool());
        QCOMPARE(app->property("nome").toString(), cena.modelo.focusedText()); // a dica, inteira

        ForegroundApp areaDeTrabalho;
        areaDeTrabalho.appId = QStringLiteral("org.kde.plasmashell");
        areaDeTrabalho.desktop = true;
        areaDeTrabalho.normal = false;
        areaDeTrabalho.geometry = QRect(0, 0, 1920, 1080);
        cena.janelas.setForeground(areaDeTrabalho);
        cena.avanca(5);
        QCOMPARE(cena.item("nomeDoAppEmFoco")->property("text").toString(), QStringLiteral("Área de trabalho"));
        QVERIFY(!cena.item("iconeDoAppEmFoco")->isVisible());
    }

    ForegroundApp janela(const QString &id)
    {
        ForegroundApp app;
        app.appId = id;
        app.title = id;
        app.geometry = QRect(100, 100, 800, 600);
        return app;
    }

    // Mod 106040-106064, 109467-109530 e 112391-112408: o nome novo sobe de baixo enquanto o de antes sobe
    // e sai (0,5 s), e a largura segue o novo com a mola de 0,45 s. O ícone vai com o nome.
    void oNomeNovoDoAppSobeEODeAntesSaiEALarguraSegueOMola()
    {
        Cena cena({QStringLiteral("islandFocusedApp")});
        cena.janelas.setForeground(janela(QStringLiteral("terminal")));
        cena.avanca(5);
        QQuickItem *app = cena.item("appEmFoco");
        QQuickItem *antes = cena.item("appEmFocoAntes");
        QQuickItem *agora = cena.item("appEmFocoAgora");
        QVERIFY(!antes->isVisible()); // a primeira vez não troca
        QCOMPARE(agora->opacity(), 1.0);
        const qreal larguraAntes = app->width();
        cena.janelas.setForeground(janela(QStringLiteral("um navegador com nome bem comprido")));
        QCOMPARE(cena.item("nomeAntesDoAppEmFoco")->property("text").toString(), QStringLiteral("terminal"));
        QCOMPARE(cena.item("nomeDoAppEmFoco")->property("text").toString(), QStringLiteral("um navegador com nome bem comprido"));
        // No começo o de antes está no lugar dele, e o novo embaixo e apagado.
        QVERIFY(antes->isVisible());
        QVERIFY(!agora->isVisible());
        QCOMPARE(antes->opacity(), 1.0);
        QCOMPARE(app->width(), larguraAntes);
        cena.avanca(0.1);
        QVERIFY(antes->isVisible() && agora->isVisible());
        QVERIFY(antes->property("y").toDouble() < 0 && agora->property("y").toDouble() > 0);
        QVERIFY(antes->opacity() < 1 && agora->opacity() > 0 && agora->opacity() < 1);
        QVERIFY(app->width() > larguraAntes); // a largura começou a crescer, ainda não chegou
        const qreal meio = app->width();
        cena.avanca(5);
        QVERIFY(app->width() > meio);
        QVERIFY(!antes->isVisible());
        QCOMPARE(agora->property("y").toDouble(), 0.0);
        QCOMPARE(agora->opacity(), 1.0);
    }

    // Sem as animações todas o nome entra de uma vez (decoração, 112396) e, sem nenhuma, a largura também.
    void semAsAnimacoesTodasONomeDoAppEntraDeUmaVez_data()
    {
        QTest::addColumn<int>("nivel");
        QTest::newRow("parciais") << 1;
        QTest::newRow("nenhuma") << 2;
    }

    void semAsAnimacoesTodasONomeDoAppEntraDeUmaVez()
    {
        QFETCH(int, nivel);
        Cena cena({QStringLiteral("islandFocusedApp")});
        cena.modelo.setAnimations(true, nivel, 100, 0);
        cena.janelas.setForeground(janela(QStringLiteral("terminal")));
        cena.avanca(0.01);
        QQuickItem *app = cena.item("appEmFoco");
        cena.janelas.setForeground(janela(QStringLiteral("um navegador com nome bem comprido")));
        cena.avanca(0.01);
        QVERIFY(!cena.item("appEmFocoAntes")->isVisible());
        QCOMPARE(cena.item("appEmFocoAgora")->opacity(), 1.0);
        QCOMPARE(cena.item("appEmFocoAgora")->property("y").toDouble(), 0.0);
        if (nivel == 2)
            QCOMPARE(app->width(), 22.0 + 140 + 6);
    }
};

ILHA_TEST_MAIN(TesteItensDaPilulaImagem)
#include "teste_itens_da_pilula_imagem.moc"
