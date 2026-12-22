// O uso de IA lido dos arquivos locais (mod: ReadClaudeUsage, ReadCodexLimits, ReadCodexUsage,
// NewestCodexLogs e AiUsageThreadProc, 63017-63512): os limites que a linha de status do Claude Code
// guarda e o "rate_limits" dos logs do Codex, o arquivo do Claude Code feito só do usuário, o olhar
// que lê de novo quando um arquivo muda e para quando ninguém mais precisa. Tudo com arquivos de
// mentira numa pasta temporária: o ~/.codex e o ~/.claude de verdade nunca são lidos.
#include "apoio/teste.h"
#include "fontes/ai_usage_files.h"

#include <QDateTime>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

class TesteUsoDeIaArquivos : public QObject {
    Q_OBJECT

    QTemporaryDir m_raiz;
    int m_n = 0;

    // Uma pasta nova só do teste.
    QString pasta()
    {
        const QString p = m_raiz.filePath(QStringLiteral("t%1").arg(++m_n));
        QDir().mkpath(p);
        return p;
    }
    static void escreve(const QString &caminho, const QByteArray &texto, qint64 modificado = 0)
    {
        QDir().mkpath(QFileInfo(caminho).absolutePath());
        QFile f(caminho);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(texto);
        f.close();
        if (modificado > 0) {
            QVERIFY(f.open(QIODevice::ReadWrite));
            QVERIFY(f.setFileTime(QDateTime::fromSecsSinceEpoch(modificado), QFileDevice::FileModificationTime));
        }
    }
    // Só o dono lê e escreve (o modo 0600): o Qt dá as bandas Owner e User juntas, por isso a máscara.
    static bool soDoDono(const QString &arquivo)
    {
        const QFileDevice::Permissions p = QFile(arquivo).permissions();
        const QFileDevice::Permissions outros = QFileDevice::ReadGroup | QFileDevice::WriteGroup | QFileDevice::ExeGroup
            | QFileDevice::ReadOther | QFileDevice::WriteOther | QFileDevice::ExeOther | QFileDevice::ExeOwner;
        return (p & QFileDevice::ReadOwner) && (p & QFileDevice::WriteOwner) && !(p & outros);
    }
    // Uma linha de log do Codex com os limites (o formato do mod, 63253).
    static QByteArray linha(double sessao, double semana, qint64 recomeca1 = 1790000000, qint64 recomeca2 = 1790500000)
    {
        return QByteArrayLiteral("{\"type\":\"event_msg\",\"payload\":{\"type\":\"token_count\",\"rate_limits\":{\"primary\":{\"used_percent\":")
            + QByteArray::number(sessao) + QByteArrayLiteral(",\"window_minutes\":300,\"resets_at\":") + QByteArray::number(recomeca1)
            + QByteArrayLiteral("},\"secondary\":{\"used_percent\":") + QByteArray::number(semana)
            + QByteArrayLiteral(",\"window_minutes\":10080,\"resets_at\":") + QByteArray::number(recomeca2) + QByteArrayLiteral("}}}}\n");
    }
    static QString log(const QString &sessoes, const QString &dia, const QString &nome)
    {
        return sessoes + u'/' + dia + u'/' + nome;
    }

private slots:
    // Mod 63237: five_hour e seven_day, com used_percentage e resets_at.
    void oClaudeCodeDaOsLimitesDaLinhaDeStatus()
    {
        const QString arquivo = pasta() + QStringLiteral("/claude-status.json");
        escreve(arquivo, "{\"model\":{\"id\":\"x\"},\"rate_limits\":{\"five_hour\":{\"used_percentage\":23.5,\"resets_at\":1790000000},\"seven_day\":{\"used_percentage\":41,\"resets_at\":1790500000}}}", 1789990000);
        AiUsage uso;
        QVERIFY(AiUsageFiles::readClaude(arquivo, &uso));
        QCOMPARE(uso.session.used, 23.5);
        QCOMPARE(uso.session.resetsAt, qint64(1790000000));
        QCOMPARE(uso.session.minutes, 300);
        QCOMPARE(uso.week.used, 41.0);
        QCOMPARE(uso.week.minutes, 7 * 24 * 60);
        QCOMPARE(uso.writtenAt, qint64(1789990000));
        QVERIFY(uso.known());
    }

    // Mod 63223: o que passa de 100 vira 100; o que não é número fica "não se sabe".
    void oUsoFicaEntreZeroECem()
    {
        const QString arquivo = pasta() + QStringLiteral("/c.json");
        escreve(arquivo, "{\"rate_limits\":{\"five_hour\":{\"used_percentage\":180,\"resets_at\":5},\"seven_day\":{\"used_percentage\":\"x\"}}}");
        AiUsage uso;
        QVERIFY(AiUsageFiles::readClaude(arquivo, &uso));
        QCOMPARE(uso.session.used, 100.0);
        QCOMPARE(uso.week.used, -1.0);
    }

    // Mod 62883 e README 892: sem plano Pro ou Max não há "rate_limits": o arquivo existe (a hora
    // dele conta, o painel diz "depois da primeira resposta"), mas nada se sabe.
    void semRateLimitsNadaSeSabeMasAHoraFica()
    {
        const QString arquivo = pasta() + QStringLiteral("/c.json");
        escreve(arquivo, "{\"model\":{\"id\":\"x\"}}", 1789990000);
        AiUsage uso;
        QVERIFY(AiUsageFiles::readClaude(arquivo, &uso));
        QVERIFY(!uso.known());
        QCOMPARE(uso.writtenAt, qint64(1789990000));
    }

    // Mod 63481: o do Claude Code só vale lido inteiro, ou sem o arquivo; enquanto escrevem nele
    // (cortado), ficam os lidos antes.
    void soValeLidoInteiroOuSemOArquivo()
    {
        AiUsageFiles::Options o;
        o.claudeFile = pasta() + QStringLiteral("/c.json");
        QVERIFY(AiUsageFiles::readAll(o).claudeRead);   // sem arquivo: vale (nada)
        escreve(o.claudeFile, "{\"rate_limits\":{\"five_hour\":{\"used_perc");
        AiUsageRead cortado = AiUsageFiles::readAll(o);
        QVERIFY(!cortado.claudeRead);
        escreve(o.claudeFile, QByteArray());
        QVERIFY(!AiUsageFiles::readAll(o).claudeRead);   // recém-feito e vazio
        escreve(o.claudeFile, "{\"rate_limits\":{\"five_hour\":{\"used_percentage\":5,\"resets_at\":9}}}");
        const AiUsageRead inteiro = AiUsageFiles::readAll(o);
        QVERIFY(inteiro.claudeRead);
        QCOMPARE(inteiro.claude.session.used, 5.0);
    }

    // Mod 63256: o último "rate_limits" do fim do log; o primário de 300 minutos é a sessão, o
    // secundário de 10080 a semana.
    void oCodexDaOsLimitesDoUltimoRateLimitsDoLog()
    {
        const QString sessoes = pasta();
        escreve(log(sessoes, QStringLiteral("2026/12/01"), QStringLiteral("rollout-a.jsonl")),
                linha(10, 20) + QByteArrayLiteral("{\"payload\":{\"rate_limits\":null}}\n") + linha(37, 12) + QByteArrayLiteral("{\"type\":\"x\"}\n"), 1789990000);
        AiUsage uso;
        QVERIFY(AiUsageFiles::readCodex(sessoes, &uso));
        QCOMPARE(uso.session.used, 37.0);
        QCOMPARE(uso.session.minutes, 300);
        QCOMPARE(uso.session.resetsAt, qint64(1790000000));
        QCOMPARE(uso.week.used, 12.0);
        QCOMPARE(uso.week.minutes, 10080);
        QCOMPARE(uso.writtenAt, qint64(1789990000));
    }

    // Mod 63292: pela duração (menos de um dia é a sessão), não pelo nome; sem duração, o
    // "primary" é a sessão.
    void aDuracaoDizQualEASessao()
    {
        const QString sessoes = pasta();
        escreve(log(sessoes, QStringLiteral("2026/12/01"), QStringLiteral("rollout-a.jsonl")),
                "{\"rate_limits\":{\"primary\":{\"used_percent\":60,\"window_minutes\":10080,\"resets_at\":7},\"secondary\":{\"used_percent\":8,\"window_minutes\":300,\"resets_at\":9}}}"
                "\n");
        AiUsage uso;
        QVERIFY(AiUsageFiles::readCodex(sessoes, &uso));
        QCOMPARE(uso.session.used, 8.0);
        QCOMPARE(uso.week.used, 60.0);
        const QString outras = pasta();
        escreve(log(outras, QStringLiteral("2026/12/01"), QStringLiteral("rollout-a.jsonl")),
                "{\"rate_limits\":{\"primary\":{\"used_percent\":30},\"secondary\":{\"used_percent\":9}}}"
                "\n");
        AiUsage sem;
        QVERIFY(AiUsageFiles::readCodex(outras, &sem));
        QCOMPARE(sem.session.used, 30.0);
        QCOMPARE(sem.week.used, 9.0);
    }

    // Mod 63286: nas versões antigas, quanto falta até lá, a partir da hora do log.
    void asVersoesAntigasDaoQuantoFalta()
    {
        const QString sessoes = pasta();
        escreve(log(sessoes, QStringLiteral("2026/12/01"), QStringLiteral("rollout-a.jsonl")),
                "{\"rate_limits\":{\"primary\":{\"used_percent\":50,\"window_minutes\":300,\"resets_in_seconds\":600}}}"
                "\n", 1789990000);
        AiUsage uso;
        QVERIFY(AiUsageFiles::readCodex(sessoes, &uso));
        QCOMPARE(uso.session.resetsAt, qint64(1789990000 + 600));
        QCOMPARE(uso.week.used, -1.0);
    }

    // Mod 63181: o log escrito há menos tempo primeiro, entre os dos três últimos dias com pasta;
    // os de dias mais velhos nem entram.
    void soOsLogsDosUltimosTresDiasDoMaisNovoParaOMaisVelho()
    {
        const QString sessoes = pasta();
        escreve(log(sessoes, QStringLiteral("2026/11/30"), QStringLiteral("rollout-velho.jsonl")), linha(1, 1), 1000);
        escreve(log(sessoes, QStringLiteral("2026/12/01"), QStringLiteral("rollout-b.jsonl")), linha(2, 2), 3000);
        escreve(log(sessoes, QStringLiteral("2026/12/01"), QStringLiteral("rollout-a.jsonl")), linha(3, 3), 2000);
        escreve(log(sessoes, QStringLiteral("2026/12/02"), QStringLiteral("rollout-c.jsonl")), linha(4, 4), 4000);
        escreve(log(sessoes, QStringLiteral("2026/12/02"), QStringLiteral("outro.txt")), "x", 9000);
        escreve(log(sessoes, QStringLiteral("2026/11/29"), QStringLiteral("rollout-fora.jsonl")), linha(5, 5), 9999);
        QStringList nomes;
        for (const QString &caminho : AiUsageFiles::newestCodexLogs(sessoes))
            nomes << QFileInfo(caminho).fileName();
        QCOMPARE(nomes, (QStringList{QStringLiteral("rollout-c.jsonl"), QStringLiteral("rollout-b.jsonl"),
                                     QStringLiteral("rollout-a.jsonl"), QStringLiteral("rollout-velho.jsonl")}));
        // Mod 63312: o mais novo sem limites cede ao seguinte.
        escreve(log(sessoes, QStringLiteral("2026/12/02"), QStringLiteral("rollout-c.jsonl")), "{\"type\":\"x\"}\n", 5000);
        AiUsage uso;
        QVERIFY(AiUsageFiles::readCodex(sessoes, &uso));
        QCOMPARE(uso.session.used, 2.0);
    }

    void semPastaNemLogNadaSeSabe()
    {
        AiUsage uso;
        QVERIFY(!AiUsageFiles::readCodex(QString(), &uso));
        QVERIFY(!AiUsageFiles::readCodex(pasta() + QStringLiteral("/nada"), &uso));
        QVERIFY(AiUsageFiles::newestCodexLogs(pasta()).isEmpty());
        QVERIFY(!uso.known());
    }

    // Mod 63256: só o fim do log (256 KB) se lê; um log enorme não é lido inteiro.
    void soOFimDoLogSeLe()
    {
        const QString sessoes = pasta();
        QByteArray texto = linha(77, 77);
        texto += QByteArray(300 * 1024, ' ');
        texto += linha(11, 22);
        escreve(log(sessoes, QStringLiteral("2026/12/01"), QStringLiteral("rollout-a.jsonl")), texto);
        AiUsage uso;
        QVERIFY(AiUsageFiles::readCodex(sessoes, &uso));
        QCOMPARE(uso.session.used, 11.0);
    }

    // Mod 101932: o app de cada agente, se há um .desktop dele; o ícone é o do arquivo.
    void oIconeVemDoAppInstalado()
    {
        const QString apps = pasta();
        QCOMPARE(AiUsageFiles::appIcon(AiAgent::Claude, {apps}), QString());
        escreve(apps + QStringLiteral("/claude-desktop.desktop"), "[Desktop Entry]\nName=Claude\nIcon=claude-icone\n");
        QCOMPARE(AiUsageFiles::appIcon(AiAgent::Claude, {apps}), QStringLiteral("claude-icone"));
        QCOMPARE(AiUsageFiles::appIcon(AiAgent::Codex, {apps}), QString());
    }

    // Mod 62976: o arquivo do Claude Code feito antes, só do usuário (modo 0600), sem apagar o que
    // já tem.
    void oArquivoDoClaudeCodeSoEDoUsuario()
    {
        AiUsageFiles::Options o;
        o.claudeFile = pasta() + QStringLiteral("/dados/claude-status.json");
        AiUsageFiles fonte(o);
        QVERIFY(fonte.prepareClaudeFile());
        QFile f(o.claudeFile);
        QVERIFY(f.exists());
        QVERIFY(soDoDono(o.claudeFile));
        QCOMPARE(f.size(), qint64(0));
        // Já com conteúdo e aberto a todos: fica o conteúdo e o modo é corrigido.
        escreve(o.claudeFile, "{\"a\":1}");
        QVERIFY(f.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ReadOther));
        QVERIFY(fonte.prepareClaudeFile());
        QCOMPARE(f.size(), qint64(7));
        QVERIFY(soDoDono(o.claudeFile));
    }

    // Mod 63467-63507: lê ao ser pedido, lê de novo um instante depois de uma mudança (um monte de
    // mudanças vira uma leitura) e para quando o último deixa de precisar.
    void olhaEMudaELeDeNovoEPara()
    {
        AiUsageFiles::Options o;
        const QString base = pasta();
        o.claudeFile = base + QStringLiteral("/dados/claude-status.json");
        o.codexSessions = base + QStringLiteral("/codex/sessions");
        o.readDelayMs = 50;
        o.readGapMs = 100;
        escreve(log(o.codexSessions, QStringLiteral("2026/12/01"), QStringLiteral("rollout-a.jsonl")), linha(10, 20));
        AiUsageFiles fonte(o);
        QSignalSpy leituras(&fonte, &AiUsageFiles::read);
        QObject quem;
        fonte.want(&quem, true);
        QVERIFY(fonte.running());
        QTRY_COMPARE(leituras.size(), 1);
        auto lida = leituras.last().at(0).value<AiUsageRead>();
        QCOMPARE(lida.codex.session.used, 10.0);
        // O arquivo do Claude Code foi feito (ele estava ligado) e está vazio: não vale ainda.
        QVERIFY(QFileInfo::exists(o.claudeFile));
        QVERIFY(!lida.claudeRead);
        // A linha de status escreve: lê de novo, só uma vez para uma rajada.
        for (int i = 0; i < 5; ++i)
            escreve(o.claudeFile, "{\"rate_limits\":{\"five_hour\":{\"used_percentage\":55,\"resets_at\":9}}}");
        QTRY_VERIFY(leituras.size() >= 2);
        lida = leituras.last().at(0).value<AiUsageRead>();
        QVERIFY(lida.claudeRead);
        QCOMPARE(lida.claude.session.used, 55.0);
        // O Codex escreve no log que já se olhava.
        const int antes = leituras.size();
        QFile f(log(o.codexSessions, QStringLiteral("2026/12/01"), QStringLiteral("rollout-a.jsonl")));
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Append));
        f.write(linha(64, 30));
        f.close();
        QTRY_VERIFY(leituras.size() > antes);
        QCOMPARE(leituras.last().at(0).value<AiUsageRead>().codex.session.used, 64.0);
        // Um dia novo nasce: o log novo é lido.
        const int antesDoDia = leituras.size();
        escreve(log(o.codexSessions, QStringLiteral("2026/12/02"), QStringLiteral("rollout-n.jsonl")), linha(88, 40));
        QTRY_VERIFY(leituras.size() > antesDoDia);
        QTRY_COMPARE(leituras.last().at(0).value<AiUsageRead>().codex.session.used, 88.0);
        // O último soltou: nada mais se olha nem se lê.
        fonte.release(&quem);
        QVERIFY(!fonte.running());
        QVERIFY(fonte.watchedPaths().isEmpty());
        const int fim = leituras.size();
        escreve(log(o.codexSessions, QStringLiteral("2026/12/02"), QStringLiteral("rollout-n.jsonl")), linha(1, 1));
        QTest::qWait(400);
        QCOMPARE(leituras.size(), fim);
    }

    // Mod 101858: o arquivo do Claude Code só é feito com ele ligado.
    void semOClaudeCodeLigadoOArquivoNaoNasce()
    {
        AiUsageFiles::Options o;
        o.claudeFile = pasta() + QStringLiteral("/dados/claude-status.json");
        o.codexSessions = pasta() + QStringLiteral("/sessions");
        AiUsageFiles fonte(o);
        QObject quem;
        fonte.want(&quem, false);
        QTest::qWait(100);
        QVERIFY(!QFileInfo::exists(o.claudeFile));
        fonte.release(&quem);
    }

    // Mod 101912: a pasta do Codex que ainda não existe é olhada assim que existe (uma vez por
    // minuto no mod; aqui o pedido de um segundo dono também lê de novo).
    void umPedidoNovoComALeituraCorrendoLeDeNovoLogo()
    {
        AiUsageFiles::Options o;
        o.claudeFile = pasta() + QStringLiteral("/c.json");
        o.codexSessions = pasta() + QStringLiteral("/sessions");
        AiUsageFiles fonte(o);
        QSignalSpy leituras(&fonte, &AiUsageFiles::read);
        QObject um, dois;
        fonte.want(&um, false);
        QTRY_COMPARE(leituras.size(), 1);
        fonte.want(&dois, false);
        QTRY_COMPARE(leituras.size(), 2);
        fonte.release(&um);
        QVERIFY(fonte.running());
        fonte.release(&dois);
        QVERIFY(!fonte.running());
    }
};

ILHA_TEST_MAIN(TesteUsoDeIaArquivos)
#include "teste_uso_de_ia_arquivos.moc"
