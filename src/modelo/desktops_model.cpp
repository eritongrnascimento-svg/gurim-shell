#include "desktops_model.h"

#include <QVariantMap>

QString DesktopsModel::defaultName(int index)
{
    return tr("Área de trabalho") + QLatin1Char(' ') + QString::number(index + 1);
}

QString DesktopsModel::cleanName(const QString &typed)
{
    // Só espaço e tabulação saem das pontas, como no mod (65806); o corte vem entre os dois.
    auto blank = [](QChar c) { return c == u' ' || c == u'\t'; };
    qsizetype first = 0;
    while (first < typed.size() && blank(typed[first]))
        ++first;
    QString name = typed.mid(first).left(kMaxName);
    while (!name.isEmpty() && blank(name.back()))
        name.chop(1);
    return name;
}

QString DesktopsModel::noticeTitle(int index)
{
    return defaultName(index);
}

QString DesktopsModel::noticeText(const DesktopsState &state, int index)
{
    const bool named = index >= 0 && index < state.desktops.size() && !state.desktops[index].name.isEmpty();
    return named ? state.desktops[index].name : QString::number(index + 1) + QStringLiteral(" / ") + QString::number(state.desktops.size());
}

void DesktopsModel::setState(const DesktopsState &state)
{
    if (state == m_state)
        return;
    m_state = state;
    m_target = -1;
    emit changed();
}

QVariantList DesktopsModel::rows() const
{
    QVariantList rows;
    for (int i = 0; i < m_state.desktops.size(); ++i) {
        const DesktopInfo &desktop = m_state.desktops[i];
        rows.append(QVariantMap{{QStringLiteral("index"), i},
                                {QStringLiteral("id"), desktop.id},
                                {QStringLiteral("name"), desktop.name},
                                {QStringLiteral("text"), desktop.name.isEmpty() ? defaultName(i) : desktop.name},
                                {QStringLiteral("current"), desktop.id == m_state.currentId}});
    }
    return rows;
}

QString DesktopsModel::currentName() const
{
    const int index = current();
    if (index < 0)
        return {};
    return m_state.desktops[index].name.isEmpty() ? defaultName(index) : m_state.desktops[index].name;
}

void DesktopsModel::step(int steps)
{
    const int from = m_target >= 0 ? m_target : current();
    if (from < 0)
        return;
    const int to = from + steps;
    if (to < 0 || to >= count())
        return;
    switchTo(to);
}

void DesktopsModel::switchTo(int index)
{
    if (index < 0 || index >= count() || current() < 0 || (m_target < 0 && index == current()))
        return;
    m_target = index;
    emit switchRequested(m_state.desktops[index].id);
}

void DesktopsModel::activate(int index)
{
    emit closeRequested();
    switchTo(index);
}

void DesktopsModel::remove(int index)
{
    if (!canRemove() || index < 0 || index >= count())
        return;
    emit closeRequested();
    emit removeRequested(m_state.desktops[index].id);
}

void DesktopsModel::create()
{
    emit closeRequested();
    emit createRequested();
}

void DesktopsModel::showOverview()
{
    emit closeRequested();
    emit overviewRequested();
}

void DesktopsModel::rename(int index, const QString &typed)
{
    if (!canRename() || index < 0 || index >= count())
        return;
    const QString name = cleanName(typed);
    if (name == m_state.desktops[index].name)
        return;
    emit renameRequested(m_state.desktops[index].id, name);
}
