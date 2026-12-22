#include "ai_usage_model.h"

#include <QDateTime>
#include <QVariantMap>

#include <algorithm>

qint64 AiUsageModel::now() const
{
    return m_clock ? m_clock() : QDateTime::currentSecsSinceEpoch();
}

QString AiUsageModel::agentName(int agent) const
{
    // Mod: AiAgentName, 62905 (nomes próprios, sem tradução).
    return agent == int(AiAgent::Claude) ? QStringLiteral("Claude Code") : QStringLiteral("Codex");
}

void AiUsageModel::setOptions(bool on, bool claude, bool codex)
{
    if (on == m_wanted && claude == m_claude && codex == m_codex)
        return;
    const bool readingChanged = on != m_wanted || (on && claude != m_claude);
    m_wanted = on;
    m_claude = claude;
    m_codex = codex;
    if (!m_minuteSet) {
        m_minuteSet = true;
        m_minute.setInterval(kMinuteMs);
        connect(&m_minute, &QTimer::timeout, this, &AiUsageModel::minutePassed);
    }
    // O minuto só corre enquanto algo mostra o valor (mod: 101877 e 101846).
    if (on)
        m_minute.start();
    else
        m_minute.stop();
    emit changed();
    if (readingChanged)
        emit readingWantedChanged();
}

void AiUsageModel::setRead(const AiUsageRead &read)
{
    if (read.claudeRead)
        m_usage[int(AiAgent::Claude)] = read.claude;
    m_usage[int(AiAgent::Codex)] = read.codex;
    m_icons[int(AiAgent::Claude)] = read.claudeIcon;
    m_icons[int(AiAgent::Codex)] = read.codexIcon;
    emit changed();
}

void AiUsageModel::setStatusFile(const QString &file)
{
    if (file == m_statusFile)
        return;
    m_statusFile = file;
    emit changed();
}

void AiUsageModel::minutePassed()
{
    if (m_wanted)
        emit changed();
}

double AiUsageModel::usedNow(const AiLimit &limit, qint64 now)
{
    if (limit.used < 0)
        return -1;
    return limit.resetsAt > 0 && now >= limit.resetsAt ? 0 : limit.used;
}

const AiLimit &AiUsageModel::tightLimit(const AiUsage &usage, qint64 now)
{
    return usedNow(usage.week, now) > usedNow(usage.session, now) ? usage.week : usage.session;
}

QString AiUsageModel::colorOf(double used)
{
    return used >= kHigh ? QStringLiteral("#FF453A") : used >= kWarn ? QStringLiteral("#FFD60A") : QString();
}

QString AiUsageModel::timeLeft(qint64 resetsAt, qint64 now)
{
    if (resetsAt <= now)
        return {};
    const qint64 minutes = (resetsAt - now + 59) / 60;
    if (minutes < 60)
        return QStringLiteral("%1 min").arg(minutes);
    if (minutes < 24 * 60)
        return QStringLiteral("%1h%2").arg(minutes / 60).arg(minutes % 60, 2, 10, QLatin1Char('0'));
    return QStringLiteral("%1d %2h").arg(minutes / (24 * 60)).arg(minutes % (24 * 60) / 60);
}

QString AiUsageModel::pillValue(const AiUsage &usage, qint64 now)
{
    const AiLimit &limit = tightLimit(usage, now);
    const double used = usedNow(limit, now);
    if (used < 0)
        return QStringLiteral("–");
    const QString percent = QString::asprintf("%.0f%%", used);
    const QString left = used > 0 ? timeLeft(limit.resetsAt, now) : QString();
    return left.isEmpty() ? percent : percent + QStringLiteral(" · ") + left;
}

QString AiUsageModel::resetTime(qint64 resetsAt, qint64 now) const
{
    if (resetsAt <= 0)
        return {};
    const QDateTime when = QDateTime::fromSecsSinceEpoch(resetsAt);
    QString text = m_locale.toString(when.time(), QLocale::ShortFormat);
    if (when.date() != QDateTime::fromSecsSinceEpoch(now).date())
        text = m_locale.toString(when.date(), QStringLiteral("ddd")) + u' ' + text;
    return text;
}

QString AiUsageModel::updatedText(qint64 writtenAt, qint64 now)
{
    const qint64 minutes = std::max<qint64>(0, (now - writtenAt) / 60);
    if (minutes < 1)
        return tr("Atualizado agora");
    if (minutes < 60)
        return tr("Atualizado há %1 min").arg(minutes);
    if (minutes < 48 * 60)
        return tr("Atualizado há %1 h").arg(minutes / 60);
    return tr("Atualizado há %1 dias").arg(minutes / (24 * 60));
}

QString AiUsageModel::statusLine() const
{
    // Mod: ClaudeUsageLine, 62950 (no Git Bash): a entrada da linha de status guardada tal e qual;
    // a aspa simples dentro do caminho vira '\''. O Claude Code roda a linha no shell do usuário, e
    // o script dela lê a entrada com input=$(cat).
    QString path = m_statusFile;
    path.replace(u'\'', QStringLiteral("'\\''"));
    return QStringLiteral("printf '%s' \"$input\" > '") + path + u'\'';
}

bool AiUsageModel::copyLine()
{
    // Primeiro o arquivo, só desta conta (mod 63613).
    return m_statusFile.size() > 0 && m_preparer && m_preparer() && m_copier && m_copier(statusLine());
}

QVariantList AiUsageModel::pill() const
{
    QVariantList list;
    const qint64 t = now();
    for (int agent = 0; agent < kAiAgents; ++agent) {
        const bool on = agent == int(AiAgent::Claude) ? m_claude : m_codex;
        if (!on || !m_usage[agent].known())
            continue;
        const double used = usedNow(tightLimit(m_usage[agent], t), t);
        QVariantMap entry;
        entry[QStringLiteral("agent")] = agent;
        entry[QStringLiteral("icon")] = m_icons[agent];
        entry[QStringLiteral("text")] = pillValue(m_usage[agent], t);
        entry[QStringLiteral("color")] = colorOf(used);
        list.append(entry);
    }
    return list;
}

QString AiUsageModel::tip() const
{
    const qint64 t = now();
    QString tip = tr("Uso de IA");
    for (int agent = 0; agent < kAiAgents; ++agent) {
        const bool on = agent == int(AiAgent::Claude) ? m_claude : m_codex;
        const AiUsage &usage = m_usage[agent];
        if (!on || !usage.known())
            continue;
        tip += u'\n' + agentName(agent);
        for (const AiLimit *limit : {&usage.session, &usage.week}) {
            const double used = usedNow(*limit, t);
            if (used < 0)
                continue;
            tip += QStringLiteral(" · ") + (limit == &usage.session ? QStringLiteral("5 h") : tr("semana")) + u' '
                + QString::asprintf("%.0f%%", used);
        }
    }
    return tip;
}

QVariantList AiUsageModel::agents() const
{
    QVariantList list;
    const qint64 t = now();
    for (int agent = 0; agent < kAiAgents; ++agent) {
        const bool claude = agent == int(AiAgent::Claude);
        if (!(claude ? m_claude : m_codex))
            continue;
        const AiUsage &usage = m_usage[agent];
        QVariantMap entry;
        entry[QStringLiteral("name")] = agentName(agent);
        entry[QStringLiteral("updated")] = usage.writtenAt > 0 ? updatedText(usage.writtenAt, t) : QString();
        QVariantList limits;
        for (const AiLimit *limit : {&usage.session, &usage.week}) {
            const double used = usedNow(*limit, t);
            if (used < 0)
                continue;
            QVariantMap row;
            row[QStringLiteral("label")] = limit == &usage.session ? tr("Sessão de 5 horas") : tr("Semana");
            row[QStringLiteral("percent")] = QString::asprintf("%.0f%%", used);
            row[QStringLiteral("fill")] = used / 100;
            row[QStringLiteral("color")] = colorOf(used);
            const QString left = timeLeft(limit->resetsAt, t);
            row[QStringLiteral("left")] = left.isEmpty() ? QString()
                                                         : tr("Recomeça em") + u' ' + left + QStringLiteral(" · ")
                                                             + resetTime(limit->resetsAt, t);
            limits.append(row);
        }
        entry[QStringLiteral("limits")] = limits;
        QStringList notes;
        bool copy = false;
        if (!usage.known()) {
            if (!claude) {
                notes << tr("O Codex guarda os limites nos logs dele neste PC: eles aparecem depois da próxima resposta dele");
            } else {
                notes << tr("Só o Claude Code no terminal: o app de desktop do Claude não deixa os limites neste PC");
                // Sem escrita ainda: como ter os limites (a linha vai para o script da linha de status;
                // no Linux o shell é o do usuário, sem a escolha entre Git Bash e PowerShell do mod).
                notes << (usage.writtenAt > 0
                              ? tr("O Claude Code informa os limites com um plano Pro ou Max, depois da primeira resposta numa sessão")
                              : tr("O Claude Code passa os limites para a linha de status dele: copie a linha para o script dela, "
                                   "depois que ele lê a entrada com input=$(cat) (veja as Configurações)"));
                copy = usage.writtenAt <= 0;
            }
        }
        entry[QStringLiteral("notes")] = notes;
        entry[QStringLiteral("copy")] = copy;
        list.append(entry);
    }
    return list;
}
