// O botão de energia desenhado fora da tela (mod: PowerPanel, 49284-49686, e o item, 105694 e 110850):
// o ícone na pílula e a dica; o menu com as seis linhas, o traço antes de bloquear e sair, o que o
// sistema não faz esmaecido; a pergunta abrindo sob a linha (a mola de 0,36 s, as linhas de baixo
// dando lugar, o fade), o "Cancelar" e o botão da ação. Só o PEDIDO é conferido (runRequested): nenhum
// serviço, de verdade ou simulado, é chamado, e nada é suspenso, reiniciado, desligado nem encerrado.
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
    PowerModel *energia = modelo.power();
    QSignalSpy pedidos{energia, &PowerModel::runRequested};

    Cena()
    {
        bindOptions(opcoes, modelo);
        opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        opcoes.setValue(QStringLiteral("islandVolume"), 0);
        opcoes.setValue(QStringLiteral("islandPower"), 1);
        energia->setRunDelay(10);
        loadIslandSurface(ilha, &modelo, QSize(800, 600));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(1280, 800);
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
        QQuickItem *botao = naIlha(QStringLiteral("energia"));
        QVERIFY(botao && botao->isVisible());
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio(botao));
        QCOMPARE(modelo.openPanel(), QStringLiteral("power"));
        (void)QTest::qWaitForWindowExposed(&painel);
        avanca(5);
    }
    QQuickItem *linha(int acao) const { return noPainel(QStringLiteral("linhaDeEnergia:%1").arg(acao)); }
    void clicaNaLinha(int acao) { QTest::mouseClick(&painel, Qt::LeftButton, {}, meio(linha(acao))); }
    void avancaAte(double segundos)
    {
        for (double t = 0; t < segundos; t += 0.05)
            avanca(0.05);
        (void)painel.grabWindow(); // desenha: o que o Qt Quick arruma só se arruma ao desenhar
    }
};

class TesteBotaoDeEnergiaImagem : public QObject {
    Q_OBJECT
private slots:
    // Mod 105694-105695 e 110850: o ícone de desligar na pílula, com a dica "Botão de desligar"; só com a
    // opção ligada.
    void oItemEUmIconeComADica()
    {
        Cena cena;
        QQuickItem *item = cena.naIlha(QStringLiteral("energia"));
        QVERIFY(item && item->isVisible());
        QCOMPARE(item->property("nome").toString(), QString::fromUtf8("Botão de desligar"));
        QCOMPARE(item->width(), cena.naIlha(QStringLiteral("energia"))->property("width").toDouble());
        cena.opcoes.setValue(QStringLiteral("islandPower"), 0);
        QVERIFY(!item->isVisible());
    }

    // Mod 49515-49558 e 49283: 236 de largura no total (224 úteis, com a margem de 6), linhas de 36 e o
    // traço de 9 antes de bloquear: 6 x 36 + 9 = 225.
    void oMenuTemAsSeisLinhasETracoAntesDeBloquear()
    {
        Cena cena;
        cena.abre();
        QQuickItem *conteudo = cena.noPainel(QStringLiteral("painelDeEnergia"));
        QVERIFY(conteudo);
        QCOMPARE(conteudo->implicitWidth(), 224.0);
        QCOMPARE(conteudo->implicitHeight(), 225.0);
        const char *nomes[] = {"Suspender", "Hibernar", "Reiniciar", "Desligar", "Bloquear", "Sair"};
        for (int i = 0; i < 6; ++i) {
            QQuickItem *texto = cena.noPainel(QStringLiteral("nomeDeEnergia:%1").arg(i));
            QVERIFY2(texto, qPrintable(QString::number(i)));
            QCOMPARE(texto->property("text").toString(), QString::fromUtf8(nomes[i]));
        }
        // Quatro linhas, o traço, e as duas da sessão.
        const double y3 = Cena::meio(cena.linha(3)).y(), y4 = Cena::meio(cena.linha(4)).y();
        QCOMPARE(y4 - y3, 36.0 + 9.0);
        QCOMPARE(Cena::meio(cena.linha(5)).y() - y4, 36.0);
        // Só as da sessão: sem traço.
        for (const char *c : {"islandPowerSleep", "islandPowerHibernate", "islandPowerRestart", "islandPowerShutDown"})
            cena.opcoes.setValue(QString::fromLatin1(c), 0);
        cena.avanca(0.1);
        QTest::qWait(50);
        QCOMPARE(conteudo->implicitHeight(), 72.0);
    }

    // O que o sistema não faz fica esmaecido, e o clique nele não faz nada.
    void oQueOSistemaNaoFazFicaEsmaecido()
    {
        Cena cena;
        cena.energia->setAllowed(PowerModel::Hibernate, false);
        cena.abre();
        const double vale = cena.noPainel(QStringLiteral("nomeDeEnergia:0"))->property("color").value<QColor>().alphaF();
        const double nao = cena.noPainel(QStringLiteral("nomeDeEnergia:1"))->property("color").value<QColor>().alphaF();
        QVERIFY2(vale > 0.9 && nao < 0.4, qPrintable(QStringLiteral("%1 %2").arg(vale).arg(nao)));
        cena.clicaNaLinha(PowerModel::Hibernate);
        QTest::qWait(60);
        QVERIFY(cena.pedidos.isEmpty());
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("power"));
    }

    // Mod 49355-49361: uma linha que não pergunta fecha o menu e pede.
    void suspenderFechaOMenuEPede()
    {
        Cena cena;
        cena.abre();
        cena.clicaNaLinha(PowerModel::Sleep);
        QCOMPARE(cena.modelo.openPanel(), QString());
        QVERIFY(QTest::qWaitFor([&] { return cena.pedidos.size() == 1; }, 2000));
        QCOMPARE(cena.pedidos.first().first().toInt(), int(PowerModel::Sleep));
    }

    // Mod 49639-49686: a pergunta abre sob a linha (a pergunta, o aviso e os dois botões), as linhas de
    // baixo descem, e nada é pedido até o botão da ação.
    void aPerguntaAbreSobALinhaEEmpurraAsOutras()
    {
        Cena cena;
        cena.abre();
        const int antes = Cena::meio(cena.linha(4)).y();
        cena.clicaNaLinha(PowerModel::Restart);
        QCOMPARE(cena.energia->confirm(), int(PowerModel::Restart));
        QVERIFY(cena.pedidos.isEmpty());
        cena.avancaAte(1);
        QQuickItem *pergunta = cena.noPainel(QStringLiteral("perguntaDeEnergia:2"));
        QVERIFY(pergunta && pergunta->isVisible());
        QCOMPARE(cena.noPainel(QStringLiteral("textoDaPerguntaDeEnergia:2"))->property("text").toString(),
                 QString::fromUtf8("Reiniciar agora?"));
        QCOMPARE(cena.noPainel(QStringLiteral("avisoDeEnergia:2"))->property("text").toString(),
                 QString::fromUtf8("Apps com trabalho não salvo podem impedir."));
        QCOMPARE(cena.noPainel(QStringLiteral("textoDoConfirmarEnergia:2"))->property("text").toString(), QString::fromUtf8("Reiniciar"));
        // 4 + 19 + o aviso + 8 + 28 + 10 (ConfirmHeight, 49507): as de baixo desceram essa altura.
        QCOMPARE(pergunta->height(), cena.noPainel(QStringLiteral("painelDeEnergia"))->property("alturaDaPergunta").toDouble());
        QVERIFY(pergunta->height() >= 4 + 19 + 14 + 8 + 28 + 10);
        QCOMPARE(double(Cena::meio(cena.linha(4)).y() - antes), pergunta->height());
        QCOMPARE(pergunta->opacity(), 1.0);
        // Cancelar fecha a pergunta (as linhas voltam) sem pedir nada.
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(cena.noPainel(QStringLiteral("botaoCancelarEnergia:2"))));
        QCOMPARE(cena.energia->confirm(), -1);
        cena.avancaAte(1.5);
        QCOMPARE(Cena::meio(cena.linha(4)).y(), antes);
        QVERIFY(!cena.noPainel(QStringLiteral("perguntaDeEnergia:2"))->isVisible());
        QVERIFY(cena.pedidos.isEmpty());
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("power"));
    }

    // O botão da ação confirma: o menu fecha e o pedido vai (uma vez); e a pergunta de desligar e a de
    // sair têm o seu texto.
    void oBotaoDaAcaoConfirma()
    {
        Cena cena;
        cena.abre();
        cena.clicaNaLinha(PowerModel::ShutDown);
        cena.avancaAte(1);
        QCOMPARE(cena.noPainel(QStringLiteral("textoDaPerguntaDeEnergia:3"))->property("text").toString(),
                 QString::fromUtf8("Desligar agora?"));
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(cena.noPainel(QStringLiteral("botaoConfirmarEnergia:3"))));
        QCOMPARE(cena.modelo.openPanel(), QString());
        QVERIFY(QTest::qWaitFor([&] { return cena.pedidos.size() == 1; }, 2000));
        QCOMPARE(cena.pedidos.first().first().toInt(), int(PowerModel::ShutDown));
        QTest::qWait(60);
        QCOMPARE(cena.pedidos.size(), 1);

        cena.abre();
        cena.clicaNaLinha(PowerModel::SignOut);
        cena.avancaAte(1);
        QCOMPARE(cena.noPainel(QStringLiteral("textoDaPerguntaDeEnergia:5"))->property("text").toString(), QString::fromUtf8("Sair agora?"));
        QCOMPARE(cena.noPainel(QStringLiteral("textoDoConfirmarEnergia:5"))->property("text").toString(), QString::fromUtf8("Sair"));
    }

    // Mod 49364-49376: Esc fecha a pergunta, não o menu; Enter confirma.
    void escEEnterNaPergunta()
    {
        Cena cena;
        cena.abre();
        cena.clicaNaLinha(PowerModel::Restart);
        cena.avancaAte(1);
        QTest::keyClick(&cena.painel, Qt::Key_Escape);
        QCOMPARE(cena.energia->confirm(), -1);
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("power"));
        QVERIFY(cena.pedidos.isEmpty());
        cena.clicaNaLinha(PowerModel::Restart);
        cena.avancaAte(1);
        QTest::keyClick(&cena.painel, Qt::Key_Return);
        QCOMPARE(cena.modelo.openPanel(), QString());
        QVERIFY(QTest::qWaitFor([&] { return cena.pedidos.size() == 1; }, 2000));
        QCOMPARE(cena.pedidos.first().first().toInt(), int(PowerModel::Restart));
    }

    // Com a pergunta desligada, reiniciar fecha o menu e pede no primeiro clique, sem pergunta alguma.
    void semAPerguntaNaoHaPergunta()
    {
        Cena cena;
        cena.opcoes.setValue(QStringLiteral("islandPowerConfirm"), 0);
        cena.abre();
        cena.clicaNaLinha(PowerModel::Restart);
        QCOMPARE(cena.modelo.openPanel(), QString());
        QVERIFY(QTest::qWaitFor([&] { return cena.pedidos.size() == 1; }, 2000));
    }
};

ILHA_TEST_MAIN(TesteBotaoDeEnergiaImagem)
#include "teste_botao_de_energia_imagem.moc"
