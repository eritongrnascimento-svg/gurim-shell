// O timer desenhado fora da tela, com um relógio falso: o ícone na pílula, o painel com as abas
// (mod: TimerPanel, 60920), o anel e o tempo depois de Iniciar, o tempo na pílula (PillGroup::Timer,
// 105915), um alarme novo pelo painel e a linha minimizada que vira a pílula pequena com o anel
// (islandTimerLine, 103237).
#include "aplicativo/options_binding.h"
#include "aplicativo/timer_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QQuickItem>
#include <QQuickView>
#include <QTemporaryDir>

namespace {
const QDateTime kAgora(QDate(2026, 10, 6), QTime(14, 50));
} // namespace

struct Cena {
    QTemporaryDir pasta;
    SettingsStore opcoes{pasta.filePath(QStringLiteral("ilharc")), padroesDoMod()};
    IslandModel modelo;
    QQuickView ilha;
    QQuickView painel;

    Cena()
    {
        bindOptions(opcoes, modelo);
        bindTimer(opcoes, modelo);
        opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        opcoes.setValue(QStringLiteral("islandVolume"), 0);
        opcoes.setValue(QStringLiteral("islandTimer"), 1);
        modelo.setNow(kAgora);
        loadIslandSurface(ilha, &modelo, QSize(800, 600));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(800, 600);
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
    QQuickItem *noPainel(const char *nome) const { return procura(painel.rootObject(), QLatin1String(nome)); }
    static QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
    void clica(const char *nome)
    {
        QTest::mouseClick(&painel, Qt::LeftButton, {}, meio(noPainel(nome)));
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, 5));
        QTest::qWait(20); // as colunas do painel se arrumam no próximo quadro da janela
    }
    // Um evento de roda de verdade no meio de um item do painel.
    void gira(QQuickItem *alvo, int delta)
    {
        const QPointF ponto = meio(alvo);
        QWheelEvent evento(ponto, painel.mapToGlobal(ponto), QPoint(), QPoint(0, delta), Qt::NoButton, Qt::NoModifier,
                           Qt::NoScrollPhase, false);
        QGuiApplication::sendEvent(&painel, &evento);
    }
    // Apertar, arrastar `dy` em passos de 10 px e soltar.
    void arrasta(QQuickItem *alvo, int dy)
    {
        const QPoint de = meio(alvo);
        QTest::mousePress(&painel, Qt::LeftButton, {}, de);
        for (int y = 10; y <= std::abs(dy); y += 10)
            QTest::mouseMove(&painel, de + QPoint(0, dy > 0 ? y : -y));
        QTest::mouseRelease(&painel, Qt::LeftButton, {}, de + QPoint(0, dy));
    }
    void abre()
    {
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio(item("timerNaPilula")));
        QCOMPARE(modelo.openPanel(), QStringLiteral("timer"));
        (void)QTest::qWaitForWindowExposed(&painel);
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, 5));
    }
};

class TesteTimerImagem : public QObject {
    Q_OBJECT
private slots:
    // Mod 61895-61904 e 105919: Iniciar põe o anel com o tempo no painel, e o tempo na pílula.
    void iniciarMostraOAnelEOTempoNaPilula()
    {
        Cena cena;
        QQuickItem *naPilula = cena.item("timerNaPilula");
        QVERIFY(naPilula && naPilula->isVisible());
        const qreal icone = naPilula->width();
        cena.abre();
        QVERIFY(!cena.noPainel("anelDoPainel")->isVisible());
        cena.clica("botaoDaDireita");
        QVERIFY(cena.modelo.timer()->running(TimerModel::Timer));
        QVERIFY(cena.noPainel("anelDoPainel")->isVisible());
        QCOMPARE(cena.noPainel("tempoDoPainel")->property("text").toString(), QStringLiteral("5:00"));
        cena.modelo.setNow(kAgora.addSecs(61));
        QCOMPARE(cena.noPainel("tempoDoPainel")->property("text").toString(), QStringLiteral("3:59"));
        QCOMPARE(cena.item("tempoDoTimer")->property("text").toString(), QStringLiteral("3:59"));
        QVERIFY(naPilula->width() > icone);
        // A largura de "88:88" guardada: o tempo que muda não mexe na pílula.
        const qreal largura = naPilula->width();
        cena.modelo.setNow(kAgora.addSecs(62));
        QCOMPARE(naPilula->width(), largura);
    }

    // Mod 61210 e 61231: "+ Adicionar alarme", o nome e Salvar guardam o alarme.
    // Mod 61023, 61058-61072 e 61450-61464: a página entra do lado da aba escolhida (de 24 de lado, com a
    // opacidade, em 0,32 s) e as abas ficam onde estão. Não é decoração: só sem animações ela some (SpringTowards).
    void aPaginaDeslizaDoLadoDaAbaEscolhida()
    {
        Cena cena;
        cena.abre();
        QQuickItem *pagina = cena.noPainel("paginaDoTimer");
        QQuickItem *aba = cena.noPainel("aba0");
        QVERIFY(pagina && aba);
        const auto avanca = [&](double segundos) {
            QMetaObject::invokeMethod(cena.painel.rootObject(), "avancar", Q_ARG(QVariant, segundos));
        };
        const qreal x0 = pagina->mapToScene({}).x();
        const qreal abaX = aba->mapToScene({}).x();
        QCOMPARE(pagina->opacity(), 1.0); // abrir não desliza
        // Para uma aba mais à direita, a página vem da direita.
        cena.modelo.timer()->setTab(TimerModel::AlarmsTab);
        QCOMPARE(pagina->opacity(), 0.0);
        QCOMPARE(pagina->mapToScene({}).x(), x0 + 24);
        avanca(0.05);
        QVERIFY(pagina->opacity() > 0 && pagina->opacity() < 1);
        const qreal depois = pagina->mapToScene({}).x() - x0;
        QVERIFY(depois > 0 && depois < 24);
        QCOMPARE(aba->mapToScene({}).x(), abaX); // as abas não deslizam
        avanca(0.05);
        QVERIFY(pagina->mapToScene({}).x() - x0 < depois);
        avanca(5);
        QCOMPARE(pagina->opacity(), 1.0);
        QCOMPARE(pagina->mapToScene({}).x(), x0);
        // Para uma mais à esquerda, da esquerda.
        cena.modelo.timer()->setTab(TimerModel::StopwatchTab);
        avanca(0.05);
        QVERIFY(pagina->mapToScene({}).x() - x0 < 0);
        avanca(5);
        QCOMPARE(pagina->mapToScene({}).x(), x0);
        QCOMPARE(pagina->opacity(), 1.0);
    }

    // Parciais ainda deslizam; sem animações, na hora.
    void sePularAsAnimacoesAPaginaEntraDeUmaVez()
    {
        Cena cena;
        cena.modelo.setAnimations(true, 1, 100, 0);
        cena.abre();
        QQuickItem *pagina = cena.noPainel("paginaDoTimer");
        cena.modelo.timer()->setTab(TimerModel::AlarmsTab);
        QCOMPARE(pagina->opacity(), 0.0); // parciais: ainda desliza
        QMetaObject::invokeMethod(cena.painel.rootObject(), "avancar", Q_ARG(QVariant, 5));
        cena.modelo.setAnimations(true, 2, 100, 0);
        cena.modelo.timer()->setTab(TimerModel::StopwatchTab);
        QCOMPARE(pagina->opacity(), 1.0);
    }

    void umAlarmeNovoPeloPainel()
    {
        Cena cena;
        cena.abre();
        cena.clica("aba3");
        QCOMPARE(cena.modelo.timer()->tab(), int(TimerModel::AlarmsTab));
        cena.clica("adicionarAlarme");
        QQuickItem *nome = cena.noPainel("nomeDoAlarme");
        QVERIFY(nome && nome->isVisible());
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(nome));
        QTRY_VERIFY(nome->hasActiveFocus());
        for (const char c : QByteArray("Acordar"))
            QTest::keyClick(&cena.painel, c);
        cena.clica("salvarAlarme");
        QCOMPARE(cena.opcoes.value(QStringLiteral("alarms")).toString(), QStringLiteral("420,1,1,127,Acordar\n"));
        QVERIFY(!nome->isVisible());
    }

    // Issue 93. Mod: OnWheel (61305-61323): a roda anda um passo a cada dente inteiro (120); os
    // pedaços de uma roda de alta resolução se somam. Para cima, o valor de cima (StepWheel com
    // -steps). Os passos valem na hora e ficam guardados ao fechar o painel (61014).
    void aRodaAndaUmPassoPorDente()
    {
        Cena cena;
        cena.abre();
        QQuickItem *minutos = cena.noPainel("rodaDosMinutos0");
        QVERIFY(minutos && minutos->isVisible());
        for (int i = 0; i < 10; ++i)
            cena.gira(minutos, 12);
        QCOMPARE(cena.modelo.timer()->timerLength(), 4 * 60);
        cena.gira(minutos, -120);
        cena.gira(minutos, -120);
        QCOMPARE(cena.modelo.timer()->timerLength(), 6 * 60);
        QCOMPARE(cena.opcoes.value(QStringLiteral("timerLength")).toInt(), 5 * 60);
        cena.modelo.closePanel();
        QCOMPARE(cena.opcoes.value(QStringLiteral("timerLength")).toInt(), 6 * 60);
    }

    // Mod: SetWheelValue (61501-61515): cada roda dá a volta sozinha, e a duração tem um segundo
    // ao menos; descendo os minutos de 0:06:00 por 0:00:00, os segundos ficam em 01.
    void passarPorZeroDeixaUmSegundo()
    {
        Cena cena;
        cena.modelo.timer()->setLength(0, 6 * 60);
        cena.abre();
        QQuickItem *minutos = cena.noPainel("rodaDosMinutos0");
        for (int i = 0; i < 9; ++i)
            cena.gira(minutos, 120);
        QCOMPARE(cena.modelo.timer()->timerLength(), 57 * 60 + 1);
    }

    // Mod: OnMouseMove e OnMouseUp (61085-61146): arrastar anda um passo a cada linha (30 px),
    // para baixo o valor de baixo, e fica guardado ao soltar. Também nas rodas do alarme novo.
    void arrastarARodaGuardaAoSoltar()
    {
        Cena cena;
        cena.abre();
        cena.arrasta(cena.noPainel("rodaDasHoras0"), -60);
        QCOMPARE(cena.modelo.timer()->timerLength(), 2 * 3600 + 5 * 60);
        QCOMPARE(cena.opcoes.value(QStringLiteral("timerLength")).toInt(), 2 * 3600 + 5 * 60);

        cena.clica("aba3");
        cena.clica("adicionarAlarme");
        QQuickItem *hora = cena.noPainel("rodaDaHoraDoAlarme");
        QVERIFY(hora && hora->isVisible());
        cena.gira(hora, 120);
        QCOMPARE(hora->property("valor").toInt(), 6);
        cena.arrasta(hora, 300);
        QCOMPARE(hora->property("valor").toInt(), 20); // 6 - 10, dando a volta
        QQuickItem *minuto = cena.noPainel("rodaDoMinutoDoAlarme");
        cena.gira(minuto, -120);
        QCOMPARE(minuto->property("valor").toInt(), 1);
        cena.clica("salvarAlarme");
        QCOMPARE(cena.opcoes.value(QStringLiteral("alarms")).toString(), QStringLiteral("1201,1,1,127,\n"));
    }

    // Mod: OnMouseUp, OnChar e EndTyping (61132-61146, 61373-61398, 61560-61574): um clique na
    // roda passa a digitar; dois algarismos valem, ficam guardados e passam à roda seguinte; Esc
    // desiste do que foi digitado.
    void asRodasAceitamAlgarismos()
    {
        Cena cena;
        cena.abre();
        QQuickItem *minutos = cena.noPainel("rodaDosMinutos0");
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(minutos));
        QTRY_VERIFY(minutos->hasActiveFocus());
        QTest::keyClick(&cena.painel, Qt::Key_1);
        QTest::keyClick(&cena.painel, Qt::Key_2);
        QCOMPARE(cena.modelo.timer()->timerLength(), 12 * 60);
        QCOMPARE(cena.opcoes.value(QStringLiteral("timerLength")).toInt(), 12 * 60);
        QQuickItem *segundos = cena.noPainel("rodaDosSegundos0");
        QVERIFY(segundos->hasActiveFocus());
        QTest::keyClick(&cena.painel, Qt::Key_7);
        QTest::keyClick(&cena.painel, Qt::Key_Return);
        QCOMPARE(cena.modelo.timer()->timerLength(), 12 * 60 + 7);
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(segundos));
        QTest::keyClick(&cena.painel, Qt::Key_4);
        QTest::keyClick(&cena.painel, Qt::Key_Escape);
        QCOMPARE(cena.modelo.timer()->timerLength(), 12 * 60 + 7);
    }

    // Mod 118524-118531 e 61907-61991: o clique no tempo da pílula abre as Live Activities;
    // cancelado o último, o painel fecha (61191).
    void oTempoNaPilulaAbreAsLiveActivities()
    {
        Cena cena;
        cena.modelo.timer()->primary(TimerModel::Timer);
        cena.modelo.setNow(kAgora.addSecs(1));
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, Cena::meio(cena.item("tempoDoTimer")));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("timer"));
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        QMetaObject::invokeMethod(cena.painel.rootObject(), "avancar", Q_ARG(QVariant, 5));
        QQuickItem *lista = cena.noPainel("liveActivities");
        QVERIFY(lista && lista->isVisible());
        QCOMPARE(cena.noPainel("tempoDaAtividade0")->property("text").toString(), QStringLiteral("4:59"));
        cena.clica("cancelarAtividade0");
        QVERIFY(cena.modelo.openPanel().isEmpty());
    }

    // Mod 107594 e 114181: o aviso do alarme com o botão Parar, numa fileira embaixo; o clique
    // nele fecha o aviso.
    void oAvisoDoAlarmeTemOParar()
    {
        Cena cena;
        cena.modelo.timer()->saveAlarm(-1, 14 * 60 + 51, true, TimerModel::kEveryDay, QString());
        cena.modelo.setNow(kAgora.addSecs(60));
        QCOMPARE(cena.modelo.notifications()->banner().value(QStringLiteral("summary")).toString(), QStringLiteral("Alarme"));
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        QMetaObject::invokeMethod(cena.painel.rootObject(), "avancar", Q_ARG(QVariant, 5));
        QQuickItem *parar = nullptr;
        QTRY_VERIFY((parar = cena.noPainel("acaoDoAviso0")) && parar->isVisible() && parar->width() > 0);
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(parar));
        QVERIFY(cena.modelo.notifications()->banner().isEmpty());
    }

    // Mod 103327: minimizada com o timer correndo, a pílula pequena com o anel e o tempo.
    void aLinhaViraAPilulaPequenaComOAnel()
    {
        Cena cena;
        cena.modelo.timer()->primary(TimerModel::Timer);
        cena.modelo.toggleMinimized();
        QQuickItem *anel = cena.item("anelNaLinha");
        QVERIFY(anel && anel->isVisible());
        QCOMPARE(cena.item("horaEscondida")->property("text").toString(), QStringLiteral("5:00"));
        QVERIFY(anel->x() + anel->width() <= cena.item("horaEscondida")->x());
    }
};

ILHA_TEST_MAIN(TesteTimerImagem)
#include "teste_timer_imagem.moc"
