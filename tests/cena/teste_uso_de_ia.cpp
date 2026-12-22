// O uso de IA na ilha (mod: 62858-63832, o item em 105834, a cor em 109974, a dica em 110793 e o
// painel, 63518): as três opções (desligadas de saída para o item), o valor da pílula (o limite mais
// apertado com o tempo até recomeçar), as cores de aviso (amarelo de 70%, vermelho de 90%), o painel
// de cada agente com o que fazer sem limites, a linha que se copia, o minuto que passa, e a leitura
// só enquanto a opção está ligada. Com arquivos de mentira numa pasta temporária: o ~/.codex e o
// ~/.claude de verdade nunca são lidos, e a área de transferência é só um registro.
#include "aplicativo/ai_usage_binding.h"
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "modelo/island_model.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

class TesteUsoDeIa : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    static constexpr qint64 kAgora = 1790000000;
    static QVariantMap mapa(const QVariant &v) { return v.toMap(); }

    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        QString claude, sessoes;
        AiUsageFiles fonte;
        QStringList copiado;
        bool copiaFalha = false;
        Ilha(const QString &arquivo, const QString &base, int ligada = 1)
            : opcoes(arquivo, padroesDoMod())
            , claude(base + QStringLiteral("/dados/claude-status.json"))
            , sessoes(base + QStringLiteral("/codex/sessions"))
            , fonte([&] {
                AiUsageFiles::Options o;
                o.claudeFile = claude;
                o.codexSessions = sessoes;
                o.readDelayMs = 20;
                o.readGapMs = 40;
                return o;
            }())
        {
            opcoes.setValue(QStringLiteral("islandNetwork"), 0);
            opcoes.setValue(QStringLiteral("islandVolume"), 0);
            opcoes.setValue(QStringLiteral("islandAiUsage"), ligada);
            bindOptions(opcoes, modelo);
            bindAiUsage(fonte, modelo, [this](const QString &texto) {
                copiado << texto;
                return !copiaFalha;
            });
            modelo.aiUsage()->setClock([] { return kAgora; });
            modelo.aiUsage()->setLocale(QLocale(QLocale::Portuguese, QLocale::Brazil));
        }
        AiUsageModel *uso() { return modelo.aiUsage(); }
    };
    QString arquivoNovo()
    {
        static int n = 0;
        return m_pasta.filePath(QStringLiteral("ilharc%1").arg(++n));
    }
    QString baseNova()
    {
        static int n = 0;
        const QString p = m_pasta.filePath(QStringLiteral("base%1").arg(++n));
        QDir().mkpath(p);
        return p;
    }
    static AiUsage uso(double sessao, qint64 recomecaSessao, double semana = -1, qint64 recomecaSemana = 0, qint64 escrito = kAgora - 30)
    {
        AiUsage u;
        u.session = {sessao, recomecaSessao, 300};
        u.week = {semana, recomecaSemana, 10080};
        u.writtenAt = escrito;
        return u;
    }
    // Só o dono lê e escreve (o modo 0600): o Qt dá as bandas Owner e User juntas, por isso a máscara.
    static bool soDoDono(const QString &arquivo)
    {
        const QFileDevice::Permissions p = QFile(arquivo).permissions();
        const QFileDevice::Permissions outros = QFileDevice::ReadGroup | QFileDevice::WriteGroup | QFileDevice::ExeGroup
            | QFileDevice::ReadOther | QFileDevice::WriteOther | QFileDevice::ExeOther | QFileDevice::ExeOwner;
        return (p & QFileDevice::ReadOwner) && (p & QFileDevice::WriteOwner) && !(p & outros);
    }
    static void escreve(const QString &caminho, const QByteArray &texto)
    {
        QDir().mkpath(QFileInfo(caminho).absolutePath());
        QFile f(caminho);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(texto);
    }

private slots:
    // Mod 120784: o item desligado de saída; ligado, o robô fica mesmo sem nada lido, e o painel abre.
    void oItemVemComAOpcao()
    {
        Ilha desligada(arquivoNovo(), baseNova(), 0);
        QVERIFY(!desligada.modelo.items().contains(QStringLiteral("aiUsage")));
        desligada.modelo.clickItem(QStringLiteral("aiUsage"), 10);
        QCOMPARE(desligada.modelo.openPanel(), QString());
        desligada.opcoes.setValue(QStringLiteral("islandAiUsage"), 1);
        QVERIFY(desligada.modelo.items().contains(QStringLiteral("aiUsage")));
        QVERIFY(desligada.uso()->pill().isEmpty());
        desligada.modelo.clickItem(QStringLiteral("aiUsage"), 10);
        QCOMPARE(desligada.modelo.openPanel(), QStringLiteral("aiUsage"));
        // Desligar fecha o painel e tira o item.
        desligada.opcoes.setValue(QStringLiteral("islandAiUsage"), 0);
        QCOMPARE(desligada.modelo.openPanel(), QString());
        QVERIFY(!desligada.modelo.items().contains(QStringLiteral("aiUsage")));
    }

    // Mod 120784: os dois agentes ligados de saída.
    void osDoisAgentesVemLigados()
    {
        Ilha ilha(arquivoNovo(), baseNova());
        QVERIFY(ilha.uso()->claudeOn());
        QVERIFY(ilha.uso()->codexOn());
        ilha.opcoes.setValue(QStringLiteral("islandAiCodex"), 0);
        QVERIFY(!ilha.uso()->codexOn());
    }

    // Mod 63368: o uso do limite mais apertado e quanto falta; o da semana quando passa o da sessão.
    void aPilulaMostraOMaisApertadoComOTempoQueFalta()
    {
        Ilha ilha(arquivoNovo(), baseNova());
        AiUsageRead lida;
        lida.claudeRead = true;
        lida.claude = uso(45, kAgora + 130 * 60, 20, kAgora + 3 * 86400);
        ilha.uso()->setRead(lida);
        QVariantList pilula = ilha.uso()->pill();
        QCOMPARE(pilula.size(), 1);
        QCOMPARE(mapa(pilula[0])[QStringLiteral("text")].toString(), QStringLiteral("45% · 2h10"));
        QCOMPARE(mapa(pilula[0])[QStringLiteral("agent")].toInt(), 0);
        // A semana passa a da sessão: a dela, com os dias.
        lida.claude = uso(45, kAgora + 130 * 60, 60, kAgora + 3 * 86400 + 4 * 3600);
        ilha.uso()->setRead(lida);
        QCOMPARE(mapa(ilha.uso()->pill()[0])[QStringLiteral("text")].toString(), QStringLiteral("60% · 3d 4h"));
        // Empatados: a sessão.
        lida.claude = uso(50, kAgora + 600, 50, kAgora + 86400);
        ilha.uso()->setRead(lida);
        QCOMPARE(mapa(ilha.uso()->pill()[0])[QStringLiteral("text")].toString(), QStringLiteral("50% · 10 min"));
        // O que já recomeçou vale zero, sem tempo.
        lida.claude = uso(80, kAgora - 5, 10, kAgora + 86400);
        ilha.uso()->setRead(lida);
        QCOMPARE(mapa(ilha.uso()->pill()[0])[QStringLiteral("text")].toString(), QStringLiteral("10% · 1d 0h"));
        lida.claude = uso(80, kAgora - 5);
        ilha.uso()->setRead(lida);
        QCOMPARE(mapa(ilha.uso()->pill()[0])[QStringLiteral("text")].toString(), QStringLiteral("0%"));
    }

    // Mod 63341 e 109974: o texto fica o do tema até 69%, amarelo de 70%, vermelho de 90%.
    void asCoresDeAviso()
    {
        QCOMPARE(AiUsageModel::colorOf(0), QString());
        QCOMPARE(AiUsageModel::colorOf(69.9), QString());
        QCOMPARE(AiUsageModel::colorOf(70), QStringLiteral("#FFD60A"));
        QCOMPARE(AiUsageModel::colorOf(89.9), QStringLiteral("#FFD60A"));
        QCOMPARE(AiUsageModel::colorOf(90), QStringLiteral("#FF453A"));
        QCOMPARE(AiUsageModel::colorOf(100), QStringLiteral("#FF453A"));
        Ilha ilha(arquivoNovo(), baseNova());
        AiUsageRead lida;
        lida.claudeRead = true;
        lida.claude = uso(30, kAgora + 600, 91, kAgora + 600);
        ilha.uso()->setRead(lida);
        // A cor é a do limite mais apertado (o da semana, 91%).
        QCOMPARE(mapa(ilha.uso()->pill()[0])[QStringLiteral("color")].toString(), QStringLiteral("#FF453A"));
        lida.claude = uso(30, kAgora + 600, 72, kAgora + 600);
        ilha.uso()->setRead(lida);
        QCOMPARE(mapa(ilha.uso()->pill()[0])[QStringLiteral("color")].toString(), QStringLiteral("#FFD60A"));
        lida.claude = uso(30, kAgora + 600);
        ilha.uso()->setRead(lida);
        QCOMPARE(mapa(ilha.uso()->pill()[0])[QStringLiteral("color")].toString(), QString());
    }

    // Mod 63349: "45 min", "2h10", "3d 4h", contando para cima; vazio se já passou.
    void oTempoQueFalta()
    {
        QCOMPARE(AiUsageModel::timeLeft(kAgora + 45 * 60, kAgora), QStringLiteral("45 min"));
        QCOMPARE(AiUsageModel::timeLeft(kAgora + 1, kAgora), QStringLiteral("1 min"));
        QCOMPARE(AiUsageModel::timeLeft(kAgora + 61, kAgora), QStringLiteral("2 min"));
        QCOMPARE(AiUsageModel::timeLeft(kAgora + 60 * 60, kAgora), QStringLiteral("1h00"));
        QCOMPARE(AiUsageModel::timeLeft(kAgora + 130 * 60, kAgora), QStringLiteral("2h10"));
        QCOMPARE(AiUsageModel::timeLeft(kAgora + (24 * 60 + 5) * 60 + 1, kAgora), QStringLiteral("1d 0h"));
        QCOMPARE(AiUsageModel::timeLeft(kAgora + (3 * 24 * 60 + 4 * 60) * 60, kAgora), QStringLiteral("3d 4h"));
        QCOMPARE(AiUsageModel::timeLeft(kAgora, kAgora), QString());
        QCOMPARE(AiUsageModel::timeLeft(kAgora - 10, kAgora), QString());
        QCOMPARE(AiUsageModel::timeLeft(0, kAgora), QString());
    }

    // Mod 63406.
    void ComoOTempoDaEscrita()
    {
        QCOMPARE(AiUsageModel::updatedText(kAgora - 20, kAgora), QStringLiteral("Atualizado agora"));
        QCOMPARE(AiUsageModel::updatedText(kAgora + 100, kAgora), QStringLiteral("Atualizado agora"));
        QCOMPARE(AiUsageModel::updatedText(kAgora - 5 * 60, kAgora), QStringLiteral("Atualizado há 5 min"));
        QCOMPARE(AiUsageModel::updatedText(kAgora - 3 * 3600, kAgora), QStringLiteral("Atualizado há 3 h"));
        QCOMPARE(AiUsageModel::updatedText(kAgora - 47 * 3600, kAgora), QStringLiteral("Atualizado há 47 h"));
        QCOMPARE(AiUsageModel::updatedText(kAgora - 5 * 86400, kAgora), QStringLiteral("Atualizado há 5 dias"));
    }

    // Mod 63384: a hora no relógio, com o dia da semana se não é hoje.
    void aHoraEmQueRecomeca()
    {
        Ilha ilha(arquivoNovo(), baseNova());
        const QLocale pt(QLocale::Portuguese, QLocale::Brazil);
        const qint64 hoje = kAgora + 600;
        const QString hora = pt.toString(QDateTime::fromSecsSinceEpoch(hoje).time(), QLocale::ShortFormat);
        // (Só vale "hoje" se a hora cai no mesmo dia; senão leva o dia.)
        if (QDateTime::fromSecsSinceEpoch(hoje).date() == QDateTime::fromSecsSinceEpoch(kAgora).date())
            QCOMPARE(ilha.uso()->resetTime(hoje, kAgora), hora);
        const qint64 outro = kAgora + 3 * 86400;
        const QDateTime quando = QDateTime::fromSecsSinceEpoch(outro);
        QCOMPARE(ilha.uso()->resetTime(outro, kAgora),
                 pt.toString(quando.date(), QStringLiteral("ddd")) + u' ' + pt.toString(quando.time(), QLocale::ShortFormat));
        QCOMPARE(ilha.uso()->resetTime(0, kAgora), QString());
    }

    // Mod 110793: "Uso de IA" e, por agente ligado que tem limites, os dois.
    void aDicaDizOsLimitesDeCadaAgente()
    {
        Ilha ilha(arquivoNovo(), baseNova());
        QCOMPARE(ilha.uso()->tip(), QStringLiteral("Uso de IA"));
        AiUsageRead lida;
        lida.claudeRead = true;
        lida.claude = uso(45, kAgora + 600, 20, kAgora + 86400);
        lida.codex = uso(10, kAgora + 600);
        ilha.uso()->setRead(lida);
        QCOMPARE(ilha.uso()->tip(), QStringLiteral("Uso de IA\nClaude Code · 5 h 45% · semana 20%\nCodex · 5 h 10%"));
        ilha.opcoes.setValue(QStringLiteral("islandAiClaude"), 0);
        QCOMPARE(ilha.uso()->tip(), QStringLiteral("Uso de IA\nCodex · 5 h 10%"));
    }

    // Mod 63709-63832: o painel de cada agente ligado: nome, há quanto, cada limite (rótulo, uso,
    // barra, cor, quando recomeça), e sem limites o que fazer.
    void oPainelDeCadaAgente()
    {
        Ilha ilha(arquivoNovo(), baseNova());
        AiUsageRead lida;
        lida.claudeRead = true;
        lida.claude = uso(45, kAgora + 130 * 60, 95, kAgora + 3 * 86400, kAgora - 5 * 60);
        lida.codex = uso(10, kAgora + 600);
        ilha.uso()->setRead(lida);
        QVariantList agentes = ilha.uso()->agents();
        QCOMPARE(agentes.size(), 2);
        const QVariantMap claude = mapa(agentes[0]);
        QCOMPARE(claude[QStringLiteral("name")].toString(), QStringLiteral("Claude Code"));
        QCOMPARE(claude[QStringLiteral("updated")].toString(), QStringLiteral("Atualizado há 5 min"));
        const QVariantList limites = claude[QStringLiteral("limits")].toList();
        QCOMPARE(limites.size(), 2);
        QCOMPARE(mapa(limites[0])[QStringLiteral("label")].toString(), QStringLiteral("Sessão de 5 horas"));
        QCOMPARE(mapa(limites[0])[QStringLiteral("percent")].toString(), QStringLiteral("45%"));
        QCOMPARE(mapa(limites[0])[QStringLiteral("fill")].toDouble(), 0.45);
        QCOMPARE(mapa(limites[0])[QStringLiteral("color")].toString(), QString());
        QVERIFY(mapa(limites[0])[QStringLiteral("left")].toString().startsWith(QStringLiteral("Recomeça em 2h10 · ")));
        QCOMPARE(mapa(limites[1])[QStringLiteral("label")].toString(), QStringLiteral("Semana"));
        QCOMPARE(mapa(limites[1])[QStringLiteral("color")].toString(), QStringLiteral("#FF453A"));
        QVERIFY(mapa(limites[1])[QStringLiteral("left")].toString().startsWith(QStringLiteral("Recomeça em 3d 0h · ")));
        QVERIFY(claude[QStringLiteral("notes")].toStringList().isEmpty());
        QVERIFY(!claude[QStringLiteral("copy")].toBool());
        // O Codex com só a sessão: uma linha só.
        QCOMPARE(mapa(agentes[1])[QStringLiteral("limits")].toList().size(), 1);
        // O limite que recomeçou aparece zerado e sem "Recomeça em".
        lida.claude = uso(45, kAgora - 1);
        ilha.uso()->setRead(lida);
        const QVariantMap zerado = mapa(mapa(ilha.uso()->agents()[0])[QStringLiteral("limits")].toList()[0]);
        QCOMPARE(zerado[QStringLiteral("percent")].toString(), QStringLiteral("0%"));
        QCOMPARE(zerado[QStringLiteral("left")].toString(), QString());
    }

    // Mod 63776-63825: sem limites, o Codex diz onde ele os guarda; o Claude Code diz que só vale no
    // terminal e como ter os limites, com o botão se o arquivo ainda não foi escrito.
    void semLimitesOPainelDizOQueFazer()
    {
        Ilha ilha(arquivoNovo(), baseNova());
        QVariantList agentes = ilha.uso()->agents();
        const QVariantMap claude = mapa(agentes[0]);
        QVERIFY(claude[QStringLiteral("limits")].toList().isEmpty());
        QCOMPARE(claude[QStringLiteral("updated")].toString(), QString());
        const QStringList notas = claude[QStringLiteral("notes")].toStringList();
        QCOMPARE(notas.size(), 2);
        QVERIFY(notas[0].startsWith(QStringLiteral("Só o Claude Code no terminal")));
        QVERIFY(notas[1].contains(QStringLiteral("input=$(cat)")));
        QVERIFY(claude[QStringLiteral("copy")].toBool());
        const QVariantMap codex = mapa(agentes[1]);
        QVERIFY(mapa(agentes[1])[QStringLiteral("notes")].toStringList().first().startsWith(QStringLiteral("O Codex guarda os limites")));
        QVERIFY(!codex[QStringLiteral("copy")].toBool());
        // O arquivo do Claude Code já escrito, sem limites (sem o plano Pro ou Max): sem botão.
        AiUsageRead lida;
        lida.claudeRead = true;
        lida.claude.writtenAt = kAgora - 60;
        ilha.uso()->setRead(lida);
        const QVariantMap escrito = mapa(ilha.uso()->agents()[0]);
        QVERIFY(escrito[QStringLiteral("notes")].toStringList()[1].contains(QStringLiteral("Pro ou Max")));
        QVERIFY(!escrito[QStringLiteral("copy")].toBool());
        QCOMPARE(escrito[QStringLiteral("updated")].toString(), QStringLiteral("Atualizado há 1 min"));
        // Só os agentes ligados; nenhum: como ligar.
        ilha.opcoes.setValue(QStringLiteral("islandAiClaude"), 0);
        QCOMPARE(ilha.uso()->agents().size(), 1);
        QVERIFY(!ilha.uso()->noneOn());
        ilha.opcoes.setValue(QStringLiteral("islandAiCodex"), 0);
        QVERIFY(ilha.uso()->agents().isEmpty());
        QVERIFY(ilha.uso()->noneOn());
    }

    // Mod 62950 e 63613: a linha que o usuário põe no script, com o arquivo feito antes só dele.
    void copiarALinhaFazOArquivoEPoeALinhaNaAreaDeTransferencia()
    {
        const QString base = baseNova();
        Ilha ilha(arquivoNovo(), base);
        QVERIFY(ilha.uso()->statusLine().startsWith(QStringLiteral("printf '%s' \"$input\" > '")));
        QVERIFY(ilha.uso()->statusLine().contains(ilha.claude));
        QVERIFY(ilha.uso()->statusLine().endsWith(u'\''));
        QCOMPARE(ilha.uso()->statusFile(), ilha.claude);
        QVERIFY(ilha.uso()->copyLine());
        QCOMPARE(ilha.copiado, QStringList{ilha.uso()->statusLine()});
        QVERIFY(soDoDono(ilha.claude));
        // A área de transferência que falha: o botão não diz que copiou.
        ilha.copiaFalha = true;
        QVERIFY(!ilha.uso()->copyLine());
    }

    // Mod 62960: a aspa simples do caminho vira '\''.
    void aAspaNoCaminhoViraAspaDeShell()
    {
        const QString base = baseNova() + QStringLiteral("/o'neil");
        Ilha ilha(arquivoNovo(), base);
        QVERIFY(ilha.uso()->statusLine().contains(QStringLiteral("o'\\''neil")));
    }

    // Mod 119197 e 101905: a cada minuto o que falta diminui, sem ler nada.
    void aCadaMinutoOTempoQueFaltaDiminui()
    {
        Ilha ilha(arquivoNovo(), baseNova());
        qint64 agora = kAgora;
        ilha.uso()->setClock([&agora] { return agora; });
        AiUsageRead lida;
        lida.claudeRead = true;
        lida.claude = uso(45, kAgora + 130 * 60);
        ilha.uso()->setRead(lida);
        QSignalSpy mudancas(ilha.uso(), &AiUsageModel::changed);
        QCOMPARE(mapa(ilha.uso()->pill()[0])[QStringLiteral("text")].toString(), QStringLiteral("45% · 2h10"));
        agora += 61;
        ilha.uso()->minutePassed();
        QCOMPARE(mudancas.size(), 1);
        QCOMPARE(mapa(ilha.uso()->pill()[0])[QStringLiteral("text")].toString(), QStringLiteral("45% · 2h09"));
        // Desligado, o minuto não faz nada (e o relógio dele nem corre).
        ilha.opcoes.setValue(QStringLiteral("islandAiUsage"), 0);
        mudancas.clear();
        ilha.uso()->minutePassed();
        QCOMPARE(mudancas.size(), 0);
    }

    // Mod 63446-63507 e 101858: com a opção ligada os arquivos são lidos e o que se leu aparece; o
    // Claude Code só com ele ligado; os dois agentes e a pílula acompanham a leitura.
    void osArquivosLidosAparecemNaPilula()
    {
        const QString base = baseNova();
        Ilha ilha(arquivoNovo(), base);
        QVERIFY(ilha.fonte.running());
        QTRY_VERIFY(QFileInfo::exists(ilha.claude));
        escreve(ilha.sessoes + QStringLiteral("/2026/12/01/rollout-a.jsonl"),
                "{\"rate_limits\":{\"primary\":{\"used_percent\":37,\"window_minutes\":300,\"resets_at\":" + QByteArray::number(kAgora + 3600)
                    + "},\"secondary\":{\"used_percent\":12,\"window_minutes\":10080,\"resets_at\":" + QByteArray::number(kAgora + 86400) + "}}}\n");
        QTRY_COMPARE(ilha.uso()->usage(AiAgent::Codex).session.used, 37.0);
        escreve(ilha.claude, "{\"rate_limits\":{\"five_hour\":{\"used_percentage\":71,\"resets_at\":" + QByteArray::number(kAgora + 1800) + "}}}");
        QTRY_COMPARE(ilha.uso()->usage(AiAgent::Claude).session.used, 71.0);
        const QVariantList pilula = ilha.uso()->pill();
        QCOMPARE(pilula.size(), 2);
        QCOMPARE(mapa(pilula[0])[QStringLiteral("text")].toString(), QStringLiteral("71% · 30 min"));
        QCOMPARE(mapa(pilula[0])[QStringLiteral("color")].toString(), QStringLiteral("#FFD60A"));
        QCOMPARE(mapa(pilula[1])[QStringLiteral("text")].toString(), QStringLiteral("37% · 1h00"));
        // O arquivo do Claude Code que some (apagado): o que ele deu se esquece.
        QFile::remove(ilha.claude);
        QTRY_VERIFY(!ilha.uso()->usage(AiAgent::Claude).known());
    }

    // Mod 101845 e 101858: sem a opção nada é lido nem olhado, e o arquivo do Claude Code não nasce;
    // ligada com o Claude Code desligado, só o Codex é lido e o arquivo continua sem nascer.
    void semAOpcaoNadaELido()
    {
        const QString base = baseNova();
        Ilha ilha(arquivoNovo(), base, 0);
        QSignalSpy leituras(&ilha.fonte, &AiUsageFiles::read);
        escreve(ilha.sessoes + QStringLiteral("/2026/12/01/rollout-a.jsonl"), "{\"rate_limits\":{\"primary\":{\"used_percent\":37}}}" "\n");
        QTest::qWait(200);
        QVERIFY(!ilha.fonte.running());
        QVERIFY(ilha.fonte.watchedPaths().isEmpty());
        QCOMPARE(leituras.size(), 0);
        QVERIFY(!QFileInfo::exists(ilha.claude));
        QVERIFY(!ilha.uso()->usage(AiAgent::Codex).known());
        // Ligada sem o Claude Code.
        ilha.opcoes.setValue(QStringLiteral("islandAiClaude"), 0);
        ilha.opcoes.setValue(QStringLiteral("islandAiUsage"), 1);
        QVERIFY(ilha.fonte.running());
        QTRY_COMPARE(ilha.uso()->usage(AiAgent::Codex).session.used, 37.0);
        QVERIFY(!QFileInfo::exists(ilha.claude));
        // Desligada de novo: a leitura para.
        ilha.opcoes.setValue(QStringLiteral("islandAiUsage"), 0);
        QVERIFY(!ilha.fonte.running());
        QVERIFY(ilha.fonte.watchedPaths().isEmpty());
    }

    // Mod 63467 (uma thread só para todas as ilhas): duas ilhas, uma leitura que serve às duas, e a
    // fonte só para quando as duas deixam de mostrar.
    void duasIlhasDividemAMesmaLeitura()
    {
        const QString base = baseNova();
        AiUsageFiles::Options o;
        o.claudeFile = base + QStringLiteral("/c.json");
        o.codexSessions = base + QStringLiteral("/sessions");
        o.readDelayMs = 20;
        o.readGapMs = 40;
        escreve(o.codexSessions + QStringLiteral("/2026/12/01/rollout-a.jsonl"), "{\"rate_limits\":{\"primary\":{\"used_percent\":9}}}" "\n");
        AiUsageFiles fonte(o);
        IslandModel a, b;
        bindAiUsage(fonte, a, [](const QString &) { return true; });
        bindAiUsage(fonte, b, [](const QString &) { return true; });
        a.setAiUsageOptions(true, false, true);
        QVERIFY(fonte.running());
        QTRY_COMPARE(a.aiUsage()->usage(AiAgent::Codex).session.used, 9.0);
        // A segunda ilha liga depois e recebe o que há.
        b.setAiUsageOptions(true, false, true);
        QTRY_COMPARE(b.aiUsage()->usage(AiAgent::Codex).session.used, 9.0);
        a.setAiUsageOptions(false, false, true);
        QVERIFY(fonte.running());
        b.setAiUsageOptions(false, false, true);
        QVERIFY(!fonte.running());
    }
};

ILHA_TEST_MAIN(TesteUsoDeIa)
#include "teste_uso_de_ia.moc"
