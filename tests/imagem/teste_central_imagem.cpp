// A Central de controle desenhada fora da tela, contra as fontes simuladas: o ícone na pílula,
// a página inicial (blocos largos, quadrados, som e engrenagem), as páginas de Wi-Fi, da senha
// e de Bluetooth, os blocos esmaecidos sem adaptador, as vistas do som e a cor de destaque.
// Medidas do mod (ControlPanel::Layout, 78434): painel de 340, espaço interno de 16,
// controles a 10 um do outro, blocos de 62 dois por linha, quadrados de 64 quatro por linha,
// linhas de 40.
#include "aplicativo/network_binding.h"
#include "aplicativo/sound_binding.h"
#include "apoio/fake_network_source.h"
#include "apoio/fake_sound_source.h"
#include "apoio/teste.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QImage>
#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>

struct Cena {
    FakeNetworkSource rede;
    FakeBluetoothSource bluetooth;
    FakeSoundSource som;
    IslandModel modelo;
    QQuickView ilha;
    QQuickView painel;

    static constexpr int kLargura = 700, kAltura = 640;

    Cena()
    {
        bindNetworkSource(rede, modelo);
        bindBluetoothSource(bluetooth, modelo);
        bindSoundSource(som, modelo);
        modelo.setLocale(QLocale(QLocale::Portuguese, QLocale::Brazil));
        modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 1, 50)));
        loadIslandSurface(ilha, &modelo, QSize(kLargura, kAltura));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(kLargura, kAltura);
        loadPanelSurface(painel, &modelo, ilha.rootObject());
    }

    QQuickItem *item(const char *nome) const
    {
        return ilha.rootObject()->findChild<QQuickItem *>(QLatin1String(nome));
    }
    QPoint meio(const char *nome) const
    {
        QQuickItem *i = item(nome);
        return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint();
    }
    // Pela árvore do desenho: as linhas de um Repeater não são filhas dele como objetos.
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
    QString texto(const QString &nome) const { return noPainel(nome)->property("text").toString(); }

    void anda() { QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, 5)); }
    void abre()
    {
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio("centralDeControle"));
        (void)QTest::qWaitForWindowExposed(&painel);
        anda();
    }
    void clica(QQuickItem *i)
    {
        // Desenhar antes põe as fileiras no lugar (o Row as arruma só no quadro seguinte).
        (void)painel.grabWindow();
        QTest::mouseClick(&painel, Qt::LeftButton, {}, lugar(i).center());
        anda();
    }
    void clica(const QString &nome) { clica(noPainel(nome)); }
    bool naPagina(const char *pagina) const
    {
        QQuickItem *p = noPainel(QLatin1String(pagina));
        return p && p->isVisible();
    }

    QImage imagem() { return painel.grabWindow().convertToFormat(QImage::Format_ARGB32); }
    void salva(const QImage &imagem, const char *nome)
    {
        if (qEnvironmentVariableIsSet("ILHA_SALVAR_IMAGEM"))
            imagem.save(qEnvironmentVariable("ILHA_SALVAR_IMAGEM") + QLatin1Char('.') + QLatin1String(nome) + QStringLiteral(".png"));
    }
    static QRect pintado(const QImage &image)
    {
        QRect area;
        for (int y = 0; y < image.height(); ++y)
            for (int x = 0; x < image.width(); ++x)
                if (qAlpha(image.pixel(x, y)) > 128)
                    area |= QRect(x, y, 1, 1);
        return area;
    }
    // Pontos do azul de destaque (#0A85FF) na área.
    static int azuis(const QImage &image, const QRect &area)
    {
        int n = 0;
        for (int y = area.top(); y <= area.bottom(); ++y)
            for (int x = area.left(); x <= area.right(); ++x) {
                const QRgb p = image.pixel(x, y);
                n += qBlue(p) > 200 && qRed(p) < 60 && qGreen(p) > 100 && qGreen(p) < 160;
            }
        return n;
    }
};

class TesteCentralImagem : public QObject {
    Q_OBJECT
private slots:
    // O ícone fica antes do volume e do relógio (mod: PillGroup::Network antes de Volume).
    void oIconeFicaNaPilulaAntesDoVolume()
    {
        Cena cena;
        QVERIFY(cena.item("centralDeControle")->isVisible());
        QVERIFY(cena.meio("centralDeControle").x() < cena.meio("volume").x());
        QVERIFY(cena.meio("volume").x() < cena.meio("hora").x());
    }

    void oCliqueNoIconeAbreACentralSobAPilula()
    {
        Cena cena;
        cena.abre();
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("control"));
        QVERIFY(cena.naPagina("paginaInicial"));
        const QImage imagem = cena.imagem();
        cena.salva(imagem, "central");
        const QRect pintado = Cena::pintado(imagem);
        QCOMPARE(pintado.width(), 340);
        QCOMPARE(pintado.top(), 6 + 30 + 8);
        // Abrir a Central não escreve nada nas fontes.
        QCOMPARE(cena.rede.writes, QStringList());
        QCOMPARE(cena.bluetooth.writes, QStringList());
    }

    // Os blocos largos dois por linha, os quadrados quatro por linha, depois o som e o rodapé.
    void aPaginaInicialTemOsBlocosEOsQuadradosDoMod()
    {
        Cena cena;
        cena.abre();
        const QRect pintado = Cena::pintado(cena.imagem());
        const QRect wifi = cena.lugar(QStringLiteral("blocoDeWifi"));
        const QRect bluetooth = cena.lugar(QStringLiteral("blocoDeBluetooth"));
        const QRect naoIncomodar = cena.lugar(QStringLiteral("blocoNaoIncomodar"));
        QCOMPARE(wifi.topLeft(), pintado.topLeft() + QPoint(16, 16));
        QCOMPARE(wifi.size(), QSize(149, 62));
        QCOMPARE(bluetooth.left(), wifi.right() + 1 + 10);
        QCOMPARE(bluetooth.top(), wifi.top());
        QCOMPARE(naoIncomodar.top(), wifi.bottom() + 1 + 10);
        const QRect quadrados = cena.lugar(QStringLiteral("quadrados"));
        QCOMPARE(quadrados.top(), naoIncomodar.bottom() + 1 + 10);
        QCOMPARE(quadrados.size(), QSize(308, 64));
        QCOMPARE(cena.lugar(QStringLiteral("somDaCentral")).top(), quadrados.bottom() + 1 + 10);
        // A engrenagem no canto de baixo, à direita.
        const QRect engrenagem = cena.lugar(QStringLiteral("engrenagem"));
        QCOMPARE(engrenagem.right(), pintado.right() - 16);
        QCOMPARE(engrenagem.bottom(), pintado.bottom() - 16);
    }

    // Ligado, o ícone redondo do bloco fica no destaque; o clique nele liga e desliga.
    void oIconeDoBlocoMostraELigaODesligaOWiFi()
    {
        Cena cena;
        cena.abre();
        QQuickItem *icone = cena.em(QStringLiteral("blocoDeWifi"), QStringLiteral("icone"));
        QVERIFY(Cena::azuis(cena.imagem(), Cena::lugar(icone)) > 200);
        QCOMPARE(cena.texto(QStringLiteral("subtitulo")), QStringLiteral("Casa"));
        cena.clica(icone);
        QCOMPARE(cena.rede.writes, QStringList{QStringLiteral("wi-fi 0")});
        NetworkState rede = cena.rede.state();
        rede.wifiEnabled = false;
        cena.rede.set(rede);
        QCOMPARE(Cena::azuis(cena.imagem(), Cena::lugar(icone)), 0);
        QCOMPARE(cena.em(QStringLiteral("blocoDeWifi"), QStringLiteral("subtitulo"))->property("text").toString(),
                 QStringLiteral("Desligado"));
        // Continua na página inicial: só o resto do bloco abre a página.
        QVERIFY(cena.naPagina("paginaInicial"));
    }

    void aEngrenagemAbreAsConfiguracoes()
    {
        Cena cena;
        QSignalSpy pedidos(&cena.modelo, &IslandModel::settingsRequested);
        cena.abre();
        cena.clica(QStringLiteral("engrenagem"));
        QCOMPARE(pedidos.count(), 1);
        QCOMPARE(cena.modelo.openPanel(), QString());
    }

    // A página de Wi-Fi: o cabo com a velocidade, as redes com o sinal, e a seta de volta.
    void aPaginaDeWiFiMostraOCaboEAsRedes()
    {
        Cena cena;
        NetworkState rede = cena.rede.state();
        rede.wiredConnected = true;
        rede.wiredSpeed = 1000;
        cena.rede.set(rede);
        cena.abre();
        cena.clica(QStringLiteral("blocoDeWifi"));
        QVERIFY(cena.naPagina("paginaDeWifi"));
        const QImage imagem = cena.imagem();
        cena.salva(imagem, "wifi");
        QCOMPARE(cena.texto(QStringLiteral("textoDoCabo")), QStringLiteral("Cabo de rede · Conectado · 1 Gbps"));
        const QRect cabo = cena.lugar(QStringLiteral("linhaDoCabo"));
        QCOMPARE(cabo.height(), 40);
        for (int i = 0; i < 4; ++i)
            QCOMPARE(cena.lugar(QStringLiteral("rede%1").arg(i)).top(), cabo.bottom() + 1 + 40 * i);
        // A rede em uso: o sinal no destaque e o botão de desconectar.
        QVERIFY(Cena::azuis(imagem, cena.lugar(QStringLiteral("rede0")).adjusted(0, 0, -260, 0)) > 10);
        cena.clica(cena.em(QStringLiteral("rede0"), QStringLiteral("desconectar")));
        QCOMPARE(cena.rede.writes, QStringList{QStringLiteral("desconectar Casa")});
        cena.clica(cena.em(QStringLiteral("paginaDeWifi"), QStringLiteral("volta")));
        QVERIFY(cena.naPagina("paginaInicial"));
    }

    void aChaveDaPaginaLigaEDesligaOWiFi()
    {
        Cena cena;
        cena.abre();
        cena.clica(QStringLiteral("blocoDeWifi"));
        cena.clica(cena.em(QStringLiteral("paginaDeWifi"), QStringLiteral("chave")));
        QCOMPARE(cena.rede.writes, QStringList{QStringLiteral("wi-fi 0")});
    }

    // Uma rede guardada conecta com um clique; uma protegida pede a senha, e a falha mostra o
    // motivo.
    void conectarComSenhaEVerOMotivoDaFalha()
    {
        Cena cena;
        cena.abre();
        cena.clica(QStringLiteral("blocoDeWifi"));
        cena.clica(QStringLiteral("rede3"));
        QCOMPARE(cena.rede.writes, QStringList{QStringLiteral("conectar Trabalho")});
        QVERIFY(cena.naPagina("paginaDeWifi"));
        cena.clica(QStringLiteral("rede1"));
        QVERIFY(cena.naPagina("paginaDaSenha"));
        QQuickItem *campo = cena.noPainel(QStringLiteral("campoDaSenha"));
        campo->setProperty("text", QStringLiteral("segredo"));
        cena.clica(QStringLiteral("conectar"));
        QCOMPARE(cena.rede.writes.last(), QStringLiteral("conectar Vizinho segredo"));
        NetworkState rede = cena.rede.state();
        rede.connecting = QStringLiteral("Vizinho");
        cena.rede.set(rede);
        QCOMPARE(cena.texto(QStringLiteral("estadoDaSenha")), QStringLiteral("Conectando…"));
        rede.connecting.clear();
        rede.failedNetwork = QStringLiteral("Vizinho");
        rede.failure = NetworkFailure::WrongPassword;
        cena.rede.set(rede);
        QCOMPARE(cena.texto(QStringLiteral("estadoDaSenha")), QStringLiteral("Senha incorreta"));
        cena.salva(cena.imagem(), "senha");
        // Conectada, a página volta para a lista, com o motivo apagado.
        rede.failure = NetworkFailure::None;
        rede.failedNetwork.clear();
        rede.networks[0].connected = false;
        rede.networks[1].connected = true;
        rede.networks[1].known = true;
        cena.rede.set(rede);
        QVERIFY(cena.naPagina("paginaDeWifi"));
    }

    void oMotivoDaFalhaApareceNaListaDeRedes()
    {
        Cena cena;
        NetworkState rede = cena.rede.state();
        rede.failedNetwork = QStringLiteral("Trabalho");
        rede.failure = NetworkFailure::NotFound;
        cena.rede.set(rede);
        cena.abre();
        cena.clica(QStringLiteral("blocoDeWifi"));
        QCOMPARE(cena.texto(QStringLiteral("avisoDoWifi")), QStringLiteral("Trabalho: Rede não encontrada"));
    }

    void esquecerUmaRedeGuardada()
    {
        Cena cena;
        cena.abre();
        cena.clica(QStringLiteral("blocoDeWifi"));
        QTest::mouseMove(&cena.painel, cena.lugar(QStringLiteral("rede3")).center());
        QQuickItem *esquecer = cena.em(QStringLiteral("rede3"), QStringLiteral("esquecer"));
        QVERIFY(esquecer);
        // Mod 77020-77035: o primeiro clique pergunta, e a pergunta fica mesmo sem o mouse na linha.
        QCOMPARE(esquecer->property("texto").toString(), QStringLiteral("Esquecer"));
        cena.clica(esquecer);
        QCOMPARE(cena.rede.writes, QStringList());
        esquecer = cena.em(QStringLiteral("rede3"), QStringLiteral("esquecer"));
        QVERIFY(esquecer);
        QCOMPARE(esquecer->property("texto").toString(), QStringLiteral("Esquecer mesmo?"));
        QTest::mouseMove(&cena.painel, cena.lugar(QStringLiteral("rede1")).center());
        esquecer = cena.em(QStringLiteral("rede3"), QStringLiteral("esquecer"));
        QVERIFY(esquecer);
        // O segundo clique esquece.
        cena.clica(esquecer);
        QCOMPARE(cena.rede.writes, QStringList{QStringLiteral("esquecer Trabalho")});
        // Uma rede sem conexão guardada não tem o botão.
        QTest::mouseMove(&cena.painel, cena.lugar(QStringLiteral("rede1")).center());
        QVERIFY(!cena.em(QStringLiteral("rede1"), QStringLiteral("esquecer")));
    }

    // Mod 78021 e 89649: um clique em outro lugar desfaz a pergunta, e o primeiro clique de volta a faz de novo.
    void umCliqueEmOutroLugarDesfazAPergunta()
    {
        Cena cena;
        cena.abre();
        cena.clica(QStringLiteral("blocoDeWifi"));
        QTest::mouseMove(&cena.painel, cena.lugar(QStringLiteral("rede3")).center());
        cena.clica(cena.em(QStringLiteral("rede3"), QStringLiteral("esquecer")));
        QCOMPARE(cena.em(QStringLiteral("rede3"), QStringLiteral("esquecer"))->property("texto").toString(),
                 QStringLiteral("Esquecer mesmo?"));
        // Num lugar sem controle nenhum: a linha do cabo.
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, cena.lugar(QStringLiteral("linhaDoCabo")).center());
        cena.anda();
        QTest::mouseMove(&cena.painel, cena.lugar(QStringLiteral("rede3")).center());
        QCOMPARE(cena.em(QStringLiteral("rede3"), QStringLiteral("esquecer"))->property("texto").toString(),
                 QStringLiteral("Esquecer"));
        cena.clica(cena.em(QStringLiteral("rede3"), QStringLiteral("esquecer")));
        QCOMPARE(cena.rede.writes, QStringList());
    }

    // A página de Bluetooth: os pareados; um clique conecta, o botão desconecta os fones.
    void aPaginaDeBluetoothConectaComUmClique()
    {
        Cena cena;
        cena.abre();
        cena.clica(QStringLiteral("blocoDeBluetooth"));
        QVERIFY(cena.naPagina("paginaDeBluetooth"));
        cena.salva(cena.imagem(), "bluetooth");
        QCOMPARE(cena.lugar(QStringLiteral("dispositivo1")).height(), 40);
        cena.clica(QStringLiteral("dispositivo1"));
        cena.clica(cena.em(QStringLiteral("dispositivo0"), QStringLiteral("desconectarDispositivo")));
        QCOMPARE(cena.bluetooth.writes, (QStringList{QStringLiteral("conectar AA:02"), QStringLiteral("desconectar AA:01")}));
        cena.clica(cena.em(QStringLiteral("paginaDeBluetooth"), QStringLiteral("chave")));
        QCOMPARE(cena.bluetooth.writes.last(), QStringLiteral("bluetooth 0"));
    }

    // Sem adaptador: o bloco esmaecido com o motivo, e o ícone redondo não responde.
    void semAdaptadorOBlocoFicaEsmaecidoComOMotivo()
    {
        Cena cena;
        cena.rede.set(NetworkState());
        cena.bluetooth.set(BluetoothState());
        cena.abre();
        cena.salva(cena.imagem(), "sem-adaptador");
        QQuickItem *wifi = cena.noPainel(QStringLiteral("blocoDeWifi"));
        QQuickItem *bluetooth = cena.noPainel(QStringLiteral("blocoDeBluetooth"));
        QVERIFY(wifi->opacity() < 0.75);
        QVERIFY(bluetooth->opacity() < 0.75);
        QCOMPARE(Cena::procura(wifi, QStringLiteral("subtitulo"))->property("text").toString(), QStringLiteral("Sem adaptador de Wi-Fi"));
        QCOMPARE(Cena::procura(bluetooth, QStringLiteral("subtitulo"))->property("text").toString(),
                 QStringLiteral("Sem adaptador de Bluetooth"));
        cena.clica(Cena::procura(wifi, QStringLiteral("icone")));
        cena.clica(Cena::procura(bluetooth, QStringLiteral("icone")));
        cena.clica(bluetooth);
        QVERIFY(cena.naPagina("paginaInicial"));
        QCOMPARE(cena.rede.writes, QStringList());
        QCOMPARE(cena.bluetooth.writes, QStringList());
    }

    // A página de som aberta sozinha pelo ícone de volume tem a seta de volta para a Central
    // inteira; dentro da Central, o nome da saída e o "Mixer" do bloco de som abrem a vista
    // no lugar da página inicial, e a seta dela volta para a página inicial.
    void aPaginaDeSomAbertaSozinhaVoltaParaACentralInteira()
    {
        Cena cena;
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, cena.meio("volume"));
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        cena.anda();
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("sound"));
        cena.salva(cena.imagem(), "som-sozinho");
        cena.clica(QStringLiteral("voltaDoSom"));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("control"));
        QVERIFY(cena.naPagina("paginaInicial"));
        cena.clica(cena.em(QStringLiteral("somDaCentral"), QStringLiteral("botaoDoMixer")));
        QVERIFY(cena.naPagina("paginaDeSom"));
        QVERIFY(cena.naPagina("vistaDoMixer"));
        cena.salva(cena.imagem(), "mixer-na-central");
        cena.clica(cena.em(QStringLiteral("paginaDeSom"), QStringLiteral("volta")));
        QVERIFY(cena.naPagina("paginaInicial"));
        cena.clica(cena.em(QStringLiteral("somDaCentral"), QStringLiteral("linhaDaSaida")));
        QVERIFY(cena.naPagina("vistaDasSaidas"));
        cena.clica(cena.em(QStringLiteral("paginaDeSom"), QStringLiteral("volta")));
        QVERIFY(cena.naPagina("paginaInicial"));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("control"));
    }

    // O realce da Central é a cor de destaque do Plasma, e muda junto com ela; sobre um
    // destaque claro, o desenho fica escuro (mod: AccentInk, 2921).
    void oRealceDaCentralEACorDeDestaque()
    {
        Cena cena;
        cena.abre();
        QQuickItem *icone = cena.em(QStringLiteral("blocoDeWifi"), QStringLiteral("icone"));
        const auto daCor = [&](const QColor &cor) {
            const QImage imagem = cena.imagem();
            const QRect area = Cena::lugar(icone);
            int n = 0;
            for (int y = area.top(); y <= area.bottom(); ++y)
                for (int x = area.left(); x <= area.right(); ++x) {
                    const QColor p = imagem.pixelColor(x, y);
                    n += qAbs(p.red() - cor.red()) < 20 && qAbs(p.green() - cor.green()) < 20 && qAbs(p.blue() - cor.blue()) < 20;
                }
            return n;
        };
        cena.modelo.look()->setSystemColors(QColor(230, 40, 40), true);
        QVERIFY(daCor(QColor(230, 40, 40)) > 200);
        QCOMPARE(Cena::azuis(cena.imagem(), Cena::lugar(icone)), 0);
        // Um amarelo claro: o sinal do Wi-Fi no meio do ícone fica escuro.
        cena.modelo.look()->setSystemColors(QColor(250, 210, 60), true);
        cena.salva(cena.imagem(), "destaque-claro");
        QVERIFY(daCor(QColor(250, 210, 60)) > 200);
        const QImage imagem = cena.imagem();
        const QRect meio(Cena::lugar(icone).center() - QPoint(7, 7), QSize(14, 14));
        int escuros = 0;
        for (int y = meio.top(); y <= meio.bottom(); ++y)
            for (int x = meio.left(); x <= meio.right(); ++x)
                escuros += qRed(imagem.pixel(x, y)) < 100;
        QVERIFY2(escuros > 5, qPrintable(QString::number(escuros)));
    }

    // Fechada e aberta de novo, a Central volta à página inicial.
    void aCentralReabreNaPaginaInicial()
    {
        Cena cena;
        cena.abre();
        cena.clica(QStringLiteral("blocoDeBluetooth"));
        cena.modelo.closePanel();
        cena.anda();
        cena.abre();
        QVERIFY(cena.naPagina("paginaInicial"));
    }
};

ILHA_TEST_MAIN(TesteCentralImagem)
#include "teste_central_imagem.moc"
