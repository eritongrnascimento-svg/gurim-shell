#include "trash_source.h"

#include <KConfig>
#include <KConfigGroup>

#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QPointer>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QThreadPool>

#include <sys/stat.h>
#include <unistd.h>

namespace {

constexpr QDir::Filters kAll = QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System;

// Um arquivo, link (sem seguir) ou pasta com tudo o que tem; uma pasta apagada sem permissão de
// escrita é aberta antes (o dono sempre pode, e o Dolphin faz o mesmo).
bool removeEntry(const QString &path)
{
    const QFileInfo info(path);
    if (info.isSymLink() || !info.isDir())
        return QFile::remove(path);
    QFile::setPermissions(path, info.permissions() | QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
    bool ok = true;
    for (const QString &name : QDir(path).entryList(kAll))
        ok = removeEntry(path + u'/' + name) && ok;
    return QDir().rmdir(path) && ok;
}

} // namespace

TrashSource::TrashSource(const QStringList &roots, const QString &statusFile, QObject *parent)
    : QObject(parent)
    , m_roots(roots)
    , m_statusFile(statusFile)
{
    m_settle.setSingleShot(true);
    m_settle.setInterval(kSettleMs);
    connect(&m_settle, &QTimer::timeout, this, &TrashSource::recount);
    // O que mudou não importa: ela é contada de novo (mod 118895-118904).
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this] {
        watch();
        m_settle.start();
    });
}

QString TrashSource::homeRoot()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QLatin1String("/Trash");
}

QStringList TrashSource::systemRoots()
{
    QStringList roots{homeRoot()};
    const QString uid = QString::number(::getuid());
    for (const QStorageInfo &volume : QStorageInfo::mountedVolumes()) {
        if (!volume.isValid() || !volume.isReady() || !volume.device().startsWith("/dev/"))
            continue;
        const QString top = volume.rootPath();
        QStringList candidates{top + QLatin1String("/.Trash-") + uid};
        // $topdir/.Trash só vale como pasta de verdade, com o bit "sticky" (especificação).
        struct stat shared {};
        if (::lstat(QFile::encodeName(top + QLatin1String("/.Trash")).constData(), &shared) == 0 && S_ISDIR(shared.st_mode)
            && (shared.st_mode & S_ISVTX))
            candidates.prepend(top + QLatin1String("/.Trash/") + uid);
        for (const QString &candidate : std::as_const(candidates))
            // Um link no lugar da lixeira não é seguido: esvaziar apagaria o destino dele.
            if (!QFileInfo(candidate).isSymLink() && QFileInfo(candidate).isDir() && !roots.contains(candidate))
                roots << candidate;
    }
    return roots;
}

QString TrashSource::systemStatusFile()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QLatin1String("/trashrc");
}

TrashSource::Count TrashSource::count(const QStringList &roots)
{
    Count total;
    qlonglong bytes = 0;
    for (const QString &root : roots) {
        const QString files = root + QLatin1String("/files");
        total.items += QDir(files).entryList(kAll).size();
        QDirIterator it(files, kAll, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QFileInfo info(it.next());
            if (info.isSymLink())
                bytes += QFile::encodeName(info.symLinkTarget()).size(); // o do link, como o lstat
            else if (!info.isDir())
                bytes += info.size();
        }
    }
    total.kilobytes = bytes / 1024;
    return total;
}

bool TrashSource::empty(const QStringList &roots)
{
    bool ok = true;
    for (const QString &root : roots) {
        for (const char *part : {"/files", "/info"}) {
            const QString folder = root + QLatin1String(part);
            if (QFileInfo(root).isSymLink() || QFileInfo(folder).isSymLink())
                continue; // nunca apaga o que um link no lugar da lixeira aponta
            for (const QString &name : QDir(folder).entryList(kAll))
                ok = removeEntry(folder + u'/' + name) && ok;
        }
        const QString sizes = root + QLatin1String("/directorysizes");
        if (QFileInfo::exists(sizes))
            ok = QFile::remove(sizes) && ok;
    }
    return ok;
}

void TrashSource::watch()
{
    // A pasta da lixeira pessoal pode nem existir ainda (nasce com o primeiro arquivo apagado):
    // a de cima avisa. As dos volumes só são vistas se já existem.
    QStringList paths;
    for (const QString &root : std::as_const(m_roots))
        paths << root << root + QLatin1String("/files") << root + QLatin1String("/info");
    if (!m_roots.isEmpty())
        paths << QFileInfo(m_roots.first()).absolutePath();
    for (const QString &path : std::as_const(paths))
        if (QFileInfo(path).isDir() && !m_watcher.directories().contains(path))
            m_watcher.addPath(path);
}

void TrashSource::start()
{
    watch();
    recount();
}

void TrashSource::stop()
{
    if (!m_watcher.directories().isEmpty())
        m_watcher.removePaths(m_watcher.directories());
    m_settle.stop();
}

void TrashSource::recount()
{
    if (m_counting) {
        m_again = true;
        return;
    }
    m_counting = true;
    QPointer<TrashSource> self(this);
    const QStringList roots = m_roots;
    QThreadPool::globalInstance()->start([self, roots] {
        const Count result = count(roots);
        QMetaObject::invokeMethod(
            QCoreApplication::instance(),
            [self, result] {
                if (!self)
                    return;
                self->m_counting = false;
                emit self->counted(result.items, result.kilobytes);
                if (self->m_again) {
                    self->m_again = false;
                    self->recount();
                }
            },
            Qt::QueuedConnection);
    });
}

void TrashSource::emptyAll()
{
    if (m_emptying)
        return;
    m_emptying = true;
    QPointer<TrashSource> self(this);
    const QStringList roots = m_roots;
    QThreadPool::globalInstance()->start([self, roots] {
        const bool ok = empty(roots);
        QMetaObject::invokeMethod(
            QCoreApplication::instance(),
            [self, ok] {
                if (!self)
                    return;
                self->m_emptying = false;
                if (ok)
                    self->updateStatusFile(true);
                emit self->emptied(ok);
            },
            Qt::QueuedConnection);
    });
}

// O trashrc é o que o Dolphin e o Plasma leem para pôr o ícone da lixeira cheio ou vazio.
void TrashSource::updateStatusFile(bool isEmpty) const
{
    if (m_statusFile.isEmpty())
        return;
    KConfig config(m_statusFile, KConfig::SimpleConfig);
    config.group(QStringLiteral("Status")).writeEntry("Empty", isEmpty);
    config.sync();
}
