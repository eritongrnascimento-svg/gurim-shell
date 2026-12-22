// Gurim OS: a barra do layout Gurim 11 desenhada fora da tela. A barra fina (ícones de 32 px) de ponta a
// ponta; o botão G, a busca e o estado que pedem a grade, a busca e a central; os itens da barra
// escolhidos pelo usuário (os monitores de desempenho e os widgets da ilha); e os painéis da busca, da
// central e dos itens na superfície de cima. Com ILHA_SALVAR_IMAGEM=<pasta>, grava a prévia sobre o
// papel de parede de ILHA_FUNDO (sem ele, um fundo verde liso).
// Os apps, a rede, o som e a mídia são de mentira: nada é aberto nem mudado no sistema.
#include "apoio/fake_window_blur.h"
#include "apoio/teste.h"
#include "desenho/dock_view.h"
#include "modelo/dock_model.h"
#include "modelo/island_model.h"

#include <cmath>

#include <QImage>
#include <QPainter>
#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>
#include <QWheelEvent>

struct CenaDaBarra {
    IslandModel ilha;
    DockModel dock;
    FakeWindowBlur desfoque;
    QQuickView janela;
    QStringList abertos;
    static constexpr QSize kTela = QSize(1920, 1080);

    CenaDaBarra()
    {
        // O visual do Gurim, com o destaque verde-limão.
        LookOptions visual;
        visual.gurim = true;
        ilha.look()->setOptions(visual);
        // ILHA_TEMA=claro: a prévia no tema claro (sem ela, o escuro).
        ilha.look()->setSystemColors(QColor(0xA3, 0xD1, 0x3C), qEnvironmentVariable("ILHA_TEMA") != QLatin1String("claro"));
        // O estado de mentira: Wi-Fi conectado, fone no Bluetooth, som em 64%, brilho em 80%.
        NetworkState rede;
        rede.wifiAvailable = rede.wifiEnabled = true;
        WifiNetwork casa;
        casa.ssid = QStringLiteral("Casa 5G");
        casa.connected = true;
        rede.networks = {casa};
        ilha.controlCenter()->setNetwork(rede);
        BluetoothState bluetooth;
        bluetooth.available = bluetooth.powered = true;
        BluetoothDevice fone;
        fone.address = QStringLiteral("00:11");
        fone.name = QStringLiteral("Fone");
        fone.connected = true;
        bluetooth.devices = {fone};
        ilha.controlCenter()->setBluetooth(bluetooth);
        SwitchState naoIncomodar;
        naoIncomodar.available = true;
        ilha.controlCenter()->setDoNotDisturb(naoIncomodar);
        PowerState energia;
        energia.profiles = {QStringLiteral("power-saver"), QStringLiteral("balanced"), QStringLiteral("performance")};
        energia.profile = QStringLiteral("performance");
        ilha.controlCenter()->setPower(energia);
        BrightnessState brilho;
        brilho.available = true;
        BrightnessDisplay tela;
        tela.label = QStringLiteral("Tela");
        tela.brightness = 80;
        tela.maximum = 100;
        brilho.displays = {tela};
        ilha.controlCenter()->setBrightness(brilho);
        SoundState som;
        som.available = true;
        som.volume = 0.64;
        ilha.sound()->setState(som);
        UsageDetails uso;
        uso.cpu = 12;
        uso.ram = 41;
        ilha.usage()->setDetails(uso);

        QList<LauncherApp> lista;
        QStringList fixados;
        const QList<std::pair<QString, QString>> apps = {
            {QStringLiteral("Arquivos"), QStringLiteral("system-file-manager")},
            {QStringLiteral("Firefox"), QStringLiteral("firefox")},
            {QStringLiteral("Gurim Store"), QStringLiteral("lume-store")},
            {QStringLiteral("Gurim Player"), QStringLiteral("multimedia-player")},
            {QStringLiteral("Gurim Update"), QStringLiteral("system-software-update")},
            {QStringLiteral("Terminal"), QStringLiteral("utilities-terminal")},
            {QStringLiteral("Configurações"), QStringLiteral("preferences-system")}};
        for (int i = 0; i < apps.size(); ++i) {
            LauncherApp a;
            a.id = QStringLiteral("app%1.desktop").arg(i);
            a.name = apps[i].first;
            a.icon = apps[i].second;
            a.desktopPath = QStringLiteral("/apps/") + a.id;
            lista << a;
            fixados << a.id;
        }
        dock.setApps(lista);
        dock.setPinnedText(fixados.join(QLatin1Char('\n')));
        DockLook look;
        look.iconSize = 32;
        look.bottomGap = 6;
        look.glassStyle = 1;
        look.bar = true;
        dock.setLook(look);
        dock.setLauncher(true);
        dock.setBarItemsText(QStringLiteral("cpu,rede,som,bateria,relogio"));
        dock.setBlurAvailable(true);
        dock.setOn(true);
        dock.setStarter([this](const LauncherApp &a) {
            abertos << a.id;
            return true;
        });
        loadDockSurface(janela, &dock, ilha.look(), kTela, nullptr, &desfoque, &ilha, nullptr);
        janela.show();
        (void)QTest::qWaitForWindowExposed(&janela);
    }
    QQuickItem *raiz() const { return janela.rootObject(); }
    static QQuickItem *procura(QQuickItem *em, const QString &nome)
    {
        if (em->objectName() == nome)
            return em;
        for (QQuickItem *filho : em->childItems())
            if (QQuickItem *achado = procura(filho, nome))
                return achado;
        return nullptr;
    }
    QQuickItem *item(const QString &nome) const { return procura(raiz(), nome); }
    static QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
    QRect naCena(const QString &nome) const
    {
        QQuickItem *i = item(nome);
        return i->mapRectToScene(QRectF(0, 0, i->width(), i->height())).toRect();
    }
    // Onde a superfície fica na tela: centrada, encostada embaixo.
    QPoint origem() const { return QPoint((kTela.width() - janela.width()) / 2, kTela.height() - janela.height()); }
};

// O papel de parede, ou um verde liso.
static QImage fundo()
{
    QImage imagem(qEnvironmentVariable("ILHA_FUNDO"));
    if (imagem.isNull()) {
        imagem = QImage(CenaDaBarra::kTela, QImage::Format_ARGB32_Premultiplied);
        imagem.fill(QColor(0x2E, 0x4A, 0x22));
        return imagem;
    }
    return imagem.scaled(CenaDaBarra::kTela, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation)
        .convertToFormat(QImage::Format_ARGB32_Premultiplied);
}

// O brilho (0 a 1) de uma faixa do papel de parede, como o PlasmaWallpaper mede: a média do luma.
static double brilhoDaFaixa(const QImage &imagem, int y0, int y1)
{
    double soma = 0;
    int n = 0;
    for (int y = std::max(0, y0); y < std::min(imagem.height(), y1); y += 4)
        for (int x = 0; x < imagem.width(); x += 8) {
            const QColor c = imagem.pixelColor(x, y);
            soma += 0.299 * c.redF() + 0.587 * c.greenF() + 0.114 * c.blueF();
            ++n;
        }
    return n ? soma / n : -1;
}

// A cor média de um pedaço da imagem.
static QColor corMedia(const QImage &imagem)
{
    double r = 0, g = 0, b = 0;
    int n = 0;
    for (int y = 0; y < imagem.height(); y += 2)
        for (int x = 0; x < imagem.width(); x += 4) {
            const QColor c = imagem.pixelColor(x, y);
            r += c.redF(), g += c.greenF(), b += c.blueF();
            ++n;
        }
    return n ? QColor::fromRgbF(r / n, g / n, b / n) : QColor();
}

// A razão de contraste do WCAG entre duas cores (luminância relativa, com o sRGB linearizado).
static double contrasteWcag(const QColor &a, const QColor &b)
{
    auto relativa = [](const QColor &c) {
        auto lin = [](double v) { return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
        return 0.2126 * lin(c.redF()) + 0.7152 * lin(c.greenF()) + 0.0722 * lin(c.blueF());
    };
    const double x = relativa(a), y = relativa(b);
    return (std::max(x, y) + 0.05) / (std::min(x, y) + 0.05);
}

// O desfoque do KWin, imitado: o pedaço do fundo reduzido e ampliado de novo.
static void desfoca(QImage &imagem, const QRect &onde)
{
    const QRect r = onde.intersected(imagem.rect());
    if (r.isEmpty())
        return;
    const QImage pedaco = imagem.copy(r).scaled(std::max(1, r.width() / 14), std::max(1, r.height() / 14), Qt::IgnoreAspectRatio,
                                                Qt::SmoothTransformation)
                              .scaled(r.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    QPainter p(&imagem);
    p.drawImage(r.topLeft(), pedaco);
}

class TesteBarraGurim11Imagem : public QObject {
    Q_OBJECT

private slots:
    void aBarraEFinaEVaiDePontaAPonta()
    {
        CenaDaBarra c;
        const QRect barra = c.naCena(QStringLiteral("prateleiraDaDock"));
        // 32 px de ícone e 5 de respiro em cima e embaixo.
        QCOMPARE(barra.height(), 42);
        QVERIFY2(barra.width() > CenaDaBarra::kTela.width() - 80, qPrintable(QString::number(barra.width())));
        // O G e a busca à esquerda, o estado à direita, os apps no meio.
        const QRect g = c.naCena(QStringLiteral("botaoGDaBarra"));
        const QRect busca = c.naCena(QStringLiteral("buscaDaBarra"));
        const QRect estado = c.naCena(QStringLiteral("estadoDaBarra"));
        QVERIFY(g.left() - barra.left() < 12);
        QVERIFY(busca.left() > g.right());
        QVERIFY(barra.right() - estado.right() < 24);
        const QRect primeiro = c.naCena(QStringLiteral("appDaDock:app0.desktop"));
        QVERIFY(primeiro.left() > busca.right());
        QVERIFY(primeiro.right() < estado.left());
    }

    void oGABuscaEOEstadoPedemAGradeABuscaEACentral()
    {
        CenaDaBarra c;
        QSignalSpy pedidos(c.raiz(), SIGNAL(pedidosChanged()));
        // Gurim OS: o G abre o menu de energia (que tem "Todos os apps"); o clique direito, a grade.
        QTest::mouseClick(&c.janela, Qt::LeftButton, {}, CenaDaBarra::meio(c.item(QStringLiteral("botaoGDaBarra"))));
        QCOMPARE(c.raiz()->property("menuPedido").toString(), QStringLiteral("energia"));
        QTest::mouseClick(&c.janela, Qt::RightButton, {}, CenaDaBarra::meio(c.item(QStringLiteral("botaoGDaBarra"))));
        QCOMPARE(c.raiz()->property("menuPedido").toString(), QStringLiteral("launcher"));
        QTest::mouseClick(&c.janela, Qt::LeftButton, {}, CenaDaBarra::meio(c.item(QStringLiteral("buscaDaBarra"))));
        QCOMPARE(c.raiz()->property("menuPedido").toString(), QStringLiteral("busca"));
        // A busca se apoia na ponta esquerda da barra (onde começa o G).
        QCOMPARE(qRound(c.raiz()->property("centroDoMenu").toDouble()), c.naCena(QStringLiteral("botaoGDaBarra")).left());
        QTest::mouseClick(&c.janela, Qt::LeftButton, {}, CenaDaBarra::meio(c.item(QStringLiteral("estadoDaBarra"))));
        QCOMPARE(c.raiz()->property("menuPedido").toString(), QStringLiteral("central"));
        QTest::mouseClick(&c.janela, Qt::RightButton, {}, CenaDaBarra::meio(c.item(QStringLiteral("estadoDaBarra"))));
        QCOMPARE(c.raiz()->property("menuPedido").toString(), QStringLiteral("itensDaBarra"));
        QCOMPARE(pedidos.count(), 5);
    }

    void osItensDaBarraSaoOsEscolhidos()
    {
        CenaDaBarra c;
        QVERIFY(c.item(QStringLiteral("cpuDaBarra"))->isVisible());
        QVERIFY(!c.item(QStringLiteral("ramDaBarra"))->isVisible());
        QVERIFY(c.item(QStringLiteral("somDaBarra"))->isVisible());
        // Sem bateria no PC, o item escolhido não aparece.
        QVERIFY(!c.item(QStringLiteral("bateriaDaBarra"))->isVisible());
        c.dock.setBarItemsText(QStringLiteral("relogio,ram,desconhecido"));
        QCOMPARE(c.dock.barItems(), (QStringList{QStringLiteral("ram"), QStringLiteral("relogio")}));
        QVERIFY(!c.item(QStringLiteral("cpuDaBarra"))->isVisible());
        QVERIFY(c.item(QStringLiteral("ramDaBarra"))->isVisible());
        QVERIFY(!c.item(QStringLiteral("somDaBarra"))->isVisible());
        // Ligar e desligar pede o texto novo, na ordem da barra.
        QSignalSpy pedido(&c.dock, &DockModel::barItemsRequested);
        c.dock.toggleBarItem(QStringLiteral("cpu"));
        c.dock.toggleBarItem(QStringLiteral("ram"));
        c.dock.toggleBarItem(QStringLiteral("nada"));
        QCOMPARE(pedido.count(), 2);
        QCOMPARE(pedido.at(0).at(0).toString(), QStringLiteral("cpu,ram,relogio"));
        QCOMPARE(pedido.at(1).at(0).toString(), QStringLiteral("relogio"));
    }

    void osMonitoresSoSaoMedidosQuandoABarraOsMostra()
    {
        UsageModel uso;
        QVERIFY(!uso.wantsUsage());
        uso.setForBar(true, false, false);
        QVERIFY(uso.wantsUsage());
        QVERIFY(!uso.wantsGpu());
        QVERIFY(!uso.wantsNet());
        uso.setForBar(false, true, true);
        QVERIFY(uso.wantsGpu());
        QVERIFY(uso.wantsNet());
        QCOMPARE(uso.cpuText(), QStringLiteral("–"));
    }

    // Os painéis da busca, da central e dos itens, na superfície de cima, e a prévia sobre o papel de parede.
    void osPaineisEAPrevia()
    {
        CenaDaBarra c;
        c.dock.setBarItemsText(QStringLiteral("cpu,ram,rede,som,relogio"));
        // O texto que acompanha o papel de parede: as faixas de cima e de baixo, medidas como no Plasma.
        {
            const QImage f = fundo();
            c.ilha.look()->setWallpaperBands(brilhoDaFaixa(f, 0, 48), brilhoDaFaixa(f, f.height() - 64, f.height()));
        }
        QCoreApplication::processEvents();
        QQuickView sobre;
        sobre.resize(CenaDaBarra::kTela);
        loadDockOverlay(sobre, &c.dock, c.ilha.look(), nullptr, &c.desfoque, nullptr, &c.ilha);
        QCOMPARE(sobre.status(), QQuickView::Ready);
        sobre.show();
        QVERIFY(QTest::qWaitForWindowExposed(&sobre));
        QQuickItem *raiz = sobre.rootObject();
        const QPoint origem = c.origem();
        const QRectF area = c.raiz()->property("areaDaDock").toRectF();
        const double chao = CenaDaBarra::kTela.height() - (c.janela.height() - area.y()) - 8;

        auto abre = [&](const QString &qual, const QString &onde, bool direito) {
            QTest::mouseClick(&c.janela, direito ? Qt::RightButton : Qt::LeftButton, {}, CenaDaBarra::meio(c.item(onde)));
            raiz->setProperty("ancora", origem.x() + c.raiz()->property("centroDoMenu").toDouble());
            raiz->setProperty("chao", chao);
            raiz->setProperty("menuDe", qual);
            QCoreApplication::processEvents();
            QTest::qWait(300); // a animação de abrir (220 ms)
            QCOMPARE(raiz->property("progressoDaBarra").toDouble(), 1.0);
        };
        auto painel = [&](const QString &nome) {
            QQuickItem *p = CenaDaBarra::procura(raiz, nome);
            return p ? p->mapRectToScene(QRectF(0, 0, p->width(), p->height())).toRect() : QRect();
        };
        const QString pasta = qEnvironmentVariable("ILHA_SALVAR_IMAGEM");
        auto foto = [&](const QString &arquivo, const QString &nomeDoPainel) {
            // As fotos antes das medidas: desenhar acerta o tamanho dos painéis.
            const QImage daBarra = c.janela.grabWindow();
            const QImage deCima = nomeDoPainel.isEmpty() ? QImage() : sobre.grabWindow();
            QImage tela = fundo();
            const QRect barra = c.naCena(QStringLiteral("prateleiraDaDock")).translated(origem);
            desfoca(tela, barra);
            const QRect p = painel(nomeDoPainel);
            if (!nomeDoPainel.isEmpty())
                desfoca(tela, p);
            QPainter pintor(&tela);
            pintor.drawImage(origem, daBarra);
            if (!nomeDoPainel.isEmpty())
                pintor.drawImage(QPoint(0, 0), deCima);
            pintor.end();
            if (!pasta.isEmpty())
                tela.save(pasta + QLatin1Char('/') + arquivo);
            return tela;
        };

        // A central: os quatro cartões e os dois deslizantes, apoiada na ponta direita da barra.
        abre(QStringLiteral("central"), QStringLiteral("estadoDaBarra"), false);
        const QRect central = painel(QStringLiteral("centralDaBarra"));
        QVERIFY(!central.isEmpty());
        QVERIFY(central.right() > CenaDaBarra::kTela.width() - 60);
        QVERIFY(central.bottom() < origem.y() + c.naCena(QStringLiteral("prateleiraDaDock")).top());
        QVERIFY(CenaDaBarra::procura(raiz, QStringLiteral("deslizeDaCentral:brilho")));
        foto(QStringLiteral("gurim11-central.png"), QStringLiteral("centralDaBarra"));
        // O Wi-Fi da central desliga pelo modelo (o pedido vai ao sistema, aqui a lugar nenhum).
        QSignalSpy wifi(c.ilha.controlCenter(), SIGNAL(wifiEnabledRequested(bool)));
        QTest::mouseClick(&sobre, Qt::LeftButton, {}, CenaDaBarra::meio(CenaDaBarra::procura(raiz, QStringLiteral("cartaoDaCentral:wifi"))));
        QCOMPARE(wifi.count(), 1);
        // No PC, o modelo avisa mudanças o tempo todo (rede, som): o clique não pode se perder no meio,
        // com o cartão refeito entre o apertar e o soltar.
        {
            QQuickItem *cartao = CenaDaBarra::procura(raiz, QStringLiteral("cartaoDaCentral:wifi"));
            const QPoint meio = CenaDaBarra::meio(cartao);
            QTest::mousePress(&sobre, Qt::LeftButton, {}, meio);
            QMetaObject::invokeMethod(c.ilha.controlCenter(), "changed");
            QMetaObject::invokeMethod(c.ilha.sound(), "changed");
            QCoreApplication::processEvents();
            QCOMPARE(CenaDaBarra::procura(raiz, QStringLiteral("cartaoDaCentral:wifi")), cartao);
            QTest::mouseRelease(&sobre, Qt::LeftButton, {}, meio);
            QCOMPARE(wifi.count(), 2);
            QQuickItem *som = CenaDaBarra::procura(raiz, QStringLiteral("deslizeDaCentral:som"));
            QMetaObject::invokeMethod(c.ilha.sound(), "changed");
            QCoreApplication::processEvents();
            QCOMPARE(CenaDaBarra::procura(raiz, QStringLiteral("deslizeDaCentral:som")), som);
            // A roda do mouse sobre o som muda o volume.
            QSignalSpy volume(c.ilha.sound(), SIGNAL(volumeRequested(double)));
            const QPointF meioDoSom = som->mapToScene(QPointF(som->width() / 2, som->height() / 2));
            QWheelEvent roda(meioDoSom, sobre.mapToGlobal(meioDoSom.toPoint()), QPoint(), QPoint(0, -120), Qt::NoButton,
                             Qt::NoModifier, Qt::NoScrollPhase, false);
            QCoreApplication::sendEvent(&sobre, &roda);
            QCOMPARE(volume.count(), 1);
        }

        // A busca: os apps achados e, por último, a web.
        raiz->setProperty("menuDe", QString());
        abre(QStringLiteral("busca"), QStringLiteral("buscaDaBarra"), false);
        const QRect busca = painel(QStringLiteral("painelDaBusca"));
        QVERIFY(busca.left() < 40);
        QQuickItem *campo = CenaDaBarra::procura(raiz, QStringLiteral("campoDaBuscaDaBarra"));
        campo->setProperty("text", QStringLiteral("gurim"));
        QCoreApplication::processEvents();
        QVERIFY(CenaDaBarra::procura(raiz, QStringLiteral("achadoDaBusca:app2.desktop")));
        QVERIFY(CenaDaBarra::procura(raiz, QStringLiteral("buscaNaWeb"))->isVisible());
        // O Enter abre o primeiro achado.
        QTest::keyClick(&sobre, Qt::Key_Return);
        QCOMPARE(c.abertos, QStringList{QStringLiteral("app2.desktop")});
        raiz->setProperty("menuDe", QString());
        abre(QStringLiteral("busca"), QStringLiteral("buscaDaBarra"), false);
        CenaDaBarra::procura(raiz, QStringLiteral("campoDaBuscaDaBarra"))->setProperty("text", QStringLiteral("gurim"));
        QCoreApplication::processEvents();
        foto(QStringLiteral("gurim11-busca.png"), QStringLiteral("painelDaBusca"));

        // Os itens da barra.
        raiz->setProperty("menuDe", QString());
        abre(QStringLiteral("itensDaBarra"), QStringLiteral("estadoDaBarra"), true);
        QVERIFY(!painel(QStringLiteral("itensDaBarra")).isEmpty());
        QSignalSpy pedido(&c.dock, &DockModel::barItemsRequested);
        QTest::mouseClick(&sobre, Qt::LeftButton, {}, CenaDaBarra::meio(CenaDaBarra::procura(raiz, QStringLiteral("itemDaBarra:vram"))));
        QCOMPARE(pedido.count(), 1);
        QCOMPARE(pedido.at(0).at(0).toString(), QStringLiteral("cpu,ram,vram,rede,som,relogio"));
        foto(QStringLiteral("gurim11-itens.png"), QStringLiteral("itensDaBarra"));

        // O menu do G: energia e o atalho para todos os apps.
        raiz->setProperty("menuDe", QString());
        abre(QStringLiteral("energia"), QStringLiteral("botaoGDaBarra"), false);
        QVERIFY(!painel(QStringLiteral("energiaDaBarra")).isEmpty());
        foto(QStringLiteral("gurim11-energia.png"), QStringLiteral("energiaDaBarra"));

        raiz->setProperty("menuDe", QString());
        QCoreApplication::processEvents();
        const QImage barraPronta = foto(QStringLiteral("gurim11-barra.png"), QString());
        // O relógio da barra se lê sobre o papel de parede: contraste de 3 ou mais (texto grande e
        // negrito) entre a tinta da barra e o que fica atrás dela.
        const QColor tinta = c.raiz()->property("tinta").value<QColor>();
        const QRect barra = c.naCena(QStringLiteral("prateleiraDaDock")).translated(c.origem());
        // O meio da barra, entre o G e os ícones (só o fundo, sem texto nem ícone por cima).
        const QRect g = c.naCena(QStringLiteral("botaoGDaBarra")).translated(c.origem());
        const QRect amostra(g.right() + 200, barra.top() + 4, 120, barra.height() - 8);
        const QColor atras = corMedia(barraPronta.copy(amostra));
        const double contraste = contrasteWcag(tinta, atras);
        QVERIFY2(contraste >= 3.0, qPrintable(QStringLiteral("contraste %1 (tinta %2, fundo %3)")
                                                 .arg(contraste).arg(tinta.name(), atras.name())));
    }
};

ILHA_TEST_MAIN(TesteBarraGurim11Imagem)
#include "teste_barra_gurim11_imagem.moc"
