// O que se lê do uso dos agentes de IA (mod: AiLimit, AiUsage e AiUsageRead, 62872-62880 e 63433).
// Só dados, sem Qt de interface: a fonte (fontes/ai_usage_files.h) os lê dos arquivos e o modelo
// (ai_usage_model.h) os mostra.
#pragma once

#include <QMetaType>
#include <QString>

// Os dois agentes (mod: AiAgent, 62867).
enum class AiAgent { Claude = 0, Codex = 1, Count = 2 };
constexpr int kAiAgents = int(AiAgent::Count);

// Um limite: quanto dele foi usado (0 a 100; -1 não se sabe), quando recomeça (segundos Unix; 0 não
// se sabe) e quanto dura (minutos) (mod: AiLimit, 62872).
struct AiLimit {
    double used = -1;
    qint64 resetsAt = 0;
    int minutes = 0;
};

// Os limites de um agente como lidos por último: o da sessão (5 horas) e o da semana, e quando
// foram escritos (segundos Unix; 0: nada achado) (mod: AiUsage, 62880).
struct AiUsage {
    AiLimit session;
    AiLimit week;
    qint64 writtenAt = 0;
    // Algum dos dois se sabe (mod: AiUsageKnown, 63336).
    bool known() const { return session.used >= 0 || week.used >= 0; }
};

// Os dois agentes como a leitura os deixou. O do Claude Code só vale se o arquivo dele foi lido
// inteiro, ou se não existe: enquanto a linha de status o escreve, ficam os lidos antes (mod:
// AiUsageRead, 63433). `claudeIcon` e `codexIcon` são o ícone do app de cada agente, se há um
// instalado (mod: AiAgentApp, 101932); vazio sem app.
struct AiUsageRead {
    bool claudeRead = false;
    AiUsage claude;
    AiUsage codex;
    QString claudeIcon;
    QString codexIcon;
};
Q_DECLARE_METATYPE(AiUsageRead)
