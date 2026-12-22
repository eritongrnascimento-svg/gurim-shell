#include "tasks_model.h"

#include "records.h"

#include <algorithm>

namespace {
// Uma linha só, sem os espaços do começo, até o tamanho do mod (52018-52028 e 52210).
QString cleanTitle(const QString &title)
{
    QString t = title;
    t.replace(u'\n', u' ').remove(u'\r');
    qsizetype first = 0;
    while (first < t.size() && t[first] == u' ')
        ++first;
    return t.mid(first).left(TasksModel::kMaxLength);
}
} // namespace

void TasksModel::setText(const QString &text)
{
    if (text == this->text())
        return;
    m_tasks.clear();
    for (const QStringList &r : Records::parse(text, 4))
        m_tasks.append({r[0].toLongLong(), r[1].toLongLong(), r[2] == u"1", r[3]});
    // As em andamento primeiro, depois as concluídas, só as últimas (mod: Load, 52125).
    std::stable_partition(m_tasks.begin(), m_tasks.end(), [](const Task &t) { return !t.done; });
    keepLatestDone();
    emit changed();
}

QString TasksModel::text() const
{
    QList<QStringList> records;
    for (const Task &t : m_tasks)
        records.append({QString::number(t.id), QString::number(t.stamp), t.done ? QStringLiteral("1") : QStringLiteral("0"),
                        t.title});
    return Records::format(records);
}

void TasksModel::setLocale(const QLocale &locale)
{
    m_locale = locale;
    emit changed();
}

QVariantList TasksModel::tasks() const
{
    QVariantList list;
    for (const Task &t : m_tasks)
        list.append(QVariantMap{{QStringLiteral("id"), double(t.id)},
                                {QStringLiteral("title"), t.title},
                                {QStringLiteral("done"), t.done},
                                {QStringLiteral("when"), Records::stampText(m_locale, t.stamp)}});
    return list;
}

int TasksModel::inProgress() const
{
    return int(std::count_if(m_tasks.begin(), m_tasks.end(), [](const Task &t) { return !t.done; }));
}

int TasksModel::completed() const
{
    return int(m_tasks.size()) - inProgress();
}

void TasksModel::add(const QString &title)
{
    const QString clean = cleanTitle(title);
    if (clean.isEmpty())
        return;
    if (m_tasks.size() >= kMaxTasks) {
        // Sai a concluída mais velha (ou a mais velha).
        const auto oldest = std::find_if(m_tasks.rbegin(), m_tasks.rend(), [](const Task &t) { return t.done; });
        m_tasks.erase(oldest != m_tasks.rend() ? std::next(oldest).base() : m_tasks.end() - 1);
    }
    const qint64 now = m_now.toMSecsSinceEpoch();
    // O instante é o id (mod: NowStamp); dois no mesmo milissegundo não se confundem.
    qint64 id = now;
    for (const Task &t : m_tasks)
        id = std::max(id, t.id + 1);
    m_tasks.prepend({id, now, false, clean});
    store();
}

void TasksModel::rename(double id, const QString &title)
{
    const QString clean = cleanTitle(title);
    if (clean.isEmpty())
        return;
    for (Task &t : m_tasks)
        if (t.id == qint64(id) && t.title != clean) {
            t.title = clean;
            store();
        }
}

void TasksModel::setDone(double id, bool done)
{
    const auto found = std::find_if(m_tasks.begin(), m_tasks.end(), [id](const Task &t) { return t.id == qint64(id); });
    if (found == m_tasks.end() || found->done == done)
        return;
    Task task = *found;
    m_tasks.erase(found);
    task.done = done;
    m_tasks.insert(std::find_if(m_tasks.begin(), m_tasks.end(), [](const Task &t) { return t.done; }) - m_tasks.begin(),
                   task);
    keepLatestDone();
    store();
}

QVariantList TasksModel::completing() const
{
    QVariantList ids;
    for (const auto &[id, at] : m_completing)
        ids.append(double(id));
    return ids;
}

void TasksModel::check(double id)
{
    const auto found = std::find_if(m_tasks.begin(), m_tasks.end(), [id](const Task &t) { return t.id == qint64(id); });
    if (found == m_tasks.end())
        return;
    if (found->done) {
        setDone(id, false);
        return;
    }
    if (m_completing.removeIf([id](const auto &c) { return c.first == qint64(id); }) == 0)
        m_completing.append({qint64(id), m_now});
    emit completingChanged();
}

void TasksModel::setNow(const QDateTime &now)
{
    m_now = now;
    QList<qint64> finished;
    m_completing.removeIf([&](const auto &c) {
        const bool done = c.second.msecsTo(now) >= 600;
        if (done)
            finished.append(c.first);
        return done;
    });
    if (finished.isEmpty())
        return;
    emit completingChanged();
    for (qint64 id : finished)
        setDone(double(id), true);
}

void TasksModel::remove(double id)
{
    if (m_completing.removeIf([id](const auto &c) { return c.first == qint64(id); }))
        emit completingChanged();
    if (m_tasks.removeIf([id](const Task &t) { return t.id == qint64(id); }))
        store();
}

void TasksModel::keepLatestDone()
{
    int done = 0;
    m_tasks.removeIf([&done](const Task &t) { return t.done && ++done > kMaxDone; });
}

void TasksModel::store()
{
    emit changed();
    emit edited();
}
