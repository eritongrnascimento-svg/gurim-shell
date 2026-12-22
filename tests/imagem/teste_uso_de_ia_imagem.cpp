// O uso de IA desenhado fora da tela (mod: o item em 105834 e a cor em 109974, e o painel,
// AiUsagePanel, 63518-63850): o robô sozinho sem limites, o valor de cada agente ao lado do ícone com
// as cores de aviso, o painel com as barras, o que fazer sem limites e o botão "Copiar a linha" que
// diz "✓ Copiada" por dois segundos. Os limites são dados de mentira no modelo e copiar é só um
// registro: nada é lido de ~/.codex nem de ~/.claude, e nada vai para a área de transferência.
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "modelo/island_model.h"

#include <QQuickItem>
#include <QQuickView>
#include <QTemporaryDir>

struct Cena {
    static constexpr qint64 kAgora = 1790000000;
    QTemporaryDir pasta;
    SettingsStore opcoes{pasta.filePath(QStringLiteral("ilharc")), padroesDoMod()};
    IslandModel modelo;
    QQuickView ilha;
    QQuickView painel;
    QStringList copiado;

    explicit Cena(int ligada = 1)
    {
        bindOptions(opcoes, modelo);
        opcoes.setValue(QStringLiteral("islandNetwork"), 0);
        opcoes.setValue(QStringLiteral("islandVolume"), 0);
        opcoes.setValue(QStringLiteral("islandAiUsage"), ligada);
        AiUsageModel *uso = modelo.aiUsage();
        uso->setClock([] { return kAgora; });
        uso->setLocale(QLocale(QLocale::Portuguese, QLocale::Brazil));
        uso->setStatusFile(pasta.filePath(QStringLiteral("claude-status.json")));
        uso->setFilePreparer([] { return true; });
        uso->setLineCopier([this](const QString &texto) {
            copiado << texto;
            return true;
        });
        loadIslandSurface(ilha, &modelo, QSize(800, 600));
        ilha.resize(800, 120); // a superfície reserva a largura da dica mais longa (a do uso de IA entra)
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
    bool visivel(const QString &nome) const
    {
        QQuickItem *i = noPainel(nome);
        return i && i->isVisible();
    }
    static QPoint meio(QQuickItem *i) { return i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint(); }
    void avanca(double segundos)
    {
        modelo.advanceTime(segundos);
        QMetaObject::invokeMethod(ilha.rootObject(), "avancar", Q_ARG(QVariant, segundos));
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, segundos));
    }
    void abre()
    {
        QQuickItem *item = naIlha(QStringLiteral("usoDeIA"));
        QVERIFY(item && item->isVisible());
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio(item));
        QCOMPARE(modelo.openPanel(), QStringLiteral("aiUsage"));
        (void)QTest::qWaitForWindowExposed(&painel);
        avanca(5);
    }
    static AiUsage uso(double sessao, qint64 recomeca, double semana = -1, qint64 recomecaSemana = 0, qint64 escrito = kAgora - 30)
    {
        AiUsage u;
        u.session = {sessao, recomeca, 300};
        u.week = {semana, recomecaSemana, 10080};
        u.writtenAt = escrito;
        return u;
    }
    void le(const AiUsage &claude, const AiUsage &codex = AiUsage(), const QString &iconeClaude = QString())
    {
        AiUsageRead lida;
        lida.claudeRead = true;
        lida.claude = claude;
        lida.codex = codex;
        lida.claudeIcon = iconeClaude;
        modelo.aiUsage()->setRead(lida);
    }
    QString texto(const QString &nome, bool naPilula = false) const
    {
        QQuickItem *i = naPilula ? naIlha(nome) : noPainel(nome);
        return i ? i->property("text").toString() : QStringLiteral("<sem %1>").arg(nome);
    }
};

class TesteUsoDeIaImagem : public QObject {
    Q_OBJECT
private slots:
    // Mod 105864: o robô sozinho enquanto nenhum agente tem limites; só com a opção ligada.
    void oRoboSozinhoSemLimites()
    {
        Cena cena;
        QQuickItem *item = cena.naIlha(QStringLiteral("usoDeIA"));
        QTRY_VERIFY(item && item->isVisible());
        QVERIFY(!cena.naIlha(QStringLiteral("valorDoUso:0")));
        QVERIFY(!cena.naIlha(QStringLiteral("valorDoUso:1")));
        const qreal largura = item->width();
        QVERIFY(largura > 0);
        cena.opcoes.setValue(QStringLiteral("islandAiUsage"), 0);
        QTRY_VERIFY(!cena.naIlha(QStringLiteral("usoDeIA")) || !cena.naIlha(QStringLiteral("usoDeIA"))->isVisible());
    }

    // Mod 105842-105857: o valor de cada agente ligado que tem limites, ao lado do ícone do app (só o
    // texto sem o app); o item cresce com o texto.
    void oValorDeCadaAgenteAoLadoDoIcone()
    {
        Cena cena;
        QQuickItem *item = cena.naIlha(QStringLiteral("usoDeIA"));
        const qreal sozinho = item->width();
        cena.le(Cena::uso(45, Cena::kAgora + 130 * 60, 20, Cena::kAgora + 86400));
        QTRY_COMPARE(cena.texto(QStringLiteral("valorDoUso:0"), true), QStringLiteral("45% · 2h10"));
        QVERIFY(item->width() > sozinho);
        const qreal soClaude = item->width();
        cena.le(Cena::uso(45, Cena::kAgora + 130 * 60, 20, Cena::kAgora + 86400), Cena::uso(7, Cena::kAgora + 1800));
        QTRY_COMPARE(cena.texto(QStringLiteral("valorDoUso:1"), true), QStringLiteral("7% · 30 min"));
        QVERIFY(item->width() > soClaude);
        // Um agente desligado sai da pílula.
        cena.opcoes.setValue(QStringLiteral("islandAiCodex"), 0);
        QTRY_VERIFY(!cena.naIlha(QStringLiteral("valorDoUso:1")));
        QVERIFY(cena.naIlha(QStringLiteral("valorDoUso:0")));
    }

    // Mod 109974: o texto do valor, amarelo a partir de 70% e vermelho a partir de 90%, o do tema abaixo.
    void asCoresDeAvisoNoValor()
    {
        Cena cena;
        cena.le(Cena::uso(30, Cena::kAgora + 600));
        QTRY_COMPARE(cena.texto(QStringLiteral("valorDoUso:0"), true), QStringLiteral("30% · 10 min"));
        const QColor normal = cena.naIlha(QStringLiteral("valorDoUso:0"))->property("color").value<QColor>();
        QVERIFY(normal != QColor(0xFF, 0xD6, 0x0A) && normal != QColor(0xFF, 0x45, 0x3A));
        cena.le(Cena::uso(70, Cena::kAgora + 600));
        QTRY_COMPARE(cena.naIlha(QStringLiteral("valorDoUso:0"))->property("color").value<QColor>().rgb(), QColor(0xFF, 0xD6, 0x0A).rgb());
        cena.le(Cena::uso(30, Cena::kAgora + 600, 90, Cena::kAgora + 600));
        QTRY_COMPARE(cena.naIlha(QStringLiteral("valorDoUso:0"))->property("color").value<QColor>().rgb(), QColor(0xFF, 0x45, 0x3A).rgb());
    }

    // Mod 63699-63774: o título, o nome de cada agente com há quanto foi escrito, cada limite com o
    // uso, a barra (a cor de aviso ou a de destaque) e quando recomeça.
    void oPainelComAsBarras()
    {
        Cena cena;
        cena.le(Cena::uso(45, Cena::kAgora + 130 * 60, 95, Cena::kAgora + 3 * 86400, Cena::kAgora - 5 * 60),
                Cena::uso(10, Cena::kAgora + 600));
        cena.abre();
        QCOMPARE(cena.texto(QStringLiteral("titulo")), QStringLiteral("Uso de IA"));
        QQuickItem *claude = cena.noPainel(QStringLiteral("agente:Claude Code"));
        QVERIFY(claude);
        QCOMPARE(Cena::procura(claude, QStringLiteral("atualizado"))->property("text").toString(), QStringLiteral("Atualizado há 5 min"));
        QQuickItem *sessao = Cena::procura(claude, QStringLiteral("limite:Sessão de 5 horas"));
        QQuickItem *semana = Cena::procura(claude, QStringLiteral("limite:Semana"));
        QVERIFY(sessao && semana);
        QCOMPARE(Cena::procura(sessao, QStringLiteral("porcentagem"))->property("text").toString(), QStringLiteral("45%"));
        QCOMPARE(Cena::procura(semana, QStringLiteral("porcentagem"))->property("text").toString(), QStringLiteral("95%"));
        QVERIFY(Cena::procura(sessao, QStringLiteral("recomeca"))->property("text").toString().startsWith(QStringLiteral("Recomeça em 2h10 · ")));
        // A barra: 45% da largura, na cor de destaque; a da semana, 95% e vermelha.
        QQuickItem *barra = Cena::procura(sessao, QStringLiteral("barra"));
        QQuickItem *cheio = Cena::procura(barra, QStringLiteral("cheio"));
        QVERIFY(cheio->isVisible());
        QVERIFY(qAbs(cheio->width() - barra->width() * 0.45) < 1.0);
        QCOMPARE(barra->height(), 6.0);
        QQuickItem *cheioDaSemana = Cena::procura(Cena::procura(semana, QStringLiteral("barra")), QStringLiteral("cheio"));
        QVERIFY(qAbs(cheioDaSemana->width() - barra->width() * 0.95) < 1.0);
        QCOMPARE(cheioDaSemana->property("color").value<QColor>().rgb(), QColor(0xFF, 0x45, 0x3A).rgb());
        QCOMPARE(Cena::procura(semana, QStringLiteral("porcentagem"))->property("color").value<QColor>().rgb(), QColor(0xFF, 0x45, 0x3A).rgb());
        QVERIFY(cena.noPainel(QStringLiteral("agente:Codex")));
        QVERIFY(!cena.visivel(QStringLiteral("copiar")));
    }

    // Mod 63791-63824: sem limites, o que fazer, e o botão que copia a linha e diz "✓ Copiada" por
    // dois segundos.
    void semLimitesOBotaoCopiaALinha()
    {
        Cena cena;
        cena.abre();
        QQuickItem *botao = cena.noPainel(QStringLiteral("copiar"));
        QVERIFY(botao && botao->isVisible());
        QVERIFY(cena.noPainel(QStringLiteral("nota")));
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(botao));
        QCOMPARE(cena.copiado.size(), 1);
        QCOMPARE(cena.copiado[0], cena.modelo.aiUsage()->statusLine());
        // O texto do botão (o único Text dele).
        auto texto = [&] {
            QString t;
            for (QQuickItem *filho : botao->childItems())
                if (filho->property("text").isValid())
                    t = filho->property("text").toString();
            return t;
        };
        QCOMPARE(texto(), QStringLiteral("✓ Copiada"));
        // O relógio é o de verdade (mod: NowSeconds, 63588): o texto vale 2 s e a animação 2,2 s.
        cena.avanca(0.5);
        QCOMPARE(texto(), QStringLiteral("✓ Copiada"));
        QVERIFY(cena.painel.rootObject()->property("conteudoAnimando").toBool());
        QTest::qWait(2050);
        cena.avanca(0.1);
        QCOMPARE(texto(), QStringLiteral("Copiar a linha"));
        QTest::qWait(200);
        cena.avanca(0.1);
        QVERIFY(!cena.painel.rootObject()->property("conteudoAnimando").toBool());
        // Fechado e aberto de novo: sem "Copiada".
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(botao));
        QCOMPARE(texto(), QStringLiteral("✓ Copiada"));
        cena.modelo.closePanel();
        cena.avanca(1);
        cena.abre();
        botao = cena.noPainel(QStringLiteral("copiar"));
        QVERIFY(botao);
        QCOMPARE(cena.copiado.size(), 2);
    }

    // Mod 63826: nenhum agente ligado, o painel diz como ligar.
    void nenhumAgenteLigado()
    {
        Cena cena;
        cena.opcoes.setValue(QStringLiteral("islandAiClaude"), 0);
        cena.opcoes.setValue(QStringLiteral("islandAiCodex"), 0);
        cena.abre();
        QCOMPARE(cena.texto(QStringLiteral("ligue")), QStringLiteral("Ligue o Claude Code ou o Codex nas configurações"));
        QVERIFY(!cena.noPainel(QStringLiteral("agente:Claude Code")));
    }

    // Mod 63776-63785: o Codex sem limites diz onde ele os guarda.
    void oCodexSemLimitesDizOndeEleOsGuarda()
    {
        Cena cena;
        cena.opcoes.setValue(QStringLiteral("islandAiClaude"), 0);
        cena.abre();
        QQuickItem *codex = cena.noPainel(QStringLiteral("agente:Codex"));
        QVERIFY(codex);
        QVERIFY(Cena::procura(codex, QStringLiteral("nota"))->property("text").toString().startsWith(QStringLiteral("O Codex guarda os limites")));
        QVERIFY(!cena.visivel(QStringLiteral("copiar")));
    }
};

ILHA_TEST_MAIN(TesteUsoDeIaImagem)
#include "teste_uso_de_ia_imagem.moc"
