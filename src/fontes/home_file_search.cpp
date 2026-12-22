#include "home_file_search.h"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QLocale>
#include <QRegularExpression>
#include <QUrl>
#include <QCryptographicHash>
#include <QDateTime>
#include <QSet>

#include <algorithm>

namespace {
QString normaliza(QString text)
{
    text = text.normalized(QString::NormalizationForm_D);
    QString out;
    out.reserve(text.size());
    for (const QChar c : text.toCaseFolded())
        if (c.category() != QChar::Mark_NonSpacing)
            out.append(c);
    return out;
}

bool pathIsInside(const QString &path, const QString &root)
{
    const QString full = QFileInfo(path).absoluteFilePath();
    const QString prefix = root.endsWith(QDir::separator()) ? root : root + QDir::separator();
    return full == root || full.startsWith(prefix);
}

struct FileHit {
    int rank = 99;
    qint64 modified = 0;
    QString path;
    QVariantMap value;
};

// Pastas que guardam o que os programas usam por dentro, não documentos do usuário.
bool isSystemFolder(const QString &name)
{
    static const QSet<QString> folders{
        QStringLiteral("node_modules"), QStringLiteral("__pycache__"), QStringLiteral("site-packages"),
        QStringLiteral("dist-packages"), QStringLiteral("venv"), QStringLiteral("drive_c"),
        QStringLiteral("dosdevices"), QStringLiteral("compatdata"), QStringLiteral("shadercache"),
        QStringLiteral("snap"), QStringLiteral("CMakeFiles"), QStringLiteral("target")};
    return name.startsWith(u'.') || folders.contains(name);
}

// Arquivos de configuração, bancos de dados, caches, registros, travas e binários.
bool isSystemFile(const QString &name)
{
    if (name.startsWith(u'.'))
        return true;
    static const QSet<QString> extensions{
        QStringLiteral("db"), QStringLiteral("db-wal"), QStringLiteral("db-shm"), QStringLiteral("db-journal"),
        QStringLiteral("sqlite"), QStringLiteral("sqlite3"), QStringLiteral("sqlite-wal"), QStringLiteral("sqlite-shm"),
        QStringLiteral("ldb"), QStringLiteral("log"), QStringLiteral("lock"), QStringLiteral("pid"),
        QStringLiteral("tmp"), QStringLiteral("temp"), QStringLiteral("cache"), QStringLiteral("conf"),
        QStringLiteral("cfg"), QStringLiteral("ini"), QStringLiteral("rc"), QStringLiteral("desktop"),
        QStringLiteral("xbel"), QStringLiteral("kcache"), QStringLiteral("pyc"), QStringLiteral("pyo"),
        QStringLiteral("o"), QStringLiteral("so"), QStringLiteral("a"), QStringLiteral("dll"),
        QStringLiteral("sys"), QStringLiteral("mui"), QStringLiteral("idx"), QStringLiteral("pack"),
        QStringLiteral("journal"), QStringLiteral("part"), QStringLiteral("crdownload"), QStringLiteral("mozlz4"),
        QStringLiteral("jsonlz4"), QStringLiteral("sock"), QStringLiteral("qmlc"), QStringLiteral("jsc"),
        QStringLiteral("swp"), QStringLiteral("dat")};
    const qsizetype dot = name.lastIndexOf(u'.');
    if (dot > 0 && extensions.contains(name.mid(dot + 1).toLower()))
        return true;
    // LevelDB e afins: LOCK, CURRENT, MANIFEST-000001.
    return name == QLatin1String("LOCK") || name == QLatin1String("CURRENT") || name.startsWith(QLatin1String("MANIFEST-"));
}

// O termo começa uma palavra do nome (no começo, depois de um separador, ou numa maiúscula).
bool startsWord(const QString &original, const QString &normalized, const QString &term)
{
    qsizetype at = normalized.indexOf(term);
    while (at >= 0) {
        if (at == 0 || !normalized.at(at - 1).isLetterOrNumber())
            return true;
        if (at < original.size() && original.at(at).isUpper() && at > 0 && original.at(at - 1).isLower())
            return true;
        at = normalized.indexOf(term, at + 1);
    }
    return false;
}
}

bool HomeFileSearch::isSystemPath(const QString &relativePath)
{
    const QStringList parts = relativePath.split(u'/', Qt::SkipEmptyParts);
    for (qsizetype i = 0; i < parts.size(); ++i)
        if (i + 1 < parts.size() ? isSystemFolder(parts.at(i)) : isSystemFile(parts.at(i)))
            return true;
    return false;
}

QVariantList HomeFileSearch::find(const QString &query, const QString &home, const std::shared_ptr<std::atomic_bool> &cancel,
                                  const Options &options)
{
    QVariantList results;
    const QString root = QFileInfo(home).canonicalFilePath();
    if (root.isEmpty() || query.isEmpty() || !cancel || cancel->load())
        return results;

    const QString normalizedQuery = normaliza(query);
    const QStringList terms = normalizedQuery.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
    if (terms.isEmpty())
        return results;

    QList<FileHit> hits;
    QMimeDatabase mimeDb;
    // A árvore à mão, e não QDirIterator: sem os arquivos do sistema, as pastas ocultas e internas nem
    // são abertas (a ~/.cache e a ~/.local/share/Steam tinham a maior parte dos arquivos).
    QDir::Filters filters = QDir::Files | QDir::Dirs | QDir::Readable | QDir::NoDotAndDotDot;
    if (options.systemFiles)
        filters |= QDir::Hidden | QDir::System;
    QStringList pending{root};
    while (!pending.isEmpty()) {
        if (cancel->load())
            return {};
        const QString folder = pending.takeLast();
        const QFileInfoList entries = QDir(folder).entryInfoList(filters, QDir::NoSort);
        for (const QFileInfo &info : entries) {
            if (info.isDir()) {
                // Uma ligação para uma pasta não é seguida (nem para dentro da home: evita voltas).
                if (!info.isSymLink() && (options.systemFiles || !isSystemFolder(info.fileName())))
                    pending.push_back(info.absoluteFilePath());
                continue;
            }
            if (!info.isFile())
                continue;
            if (!options.systemFiles && isSystemFile(info.fileName()))
                continue;
            // Uma ligação para fora da home nunca amplia a busca.
            const QString canonical = info.canonicalFilePath();
            if (canonical.isEmpty() || !pathIsInside(canonical, root))
                continue;

            const QString original = info.fileName();
            const QString name = normaliza(original);
            const QString relativeFolder = QDir(root).relativeFilePath(info.absolutePath());
            const QString base = normaliza(info.completeBaseName());
            bool inName = true, wordStarts = true;
            for (const QString &term : terms) {
                if (!name.contains(term)) {
                    inName = false;
                    break;
                }
                if (!startsWord(original, name, term))
                    wordStarts = false;
            }
            int rank;
            if (inName) {
                if (name == normalizedQuery || base == normalizedQuery)
                    rank = 0;
                else if (name.startsWith(normalizedQuery))
                    rank = 1;
                else if (wordStarts)
                    rank = 2;
                else
                    rank = 3;
            } else {
                if (!options.folderNames || relativeFolder == QLatin1String("."))
                    continue;
                // Cada palavra no nome ou na pasta; ao menos uma no nome, para não listar a pasta inteira.
                const QString inFolder = normaliza(relativeFolder);
                bool all = true, some = false;
                for (const QString &term : terms) {
                    const bool here = name.contains(term);
                    some = some || here;
                    if (!here && !inFolder.contains(term)) {
                        all = false;
                        break;
                    }
                }
                if (!all || !some)
                    continue;
                rank = 5;
            }

            const QMimeType type = mimeDb.mimeTypeForFile(original, QMimeDatabase::MatchExtension);
            const QString icon = type.iconName().isEmpty() ? QStringLiteral("text-x-generic") : type.iconName();
            const QDateTime lastModified = info.lastModified();
            const QString modified = QLocale().toString(lastModified, QLocale::ShortFormat);
            const QString shownFolder = relativeFolder == QLatin1String(".") ? QFileInfo(root).fileName() : relativeFolder;
            const QString path = info.absoluteFilePath();
            const QString id = QStringLiteral("local:") + QString::fromLatin1(QCryptographicHash::hash(
                QFile::encodeName(canonical), QCryptographicHash::Sha256).toHex());
            hits.push_back({rank, lastModified.toSecsSinceEpoch(), canonical,
                            {{QStringLiteral("id"), id},
                             {QStringLiteral("matchId"), id},
                             {QStringLiteral("name"), original},
                             {QStringLiteral("icon"), icon},
                             {QStringLiteral("subtitle"), shownFolder},
                             {QStringLiteral("source"), QStringLiteral("file")},
                             {QStringLiteral("url"), QUrl::fromLocalFile(path).toString()},
                             {QStringLiteral("path"), path},
                             {QStringLiteral("props"), QLocale().formattedDataSize(info.size()) + QStringLiteral(" · ") + modified}}});
        }
    }

    // Pela qualidade do encontro; empatados, o mais recente primeiro, depois o caminho mais curto.
    std::stable_sort(hits.begin(), hits.end(), [](const FileHit &a, const FileHit &b) {
        if (a.rank != b.rank)
            return a.rank < b.rank;
        if (a.modified != b.modified)
            return a.modified > b.modified;
        if (a.path.size() != b.path.size())
            return a.path.size() < b.path.size();
        return QString::compare(a.path, b.path, Qt::CaseInsensitive) < 0;
    });
    constexpr qsizetype maxResults = 120;
    results.reserve(std::min<qsizetype>(hits.size(), maxResults));
    for (qsizetype i = 0; i < hits.size() && i < maxResults; ++i)
        results.push_back(hits.at(i).value);
    return results;
}
