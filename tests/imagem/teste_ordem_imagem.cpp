// A ordem dos itens desenhada fora da tela: os itens da pílula na ordem guardada, a linha
// separadora (mod: 105315 e 108981: vaga de 2, traço de 1, meia altura da pílula, o texto a
// 30%), o relógio mantido no meio (mod: 106254) e Ctrl + arrastar um item na ilha.
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QFile>
#include <QQuickItem>
#include <QQuickView>
#include <QTemporaryDir>

struct Cena {
    QTemporaryDir pasta;
    SettingsStore opcoes{pasta.filePath(QStringLiteral("ilharc")), padroesDoMod()};
    IslandModel modelo;
    QQuickView ilha;

    Cena()
    {
        bindOptions(opcoes, modelo);
        modelo.sound()->setState(SoundState{true, 0.5});
        opcao("islandMediaAlways", 1);
        modelo.setNow(QTime(20, 1));
        loadIslandSurface(ilha, &modelo, QSize(800, 700));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
    }
    void opcao(const char *chave, const QVariant &valor) { opcoes.setValue(QLatin1String(chave), valor); }
    // A ordem como o mod a grava: com todos os grupos, estes primeiro.
    void ordem(const QString &inicio)
    {
        QString texto = inicio;
        for (QChar c : PillOrder::encode(PillOrder::decode(QString())))
            if (!inicio.contains(c))
                texto += c;
        opcao("islandOrder", texto);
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
    QQuickItem *item(const QString &nome) const { return procura(ilha.rootObject(), nome); }
    QRect area(const QString &nome) const
    {
        QQuickItem *i = item(nome);
        return i ? i->mapRectToScene(QRectF(0, 0, i->width(), i->height())).toRect() : QRect();
    }
    // Os itens da pílula da esquerda para a direita.
    QStringList daEsquerdaParaADireita()
    {
        desenha();
        QList<std::pair<int, QString>> lista;
        for (const char *nome : {"centralDeControle", "volume", "hora", "midia", "linhaSeparadora", "seta"})
            if (item(QLatin1String(nome)))
                lista.append({area(QLatin1String(nome)).center().x(), QLatin1String(nome)});
        std::sort(lista.begin(), lista.end());
        QStringList nomes;
        for (const auto &[x, nome] : lista)
            nomes << nome;
        return nomes;
    }
    int larguraDaPilula() const { return ilha.rootObject()->property("pilulaAberta").toRectF().toRect().width(); }
    void desenha()
    {
        QCoreApplication::processEvents();
        (void)ilha.grabWindow();
    }
    // Segura o botão sobre um item, com ou sem Ctrl, e arrasta até `ate` (na janela).
    void arrasta(const QString &nome, QPoint ate, Qt::KeyboardModifiers teclas)
    {
        desenha();
        const QPoint de = area(nome).center();
        QTest::mousePress(&ilha, Qt::LeftButton, teclas, de);
        for (int passo = 1; passo <= 8; ++passo)
            QTest::mouseEvent(QTest::MouseMove, &ilha, Qt::NoButton, teclas, de + (ate - de) * passo / 8);
        QTest::mouseRelease(&ilha, Qt::LeftButton, teclas, ate);
        desenha();
    }
};

class TesteOrdemImagem : public QObject {
    Q_OBJECT

private slots:
    void osItensSeguemAOrdemGuardada()
    {
        Cena cena;
        QCOMPARE(cena.daEsquerdaParaADireita(), (QStringList{"volume", "hora", "midia", "seta"}));
        cena.ordem(QStringLiteral("753"));
        QCOMPARE(cena.daEsquerdaParaADireita(), (QStringList{"midia", "hora", "volume", "seta"}));
    }

    void aLinhaSeparadoraTemUmPixelEMeiaAlturaEntreDoisItens()
    {
        Cena cena;
        const int sem = cena.larguraDaPilula();
        cena.ordem(QStringLiteral("7-53"));
        QCOMPARE(cena.daEsquerdaParaADireita(), (QStringList{"midia", "linhaSeparadora", "hora", "volume", "seta"}));
        // A vaga de 2 e o espaço entre itens (6) a mais.
        QCOMPARE(cena.larguraDaPilula(), sem + 2 + 6);
        const QRect linha = cena.area(QStringLiteral("linhaSeparadora"));
        QCOMPARE(linha.width(), 1);
        QCOMPARE(linha.height(), 16); // 2 × round(30 × 0,25)
        QVERIFY(qAbs(linha.center().y() - cena.area(QStringLiteral("hora")).center().y()) <= 1);
        // O texto (branco) a 30% sobre o preto.
        const QImage imagem = cena.ilha.grabWindow();
        const int cinza = qRed(imagem.pixel(linha.center()));
        QVERIFY2(qAbs(cinza - 77) <= 3, qPrintable(QString::number(cinza)));
        // Sem um dos vizinhos à mostra, a linha sai.
        cena.opcao("islandMedia", 0);
        QCOMPARE(cena.daEsquerdaParaADireita(), (QStringList{"hora", "volume", "seta"}));
    }

    // Onde os dois lados, contando a seta, ficam mais parecidos; os outros na sua ordem.
    void oRelogioNoMeioFicaEntreOsOutrosItens()
    {
        Cena cena;
        cena.ordem(QStringLiteral("573"));
        QCOMPARE(cena.daEsquerdaParaADireita(), (QStringList{"hora", "midia", "volume", "seta"}));
        cena.opcao("islandClockCenter", 1);
        QCOMPARE(cena.daEsquerdaParaADireita(), (QStringList{"midia", "hora", "volume", "seta"}));
        cena.ordem(QStringLiteral("375"));
        QCOMPARE(cena.daEsquerdaParaADireita(), (QStringList{"volume", "hora", "midia", "seta"}));
        // Com a Central também: três de 32 e a seta; o relógio fica depois do segundo, porque
        // a seta conta no lado direito.
        cena.opcao("islandNetwork", 1);
        cena.modelo.controlCenter()->setNetwork(NetworkState());
        cena.ordem(QStringLiteral("2375"));
        QCOMPARE(cena.daEsquerdaParaADireita(),
                 (QStringList{"centralDeControle", "volume", "hora", "midia", "seta"}));
    }

    // Com "Mover a pílula arrastando", Ctrl + arrastar continua sendo o do item; sem Ctrl, a
    // pílula anda.
    void comAPilulaArrastavelCtrlAindaArrastaOItem()
    {
        Cena cena;
        cena.opcao("islandFreeDrag", 1);
        const QPoint fim = cena.area(QStringLiteral("seta")).center() - QPoint(8, 0);
        cena.arrasta(QStringLiteral("volume"), fim, Qt::ControlModifier);
        QCOMPARE(cena.daEsquerdaParaADireita(), (QStringList{"hora", "midia", "volume", "seta"}));
        QCOMPARE(cena.opcoes.value(QStringLiteral("placeY")).toInt(), 0);
        cena.arrasta(QStringLiteral("hora"), cena.area(QStringLiteral("hora")).center() + QPoint(0, 300),
                     Qt::NoModifier);
        QVERIFY(cena.opcoes.value(QStringLiteral("placeY")).toInt() > 0);
    }

    // Solto além da ponta de um entalhe: vai para o entalhe vizinho daquele lado, no fim
    // dele (pela esquerda) ou no começo (pela direita).
    void soltoAlemDaPontaVaiParaOEntalheVizinho()
    {
        Cena cena;
        cena.opcao("islandPillNotches", 3);
        QQuickView direita;
        loadIslandSurface(direita, &cena.modelo, QSize(800, 700), cena.modelo.notch(2));
        QObject *pilula = Cena::procura(direita.rootObject(), QStringLiteral("pilula"));
        QVERIFY(pilula);
        QCOMPARE(cena.modelo.notch(2)->items(), QStringList{"volume"});
        QMetaObject::invokeMethod(pilula, "itemArrastado", Q_ARG(QString, QStringLiteral("volume")),
                                  Q_ARG(QString, QString()), Q_ARG(int, -1));
        QCOMPARE(cena.modelo.notch(1)->items(), (QStringList{"clock", "media", "volume"}));
        QVERIFY(cena.modelo.notch(2)->empty());
        // Do meio para a direita: no começo do da direita, que estava vazio.
        QQuickView meio;
        loadIslandSurface(meio, &cena.modelo, QSize(800, 700), cena.modelo.notch(1));
        QMetaObject::invokeMethod(Cena::procura(meio.rootObject(), QStringLiteral("pilula")), "itemArrastado",
                                  Q_ARG(QString, QStringLiteral("clock")), Q_ARG(QString, QString()), Q_ARG(int, 1));
        QCOMPARE(cena.modelo.notch(2)->items(), QStringList{"clock"});
        QCOMPARE(cena.modelo.notch(1)->items(), (QStringList{"media", "volume"}));
    }

    void ctrlEArrastarLevaOItemParaOutroLugar()
    {
        Cena cena;
        // Sem Ctrl, nada muda.
        const QPoint fim = cena.area(QStringLiteral("seta")).center() - QPoint(8, 0);
        cena.arrasta(QStringLiteral("volume"), fim, Qt::NoModifier);
        QCOMPARE(cena.daEsquerdaParaADireita(), (QStringList{"volume", "hora", "midia", "seta"}));
        // Com Ctrl: depois da mídia, e a ordem fica gravada.
        cena.arrasta(QStringLiteral("volume"), fim, Qt::ControlModifier);
        QCOMPARE(cena.daEsquerdaParaADireita(), (QStringList{"hora", "midia", "volume", "seta"}));
        QVERIFY(cena.opcoes.value(QStringLiteral("islandOrder")).toString().contains(QStringLiteral("73")));
        // Desligada a opção, Ctrl + arrastar não faz nada.
        cena.opcao("islandOrderDrag", 0);
        cena.arrasta(QStringLiteral("midia"), cena.area(QStringLiteral("hora")).topLeft(), Qt::ControlModifier);
        QCOMPARE(cena.daEsquerdaParaADireita(), (QStringList{"hora", "midia", "volume", "seta"}));
    }

    // No Wayland, uma superfície sem foco de teclado recebe o clique sem o Ctrl; o estado das
    // teclas vem do compositor (KModifierKeyInfo) para `heldModifiers`.
    void oCtrlSeguroNoCompositorTambemArrastaOItem()
    {
        Cena cena;
        cena.opcao("islandFreeDrag", 1);
        cena.modelo.setProperty("heldModifiers", int(Qt::ControlModifier));
        const QPoint fim = cena.area(QStringLiteral("seta")).center() - QPoint(8, 0);
        cena.arrasta(QStringLiteral("volume"), fim, Qt::NoModifier);
        QCOMPARE(cena.daEsquerdaParaADireita(), (QStringList{"hora", "midia", "volume", "seta"}));
        // E a pílula não anda junto.
        QCOMPARE(cena.opcoes.value(QStringLiteral("placeY")).toInt(), 0);
        // Solto o Ctrl, o mesmo gesto move a pílula.
        cena.modelo.setProperty("heldModifiers", int(Qt::NoModifier));
        cena.arrasta(QStringLiteral("hora"), cena.area(QStringLiteral("hora")).center() + QPoint(0, 300),
                     Qt::NoModifier);
        QVERIFY(cena.opcoes.value(QStringLiteral("placeY")).toInt() > 0);
    }
};

ILHA_TEST_MAIN(TesteOrdemImagem)
#include "teste_ordem_imagem.moc"
