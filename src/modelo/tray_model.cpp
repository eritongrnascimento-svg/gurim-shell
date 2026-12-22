#include "tray_model.h"

#include <QUrl>

#include <algorithm>

void TrayModel::setState(const TrayState &state)
{
    m_state = state;
    ++m_revision;
    emit changed();
    // O aplicativo do menu saiu: o painel fecha.
    if (!m_menuItem.isEmpty() && !find(m_menuItem))
        emit panelDone();
}

void TrayModel::setItemWanted(bool wanted)
{
    if (wanted == m_wanted)
        return;
    m_wanted = wanted;
    emit changed();
}

bool TrayModel::itemShown() const
{
    return m_wanted && !shown().isEmpty();
}

namespace {
QStringList lines(const QString &text)
{
    return text.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
}
} // namespace

void TrayModel::setArrangement(const QString &pinned, const QString &order)
{
    const QStringList newPinned = lines(pinned), newOrder = lines(order);
    if (newPinned == m_pinned && newOrder == m_order)
        return;
    m_pinned = newPinned;
    m_order = newOrder;
    emit changed();
}

QList<const TrayItem *> TrayModel::shown() const
{
    QList<const TrayItem *> list;
    for (const TrayItem &item : m_state.items)
        if (item.status != TrayItem::Passive)
            list.append(&item);
    auto rank = [this](const TrayItem *item) {
        const qsizetype i = m_order.indexOf(item->key);
        return i < 0 ? m_order.size() : i;
    };
    std::stable_sort(list.begin(), list.end(), [&](const TrayItem *a, const TrayItem *b) { return rank(a) < rank(b); });
    return list;
}

QVariantList TrayModel::list(bool pinned) const
{
    QVariantList list;
    for (const TrayItem *item : shown())
        if (m_pinned.contains(item->key) == pinned)
            list.append(QVariantMap{
                {QStringLiteral("id"), item->id},
                {QStringLiteral("key"), item->key},
                {QStringLiteral("name"), item->title},
                {QStringLiteral("pinned"), pinned},
                {QStringLiteral("icon"), QStringLiteral("image://bandeja/%1/%2")
                                             .arg(m_revision)
                                             .arg(QString::fromLatin1(QUrl::toPercentEncoding(item->id)))}});
    return list;
}

QVariantList TrayModel::items() const
{
    return list(true);
}

QVariantList TrayModel::more() const
{
    return list(false);
}

void TrayModel::setListOptions(int style, int columns, int listCount, bool keepOpen)
{
    // Os limites do mod: kTrayColumnsMin/Max e kTrayListMin/Max.
    style = qBound(0, style, 2);
    columns = qBound(2, columns, 12);
    listCount = qBound(4, listCount, 40);
    if (style == m_style && columns == m_columns && listCount == m_listCount && keepOpen == m_keepOpen)
        return;
    m_style = style;
    m_columns = columns;
    m_listCount = listCount;
    m_keepOpen = keepOpen;
    if (m_style != 0)
        m_listOpen = false;
    m_listScroll = qMin(m_listScroll, listOverflow());
    emit changed();
}

int TrayModel::listOverflow() const
{
    return qMax(0, int(more().size()) - m_listCount);
}

QVariantList TrayModel::openMore() const
{
    return m_listOpen ? more().mid(qMin(m_listScroll, listOverflow()), m_listCount) : QVariantList();
}

void TrayModel::setListOpen(bool open)
{
    if (open == m_listOpen)
        return;
    m_listOpen = open;
    m_listScroll = 0;
    emit changed();
}

void TrayModel::clickMore(double anchor)
{
    if (m_style == 0)
        setListOpen(!m_listOpen);
    else
        emit panelWanted(QStringLiteral("trayList"), anchor);
}

bool TrayModel::wheelList(int dy)
{
    const int overflow = listOverflow();
    if (!m_listOpen || overflow == 0 || dy == 0)
        return false;
    // Dois ícones por degrau (mod: ScrollTrayList); para baixo é adiante.
    // shortcut: um degrau inteiro por vez (120); somar os meios degraus de um touchpad se pedirem.
    const int scroll = qBound(0, qMin(m_listScroll, overflow) - dy / 120 * 2, overflow);
    if (scroll != m_listScroll) {
        m_listScroll = scroll;
        emit changed();
    }
    return true;
}

void TrayModel::hoverIcon(const QString &id)
{
    if (id == m_hover)
        return;
    m_hover = id;
    m_hoverSeconds = 0;
    if (!m_pinShown.isEmpty()) {
        m_pinShown.clear();
        emit changed();
    }
}

void TrayModel::advance(double seconds)
{
    if (m_hover.isEmpty() || !m_pinShown.isEmpty())
        return;
    m_hoverSeconds += seconds;
    if (m_hoverSeconds >= 2 - 1e-9) { // mod: kPinDelayMs
        m_pinShown = m_hover;
        emit changed();
    }
}

void TrayModel::togglePin(const QString &id)
{
    const TrayItem *item = find(id);
    if (!item)
        return;
    if (!m_pinned.removeOne(item->key))
        m_pinned.append(item->key);
    arrangementChanged();
}

void TrayModel::move(const QString &id, const QString &before, bool pinned)
{
    const TrayItem *item = find(id);
    if (!item)
        return;
    const QList<const TrayItem *> present = shown();
    QStringList order = m_order;
    for (const TrayItem *i : present)
        if (!order.contains(i->key))
            order.append(i->key);
    order.removeOne(item->key);
    const TrayItem *target = find(before);
    qsizetype at = target ? order.indexOf(target->key) : -1;
    if (at < 0) { // no fim: depois do último à mostra do mesmo lado
        at = order.size();
        for (const TrayItem *i : present)
            if (i != item && m_pinned.contains(i->key) == pinned)
                at = order.indexOf(i->key) + 1;
    }
    order.insert(at, item->key);
    // Até 64 lembrados (mod: kTrayOrderMax): saem primeiro os dos aplicativos fechados.
    for (qsizetype i = order.size() - 1; i >= 0 && order.size() > 64; --i)
        if (std::none_of(present.begin(), present.end(), [&](const TrayItem *p) { return p->key == order[i]; }))
            order.removeAt(i);
    m_order = order;
    if (pinned != m_pinned.contains(item->key)) {
        if (pinned)
            m_pinned.append(item->key);
        else
            m_pinned.removeOne(item->key);
    }
    arrangementChanged();
}

void TrayModel::arrangementChanged()
{
    emit changed();
    emit arrangementChosen(m_pinned.join(QLatin1Char('\n')), m_order.join(QLatin1Char('\n')));
}

const TrayItem *TrayModel::find(const QString &id) const
{
    for (const TrayItem &item : m_state.items)
        if (item.id == id)
            return &item;
    return nullptr;
}

void TrayModel::activate(const QString &id, int x, int y, double anchor)
{
    const TrayItem *item = find(id);
    if (item && item->itemIsMenu && item->hasMenu) {
        showMenu(*item, anchor);
        return;
    }
    emit activateRequested(id, x, y);
    // Um dos outros: a lista fecha, a não ser que fique aberta (trayKeepOpen; o painel fecha sempre).
    if (item && !m_pinned.contains(item->key)) {
        if (!m_keepOpen)
            setListOpen(false);
        emit panelDone();
    }
}

void TrayModel::contextClick(const QString &id, int x, int y, double anchor)
{
    const TrayItem *item = find(id);
    if (item && item->hasMenu)
        showMenu(*item, anchor);
    else if (item)
        emit contextMenuRequested(id, x, y);
}

void TrayModel::showMenu(const TrayItem &item, double anchor)
{
    m_menuItem = item.id;
    m_menuPath.clear();
    emit menuRequested(item.id, 0);
    emit panelWanted(QStringLiteral("trayMenu"), anchor);
    emit changed();
}

const QList<TrayMenuEntry> *TrayModel::menuLevel() const
{
    if (m_menuItem.isEmpty() || m_state.menuItem != m_menuItem)
        return nullptr;
    const QList<TrayMenuEntry> *level = &m_state.menu;
    for (int id : m_menuPath) {
        const auto it = std::find_if(level->begin(), level->end(), [id](const TrayMenuEntry &e) { return e.id == id; });
        if (it == level->end())
            return nullptr; // o submenu sumiu do aplicativo
        level = &it->children;
    }
    return level;
}

QVariantList TrayModel::menu() const
{
    QVariantList list;
    if (const QList<TrayMenuEntry> *level = menuLevel())
        for (const TrayMenuEntry &e : *level)
            list.append(QVariantMap{{QStringLiteral("id"), e.id},
                                    {QStringLiteral("label"), e.label},
                                    {QStringLiteral("enabled"), e.enabled},
                                    {QStringLiteral("separator"), e.separator},
                                    {QStringLiteral("toggle"), int(e.toggle)},
                                    {QStringLiteral("checked"), e.checked},
                                    {QStringLiteral("submenu"), e.submenu}});
    return list;
}

QString TrayModel::menuTitle() const
{
    if (!m_menuPath.isEmpty()) {
        const QList<int> path = m_menuPath;
        const QList<TrayMenuEntry> *level = &m_state.menu;
        const TrayMenuEntry *last = nullptr;
        for (int id : path) {
            const auto it = std::find_if(level->begin(), level->end(), [id](const TrayMenuEntry &e) { return e.id == id; });
            if (it == level->end())
                return QString();
            last = &*it;
            level = &it->children;
        }
        return last->label;
    }
    const TrayItem *item = find(m_menuItem);
    return item ? item->title : QString();
}

void TrayModel::clickMenuEntry(int entry)
{
    const QList<TrayMenuEntry> *level = menuLevel();
    if (!level)
        return;
    const auto it = std::find_if(level->begin(), level->end(), [entry](const TrayMenuEntry &e) { return e.id == entry; });
    if (it == level->end() || !it->enabled || it->separator)
        return;
    if (it->submenu) {
        m_menuPath.append(entry);
        emit menuRequested(m_menuItem, entry);
        emit changed();
        return;
    }
    emit menuEntryRequested(m_menuItem, entry);
    emit panelDone();
}

void TrayModel::menuBack()
{
    if (m_menuPath.isEmpty())
        return;
    m_menuPath.removeLast();
    emit changed();
}

void TrayModel::menuClosed()
{
    if (m_menuItem.isEmpty())
        return;
    m_menuItem.clear();
    m_menuPath.clear();
    emit menuCloseRequested();
    emit changed();
}

QImage TrayModel::icon(const QString &id) const
{
    for (const TrayItem &item : m_state.items)
        if (item.id == id)
            return item.icon;
    return {};
}

void TrayModel::wheel(const QString &id, int dx, int dy)
{
    // Um eixo parado não é enviado: alguns aplicativos quebram com 0 (Plasma, StatusNotifierItem.qml).
    if (dy != 0)
        emit scrollRequested(id, dy, Qt::Vertical);
    if (dx != 0)
        emit scrollRequested(id, dx, Qt::Horizontal);
}
