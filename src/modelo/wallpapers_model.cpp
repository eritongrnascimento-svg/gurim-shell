#include "wallpapers_model.h"

#include "folders_model.h" // cachedThumbnail

#include <QCollator>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QImageReader>
#include <QSet>
#include <QFileInfo>
#include <QPointer>
#include <QThreadPool>

#include <algorithm>

// Mod: kWallpaperTypes (72361), sem diferença de maiúsculas (_wcsicmp); sem as pastas; na ordem do
// Explorador (StrCmpLogicalW: os números pelo valor), como o Dolphin ordena pelo nome.
// shortcut: o mod corta em 300 na ordem em que o sistema as dá e só então ordena; aqui, que essa
// ordem não é a de ninguém, ordena e então corta. Igual com até 300 imagens.
// Além dos do mod, tudo o que o Qt desta máquina sabe ler (HEIC, AVIF, JPEG XL, TIFF... conforme os
// plugins instalados; o Plasma lê pelos mesmos), menos o que não é foto: vetores, documentos e ícones.
QStringList WallpapersModel::types()
{
    static const QStringList types = [] {
        QStringList found{QStringLiteral("*.jfif")};
        const QSet<QByteArray> never{"svg", "svgz", "pdf", "eps", "epsf", "epsi", "ico", "icns", "cur", "ani"};
        for (const QByteArray &format : QImageReader::supportedImageFormats())
            if (!never.contains(format))
                found << QStringLiteral("*.") + QString::fromLatin1(format);
        return found;
    }();
    return types;
}

QStringList WallpapersModel::list(const QString &folder)
{
    if (folder.isEmpty())
        return {};
    const QDir dir(folder);
    QStringList paths;
    for (const QFileInfo &info : dir.entryInfoList(types(), QDir::Files | QDir::Hidden)) // (o filtro do QDir não diferencia maiúsculas)
        paths << info.filePath();
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(paths.begin(), paths.end(), [&](const QString &a, const QString &b) { return collator.compare(a, b) < 0; });
    if (paths.size() > kMost)
        paths.resize(kMost);
    return paths;
}

QString WallpapersModel::folderName() const
{
    return m_folder.isEmpty() ? QString() : QFileInfo(QDir::cleanPath(m_folder)).fileName();
}

QVariantList WallpapersModel::pictures() const
{
    QVariantList page;
    const int first = m_page * kPageSize;
    for (int i = first; i < first + kPageSize && i < m_pictures.size(); ++i) {
        const Picture &p = m_pictures.at(i);
        page.append(QVariantMap{{QStringLiteral("path"), p.path},
                                {QStringLiteral("name"), p.path.section(u'/', -1)},
                                {QStringLiteral("thumb"), p.thumb.isEmpty() ? QUrl() : QUrl::fromLocalFile(p.thumb)}});
    }
    return page;
}

void WallpapersModel::setTransition(int transition)
{
    transition = std::clamp(transition, 0, TransitionCount - 1); // mod 98083
    if (transition == m_transition)
        return;
    m_transition = transition;
    emit changed();
}

void WallpapersModel::read(const QString &folder, std::function<void(const QList<Picture> &)> done)
{
    const QString thumbRoot = m_thumbRoot;
    QPointer<WallpapersModel> self(this);
    QThreadPool::globalInstance()->start([folder, thumbRoot, self, done] {
        QList<Picture> pictures;
        for (const QString &path : list(folder)) {
            // A miniatura do cache (a do Dolphin), ou a própria imagem, que o painel lê já reduzida
            // (no mod, a do cache do Windows, que a faz se faltar: IShellItemImageFactory, 72439).
            const QString thumb = thumbRoot.isEmpty()
                ? QString()
                : cachedThumbnail(thumbRoot, path, QFileInfo(path).lastModified().toSecsSinceEpoch(),
                                  {QStringLiteral("large"), QStringLiteral("normal")});
            pictures.append({path, thumb.isEmpty() ? path : thumb});
        }
        QMetaObject::invokeMethod(
            QCoreApplication::instance(),
            [self, done, pictures] {
                if (self)
                    done(pictures);
            },
            Qt::QueuedConnection);
    });
}

void WallpapersModel::readPanel()
{
    m_paths.clear();
    m_pictures.clear();
    m_page = 0;
    m_loading = !m_folder.isEmpty();
    emit changed();
    if (m_folder.isEmpty())
        return;
    const int generation = ++m_generation;
    read(m_folder, [this, generation](const QList<Picture> &pictures) {
        if (generation != m_generation)
            return;
        m_loading = false;
        m_pictures = pictures;
        for (const Picture &p : pictures)
            m_paths << p.path;
        emit changed();
    });
}

void WallpapersModel::panelOpened()
{
    if (m_stored != m_folder || m_paths.isEmpty()) {
        m_folder = m_stored;
        readPanel();
    }
}

bool WallpapersModel::turnPage(int delta)
{
    const int page = std::clamp(m_page + (delta < 0 ? 1 : -1), 0, std::max(0, pageCount() - 1));
    if (page == m_page)
        return false;
    m_page = page;
    emit changed();
    return true;
}

void WallpapersModel::choose(int cell)
{
    const int index = m_page * kPageSize + cell;
    if (cell < 0 || index >= m_paths.size())
        return;
    emit closeRequested();
    change(m_paths, index);
}

void WallpapersModel::chooseTransition(int transition)
{
    setTransition(transition);
    emit transitionChosen(m_transition);
}

void WallpapersModel::folderPicked(const QUrl &folder)
{
    const QString path = folder.toLocalFile();
    if (path.isEmpty())
        return;
    m_stored = path;
    emit folderChosen(path);
    m_folder = path;
    readPanel();
}

void WallpapersModel::step(int step)
{
    if (m_list.isEmpty()) {
        if (m_listing)
            return;
        m_listing = true;
        read(m_stored, [this, step](const QList<Picture> &pictures) {
            m_listing = false;
            // Nenhuma (ou nenhuma pasta escolhida ainda): o painel, para escolher (mod 118927).
            if (pictures.isEmpty()) {
                emit openPanelRequested();
                return;
            }
            for (const Picture &p : pictures)
                m_list << p.path;
            m_index = -1;
            this->step(step);
        });
        return;
    }
    const int count = int(m_list.size());
    change(m_list, m_index < 0 ? (step > 0 ? 0 : count - 1) : ((m_index + step) % count + count) % count);
}

void WallpapersModel::change(const QStringList &paths, int index)
{
    if (index < 0 || index >= paths.size() || m_busy)
        return;
    m_list = paths;
    m_index = index;
    m_busy = true;
    emit changeRequested(paths.at(index), m_transition);
}
