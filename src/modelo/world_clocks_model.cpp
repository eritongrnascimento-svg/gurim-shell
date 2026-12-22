#include "world_clocks_model.h"

#include "clock_text.h"

#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTimeZone>

#include <algorithm>

namespace {
bool validZone(const QString &id)
{
    return !id.isEmpty() && QTimeZone(id.toUtf8()).isValid();
}
} // namespace

QString WorldClocksModel::defaultPlasmaFile()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
        + QStringLiteral("/plasma-org.kde.plasma.desktop-appletsrc");
}

void WorldClocksModel::setOptions(bool wanted, bool inClock)
{
    if (wanted == m_wanted && inClock == m_inClock)
        return;
    m_wanted = wanted;
    m_inClock = inClock;
    recompute();
    emit changed();
}

void WorldClocksModel::setClockFormat(int format, const QLocale &locale)
{
    if (format == m_format && locale == m_locale)
        return;
    m_format = format;
    m_locale = locale;
    recompute();
    emit changed();
}

void WorldClocksModel::setNow(const QDateTime &now)
{
    const bool minuteChanged = !m_now.isValid() || now.date() != m_now.date()
        || now.time().hour() != m_now.time().hour() || now.time().minute() != m_now.time().minute();
    m_now = now;
    if (!minuteChanged)
        return; // Os relógios remotos não exibem segundos; não recalcular fusos dez vezes por segundo.
    const QList<Shown> before = m_shown;
    recompute();
    // Só quando a hora de algum muda (mod: `clocks != m_worldClocks`, 102132).
    if (m_shown != before)
        emit changed();
}

void WorldClocksModel::setStored(const QString &text)
{
    QList<Zone> zones;
    for (const QString &line : text.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        const QString id = line.section(QLatin1Char('\t'), 0, 0).trimmed();
        if (!id.isEmpty() && zones.size() < kMax)
            zones.append({id, line.section(QLatin1Char('\t'), 1).trimmed().left(kMaxName)});
    }
    if (zones.size() == m_zones.size()
        && std::equal(zones.begin(), zones.end(), m_zones.begin(),
                      [](const Zone &a, const Zone &b) { return a.id == b.id && a.name == b.name; }))
        return;
    m_zones = zones;
    recompute();
    emit changed();
}

QString WorldClocksModel::stored() const
{
    QStringList lines;
    for (const Zone &zone : m_zones)
        lines << (zone.name.isEmpty() ? zone.id : zone.id + QLatin1Char('\t') + zone.name);
    return lines.join(QLatin1Char('\n'));
}

QString WorldClocksModel::cityOf(const QString &id)
{
    return id.section(QLatin1Char('/'), -1).replace(QLatin1Char('_'), QLatin1Char(' '));
}

QString WorldClocksModel::mark(int days)
{
    // O sinal de menos é o U+2212 do mod (60435).
    return days > 0 ? QStringLiteral(" +1") : days < 0 ? QStringLiteral(" −1") : QString();
}

// Mod: ReadWorldClocks (60378): cada relógio ligado com o nome (o escolhido ou o do fuso), a hora lá
// e quantos dias à frente ou atrás daqui (-1, 0, 1); o fuso que não se acha fica de fora.
void WorldClocksModel::recompute()
{
    m_shown.clear();
    if (!m_wanted || !m_now.isValid())
        return;
    const QDate here = m_now.toLocalTime().date();
    for (const Zone &zone : active()) {
        const QTimeZone tz(zone.id.toUtf8());
        if (!tz.isValid())
            continue;
        const QDateTime there = m_now.toTimeZone(tz);
        m_shown.append({zone.name.isEmpty() ? cityOf(zone.id) : zone.name,
                        clockTimeText(there.time(), false, m_format, m_locale),
                        int(std::clamp<qint64>(here.daysTo(there.date()), -1, 1))});
    }
}

QVariantList WorldClocksModel::clocks() const
{
    QVariantList list;
    for (const Shown &clock : m_shown)
        list.append(QVariantMap{{QStringLiteral("name"), clock.name},
                                {QStringLiteral("time"), clock.time},
                                {QStringLiteral("days"), clock.days},
                                {QStringLiteral("text"), clock.time + mark(clock.days)}});
    return list;
}

// Mod 110751: o nome e a hora de cada um, uma linha cada, sem o dia.
QString WorldClocksModel::itemTip() const
{
    if (m_shown.isEmpty())
        return tr("Adicione relógios no painel do calendário (Relógios mundiais)");
    QStringList lines;
    for (const Shown &clock : m_shown)
        lines << clock.name + QStringLiteral("  ") + clock.time;
    return lines.join(QLatin1Char('\n'));
}

// Mod: WorldClocksTipText (60425), com o dia à frente ou atrás marcado.
QString WorldClocksModel::clockTip() const
{
    if (!m_wanted || !m_inClock)
        return {};
    if (m_shown.isEmpty())
        return tr("Adicione relógios no painel do calendário (Relógios mundiais)");
    QStringList lines;
    for (const Shown &clock : m_shown)
        lines << clock.name + QStringLiteral("  ") + clock.time + mark(clock.days);
    return lines.join(QLatin1Char('\n'));
}

QVariantList WorldClocksModel::zones() const
{
    QVariantList list;
    for (const Zone &zone : active())
        list.append(QVariantMap{{QStringLiteral("id"), zone.id},
                                {QStringLiteral("name"), zone.name},
                                {QStringLiteral("text"), zone.name.isEmpty() ? cityOf(zone.id) : zone.name}});
    return list;
}

void WorldClocksModel::setEditing(bool on)
{
    if (on == m_editing)
        return;
    m_editing = on;
    emit editingChanged();
}

QVariantList WorldClocksModel::search(const QString &text, int limit) const
{
    const QString query = text.trimmed().replace(QLatin1Char(' '), QLatin1Char('_'));
    QVariantList found;
    if (query.isEmpty())
        return found;
    QList<QByteArray> ids = QTimeZone::availableTimeZoneIds();
    std::sort(ids.begin(), ids.end());
    // O que é cidade tem lugar e nome ("America/Sao_Paulo"); "Etc/" e os apelidos antigos ficam fora.
    for (const QByteArray &raw : std::as_const(ids)) {
        const QString id = QString::fromLatin1(raw);
        if (!id.contains(QLatin1Char('/')) || id.startsWith(QLatin1String("Etc/")) || id.startsWith(QLatin1String("posix"))
            || id.startsWith(QLatin1String("right")))
            continue;
        if (!id.contains(query, Qt::CaseInsensitive))
            continue;
        found.append(QVariantMap{{QStringLiteral("id"), id},
                                 {QStringLiteral("text"), cityOf(id) + QStringLiteral("  ·  ")
                                      + id.section(QLatin1Char('/'), 0, 0)}});
        if (found.size() >= limit)
            break;
    }
    return found;
}

bool WorldClocksModel::add(const QString &id, const QString &name)
{
    if (!canAdd() || !validZone(id))
        return false;
    for (const Zone &zone : std::as_const(m_zones))
        if (zone.id == id)
            return false;
    m_zones.append({id, name.trimmed().left(kMaxName)});
    recompute();
    emit changed();
    emit storedChanged(stored());
    return true;
}

void WorldClocksModel::remove(int index)
{
    if (fromPlasma() || index < 0 || index >= m_zones.size())
        return;
    m_zones.removeAt(index);
    recompute();
    emit changed();
    emit storedChanged(stored());
}

QList<WorldClocksModel::Zone> WorldClocksModel::active() const
{
    if (m_plasma.isEmpty())
        return m_zones;
    QList<Zone> zones;
    for (const QString &id : m_plasma)
        zones.append({id, QString()});
    return zones;
}

// O relógio digital do Plasma guarda os fusos que o usuário incluiu em `selectedTimeZones`, separados
// por vírgula, com "Local" para o daqui; o arquivo só é lido. Cabem os dois primeiros (mod: 60384).
void WorldClocksModel::reloadPlasma()
{
    QStringList found;
    QFile file(m_plasmaFile);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QString key = QStringLiteral("selectedTimeZones=");
        while (!file.atEnd() && found.size() < kMax) {
            const QString line = QString::fromUtf8(file.readLine()).trimmed();
            if (!line.startsWith(key))
                continue;
            for (const QString &id : line.mid(key.size()).split(QLatin1Char(','), Qt::SkipEmptyParts)) {
                const QString zone = id.trimmed();
                if (zone != QLatin1String("Local") && !found.contains(zone) && validZone(zone) && found.size() < kMax)
                    found.append(zone);
            }
        }
    }
    // Quem grava o arquivo o troca por outro (o inode muda): o que se vigia vale de novo.
    const QStringList watched = m_watcher->files();
    if (QFileInfo::exists(m_plasmaFile) && !watched.contains(m_plasmaFile))
        m_watcher->addPath(m_plasmaFile);
    if (found == m_plasma)
        return;
    m_plasma = found;
    recompute();
    emit changed();
}

// Mod 60348: o aviso de que o que Windows guarda mudou (aqui o arquivo e a pasta dele, para o arquivo
// que some e volta), e a leitura de novo, como ReadWorldClocks quando chega WM_APP_WORLD_CLOCKS (119005).
void WorldClocksModel::setPlasmaFile(const QString &path)
{
    if (!m_watcher) {
        m_watcher = new QFileSystemWatcher(this);
        connect(m_watcher, &QFileSystemWatcher::fileChanged, this, &WorldClocksModel::reloadPlasma);
        connect(m_watcher, &QFileSystemWatcher::directoryChanged, this, &WorldClocksModel::reloadPlasma);
    }
    if (!m_watcher->files().isEmpty() || !m_watcher->directories().isEmpty())
        m_watcher->removePaths(m_watcher->files() + m_watcher->directories());
    m_plasmaFile = path;
    const QString dir = QFileInfo(path).absolutePath();
    if (!path.isEmpty() && QFileInfo(dir).isDir())
        m_watcher->addPath(dir);
    reloadPlasma();
}
