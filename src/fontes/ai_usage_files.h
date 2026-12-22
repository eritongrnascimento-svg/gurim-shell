// Os limites de uso dos agentes de IA, lidos de arquivos locais (mod: AiUsageRead, AiUsageJob e
// AiUsageThreadProc, 63433-63512, e as funções de leitura de 63014 a 63317). Nada de conta, senha
// ou rede, e a ilha nunca muda as configurações dos agentes: só lê.
//
//  - Codex: o "rate_limits" que ele escreve nos logs das sessões (rollout-*.jsonl em
//    <CODEX_HOME ou ~/.codex>/sessions/AAAA/MM/DD), nos dias mais recentes.
//  - Claude Code: o "rate_limits" do JSON que ele passa ao comando da linha de status, que o usuário
//    manda guardar neste arquivo (a ilha mostra a linha para pôr no script). No Linux o arquivo fica
//    na pasta de dados da ilha (XDG_DATA_HOME/ilha/claude-status.json), só do usuário (modo 0600);
//    no mod é o armazenamento do mod, por conta (ClaudeUsageFile, 62941).
//
// Só se lê enquanto alguém pede (a opção ligada e o item na pílula), quando o sistema avisa que um
// arquivo mudou (QFileSystemWatcher, sem sondar), um instante depois da primeira mudança (uma
// resposta escreve muitas vezes) e nunca antes de alguns segundos da última leitura (o Codex
// escreve o log o tempo todo). A leitura roda fora da thread da ilha. Pastas e arquivos entram
// como parâmetros, para os testes.
#pragma once

#include "modelo/ai_usage_state.h"

#include <QFileSystemWatcher>
#include <QHash>
#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QTimer>

class AiUsageFiles : public QObject {
    Q_OBJECT
public:
    struct Options {
        // O arquivo que a linha de status do Claude Code escreve.
        QString claudeFile;
        // A pasta das sessões do Codex; vazia, não há.
        QString codexSessions;
        // As pastas dos .desktop, para o ícone do app de cada agente.
        QStringList appDirs;
        // Depois da primeira mudança e entre uma leitura e outra (mod: kAiUsageReadMs e
        // kAiUsageGapMs, 62893).
        int readDelayMs = 1000;
        int readGapMs = 5000;
    };
    explicit AiUsageFiles(Options options, QObject *parent = nullptr);

    // O arquivo e as pastas deste usuário (CODEX_HOME e HOME, XDG_DATA_HOME, as pastas de apps).
    static Options systemOptions();
    // Tudo lido agora, na thread de quem chama (mod: o corpo de AiUsageThreadProc, 63480).
    static AiUsageRead readAll(const Options &options);
    // Os limites que o Claude Code deu à linha de status (mod: ReadClaudeUsage, 63237); falso sem o
    // arquivo, ou enquanto escrevem nele.
    static bool readClaude(const QString &file, AiUsage *usage);
    // Os últimos do log mais novo do Codex que os tem (mod: ReadCodexUsage, 63306).
    static bool readCodex(const QString &sessions, AiUsage *usage);
    // Os limites do fim de um log do Codex (mod: ReadCodexLimits, 63256).
    static bool readCodexLog(const QString &log, AiUsage *usage);
    // Os logs mais novos: os dos últimos três dias com pasta, do mais novo para o mais velho (mod:
    // NewestCodexLogs, 63181).
    static QStringList newestCodexLogs(const QString &sessions);
    // O ícone do app do agente, se há um instalado (mod: AiAgentApp, 101932).
    static QString appIcon(AiAgent agent, const QStringList &appDirs);

    QString claudeFile() const { return m_options.claudeFile; }
    // O arquivo feito antes de a linha de status escrever, só do usuário (modo 0600); o que já
    // existe fica como está, com o modo corrigido (mod: PrepareClaudeUsageFile, 62976). Falso se
    // não deu.
    bool prepareClaudeFile() const;

    // Quem precisa dos limites (e se o Claude Code entre eles); ao primeiro pedido começa a olhar e
    // a ler, e ao último para (mod: UpdateAiUsageWatch e StopAiUsageWatch, 101834 e 101880). Um
    // pedido novo com a leitura já correndo lê de novo logo.
    void want(QObject *who, bool claude);
    void release(QObject *who);
    bool running() const { return !m_wanters.isEmpty(); }
    // O que está sendo olhado, para os testes.
    QStringList watchedPaths() const;

signals:
    // O que a leitura deu (mod: WM_APP_AI_USAGE, 63428); chega na thread da ilha.
    void read(const AiUsageRead &read);

private:
    void changed();
    void scheduleRead(int delayMs);
    void startRead();
    bool rewatch();
    QStringList wantedPaths(bool *codexThere) const;

    Options m_options;
    QHash<QObject *, bool> m_wanters;
    QFileSystemWatcher m_watcher;
    QTimer m_readTimer;
    QTimer m_minute;
    bool m_reading = false;
    bool m_again = false;
    bool m_codexWatched = false;
    qint64 m_lastRead = 0;
};
