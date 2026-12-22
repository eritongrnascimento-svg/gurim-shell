#include "monitors.h"

#include "settings_store.h"

Monitors::Monitors(SettingsStore *store, QObject *parent)
    : QObject(parent), m_store(store)
{
    m_retry.setSingleShot(true);
    m_retry.setInterval(kCheckMs);
    connect(&m_retry, &QTimer::timeout, this, &Monitors::check);
    connect(store, &SettingsStore::valueChanged, this, [this](const QString &key) {
        static const QStringList keys{QStringLiteral("islandAllMonitors"), QStringLiteral("islandFollowMouse"),
                                      QStringLiteral("islandMonitor"), QStringLiteral("notifyMainIsland"),
                                      QStringLiteral("notifyScreens"), QStringLiteral("monitorProfiles")};
        if (keys.contains(key))
            check();
    });
}

bool Monitors::option(const char *key) const
{
    return m_store->value(QLatin1String(key)).toInt() != 0;
}

QString Monitors::text(const char *key) const
{
    return m_store->value(QLatin1String(key)).toString();
}

bool Monitors::has(const QString &screen) const
{
    return number(screen) > 0;
}

// O número da tela no mapa, como o do sistema (mod: MonitorNumber): a ordem das telas.
int Monitors::number(const QString &screen) const
{
    for (int i = 0; i < m_screens.size(); ++i)
        if (m_screens.at(i).name == screen)
            return i + 1;
    return 0;
}

bool Monitors::following() const
{
    return option("islandFollowMouse") && !option("islandAllMonitors") && !m_notches && m_screens.size() > 1
        && has(m_mouse);
}

// A tela com o mouse (se escolhido, com várias), a escolhida, ou a principal do sistema.
QString Monitors::wanted() const
{
    if (m_screens.isEmpty())
        return {};
    if (following())
        return m_mouse;
    const QString chosen = text("islandMonitor");
    if (has(chosen))
        return chosen;
    return has(m_primary) ? m_primary : m_screens.first().name;
}

int Monitors::profileOf(const QString &screen) const
{
    for (const QString &line : text("monitorProfiles").split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        const qsizetype tab = line.indexOf(QLatin1Char('\t'));
        if (tab > 0 && line.mid(tab + 1) == screen) {
            const int id = line.left(tab).toInt();
            return m_profileIds.contains(id) ? id : -1;
        }
    }
    return -1;
}

void Monitors::setScreens(const QList<ScreenSpot> &screens, const QString &primary)
{
    m_screens = screens;
    m_primary = primary;
    check();
}

void Monitors::setMouseScreen(const QString &name)
{
    if (name == m_mouse)
        return;
    m_mouse = name;
    check();
}

void Monitors::setNotches(bool notches)
{
    if (notches == m_notches)
        return;
    m_notches = notches;
    check();
}

void Monitors::setProfileIds(const QList<int> &ids)
{
    if (ids == m_profileIds)
        return;
    m_profileIds = ids;
    check();
}

// Vai para a tela que deve (mod: CheckMonitor): na hora se a dela saiu; senão, não enquanto
// está em uso, e seguindo o mouse só depois de ele ficar um instante na outra tela.
void Monitors::check()
{
    const QString target = wanted();
    if (target != m_main) {
        const bool gone = !has(m_main);
        if (target != m_pending) {
            m_pending = target;
            m_pendingSince.start();
        }
        const bool wait = !gone
            && ((following() && m_pendingSince.elapsed() < kFollowWaitMs) || (m_busy && m_busy()));
        if (wait) {
            m_retry.start();
        } else {
            m_main = target;
            m_pending.clear();
        }
    } else {
        m_pending.clear();
    }
    update();
}

void Monitors::update()
{
    QList<IslandSpot> islands;
    if (has(m_main)) {
        const bool all = option("islandAllMonitors");
        const QStringList notify = text("notifyScreens").split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        for (const ScreenSpot &screen : m_screens) {
            if (screen.name == m_main)
                islands.append({screen.name, true, option("notifyMainIsland"), -1});
            else if (all)
                islands.append({screen.name, false, notify.contains(screen.name), profileOf(screen.name)});
        }
    }
    const bool moved = islands != m_islands;
    m_islands = islands;
    emit changed();
    if (moved)
        emit islandsChanged();
}

QList<IslandSpot> Monitors::islands() const
{
    return m_islands;
}

int Monitors::mode() const
{
    return option("islandAllMonitors") ? Every : option("islandFollowMouse") && !m_notches ? FollowMouse : One;
}

QString Monitors::followMissing() const
{
    if (m_notches)
        return tr("Segue o mouse fica indisponível com entalhes na ilha principal.");
    // A tela do mouse vem do script do KWin (no Wayland um cliente não vê o mouse fora dele).
    if (m_mouse.isEmpty())
        return tr("O script do KWin da Ilha não respondeu");
    return {};
}

QVariantList Monitors::screens() const
{
    const bool all = option("islandAllMonitors");
    QVariantList rows;
    for (const ScreenSpot &screen : m_screens) {
        const bool main = screen.name == m_main;
        rows.append(QVariantMap{{QStringLiteral("name"), screen.name},
                                {QStringLiteral("number"), number(screen.name)},
                                {QStringLiteral("geometry"), screen.geometry},
                                {QStringLiteral("island"), main  ? QStringLiteral("Ilha principal")
                                                           : all ? QStringLiteral("Ilha")
                                                                 : QString()}});
    }
    return rows;
}

QVariantList Monitors::cards() const
{
    QVariantList cards;
    if (!option("islandAllMonitors"))
        return cards;
    for (const IslandSpot &island : m_islands) {
        const QString title = tr("Monitor %1").arg(number(island.screen));
        cards.append(QVariantMap{
            {QStringLiteral("title"), island.main ? tr("%1 · ilha principal").arg(title) : title},
            {QStringLiteral("name"), island.main ? QString() : island.screen},
            {QStringLiteral("main"), island.main},
            {QStringLiteral("notifies"), island.notifies},
            {QStringLiteral("profile"), island.profile}});
    }
    // A principal primeiro.
    std::stable_sort(cards.begin(), cards.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap().value(QStringLiteral("main")).toBool() && !b.toMap().value(QStringLiteral("main")).toBool();
    });
    return cards;
}

void Monitors::setMode(int mode)
{
    if (mode == FollowMouse && m_notches)
        return;
    m_store->setValues({{QStringLiteral("islandFollowMouse"), int(mode == FollowMouse)},
                        {QStringLiteral("islandAllMonitors"), int(mode == Every)}});
}

void Monitors::choose(const QString &screen)
{
    if (has(screen))
        m_store->setValue(QStringLiteral("islandMonitor"), screen);
}

void Monitors::setNotifies(const QString &screen, bool on)
{
    if (screen.isEmpty()) {
        m_store->setValue(QStringLiteral("notifyMainIsland"), int(on));
        return;
    }
    QStringList list = text("notifyScreens").split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    list.removeAll(screen);
    if (on)
        list.append(screen);
    m_store->setValue(QStringLiteral("notifyScreens"), list.isEmpty() ? QString() : list.join(QLatin1Char('\n')) + QLatin1Char('\n'));
}

void Monitors::setProfile(const QString &screen, int id)
{
    QString kept;
    for (const QString &line : text("monitorProfiles").split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        const qsizetype tab = line.indexOf(QLatin1Char('\t'));
        if (tab > 0 && line.mid(tab + 1) != screen)
            kept += line + QLatin1Char('\n');
    }
    if (id >= 0)
        kept += QString::number(id) + QLatin1Char('\t') + screen + QLatin1Char('\n');
    m_store->setValue(QStringLiteral("monitorProfiles"), kept);
}
