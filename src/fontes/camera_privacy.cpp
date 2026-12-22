#include "camera_privacy.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>

#include <algorithm>
#include <climits>
#include <cstdio>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <sys/inotify.h>
#include <unistd.h>

namespace {
// O arquivo que um link de /proc/<pid>/fd aponta é um nó de vídeo (/dev/video0, /dev/video12...).
bool isVideoNode(const QString &target)
{
    static const QString prefix = QStringLiteral("/dev/video");
    if (!target.startsWith(prefix))
        return false;
    const QString number = target.mid(prefix.size());
    bool ok = false;
    number.toUInt(&ok);
    return ok;
}

// Para onde o link aponta, mesmo que o alvo não exista (um socket, um nó de vídeo de mentira).
QString linkTarget(const QString &path)
{
    char buffer[PATH_MAX];
    const ssize_t size = ::readlink(QFile::encodeName(path).constData(), buffer, sizeof(buffer) - 1);
    return size > 0 ? QFile::decodeName(QByteArray(buffer, int(size))) : QString();
}

// Algum fd do processo é um nó de vídeo. Direto no sistema: são milhares de links por varredura, e
// montar um QDir e um QString para cada um custava 120 ms por segundo (22/12/2026).
bool holdsVideo(int proc, const char *pid)
{
    char path[64];
    std::snprintf(path, sizeof(path), "%s/fd", pid);
    const int fd = ::openat(proc, path, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (fd < 0)
        return false; // de outro usuário, ou já acabou
    DIR *dir = ::fdopendir(fd);
    if (!dir) {
        ::close(fd);
        return false;
    }
    bool found = false;
    while (const dirent *entry = ::readdir(dir)) {
        if (entry->d_name[0] == '.')
            continue;
        char target[64];
        const ssize_t size = ::readlinkat(fd, entry->d_name, target, sizeof(target) - 1);
        if (size <= 10 || size >= ssize_t(sizeof(target) - 1) || std::memcmp(target, "/dev/video", 10) != 0)
            continue;
        target[size] = 0;
        if (isVideoNode(QString::fromLatin1(target))) {
            found = true;
            break;
        }
    }
    ::closedir(dir);
    return found;
}

// O nome do programa do processo: o arquivo do executável, ou `comm` (15 letras) se o /proc não
// deixa ler o link.
QString programOf(const QDir &process)
{
    const QString exe = linkTarget(process.filePath(QStringLiteral("exe")));
    if (!exe.isEmpty())
        return QFileInfo(exe).fileName();
    QFile comm(process.filePath(QStringLiteral("comm")));
    if (comm.open(QIODevice::ReadOnly))
        return QString::fromUtf8(comm.readLine()).trimmed();
    return {};
}
}

CameraPrivacy::CameraPrivacy(const QString &procRoot, int intervalMs, CameraClients *clients, QObject *parent, const QString &videoRoot)
    : PrivacySource(parent)
    , m_clients(clients)
    , m_root(procRoot)
    , m_videoRoot(videoRoot.isEmpty() && procRoot == QLatin1String("/proc") ? QStringLiteral("/dev") : videoRoot)
    , m_intervalMs(intervalMs)
    , m_ownPid(QCoreApplication::applicationPid())
{
    m_timer.setInterval(intervalMs);
    m_eventRescan.setSingleShot(true);
    m_eventRescan.setInterval(25);
    connect(&m_eventRescan, &QTimer::timeout, this, [this] {
        if (!watching()) return;
        if (m_rebuildEvents) {
            m_rebuildEvents = false;
            startEvents();
        }
        rescan();
    });
    connect(&m_timer, &QTimer::timeout, this, &CameraPrivacy::poll);
    if (m_clients)
        connect(m_clients, &CameraClients::changed, this, [this] {
            if (watching())
                rescan();
        });
    publish({}, probe());
}

CameraPrivacy::~CameraPrivacy()
{
    stopEvents();
}

void CameraPrivacy::stopEvents()
{
    m_eventRescan.stop();
    m_notifier.reset();
    if (m_eventFd >= 0) ::close(m_eventFd);
    m_eventFd = m_devWatch = -1;
}

bool CameraPrivacy::startEvents()
{
    stopEvents();
    if (m_videoRoot.isEmpty()) return false;
    m_eventFd = ::inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    if (m_eventFd < 0) return false;
    m_devWatch = ::inotify_add_watch(m_eventFd, QFile::encodeName(m_videoRoot).constData(),
        IN_CREATE | IN_DELETE | IN_MOVED_FROM | IN_MOVED_TO | IN_ATTRIB | IN_DELETE_SELF | IN_MOVE_SELF);
    if (m_devWatch < 0) { stopEvents(); return false; }
    const QDir dev(m_videoRoot);
    const auto nodes = dev.entryList({QStringLiteral("video*")}, QDir::AllEntries | QDir::System | QDir::NoDotAndDotDot);
    for (const QString &node : nodes) {
        if (!isVideoNode(QStringLiteral("/dev/") + node)) continue;
        if (::inotify_add_watch(m_eventFd, QFile::encodeName(dev.filePath(node)).constData(),
                IN_OPEN | IN_CLOSE | IN_ATTRIB | IN_DELETE_SELF | IN_MOVE_SELF) < 0) {
            // Um nó sem permissão de observar não pode fazer a privacidade perder cobertura.
            stopEvents(); return false;
        }
    }
    m_notifier = std::make_unique<QSocketNotifier>(m_eventFd, QSocketNotifier::Read);
    connect(m_notifier.get(), &QSocketNotifier::activated, this, [this] { readEvents(); });
    return true;
}

void CameraPrivacy::readEvents()
{
    alignas(inotify_event) char buffer[8192];
    bool relevant = false;
    while (true) {
        const ssize_t n = ::read(m_eventFd, buffer, sizeof(buffer));
        if (n < 0 && errno == EINTR) continue;
        if (n < 0 && errno == EAGAIN) break;
        if (n <= 0) { m_rebuildEvents = relevant = true; break; }
        for (size_t at = 0; at + sizeof(inotify_event) <= size_t(n);) {
            const auto *event = reinterpret_cast<const inotify_event *>(buffer + at);
            if (at + sizeof(inotify_event) + event->len > size_t(n)) break;
            const bool directory = event->wd == m_devWatch;
            const bool video = event->len && isVideoNode(QStringLiteral("/dev/") + QString::fromLocal8Bit(event->name));
            if ((!directory || video) || (event->mask & (IN_Q_OVERFLOW | IN_IGNORED | IN_DELETE_SELF | IN_MOVE_SELF))) {
                relevant = true;
                if (directory || (event->mask & (IN_Q_OVERFLOW | IN_IGNORED | IN_DELETE_SELF | IN_MOVE_SELF)))
                    m_rebuildEvents = true;
            }
            at += sizeof(inotify_event) + event->len;
        }
    }
    if (relevant) m_eventRescan.start();
}

void CameraPrivacy::schedulePoll(bool inUse, bool fallback)
{
    if (!watching()) return;
    // Em uso, a resolução original, mas olhando só quem já segura a câmera (poll).
    // Sem uso, os eventos acordam imediatamente; o polling apenas reconcilia a cada 30 s.
    // Sem os eventos e sem uso, um passo a cada três: a varredura lê os arquivos abertos de todos os programas.
    const int interval = inUse || fallback ? m_intervalMs : eventDriven() ? 30000 : 3 * m_intervalMs;
    if (!m_timer.isActive() || m_timer.interval() != interval) m_timer.start(interval);
}

QString CameraPrivacy::limitNow() const
{
    const QString why = m_clients ? m_clients->unavailable() : tr("a ilha não lê o PipeWire");
    return why.isEmpty() ? QString() : tr("o nome do app que usa a câmera pelo portal (navegador, Flatpak) aparece como “PipeWire”: %1").arg(why);
}

QString CameraPrivacy::probe() const
{
    return QDir(m_root).exists() ? QString() : tr("O /proc não pôde ser lido");
}

QString CameraPrivacy::displayName(const QString &program)
{
    // O servidor de mídia abre a câmera por quem pediu pelo portal: quem pediu não aparece no /proc.
    if (program.startsWith(QLatin1String("pipewire")) || program == QLatin1String("wireplumber"))
        return QStringLiteral("PipeWire");
    return program;
}

void CameraPrivacy::start()
{
    if (m_clients)
        m_clients->setWatching(true);
    startEvents();
    rescan();
}

void CameraPrivacy::stop()
{
    m_timer.stop();
    stopEvents();
    if (m_clients)
        m_clients->setWatching(false);
}

bool CameraPrivacy::hasVideoNodes() const
{
    if (m_videoRoot.isEmpty() || !QDir(m_videoRoot).exists())
        return true; // sem saber onde ficam os nós, olha os processos
    const auto nodes = QDir(m_videoRoot).entryList({QStringLiteral("video*")}, QDir::AllEntries | QDir::System | QDir::NoDotAndDotDot);
    return std::any_of(nodes.begin(), nodes.end(), [](const QString &node) { return isVideoNode(QStringLiteral("/dev/") + node); });
}

bool CameraPrivacy::usersUnchanged() const
{
    const int proc = ::open(QFile::encodeName(m_root).constData(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (proc < 0)
        return false;
    bool same = true;
    for (auto it = m_users.begin(); same && it != m_users.end(); ++it) {
        const QByteArray pid = QByteArray::number(it.key());
        same = holdsVideo(proc, pid.constData())
            && programOf(QDir(QDir(m_root).filePath(QString::fromLatin1(pid)))) == it.value();
    }
    ::close(proc);
    return same;
}

// O passo do relógio. Com os eventos, um app novo acorda a varredura na hora: aqui basta conferir quem já
// usa. A varredura inteira volta a cada 10 passos, por um fd herdado de outro processo.
// Sem os eventos (o limite de vigias do sistema acabou), tenta tê-los de volta de tempos em tempos.
void CameraPrivacy::poll()
{
    ++m_quickPolls;
    if (eventDriven()) {
        if (m_timer.interval() == m_intervalMs && m_quickPolls % 10 != 0 && usersUnchanged())
            return;
    } else if (m_quickPolls % 30 == 0) {
        startEvents();
    }
    rescan();
}

void CameraPrivacy::rescan()
{
    ++m_scanCount;
    m_users.clear();
    const QString reason = probe();
    QStringList names;
    if (watching() && reason.isEmpty() && hasVideoNodes()) {
        const QDir proc(m_root);
        if (DIR *dir = ::opendir(QFile::encodeName(m_root).constData())) {
            QList<qint64> pids;
            while (const dirent *entry = ::readdir(dir)) {
                char *end = nullptr;
                const qint64 pid = std::strtoll(entry->d_name, &end, 10);
                // Um processo de outro usuário não deixa listar o fd: não é da sessão, fica de fora.
                if (end != entry->d_name && *end == 0 && pid != m_ownPid && holdsVideo(::dirfd(dir), entry->d_name))
                    pids << pid;
            }
            ::closedir(dir);
            std::sort(pids.begin(), pids.end());
            for (const qint64 pid : std::as_const(pids)) {
                const QString program = programOf(QDir(proc.filePath(QString::number(pid))));
                m_users.insert(pid, program);
                names << displayName(program);
            }
        }
    }
    // Quem abre pelo servidor aparece como "PipeWire" no /proc: o registro do PipeWire diz quem é (o app,
    // senão o id do Flatpak, senão o programa do pid).
    if (watching() && reason.isEmpty() && m_clients) {
        QStringList apps;
        for (const CameraClient &client : m_clients->clients()) {
            if (client.pid == m_ownPid)
                continue;
            apps << (!client.app.isEmpty() ? client.app
                     : !client.portalAppId.isEmpty() ? client.portalAppId
                     : client.pid > 0 ? programOf(QDir(QDir(m_root).filePath(QString::number(client.pid))))
                                      : QString());
        }
        apps.removeAll(QString());
        if (!apps.isEmpty()) {
            names.removeAll(QStringLiteral("PipeWire"));
            names << apps;
        }
    }
    publish(names, reason, watching() ? limitNow() : QString());
    schedulePoll(!names.isEmpty(), !reason.isEmpty());
}
