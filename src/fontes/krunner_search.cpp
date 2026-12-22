#include <QBuffer>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QIcon>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUrl>
#include <QtConcurrent/QtConcurrentRun>

#include <KDesktopFile>
#include <KRunner/AbstractRunner>
#include <KRunner/RunnerManager>

#include "home_file_search.h"
#include "krunner_search.h"

#include <algorithm>

namespace {
QString iconData(const QIcon &icon)
{
    if (icon.isNull())
        return {};
    const QPixmap pixmap = icon.pixmap(QSize(96, 96));
    if (pixmap.isNull())
        return {};
    QByteArray png;
    QBuffer buffer(&png);
    if (!buffer.open(QIODevice::WriteOnly) || !pixmap.save(&buffer, "PNG"))
        return {};
    return QStringLiteral("data:image/png;base64,") + QString::fromLatin1(png.toBase64());
}

QString moduleIcon(const KRunner::QueryMatch &match)
{
    QStringList clues{match.id(), match.text(), match.subtext(), match.matchCategory(), match.data().toString()};
    for (const QUrl &url : match.urls())
        clues << url.toString() << url.path() << url.fileName();
    static const QRegularExpression modulePattern(QStringLiteral(R"((?:^|[^A-Za-z0-9])((?:kcm|kde|plasma)[_-][A-Za-z0-9_-]+))"),
                                                  QRegularExpression::CaseInsensitiveOption);
    for (const QString &clue : std::as_const(clues)) {
        auto it = modulePattern.globalMatch(clue);
        while (it.hasNext()) {
            const QString id = it.next().captured(1);
            const QString desktopName = id + QStringLiteral(".desktop");
            QStringList files = QStandardPaths::locateAll(QStandardPaths::ApplicationsLocation, desktopName);
            files += QStandardPaths::locateAll(QStandardPaths::GenericDataLocation,
                                                QStringLiteral("kservices6/") + desktopName);
            for (const QString &file : std::as_const(files)) {
                const QString icon = KDesktopFile(file).readIcon();
                if (!icon.isEmpty())
                    return icon;
            }
        }
    }
    return {};
}

bool pathIsInside(const QString &path, const QString &root)
{
    const QString full = QFileInfo(path).absoluteFilePath();
    const QString prefix = root.endsWith(QDir::separator()) ? root : root + QDir::separator();
    return full == root || full.startsWith(prefix);
}

}

KRunnerSearch::KRunnerSearch(QObject *parent, const QString &homePath)
    : QObject(parent)
    , m_manager(new KRunner::RunnerManager(this))
    , m_homePath(homePath.isEmpty() ? QDir::homePath() : QFileInfo(homePath).absoluteFilePath())
{
    // Não guardar termos de busca do usuário no histórico do KRunner.
    m_manager->setHistoryEnabled(false);
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(180);
    connect(&m_debounce, &QTimer::timeout, this, &KRunnerSearch::launchQuery);
    connect(m_manager, &KRunner::RunnerManager::matchesChanged, this,
            [this](const QList<KRunner::QueryMatch> &matches) {
                m_matches.clear();
                m_runnerResults.clear();
                const QString home = QDir::homePath();
                for (const KRunner::QueryMatch &match : matches) {
                    if (!match.isEnabled() || match.text().trimmed().isEmpty())
                        continue;

                    QString url;
                    if (!match.urls().isEmpty() && match.urls().constFirst().isLocalFile()) {
                        const QString path = match.urls().constFirst().toLocalFile();
                        // Resultados de arquivos vêm do indexador do Plasma em alguns sistemas.
                        // A busca própria cobre a home sem depender desse índice e não expõe /.
                        if (pathIsInside(path, home))
                            continue;
                        // Preserve módulos do System Settings, mas não outros arquivos do sistema.
                        if (moduleIcon(match).isEmpty())
                            continue;
                    }

                    m_matches.push_back(match);
                    QString icon = moduleIcon(match);
                    if (icon.isEmpty())
                        icon = match.iconName();
                    if (icon.isEmpty() || !QIcon::hasThemeIcon(icon))
                        icon = iconData(match.icon());
                    if (icon.isEmpty())
                        icon = QStringLiteral("application-x-executable");
                    const QString subtitle = match.subtext().isEmpty() ? match.matchCategory() : match.subtext();
                    const QString matchId = match.id();
                    m_runnerResults.push_back(QVariantMap{{QStringLiteral("id"), QStringLiteral("runner:") + matchId},
                                                          {QStringLiteral("matchId"), matchId},
                                                          {QStringLiteral("name"), match.text()},
                                                          {QStringLiteral("icon"), icon},
                                                          {QStringLiteral("subtitle"), subtitle},
                                                          {QStringLiteral("source"), QStringLiteral("runner")},
                                                          {QStringLiteral("url"), url},
                                                          {QStringLiteral("props"), QString()}});
                }
                rebuildResults();
            });
}

KRunnerSearch::~KRunnerSearch()
{
    if (m_cancelFileSearch)
        m_cancelFileSearch->store(true);
}

void KRunnerSearch::rebuildResults()
{
    m_results = m_runnerResults;
    for (const QVariant &file : std::as_const(m_fileResults))
        m_results.push_back(file);
    emit resultsChanged();
}

void KRunnerSearch::setQuery(const QString &query)
{
    const QString trimmed = query.trimmed();
    if (trimmed == m_query)
        return;
    m_query = trimmed;
    m_debounce.stop();
    if (m_cancelFileSearch)
        m_cancelFileSearch->store(true);
    m_fileResults.clear();
    m_fileUrls.clear();
    m_runnerResults.clear();
    m_matches.clear();
    rebuildResults();
    if (m_query.isEmpty()) {
        m_manager->reset();
        return;
    }
    m_manager->reset();
    m_debounce.start();
}

void KRunnerSearch::launchQuery()
{
    if (m_query.isEmpty())
        return;
    m_manager->launchQuery(m_query);
    searchHome();
}

void KRunnerSearch::setFileOptions(bool files, const HomeFileSearch::Options &options)
{
    m_files = files;
    m_fileOptions = options;
}

void KRunnerSearch::searchHome()
{
    if (!m_files)
        return;
    if (m_cancelFileSearch)
        m_cancelFileSearch->store(true);
    const auto cancel = std::make_shared<std::atomic_bool>(false);
    m_cancelFileSearch = cancel;
    const quint64 generation = ++m_fileSearchGeneration;
    const QString query = m_query;
    const QString home = m_homePath;
    auto *watcher = new QFutureWatcher<QVariantList>(this);
    connect(watcher, &QFutureWatcher<QVariantList>::finished, this, [this, watcher, generation] {
        const QVariantList found = watcher->result();
        watcher->deleteLater();
        if (generation != m_fileSearchGeneration)
            return;
        m_fileResults = found;
        m_fileUrls.clear();
        for (const QVariant &item : m_fileResults) {
            const QVariantMap value = item.toMap();
            m_fileUrls.insert(value.value(QStringLiteral("matchId")).toString(),
                              QUrl(value.value(QStringLiteral("url")).toString()));
        }
        rebuildResults();
    });
    const HomeFileSearch::Options options = m_fileOptions;
    watcher->setFuture(QtConcurrent::run([query, home, cancel, options] { return HomeFileSearch::find(query, home, cancel, options); }));
}

bool KRunnerSearch::runMatch(const QString &matchId)
{
    if (matchId.startsWith(QLatin1String("local:"))) {
        const QUrl url = m_fileUrls.value(matchId);
        return url.isValid() && QDesktopServices::openUrl(url);
    }
    const auto match = std::find_if(m_matches.cbegin(), m_matches.cend(), [&matchId](const KRunner::QueryMatch &candidate) {
        return candidate.id() == matchId;
    });
    return match != m_matches.cend() && m_manager->run(*match);
}

QString KRunnerSearch::matchUrl(const QString &matchId) const
{
    if (matchId.startsWith(QLatin1String("local:")))
        return m_fileUrls.value(matchId).toString();
    for (const KRunner::QueryMatch &match : m_matches)
        if (match.id() == matchId && !match.urls().isEmpty())
            return match.urls().constFirst().toString();
    return {};
}
