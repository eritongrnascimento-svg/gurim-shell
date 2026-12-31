// A janela de Configurações desenhada fora da tela a partir do catálogo, ligada a um
// armazenamento em pasta temporária e a um modelo da ilha: medidas e cores da seção
// "Configurações" da especificação, cada tipo de controle, a opção esmaecida com o
// quadro do que ela precisa, a busca e uma aba inteira.
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/tema_de_icones_falso.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/logs.h"
#include "armazenamento/monitors.h"
#include "armazenamento/profiles.h"
#include "armazenamento/settings_store.h"
#include "catalogo/options_catalog.h"
#include "desenho/settings_view.h"
#include "modelo/island_model.h"

#include <QFile>
#include <QImage>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickView>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <memory>

static bool perto(QRgb p, QRgb alvo, int folga = 3)
{
    return qAbs(qRed(p) - qRed(alvo)) <= folga && qAbs(qGreen(p) - qGreen(alvo)) <= folga
        && qAbs(qBlue(p) - qBlue(alvo)) <= folga;
}

static const QRgb kFundo = qRgb(0x0E, 0x0E, 0x0E);
static const QRgb kCartao = qRgb(0x1B, 0x1B, 0x1B);
static const QRgb kAzul = qRgb(0x0A, 0x85, 0xFF);

class TesteConfiguracoes : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    QString m_arquivo;
    std::unique_ptr<SettingsStore> m_opcoes;
    std::unique_ptr<OptionsCatalog> m_catalogo;
    std::unique_ptr<Profiles> m_perfis;
    std::unique_ptr<Monitors> m_monitores;
    std::unique_ptr<Logs> m_logs;
    std::unique_ptr<QSignalSpy> m_dialogos;
    IslandModel m_modelo;
    QQuickView m_view;

    QImage grab() { return m_view.grabWindow().convertToFormat(QImage::Format_ARGB32); }

    // Procura pela árvore visual: os itens de um Repeater não são filhos QObject dele.
    static QQuickItem *procura(QQuickItem *raiz, const QString &nome)
    {
        if (raiz->objectName() == nome)
            return raiz;
        for (QQuickItem *filho : raiz->childItems())
            if (QQuickItem *achado = procura(filho, nome))
                return achado;
        return nullptr;
    }
    QQuickItem *talvez(const char *nome) const
    {
        return procura(m_view.rootObject(), QString::fromUtf8(nome));
    }
    QQuickItem *item(const char *nome) const
    {
        QQuickItem *achado = talvez(nome);
        if (!achado)
            qFatal("item %s não existe na janela", nome);
        return achado;
    }
    QQuickItem *dentro(const char *pai, const char *nome) const
    {
        QQuickItem *achado = procura(item(pai), QString::fromUtf8(nome));
        if (!achado)
            qFatal("item %s não existe em %s", nome, pai);
        return achado;
    }
    static QRect area(QQuickItem *i)
    {
        return i->mapRectToScene(QRectF(0, 0, i->width(), i->height())).toRect();
    }
    QRect area(const char *nome) const { return area(item(nome)); }
    void clica(QQuickItem *i) { QTest::mouseClick(&m_view, Qt::LeftButton, {}, area(i).center()); }
    void clica(const char *nome) { clica(item(nome)); }

    // As colunas só se arrumam ao desenhar: um quadro assenta a disposição.
    void assenta() { grab(); }
    void largura(int w)
    {
        m_view.resize(w, 700);
        QTRY_COMPARE(m_view.rootObject()->width(), qreal(w));
        assenta();
    }
    // Abre a aba pelo identificador do catálogo.
    void aba(const char *id)
    {
        const QVariantList abas = m_catalogo->tabs();
        for (int i = 0; i < abas.size(); ++i)
            if (abas.at(i).toMap().value(QStringLiteral("id")).toString() == QLatin1String(id)) {
                m_view.rootObject()->setProperty("abaAtual", i);
                assenta();
                return;
            }
        qFatal("aba %s não existe", id);
    }
    // Rola a página até o item aparecer inteiro, perto do topo.
    QQuickItem *mostra(const char *nome)
    {
        assenta();
        QQuickItem *pagina = item("pagina");
        QQuickItem *alvo = item(nome);
        const qreal y = alvo->mapToItem(pagina, QPointF(0, 0)).y() + pagina->property("contentY").toReal();
        const qreal fim = qMax(0.0, pagina->property("contentHeight").toReal() - pagina->height());
        pagina->setProperty("contentY", qBound(0.0, y - 40, fim));
        return alvo;
    }
    void busca(const QString &texto)
    {
        item("busca")->setProperty("texto", texto);
        assenta();
    }
    QVariant guardado(const char *chave) const { return m_opcoes->value(QString::fromLatin1(chave)); }
    QByteArray conteudo() const
    {
        QFile arquivo(m_arquivo);
        return arquivo.open(QIODevice::ReadOnly) ? arquivo.readAll() : QByteArray();
    }
    QStringList linhasDaAba(const char *id) const
    {
        QStringList ids;
        for (const QVariant &linha : m_catalogo->rows(QString::fromLatin1(id), QString()))
            if (linha.toMap().value(QStringLiteral("kind")).toString() != QLatin1String("label"))
                ids << linha.toMap().value(QStringLiteral("id")).toString();
        return ids;
    }

private slots:
    void initTestCase()
    {
        m_arquivo = m_pasta.filePath(QStringLiteral("ilharc"));
        m_opcoes = std::make_unique<SettingsStore>(m_arquivo, padroesDoMod());
        m_catalogo = std::make_unique<OptionsCatalog>(m_opcoes.get());
        m_perfis = std::make_unique<Profiles>(m_opcoes.get(), profileKeys(), resetKeys());
        m_monitores = std::make_unique<Monitors>(m_opcoes.get());
        m_logs = std::make_unique<Logs>(m_opcoes.get(), m_monitores.get(), profileKeys());
        bindOptions(*m_opcoes, m_modelo);
        m_modelo.setNow(QTime(14, 5, 37));
        // Gurim OS: a foto da prévia com o visual "vidro fino" (gurimLook) ligado.
        if (qEnvironmentVariableIsSet("ILHA_FOTO_GURIM"))
            m_opcoes->setValue(QStringLiteral("gurimLook"), 1);

        loadSettingsWindow(m_view, m_catalogo.get(), nullptr, &m_modelo, m_perfis.get(), m_monitores.get(), m_logs.get());
        QCOMPARE(m_view.status(), QQuickView::Ready);
        // Nenhum seletor de arquivo abre na tela: o pedido fica só no sinal.
        m_view.rootObject()->setProperty("comDialogos", false);
        m_dialogos = std::make_unique<QSignalSpy>(m_view.rootObject(), SIGNAL(dialogoPedido(QString, QString)));
        m_view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&m_view));
    }

    // Uma caixa de botões à mostra (a de um seletor aberto).
    static QQuickItem *caixaDeBotoes(QQuickItem *raiz)
    {
        if (raiz->inherits("QQuickDialogButtonBox") && raiz->isVisible())
            return raiz;
        for (QQuickItem *filho : raiz->childItems())
            if (QQuickItem *achada = caixaDeBotoes(filho))
                return achada;
        return nullptr;
    }
    static void botoesDe(QQuickItem *item, QList<QQuickItem *> &botoes)
    {
        for (QQuickItem *filho : item->childItems()) {
            if (filho->inherits("QQuickAbstractButton") && filho->isVisible())
                botoes << filho;
            else
                botoesDe(filho, botoes);
        }
    }

    // Cada teste parte dos padrões, da primeira aba, sem busca, com 1000 de largura.
    void init()
    {
        for (const OptionSpec &opcao : padroesDoMod())
            m_opcoes->setValue(opcao.key, opcao.defaultValue);
        // A ficha da bateria (ligada de saída) fica fora das contas da prévia de ordem.
        m_opcoes->setValue(QStringLiteral("islandBattery"), 0);
        m_catalogo->restoreNeeds();
        m_catalogo->setMonitorCount(1);
        while (!m_perfis->list().isEmpty())
            m_perfis->remove(m_perfis->list().first().toMap().value(QStringLiteral("id")).toInt());
        m_dialogos->clear();
        busca(QString());
        m_view.rootObject()->setProperty("abaAtual", 0);
        largura(1000);
    }

    // --- Disposição ---

    void aJanelaERedimensionavelEOConteudoAcompanha()
    {
        QCOMPARE(m_view.resizeMode(), QQuickView::SizeRootObjectToView);
        QVERIFY(m_view.maximumWidth() > 4000);
        largura(1400);
        QCOMPARE(grab().width(), 1400);
    }

    // 21% da largura da janela, entre 240 e 320; abaixo de 900 vira coluna de 60.
    void aBarraLateralSegueALarguraDaJanela_data()
    {
        QTest::addColumn<int>("janela");
        QTest::addColumn<int>("barra");
        QTest::newRow("estreita") << 800 << 60;
        QTest::newRow("limite") << 900 << 240;
        QTest::newRow("minimo") << 1000 << 240;
        QTest::newRow("21%") << 1400 << 294;
        QTest::newRow("maximo") << 1600 << 320;
    }
    void aBarraLateralSegueALarguraDaJanela()
    {
        QFETCH(int, janela);
        QFETCH(int, barra);
        largura(janela);
        QCOMPARE(area("barraLateral").width(), barra);
        // O rótulo da aba some na coluna só de ícones.
        QCOMPARE(item("rotuloDaAba0")->isVisible(), janela >= 900);
    }

    void aBarraLateralTemUmaAbaPorAbaDoCatalogoNaOrdem()
    {
        const QVariantList abas = m_catalogo->tabs();
        QCOMPARE(abas.size(), 21); // com a aba Dock (decisão 0008)
        for (int i = 0; i < abas.size(); ++i)
            QCOMPARE(item(qPrintable(QStringLiteral("rotuloDaAba%1").arg(i)))->property("text").toString(),
                     abas.at(i).toMap().value(QStringLiteral("title")).toString());
        QVERIFY(!talvez("aba21"));
        QCOMPARE(item("titulo")->property("text").toString(), QStringLiteral("Geral"));
    }

    void monitoresSoApareceComDuasTelas()
    {
        m_catalogo->setMonitorCount(2);
        QCOMPARE(item("rotuloDaAba16")->property("text").toString(), QStringLiteral("Monitores"));
        QVERIFY(talvez("aba21"));
        m_catalogo->setMonitorCount(1);
        QVERIFY(!talvez("aba21"));
    }

    // A aba Monitores: os três modos, o mapa do arranjo (clique escolhe a tela) e, com uma ilha
    // em cada tela, as notificações e o perfil de cada uma.
    void aAbaMonitoresMostraOMapaEAsIlhasDeCadaTela()
    {
        m_catalogo->setMonitorCount(2);
        m_monitores->setScreens({{QStringLiteral("DP-1"), QRect(0, 0, 1920, 1080)},
                                 {QStringLiteral("HDMI-A-1"), QRect(1920, 0, 1280, 1024)}},
                                QStringLiteral("DP-1"));
        aba("Monitors");
        // O mapa guarda as proporções e a ordem das telas.
        const QRect esquerda = area("tela:DP-1"), direita = area("tela:HDMI-A-1");
        QVERIFY(esquerda.right() < direita.left());
        QVERIFY(qAbs(esquerda.width() * 1280.0 / 1920 - direita.width()) <= 3);
        QCOMPARE(item("ilhaNaTela:DP-1")->property("text").toString(), QStringLiteral("Ilha principal"));
        QCOMPARE(item("ilhaNaTela:HDMI-A-1")->property("text").toString(), QString());

        clica("tela:HDMI-A-1");
        QCOMPARE(m_opcoes->value(QStringLiteral("islandMonitor")), QVariant(QStringLiteral("HDMI-A-1")));
        QTRY_COMPARE(item("ilhaNaTela:HDMI-A-1")->property("text").toString(), QStringLiteral("Ilha principal"));
        QVERIFY(!talvez("cartaoDaIlha:DP-1"));

        clica("modoDosMonitores1");
        QCOMPARE(m_opcoes->value(QStringLiteral("islandAllMonitors")), QVariant(1));
        assenta();
        QCOMPARE(item("ilhaNaTela:DP-1")->property("text").toString(), QStringLiteral("Ilha"));
        clica(mostra("notificacoesDaIlha:DP-1"));
        QCOMPARE(m_opcoes->value(QStringLiteral("notifyScreens")), QVariant(QStringLiteral("DP-1\n")));

        m_perfis->add();
        const int id = m_perfis->active();
        clica(mostra(qPrintable(QStringLiteral("perfilDaIlha:DP-1:%1").arg(id))));
        QCOMPARE(m_opcoes->value(QStringLiteral("monitorProfiles")), QVariant(QStringLiteral("%1\tDP-1\n").arg(id)));

        clica(mostra("modoDosMonitores0"));
        m_opcoes->setValue(QStringLiteral("islandMonitor"), QString());
    }

    // Busca de 32 px no topo da barra; abas de 34 px com 2 px entre elas.
    void aBuscaTem32EAsAbas34Com2Entre()
    {
        const QRect campo = area("busca");
        QCOMPARE(campo.height(), 32);
        QCOMPARE(campo.top(), 16);
        const QRect primeira = area("aba0");
        const QRect segunda = area("aba1");
        QCOMPARE(primeira.height(), 34);
        QCOMPARE(primeira.top(), 16 + 32 + 14);
        QCOMPARE(segunda.top() - (primeira.bottom() + 1), 2);
    }

    void comAJanelaEstreitaABuscaVaiParaOTopoDaPagina()
    {
        largura(800);
        const QRect campo = area("busca");
        QCOMPARE(campo.left(), 60 + 8);
        QCOMPARE(campo.right(), 800 - 24 - 1);
        QCOMPARE(area("aba0").top(), 16);
        QVERIFY(area("titulo").top() >= campo.bottom());
    }

    void aAbaSelecionadaTemFundoProprioEBarraAzul()
    {
        const QRect aba = area("aba0");
        const QImage imagem = grab();
        QVERIFY(perto(imagem.pixel(aba.right() - 8, aba.top() + 4), qRgb(0x21, 0x21, 0x21)));
        QVERIFY(perto(imagem.pixel(aba.left() + 1, aba.center().y()), kAzul));
        // As demais não têm fundo.
        const QRect outra = area("aba1");
        QVERIFY(perto(imagem.pixel(outra.right() - 8, outra.top() + 4), kFundo));
    }

    void clicarEmUmaAbaTrocaAPagina()
    {
        clica("aba1");
        QCOMPARE(item("titulo")->property("text").toString(), QStringLiteral("Estilo"));
        QVERIFY(talvez("cartao:style:0"));
        QVERIFY(!talvez("cartao:choice:Language"));
    }

    // Página a 12 da barra e a 24 da borda direita, como no mod (82251-82252).
    void oFundoEOCartaoTemAsCoresEAsMedidasDoMod()
    {
        aba("Clock");
        const QRect barra = area("barraLateral");
        const QRect cartao = area(mostra("cartao:pref:ClockSeconds"));
        const QImage imagem = grab();
        QCOMPARE(cartao.left(), barra.right() + 1 + 12);
        QCOMPARE(cartao.right(), 1000 - 24 - 1);
        QVERIFY(perto(imagem.pixel(cartao.left() - 6, cartao.center().y()), kFundo));
        QVERIFY(perto(imagem.pixel(cartao.left() + 6, cartao.top() + 6), kCartao));
        // Raio 6: o canto do retângulo ainda é o fundo.
        QVERIFY(perto(imagem.pixel(cartao.left(), cartao.top()), kFundo));
    }

    void osCartoesNaoPassamDe1500DeLargura()
    {
        aba("Clock");
        largura(2200);
        QVERIFY(area("pagina").width() > 1500);
        // Largos assim, os cartões vão dois a dois: cada um com metade de 1500 menos o vão de 8.
        QCOMPARE(area("cartao:pref:ClockSeconds").width(), (1500 - 8) / 2);
    }

    // Gurim OS: os dois vidros dos painéis (islandGlassStyle) ficam na seção Vidro da aba Aparência,
    // depois de "Vidro claro". A opção já sumiu uma vez, quando o catálogo foi gerado de novo.
    void oEstiloDoVidroEstaNaAbaAparencia()
    {
        aba("Look");
        const QStringList ids = linhasDaAba("Look");
        const int i = ids.indexOf(QStringLiteral("choice:GlassStyle"));
        QVERIFY(i > 0);
        QCOMPARE(ids.at(i - 1), QStringLiteral("pref:GlassLight"));
        QQuickItem *cartao = mostra("cartao:choice:GlassStyle");
        QVERIFY(cartao && cartao->isVisible());
        if (qEnvironmentVariableIsSet("ILHA_SALVAR_IMAGEM"))
            grab().save(qEnvironmentVariable("ILHA_SALVAR_IMAGEM"));
    }

    // --- Uma aba inteira ---

    void aAbaRelogioTemUmCartaoPorLinhaDoCatalogoNaOrdemA4UmDoOutro()
    {
        aba("Clock");
        const QStringList ids = linhasDaAba("Clock");
        QVERIFY(ids.size() >= 20);
        QQuickItem *pagina = item("pagina");
        // A foto antes das conferências de cor (com ILHA_FOTO_GURIM as cores são as do vidro fino).
        if (qEnvironmentVariableIsSet("ILHA_SALVAR_IMAGEM")) {
            pagina->setProperty("contentY", 0);
            grab().save(qEnvironmentVariable("ILHA_SALVAR_IMAGEM"));
        }
        QRectF anterior;
        for (const QString &id : ids) {
            QQuickItem *cartao = item(qPrintable(QStringLiteral("cartao:") + id));
            const QRectF lugar = cartao->mapRectToItem(pagina->property("contentItem").value<QQuickItem *>(),
                                                       QRectF(0, 0, cartao->width(), cartao->height()));
            QCOMPARE(lugar.left(), 0.0);
            QCOMPARE(lugar.width(), qreal(1000 - 24 - 240 - 12));
            if (anterior.isValid()) {
                // Distância entre cartões 4; um rótulo de seção ocupa 14 + 30 a mais.
                const qreal vao = lugar.top() - anterior.bottom();
                QVERIFY2(vao == 4 || vao == 4 + 14 + 30, qPrintable(id + QLatin1Char(' ') + QString::number(vao)));
            }
            anterior = lugar;

            // Desenhado como cartão: a cor do cartão dentro, o fundo fora.
            const QRect naTela = area(mostra(qPrintable(QStringLiteral("cartao:") + id)));
            const QImage imagem = grab();
            QVERIFY2(perto(imagem.pixel(naTela.left() + 4, naTela.top() + 8), kCartao), qPrintable(id));
            QVERIFY2(perto(imagem.pixel(naTela.left() - 4, naTela.top() + 8), kFundo), qPrintable(id));
        }
        if (qEnvironmentVariableIsSet("ILHA_SALVAR_IMAGEM")) {
            item("pagina")->setProperty("contentY", 0);
            grab().save(qEnvironmentVariable("ILHA_SALVAR_IMAGEM"));
        }
    }

    // Com espaço (cartões de 1000 ou mais), as opções ficam em duas colunas.
    void emJanelaLargaAsOpcoesFicamEmDuasColunas()
    {
        aba("Clock");
        QCOMPARE(area("cartao:pref:ClockSeconds").width(), 1000 - 24 - 240 - 12); // uma coluna
        largura(1400);
        const int largura = 1400 - 24 - 294 - 12; // 1070
        const int metade = (largura - 8) / 2;
        int emPar = 0;
        QHash<int, QList<QRect>> porLinha;
        for (const QString &id : linhasDaAba("Clock")) {
            const QRect cartao = area(qPrintable(QStringLiteral("cartao:") + id));
            porLinha[cartao.top()] << cartao;
        }
        for (const QList<QRect> &linha : porLinha) {
            QVERIFY(linha.size() <= 2);
            if (linha.size() == 2) {
                ++emPar;
                QCOMPARE(linha.at(0).width(), metade);
                QCOMPARE(linha.at(1).width(), metade);
                QCOMPARE(linha.at(1).left() - (linha.at(0).right() + 1), 8);
                QCOMPARE(linha.at(0).height(), linha.at(1).height());
            } else {
                QCOMPARE(linha.at(0).width(), largura);
            }
        }
        QVERIFY2(emPar >= 4, qPrintable(QString::number(emPar)));
    }

    // Issue 65: os apps que buscam letras (mod: SettingKind::LyricsApps, 87211): um cartão por
    // app visto tocando, com a chave; desligado, grava "1|app" e nada dele vai ao lrclib.net.
    void osAppsQueBuscamLetrasTemUmaChaveCada()
    {
        m_opcoes->setValue(QStringLiteral("islandLyrics"), 1);
        m_opcoes->setValue(QStringLiteral("lyricsApps"), QStringLiteral("0|org.exemplo.Tocador\n"));
        aba("Media");
        mostra("cartao:lyricsApps:0");
        QQuickItem *chave = dentro("cartao:lyricsApps:0", "chaveDasLetras:org.exemplo.Tocador");
        QVERIFY(chave && chave->property("ligada").toBool());
        clica(chave);
        QCOMPARE(guardado("lyricsApps"), QVariant(QStringLiteral("1|org.exemplo.Tocador\n")));
        // (A lista é refeita: a chave nova.)
        QVERIFY(!dentro("cartao:lyricsApps:0", "chaveDasLetras:org.exemplo.Tocador")->property("ligada").toBool());
    }

    // Issue 119: o cartão de cada app mostra o ícone dele, de 24 (mod: 87281-87297); sem ícone no
    // tema, o quadrado com a nota de antes.
    void osCartoesDosAppsMostramOIconeDoApp()
    {
        TemaFalso tema;
        m_opcoes->setValue(QStringLiteral("islandLyrics"), 1);
        m_opcoes->setValue(QStringLiteral("lyricsApps"), QStringLiteral("0|entrada\n1|nao-existe-no-tema\n"));
        aba("Media");
        mostra("cartao:lyricsApps:0");
        QQuickItem *com = dentro("cartao:lyricsApps:0", "appDasLetras:entrada");
        QQuickItem *sem = dentro("cartao:lyricsApps:0", "appDasLetras:nao-existe-no-tema");
        QVERIFY(com && sem);
        QQuickItem *icone = procura(com, QStringLiteral("iconeDoCartao"));
        QVERIFY(icone->property("comIcone").toBool());
        QCOMPARE(icone->width(), 24.0);
        QVERIFY(!procura(sem, QStringLiteral("iconeDoCartao"))->property("comIcone").toBool());
        // O do visualizador é o mesmo cartão.
        m_opcoes->setValue(QStringLiteral("islandVisualizer"), 1);
        m_opcoes->setValue(QStringLiteral("vizApps"), QStringLiteral("1|entrada\n"));
        aba("Media");
        mostra("cartao:lyricsApps:1");
        QQuickItem *viz = dentro("cartao:lyricsApps:1", "appDoVisualizador:entrada");
        QVERIFY(viz && procura(viz, QStringLiteral("iconeDoCartao"))->property("comIcone").toBool());
    }

    // Issue 66: os apps que trazem o visualizador (mod: SettingKind::LyricsApps com a lista 1,
    // 87211): um cartão por app ouvido, com a chave; ligado, grava "0|app".
    void osAppsQueTrazemOVisualizadorTemUmaChaveCada()
    {
        m_opcoes->setValue(QStringLiteral("islandVisualizer"), 1);
        m_opcoes->setValue(QStringLiteral("vizApps"), QStringLiteral("1|spotify\n"));
        aba("Media");
        QQuickItem *cartao = mostra("cartao:lyricsApps:1");
        // O lugar da prévia da ilha, no topo da aba.
        QVERIFY(area("cartao:order:0").top() < area(cartao).top());
        QQuickItem *chave = dentro("cartao:lyricsApps:1", "chaveDoVisualizador:spotify");
        QVERIFY(chave && !chave->property("ligada").toBool());
        clica(chave);
        QCOMPARE(guardado("vizApps"), QVariant(QStringLiteral("0|spotify\n")));
        QVERIFY(dentro("cartao:lyricsApps:1", "chaveDoVisualizador:spotify")->property("ligada").toBool());
    }

    // --- Abas finais (tarefa 30) ---

    QString nomeDo(const char *cartao) const
    {
        return procura(item(cartao), QStringLiteral("nome"))->property("text").toString();
    }

    void oAssistenteAndaPelosPassosEConcluirVoltaAoGeral()
    {
        aba("Setup");
        QCOMPARE(nomeDo("cartao:setup:0"), QStringLiteral("Boas-vindas à Ilha"));
        QCOMPARE(item("assistente:onde")->property("text").toString(), QStringLiteral("1 de 6"));
        QCOMPARE(item("assistente:cancelar")->property("texto").toString(), QStringLiteral("Pular"));
        QVERIFY(!item("assistente:voltar")->isVisible());
        clica("assistente:proximo");
        assenta();
        QCOMPARE(nomeDo("cartao:setup:0"), QStringLiteral("Estilo"));
        QVERIFY(talvez("cartao:choice:SetupStyle"));
        QCOMPARE(item("assistente:onde")->property("text").toString(), QStringLiteral("2 de 6"));
        // Uma escolha muda a ilha na hora.
        clica(dentro("controle:choice:SetupStyle", "segmento2"));
        QCOMPARE(guardado("islandBar").toInt(), 1);
        clica("assistente:voltar");
        assenta();
        QCOMPARE(nomeDo("cartao:setup:0"), QStringLiteral("Boas-vindas à Ilha"));
        for (int passo = 0; passo < 5; ++passo) {
            clica("assistente:proximo");
            assenta();
        }
        QCOMPARE(nomeDo("cartao:setup:0"), QStringLiteral("Tudo pronto"));
        QVERIFY(procura(item("cartao:setup:0"), QStringLiteral("sobONome"))->property("text").toString()
                    .contains(QStringLiteral("Estilo: Barra")));
        QCOMPARE(item("assistente:proximo")->property("texto").toString(), QStringLiteral("Concluir"));
        clica("assistente:proximo");
        assenta();
        QCOMPARE(m_view.rootObject()->property("idDaAba").toString(), QStringLiteral("General"));
        QCOMPARE(guardado("islandBar").toInt(), 1);
        QVERIFY(!m_catalogo->setupPending());
    }

    void cancelarOAssistenteVoltaOQueHavia()
    {
        aba("Setup");
        clica("assistente:proximo");
        assenta();
        clica(dentro("controle:choice:SetupStyle", "segmento2"));
        QCOMPARE(guardado("islandBar").toInt(), 1);
        clica("assistente:cancelar");
        assenta();
        QCOMPARE(guardado("islandBar").toInt(), 0);
        QCOMPARE(m_view.rootObject()->property("idDaAba").toString(), QStringLiteral("General"));
    }

    void osLogsCopiamESoPedemOArquivoNumClique()
    {
        aba("Logs");
        QVERIFY(item("controle:logs:1")->property("text").toString().startsWith(QStringLiteral("Ilha ")));
        QCOMPARE(m_dialogos->count(), 0);
        clica(mostra("logs:copiar"));
        QTRY_COMPARE(nomeDo("cartao:logs:0"), QStringLiteral("Os logs da ilha · copiado"));
        clica(mostra("logs:salvar"));
        QCOMPARE(m_dialogos->count(), 1);
        QCOMPARE(m_dialogos->first().first().toString(), QStringLiteral("logs"));
    }

    void oSobreTemAVersaoELinksQueAbremNumClique()
    {
        aba("About");
        QCOMPARE(nomeDo("cartao:about:0"), QStringLiteral("Ilha do Gurim 0.2.0"));
        QVERIFY(talvez("cartao:about:2"));
        QSignalSpy links(&m_modelo, &IslandModel::linkRequested);
        clica(mostra("controle:about:2"));
        QCOMPARE(m_dialogos->count(), 1);
        QCOMPARE(m_dialogos->first().at(0).toString(), QStringLiteral("link"));
        // O link vai ao aplicativo (que o abre fora do serviço da ilha), não ao Qt.
        QCOMPARE(links.size(), 1);
        QCOMPARE(links.first().first().toUrl(), QUrl(QStringLiteral("https://caliberda.com.br")));
        QCOMPARE(m_dialogos->first().at(1).toString(), QStringLiteral("https://caliberda.com.br"));
    }

    void asNovidadesMudamComOIdiomaDasNotas()
    {
        aba("WhatsNew");
        QCOMPARE(nomeDo("cartao:whatsNew:0"), QStringLiteral("Ilha 0.1.0"));
        clica(dentro("controle:choice:NotesLanguage", "segmento0"));
        assenta();
        QVERIFY(procura(item("cartao:whatsNew:0"), QStringLiteral("sobONome"))->property("text").toString()
                    .contains(QStringLiteral("First version")));
    }

    // --- Perfis e backup (aba Geral) ---

    void maisSalvaUmPerfilEUmCliqueAplica()
    {
        clica(mostra("adicionarPerfil"));
        m_opcoes->setValue(QStringLiteral("islandBar"), 0);
        clica(mostra("adicionarPerfil"));
        m_opcoes->setValue(QStringLiteral("islandBar"), 1);
        assenta();
        QCOMPARE(m_perfis->list().size(), 2);
        clica(mostra("perfil:Perfil 1"));
        QCOMPARE(guardado("islandBar"), QVariant(0));
        QCOMPARE(m_perfis->active(), m_perfis->list().at(0).toMap().value(QStringLiteral("id")).toInt());
        // O em uso fica azul.
        assenta();
        QVERIFY(perto(grab().pixel(area(item("perfil:Perfil 1")).topLeft() + QPoint(6, 12)), kAzul));
    }

    void oLapisRenomeiaELigaOPerfilComUmEstiloOuComOApp()
    {
        clica(mostra("adicionarPerfil"));
        const int id = m_perfis->active();
        clica(mostra("lapis:Perfil 1"));
        assenta();
        QQuickItem *nome = item("nomeDoPerfil");
        nome->setProperty("text", QStringLiteral("Jogos"));
        QMetaObject::invokeMethod(nome, "editingFinished");
        QCOMPARE(m_perfis->names(), QStringList{QStringLiteral("Jogos")});
        clica(mostra("estiloDoPerfil:1"));
        QCOMPARE(m_perfis->rules(id).value(QStringLiteral("styles")).toList(), QVariantList{1});
        m_perfis->noteForegroundApp(QStringLiteral("org.kde.kate"));
        assenta();
        clica(mostra("adicionarApp:org.kde.kate"));
        QCOMPARE(m_perfis->rules(id).value(QStringLiteral("apps")).toStringList(), QStringList{QStringLiteral("org.kde.kate")});
        assenta();
        clica(mostra("depoisDoApp:1"));
        QVERIFY(m_perfis->rules(id).value(QStringLiteral("stays")).toBool());
        clica(mostra("tirarApp:org.kde.kate"));
        QVERIFY(m_perfis->rules(id).value(QStringLiteral("apps")).toStringList().isEmpty());
        // Excluir pede o segundo clique.
        clica(mostra("excluirPerfil"));
        QCOMPARE(m_perfis->list().size(), 1);
        clica(mostra("excluirPerfil"));
        QVERIFY(m_perfis->list().isEmpty());
    }

    void exportarEImportarPedemOArquivoERedefinirPedeDoisCliques()
    {
        QQuickItem *backup = mostra("cartao:choice:Backup");
        clica(procura(backup, QStringLiteral("segmento0")));
        QCOMPARE(m_dialogos->size(), 1);
        QCOMPARE(m_dialogos->at(0).at(0).toString(), QStringLiteral("exportar"));
        clica(procura(backup, QStringLiteral("segmento1")));
        QCOMPARE(m_dialogos->at(1).at(0).toString(), QStringLiteral("importar"));

        m_opcoes->setValue(QStringLiteral("islandBar"), 1);
        clica(procura(backup, QStringLiteral("segmento2")));
        QCOMPARE(guardado("islandBar"), QVariant(1));
        assenta();
        QVERIFY(m_perfis->resetArmed());
        QCOMPARE(procura(backup, QStringLiteral("segmento2"))->childItems().first()->property("text").toString(), QStringLiteral("Certeza?"));
        clica(procura(backup, QStringLiteral("segmento2")));
        QCOMPARE(guardado("islandBar"), QVariant(0));
        assenta();
        QCOMPARE(procura(backup, QStringLiteral("nome"))->property("text").toString(),
                 QStringLiteral("✓ Configurações de volta ao padrão"));
    }

    // Os seletores de arquivo do backup só carregam: nenhum abre (o roteiro manual os abre).
    void osSeletoresDoBackupCarregamSemAbrir()
    {
        QQmlComponent componente(m_view.engine(), QUrl(QStringLiteral("qrc:/ilha/Dialogos.qml")));
        std::unique_ptr<QObject> dialogos(componente.create());
        QVERIFY2(dialogos, qPrintable(componente.errorString()));
        QVERIFY(dialogos->setProperty("perfis", QVariant::fromValue<QObject *>(m_perfis.get())));
        QVERIFY(dialogos->setProperty("catalogo", QVariant::fromValue<QObject *>(m_catalogo.get())));
    }

    // --- A grade da aba Posição (mod: DrawPlaceGrid, 83987) ---

    void clicarEmUmPontoDaGradeMoveAIlhaEOPontoFicaAzul()
    {
        aba("Place");
        QQuickItem *grade = dentro("cartao:place:0", "controle:place:0");
        QCOMPARE(QSizeF(grade->width(), grade->height()), QSizeF(54, 32));
        clica(dentro("cartao:place:0", "ponto:8"));
        QCOMPARE(guardado("placeX"), QVariant(1000));
        QCOMPARE(guardado("placeY"), QVariant(1000));
        QVERIFY(m_modelo.atBottom());
        assenta();
        const QImage imagem = grab();
        QVERIFY(perto(imagem.pixel(area(dentro("cartao:place:0", "ponto:8")).center()), qRgb(0x0A, 0x85, 0xFF)));
        // Com a Barra, a grade não responde e o motivo aparece sob o nome.
        m_opcoes->setValue(QStringLiteral("islandBar"), 1);
        assenta();
        clica(dentro("cartao:place:0", "ponto:0"));
        QCOMPARE(guardado("placeX"), QVariant(1000));
        QCOMPARE(procura(item("cartao:place:0"), QStringLiteral("sobONome"))->property("text").toString(),
                 QStringLiteral("A barra fica no topo"));
    }

    // A aba Avisos: onde os avisos aparecem, numa tela pequena com os nove pontos.
    void onDeOsAvisosAparecemNumaTelaPequena()
    {
        aba("Banners");
        mostra("cartao:choice:BannerPlace");
        assenta();
        QQuickItem *tela = dentro("cartao:choice:BannerPlace", "controle:choice:BannerPlace");
        QVERIFY(tela->isVisible());
        clica(dentro("cartao:choice:BannerPlace", "ponto:3"));
        QCOMPARE(guardado("islandBannerPlace"), QVariant(3));
        assenta();
        QCOMPARE(dentro("cartao:choice:BannerPlace", "nomeDoPonto")->property("text").toString(),
                 QStringLiteral("Em cima à direita"));
        clica(dentro("cartao:choice:BannerPlace", "ponto:0"));
        QCOMPARE(guardado("islandBannerPlace"), QVariant(0));
    }

    void umAppUsadoHaPoucoEntraNaListaPorAppETemASuaGrade()
    {
        aba("Place");
        m_catalogo->noteForegroundApp(QStringLiteral("org.kde.kate"));
        assenta();
        clica(mostra("adicionar:org.kde.kate"));
        // Entra com os grupos desligados para todos escondidos, o uso entre eles (mod 90478).
        auto lugar = [this] { return parseAppPlaces(guardado("appPlaces").toString()).value(0); };
        QVERIFY(lugar().own() && lugar().hides(9) && lugar().hides(12) && !lugar().hides(5));
        assenta();
        clica(dentro("grade:org.kde.kate", "ponto:6"));
        QCOMPARE(lugar().y, 1000);
        // Um interruptor por grupo, o do uso e o do relógio entre eles: apagado esconde, aceso mostra.
        QQuickItem *uso = mostra("grupo:org.kde.kate:9");
        QQuickItem *relogio = mostra("grupo:org.kde.kate:5");
        QVERIFY(!uso->property("ligada").toBool());
        QVERIFY(relogio->property("ligada").toBool());
        clica(uso);
        QVERIFY(!lugar().hides(9));
        assenta();
        QVERIFY(mostra("grupo:org.kde.kate:9")->property("ligada").toBool());
        clica(mostra("grupo:org.kde.kate:5"));
        QVERIFY(lugar().hides(5));
        clica(mostra("remover:org.kde.kate"));
        QCOMPARE(guardado("appPlaces"), QVariant(QString()));
    }

    // Issue 117 (mod 90370-90396): o relógio no meio, a mídia, a ordem, a borda e o tamanho de cada app;
    // nos estilos Fixo e Barra, a lista é outra e sem grade, borda nem tamanho.
    void oRestoDoLugarPorAppAparecenaAbaEMudaOQueFicaGuardado()
    {
        aba("Place");
        m_catalogo->noteForegroundApp(QStringLiteral("org.kde.kate"));
        assenta();
        clica(mostra("adicionar:org.kde.kate"));
        assenta();
        auto lugar = [this] { return parseAppPlaces(guardado("appPlaces").toString()).value(0); };
        clica(mostra("meio:org.kde.kate"));
        QCOMPARE(lugar().center(), 1);
        assenta();
        clica(mostra("botoes:org.kde.kate"));
        QVERIFY(lugar().media() >= 0); // parte do de todos e vira o dele
        assenta();
        clica(mostra("titulo:org.kde.kate"));
        QVERIFY(lugar().media() >= 0);
        assenta();
        QVERIFY(mostra("borda:org.kde.kate")->isVisible());
        QVERIFY(mostra("tamanho:org.kde.kate")->isVisible());
        // A tira: o primeiro item passa para depois do segundo; "Ordem de todos" aparece e a desfaz.
        const QVariantList itens = m_catalogo->appPlaces().value(0).toMap().value(QStringLiteral("order")).toList();
        const int primeiro = itens.value(0).toMap().value(QStringLiteral("group")).toInt();
        clica(mostra(QStringLiteral("depois:org.kde.kate:%1").arg(primeiro).toLatin1().constData()));
        QVERIFY(!lugar().order().isEmpty());
        assenta();
        clica(mostra("ordemDeTodos:org.kde.kate"));
        QVERIFY(lugar().order().isEmpty());
        // O estilo Fixo tem a sua lista, sem grade.
        m_opcoes->setValue(QStringLiteral("islandBar"), 2);
        assenta();
        QCOMPARE(m_catalogo->appPlaces().size(), 0);
        clica(mostra("adicionar:org.kde.kate"));
        assenta();
        QVERIFY(!guardado("appPlacesFixed").toString().isEmpty());
        QVERIFY(!item("grade:org.kde.kate")->isVisible());
        QVERIFY(!item("borda:org.kde.kate")->isVisible());
        QCOMPARE(guardado("appPlaces").toString().count(QLatin1Char('\n')), 1);
        clica(mostra("remover:org.kde.kate"));
        m_opcoes->setValue(QStringLiteral("islandBar"), 0);
        clica(mostra("remover:org.kde.kate"));
    }

    // --- A chave ---

    void aChaveTem36Por20AEspaco12DaBordaDoCartao()
    {
        aba("Clock");
        const QRect cartao = area(mostra("cartao:pref:ClockSeconds"));
        const QRect chave = area("controle:pref:ClockSeconds");
        QCOMPARE(chave.size(), QSize(36, 20));
        QCOMPARE(cartao.right() - chave.right(), 12);
        QVERIFY(qAbs(chave.center().y() - cartao.center().y()) <= 1);
    }

    void desligadaAChaveECinzaComOBotaoAEsquerda()
    {
        aba("Clock");
        mostra("cartao:pref:ClockSeconds");
        QCOMPARE(guardado("clockSeconds"), QVariant(-1));
        const QRect chave = area("controle:pref:ClockSeconds");
        const QImage imagem = grab();
        // A cor do texto a 22% sobre o cartão: um cinza, sem o destaque.
        const QColor fundo(imagem.pixel(chave.left() + 28, chave.top() + 10));
        QVERIFY2(fundo.hsvSaturation() < 40 && fundo.value() > 0x30 && fundo.value() < 0x60, qPrintable(fundo.name()));
        QVERIFY(perto(imagem.pixel(chave.left() + 10, chave.top() + 10), qRgb(255, 255, 255)));
    }

    void clicarNaChaveMudaAIlhaNaHoraEGravaNoArquivo()
    {
        aba("Clock");
        mostra("cartao:pref:ClockSeconds");
        QCOMPARE(m_modelo.clockText(), QStringLiteral("14:05"));
        clica("controle:pref:ClockSeconds");

        QCOMPARE(m_modelo.clockText(), QStringLiteral("14:05:37"));
        QVERIFY2(conteudo().split('\n').contains("clockSeconds=1"), conteudo().constData());

        // Azul #0A85FF, com o botão branco à direita.
        const QRect chave = area("controle:pref:ClockSeconds");
        const QImage imagem = grab();
        QVERIFY(perto(imagem.pixel(chave.left() + 8, chave.top() + 10), kAzul));
        QVERIFY(perto(imagem.pixel(chave.left() + 26, chave.top() + 10), qRgb(255, 255, 255)));

        // O valor continua valendo depois de reiniciar.
        SettingsStore depois(m_arquivo, padroesDoMod());
        IslandModel ilha;
        bindOptions(depois, ilha);
        ilha.setNow(QTime(9, 0, 1));
        QCOMPARE(ilha.clockText(), QStringLiteral("09:00:01"));

        // Clicar de novo desliga com zero.
        clica("controle:pref:ClockSeconds");
        QCOMPARE(guardado("clockSeconds"), QVariant(0));
        QCOMPARE(m_modelo.clockText(), QStringLiteral("14:05"));
    }

    void mudarOArquivoPorForaAtualizaAIlhaEAJanela()
    {
        aba("Clock");
        mostra("cartao:pref:ClockSeconds");
        QFile novo(m_arquivo + QStringLiteral(".novo"));
        QVERIFY(novo.open(QIODevice::WriteOnly));
        novo.write("clockSeconds=1\n");
        novo.close();
        QFile::remove(m_arquivo);
        QVERIFY(novo.rename(m_arquivo));

        QTRY_COMPARE(m_modelo.clockText(), QStringLiteral("14:05:37"));
        const QRect chave = area("controle:pref:ClockSeconds");
        QTRY_VERIFY(perto(grab().pixel(chave.left() + 8, chave.top() + 10), kAzul));
    }

    // --- O controle segmentado em pílula ---

    void oControleSegmentadoEUmaPilulaComOEscolhidoEmAzul()
    {
        aba("Style");
        mostra("cartao:style:0");
        const QRect trilho = area(dentro("controle:style:0", "trilho"));
        const QRect ilha = area(dentro("controle:style:0", "segmento0"));
        const QRect fixa = area(dentro("controle:style:0", "segmento1"));
        QCOMPARE(trilho.height(), 40);
        QCOMPARE(ilha.height(), 32);
        QVERIFY(ilha.width() >= 80);
        QCOMPARE(fixa.left(), ilha.right() + 1);
        QCOMPARE(fixa.top(), ilha.top());
        // Sob o nome, não ao lado dele.
        QVERIFY(trilho.top() >= area(dentro("cartao:style:0", "nome")).bottom());

        const QImage imagem = grab();
        // Pílula: o canto do trilho ainda é o cartão; o meio da borda de cima já é o trilho.
        QVERIFY(perto(imagem.pixel(trilho.left() + 1, trilho.top() + 1), kCartao));
        QVERIFY(!perto(imagem.pixel(trilho.center().x(), trilho.top() + 1), kCartao));
        // "Ilha" (valor 0, o padrão) em azul; "Fixa" não.
        QVERIFY(perto(imagem.pixel(ilha.left() + 14, ilha.top() + 5), kAzul));
        QVERIFY(!perto(imagem.pixel(fixa.left() + 14, fixa.top() + 5), kAzul, 40));
    }

    void clicarEmUmSegmentoGravaOValorDeleEOPintaDeAzul()
    {
        aba("Style");
        mostra("cartao:style:0");
        clica(dentro("controle:style:0", "segmento1"));
        QCOMPARE(guardado("islandBar"), QVariant(2)); // a ordem mostrada é Ilha, Fixa, Barra: 0, 2, 1
        const QRect fixa = area(dentro("controle:style:0", "segmento1"));
        const QRect ilha = area(dentro("controle:style:0", "segmento0"));
        const QImage imagem = grab();
        QVERIFY(perto(imagem.pixel(fixa.left() + 14, fixa.top() + 5), kAzul));
        QVERIFY(!perto(imagem.pixel(ilha.left() + 14, ilha.top() + 5), kAzul, 40));
    }

    // --- O controle deslizante ---

    void oControleDeslizanteMostraOValorEAParteAzulAteOBotao()
    {
        aba("Style");
        mostra("cartao:slider:6"); // curvas dos entalhes: 0 a 200, padrão 75, passo 5
        QCOMPARE(dentro("controle:slider:6", "valor")->property("text").toString(), QStringLiteral("75%"));
        const QRect trilho = area(dentro("controle:slider:6", "trilho"));
        const QRect botao = area(dentro("controle:slider:6", "botao"));
        QCOMPARE(botao.size(), QSize(16, 16));
        // 75 de 200: o botão a 37,5% do percurso.
        QVERIFY(qAbs(botao.left() - trilho.left() - qRound((trilho.width() - 16) * 0.375)) <= 1);
        // No padrão, sem botão de restaurar.
        QVERIFY(!dentro("controle:slider:6", "restaurar")->isVisible());
    }

    // Issue 51: a espera de esconder fica em décimos e aparece em segundos com uma casa, no
    // formato do idioma (o padrão do QLocale, que o aplicativo põe no da ilha).
    void aEsperaDeEsconderApareceEmSegundosNoFormatoDoIdioma()
    {
        const QLocale antes;
        auto valor = [this](const char *idioma, int decimos) {
            QLocale::setDefault(QLocale(QString::fromLatin1(idioma)));
            aba("General"); // a aba refeita lê o formato de novo
            m_opcoes->setValue(QStringLiteral("islandAutoHideDelay"), decimos);
            aba("Hide");
            mostra("cartao:slider:5");
            return dentro("controle:slider:5", "valor");
        };
        QQuickItem *rotulo = valor("pt_BR", 8);
        QCOMPARE(rotulo->property("text").toString(), QStringLiteral("0,8 s"));
        QCOMPARE(valor("en_US", 8)->property("text").toString(), QStringLiteral("0.8 s"));
        for (int decimos : {2, 50}) {
            rotulo = valor("pt_BR", decimos);
            QVERIFY2(!rotulo->property("truncated").toBool(), qPrintable(rotulo->property("text").toString()));
        }
        QCOMPARE(rotulo->property("text").toString(), QStringLiteral("5,0 s"));
        QCOMPARE(guardado("islandAutoHideDelay"), QVariant(50));
        QLocale::setDefault(antes);
    }

    void arrastarOControleDeslizanteGravaEmPassosEMostraORestaurar()
    {
        aba("Style");
        mostra("cartao:slider:6");
        m_catalogo->setValue(QStringLiteral("choice:Notches"), 1); // com entalhes: sem esmaecer
        mostra("cartao:slider:6");
        const QRect trilho = area(dentro("controle:slider:6", "trilho"));
        // Um clique a 3/4 do percurso: 150.
        const int y = trilho.center().y();
        QTest::mouseClick(&m_view, Qt::LeftButton, {}, QPoint(trilho.left() + 8 + qRound((trilho.width() - 16) * 0.75), y));
        QCOMPARE(guardado("islandNotchCurve"), QVariant(150));
        QCOMPARE(dentro("controle:slider:6", "valor")->property("text").toString(), QStringLiteral("150%"));

        // Arrastar até o fim: 200, sempre em múltiplos do passo.
        QTest::mousePress(&m_view, Qt::LeftButton, {}, QPoint(trilho.center().x(), y));
        // O arrasto sai da linha do trilho: a página rolável não o toma.
        for (int passo = 1; passo <= 6; ++passo)
            QTest::mouseMove(&m_view, QPoint(trilho.center().x() + passo * 10, y + passo * 8));
        QVERIFY(guardado("islandNotchCurve").toInt() > 100);
        QTest::mouseMove(&m_view, QPoint(trilho.right() + 40, y + 48));
        QTest::mouseRelease(&m_view, Qt::LeftButton, {}, QPoint(trilho.right() + 40, y + 48));
        QCOMPARE(guardado("islandNotchCurve"), QVariant(200));

        // A parte percorrida em azul, e o botão de restaurar à direita do valor.
        QQuickItem *restaurar = dentro("controle:slider:6", "restaurar");
        QVERIFY(restaurar->isVisible());
        QVERIFY(perto(grab().pixel(trilho.center().x(), y), kAzul));
        QCOMPARE(area(restaurar).size(), QSize(24, 24));

        clica(restaurar);
        QCOMPARE(guardado("islandNotchCurve"), QVariant(75));
        QVERIFY(!dentro("controle:slider:6", "restaurar")->isVisible());
    }

    // (A lista de pacotes de ícones, a única lista do catálogo, tem controle próprio:
    // tests/imagem/teste_icones_imagem.cpp.)

    // --- As amostras de cor ---

    void asAmostrasDeCorSaoCirculosComAnelAzulNaEscolhida()
    {
        aba("Look");
        mostra("cartao:theme:0");
        QVERIFY(talvez("amostra6"));
        QVERIFY(talvez("amostra7")); // oito conjuntos, com o Vidro (83948)
        QVERIFY(!talvez("amostra8"));
        const QRect preto = area(dentro("controle:theme:0", "amostra0"));
        const QRect grafite = area(dentro("controle:theme:0", "amostra1"));
        QCOMPARE(preto.size(), QSize(32, 32));
        QImage imagem = grab();
        // Preto (padrão) escolhido: anel azul na borda, miolo preto.
        QVERIFY(perto(imagem.pixel(preto.center().x(), preto.top() + 1), kAzul, 12));
        QVERIFY(perto(imagem.pixel(preto.center().x() + 4, preto.center().y()), qRgb(0, 0, 0)));
        QVERIFY(!perto(imagem.pixel(grafite.center().x(), grafite.top() + 1), kAzul, 40));
        QCOMPARE(dentro("cartao:theme:0", "nome")->property("text").toString(), QStringLiteral("Cores · Preto"));

        clica(dentro("controle:theme:0", "amostra1"));
        QCOMPARE(guardado("islandTheme"), QVariant(1));
        imagem = grab();
        QVERIFY(perto(imagem.pixel(grafite.center().x(), grafite.top() + 1), kAzul, 12));
        QCOMPARE(dentro("cartao:theme:0", "nome")->property("text").toString(), QStringLiteral("Cores · Grafite"));
    }

    // As cores das amostras (mod: ThemeSwatchColor, 83932-83960; 87029-87053): Grafite e Claro
    // com as do mod; Automático metade preto, metade claro (o invertido ao contrário); Cores
    // próprias com o fundo e uma bolinha da cor dos ícones.
    void asAmostrasTemAsCoresDoMod()
    {
        aba("Look");
        mostra("cartao:theme:0");
        const QImage imagem = grab();
        const auto centro = [&](const char *amostra) { return area(dentro("controle:theme:0", amostra)).center(); };
        const auto esquerda = [&](const char *a) { return imagem.pixel(centro(a).x() - 8, centro(a).y()); };
        const auto direita = [&](const char *a) { return imagem.pixel(centro(a).x() + 8, centro(a).y()); };
        QVERIFY(perto(esquerda("amostra1"), qRgb(0x2B, 0x2B, 0x30), 4));
        QVERIFY(perto(esquerda("amostra2"), qRgb(0xF5, 0xF5, 0xF7), 4));
        QVERIFY(perto(esquerda("amostra5"), qRgb(0, 0, 0), 4));
        QVERIFY(perto(direita("amostra5"), qRgb(0xF5, 0xF5, 0xF7), 4));
        QVERIFY(perto(esquerda("amostra6"), qRgb(0xF5, 0xF5, 0xF7), 4));
        QVERIFY(perto(direita("amostra6"), qRgb(0, 0, 0), 4));
        // As próprias: o fundo (0x1C1C1E) e, no meio, os ícones (0x64D2FF).
        QVERIFY(perto(esquerda("amostra7"), qRgb(0x1C, 0x1C, 0x1E), 4));
        QVERIFY(perto(imagem.pixel(centro("amostra7")), qRgb(0x64, 0xD2, 0xFF), 4));
    }

    // Cores próprias difíceis de ler (mod: 79110, 86712-86751 e 86989-87003): o nome vira o
    // aviso, o ícone vira o de alerta, os dois em laranja, e o segmento da cor ruim ganha
    // um anel laranja. Com cores boas, tudo volta.
    void coresPropriasDificeisDeLerMostramOAvisoDoMod()
    {
        const QRgb laranja = qRgb(0xFF, 0x9E, 0x0A);
        aba("Look");
        mostra("cartao:choice:Colors");
        auto nome = [this] { return dentro("cartao:choice:Colors", "nome")->property("text").toString(); };
        auto glifo = [this] { return dentro("cartao:choice:Colors", "icone")->property("nome").toString(); };
        // O anel fica 2 para dentro do segmento, com 2 de espessura.
        auto anel = [this](const char *segmento) {
            const QRect r = area(dentro("controle:choice:Colors", segmento));
            return grab().pixel(r.left() + 3, r.center().y());
        };
        QCOMPARE(nome(), QStringLiteral("Cores próprias"));
        QCOMPARE(glifo(), QStringLiteral("0xE790"));
        QVERIFY(!perto(anel("segmento1"), laranja, 40));

        // Texto quase da cor do fundo (0x1C1C1E): contraste abaixo de 3.
        m_opcoes->setValue(QStringLiteral("islandColorText"), 0x2C2C2E);
        QTRY_COMPARE(nome(), QStringLiteral("Difícil de ler: cores parecidas"));
        QCOMPARE(glifo(), QStringLiteral("0xE7BA"));
        QCOMPARE(dentro("cartao:choice:Colors", "nome")->property("color").value<QColor>(), QColor(laranja));
        QVERIFY(perto(anel("segmento1"), laranja, 12));
        QVERIFY(!perto(anel("segmento0"), laranja, 40));
        QVERIFY(!perto(anel("segmento2"), laranja, 40));

        // Só os ícones ruins: o anel passa para o segmento Ícones.
        m_opcoes->setValue(QStringLiteral("islandColorText"), 0xFFFFFF);
        m_opcoes->setValue(QStringLiteral("islandColorIcons"), 0x2C2C2E);
        QTRY_VERIFY(perto(anel("segmento2"), laranja, 12));
        QVERIFY(!perto(anel("segmento1"), laranja, 40));
        QCOMPARE(nome(), QStringLiteral("Difícil de ler: cores parecidas"));

        // Cores boas: o aviso some.
        m_opcoes->setValue(QStringLiteral("islandColorIcons"), 0x64D2FF);
        QTRY_COMPARE(nome(), QStringLiteral("Cores próprias"));
        QCOMPARE(glifo(), QStringLiteral("0xE790"));
        QVERIFY(!perto(anel("segmento2"), laranja, 40));
    }

    // Fundo, Texto e Ícones abrem o seletor na cor de agora; a cor escolhida vai para a chave
    // dela e passa o tema para "Minhas cores" (mod: StartColorDialog, 76573; SetCustomColor, 97668).
    void osBotoesDasCoresPropriasAbremOSeletorEGravamACor()
    {
        aba("Look");
        mostra("cartao:choice:Colors");
        for (int i = 0; i < 3; ++i) {
            clica(dentro("controle:choice:Colors", qPrintable(QStringLiteral("segmento%1").arg(i))));
            QCOMPARE(m_dialogos->size(), i + 1);
            QCOMPARE(m_dialogos->at(i).at(0).toString(), QStringLiteral("corPropria"));
            QCOMPARE(m_dialogos->at(i).at(1).toString(), QString::number(i));
        }
        QCOMPARE(m_catalogo->customColor(0), QStringLiteral("#1c1c1e"));
        QCOMPARE(m_catalogo->customColor(2), QStringLiteral("#64d2ff"));
        QCOMPARE(guardado("islandTheme"), QVariant(0));

        // O que o seletor grava ao aceitar: Texto quase da cor do fundo.
        m_catalogo->setCustomColor(1, QStringLiteral("#2c2c2e"));
        QCOMPARE(guardado("islandColorText"), QVariant(0x2C2C2E));
        QCOMPARE(guardado("islandTheme"), QVariant(7));
        QCOMPARE(m_catalogo->customColor(1), QStringLiteral("#2c2c2e"));
        QTRY_COMPARE(dentro("cartao:choice:Colors", "nome")->property("text").toString(),
                     QStringLiteral("Difícil de ler: cores parecidas"));
        m_catalogo->setCustomColor(0, QStringLiteral("#102030"));
        QCOMPARE(guardado("islandColorBackground"), QVariant(0x102030));
        m_catalogo->setCustomColor(2, QStringLiteral("#ffee00"));
        QCOMPARE(guardado("islandColorIcons"), QVariant(0xFFEE00));
        // Fora das três, nada muda.
        m_catalogo->setCustomColor(3, QStringLiteral("#000000"));
        m_catalogo->setCustomColor(-1, QStringLiteral("#000000"));
        QCOMPARE(guardado("islandColorBackground"), QVariant(0x102030));
        QCOMPARE(m_catalogo->customColor(3), QString());
    }

    // Issue 65: "Personalizar…" da cor da letra abre o seletor antes de valer (mod: 90116-90122).
    void personalizarACorDaLetraPedeACorPrimeiro()
    {
        m_opcoes->setValue(QStringLiteral("islandLyrics"), 1);
        aba("Media");
        mostra("cartao:choice:LyricsColor");
        clica(dentro("controle:choice:LyricsColor", "segmento2"));
        QCOMPARE(m_dialogos->size(), 1);
        QCOMPARE(m_dialogos->at(0).at(0).toString(), QStringLiteral("corPropria"));
        QCOMPARE(m_dialogos->at(0).at(1).toString(), QStringLiteral("letra"));
        QCOMPARE(guardado("islandLyricsColor"), QVariant(0));
        QCOMPARE(m_catalogo->lyricsColor(), QStringLiteral("#64d2ff"));
        m_catalogo->setLyricsColor(QStringLiteral("#112233"));
        QCOMPARE(guardado("islandLyricsOwnColor"), QVariant(0x112233));
        QCOMPARE(guardado("islandLyricsColor"), QVariant(2));
        // As outras valem na hora.
        clica(dentro("controle:choice:LyricsColor", "segmento1"));
        QCOMPARE(guardado("islandLyricsColor"), QVariant(1));
        QCOMPARE(m_dialogos->size(), 1);
    }

    // As linhas "Teclas" (aba Esconder): a combinação apertada fica guardada na codificação do mod, uma
    // tecla sem Meta, Ctrl ou Alt não serve, e Backspace tira as teclas.
    void oGravadorDeTeclasGuardaACombinacao()
    {
        aba("Hide");
        mostra("cartao:shortcut:0");
        QQuickItem *gravador = item("controle:shortcut:0");
        QCOMPARE(gravador->property("escritas").toString(), QStringLiteral("Meta + J"));
        gravador->forceActiveFocus();
        QTest::keyClick(&m_view, Qt::Key_K); // sem modificador: não serve, segue esperando
        QVERIFY(gravador->hasActiveFocus());
        QCOMPARE(guardado("islandMinimizeShortcut"), QVariant(330));
        QTest::keyClick(&m_view, Qt::Key_K, Qt::MetaModifier | Qt::ControlModifier);
        QCOMPARE(guardado("islandMinimizeShortcut").toInt(), (3 << 8) | 'K');
        QVERIFY(!gravador->hasActiveFocus());
        QCOMPARE(gravador->property("escritas").toString(), QStringLiteral("Meta + Ctrl + K"));
        gravador->forceActiveFocus();
        QTest::keyClick(&m_view, Qt::Key_Backspace);
        QCOMPARE(guardado("islandMinimizeShortcut").toInt(), 0);
        QCOMPARE(gravador->property("escritas").toString(), QString());
    }

    // --- Opções esmaecidas ---

    // Issue 139: as escolhas esmaecidas dentro de uma opção que vale dizem por quê.
    void asEscolhasEsmaecidasDizemQueAindaNaoEstaoDisponiveis()
    {
        aba("General");
        mostra("cartao:choice:Language");
        QVERIFY(dentro("cartao:choice:Language", "escolhasEsmaecidas")->isVisible());
        aba("Style");
        mostra("cartao:choice:Notches");
        QVERIFY(!dentro("cartao:choice:Notches", "escolhasEsmaecidas")->isVisible());
    }

    void aOpcaoEsmaecidaMostraOMotivoSobONome()
    {
        aba("Style");
        mostra("cartao:pref:NotchEach");
        QCOMPARE(dentro("cartao:pref:NotchEach", "sobONome")->property("text").toString(),
                 QStringLiteral("Precisa dos entalhes (estilo Fixa)  › o que mudar"));
        QCOMPARE(dentro("cartao:pref:NotchEach", "nome")->property("opacity").toReal(), 0.6);

        // Sem o motivo valer, volta a descrição e a opacidade cheia.
        m_catalogo->setValue(QStringLiteral("choice:Notches"), 1);
        QCOMPARE(dentro("cartao:pref:NotchEach", "sobONome")->property("text").toString(),
                 QStringLiteral("Cada entalhe se esconde sozinho em vez de todos juntos (só estilo Fixa)"));
        QCOMPARE(dentro("cartao:pref:NotchEach", "nome")->property("opacity").toReal(), 1.0);
    }

    void clicarNaLinhaEsmaecidaMostraTudoDeQueElaPrecisaSemMudarNada()
    {
        aba("Style");
        mostra("cartao:pref:NotchEach");
        QVERIFY(!item("precisa")->isVisible());
        clica("controle:pref:NotchEach"); // na chave esmaecida: abre o quadro em vez de ligar
        QCOMPARE(guardado("islandNotchEach"), QVariant(0));

        QQuickItem *quadro = item("precisa");
        QVERIFY(quadro->isVisible());
        QCOMPARE(dentro("precisa", "precisa0")->property("text").toString(),
                 QStringLiteral("Para usar “Esconder cada entalhe sozinho (não todos juntos)”, mude:"));
        QCOMPARE(dentro("precisa", "precisa1")->property("text").toString(), QStringLiteral("“Entalhes”: Meio"));
        QCOMPARE(dentro("precisa", "precisa2")->property("text").toString(),
                 QStringLiteral("Ligar “Esconder cada entalhe sozinho (não todos juntos)”"));
        // Sob o cartão, com a borda azul.
        const QRect cartao = area("cartao:pref:NotchEach");
        const QRect lugar = area(quadro);
        QCOMPARE(lugar.left(), cartao.left() + 16);
        QCOMPARE(lugar.top(), cartao.bottom() + 1 - 6);
        QVERIFY(perto(grab().pixel(lugar.center().x(), lugar.top()), kAzul, 40));

        clica(dentro("precisa", "cancelar"));
        QVERIFY(!item("precisa")->isVisible());
        QCOMPARE(guardado("islandPillNotches"), QVariant(0));
    }

    void peloTecladoAChaveEsmaecidaTambemSoMostraOQuePrecisa()
    {
        aba("Style");
        mostra("cartao:pref:NotchEach");
        item("controle:pref:NotchEach")->forceActiveFocus();
        QTest::keyClick(&m_view, Qt::Key_Space);
        QCOMPARE(guardado("islandNotchEach"), QVariant(0));
        QVERIFY(item("precisa")->isVisible());
    }

    // O mod esmaece "Título em movimento" sem motivo nem mudança: não há quadro a abrir.
    void esmaecidaSemMotivoNaoAbreQuadroVazio()
    {
        aba("Media");
        QVERIFY(m_catalogo->state(QStringLiteral("pref:MediaMarquee")).value(QStringLiteral("dimmed")).toBool());
        if (!m_catalogo->state(QStringLiteral("pref:MediaMarquee")).value(QStringLiteral("reason")).toString().isEmpty())
            QSKIP("a opção tem motivo de disponibilidade");
        clica(mostra("cartao:pref:MediaMarquee"));
        QVERIFY(!item("precisa")->isVisible());
    }

    void aAbaAbertaContinuaAMesmaQuandoMonitoresAparece()
    {
        aba("About");
        m_catalogo->setMonitorCount(2);
        QCOMPARE(item("titulo")->property("text").toString(), QStringLiteral("Sobre"));
        m_catalogo->setMonitorCount(1);
        QCOMPARE(item("titulo")->property("text").toString(), QStringLiteral("Sobre"));
    }

    void simMudarLigaOQuePrecisaERestaurarOQueMudouDesfaz()
    {
        aba("Style");
        mostra("cartao:pref:NotchEach");
        QVERIFY(!dentro("cartao:pref:NotchEach", "restaurarOQueMudou")->isVisible());
        clica(dentro("cartao:pref:NotchEach", "nome"));
        clica(dentro("precisa", "simMudar"));

        QCOMPARE(guardado("islandPillNotches"), QVariant(1));
        QCOMPARE(guardado("islandNotchEach"), QVariant(1));
        QVERIFY(!item("precisa")->isVisible());
        // A chave agora está ligada e sem esmaecer.
        const QRect chave = area("controle:pref:NotchEach");
        QVERIFY(perto(grab().pixel(chave.left() + 8, chave.top() + 10), kAzul));

        QQuickItem *restaurar = dentro("cartao:pref:NotchEach", "restaurarOQueMudou");
        QVERIFY(restaurar->isVisible());
        clica(restaurar);
        QCOMPARE(guardado("islandPillNotches"), QVariant(0));
        QCOMPARE(guardado("islandNotchEach"), QVariant(0));
        QVERIFY(!dentro("cartao:pref:NotchEach", "restaurarOQueMudou")->isVisible());
    }

    void aEscolhaEsmaecidaNaoRespondeMasOControleDeslizanteContinuaSeMovendo()
    {
        aba("Style");
        // Estilo Barra: os entalhes não valem ("Não no estilo Barra").
        m_catalogo->setValue(QStringLiteral("style:0"), 1);
        mostra("cartao:choice:Notches");
        clica(dentro("controle:choice:Notches", "segmento1"));
        QCOMPARE(guardado("islandPillNotches"), QVariant(0));
        QVERIFY(item("precisa")->isVisible()); // o clique na linha abriu o que ela precisa
        clica(dentro("precisa", "cancelar"));

        mostra("cartao:slider:6");
        const QRect trilho = area(dentro("controle:slider:6", "trilho"));
        QTest::mouseClick(&m_view, Qt::LeftButton, {}, QPoint(trilho.left() + 8, trilho.center().y()));
        QCOMPARE(guardado("islandNotchCurve"), QVariant(0));
        QVERIFY(!item("precisa")->isVisible());
    }

    void opcaoAindaNaoDisponivelApareceEsmaecidaComEsseMotivoESemSimMudar()
    {
        // A primeira opção sem equivalente que a busca achar (nenhuma ficou "Ainda não disponível", issue 87).
        QString id;
        for (const QVariant &linha : m_catalogo->rows(QString(), QStringLiteral("a"))) {
            const QVariantMap l = linha.toMap();
            if (l.value(QStringLiteral("control")).toString() == QLatin1String("toggle")
                && m_catalogo->state(l.value(QStringLiteral("id")).toString()).value(QStringLiteral("reason")).toString()
                    == QStringLiteral("Sem equivalente no Plasma")) {
                id = l.value(QStringLiteral("id")).toString();
                aba(qPrintable(l.value(QStringLiteral("tab")).toString()));
                break;
            }
        }
        QVERIFY(!id.isEmpty());
        const QByteArray cartao = "cartao:" + id.toUtf8();
        const QByteArray controle = "controle:" + id.toUtf8();
        mostra(cartao.constData());
        QCOMPARE(dentro(cartao.constData(), "sobONome")->property("text").toString(), QStringLiteral("Sem equivalente no Plasma"));
        QCOMPARE(dentro(cartao.constData(), "nome")->property("opacity").toReal(), 0.6);

        const QByteArray antes = conteudo();
        clica(controle.constData());
        QCOMPARE(conteudo(), antes);
        QVERIFY(item("precisa")->isVisible());
        QCOMPARE(dentro("precisa", "precisa0")->property("text").toString(), QStringLiteral("Sem equivalente no Plasma"));
        QVERIFY(!dentro("precisa", "simMudar")->isVisible());
        QCOMPARE(dentro("precisa", "cancelar")->property("texto").toString(), QStringLiteral("Fechar"));
        clica(dentro("precisa", "cancelar"));
        QVERIFY(!item("precisa")->isVisible());
    }

    // --- A busca ---

    void aBuscaFiltraAsOpcoesDeTodasAsAbas()
    {
        QVERIFY(!talvez("cartao:pref:ClockSeconds")); // aba Geral
        clica("busca");
        for (const char letra : "segundos")
            if (letra)
                QTest::keyClick(&m_view, letra);
        QCOMPARE(item("titulo")->property("text").toString(), QStringLiteral("Busca"));
        QVERIFY(talvez("cartao:pref:ClockSeconds")); // de Relógio e calendário
        QVERIFY(!talvez("cartao:choice:Language"));  // de Geral, não combina

        // O achado funciona como na sua aba.
        clica("controle:pref:ClockSeconds");
        QCOMPARE(guardado("clockSeconds"), QVariant(1));

        busca(QStringLiteral("xyzzy"));
        QVERIFY(item("nadaEncontrado")->isVisible());

        // Limpar a busca volta à aba.
        busca(QStringLiteral("segundos"));
        clica("limparBusca");
        QCOMPARE(item("titulo")->property("text").toString(), QStringLiteral("Geral"));
        QVERIFY(talvez("cartao:choice:Language"));
        QVERIFY(!talvez("cartao:pref:ClockSeconds"));
    }

    // --- A prévia (mod: LayoutOrderChips e PlaceOrderChips, 81046-81163; 82285-82291) ---

    // As fichas visíveis da prévia, da esquerda para a direita.
    QStringList fichas()
    {
        assenta();
        QList<std::pair<int, QString>> lista;
        for (const char *nome : {"apps", "tray", "controlCenter", "volume", "clock", "bell", "media", "line:0", "line:1", "line:2", "+"}) {
            QQuickItem *ficha = talvez(qPrintable(QStringLiteral("ficha:") + QLatin1String(nome)));
            if (ficha && ficha->isVisible())
                lista.append({area(ficha).center().x(), QLatin1String(nome)});
        }
        std::sort(lista.begin(), lista.end());
        QStringList nomes;
        for (const auto &[x, nome] : lista)
            nomes << nome;
        return nomes;
    }
    QRect ficha(const char *nome) const { return area(qPrintable(QStringLiteral("ficha:") + QLatin1String(nome))); }
    // Segura uma ficha e a arrasta até `x`, em passos; `solta`: larga no fim.
    void arrastaFicha(const char *nome, int x, bool solta = true)
    {
        const QPoint de = ficha(nome).center();
        QTest::mousePress(&m_view, Qt::LeftButton, {}, de);
        for (int passo = 1; passo <= 10; ++passo)
            QTest::mouseMove(&m_view, QPoint(de.x() + (x - de.x()) * passo / 10, de.y()));
        if (solta)
            QTest::mouseRelease(&m_view, Qt::LeftButton, {}, QPoint(x, de.y()));
        assenta();
    }

    void aPreviaTem66NoTopoComOsItensNaOrdemAtual()
    {
        aba("Style");
        const QRect cartao = area("cartao:order:0");
        QCOMPARE(cartao.height(), 66);
        // O sino e os aplicativos com notificações entram mesmo sem notificações (tarefa 20).
        QCOMPARE(fichas(), (QStringList{"apps", "tray", "controlCenter", "volume", "clock", "bell", "media", "+"}));
        // A faixa 6 abaixo do topo; fichas 3 para dentro dela, de 30 de altura, 2 entre elas.
        QCOMPARE(ficha("volume").top() - cartao.top(), 9);
        QCOMPARE(ficha("volume").height(), 30);
        QCOMPARE(ficha("volume").width(), 30);
        QCOMPARE(ficha("clock").width(), 50);
        QCOMPARE(ficha("+").width(), 64);
        QCOMPARE(ficha("clock").left() - ficha("volume").right() - 1, 2);
        // Centradas no cartão.
        QVERIFY(qAbs((ficha("apps").left() + ficha("+").right()) / 2 - cartao.center().x()) <= 1);
        // Com outra ordem guardada, as fichas a seguem.
        m_opcoes->setValue(QStringLiteral("islandOrder"), QStringLiteral("753"));
        QCOMPARE(fichas(), (QStringList{"apps", "tray", "controlCenter", "media", "clock", "bell", "volume", "+"}));
        // Só nas abas que mudam a ilha.
        aba("About");
        QVERIFY(!talvez("cartao:order:0") || !item("cartao:order:0")->isVisible());
    }

    void arrastarUmaFichaMudaAIlhaEnquantoSeArrasta()
    {
        m_modelo.sound()->setState(SoundState{true, 0.5});
        m_opcoes->setValue(QStringLiteral("islandMediaAlways"), 1);
        aba("Style");
        // Ainda segurando: a ilha já mudou.
        arrastaFicha("volume", ficha("media").right() + 8, false);
        QCOMPARE(m_modelo.items(), (QStringList{"clock", "media", "volume"}));
        QCOMPARE(fichas(), (QStringList{"apps", "tray", "controlCenter", "clock", "bell", "media", "volume", "+"}));
        QTest::mouseRelease(&m_view, Qt::LeftButton, {}, ficha("volume").center());
        QVERIFY(guardado("islandOrder").toString().contains(QStringLiteral("73")));
        // Para a ponta esquerda.
        arrastaFicha("media", ficha("clock").left() - 20);
        QCOMPARE(m_modelo.items(), (QStringList{"media", "clock", "volume"}));
    }

    void oCliqueEscondeOItemEMaisLinhaPoeUmaLinha()
    {
        m_opcoes->setValue(QStringLiteral("islandMediaAlways"), 1);
        aba("Style");
        // A ficha da bandeja (grupo 1) liga e desliga "Ícones dos outros apps".
        clica(item("ficha:tray"));
        QCOMPARE(guardado("islandTray"), QVariant(0));
        clica(item("ficha:controlCenter"));
        QCOMPARE(guardado("islandNetwork"), QVariant(0));
        clica(item("ficha:volume"));
        QCOMPARE(guardado("islandVolume"), QVariant(0));
        clica(item("ficha:apps"));
        QCOMPARE(guardado("islandApps"), QVariant(0));
        clica(item("ficha:bell"));
        QCOMPARE(guardado("islandBell"), QVariant(0));
        QCOMPARE(fichas(), (QStringList{"clock", "media", "+"}));
        // O relógio não tem opção: o clique não o esconde.
        clica(item("ficha:clock"));
        QCOMPARE(fichas(), (QStringList{"clock", "media", "+"}));
        clica(item("ficha:+"));
        QCOMPARE(fichas(), (QStringList{"clock", "line:0", "media", "+"}));
        QVERIFY(guardado("islandOrder").toString().contains(QLatin1Char('-')));
        QCOMPARE(m_modelo.items(), (QStringList{"clock", "line:0", "media"}));
        clica(item("ficha:line:0"));
        QCOMPARE(fichas(), (QStringList{"clock", "media", "+"}));
        QVERIFY(!guardado("islandOrder").toString().contains(QLatin1Char('-')));
    }

    // Com entalhes, um trecho por entalhe; a ficha vai para o entalhe sob ela.
    void comEntalhesAFichaVaiDeUmEntalheParaOutro()
    {
        aba("Style");
        m_opcoes->setValue(QStringLiteral("islandPillNotches"), 3);
        assenta();
        QVERIFY(talvez("entalheDaPrevia:0") && talvez("entalheDaPrevia:1") && talvez("entalheDaPrevia:2"));
        QCOMPARE(fichas(), (QStringList{"apps", "clock", "bell", "media", "tray", "controlCenter", "volume", "+"}));
        const QRect cartao = area("cartao:order:0");
        arrastaFicha("clock", cartao.left() + cartao.width() / 6);
        QCOMPARE(m_modelo.notch(0)->items(), QStringList{"clock"});
        QCOMPARE(guardado("islandNotchSides").toString().at(IslandModel::Clock), QLatin1Char('0'));
        // A dica, com o mouse fora das fichas.
        QTest::mouseMove(&m_view, cartao.bottomLeft() + QPoint(10, -5));
        QCOMPARE(item("dicaDaPrevia")->property("text").toString(),
                 QStringLiteral("Arraste de um entalhe para outro · clique para esconder"));
    }

    // As fichas da bateria e do brilho entram na prévia com a opção, e o clique as esconde.
    void aBateriaEOBrilhoTemFichaNaPrevia()
    {
        m_opcoes->setValue(QStringLiteral("islandBattery"), 1);
        m_opcoes->setValue(QStringLiteral("islandBrightness"), 1);
        aba("Style");
        assenta();
        QVERIFY(item("ficha:battery")->isVisible());
        QVERIFY(area("ficha:volume").right() < area("ficha:battery").left());
        QVERIFY(area("ficha:clock").right() < area("ficha:brightness").left()); // grupo 18, depois dos de saída
        clica(item("ficha:brightness"));
        QCOMPARE(guardado("islandBrightness"), QVariant(0));
        clica(item("ficha:battery"));
        QCOMPARE(guardado("islandBattery"), QVariant(0));
    }

    // Issue 47: os seletores de arquivo abrem dentro da janela das Configurações, com os botões
    // inteiros (no estilo do KDE, "Canc…" e "Abrir…"). Roda também nele (teste_configuracoes_kde).
    void osBotoesDosSeletoresDeArquivoCabemInteiros()
    {
        if (qEnvironmentVariableIsSet("ILHA_ESTILO_KDE") && QQuickStyle::name() != QLatin1String("org.kde.desktop"))
            QSKIP(qPrintable(QStringLiteral("estilo do KDE não carregou: ") + QQuickStyle::name()));
        m_view.rootObject()->setProperty("comDialogos", true);
        auto volta = qScopeGuard([this] { m_view.rootObject()->setProperty("comDialogos", false); });
        for (const char *tipo : {"exportar", "importar", "logs"}) {
            QMetaObject::invokeMethod(m_view.rootObject(), "dialogo", Q_ARG(QVariant, QString::fromLatin1(tipo)),
                                      Q_ARG(QVariant, QString()));
            assenta();
            QQuickItem *caixa = caixaDeBotoes(m_view.contentItem());
            QVERIFY2(caixa, tipo);
            QList<QQuickItem *> botoes;
            botoesDe(caixa, botoes);
            QCOMPARE(botoes.size(), 2);
            for (QQuickItem *botao : std::as_const(botoes))
                QVERIFY2(botao->width() >= botao->implicitWidth() - 0.5,
                         qPrintable(QStringLiteral("%1, %2: %3 de %4").arg(QLatin1String(tipo), botao->property("text").toString())
                                        .arg(botao->width()).arg(botao->implicitWidth())));
            QMetaObject::invokeMethod(caixa, "rejected");
            assenta();
            QVERIFY(!caixaDeBotoes(m_view.contentItem()));
        }
    }

    // O seletor de uma cor própria abre (dentro da janela, fora da tela) na cor de agora, e o
    // aceitar grava a cor dele.
    void oSeletorDaCorPropriaAbreNaCorDeAgoraEGrava()
    {
        m_view.rootObject()->setProperty("comDialogos", true);
        auto volta = qScopeGuard([this] { m_view.rootObject()->setProperty("comDialogos", false); });
        m_opcoes->setValue(QStringLiteral("islandColorIcons"), 0x123456);
        QMetaObject::invokeMethod(m_view.rootObject(), "dialogo", Q_ARG(QVariant, QStringLiteral("corPropria")),
                                  Q_ARG(QVariant, QStringLiteral("2")));
        assenta();
        QObject *seletor = m_view.rootObject()->findChild<QObject *>(QStringLiteral("seletorDeCorPropria"));
        QVERIFY(seletor);
        QVERIFY(seletor->property("visible").toBool());
        QCOMPARE(seletor->property("selectedColor").value<QColor>(), QColor(0x12, 0x34, 0x56));
        QCOMPARE(seletor->property("title").toString(), QStringLiteral("Escolha a cor dos ícones da ilha"));
        seletor->setProperty("selectedColor", QColor(0xAB, 0xCD, 0xEF));
        QMetaObject::invokeMethod(seletor, "accept");
        assenta();
        QCOMPARE(guardado("islandColorIcons"), QVariant(0xABCDEF));
        QCOMPARE(guardado("islandTheme"), QVariant(7));
        QVERIFY(!caixaDeBotoes(m_view.contentItem()));
    }

    // Issue 82: o cartão do Claude Code traz as instruções da linha de status, com o arquivo e a
    // linha deste computador (no Linux, o da pasta de dados da ilha), e o motivo esmaecido some
    // quando o item de uso de IA está ligado (mod: 79935 e README 892-905).
    void oCartaoDoClaudeCodeDizOndeFicaOArquivoELinha()
    {
        m_modelo.aiUsage()->setStatusFile(QStringLiteral("/dados/ilha/claude-status.json"));
        m_opcoes->setValue(QStringLiteral("islandAiUsage"), 1);
        aba("Tools");
        QQuickItem *cartao = mostra("cartao:pref:AiClaude");
        QVERIFY(cartao);
        QQuickItem *texto = procura(cartao, QStringLiteral("sobONome"));
        QVERIFY(texto);
        const QString descricao = texto->property("text").toString();
        QVERIFY(descricao.contains(QStringLiteral("input=$(cat)")));
        QVERIFY(descricao.contains(QStringLiteral("printf '%s' \"$input\" > '/dados/ilha/claude-status.json'")));
        QVERIFY(descricao.contains(QStringLiteral("A ilha nunca muda as configurações do Claude Code")));
        QVERIFY(!cartao->property("esmaecida").toBool());
        m_opcoes->setValue(QStringLiteral("islandAiUsage"), 0);
    }
};

ILHA_TEST_MAIN(TesteConfiguracoes)
#include "teste_configuracoes.moc"
