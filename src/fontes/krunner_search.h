#pragma once

#include <KRunner/QueryMatch>
#include <QFutureWatcher>
#include <QHash>
#include <QList>
#include <QObject>
#include <QTimer>
#include <QUrl>
#include <QVariantList>
#include "home_file_search.h"
#include <atomic>
#include <memory>

namespace KRunner {
class RunnerManager;
}

// Pesquisa do Launchpad nos mesmos runners habilitados no KRunner do Plasma.
// O objeto só é criado enquanto a grade está aberta para não manter plugins carregados em idle.
class KRunnerSearch final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList results READ results NOTIFY resultsChanged)
    Q_PROPERTY(QString query READ query NOTIFY resultsChanged)

public:
    explicit KRunnerSearch(QObject *parent = nullptr, const QString &homePath = QString());
    ~KRunnerSearch() override;
    QVariantList results() const { return m_results; }
    QString query() const { return m_query; }

    Q_INVOKABLE void setQuery(const QString &query);
    // Gurim OS: o que a busca de arquivos inclui (seção Busca); `files` falso desliga os arquivos.
    void setFileOptions(bool files, const HomeFileSearch::Options &options);
    Q_INVOKABLE bool runMatch(const QString &matchId);
    Q_INVOKABLE QString matchUrl(const QString &matchId) const;

signals:
    void resultsChanged();

private:
    void launchQuery();
    void searchHome();
    void rebuildResults();

    KRunner::RunnerManager *m_manager = nullptr;
    QTimer m_debounce;
    QList<KRunner::QueryMatch> m_matches;
    QVariantList m_runnerResults;
    QVariantList m_fileResults;
    QVariantList m_results;
    QHash<QString, QUrl> m_fileUrls;
    std::shared_ptr<std::atomic_bool> m_cancelFileSearch;
    quint64 m_fileSearchGeneration = 0;
    QString m_query;
    QString m_homePath;
    bool m_files = true;
    HomeFileSearch::Options m_fileOptions;
};
