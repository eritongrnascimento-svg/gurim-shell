// O uso de IA da ilha (islandAiUsage, islandAiClaude e islandAiCodex; mod: a seção de 62858 a 63832,
// o item em 105834, a cor em 109974, a dica em 110793 e o painel, AiUsagePanel, 63518): quanto dos
// limites da sessão (5 horas) e da semana de cada agente já foi usado, o mais apertado na pílula
// com o tempo até recomeçar (amarelo a partir de 70%, vermelho a partir de 90%), e os dois no
// painel. Quem lê os arquivos é a fonte (fontes/ai_usage_files.h, ligada em
// aplicativo/ai_usage_binding.h): aqui só o que se mostra. A cada minuto o que falta diminui, sem
// ler nada (mod: OnAiUsageMinute, 101905).
#pragma once

#include "ai_usage_state.h"

#include <QLocale>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariantList>

#include <functional>

class AiUsageModel : public QObject {
    Q_OBJECT
    // O que se vê na pílula: um por agente ligado que tem limites {agent, icon, text, color}; vazio,
    // só o robô (mod: 105834).
    Q_PROPERTY(QVariantList pill READ pill NOTIFY changed)
    // A dica: "Uso de IA" e, por agente, os limites (mod: 110793).
    Q_PROPERTY(QString tip READ tip NOTIFY changed)
    // O painel, um por agente ligado {name, updated, limits: [{label, percent, fill, color, left}],
    // notes, copy} (mod: Walk, 63645).
    Q_PROPERTY(QVariantList agents READ agents NOTIFY changed)
    // Nenhum agente ligado: o painel diz como ligar (mod: 63826).
    Q_PROPERTY(bool noneOn READ noneOn NOTIFY changed)
    // A linha que o usuário põe no script da linha de status do Claude Code, e o arquivo dela.
    Q_PROPERTY(QString statusLine READ statusLine NOTIFY changed)
    Q_PROPERTY(QString statusFile READ statusFile NOTIFY changed)

public:
    using QObject::QObject;

    // Usado a partir de quanto: amarelo, depois vermelho (mod: kAiUsageWarn e kAiUsageHigh, 62897).
    static constexpr double kWarn = 70;
    static constexpr double kHigh = 90;
    static constexpr int kMinuteMs = 60 * 1000;

    // As opções: o item e cada agente (mod: islandAiUsage, islandAiClaude e islandAiCodex, 120784).
    void setOptions(bool on, bool claude, bool codex);
    bool wanted() const { return m_wanted; }
    bool claudeOn() const { return m_claude; }
    bool codexOn() const { return m_codex; }
    // O que a leitura deu (mod: OnAiUsageRead, 101948).
    void setRead(const AiUsageRead &read);
    // O arquivo que a linha de status do Claude Code escreve.
    void setStatusFile(const QString &file);
    // Como copiar a linha, e como deixar o arquivo só do usuário antes (mod: PrepareClaudeUsageFile,
    // 62976); os dois dão falso se não deu.
    void setLineCopier(std::function<bool(const QString &)> copier) { m_copier = std::move(copier); }
    void setFilePreparer(std::function<bool()> preparer) { m_preparer = std::move(preparer); }
    // Para os testes: o "agora" em segundos Unix, e a língua dos horários.
    void setClock(std::function<qint64()> clock) { m_clock = std::move(clock); }
    void setLocale(const QLocale &locale) { m_locale = locale; }
    // O minuto passou: o que falta diminui (mod: 101921).
    Q_INVOKABLE void minutePassed();

    QVariantList pill() const;
    QString tip() const;
    QVariantList agents() const;
    bool noneOn() const { return !m_claude && !m_codex; }
    QString statusLine() const;
    QString statusFile() const { return m_statusFile; }
    const AiUsage &usage(AiAgent agent) const { return m_usage[int(agent)]; }
    // O botão "Copiar a linha" (mod: OnMouseUp, 63608): o arquivo feito antes, só do usuário; falso
    // se não deu.
    Q_INVOKABLE bool copyLine();

    // Quanto de um limite está usado agora: nada depois que recomeçou (-1 não se sabe) (mod:
    // AiUsedNow, 63321).
    static double usedNow(const AiLimit &limit, qint64 now);
    // O limite que para o agente primeiro: o mais usado agora, o da sessão se empatam (mod:
    // AiTightLimit, 63330).
    static const AiLimit &tightLimit(const AiUsage &usage, qint64 now);
    // A cor ao encher: vazia é a do texto (mod: AiUsageRgb, 63341).
    static QString colorOf(double used);
    // Quanto falta ("45 min", "2h10", "3d 4h"); vazio se já passou (mod: AiTimeLeft, 63349).
    static QString timeLeft(qint64 resetsAt, qint64 now);
    // O valor da pílula: o uso do limite mais apertado e quanto falta (mod: AiPillValue, 63368).
    static QString pillValue(const AiUsage &usage, qint64 now);
    // Quando recomeça, como o relógio mostra (com o dia, se não é hoje) (mod: AiResetTime, 63384).
    QString resetTime(qint64 resetsAt, qint64 now) const;
    // Há quanto tempo foi escrito (mod: AiUpdatedText, 63406).
    static QString updatedText(qint64 writtenAt, qint64 now);

signals:
    void changed();
    // Alguém precisa que se leia (ligado, e com o Claude Code ligado ou não) ou deixou de precisar.
    void readingWantedChanged();

private:
    qint64 now() const;
    QString agentName(int agent) const;

    bool m_wanted = false;
    bool m_claude = true;
    bool m_codex = true;
    AiUsage m_usage[kAiAgents];
    QString m_icons[kAiAgents];
    QString m_statusFile;
    QLocale m_locale;
    QTimer m_minute;
    bool m_minuteSet = false;
    std::function<qint64()> m_clock;
    std::function<bool(const QString &)> m_copier;
    std::function<bool()> m_preparer;
};
