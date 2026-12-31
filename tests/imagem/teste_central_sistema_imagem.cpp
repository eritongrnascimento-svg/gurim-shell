// Os controles do sistema da Central desenhados fora da tela, contra as fontes simuladas: a
// luz noturna e "Não incomodar", o brilho por tela, a bateria e a energia, o modo avião, os
// atalhos, os esmaecidos com o motivo, e os ícones da bateria e do brilho na pílula com os
// seus painéis. Medidas do mod (ControlPanel::Layout, 78434): seção de brilho de 72 (com
// mais telas, 40 + 52 por tela), bateria de 50, energia de 76.
#include "aplicativo/network_binding.h"
#include "aplicativo/options_binding.h"
#include "aplicativo/system_binding.h"
#include "apoio/fake_network_source.h"
#include "apoio/fake_system_sources.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QImage>
#include <QQuickItem>
#include <QQuickView>
#include <QTemporaryDir>
#include <QWheelEvent>

struct Cena {
    QTemporaryDir pasta;
    SettingsStore opcoes{pasta.filePath(QStringLiteral("ilharc")), padroesDoMod()};
    FakeNetworkSource rede;
    FakeBluetoothSource bluetooth;
    FakeSwitchSource luz;
    FakeSwitchSource naoIncomodar;
    FakeBrightnessSource brilho;
    FakePowerSource energia;
    FakeLauncher atalhos;
    IslandModel modelo;
    QQuickView ilha;
    QQuickView painel;

    static constexpr int kLargura = 700, kAltura = 900;

    Cena()
    {
        bindOptions(opcoes, modelo);
        opcoes.setValue(QStringLiteral("islandBrightness"), 1);
        bindNetworkSource(rede, modelo);
        bindBluetoothSource(bluetooth, modelo);
        bindNightLightSource(luz, modelo);
        bindDoNotDisturbSource(naoIncomodar, modelo);
        bindBrightnessSource(brilho, modelo);
        bindPowerSource(energia, modelo);
        atalhos.missing = {QStringLiteral("calculator")};
        bindLauncher(atalhos, modelo);
        modelo.setLocale(QLocale(QLocale::Portuguese, QLocale::Brazil));
        modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 1, 50)));
        loadIslandSurface(ilha, &modelo, QSize(kLargura, kAltura));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(kLargura, kAltura);
        loadPanelSurface(painel, &modelo, ilha.rootObject());
    }

    QQuickItem *item(const char *nome) const { return ilha.rootObject()->findChild<QQuickItem *>(QLatin1String(nome)); }
    QPoint meio(const char *nome) const
    {
        QQuickItem *i = item(nome);
        return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint();
    }
    static QQuickItem *procura(QQuickItem *em, const QString &nome)
    {
        if (em->objectName() == nome && em->isVisible())
            return em;
        for (QQuickItem *filho : em->childItems())
            if (QQuickItem *achado = procura(filho, nome))
                return achado;
        return nullptr;
    }
    QQuickItem *noPainel(const QString &nome) const { return procura(painel.rootObject(), nome); }
    QQuickItem *em(const QString &dentro, const QString &nome) const { return procura(noPainel(dentro), nome); }
    static QRect lugar(QQuickItem *i) { return i->mapRectToScene(QRectF(0, 0, i->width(), i->height())).toRect(); }
    QRect lugar(const QString &nome) const { return lugar(noPainel(nome)); }
    QString texto(const QString &dentro, const QString &nome) const { return em(dentro, nome)->property("text").toString(); }

    void anda() { QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, 5)); }
    void abrePor(const char *item)
    {
        (void)ilha.grabWindow();
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio(item));
        (void)QTest::qWaitForWindowExposed(&painel);
        anda();
        (void)painel.grabWindow();
    }
    void abre() { abrePor("centralDeControle"); }
    void clica(QQuickItem *i, QPoint onde = {})
    {
        (void)painel.grabWindow();
        const QRect r = lugar(i);
        QTest::mouseClick(&painel, Qt::LeftButton, {}, onde.isNull() ? r.center() : r.topLeft() + onde);
        anda();
    }
    void clica(const QString &nome) { clica(noPainel(nome)); }
    void salva(const char *nome)
    {
        if (qEnvironmentVariableIsSet("ILHA_SALVAR_IMAGEM"))
            painel.grabWindow().save(qEnvironmentVariable("ILHA_SALVAR_IMAGEM") + QLatin1Char('.') + QLatin1String(nome)
                                     + QStringLiteral(".png"));
    }
    // Pontos do azul de destaque (#0A85FF) no item.
    int azuis(QQuickItem *i)
    {
        const QImage imagem = painel.grabWindow().convertToFormat(QImage::Format_ARGB32);
        const QRect area = lugar(i);
        int n = 0;
        for (int y = area.top(); y <= area.bottom(); ++y)
            for (int x = area.left(); x <= area.right(); ++x) {
                const QRgb p = imagem.pixel(x, y);
                n += qBlue(p) > 200 && qRed(p) < 60 && qGreen(p) > 100 && qGreen(p) < 160;
            }
        return n;
    }
};

class TesteCentralSistemaImagem : public QObject {
    Q_OBJECT
private slots:
    // O ícone redondo liga e desliga; ligado, fica no destaque.
    void naoIncomodarEALuzNoturnaLigamPeloIcone()
    {
        Cena cena;
        cena.abre();
        cena.salva("central-sistema");
        QQuickItem *icone = cena.em(QStringLiteral("blocoNaoIncomodar"), QStringLiteral("icone"));
        QCOMPARE(cena.azuis(icone), 0);
        cena.clica(icone);
        cena.clica(cena.em(QStringLiteral("blocoLuzNoturna"), QStringLiteral("icone")));
        QCOMPARE(cena.naoIncomodar.writes, QStringList{QStringLiteral("ligar")});
        QCOMPARE(cena.luz.writes, QStringList{QStringLiteral("ligar")});
        cena.naoIncomodar.set({true, true, true});
        QVERIFY(cena.azuis(icone) > 200);
        QCOMPARE(cena.texto(QStringLiteral("blocoNaoIncomodar"), QStringLiteral("subtitulo")), QStringLiteral("Ligado"));
        QCOMPARE(cena.texto(QStringLiteral("blocoLuzNoturna"), QStringLiteral("subtitulo")), QStringLiteral("Desligada"));
    }

    // Sem a interface do Plasma, ou com a luz noturna desativada nas Configurações do
    // sistema: esmaecidos com o motivo, e o ícone não responde.
    void semAInterfaceFicamEsmaecidosComOMotivo()
    {
        Cena cena;
        cena.naoIncomodar.set(SwitchState());
        cena.luz.set({true, false, false});
        cena.abre();
        cena.salva("central-sem-plasma");
        QVERIFY(cena.noPainel(QStringLiteral("blocoNaoIncomodar"))->opacity() < 0.75);
        QVERIFY(cena.noPainel(QStringLiteral("blocoLuzNoturna"))->opacity() < 0.75);
        QCOMPARE(cena.texto(QStringLiteral("blocoNaoIncomodar"), QStringLiteral("subtitulo")),
                 QStringLiteral("O Plasma não oferece este controle"));
        QCOMPARE(cena.texto(QStringLiteral("blocoLuzNoturna"), QStringLiteral("subtitulo")),
                 QStringLiteral("Ative nas Configurações do sistema"));
        cena.clica(cena.em(QStringLiteral("blocoNaoIncomodar"), QStringLiteral("icone")));
        cena.clica(cena.em(QStringLiteral("blocoLuzNoturna"), QStringLiteral("icone")));
        QCOMPARE(cena.naoIncomodar.writes, QStringList());
        QCOMPARE(cena.luz.writes, QStringList());
    }

    // Um controle deslizante por tela, sob o nome dela; o clique muda o brilho daquela tela.
    void oBrilhoTemUmControlePorTela()
    {
        Cena cena;
        cena.abre();
        QCOMPARE(cena.lugar(QStringLiteral("secaoDeBrilho")).height(), 40 + 2 * 52);
        QCOMPARE(cena.texto(QStringLiteral("secaoDeBrilho"), QStringLiteral("nomeDaTela1")), QStringLiteral("Monitor"));
        QCOMPARE(cena.texto(QStringLiteral("secaoDeBrilho"), QStringLiteral("brilhoDaTela1")), QStringLiteral("50%"));
        QQuickItem *barra = cena.em(QStringLiteral("secaoDeBrilho"), QStringLiteral("barraDeBrilho1"));
        cena.clica(barra, QPoint(barra->width() - 2, barra->height() / 2));
        QCOMPARE(cena.brilho.writes, QStringList{QStringLiteral("display1 100")});
        // Com uma tela só, uma barra sob o título e a porcentagem nele.
        BrightnessState uma = cena.brilho.state();
        uma.displays.removeLast();
        cena.brilho.set(uma);
        cena.anda();
        (void)cena.painel.grabWindow();
        QCOMPARE(cena.lugar(QStringLiteral("secaoDeBrilho")).height(), 72);
        QVERIFY(!cena.em(QStringLiteral("secaoDeBrilho"), QStringLiteral("nomeDaTela0")));
        QCOMPARE(cena.texto(QStringLiteral("secaoDeBrilho"), QStringLiteral("brilhoDaTela0")), QStringLiteral("60%"));
    }

    // O arraste segue o mouse até soltar, mesmo com o brilho que o sistema devolve no meio
    // (o DDC/CI responde atrasado): a barra não pula para trás e o último pedido é o do ponto
    // em que o mouse soltou (issue 44).
    void arrastarOBrilhoSegueOMouseComOSistemaRespondendo()
    {
        Cena cena;
        cena.abre();
        QQuickItem *barra = cena.em(QStringLiteral("secaoDeBrilho"), QStringLiteral("barraDeBrilho1"));
        const QRect r = Cena::lugar(barra);
        const int y = r.center().y();
        auto ponto = [&](double v) { return QPoint(r.left() + qRound(r.height() / 2.0 + v * (r.width() - r.height())), y); };
        (void)cena.painel.grabWindow();
        QTest::mousePress(&cena.painel, Qt::LeftButton, {}, ponto(0.5));
        for (double v : {0.45, 0.4, 0.35, 0.3, 0.25, 0.2}) {
            QTest::mouseMove(&cena.painel, ponto(v));
            // O sistema devolve um valor velho a cada passo.
            BrightnessState velho = cena.brilho.state();
            velho.displays[1].brightness = qRound((v + 0.1) * 100);
            cena.brilho.set(velho);
            cena.anda();
            QVERIFY(qAbs(barra->property("fim").toDouble() - (barra->height() + (barra->width() - barra->height()) * v)) < 1);
        }
        QTest::mouseRelease(&cena.painel, Qt::LeftButton, {}, ponto(0.2));
        QCOMPARE(cena.brilho.writes.last(), QStringLiteral("display1 20"));
    }

    // Sem o PowerDevil: a seção esmaecida com o motivo, e a ilha continua.
    void semOPowerDevilOBrilhoFicaEsmaecido()
    {
        Cena cena;
        cena.brilho.set(BrightnessState());
        cena.abre();
        QQuickItem *secao = cena.noPainel(QStringLiteral("secaoDeBrilho"));
        QVERIFY(secao->opacity() < 0.75);
        QCOMPARE(cena.texto(QStringLiteral("secaoDeBrilho"), QStringLiteral("motivoDoBrilho")),
                 QStringLiteral("O Plasma não informa o brilho"));
        QVERIFY(!cena.item("brilho")->isVisible());
    }

    // A bateria com o nível e a carga; a energia com os perfis, e o clique troca de perfil.
    void aBateriaEAEnergia()
    {
        Cena cena;
        cena.abre();
        QCOMPARE(cena.lugar(QStringLiteral("secaoDeBateria")).height(), 50);
        QCOMPARE(cena.texto(QStringLiteral("secaoDeBateria"), QStringLiteral("subtitulo")), QStringLiteral("Na bateria"));
        QCOMPARE(cena.lugar(QStringLiteral("secaoDeEnergia")).height(), 76);
        QCOMPARE(cena.texto(QStringLiteral("perfil0"), QStringLiteral("nomeDoPerfil")), QStringLiteral("Eficiência"));
        QVERIFY(cena.azuis(cena.noPainel(QStringLiteral("perfil1"))) > 100);
        cena.clica(QStringLiteral("perfil0"));
        QCOMPARE(cena.energia.writes, QStringList{QStringLiteral("power-saver")});
        // Sem bateria nem perfis, as duas seções somem, como no mod.
        cena.energia.set(PowerState());
        cena.anda();
        QVERIFY(!cena.noPainel(QStringLiteral("secaoDeBateria")));
        QVERIFY(!cena.noPainel(QStringLiteral("secaoDeEnergia")));
    }

    // Com a lista de controles guardada: o modo avião e os atalhos; os sem equivalente e os
    // não instalados, esmaecidos com o motivo.
    void oModoAviaoEOsAtalhos()
    {
        Cena cena;
        cena.opcoes.setValue(QStringLiteral("controls"), QStringLiteral("airplane,lock,screenshot,cast,calculator,darkMode"));
        cena.abre();
        cena.salva("central-atalhos");
        cena.clica(cena.em(QStringLiteral("blocoModoAviao"), QStringLiteral("icone")));
        QCOMPARE(cena.rede.writes, QStringList{QStringLiteral("wi-fi 0")});
        QCOMPARE(cena.bluetooth.writes, QStringList{QStringLiteral("bluetooth 0")});
        cena.clica(QStringLiteral("quadrado:lock"));
        cena.clica(QStringLiteral("quadrado:screenshot"));
        cena.clica(QStringLiteral("quadrado:cast"));
        cena.clica(QStringLiteral("quadrado:calculator"));
        cena.clica(QStringLiteral("quadrado:darkMode"));
        QCOMPARE(cena.atalhos.launched, (QStringList{QStringLiteral("lock"), QStringLiteral("screenshot"), QStringLiteral("darkMode")}));
        QQuickItem *transmitir = cena.noPainel(QStringLiteral("quadrado:cast"));
        QVERIFY(transmitir->opacity() < 0.75);
        QCOMPARE(transmitir->property("motivo").toString(), QStringLiteral("Sem equivalente no Plasma"));
        QCOMPARE(cena.noPainel(QStringLiteral("quadrado:calculator"))->property("motivo").toString(),
                 QStringLiteral("Não instalado"));
    }

    // Os ícones na pílula: a bateria abre só a bateria e a energia, o brilho só o brilho,
    // cada um com a seta de volta para a Central inteira; a roda no brilho o muda.
    void osIconesDaPilulaAbremSoASuaPagina()
    {
        Cena cena;
        QVERIFY(cena.item("bateria")->isVisible());
        QVERIFY(cena.item("brilho")->isVisible());
        cena.abrePor("bateria");
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("battery"));
        cena.salva("so-bateria");
        QVERIFY(cena.noPainel(QStringLiteral("secaoDeBateria")));
        QVERIFY(cena.noPainel(QStringLiteral("secaoDeEnergia")));
        QVERIFY(!cena.noPainel(QStringLiteral("blocoDeWifi")));
        cena.clica(QStringLiteral("volta"));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("control"));
        QVERIFY(cena.noPainel(QStringLiteral("blocoDeWifi")));
        cena.modelo.closePanel();
        cena.anda();
        cena.abrePor("brilho");
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("brightness"));
        QVERIFY(cena.noPainel(QStringLiteral("secaoDeBrilho")));
        QVERIFY(!cena.noPainel(QStringLiteral("secaoDeBateria")));

        const QPoint onde = cena.meio("brilho");
        QWheelEvent roda(onde, cena.ilha.mapToGlobal(onde), QPoint(), QPoint(0, 120), Qt::NoButton, {}, Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(&cena.ilha, &roda);
        QCOMPARE(cena.brilho.writes, (QStringList{QStringLiteral("display0 650")}));
        // E o nível pedido na bolha de texto sob o item (mod: ShowTextBubble, 104845), por 1,6 s.
        QQuickItem *bolha = cena.item("bolhaDeTexto");
        QCOMPARE(bolha->property("texto").toString(), QStringLiteral("Brilho 65%"));
        QVERIFY(bolha->isVisible());
        cena.modelo.advanceTime(1.7);
        QVERIFY(!cena.modelo.textBubbleShown());
    }

    // A bolha do brilho cabe na largura
    // já reservada: a superfície não cresce, e o que está sob o mouse não se mexe.
    void aBolhaDoBrilhoNaoMudaALarguraDaSuperficie()
    {
        Cena cena;
        const qreal largura = cena.ilha.rootObject()->width();
        QTest::mouseMove(&cena.ilha, cena.meio("brilho"));
        const QPoint onde = cena.meio("brilho");
        QWheelEvent roda(onde, cena.ilha.mapToGlobal(onde), QPoint(), QPoint(0, 120), Qt::NoButton, {}, Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(&cena.ilha, &roda);
        QVERIFY(cena.item("bolhaDeTexto")->isVisible());
        QCOMPARE(cena.ilha.rootObject()->width(), largura);
        // Com a bolha mais larga possível ("Brilho 100%"), idem.
        BrightnessState cheio = cena.brilho.state();
        cheio.displays[0].brightness = 950;
        cena.brilho.set(cheio);
        QCoreApplication::sendEvent(&cena.ilha, &roda);
        QCOMPARE(cena.item("bolhaDeTexto")->property("texto").toString(), QStringLiteral("Brilho 100%"));
        cena.modelo.advanceTime(0.1);
        QCOMPARE(cena.ilha.rootObject()->width(), largura);
    }
};

ILHA_TEST_MAIN(TesteCentralSistemaImagem)
#include "teste_central_sistema_imagem.moc"
