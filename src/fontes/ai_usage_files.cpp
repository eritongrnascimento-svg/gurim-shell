#include "ai_usage_files.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QStandardPaths>
#include <QThreadPool>

#include <algorithm>

namespace {
// Quanto do fim de cada arquivo se lê (mod: 256 * 1024, 63242).
constexpr qint64 kTail = 256 * 1024;
// Quantos dias de logs do Codex se olham, e quantos logs se tentam (mod: 63197 e 63312).
constexpr int kCodexDays = 3;
constexpr int kCodexLogs = 4;

// O fim de um arquivo como UTF-8 (com a marca UTF-8 tirada, ou UTF-16 com a marca convertido) e
// quando foi escrito, em segundos Unix; falso se não deu para ler (mod: ReadFileEnd, 63017).
bool fileEnd(const QString &path, qint64 limit, QByteArray *bytes, qint64 *writtenAt)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return false;
    const qint64 size = file.size();
    if (size < 0 || !file.seek(std::max<qint64>(0, size - limit)))
        return false;
    *bytes = file.readAll();
    *writtenAt = QFileInfo(path).lastModified().toSecsSinceEpoch();
    if (bytes->size() >= 2 && uchar((*bytes)[0]) == 0xFF && uchar((*bytes)[1]) == 0xFE)
        *bytes = QString::fromUtf16(reinterpret_cast<const char16_t *>(bytes->constData() + 2), (bytes->size() - 2) / 2).toUtf8();
    else if (bytes->size() >= 3 && uchar((*bytes)[0]) == 0xEF && uchar((*bytes)[1]) == 0xBB && uchar((*bytes)[2]) == 0xBF)
        bytes->remove(0, 3);
    return true;
}

double number(const QJsonValue &value, double otherwise)
{
    return value.isDouble() ? value.toDouble() : otherwise;
}

// Uma das janelas que a linha de status do Claude Code recebe ("five_hour" ou "seven_day":
// "used_percentage" e "resets_at") (mod: ClaudeLimit, 63223).
AiLimit claudeLimit(const QJsonValue &window, int minutes)
{
    AiLimit limit;
    if (window.isObject()) {
        const QJsonObject object = window.toObject();
        limit.used = std::clamp(number(object[QStringLiteral("used_percentage")], -1), -1.0, 100.0);
        limit.resetsAt = qint64(number(object[QStringLiteral("resets_at")], 0));
        limit.minutes = minutes;
    }
    return limit;
}

// Onde termina o valor JSON que começa em `start` (um objeto, na prática); -1 se está cortado
// (mod: JsonValueEnd, 63075).
qsizetype objectEnd(const QByteArray &text, qsizetype start)
{
    int depth = 0;
    bool quoted = false;
    for (qsizetype i = start; i < text.size(); ++i) {
        const char c = text[i];
        if (quoted) {
            if (c == '\\')
                ++i;
            else if (c == '"')
                quoted = false;
        } else if (c == '"') {
            quoted = true;
        } else if (c == '{' || c == '[') {
            ++depth;
        } else if ((c == '}' || c == ']') && --depth == 0) {
            return i + 1;
        }
    }
    return -1;
}

// As pastas de uma pasta, pelo nome do mais novo para o mais velho (os anos, meses e dias do Codex,
// com zeros à esquerda) (mod: NewestEntries, 63143).
QStringList newestFolders(const QString &folder)
{
    QStringList names = QDir(folder).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    std::sort(names.begin(), names.end(), std::greater<QString>());
    return names;
}

struct CodexScan {
    // As pastas olhadas (a das sessões, e o ano, o mês e o dia de cada dia usado).
    QStringList folders;
    // Os logs desses dias, do escrito há menos tempo para o escrito há mais.
    QStringList logs;
};

CodexScan scanCodex(const QString &sessions)
{
    CodexScan scan;
    if (sessions.isEmpty() || !QFileInfo(sessions).isDir())
        return scan;
    scan.folders << sessions;
    QList<QPair<QString, qint64>> logs;
    int days = 0;
    for (const QString &year : newestFolders(sessions)) {
        const QString yearFolder = sessions + u'/' + year;
        scan.folders << yearFolder;
        for (const QString &month : newestFolders(yearFolder)) {
            const QString monthFolder = yearFolder + u'/' + month;
            scan.folders << monthFolder;
            for (const QString &day : newestFolders(monthFolder)) {
                const QString dayFolder = monthFolder + u'/' + day;
                scan.folders << dayFolder;
                for (const QFileInfo &info : QDir(dayFolder).entryInfoList({QStringLiteral("rollout-*.jsonl")}, QDir::Files))
                    logs.append({info.filePath(), info.lastModified().toSecsSinceEpoch()});
                if (++days == kCodexDays)
                    break;
            }
            if (days == kCodexDays)
                break;
        }
        if (days == kCodexDays)
            break;
    }
    std::stable_sort(logs.begin(), logs.end(), [](const auto &a, const auto &b) { return a.second > b.second; });
    for (const auto &log : logs)
        scan.logs << log.first;
    return scan;
}
} // namespace

AiUsageFiles::AiUsageFiles(Options options, QObject *parent)
    : QObject(parent)
    , m_options(std::move(options))
{
    m_readTimer.setSingleShot(true);
    connect(&m_readTimer, &QTimer::timeout, this, &AiUsageFiles::startRead);
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, &AiUsageFiles::changed);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, &AiUsageFiles::changed);
    // Uma vez por minuto: as pastas do Codex olhadas assim que existem, e o que se olha posto em dia
    // (mod: OnAiUsageMinute, 101905).
    m_minute.setInterval(60 * 1000);
    connect(&m_minute, &QTimer::timeout, this, [this] {
        if (!running())
            return;
        const bool before = m_codexWatched;
        rewatch();
        if (!before && m_codexWatched)
            scheduleRead(m_options.readDelayMs);
    });
}

AiUsageFiles::Options AiUsageFiles::systemOptions()
{
    Options options;
    options.claudeFile = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/claude-status.json");
    // Mod: CodexSessionsFolder, 63171 (CODEX_HOME, ou a pasta .codex do usuário).
    QString home = qEnvironmentVariable("CODEX_HOME");
    if (home.isEmpty())
        home = QDir::homePath() + QStringLiteral("/.codex");
    options.codexSessions = home + QStringLiteral("/sessions");
    options.appDirs = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    return options;
}

bool AiUsageFiles::readClaude(const QString &file, AiUsage *usage)
{
    QByteArray bytes;
    qint64 writtenAt = 0;
    QJsonParseError error;
    if (file.isEmpty() || !fileEnd(file, kTail, &bytes, &writtenAt))
        return false;
    const QJsonDocument document = QJsonDocument::fromJson(bytes, &error);
    if (error.error != QJsonParseError::NoError || !document.isObject())
        return false;
    const QJsonObject limits = document.object()[QStringLiteral("rate_limits")].toObject();
    usage->session = claudeLimit(limits[QStringLiteral("five_hour")], 5 * 60);
    usage->week = claudeLimit(limits[QStringLiteral("seven_day")], 7 * 24 * 60);
    usage->writtenAt = writtenAt;
    return true;
}

bool AiUsageFiles::readCodexLog(const QString &log, AiUsage *usage)
{
    QByteArray text;
    qint64 writtenAt = 0;
    if (!fileEnd(log, kTail, &text, &writtenAt))
        return false;
    const QByteArray key = QByteArrayLiteral("\"rate_limits\":");
    for (qsizetype at = text.lastIndexOf(key); at >= 0; at = at > 0 ? text.lastIndexOf(key, at - 1) : -1) {
        qsizetype start = at + key.size();
        while (start < text.size() && QChar::isSpace(uchar(text[start])))
            ++start;
        const qsizetype end = start < text.size() && text[start] == '{' ? objectEnd(text, start) : -1;
        if (end < 0)
            continue;
        const QJsonDocument document = QJsonDocument::fromJson(text.mid(start, end - start));
        if (!document.isObject())
            continue;
        const QJsonObject limits = document.object();
        AiUsage read;
        read.writtenAt = writtenAt;
        for (const QString name : {QStringLiteral("primary"), QStringLiteral("secondary")}) {
            const QJsonValue window = limits[name];
            if (!window.isObject())
                continue;
            const QJsonObject object = window.toObject();
            AiLimit limit;
            limit.used = std::clamp(number(object[QStringLiteral("used_percent")], -1), -1.0, 100.0);
            limit.minutes = int(number(object[QStringLiteral("window_minutes")], 0));
            limit.resetsAt = qint64(number(object[QStringLiteral("resets_at")], 0));
            // Versões antigas: quanto falta até lá, a partir da hora do log (mod 63286).
            if (!limit.resetsAt && object[QStringLiteral("resets_in_seconds")].isDouble())
                limit.resetsAt = writtenAt + qint64(object[QStringLiteral("resets_in_seconds")].toDouble());
            // Menos de um dia: o da sessão (mod 63292).
            const bool session = limit.minutes > 0 ? limit.minutes < 24 * 60 : name == QLatin1String("primary");
            (session ? read.session : read.week) = limit;
        }
        if (read.known()) {
            *usage = read;
            return true;
        }
    }
    return false;
}

QStringList AiUsageFiles::newestCodexLogs(const QString &sessions)
{
    return scanCodex(sessions).logs;
}

bool AiUsageFiles::readCodex(const QString &sessions, AiUsage *usage)
{
    int tried = 0;
    for (const QString &log : newestCodexLogs(sessions)) {
        if (readCodexLog(log, usage))
            return true;
        if (++tried == kCodexLogs)
            break;
    }
    return false;
}

QString AiUsageFiles::appIcon(AiAgent agent, const QStringList &appDirs)
{
    // shortcut: ids de .desktop que os pacotes dos apps costumam ter; confirmar no Plasma real.
    static const QStringList claude{QStringLiteral("claude-desktop"), QStringLiteral("claude"), QStringLiteral("com.anthropic.Claude")};
    static const QStringList codex{QStringLiteral("codex"), QStringLiteral("codex-desktop"), QStringLiteral("com.openai.Codex")};
    for (const QString &id : agent == AiAgent::Claude ? claude : codex) {
        for (const QString &dir : appDirs) {
            QFile file(dir + u'/' + id + QStringLiteral(".desktop"));
            if (!file.open(QIODevice::ReadOnly))
                continue;
            while (!file.atEnd()) {
                const QByteArray line = file.readLine().trimmed();
                if (line.startsWith("Icon=") && line.size() > 5)
                    return QString::fromUtf8(line.mid(5));
            }
            return id;
        }
    }
    return {};
}

AiUsageRead AiUsageFiles::readAll(const Options &options)
{
    AiUsageRead read;
    // Só vale o do Claude Code lido inteiro, ou sem o arquivo (mod 63481).
    read.claudeRead = readClaude(options.claudeFile, &read.claude) || !QFileInfo::exists(options.claudeFile);
    readCodex(options.codexSessions, &read.codex);
    read.claudeIcon = appIcon(AiAgent::Claude, options.appDirs);
    read.codexIcon = appIcon(AiAgent::Codex, options.appDirs);
    return read;
}

bool AiUsageFiles::prepareClaudeFile() const
{
    const QFileInfo info(m_options.claudeFile);
    if (m_options.claudeFile.isEmpty() || !QDir().mkpath(info.absolutePath()))
        return false;
    QFile::setPermissions(info.absolutePath(), QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
    QFile file(m_options.claudeFile);
    // Aberto para acrescentar: o que já tem fica, e o que não tem nasce vazio.
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append))
        return false;
    return file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
}

void AiUsageFiles::want(QObject *who, bool claude)
{
    const bool had = running();
    if (!m_wanters.contains(who))
        connect(who, &QObject::destroyed, this, [this, who] { release(who); });
    m_wanters.insert(who, claude);
    // O arquivo do Claude Code só é feito com ele ligado (mod 101858).
    if (claude)
        prepareClaudeFile();
    if (!had)
        m_minute.start();
    rewatch();
    // Ao primeiro pedido lê já; a um pedido novo com a leitura correndo, de novo, para ele também
    // ter o que há (mod: a leitura única do começo, 63467).
    scheduleRead(0);
}

void AiUsageFiles::release(QObject *who)
{
    if (m_wanters.remove(who) == 0 || running())
        return;
    // O último saiu: nada mais se olha nem se lê (mod: StopAiUsageWatch, 101880).
    m_minute.stop();
    m_readTimer.stop();
    m_again = false;
    m_codexWatched = false;
    if (!m_watcher.files().isEmpty())
        m_watcher.removePaths(m_watcher.files());
    if (!m_watcher.directories().isEmpty())
        m_watcher.removePaths(m_watcher.directories());
}

QStringList AiUsageFiles::watchedPaths() const
{
    return m_watcher.files() + m_watcher.directories();
}

QStringList AiUsageFiles::wantedPaths(bool *codexThere) const
{
    QStringList paths;
    // O Claude Code: a pasta (o arquivo pode nascer ou ser trocado) e o arquivo (cada escrita).
    if (!m_options.claudeFile.isEmpty()) {
        const QFileInfo info(m_options.claudeFile);
        if (info.dir().exists())
            paths << info.absolutePath();
        if (info.exists())
            paths << info.absoluteFilePath();
    }
    // O Codex: as pastas até os últimos dias (um dia novo nasce numa delas) e os logs mais novos
    // (cada escrita; mod: o aviso de mudança recursivo, 63461).
    const CodexScan scan = scanCodex(m_options.codexSessions);
    *codexThere = !scan.folders.isEmpty();
    paths << scan.folders << scan.logs.mid(0, kCodexLogs);
    return paths;
}

bool AiUsageFiles::rewatch()
{
    bool codex = false;
    const QStringList wanted = wantedPaths(&codex);
    m_codexWatched = codex;
    const QSet<QString> set(wanted.begin(), wanted.end());
    const QStringList watched = watchedPaths();
    const QSet<QString> had(watched.begin(), watched.end());
    QStringList stale, fresh;
    for (const QString &path : watched)
        if (!set.contains(path))
            stale << path;
    for (const QString &path : wanted)
        if (!had.contains(path))
            fresh << path;
    if (!stale.isEmpty())
        m_watcher.removePaths(stale);
    if (!fresh.isEmpty())
        m_watcher.addPaths(fresh);
    // O que começou a ser olhado agora pode ter mudado antes: quem chama lê de novo.
    return !fresh.isEmpty();
}

void AiUsageFiles::changed()
{
    if (!running())
        return;
    if (m_reading) {
        m_again = true;
        return;
    }
    // Um instante depois da primeira mudança de uma rajada (mod 63500).
    if (!m_readTimer.isActive())
        scheduleRead(m_options.readDelayMs);
}

void AiUsageFiles::scheduleRead(int delayMs)
{
    if (m_reading) {
        m_again = true;
        return;
    }
    // Nunca antes de alguns segundos da última leitura (mod: readBefore + kAiUsageGapMs, 63502); a
    // primeira, de quem chega, vem logo (delayMs 0 só vale sem leitura recente).
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const qint64 at = std::max(now + delayMs, m_lastRead + (delayMs == 0 ? 0 : m_options.readGapMs));
    const int wait = int(std::max<qint64>(0, at - now));
    // Uma leitura já marcada para antes fica onde está.
    if (m_readTimer.isActive() && m_readTimer.remainingTime() <= wait)
        return;
    m_readTimer.start(wait);
}

void AiUsageFiles::startRead()
{
    if (!running() || m_reading)
        return;
    m_reading = true;
    m_again = false;
    m_lastRead = QDateTime::currentMSecsSinceEpoch();
    QThreadPool::globalInstance()->start([self = QPointer(this), options = m_options] {
        const AiUsageRead result = readAll(options);
        if (self)
            QMetaObject::invokeMethod(self.data(), [self, result] {
                if (!self)
                    return;
                self->m_reading = false;
                // Parado enquanto lia: o que leu não vai a ninguém (mod 63487).
                if (!self->running())
                    return;
                const bool added = self->rewatch();
                emit self->read(result);
                if (self->m_again || added)
                    self->scheduleRead(self->m_options.readDelayMs);
            }, Qt::QueuedConnection);
    });
}
