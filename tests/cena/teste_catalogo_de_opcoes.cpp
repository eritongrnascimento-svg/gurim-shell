// O catálogo de opções visto de fora, sem tela: o que as Configurações oferecem
// para um conjunto de valores. Abas, linhas, busca, valores guardados, quais opções
// ficam esmaecidas, com qual motivo, e o que "Sim, mudar" altera.
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "catalogo/options_catalog.h"

#include <QFile>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <memory>

class TesteCatalogoDeOpcoes : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    QString m_arquivo;
    std::unique_ptr<SettingsStore> m_opcoes;
    std::unique_ptr<OptionsCatalog> m_catalogo;

    QVariant guardado(const char *chave) const { return m_opcoes->value(QString::fromLatin1(chave)); }
    void guarda(const char *chave, const QVariant &valor)
    {
        m_opcoes->setValue(QString::fromLatin1(chave), valor);
    }
    QVariantMap estado(const char *id) const { return m_catalogo->state(QString::fromLatin1(id)); }
    bool esmaecida(const char *id) const { return estado(id).value(QStringLiteral("dimmed")).toBool(); }
    QString motivo(const char *id) const { return estado(id).value(QStringLiteral("reason")).toString(); }
    QStringList ids(const QVariantList &linhas) const
    {
        QStringList lista;
        for (const QVariant &linha : linhas)
            if (linha.toMap().value(QStringLiteral("kind")).toString() != QLatin1String("label"))
                lista << linha.toMap().value(QStringLiteral("id")).toString();
        return lista;
    }
    QVariantMap linha(const char *aba, const char *id) const
    {
        for (const QVariant &l : m_catalogo->rows(QString::fromLatin1(aba), QString()))
            if (l.toMap().value(QStringLiteral("id")).toString() == QLatin1String(id))
                return l.toMap();
        return {};
    }

    QStringList idsDoPasso(int passo) const { return ids(m_catalogo->setupRows(passo)); }
    QString textoDoPasso(int passo) const
    {
        const QVariantMap texto = m_catalogo->setupRows(passo).first().toMap();
        return texto.value(QStringLiteral("name")).toString() + QLatin1Char('\n')
            + texto.value(QStringLiteral("description")).toString();
    }

    QByteArray conteudoGuardado() const
    {
        QFile arquivo(m_arquivo);
        return arquivo.open(QIODevice::ReadOnly) ? arquivo.readAll() : QByteArray();
    }

private slots:
    void init()
    {
        m_arquivo = m_pasta.filePath(QStringLiteral("ilharc"));
        QFile::remove(m_arquivo);
        m_opcoes = std::make_unique<SettingsStore>(m_arquivo, padroesDoMod());
        m_catalogo = std::make_unique<OptionsCatalog>(m_opcoes.get());
    }

    // --- Armazenamento a partir do catálogo ---

    void oArmazenamentoConheceAsChavesDoCatalogoComOsPadroesDoMod()
    {
        QCOMPARE(guardado("clockSeconds"), QVariant(-1));
        QCOMPARE(guardado("islandNotchCurve"), QVariant(75));
        QCOMPARE(guardado("islandTextFont"), QVariant(QString()));
        // As da linha (tarefa 04), com os padrões que a ilha já usava.
        QCOMPARE(guardado("islandAutoHide"), QVariant(0));
        QCOMPARE(guardado("islandAutoHideDelay"), QVariant(8));
        QCOMPARE(guardado("islandLineClick"), QVariant(0));
        QCOMPARE(guardado("islandArrowPins"), QVariant(0));
        // As da Aparência (tarefa 07) e do estilo (tarefa 09).
        QCOMPARE(guardado("islandTheme"), QVariant(0));
        QCOMPARE(guardado("islandWindowColor"), QVariant(0));
        for (const char *cem : {"islandOpacity", "islandPillHeight", "islandPillCorners", "islandPillEnds",
                                "islandEdge", "islandSize", "islandIconSize", "islandTextSize"})
            QVERIFY2(guardado(cem) == QVariant(100), cem);
        QCOMPARE(guardado("islandClockFont"), QVariant(QString()));
        QCOMPARE(guardado("islandTips"), QVariant(1));
        QCOMPARE(guardado("islandHoverHighlight"), QVariant(1));
        for (const char *zero : {"islandBar", "islandBarSide", "islandBarAlign", "islandBarInnerCorners",
                                 "islandBarClear", "islandBarClearDesktop"})
            QVERIFY2(guardado(zero) == QVariant(0), zero);
        // As cores próprias, que o catálogo ainda só cita em uma nota.
        QCOMPARE(guardado("islandColorBackground"), QVariant(0x1C1C1E));
        // Chaves sem linha própria e as duas dos entalhes.
        QCOMPARE(guardado("islandAllMonitors"), QVariant(0));
        QCOMPARE(guardado("islandPillNotches"), QVariant(0));
        QCOMPARE(guardado("islandFillOwnColor"), QVariant(3199320));
    }

    void nenhumaChaveSeRepeteNaListaDoArmazenamento()
    {
        QSet<QString> vistas;
        for (const OptionSpec &opcao : padroesDoMod()) {
            QVERIFY2(!vistas.contains(opcao.key), qPrintable(opcao.key));
            vistas.insert(opcao.key);
        }
        QVERIFY(vistas.contains(QStringLiteral("islandBar")));
        QVERIFY(vistas.contains(QStringLiteral("animationsIsland")));
    }

    // --- Abas e linhas ---

    void asAbasVemNaOrdemDoModComADockDaIlhaESemMonitoresComUmaTela()
    {
        QStringList titulos;
        for (const QVariant &aba : m_catalogo->tabs())
            titulos << aba.toMap().value(QStringLiteral("title")).toString();
        QCOMPARE(titulos,
                 QStringList({QStringLiteral("Geral"), QStringLiteral("Estilo"),
                              QStringLiteral("Posição"), QStringLiteral("Esconder"),
                              QStringLiteral("Aparência"), QStringLiteral("Ícones"),
                              QStringLiteral("Animações"), QStringLiteral("Sistema"),
                              QStringLiteral("Área de trabalho"),
                              QStringLiteral("Apps e ferramentas"),
                              QStringLiteral("Central de controle"),
                              QStringLiteral("Ícones da bandeja"),
                              QStringLiteral("O que está tocando"),
                              QStringLiteral("Relógio e calendário"),
                              QStringLiteral("Notificações"), QStringLiteral("Avisos"),
                              QStringLiteral("Dock"), QStringLiteral("Sobre"),
                              QStringLiteral("Assistente de configuração"),
                              QStringLiteral("Novidades"), QStringLiteral("Logs")}));
    }

    void comDuasTelasAAbaMonitoresApareceDepoisDeAvisos()
    {
        QSignalSpy mudou(m_catalogo.get(), &OptionsCatalog::tabsChanged);
        m_catalogo->setMonitorCount(2);
        QCOMPARE(mudou.count(), 1);
        const QVariantList abas = m_catalogo->tabs();
        QCOMPARE(abas.size(), 22);
        QCOMPARE(abas.at(15).toMap().value(QStringLiteral("title")).toString(), QStringLiteral("Avisos"));
        QCOMPARE(abas.at(16).toMap().value(QStringLiteral("title")).toString(), QStringLiteral("Monitores"));
    }

    void cadaLinhaTrazNomeDescricaoEOControleDoSeuTipo()
    {
        const QVariantMap segundos = linha("Clock", "pref:ClockSeconds");
        QCOMPARE(segundos.value(QStringLiteral("name")).toString(), QStringLiteral("Segundos"));
        QCOMPARE(segundos.value(QStringLiteral("description")).toString(),
                 QStringLiteral("Acrescenta os segundos à hora"));
        QCOMPARE(segundos.value(QStringLiteral("control")).toString(), QStringLiteral("toggle"));

        const QVariantMap curvas = linha("Style", "slider:6");
        QCOMPARE(curvas.value(QStringLiteral("control")).toString(), QStringLiteral("slider"));
        QCOMPARE(curvas.value(QStringLiteral("min")).toInt(), 0);
        QCOMPARE(curvas.value(QStringLiteral("max")).toInt(), 200);
        QCOMPARE(curvas.value(QStringLiteral("step")).toInt(), 5);
        QCOMPARE(curvas.value(QStringLiteral("default")).toInt(), 75);
        QCOMPARE(curvas.value(QStringLiteral("unit")).toString(), QStringLiteral("%"));
        QVERIFY(!curvas.value(QStringLiteral("tenths")).toBool());
        const QVariantMap espera = linha("Hide", "slider:5"); // décimos, mostrados em segundos
        QCOMPARE(espera.value(QStringLiteral("unit")).toString(), QStringLiteral("s"));
        QVERIFY(espera.value(QStringLiteral("tenths")).toBool());

        const QVariantMap estilo = linha("Style", "style:0");
        QCOMPARE(estilo.value(QStringLiteral("control")).toString(), QStringLiteral("segmented"));
        const QVariantList valores = estilo.value(QStringLiteral("options")).toList();
        QCOMPARE(valores.size(), 4); // Ilha, Fixa, Barra e Painel
        QCOMPARE(valores.at(1).toMap().value(QStringLiteral("value")).toInt(), 2);
        QCOMPARE(valores.at(1).toMap().value(QStringLiteral("text")).toString(), QStringLiteral("Fixa"));

        QCOMPARE(linha("Look", "theme:0").value(QStringLiteral("control")).toString(),
                 QStringLiteral("swatches"));
        QCOMPARE(linha("Icons", "choice:IconPack").value(QStringLiteral("control")).toString(),
                 QStringLiteral("list"));
    }

    void linhasDeTiposEspeciaisViramCartaoProvisorioComNome()
    {
        // Os perfis têm controle próprio (tarefa 28), com o nome da seção.
        const QVariantMap perfis = linha("General", "profiles:0");
        QCOMPARE(perfis.value(QStringLiteral("control")).toString(), QStringLiteral("profiles"));
        QCOMPARE(perfis.value(QStringLiteral("name")).toString(), QStringLiteral("Perfis"));
        // As abas finais também (tarefa 30): Sobre, Novidades, Logs e o assistente.
        const QVariantMap logs = linha("Logs", "logs:0");
        QCOMPARE(logs.value(QStringLiteral("control")).toString(), QStringLiteral("logs"));
        QCOMPARE(logs.value(QStringLiteral("name")).toString(), QStringLiteral("Os logs da ilha"));
        QCOMPARE(linha("About", "about:0").value(QStringLiteral("control")).toString(), QStringLiteral("about"));
        QCOMPARE(linha("WhatsNew", "whatsNew:0").value(QStringLiteral("control")).toString(), QStringLiteral("whatsNew"));
        QCOMPARE(linha("Media", "lyricsApps:0").value(QStringLiteral("control")).toString(), QStringLiteral("lyricsApps"));
        QCOMPARE(linha("Media", "lyricsApps:1").value(QStringLiteral("control")).toString(), QStringLiteral("vizApps"));
    }

    void umValorIndisponivelDeUmaEscolhaDisponivelVemMarcado()
    {
        const QVariantList pacotes = linha("Icons", "choice:IconPack").value(QStringLiteral("options")).toList();
        QCOMPARE(pacotes.at(0).toMap().value(QStringLiteral("text")).toString(), QStringLiteral("Windows"));
        QVERIFY(pacotes.at(0).toMap().value(QStringLiteral("disabled")).toBool());
        QVERIFY(!pacotes.at(2).toMap().value(QStringLiteral("disabled")).toBool());
    }

    void emInglesAsAbasAsOpcoesEOsMotivosVemNosTextosDoModEmIngles()
    {
        m_catalogo->setLanguage(QStringLiteral("en"));
        QCOMPARE(m_catalogo->tabs().first().toMap().value(QStringLiteral("title")).toString(), QStringLiteral("General"));
        const QVariantMap idioma = linha("General", "choice:Language");
        QCOMPARE(idioma.value(QStringLiteral("name")).toString(),
                 QStringLiteral("Language of the island's texts (it starts again)"));
        QCOMPARE(idioma.value(QStringLiteral("options")).toList().at(0).toMap().value(QStringLiteral("text")).toString(),
                 QStringLiteral("Automatic"));
        // Com a última opção construída (issue 87) nenhuma fica "Ainda não disponível"; o motivo que sobra é este.
        QCOMPARE(motivo("pref:ActionCast"), QStringLiteral("No equivalent in Plasma"));
    }

    // Os textos do mod que citam o Windows saem nos equivalentes do Plasma, em português e em
    // inglês: nomes, descrições, escolhas, motivos e o assistente (issue 49). Ficam os que
    // nomeiam o que não existe aqui, e os da aba Ícones, trocados no cartão (Cartao.qml).
    void nenhumTextoDasOpcoesCitaOWindows()
    {
        static const QRegularExpression windows(QStringLiteral("Windows|Win\\+|Explorador|Explorer|Vincular|Phone Link|winget"));
        const QStringList ficam{QStringLiteral("choice:IconPack"), QStringLiteral("choice:IconFolder"),
                                QStringLiteral("choice:MediaStyle"), QStringLiteral("pref:ActionStartMenuKeys"),
                                QStringLiteral("pref:VlcTitle")};
        guarda("islandOwnNotifications", 0); // a dependente fica esmaecida citando o nome dela
        for (const char *idioma : {"pt", "en"}) {
            m_catalogo->setLanguage(QString::fromLatin1(idioma));
            QStringList achados;
            auto confere = [&](const QVariantMap &l) {
                const QString id = l.value(QStringLiteral("id")).toString();
                if (ficam.contains(id))
                    return;
                QStringList textos{l.value(QStringLiteral("name")).toString(), l.value(QStringLiteral("description")).toString(),
                                   m_catalogo->state(id).value(QStringLiteral("reason")).toString()};
                for (const QVariant &o : l.value(QStringLiteral("options")).toList())
                    textos << o.toMap().value(QStringLiteral("text")).toString();
                for (const QString &texto : std::as_const(textos))
                    if (texto.contains(windows))
                        achados << id + QStringLiteral(": ") + texto;
            };
            for (const QVariant &aba : m_catalogo->tabs())
                for (const QVariant &l : m_catalogo->rows(aba.toMap().value(QStringLiteral("id")).toString(), QString()))
                    confere(l.toMap());
            for (int passo = 0; passo < 6; ++passo)
                for (const QVariant &l : m_catalogo->setupRows(passo))
                    confere(l.toMap());
            QVERIFY2(achados.isEmpty(), qPrintable(achados.join(QLatin1Char('\n'))));
        }
        m_catalogo->setLanguage(QStringLiteral("pt"));
        QCOMPARE(linha("Notifications", "pref:ShortcutNotifications").value(QStringLiteral("name")).toString(),
                 QStringLiteral("Meta+N abre as notificações da ilha"));
        QVERIFY(motivo("pref:DndSilent")
                    .startsWith(QStringLiteral("Precisa de “A ilha cuida das notificações e dos sons (as do Plasma ficam quietas)” ligado")));
        // A busca acha pelo texto novo.
        QVERIFY(ids(m_catalogo->rows(QString(), QStringLiteral("gerenciador de arquivos"))).contains(QStringLiteral("pref:ActionExplorer")));
    }

    void osIdiomasSemTextosFicamEsmaecidosNaEscolha()
    {
        const QVariantList idiomas = linha("General", "choice:Language").value(QStringLiteral("options")).toList();
        QCOMPARE(idiomas.size(), 9);
        for (int valor : {0, 1, 2})
            QVERIFY(!idiomas.at(valor).toMap().value(QStringLiteral("disabled")).toBool());
        for (int valor = 3; valor < 9; ++valor)
            QVERIFY(idiomas.at(valor).toMap().value(QStringLiteral("disabled")).toBool());
    }

    void asSecoesComRotuloAbremComOTituloDelas()
    {
        const QVariantList geral = m_catalogo->rows(QStringLiteral("General"), QString());
        // No topo, o lugar da prévia da ilha (abas que alteram a ilha); depois o rótulo.
        QCOMPARE(geral.at(0).toMap().value(QStringLiteral("id")).toString(), QStringLiteral("order:0"));
        QCOMPARE(geral.at(1).toMap().value(QStringLiteral("kind")).toString(), QStringLiteral("label"));
        QCOMPARE(geral.at(1).toMap().value(QStringLiteral("name")).toString(), QStringLiteral("Perfis"));
        QVERIFY(!ids(m_catalogo->rows(QStringLiteral("Logs"), QString())).contains(QStringLiteral("order:0")));
    }

    void aBuscaAchaOpcoesDeTodasAsAbas()
    {
        // "Segundos" está em Relógio e calendário; a busca não depende da aba aberta.
        const QStringList achadas = ids(m_catalogo->rows(QStringLiteral("General"), QStringLiteral("segundos")));
        QVERIFY(achadas.contains(QStringLiteral("pref:ClockSeconds")));
        // "entalhe" aparece em opções de Estilo e de outras abas.
        QSet<QString> abas;
        for (const QVariant &l : m_catalogo->rows(QStringLiteral("General"), QStringLiteral("ENTALHE")))
            if (l.toMap().contains(QStringLiteral("tab")))
                abas.insert(l.toMap().value(QStringLiteral("tab")).toString());
        QVERIFY2(abas.size() >= 2, qPrintable(QStringList(abas.values()).join(QLatin1Char(' '))));
        QVERIFY(m_catalogo->rows(QStringLiteral("General"), QStringLiteral("xyzzy não existe")).isEmpty());
    }

    void aBuscaNaoMostraMonitoresComUmaTela()
    {
        QVERIFY(!ids(m_catalogo->rows(QString(), QStringLiteral("monitor"))).contains(QStringLiteral("monitors:0")));
    }

    // --- Valores ---

    void aChaveLeEGravaZeroOuUmNaChaveDoMod()
    {
        QCOMPARE(m_catalogo->value(QStringLiteral("pref:ClockSeconds")), QVariant(false)); // -1 vale desligado
        m_catalogo->setValue(QStringLiteral("pref:ClockSeconds"), true);
        QCOMPARE(guardado("clockSeconds"), QVariant(1));
        m_catalogo->setValue(QStringLiteral("pref:ClockSeconds"), false);
        QCOMPARE(guardado("clockSeconds"), QVariant(0));
    }

    void escolhaEControleDeslizanteGravamOValor()
    {
        m_catalogo->setValue(QStringLiteral("style:0"), 2);
        QCOMPARE(guardado("islandBar"), QVariant(2));
        m_catalogo->setValue(QStringLiteral("slider:6"), 120);
        QCOMPARE(guardado("islandNotchCurve"), QVariant(120));
        QCOMPARE(m_catalogo->value(QStringLiteral("slider:6")), QVariant(120));
    }

    void oControleDeslizanteNaoPassaDaFaixa()
    {
        m_catalogo->setValue(QStringLiteral("slider:6"), 900);
        QCOMPARE(guardado("islandNotchCurve"), QVariant(200));
    }

    void umaOpcaoAindaNaoDisponivelJaGravaOValorPelaMesmaVia()
    {
        // Controle deslizante esmaecido continua se movendo, valendo para depois (mod, 45973).
        QVariantMap achado;
        QString id;
        for (const QVariant &aba : m_catalogo->tabs())
            for (const QVariant &l : m_catalogo->rows(aba.toMap().value(QStringLiteral("id")).toString(), QString())) {
                const QVariantMap m = l.toMap();
                if (m.value(QStringLiteral("control")).toString() == QLatin1String("slider")
                    && !m_catalogo->state(m.value(QStringLiteral("id")).toString()).value(QStringLiteral("available")).toBool())
                    id = m.value(QStringLiteral("id")).toString(), achado = m;
            }
        if (id.isEmpty())
            QSKIP("nenhum controle deslizante indisponível no catálogo");
        m_catalogo->setValue(id, achado.value(QStringLiteral("min")));
        QCOMPARE(m_catalogo->value(id), achado.value(QStringLiteral("min")));
    }

    void osEntalhesGuardamUmaEscolhaPorEstilo()
    {
        m_catalogo->setValue(QStringLiteral("choice:Notches"), 2); // estilo Ilha
        QCOMPARE(guardado("islandPillNotches"), QVariant(2));
        QCOMPARE(guardado("islandNotches"), QVariant(0));
        m_catalogo->setValue(QStringLiteral("style:0"), 2); // estilo Fixo
        QCOMPARE(m_catalogo->value(QStringLiteral("choice:Notches")), QVariant(0));
        m_catalogo->setValue(QStringLiteral("choice:Notches"), 3);
        QCOMPARE(guardado("islandNotches"), QVariant(3));
        QCOMPARE(guardado("islandPillNotches"), QVariant(2));
    }

    // animationsIsland = 1 + ligado + nível × 2 + quadros × 8 + velocidade × 32 (mod, 2986-2994).
    void asAnimacoesFicamEmUmValorEmpacotadoComoNoMod()
    {
        QCOMPARE(m_catalogo->value(QStringLiteral("pref:Animations")), QVariant(true));
        QCOMPARE(m_catalogo->value(QStringLiteral("slider:2")), QVariant(125));
        QCOMPARE(m_catalogo->value(QStringLiteral("choice:AnimationLevel")), QVariant(0));

        m_catalogo->setValue(QStringLiteral("slider:2"), 150);
        QCOMPARE(guardado("animationsIsland"), QVariant(1 + 1 + 150 * 32));
        m_catalogo->setValue(QStringLiteral("choice:AnimationLevel"), 2);
        m_catalogo->setValue(QStringLiteral("choice:FrameRate"), 1);
        m_catalogo->setValue(QStringLiteral("pref:Animations"), false);
        QCOMPARE(guardado("animationsIsland"), QVariant(1 + 0 + 2 * 2 + 1 * 8 + 150 * 32));
        QCOMPARE(m_catalogo->value(QStringLiteral("slider:2")), QVariant(150));
        QCOMPARE(m_catalogo->value(QStringLiteral("choice:FrameRate")), QVariant(1));
    }

    void mudarOArquivoPorForaAvisaAJanela()
    {
        QSignalSpy mudou(m_catalogo.get(), &OptionsCatalog::revisionChanged);
        guarda("clockSeconds", 1);
        QCOMPARE(mudou.count(), 1);
        QCOMPARE(m_catalogo->value(QStringLiteral("pref:ClockSeconds")), QVariant(true));
    }

    // --- Opções esmaecidas ---

    void opcaoForaDoNucleoFicaEsmaecidaComEsseMotivo()
    {
        int aindaNao = 0, semEquivalente = 0;
        for (const QVariant &aba : m_catalogo->tabs())
            for (const QVariant &l : m_catalogo->rows(aba.toMap().value(QStringLiteral("id")).toString(), QString())) {
                const QVariantMap e = m_catalogo->state(l.toMap().value(QStringLiteral("id")).toString());
                if (e.value(QStringLiteral("reason")).toString() == QStringLiteral("Ainda não disponível")) {
                    QVERIFY(e.value(QStringLiteral("dimmed")).toBool());
                    ++aindaNao;
                }
                if (e.value(QStringLiteral("reason")).toString() == QStringLiteral("Sem equivalente no Plasma")) {
                    QVERIFY(e.value(QStringLiteral("dimmed")).toBool());
                    ++semEquivalente;
                }
            }
        // Contagens do levantamento (tarefa 01), menos as duas da ilha cuidando das notificações
        // (tarefa 22), que esmaecem só enquanto o Plasma é o dono; o aviso das novidades
        // (issue 62), as quatro do clima (issue 64), as cinco do timer (issue 63), as anotações
        // (issue 67), as tarefas (issue 68), as sete das letras (issue 65), as oito do visualizador
        // (issue 66), os atalhos para lembrar (issue 69), as pastas e lugares (issue 70), as duas
        // da prateleira (issue 71), as duas dos papéis de parede (issue 72), as duas dos pendrives
        // (issue 73) as duas das áreas de trabalho virtuais (issue 75), as duas da lixeira (issue 74),
        // as duas dos relógios de outras cidades (issue 78), a do idioma do teclado (issue 76), a dos indicadores
        // de privacidade (issue 77), as sete da pílula como barra de progresso (issue 79) o anel da bateria (issue 80) e o lançador de apps (issue 83) e as três do uso de IA (issue 82) e os comandos (issue 84) e as quatro do uso do processador, da memória e da rede (issue 81) já existem. e a das atualizações (issue 85) e o balão do copiado (issue 88) e as cinco do mosaico do KWin no lugar do komorebi (issue 86)
        // e as oito do botão de energia (issue 87): do mod, nenhuma ficou para depois; as da aba Dock
        // (decisão 0008) também já têm todas quem as leia.
        QCOMPARE(aindaNao, 0);
        QCOMPARE(semEquivalente, 8);
    }

    void quaisOpcoesFicamEsmaecidasParaCadaConjuntoDeValores_data()
    {
        QTest::addColumn<QVariantMap>("valores");
        QTest::addColumn<QString>("opcao");
        QTest::addColumn<bool>("esmaecida");
        QTest::addColumn<QString>("motivo");

        const QString precisa = QStringLiteral("Precisa dos entalhes (estilo Fixa)  › o que mudar");
        QTest::newRow("padrão: sem entalhes, as curvas esmaecem")
            << QVariantMap{} << "slider:6" << true << precisa;
        QTest::newRow("Fixo com entalhes: curvas livres")
            << QVariantMap{{"islandBar", 2}, {"islandNotches", 1}} << "slider:6" << false << QString();
        QTest::newRow("Ilha com entalhes da Ilha: curvas livres")
            << QVariantMap{{"islandPillNotches", 3}} << "slider:6" << false << QString();
        QTest::newRow("Fixo só com os entalhes da Ilha: esmaecem")
            << QVariantMap{{"islandBar", 2}, {"islandPillNotches", 3}} << "slider:6" << true << precisa;
        QTest::newRow("Barra nunca tem entalhes")
            << QVariantMap{{"islandBar", 1}, {"islandNotches", 1}, {"islandPillNotches", 1}}
            << "pref:NotchEach" << true << precisa;
        QTest::newRow("barra transparente fora da Barra")
            << QVariantMap{} << "pref:BarClear" << true
            << QStringLiteral("Só no estilo Barra  › o que mudar");
        QTest::newRow("barra transparente na Barra")
            << QVariantMap{{"islandBar", 1}} << "pref:BarClear" << false << QString();
    }
    void quaisOpcoesFicamEsmaecidasParaCadaConjuntoDeValores()
    {
        QFETCH(QVariantMap, valores);
        QFETCH(QString, opcao);
        QFETCH(bool, esmaecida);
        QFETCH(QString, motivo);
        for (auto v = valores.begin(); v != valores.end(); ++v)
            m_opcoes->setValue(v.key(), v.value());
        const QVariantMap e = m_catalogo->state(opcao);
        QCOMPARE(e.value(QStringLiteral("dimmed")).toBool(), esmaecida);
        QCOMPARE(e.value(QStringLiteral("reason")).toString(), motivo);
    }

    void umFatoDoSistemaEsmaeceSemNadaAMudar()
    {
        QVERIFY(!esmaecida("shortcut:0") || motivo("shortcut:0").startsWith(QStringLiteral("Precisa")));
        m_catalogo->setFact(QStringLiteral("otherIsland"), true);
        QVERIFY(esmaecida("shortcut:0"));
        QCOMPARE(motivo("shortcut:0"), QStringLiteral("Só na ilha principal: mude nas configurações dela"));
    }

    // --- "Sim, mudar" ---

    void oQueAOpcaoPrecisaEListadoAntesDeMudarQualquerCoisa()
    {
        const QVariantMap precisa = m_catalogo->needs(QStringLiteral("pref:NotchEach"));
        QCOMPARE(precisa.value(QStringLiteral("title")).toString(),
                 QStringLiteral("Para usar “Esconder cada entalhe sozinho (não todos juntos)”, mude:"));
        QCOMPARE(precisa.value(QStringLiteral("changes")).toStringList(),
                 QStringList({QStringLiteral("“Entalhes”: %1").arg(
                                  linha("Style", "choice:Notches").value(QStringLiteral("options")).toList().at(1).toMap().value(QStringLiteral("text")).toString()),
                              QStringLiteral("Ligar “Esconder cada entalhe sozinho (não todos juntos)”")}));
        QVERIFY(precisa.value(QStringLiteral("complete")).toBool());
        // Nada foi gravado.
        QCOMPARE(guardado("islandPillNotches"), QVariant(0));
        QCOMPARE(guardado("islandNotchEach"), QVariant(0));
    }

    void simMudarLigaDeUmaVezOQueAOpcaoPrecisaEElaMesma()
    {
        m_catalogo->applyNeeds(QStringLiteral("pref:NotchEach"));
        // Estilo Ilha: o primeiro valor experimentado (1) nos entalhes da Ilha.
        QCOMPARE(guardado("islandPillNotches"), QVariant(1));
        QCOMPARE(guardado("islandNotches"), QVariant(0));
        QCOMPARE(guardado("islandNotchEach"), QVariant(1));
        QVERIFY(!esmaecida("pref:NotchEach"));
        QCOMPARE(m_catalogo->restoreOption(), QStringLiteral("pref:NotchEach"));
    }

    void simMudarExperimentaOsEstilosNaOrdemDoMod()
    {
        m_catalogo->applyNeeds(QStringLiteral("pref:BarClear"));
        QCOMPARE(guardado("islandBar"), QVariant(1)); // 0 é o atual, 2 não resolve, 1 resolve
        QVERIFY(!esmaecida("pref:BarClear"));
        QCOMPARE(m_catalogo->value(QStringLiteral("pref:BarClear")), QVariant(true));
    }

    // "Transparente só na área de trabalho" pede "Barra transparente"; fora do estilo
    // Barra isso não basta, e o mod para em vez de mudar a mesma opção duas vezes.
    void simMudarParaQuandoAMesmaOpcaoSeriaMudadaDuasVezes()
    {
        const QVariantMap precisa = m_catalogo->needs(QStringLiteral("pref:BarClearDesktop"));
        QCOMPARE(precisa.value(QStringLiteral("changes")).toStringList(),
                 QStringList({QStringLiteral("Ligar “Barra transparente”")}));
        QVERIFY(!precisa.value(QStringLiteral("complete")).toBool());
        m_catalogo->applyNeeds(QStringLiteral("pref:BarClearDesktop"));
        QCOMPARE(guardado("islandBar"), QVariant(0));
        QCOMPARE(guardado("islandBarClear"), QVariant(1));
        QCOMPARE(guardado("islandBarClearDesktop"), QVariant(0));
    }

    void naBarraSimMudarLigaOQueFaltaEAPropriaOpcao()
    {
        guarda("islandBar", 1);
        m_catalogo->applyNeeds(QStringLiteral("pref:BarClearDesktop"));
        QCOMPARE(guardado("islandBarClear"), QVariant(1));
        QCOMPARE(guardado("islandBarClearDesktop"), QVariant(1));
    }

    void restaurarOQueMudouDesfazDaUltimaParaAPrimeira()
    {
        m_catalogo->applyNeeds(QStringLiteral("pref:BarClear"));
        QCOMPARE(guardado("islandBar"), QVariant(1));
        m_catalogo->restoreNeeds();
        QCOMPARE(guardado("islandBar"), QVariant(0));
        QCOMPARE(guardado("islandBarClear"), QVariant(0));
        QCOMPARE(m_catalogo->restoreOption(), QString());
    }

    void restaurarPulaOQueFoiMudadoDeNovoDesdeEntao()
    {
        m_catalogo->applyNeeds(QStringLiteral("pref:NotchEach"));
        m_catalogo->setValue(QStringLiteral("choice:Notches"), 3); // o usuário mexeu depois
        m_catalogo->restoreNeeds();
        QCOMPARE(guardado("islandPillNotches"), QVariant(3));
        QCOMPARE(guardado("islandNotchEach"), QVariant(0));
    }

    void opcaoIndisponivelNaoOfereceSimMudar()
    {
        QString id;
        for (const QVariant &l : m_catalogo->rows(QString(), QStringLiteral("a")))
            if (m_catalogo->state(l.toMap().value(QStringLiteral("id")).toString()).value(QStringLiteral("reason")).toString()
                == QStringLiteral("Sem equivalente no Plasma")) { // nenhuma ficou "Ainda não disponível" (issue 87)
                id = l.toMap().value(QStringLiteral("id")).toString();
                break;
            }
        QVERIFY(!id.isEmpty());
        const QVariantMap precisa = m_catalogo->needs(id);
        QVERIFY(precisa.value(QStringLiteral("changes")).toStringList().isEmpty());
        QVERIFY(!precisa.value(QStringLiteral("canChange")).toBool());
        const QByteArray antes = [this] { QFile f(m_arquivo); return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray(); }();
        m_catalogo->applyNeeds(id);
        const QByteArray depois = [this] { QFile f(m_arquivo); return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray(); }();
        QCOMPARE(depois, antes);
    }

    // Toda referência das regras do catálogo resolve: nenhuma opção fica esmaecida
    // "por engano" por causa de um nome que o catálogo não conhece.
    void todasAsRegrasDoCatalogoResolvem()
    {
        QCOMPARE(m_catalogo->unresolvedReferences(), QStringList());
    }
    // --- Aba Posição ---

    // Mod (82773, 90192): nove pontos, que gravam placeX e placeY em milésimos.
    void aGradeDePosicaoGravaOLugarDaPilula()
    {
        QCOMPARE(linha("Place", "place:0").value(QStringLiteral("control")).toString(), QStringLiteral("place"));
        QCOMPARE(m_catalogo->value(QStringLiteral("place:0")).toPointF(), QPointF(0.5, 0));
        m_catalogo->setValue(QStringLiteral("place:0"), 8); // canto de baixo, à direita
        QCOMPARE(guardado("placeX"), QVariant(1000));
        QCOMPARE(guardado("placeY"), QVariant(1000));
        m_catalogo->setValue(QStringLiteral("place:0"), 3); // meio da lateral esquerda
        QCOMPARE(m_catalogo->value(QStringLiteral("place:0")).toPointF(), QPointF(0, 0.5));
    }

    // Mod (78977): com a Barra ou os entalhes a grade não responde, e o nome diz por quê.
    void aPosicaoFicaEsmaecidaComABarraOuComEntalhesEDizPorQue()
    {
        QVERIFY(!esmaecida("place:0"));
        QVERIFY(!esmaecida("slider:1"));
        guarda("islandBar", 1);
        QVERIFY(esmaecida("place:0"));
        QCOMPARE(motivo("place:0"), QStringLiteral("A barra fica no topo"));
        QVERIFY(motivo("slider:1").startsWith(QStringLiteral("Desligado no estilo barra")));
        guarda("islandBar", 0);
        guarda("islandPillNotches", 2);
        QVERIFY(esmaecida("place:0"));
        QCOMPARE(motivo("place:0"), QStringLiteral("Os entalhes ficam no topo"));
        QVERIFY(esmaecida("slider:1"));
        QVERIFY(esmaecida("pref:FreeDrag"));
        QVERIFY(esmaecida("appPlaces:0"));
        // Esmaecida, a grade não grava.
        m_catalogo->setValue(QStringLiteral("place:0"), 8);
        QCOMPARE(guardado("placeX"), QVariant(500));
    }
    // Mod, a vista AppPlaces (82946, 90355-90486): os apps usados há pouco entram na lista;
    // cada um tem a sua grade, os seus ícones e o seu relógio, e sai com um clique.
    void osLugaresPorAppSeEditamNaLinhaDaAbaPosicao()
    {
        QCOMPARE(linha("Place", "appPlaces:0").value(QStringLiteral("control")).toString(), QStringLiteral("appPlaces"));
        for (const char *app : {"firefox", "ilha", "", "org.kde.kate", "firefox"})
            m_catalogo->noteForegroundApp(QString::fromLatin1(app));
        QCOMPARE(m_catalogo->recentApps(), (QStringList{QStringLiteral("firefox"), QStringLiteral("org.kde.kate")}));

        // Mod 90478: os grupos desligados para todos começam escondidos no app (aqui o volume, o uso e as
        // anotações); os ligados, não.
        guarda("islandVolume", 0);
        guarda("islandNotes", 0);
        guarda("islandTray", 1);
        m_catalogo->addAppPlace(QStringLiteral("org.kde.kate"));
        auto lugar = [this] { return parseAppPlaces(guardado("appPlaces").toString()).value(0); };
        QVERIFY(lugar().own());
        QVERIFY(lugar().hides(3) && lugar().hides(9) && lugar().hides(12));
        QVERIFY(!lugar().hides(1) && !lugar().hides(5));
        QCOMPARE(m_catalogo->recentApps(), QStringList{QStringLiteral("firefox")});
        auto chip = [this](int grupo) {
            for (const QVariant &c : m_catalogo->appPlaces().value(0).toMap().value(QStringLiteral("chips")).toList())
                if (c.toMap().value(QStringLiteral("group")).toInt() == grupo)
                    return c.toMap();
            return QVariantMap();
        };
        QVariantMap kate = m_catalogo->appPlaces().value(0).toMap();
        QCOMPARE(kate.value(QStringLiteral("app")).toString(), QStringLiteral("org.kde.kate"));
        QCOMPARE(kate.value(QStringLiteral("place")).toPointF(), QPointF(0.5, 0));
        QCOMPARE(chip(3).value(QStringLiteral("on")).toBool(), false);
        QCOMPARE(chip(9).value(QStringLiteral("on")).toBool(), false); // o uso, como no mod
        QCOMPARE(chip(12).value(QStringLiteral("name")).toString(), QStringLiteral("Botão de anotações"));
        QCOMPARE(chip(5).value(QStringLiteral("on")).toBool(), true);
        QCOMPARE(chip(1).value(QStringLiteral("on")).toBool(), true);

        m_catalogo->setAppPlace(0, 6); // canto de baixo, à esquerda
        m_catalogo->toggleAppGroup(0, 3); // o volume volta para ele
        m_catalogo->toggleAppGroup(0, 9); // e o uso
        // As partes do relógio partem das de todos (dia da semana e dia e mês: 6), mais os segundos.
        m_catalogo->toggleAppClock(0, 0);
        QCOMPARE(lugar().x, 0);
        QCOMPARE(lugar().y, 1000);
        QVERIFY(!lugar().hides(3) && !lugar().hides(9) && lugar().hides(12));
        QCOMPARE(lugar().number(QLatin1Char('c')), 7);
        QCOMPARE(chip(3).value(QStringLiteral("on")).toBool(), true);
        QCOMPARE(chip(9).value(QStringLiteral("on")).toBool(), true);
        kate = m_catalogo->appPlaces().value(0).toMap();
        QCOMPARE(kate.value(QStringLiteral("seconds")).toBool(), true);
        QCOMPARE(kate.value(QStringLiteral("year")).toBool(), false);

        // Mod 81033: o primeiro clique de um app só com "h" parte dos grupos desligados para todos.
        m_catalogo->removeAppPlace(0);
        guarda("appPlaces", QStringLiteral("500\t0\th0\torg.kde.kate\n"));
        QVERIFY(!lugar().own());
        QCOMPARE(chip(12).value(QStringLiteral("on")).toBool(), false); // desligado para todos, sem ícones próprios
        m_catalogo->toggleAppGroup(0, 1);
        QVERIFY(lugar().own() && lugar().hides(1) && lugar().hides(12));

        m_catalogo->removeAppPlace(0);
        QCOMPARE(guardado("appPlaces"), QVariant(QString()));
    }

    // Mod, AppPlacesKey (44083) e AppPlaceKeepsSpot (44092): cada estilo tem a sua lista, e só a do
    // estilo Ilha tem lugar, borda e tamanho.
    void cadaEstiloTemASuaListaDeApps()
    {
        QVERIFY(!esmaecida("appPlaces:0"));
        QCOMPARE(m_catalogo->appPlacesTitle(), QStringLiteral("Posição e ícones por app (0)"));
        m_catalogo->addAppPlace(QStringLiteral("kate"));
        QVERIFY(m_catalogo->appPlaces().value(0).toMap().value(QStringLiteral("spot")).toBool());
        guarda("islandBar", 2);
        QVERIFY(!esmaecida("appPlaces:0"));
        QCOMPARE(m_catalogo->appPlacesTitle(), QStringLiteral("Ícones por app (estilo Fixo) (0)"));
        QCOMPARE(m_catalogo->appPlaces().size(), 0);
        m_catalogo->addAppPlace(QStringLiteral("dolphin"));
        QVERIFY(!guardado("appPlacesFixed").toString().isEmpty());
        QVERIFY(!m_catalogo->appPlaces().value(0).toMap().value(QStringLiteral("spot")).toBool());
        m_catalogo->setAppGap(0, 10); // sem lugar no estilo Fixo
        QVERIFY(!guardado("appPlacesFixed").toString().contains(QLatin1String("g10")));
        guarda("islandBar", 1);
        QCOMPARE(m_catalogo->appPlacesTitle(), QStringLiteral("Ícones por app (Barra) (0)"));
        QCOMPARE(guardado("appPlaces").toString().count(QLatin1Char('\n')), 1);
    }
    // Mod 90370-90396 e 44166-44213: a mídia, o relógio no meio, a borda, o tamanho e a ordem do app, e o
    // "k" (quantos grupos havia) que faz os grupos novos seguirem o de todos.
    void oRestoDoLugarPorAppSeEditaEGuardaNoFormatoDoMod()
    {
        guarda("mediaButtons", 1);
        guarda("mediaTitle", 0);
        guarda("islandOrder", QString());
        m_catalogo->addAppPlace(QStringLiteral("kate"));
        auto lugar = [this] { return parseAppPlaces(guardado("appPlaces").toString()).value(0); };
        auto app = [this] { return m_catalogo->appPlaces().value(0).toMap(); };
        QCOMPARE(lugar().known(), 62);
        m_catalogo->toggleAppMedia(0, 0); // os botões saem, partindo dos de todos (1)
        m_catalogo->toggleAppMedia(0, 1);
        QCOMPARE(lugar().media(), 2);
        QVERIFY(!app().value(QStringLiteral("mediaButtons")).toBool() && app().value(QStringLiteral("mediaTitle")).toBool());
        m_catalogo->toggleAppClockCenter(0);
        QCOMPARE(lugar().center(), 1);
        m_catalogo->setAppGap(0, 20);
        m_catalogo->setAppSize(0, 130);
        QCOMPARE(lugar().gap(), 20);
        QCOMPARE(lugar().size(), 130);
        QVERIFY(app().value(QStringLiteral("gapOwn")).toBool());
        m_catalogo->setAppGap(0, -1);
        QCOMPARE(lugar().gap(), -1);
        // A ordem: o primeiro item à mostra troca com o seguinte; "Ordem de todos" a apaga.
        const QVariantList antes = app().value(QStringLiteral("order")).toList();
        QVERIFY(antes.size() > 2);
        const int primeiro = antes.at(0).toMap().value(QStringLiteral("group")).toInt();
        const int segundo = antes.at(1).toMap().value(QStringLiteral("group")).toInt();
        m_catalogo->moveAppItem(0, primeiro, 1);
        QCOMPARE(app().value(QStringLiteral("order")).toList().at(1).toMap().value(QStringLiteral("group")).toInt(), primeiro);
        QCOMPARE(app().value(QStringLiteral("order")).toList().at(0).toMap().value(QStringLiteral("group")).toInt(), segundo);
        QVERIFY(app().value(QStringLiteral("ownOrder")).toBool());
        m_catalogo->resetAppOrder(0);
        QVERIFY(lugar().order().isEmpty());
    }
    // Mod 44207-44213 e 44266-44276: um texto guardado antes do "k" (sem ele) e com os ícones escolhidos
    // faz os grupos de depois do 45 (ou do 55) seguirem o que está ligado para todos.
    void umTextoAntigoSemKLeEOsGruposNovosSeguemOsDeTodos()
    {
        guarda("islandNetSpeed", 0); // grupo 45
        guarda("islandLauncher", 1); // grupo 61
        guarda("appPlaces", QStringLiteral("500\t0\ta8\tkate\n500\t0\th0\tdolphin\n"));
        const AppPlace kate = loadAppPlaces(guardado("appPlaces").toString(),
                                            [this](const char *k) { return guardado(k).toInt(); }).value(0);
        QCOMPARE(parseAppPlaces(guardado("appPlaces").toString()).value(0).known(), 45);
        QVERIFY(kate.hides(3) && kate.hides(45) && !kate.hides(61) && !kate.hides(1));
        QCOMPARE(kate.known(), 62);
        // O que não é "a" fica como está.
        QVERIFY(!loadAppPlaces(guardado("appPlaces").toString(), [this](const char *k) { return guardado(k).toInt(); })
                     .value(1).hides(45));
        // Pela aba, o app aparece com o grupo novo apagado.
        for (const QVariant &c : m_catalogo->appPlaces().value(0).toMap().value(QStringLiteral("chips")).toList())
            if (c.toMap().value(QStringLiteral("group")).toInt() == 45)
                QVERIFY(!c.toMap().value(QStringLiteral("on")).toBool());
    }
    // --- Assistente de configuração (mod: SetupShows e SetupLines, 86218-86405) ---

    void cadaPassoDoAssistenteMostraOSeuTextoESuasOpcoes()
    {
        QCOMPARE(idsDoPasso(0), QStringList({"setup:0"}));
        QVERIFY(textoDoPasso(0).startsWith(QStringLiteral("Boas-vindas à Ilha\n")));
        QCOMPARE(idsDoPasso(1), QStringList({"setup:0", "choice:SetupStyle"}));
        QVERIFY(textoDoPasso(1).startsWith(QStringLiteral("Estilo\n")));
        QVERIFY(textoDoPasso(1).contains(QStringLiteral("Mais opções em: Estilo, Posição")));
        QCOMPARE(idsDoPasso(2), QStringList({"setup:0", "choice:SetupItems"}));
        QCOMPARE(idsDoPasso(3), QStringList({"setup:0", "choice:SetupHide", "pref:ShortcutNotifications",
                                             "pref:ShortcutControl", "pref:Banner", "pref:HideWindowsBanners"}));
        QCOMPARE(idsDoPasso(4), QStringList({"setup:0", "choice:SetupTheme", "pref:WindowColor"}));
        QCOMPARE(idsDoPasso(5), QStringList({"setup:0"}));
        QVERIFY(textoDoPasso(5).startsWith(QStringLiteral("Tudo pronto\n")));
        // A busca não acha as linhas do assistente.
        QVERIFY(!ids(m_catalogo->rows(QString(), QStringLiteral("Itens na pílula"))).contains("choice:SetupItems"));
    }

    void oUltimoPassoResumeOQueFoiEscolhido()
    {
        guarda("islandBar", 1);
        guarda("islandAutoHide", 1);
        guarda("islandHideWhen", 1);
        const QString resumo = textoDoPasso(5);
        QVERIFY2(resumo.contains(QStringLiteral("Estilo: Barra")), qPrintable(resumo));
        QVERIFY2(resumo.contains(QStringLiteral("Esconder: Uma linha com uma janela maximizada")), qPrintable(resumo));
        QVERIFY2(resumo.contains(QStringLiteral("Concluir mantém tudo isso; Cancelar volta o que havia antes")),
                 qPrintable(resumo));
        // As cores com o nome que o passo deu (o mod diz "Preto" aqui); fora dele, o da aba Aparência.
        QVERIFY2(resumo.contains(QStringLiteral("Cores: Escuro")), qPrintable(resumo));
        guarda("islandTheme", 1);
        QVERIFY2(textoDoPasso(5).contains(QStringLiteral("Cores: Grafite")), qPrintable(textoDoPasso(5)));
    }

    void osConjuntosDeItensLigamOsDelesEDesligamOsOutros()
    {
        const QVariant comoVeio = m_catalogo->value(QStringLiteral("choice:SetupItems"));
        QCOMPARE(comoVeio.toInt(), 3); // os padrões não batem com nenhum conjunto: "Manter como está"
        m_catalogo->startSetup();
        m_catalogo->setValue(QStringLiteral("choice:SetupItems"), 0);
        QCOMPARE(guardado("islandClock").toInt(), 1);
        QCOMPARE(guardado("islandMedia").toInt(), 1);
        QCOMPARE(guardado("islandApps").toInt(), 0);
        QCOMPARE(guardado("islandUsbDrives").toInt(), 0);
        QCOMPARE(m_catalogo->value(QStringLiteral("choice:SetupItems")).toInt(), 0);
        m_catalogo->setValue(QStringLiteral("choice:SetupItems"), 1);
        QCOMPARE(guardado("islandApps").toInt(), 1);
        QCOMPARE(guardado("islandBrightness").toInt(), 0);
        QCOMPARE(m_catalogo->value(QStringLiteral("choice:SetupItems")).toInt(), 1);
        // "Manter como está": os itens como o assistente os achou.
        m_catalogo->setValue(QStringLiteral("choice:SetupItems"), 3);
        QCOMPARE(guardado("islandUsbDrives").toInt(), 1);
        QCOMPARE(guardado("islandApps").toInt(), 1);
        QCOMPARE(m_catalogo->value(QStringLiteral("choice:SetupItems")).toInt(), 3);
    }

    void esconderGravaALinhaEQuando()
    {
        m_catalogo->setValue(QStringLiteral("choice:SetupHide"), 2);
        QCOMPARE(guardado("islandAutoHide").toInt(), 1);
        QCOMPARE(guardado("islandHideWhen").toInt(), 1);
        QCOMPARE(m_catalogo->value(QStringLiteral("choice:SetupHide")).toInt(), 2);
        m_catalogo->setValue(QStringLiteral("choice:SetupHide"), 0);
        QCOMPARE(guardado("islandAutoHide").toInt(), 0);
        QCOMPARE(m_catalogo->value(QStringLiteral("choice:SetupHide")).toInt(), 0);
    }

    void aLinhaComJanelaMaximizadaSoApareceNoEstiloIlhaSemEntalhes()
    {
        auto valores = [this] {
            QList<int> lista;
            for (const QVariant &linha : m_catalogo->setupRows(3))
                if (linha.toMap().value(QStringLiteral("id")) == QLatin1String("choice:SetupHide"))
                    for (const QVariant &o : linha.toMap().value(QStringLiteral("options")).toList())
                        lista << o.toMap().value(QStringLiteral("value")).toInt();
            return lista;
        };
        QCOMPARE(valores(), QList<int>({0, 1, 2}));
        guarda("islandPillNotches", 1);
        QCOMPARE(valores(), QList<int>({0, 1}));
        guarda("islandPillNotches", 0);
        guarda("islandBar", 2);
        QCOMPARE(valores(), QList<int>({0, 1}));
    }

    void cancelarVoltaOQueHaviaEConcluirMantem()
    {
        QVERIFY(m_catalogo->setupPending());
        m_catalogo->startSetup();
        m_catalogo->setValue(QStringLiteral("choice:SetupStyle"), 1);
        m_catalogo->setValue(QStringLiteral("choice:SetupTheme"), 2);
        m_catalogo->finishSetup(true);
        QCOMPARE(guardado("islandBar").toInt(), 0);
        QCOMPARE(guardado("islandTheme").toInt(), 0);
        // Terminado de um jeito ou de outro, ele não abre mais sozinho.
        QVERIFY(!m_catalogo->setupPending());

        m_catalogo->startSetup();
        m_catalogo->setValue(QStringLiteral("choice:SetupStyle"), 1);
        m_catalogo->finishSetup(false);
        QCOMPARE(guardado("islandBar").toInt(), 1);
    }

    // Issue 131: o assistente não abre sozinho e pode ficar por fazer para sempre; ele não segura
    // mais o aviso das novidades de uma versão nova.
    void oAssistentePorFazerNaoSeguraOAvisoDasNovidades()
    {
        QVERIFY(m_catalogo->setupPending());
        QVERIFY(!m_catalogo->takeWhatsNewNotice()); // primeira partida: só guarda a versão
        m_opcoes->setStoredText(QStringLiteral("whatsNewTold"), QStringLiteral("0.0.1"));
        QVERIFY(m_catalogo->takeWhatsNewNotice());
        QVERIFY(m_catalogo->setupPending());
    }

    // O aviso das novidades, uma vez por versão (mod: WhatsNewPending, 73693; ShowWhatsNewNotice,
    // 114317); na primeira partida, sem aviso.
    void oAvisoDasNovidadesVemUmaVezPorVersaoENuncaNaPrimeiraPartida()
    {
        // Primeira partida: nada de aviso, nem nesta versão depois do assistente.
        QVERIFY(m_catalogo->setupPending());
        QVERIFY(!m_catalogo->takeWhatsNewNotice());
        m_catalogo->finishSetup(false);
        QVERIFY(!m_catalogo->takeWhatsNewNotice());
        QCOMPARE(m_opcoes->storedText(QStringLiteral("whatsNewTold")), QStringLiteral(ILHA_VERSION));

        // Uma versão nova: o aviso vem uma vez, e a versão fica guardada no ilharc.
        m_opcoes->setStoredText(QStringLiteral("whatsNewTold"), QStringLiteral("0.0.1"));
        QVERIFY(m_catalogo->takeWhatsNewNotice());
        QVERIFY(!m_catalogo->takeWhatsNewNotice());
        QVERIFY(conteudoGuardado().contains("whatsNewTold=" ILHA_VERSION));

        // Desligado, não avisa nem guarda: religado, avisa a versão que não avisou.
        m_opcoes->setStoredText(QStringLiteral("whatsNewTold"), QStringLiteral("0.0.1"));
        m_catalogo->setValue(QStringLiteral("pref:WhatsNewNotice"), false);
        QVERIFY(!m_catalogo->takeWhatsNewNotice());
        QCOMPARE(m_opcoes->storedText(QStringLiteral("whatsNewTold")), QStringLiteral("0.0.1"));
        m_catalogo->setValue(QStringLiteral("pref:WhatsNewNotice"), true);
        QVERIFY(m_catalogo->takeWhatsNewNotice());
    }

    void oIdiomaDasNotasNaoEGuardadoEComecaNoDaIlha()
    {
        QCOMPARE(m_catalogo->value(QStringLiteral("choice:NotesLanguage")).toInt(), 1); // português
        m_catalogo->setLanguage(QStringLiteral("en"));
        QCOMPARE(m_catalogo->value(QStringLiteral("choice:NotesLanguage")).toInt(), 0);
        m_catalogo->setValue(QStringLiteral("choice:NotesLanguage"), 1);
        QCOMPARE(m_catalogo->value(QStringLiteral("choice:NotesLanguage")).toInt(), 1);
        QCOMPARE(m_catalogo->notesLanguage(), QStringLiteral("pt"));
        QVERIFY(!conteudoGuardado().contains("Notes"));
    }

    void asNovidadesTemUmCartaoPorVersaoDaIlhaNoIdiomaDasNotas()
    {
        const QVariantList linhas = m_catalogo->rows(QStringLiteral("WhatsNew"), QString());
        QCOMPARE(ids(linhas), QStringList({"pref:WhatsNewNotice", "choice:NotesLanguage", "whatsNew:0"}));
        const QVariantMap versao = linhas.last().toMap();
        QCOMPARE(versao.value(QStringLiteral("name")).toString(), QStringLiteral("Ilha 0.1.0"));
        QVERIFY(versao.value(QStringLiteral("description")).toString().contains(QStringLiteral("Primeira versão")));
        m_catalogo->setValue(QStringLiteral("choice:NotesLanguage"), 0);
        QVERIFY(m_catalogo->rows(QStringLiteral("WhatsNew"), QString()).last().toMap()
                    .value(QStringLiteral("description")).toString().contains(QStringLiteral("First version")));
        // Sem notas no idioma escolhido, as em inglês.
        m_catalogo->setValue(QStringLiteral("choice:NotesLanguage"), 3);
        QVERIFY(m_catalogo->rows(QStringLiteral("WhatsNew"), QString()).last().toMap()
                    .value(QStringLiteral("description")).toString().contains(QStringLiteral("First version")));
    }

    void oSobreMostraAVersaoALicencaEOCreditoEOsLinksAbrem()
    {
        const QVariantList linhas = m_catalogo->rows(QStringLiteral("About"), QString());
        // A Ilha do Gurim, o fork de que ela vem (Heber Freitas), o mod original e os links do autor dele.
        QCOMPARE(ids(linhas), QStringList({"about:0", "about:4", "about:1", "about:2", "about:3"}));
        const QVariantMap sobre = linhas.first().toMap();
        QCOMPARE(sobre.value(QStringLiteral("name")).toString(), QStringLiteral("Ilha do Gurim 0.2.0"));
        const QString licenca = sobre.value(QStringLiteral("description")).toString();
        QVERIFY2(licenca.contains(QStringLiteral("GPL-3.0")), qPrintable(licenca));
        QVERIFY(linhas.at(1).toMap().value(QStringLiteral("name")).toString().contains(QStringLiteral("Heber Freitas")));
        QVERIFY(linhas.at(1).toMap().value(QStringLiteral("url")).toString().isEmpty());
        const QVariantMap mod = linhas.at(2).toMap();
        QVERIFY(mod.value(QStringLiteral("name")).toString().contains(QStringLiteral("Mac Island & Dock, por caliberda")));
        QVERIFY(mod.value(QStringLiteral("description")).toString().contains(QStringLiteral("GPL-3.0")));
        QCOMPARE(mod.value(QStringLiteral("url")).toString(), QStringLiteral("https://island.caliberda.com.br"));
        QCOMPARE(linhas.at(3).toMap().value(QStringLiteral("url")).toString(), QStringLiteral("https://caliberda.com.br"));
        QCOMPARE(linhas.at(4).toMap().value(QStringLiteral("url")).toString(),
                 QStringLiteral("https://www.instagram.com/cesar.kali"));
    }
};

ILHA_TEST_MAIN(TesteCatalogoDeOpcoes)
#include "teste_catalogo_de_opcoes.moc"
