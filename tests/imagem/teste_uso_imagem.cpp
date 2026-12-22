// O uso do processador, da memória e da rede desenhado fora da tela (mod: os itens, 105697 e 105802, o
// desenho, 109361 e 109403, a dica, 110742, o clique, 118534 e 118642, e o painel, UsagePanel, 50381-
// 50897): o espaço de cada um com o nome e o valor, a rede com o enviado sobre o recebido, o valor que
// conta até o novo, o painel com as abas, o título, os gráficos e os números, e o botão do monitor do
// sistema na aba da rede. Só o pedido do monitor: aqui ninguém o abre, e nada do sistema é lido.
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
    double agora = 50;

    Cena()
    {
        bindOptions(opcoes, modelo);
        opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        opcoes.setValue(QStringLiteral("islandVolume"), 0);
        opcoes.setValue(QStringLiteral("usageCpu"), 1);
        opcoes.setValue(QStringLiteral("usageRam"), 1);
        opcoes.setValue(QStringLiteral("islandNetSpeed"), 1);
        modelo.usage()->setClock([this] { return agora; });
        modelo.usage()->setAnimations(0, 100); // as contas do teste são a 100 %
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
    static void todos(QQuickItem *em, const QString &nome, QList<QQuickItem *> &achados)
    {
        if (!em)
            return;
        if (em->objectName() == nome)
            achados << em;
        for (QQuickItem *filho : em->childItems())
            todos(filho, nome, achados);
    }
    QQuickItem *naIlha(const QString &nome) const { return procura(ilha.rootObject(), nome); }
    QQuickItem *noPainel(const QString &nome) const { return procura(painel.rootObject(), nome); }
    static QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
    void avanca(double segundos)
    {
        agora += segundos;
        modelo.advanceTime(segundos);
        QMetaObject::invokeMethod(ilha.rootObject(), "avancar", Q_ARG(QVariant, segundos));
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, segundos));
    }
    void mede(int cpu, int ram)
    {
        static double quando = 1;
        UsageDetails u;
        u.cpu = cpu;
        u.ram = ram;
        u.cores = 4;
        u.threads = 8;
        u.history[0] = {float(cpu) / 2, float(cpu)};
        u.history[1] = {float(ram)};
        u.measuredAt = quando++;
        modelo.usage()->setDetails(u);
    }
    QStringList textos(QQuickItem *em, const QString &nome) const
    {
        QList<QQuickItem *> lista;
        todos(em, nome, lista);
        QStringList out;
        for (QQuickItem *i : lista)
            out << i->property("text").toString();
        return out;
    }
    void abreNa(const char *objeto)
    {
        QQuickItem *item = naIlha(QLatin1String(objeto));
        QVERIFY(item && item->isVisible());
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio(item));
        (void)QTest::qWaitForWindowExposed(&painel);
        avanca(5);
    }
};

class TesteUsoImagem : public QObject {
    Q_OBJECT
private slots:
    // Mod 105697-105722 e 105055-105074: um espaço para cada um ligado, o nome sobre o valor, da largura do mais
    // largo dos valores; nenhum item sem as opções.
    void umEspacoParaCadaUmLigadoComONomeSobreOValor()
    {
        Cena cena;
        QQuickItem *uso = cena.naIlha(QStringLiteral("uso"));
        QVERIFY(uso && uso->isVisible());
        cena.mede(23, 61);
        cena.avanca(1);
        QCOMPARE(cena.textos(uso, QStringLiteral("nomeDoUso")), (QStringList{QStringLiteral("CPU"), QStringLiteral("RAM")}));
        QCOMPARE(cena.textos(uso, QStringLiteral("valorDoUso")), (QStringList{QStringLiteral("23%"), QStringLiteral("61%")}));
        const double vaga = uso->property("larguraDaVaga").toDouble();
        const double escala = cena.modelo.look()->scale();
        QVERIFY(vaga >= qRound(34 * escala));
        QCOMPARE(uso->width(), 2 * vaga + cena.modelo.look()->itemSpacing());
        QVERIFY(cena.naIlha(QStringLiteral("uso-cpu")) && cena.naIlha(QStringLiteral("uso-ram")));
        QVERIFY(!cena.naIlha(QStringLiteral("uso-gpu")));
        // A memória de vídeo, sem a placa, é um traço.
        cena.opcoes.setValue(QStringLiteral("usageVram"), 1);
        cena.avanca(1);
        QCOMPARE(cena.textos(uso, QStringLiteral("valorDoUso")), (QStringList{QStringLiteral("23%"), QStringLiteral("61%"), QStringLiteral("–")}));
        // Sem as três, o item some.
        for (const char *opcao : {"usageCpu", "usageRam", "usageVram"})
            cena.opcoes.setValue(QLatin1String(opcao), 0);
        cena.avanca(1);
        QVERIFY(!uso->isVisible());
    }

    // Mod 101591-101609 e 109458-109463: o valor conta até o novo a cada quadro, e a pílula pede quadros enquanto conta.
    void oValorContaAteOValorNovoACadaQuadro()
    {
        Cena cena;
        cena.mede(20, 20);
        cena.avanca(1);
        cena.mede(60, 20);
        QQuickItem *uso = cena.naIlha(QStringLiteral("uso"));
        QCOMPARE(cena.textos(uso, QStringLiteral("valorDoUso")).value(0), QStringLiteral("20%"));
        cena.avanca(0.4);
        QCOMPARE(cena.textos(uso, QStringLiteral("valorDoUso")).value(0), QStringLiteral("40%"));
        cena.avanca(0.4);
        QCOMPARE(cena.textos(uso, QStringLiteral("valorDoUso")).value(0), QStringLiteral("60%"));
    }

    // Mod 105802-105811 e 110742: o enviado esmaecido sobre o recebido, a dica; a largura guarda o "↓ 888M".
    void aRedeMostraOEnviadoSobreORecebido()
    {
        Cena cena;
        QQuickItem *rede = cena.naIlha(QStringLiteral("velocidadeDaRede"));
        QVERIFY(rede && rede->isVisible());
        QCOMPARE(cena.textos(rede, QStringLiteral("enviadoDaRede")), QStringList{QStringLiteral("↑ –")});
        QCOMPARE(cena.textos(rede, QStringLiteral("recebidoDaRede")), QStringList{QStringLiteral("↓ –")});
        const double antes = rede->width();
        NetUsage dados;
        dados.upText = QStringLiteral("12K");
        dados.downText = QStringLiteral("3.4M");
        dados.up = {12000.0f};
        dados.down = {3400000.0f};
        cena.modelo.usage()->setNet(dados);
        cena.avanca(0.1);
        QCOMPARE(cena.textos(rede, QStringLiteral("enviadoDaRede")), QStringList{QStringLiteral("↑ 12K")});
        QCOMPARE(cena.textos(rede, QStringLiteral("recebidoDaRede")), QStringList{QStringLiteral("↓ 3.4M")});
        QCOMPARE(rede->width(), antes); // os números que mudam a cada segundo não mexem nos vizinhos
        QCOMPARE(rede->property("nome").toString(), QStringLiteral("Velocidade da rede (envio e recebimento)"));
        QVERIFY(rede->width() >= qRound(30 * cena.modelo.look()->scale()));
        cena.opcoes.setValue(QStringLiteral("islandNetSpeed"), 0);
        cena.avanca(0.1);
        QVERIFY(!rede->isVisible());
    }

    // Mod 118642-118657 e 50786-50897: o clique no item abre o painel na aba dele, com o título, o gráfico e os números;
    // as abas trocam; na rede, o botão do monitor do sistema só pede o monitor.
    void oPainelTemAsAbasOsGraficosEOsNumeros()
    {
        Cena cena;
        cena.mede(40, 75);
        cena.avanca(1);
        QSignalSpy monitor(cena.modelo.usage(), &UsageModel::systemMonitorRequested);
        QQuickItem *ram = cena.naIlha(QStringLiteral("uso-ram"));
        QVERIFY(ram);
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, Cena::meio(ram));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("usage"));
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        cena.avanca(5);
        QCOMPARE(cena.modelo.usage()->kind(), int(UsageModel::Ram));
        QVERIFY(cena.noPainel(QStringLiteral("painelDoUso")));
        QCOMPARE(cena.noPainel(QStringLiteral("tituloDoUso"))->property("text").toString(), QStringLiteral("Memória"));
        // A aba acesa é a segunda de quatro.
        QQuickItem *trilha = cena.noPainel(QStringLiteral("abasDoUso"));
        QQuickItem *acesa = cena.noPainel(QStringLiteral("abaAcesa"));
        QVERIFY(trilha && acesa);
        QCOMPARE(acesa->x(), trilha->width() / 4 + 2);
        QVERIFY(cena.noPainel(QStringLiteral("graficoDoUso:0")));
        QVERIFY(!cena.noPainel(QStringLiteral("graficoDoUso:1")));
        QVERIFY(cena.noPainel(QStringLiteral("retanguloDoUso:5")));
        QVERIFY(!cena.noPainel(QStringLiteral("retanguloDoUso:6")));
        QCOMPARE(cena.textos(cena.noPainel(QStringLiteral("painelDoUso")), QStringLiteral("valorDoRetangulo")).last(), QStringLiteral("75%"));
        QVERIFY(!cena.noPainel(QStringLiteral("botaoDoMonitor"))->isVisible());
        // A aba da CPU, pelo clique nela; depois a da rede.
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(cena.noPainel(QStringLiteral("abaDoUso:0"))));
        cena.avanca(1);
        QCOMPARE(cena.modelo.usage()->kind(), int(UsageModel::Cpu));
        QCOMPARE(cena.noPainel(QStringLiteral("tituloDoUso"))->property("text").toString(), QStringLiteral("Processador"));
        QCOMPARE(cena.textos(cena.noPainel(QStringLiteral("painelDoUso")), QStringLiteral("valorDoRetangulo")).value(2), QStringLiteral("4 / 8"));
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(cena.noPainel(QStringLiteral("abaDoUso:3"))));
        cena.avanca(1);
        QCOMPARE(cena.modelo.usage()->kind(), int(UsageModel::Net));
        QCOMPARE(cena.noPainel(QStringLiteral("graficoDoUso:1"))->objectName(), QStringLiteral("graficoDoUso:1"));
        QQuickItem *botao = cena.noPainel(QStringLiteral("botaoDoMonitor"));
        QVERIFY(botao->isVisible());
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(botao));
        QCOMPARE(monitor.size(), 1);
        // O painel do item da rede abre na aba dela.
        cena.modelo.closePanel();
        cena.avanca(1);
        cena.abreNa("velocidadeDaRede");
        QCOMPARE(cena.modelo.usage()->kind(), int(UsageModel::Net));
    }

    // Mod 50718-50784: o gráfico tem a linha da cor dele (azul no uso) sobre o fundo; a medida mais nova na borda direita.
    void oGraficoDesenhaALinhaAzul()
    {
        Cena cena;
        cena.mede(80, 30);
        cena.avanca(1);
        cena.abreNa("uso");
        QQuickItem *grafico = cena.noPainel(QStringLiteral("graficoDoUso:0"));
        QVERIFY(grafico);
        const QImage quadro = cena.painel.grabWindow().convertToFormat(QImage::Format_ARGB32);
        const QPoint origem = grafico->mapToScene(QPointF(0, 0)).toPoint();
        int azuis = 0;
        for (int y = 0; y < int(grafico->height()); ++y)
            for (int x = 0; x < int(grafico->width()); ++x) {
                const QColor cor = quadro.pixelColor(origem + QPoint(x, y));
                if (cor.blue() > cor.red() + 60 && cor.blue() > 150)
                    ++azuis;
            }
        QVERIFY2(azuis > 10, qPrintable(QString::number(azuis)));
    }
};

ILHA_TEST_MAIN(TesteUsoImagem)
#include "teste_uso_imagem.moc"
