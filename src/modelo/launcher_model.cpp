#include "launcher_model.h"

#include "text_search.h"

#include <QDateTime>
#include <QDebug>
#include <QVariantMap>

#include <algorithm>

qint64 LauncherModel::now() const
{
    return m_clock ? m_clock() : QDateTime::currentMSecsSinceEpoch();
}

QStringList LauncherModel::parseFavorites(const QString &text)
{
    QStringList favorites;
    for (const QString &id : text.split(u'\n')) {
        if (favorites.size() >= kMaxFavorites)
            break;
        if (!id.isEmpty() && !favorites.contains(id))
            favorites << id;
    }
    return favorites;
}

void LauncherModel::setFavoritesText(const QString &text)
{
    const QStringList favorites = parseFavorites(text);
    if (favorites == m_favorites)
        return;
    m_favorites = favorites;
    filter(true);
}

void LauncherModel::setWanted(bool on)
{
    if (on == m_wanted)
        return;
    m_wanted = on;
    if (on)
        return;
    // Desligado: fecha e esquece o que leu (mod: Release, 68988).
    if (m_open)
        emit closeRequested();
    m_apps.clear();
    m_shown.clear();
    m_rows.clear();
    m_favoritesShown = 0;
    m_readAt = -1;
    m_reading = false;
    emit changed();
}

void LauncherModel::setOpen(bool open)
{
    if (open == m_open)
        return;
    m_open = open;
    if (!open)
        return;
    m_query.clear();
    const bool fresh = m_readAt >= 0 && now() - m_readAt < qint64(kRereadSeconds * 1000);
    if (!m_reading && !fresh) {
        m_reading = true;
        emit readRequested();
    }
    filter(false);
}

void LauncherModel::setApps(const QList<LauncherApp> &apps)
{
    if (!m_wanted)
        return;
    const bool first = m_apps.isEmpty();
    m_reading = false;
    m_readAt = now();
    m_apps = apps;
    filter(!first);
    if (first && !apps.isEmpty())
        emit firstListed();
}

void LauncherModel::setQuery(const QString &query)
{
    if (query == m_query)
        return;
    m_query = query;
    filter(false);
}

QStringList LauncherModel::shownNames() const
{
    QStringList names;
    for (int i : m_shown)
        names << m_apps[i].name;
    return names;
}

// Os mostrados para o que se digitou (mod: LauncherResults, 68654) e as linhas deles (mod:
// Layout, 69111: sem nada digitado, o título dos favoritos, se há, e o "Todos os apps").
void LauncherModel::filter(bool keepPlace)
{
    m_shown.clear();
    m_favoritesShown = 0;
    const bool typed = !m_query.trimmed().isEmpty();
    if (!typed) {
        for (int i = 0; i < m_apps.size(); ++i)
            if (isFavorite(m_apps[i].id))
                m_shown << i;
        m_favoritesShown = int(m_shown.size());
        for (int i = 0; i < m_apps.size(); ++i)
            m_shown << i;
    } else {
        const QString start = TextSearch::folded(m_query.trimmed());
        QList<std::pair<int, int>> ranked;
        for (int i = 0; i < m_apps.size(); ++i)
            if (TextSearch::matches(m_apps[i].name, m_query)) {
                const bool starts = TextSearch::folded(m_apps[i].name).startsWith(start);
                ranked.append({(isFavorite(m_apps[i].id) ? 0 : 2) + (starts ? 0 : 1), i});
            }
        std::stable_sort(ranked.begin(), ranked.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
        for (const auto &r : ranked)
            m_shown << r.second;
    }
    if (!keepPlace)
        m_selected = 0;
    m_selected = std::clamp(m_selected, 0, std::max(0, int(m_shown.size()) - 1));

    m_rows.clear();
    for (int i = 0; i < m_shown.size(); ++i) {
        for (const bool favorites : {true, false})
            if (!typed && i == (favorites ? 0 : m_favoritesShown) && (!favorites || m_favoritesShown > 0))
                m_rows.append(QVariantMap{{QStringLiteral("header"), true}, {QStringLiteral("favorites"), favorites}});
        const LauncherApp &app = m_apps[m_shown[i]];
        m_rows.append(QVariantMap{{QStringLiteral("header"), false},
                                  {QStringLiteral("entry"), i},
                                  {QStringLiteral("id"), app.id},
                                  {QStringLiteral("name"), app.name},
                                  {QStringLiteral("icon"), app.icon},
                                  {QStringLiteral("favorite"), isFavorite(app.id)},
                                  {QStringLiteral("hasFile"), !app.file.isEmpty()}});
    }
    emit changed();
    if (!keepPlace)
        emit scrolledToTop();
}

bool LauncherModel::escape()
{
    if (m_query.isEmpty())
        return false;
    setQuery(QString());
    return true;
}

void LauncherModel::select(int entry)
{
    const int clamped = std::clamp(entry, 0, std::max(0, int(m_shown.size()) - 1));
    if (clamped == m_selected)
        return;
    m_selected = clamped;
    emit changed();
}

void LauncherModel::move(int by)
{
    select(m_selected + by);
}

int LauncherModel::pageRows(double room, double rowHeight)
{
    return rowHeight > 0 ? std::max(1, int(room / rowHeight) - 1) : 1;
}

void LauncherModel::open(int entry)
{
    if (entry < 0 || entry >= m_shown.size())
        return;
    const LauncherApp &app = m_apps[m_shown[entry]];
    if (m_starter && m_starter(app))
        emit closeRequested();
    else
        qWarning() << "Um app do lançador não abriu:" << app.id; // mod: IslandLog, 69095
}

void LauncherModel::toggleFavorite(const QString &id)
{
    if (!m_favorites.removeOne(id)) {
        if (m_favorites.size() >= kMaxFavorites)
            return;
        m_favorites << id;
    }
    emit favoritesChosen(m_favorites.isEmpty() ? QString() : m_favorites.join(u'\n') + u'\n');
    filter(true);
}

void LauncherModel::showFile(int entry)
{
    if (entry < 0 || entry >= m_shown.size())
        return;
    const LauncherApp &app = m_apps[m_shown[entry]];
    if (!app.file.isEmpty() && m_shower && m_shower(app))
        emit closeRequested();
}
