#include "shelf_model.h"

#include "folders_model.h" // cachedThumbnail e qtReadsImage

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QIcon>
#include <QMimeDatabase>

#include <algorithm>
#include <iterator>
#include <utility>

int ShelfModel::limit() const
{
    return kLimits[std::clamp(m_limitChoice, 0, int(std::size(kLimits)) - 1)];
}

void ShelfModel::setText(const QString &text)
{
    QStringList paths;
    for (const QString &line : text.split(u'\n'))
        if (!line.isEmpty())
            paths << line;
    if (paths == m_paths)
        return;
    // (Um limite menor escolhido desde então: os mais antigos saem, e fica guardado; mod 67806.)
    const bool cut = paths.size() > limit();
    setPaths(paths, cut);
}

void ShelfModel::setLimitChoice(int choice)
{
    m_limitChoice = choice;
    if (m_paths.size() > limit())
        setPaths(m_paths, true);
}

void ShelfModel::setThumbnails(bool on)
{
    if (on == m_thumbnails)
        return;
    m_thumbnails = on;
    rebuild();
    emit changed();
}

void ShelfModel::setThumbnailRoot(const QString &root)
{
    m_thumbRoot = root;
    rebuild();
    emit changed();
}

void ShelfModel::setPaths(const QStringList &paths, bool store)
{
    m_paths = paths;
    if (m_paths.size() > limit())
        m_paths.resize(limit());
    rebuild();
    emit changed();
    if (store)
        emit edited();
}

// Mod: AddToShelf (67817). No Linux os nomes diferem por maiúsculas: a comparação é exata (o
// mod ignora a caixa, _wcsicmp, como o Windows).
int ShelfModel::add(const QList<QUrl> &urls)
{
    QStringList paths = m_paths;
    int taken = 0;
    for (const QUrl &url : urls) {
        if (!url.isLocalFile())
            continue;
        const QString path = QDir::cleanPath(url.toLocalFile());
        // (Um caminho com quebra de linha quebraria o valor guardado, um por linha.)
        if (path.isEmpty() || path.size() > kPathMost || path.contains(u'\n'))
            continue;
        ++taken;
        paths.removeAll(path);
        paths.prepend(path);
    }
    if (taken) {
        setPaths(paths, true);
        emit added();
    }
    return taken;
}

void ShelfModel::remove(const QString &path)
{
    if (!m_paths.contains(path))
        return;
    QStringList paths = m_paths;
    paths.removeAll(path);
    setPaths(paths, true);
}

void ShelfModel::clear()
{
    if (!m_paths.isEmpty())
        setPaths({}, true);
}

// Mod: OnOpen (68035) e PruneShelf (67856).
// shortcut: todo caminho é conferido, também o de um compartilhamento de rede montado, que o mod
// deixa como está (um servidor dormindo seguraria a ilha). Trocar se alguém guardar arquivos de
// rede aqui.
void ShelfModel::panelOpened()
{
    QStringList kept;
    for (const QString &path : std::as_const(m_paths))
        if (QFileInfo::exists(path))
            kept << path;
    m_asking = false;
    m_dragOnce = 0;
    if (kept != m_paths)
        setPaths(kept, true);
    else {
        rebuild(); // as miniaturas feitas desde a última vez (mod: m_thumbs.ForgetBitmaps)
        emit changed();
    }
}

void ShelfModel::open(const QString &path)
{
    emit closeRequested();
    emit openRequested(QUrl::fromLocalFile(path));
}

// Mod: DragOut (68365) e FolderDragAsks (43246).
void ShelfModel::startDrag(const QString &path)
{
    if (m_asking || m_dragging || !m_paths.contains(path))
        return;
    const int choice = m_dragOnce ? m_dragOnce : m_dragChoice;
    if (choice == 0 || choice == 3) {
        m_asking = true;
        m_askRemember = choice == 0;
        emit changed();
        return;
    }
    m_dragOnce = 0;
    // Sumido do lugar: sai da prateleira (mod 68396).
    if (!QFileInfo::exists(path)) {
        remove(path);
        return;
    }
    m_dragging = true;
    m_dragPath = path;
    emit changed();
    emit dragRequested(path, choice == 2 ? Qt::MoveAction : Qt::CopyAction);
}

void ShelfModel::dragDone(int action)
{
    if (!m_dragging)
        return;
    m_dragging = false;
    const QString path = std::exchange(m_dragPath, QString());
    // Movido pelo app que o recebeu, ou já não está onde estava (mod 68408-68413).
    if (action == Qt::MoveAction || !QFileInfo::exists(path)) {
        QStringList paths = m_paths;
        paths.removeAll(path);
        setPaths(paths, true);
        return;
    }
    emit changed();
}

// Mod 68281-68292: lembrada (também nas configurações), ou só para o próximo arrasto.
void ShelfModel::answer(int choice)
{
    if (!m_asking || (choice != 1 && choice != 2))
        return;
    if (m_askRemember) {
        m_dragChoice = choice;
        emit dragChoiceChosen(choice);
    } else {
        m_dragOnce = choice;
    }
    m_asking = false;
    emit changed();
}

void ShelfModel::toggleRemember()
{
    m_askRemember = !m_askRemember;
    emit changed();
}

// Mod: Draw (68093-68156) e TypeIcon (68416): o nome e a pasta de cada um, a miniatura ou o
// ícone do tipo (pela extensão; o das pastas).
void ShelfModel::rebuild()
{
    static const QMimeDatabase mimes;
    m_files.clear();
    for (const QString &path : std::as_const(m_paths)) {
        const QFileInfo info(path);
        const bool folder = info.isDir();
        const qsizetype slash = path.lastIndexOf(u'/');
        const QMimeType mime = folder ? mimes.mimeTypeForName(QStringLiteral("inode/directory"))
                                      : mimes.mimeTypeForFile(path, QMimeDatabase::MatchExtension);
        const QString icon = QIcon::hasThemeIcon(mime.iconName())          ? mime.iconName()
            : QIcon::hasThemeIcon(mime.genericIconName()) ? mime.genericIconName()
                                                          : QStringLiteral("unknown");
        QString thumb;
        if (m_thumbnails && !folder && info.exists()) {
            // (A do cache, como a do Explorador no mod, ThumbnailCache 67052; lida na hora: são no
            // máximo 30.)
            thumb = m_thumbRoot.isEmpty() ? QString()
                                          : cachedThumbnail(m_thumbRoot, path, info.lastModified().toSecsSinceEpoch(),
                                                            {QStringLiteral("normal"), QStringLiteral("large")});
            if (thumb.isEmpty() && qtReadsImage(info.fileName()))
                thumb = path;
        }
        m_files.append(QVariantMap{
            {QStringLiteral("path"), path},
            {QStringLiteral("name"), slash < 0 ? path : path.mid(slash + 1)},
            {QStringLiteral("folder"), slash < 0 ? QString() : path.left(slash)},
            {QStringLiteral("folderItem"), folder},
            {QStringLiteral("icon"), icon},
            {QStringLiteral("thumb"), thumb.isEmpty() ? QUrl() : QUrl::fromLocalFile(thumb)},
        });
    }
}
