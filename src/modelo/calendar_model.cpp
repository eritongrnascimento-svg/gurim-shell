#include "calendar_model.h"

#include "clock_text.h"

#include <QSet>

static constexpr int kOnTimeSeconds = 2 * 60;        // mod: kReminderOnTimeMinutes
static constexpr int kMissedSeconds = 12 * 60 * 60;  // mod: kReminderMissedMinutes
static constexpr int kAllDayReminderMinute = 9 * 60; // mod: kAllDayReminderMinute
static constexpr int kShownPerKind = 4;              // mod: kEventsShown
static constexpr int kHolidaysShown = 2;
static constexpr int kUpcomingShown = 4;
static const QColor kUserRed(0xFF453A);
static const QColor kHolidayGreen(0x33C759);

static QString capitalized(QString text)
{
    if (!text.isEmpty())
        text[0] = text.at(0).toUpper();
    return text;
}

// A ocorrência passa por esse dia: do início (incluído) ao fim (excluído).
static bool onDay(const CalendarEntry &entry, const QDate &day)
{
    const QDate first = entry.start.date();
    QDate last = entry.end.isValid() && entry.end > entry.start ? entry.end.date() : first;
    if (last > first && entry.end.time() == QTime(0, 0))
        last = last.addDays(-1);
    return first <= day && day <= last;
}

void CalendarModel::update(const QDateTime &now, const QString &timeText, int clockFormat,
                           const QLocale &locale)
{
    if (timeText != m_timeText) {
        m_timeText = timeText;
        emit timeChanged();
    }
    const QDate today = now.date();
    const bool newMinute = now.isValid() && (!m_now.isValid() || now.time().minute() != m_now.time().minute()
                                             || today != m_today);
    m_now = now;
    if (today != m_today || locale != m_locale || clockFormat != m_clockFormat) {
        // Outro dia: o mês à mostra e o dia escolhido acompanham, se eram os de hoje.
        const bool follows = !m_month.isValid() || !m_today.isValid()
            || (m_month.year() == m_today.year() && m_month.month() == m_today.month());
        if (!m_selected.isValid() || m_selected == m_today)
            m_selected = today;
        m_today = today;
        m_locale = locale;
        m_clockFormat = clockFormat;
        if (follows && today.isValid())
            m_month = QDate(today.year(), today.month(), 1);
        emit monthChanged();
        emit eventsChanged();
    } else if (newMinute && m_hidePastAfter > 0) {
        emit eventsChanged(); // um evento pode ter passado do prazo de esconder
    }
    checkReminders();
}

void CalendarModel::showMonth(const QDate &day)
{
    if (!day.isValid())
        return;
    const QDate month(day.year(), day.month(), 1);
    if (month == m_month)
        return;
    m_month = month;
    emit monthChanged();
}

void CalendarModel::showDate(const QDate &day)
{
    if (!day.isValid())
        return;
    showMonth(day);
    if (day == m_selected && !m_showHidden)
        return;
    m_selected = day;
    m_showHidden = false;
    emit monthChanged();
    emit eventsChanged();
}

void CalendarModel::selectDay(int index)
{
    if (!m_month.isValid() || index < 0 || index >= 42)
        return;
    const int lead = (m_month.dayOfWeek() - m_locale.firstDayOfWeek() + 7) % 7;
    const QDate day = m_month.addDays(index - lead);
    if (day == m_selected)
        return;
    m_selected = day;
    m_showHidden = false;
    emit monthChanged();
    emit eventsChanged();
}

QString CalendarModel::dateText() const
{
    return capitalized(m_locale.toString(m_today, QLocale::LongFormat));
}

QString CalendarModel::title() const
{
    // O Qt não tem o formato "mês e ano" da região: ele vem com os textos do idioma.
    //: Formato de data do Qt (QDate::toString): o mês e o ano no título do calendário.
    return capitalized(m_locale.toString(m_month, tr("MMMM 'de' yyyy")));
}

QStringList CalendarModel::weekdays() const
{
    QStringList names;
    for (int column = 0; column < 7; ++column)
        names << m_locale.standaloneDayName((m_locale.firstDayOfWeek() - 1 + column) % 7 + 1,
                                            QLocale::NarrowFormat);
    return names;
}

QVariantList CalendarModel::days() const
{
    QVariantList days;
    if (!m_month.isValid())
        return days;
    const int lead = (m_month.dayOfWeek() - m_locale.firstDayOfWeek() + 7) % 7;
    const QDate first = m_month.addDays(-lead);
    for (int index = 0; index < 42; ++index) {
        const QDate day = first.addDays(index);
        bool hasEvents = false, holiday = false;
        QColor color;
        for (const UserEvent &event : m_events)
            hasEvents |= event.date == day;
        for (const CalendarEntry &entry : m_agendas) {
            if (onDay(entry, day)) {
                hasEvents = true;
                if (!color.isValid())
                    color = entry.color;
            }
        }
        for (const CalendarEntry &entry : m_holidays)
            holiday |= onDay(entry, day);
        days << QVariantMap{{QStringLiteral("day"), day.day()},
                            {QStringLiteral("inMonth"), day.month() == m_month.month()},
                            {QStringLiteral("today"), day == m_today},
                            {QStringLiteral("selected"), day == m_selected},
                            {QStringLiteral("hasEvents"), hasEvents},
                            {QStringLiteral("holiday"), holiday},
                            {QStringLiteral("color"), color}};
    }
    return days;
}

QString CalendarModel::timeOf(int minute) const
{
    if (minute < 0)
        return tr("Dia todo");
    return clockTimeText(QTime(minute / 60, minute % 60), false, m_clockFormat, m_locale);
}

QString CalendarModel::shortDate(const QDate &date) const
{
    //: Formato de data do Qt (QDate::toString): o dia e o mês curto de um evento, neste ano.
    const QString thisYear = tr("d MMM");
    //: Formato de data do Qt (QDate::toString): o dia, o mês curto e o ano de um evento.
    const QString otherYear = tr("d MMM yyyy");
    return m_locale.toString(date, date.year() == m_today.year() ? thisYear : otherYear);
}

bool CalendarModel::hiddenAsPast(const QDateTime &end) const
{
    static const int kDays[] = {0, 1, 7, 30};
    if (m_hidePastAfter <= 0 || m_showHidden || !m_now.isValid())
        return false;
    return end.addDays(kDays[qBound(0, m_hidePastAfter, 3)]) < m_now;
}

QString CalendarModel::dayTitle() const
{
    //: Formato de data do Qt (QDate::toString): o dia e o mês do título dos eventos do dia.
    return tr("Eventos, %1").arg(m_locale.toString(m_selected, tr("d 'de' MMMM")));
}

QVariantList CalendarModel::dayEvents() const
{
    QVariantList rows;
    const QDate day = m_selected;
    auto row = [](const QString &kind, const QString &title, const QString &time, const QColor &color) {
        return QVariantMap{{QStringLiteral("kind"), kind}, {QStringLiteral("title"), title},
                           {QStringLiteral("time"), time}, {QStringLiteral("color"), color},
                           {QStringLiteral("id"), QString()}, {QStringLiteral("minute"), -1},
                           {QStringLiteral("remind"), false}, {QStringLiteral("fired"), false}};
    };
    auto more = [&rows, &row](int count) {
        if (count > 0)
            rows << row(QStringLiteral("more"), tr("+%1 mais").arg(count), QString(), QColor());
    };

    int shown = 0;
    for (const CalendarEntry &entry : m_holidays)
        if (onDay(entry, day) && shown++ < kHolidaysShown)
            rows << row(QStringLiteral("holiday"), entry.title, QString(), kHolidayGreen);

    shown = 0;
    int extra = 0;
    for (const CalendarEntry &entry : m_agendas) {
        if (!onDay(entry, day) || hiddenAsPast(entry.end.isValid() ? entry.end : entry.start))
            continue;
        if (shown++ >= kShownPerKind) {
            ++extra;
            continue;
        }
        const bool wholeDay = entry.allDay || entry.start.date() < day;
        rows << row(QStringLiteral("agenda"), entry.title,
                    wholeDay ? tr("Dia todo") : clockTimeText(entry.start.time(), false, m_clockFormat, m_locale),
                    entry.color);
    }
    more(extra);

    QList<UserEvent> events;
    for (const UserEvent &event : m_events)
        if (event.date == day)
            events << event;
    std::stable_sort(events.begin(), events.end(),
                     [](const UserEvent &a, const UserEvent &b) { return a.minute < b.minute; });
    shown = extra = 0;
    for (const UserEvent &event : events) {
        const QDateTime end = event.minute < 0 ? QDateTime(event.date.addDays(1), QTime(0, 0))
                                               : QDateTime(event.date, QTime(event.minute / 60, event.minute % 60));
        if (hiddenAsPast(end))
            continue;
        if (shown++ >= kShownPerKind) {
            ++extra;
            continue;
        }
        QVariantMap user = row(QStringLiteral("user"), event.title, timeOf(event.minute), kUserRed);
        user[QStringLiteral("id")] = QString::number(event.id);
        user[QStringLiteral("minute")] = event.minute;
        user[QStringLiteral("remind")] = event.remind;
        user[QStringLiteral("fired")] = event.fired;
        rows << user;
    }
    more(extra);
    return rows;
}

int CalendarModel::hiddenCount() const
{
    if (m_hidePastAfter <= 0 || m_showHidden)
        return 0;
    int hidden = 0;
    for (const CalendarEntry &entry : m_agendas)
        hidden += onDay(entry, m_selected) && hiddenAsPast(entry.end.isValid() ? entry.end : entry.start);
    for (const UserEvent &event : m_events) {
        if (event.date != m_selected)
            continue;
        hidden += hiddenAsPast(event.minute < 0 ? QDateTime(event.date.addDays(1), QTime(0, 0))
                                                : QDateTime(event.date, QTime(event.minute / 60, event.minute % 60)));
    }
    return hidden;
}

void CalendarModel::showHidden()
{
    if (m_showHidden)
        return;
    m_showHidden = true;
    emit eventsChanged();
}

QString CalendarModel::selectedWeekday() const
{
    return capitalized(m_locale.standaloneDayName(m_selected.dayOfWeek(), QLocale::LongFormat));
}

QString CalendarModel::selectedMonth() const
{
    return capitalized(m_locale.standaloneMonthName(m_selected.month(), QLocale::LongFormat));
}

QString CalendarModel::selectedHoliday() const
{
    for (const CalendarEntry &entry : m_holidays)
        if (onDay(entry, m_selected))
            return entry.title;
    return {};
}

QVariantList CalendarModel::upcoming() const
{
    QVariantList rows;
    QSet<QString> seen;
    for (const CalendarEntry &entry : m_agendas) {
        if (rows.size() >= kUpcomingShown)
            break;
        if (entry.allDay ? entry.start.date() < m_today : entry.start < m_now)
            continue;
        const QString time = clockTimeText(entry.start.time(), false, m_clockFormat, m_locale);
        const QString text = entry.allDay ? entry.title : time + QStringLiteral(" · ") + entry.title;
        const QString key = entry.start.date().toString(Qt::ISODate) + text;
        if (seen.contains(key))
            continue; // a mesma ocorrência em duas agendas
        seen.insert(key);
        rows << QVariantMap{{QStringLiteral("date"), shortDate(entry.start.date())},
                            {QStringLiteral("text"), text},
                            {QStringLiteral("color"), entry.color},
                            {QStringLiteral("day"), entry.start.date().toString(Qt::ISODate)}};
    }
    return rows;
}

bool CalendarModel::nextTimedEvent(int limit, QString *title, int *minutes, QDate *day) const
{
    if (!m_now.isValid())
        return false;
    const int now = m_now.time().hour() * 60 + m_now.time().minute();
    int best = limit + 1;
    auto consider = [&](const QDate &date, int minute, const QString &name) {
        const qint64 until = m_today.daysTo(date) * 24 * 60 + minute - now;
        if (minute < 0 || until < 0 || until >= best)
            return;
        best = int(until);
        *title = name.isEmpty() ? tr("Evento") : name;
        *day = date;
    };
    for (const UserEvent &event : m_events)
        consider(event.date, event.minute, event.title);
    for (const CalendarEntry &entry : m_agendas)
        if (!entry.allDay)
            consider(entry.start.date(), entry.start.time().hour() * 60 + entry.start.time().minute(), entry.title);
    if (best > limit)
        return false;
    *minutes = best;
    return true;
}

QVariantList CalendarModel::upcomingHolidays() const
{
    QVariantList rows;
    for (const CalendarEntry &entry : m_holidays) {
        if (rows.size() >= kUpcomingShown)
            break;
        if (entry.start.date() < m_today)
            continue;
        rows << QVariantMap{{QStringLiteral("date"), shortDate(entry.start.date())},
                            {QStringLiteral("text"), entry.title},
                            {QStringLiteral("color"), kHolidayGreen},
                            {QStringLiteral("day"), entry.start.date().toString(Qt::ISODate)}};
    }
    return rows;
}

void CalendarModel::setAgendaEntries(const CalendarEntries &entries)
{
    CalendarEntries sorted = entries;
    std::stable_sort(sorted.begin(), sorted.end(),
                     [](const CalendarEntry &a, const CalendarEntry &b) { return a.start < b.start; });
    if (sorted == m_agendas)
        return;
    m_agendas = sorted;
    emit monthChanged();
    emit eventsChanged();
}

void CalendarModel::setHolidays(const CalendarEntries &entries)
{
    if (entries == m_holidays)
        return;
    m_holidays = entries;
    emit monthChanged();
    emit eventsChanged();
}

void CalendarModel::setAgendaRows(const QVariantList &rows)
{
    if (rows == m_agendaRows)
        return;
    m_agendaRows = rows;
    emit agendasChanged();
}

void CalendarModel::setAgendaError(const QString &error)
{
    if (error == m_agendaError)
        return;
    m_agendaError = error;
    emit agendasChanged();
}

// ---- Os eventos do usuário ----

QDateTime CalendarModel::dueTime(const UserEvent &event) const
{
    const int minute = event.minute < 0 ? kAllDayReminderMinute : event.minute;
    return QDateTime(event.date, QTime(minute / 60, minute % 60));
}

QString CalendarModel::addEvent(const QString &title, int minute, bool remind)
{
    if (m_events.size() >= maxEvents() || !m_selected.isValid())
        return {};
    UserEvent event;
    // Como o mod, a hora da criação; um a mais que o maior, se dois nascem no mesmo instante.
    event.id = m_now.isValid() ? m_now.toMSecsSinceEpoch() : 1;
    for (const UserEvent &other : std::as_const(m_events))
        event.id = std::max(event.id, other.id + 1);
    event.date = m_selected;
    m_events << event;
    updateEvent(QString::number(event.id), title, minute, remind);
    return QString::number(event.id);
}

void CalendarModel::updateEvent(const QString &id, const QString &title, int minute, bool remind)
{
    for (UserEvent &event : m_events) {
        if (QString::number(event.id) != id)
            continue;
        QString clean = title.simplified();
        clean.remove(QLatin1Char('\t'));
        event.title = clean.isEmpty() ? tr("Evento") : clean;
        event.minute = minute < 0 ? -1 : qMin(minute, 24 * 60 - 1);
        event.remind = remind;
        // Já passou da hora: não toca. Adiado, volta a tocar.
        event.fired = m_now.isValid() && dueTime(event) <= m_now;
        edited();
        return;
    }
}

void CalendarModel::removeEvent(const QString &id)
{
    for (qsizetype i = 0; i < m_events.size(); ++i) {
        if (QString::number(m_events[i].id) == id) {
            m_events.removeAt(i);
            edited();
            return;
        }
    }
}

int CalendarModel::pastEventCount() const
{
    int past = 0;
    for (const UserEvent &event : m_events)
        past += event.date < m_today;
    return past;
}

void CalendarModel::deletePastEvents()
{
    if (m_events.removeIf([this](const UserEvent &event) { return event.date < m_today; }) > 0)
        edited();
}

void CalendarModel::edited()
{
    emit monthChanged();
    emit eventsChanged();
    emit eventsEdited();
}

QString CalendarModel::eventsText() const
{
    QStringList lines;
    for (const UserEvent &event : m_events)
        lines << QStringLiteral("%1\t%2\t%3\t%4\t%5\t%6\t%7\t%8")
                     .arg(event.id)
                     .arg(event.date.year())
                     .arg(event.date.month())
                     .arg(event.date.day())
                     .arg(event.minute)
                     .arg(event.remind ? 1 : 0)
                     .arg(event.fired ? 1 : 0)
                     .arg(event.title);
    return lines.join(QLatin1Char('\n'));
}

void CalendarModel::setEventsText(const QString &text)
{
    if (text == eventsText())
        return;
    QList<UserEvent> events;
    for (const QString &line : text.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        const QStringList parts = line.split(QLatin1Char('\t'));
        if (parts.size() < 8)
            continue;
        UserEvent event;
        event.id = parts[0].toLongLong();
        event.date = QDate(parts[1].toInt(), parts[2].toInt(), parts[3].toInt());
        event.minute = parts[4].toInt();
        event.remind = parts[5] == QLatin1String("1");
        event.fired = parts[6] == QLatin1String("1");
        event.title = parts.mid(7).join(QLatin1Char('\t'));
        if (event.id && event.date.isValid() && event.minute >= -1 && event.minute < 24 * 60)
            events << event;
    }
    m_events = events.mid(0, maxEvents());
    emit monthChanged();
    emit eventsChanged();
    checkReminders();
}

// ---- O lembrete ----

void CalendarModel::checkReminders()
{
    if (!m_now.isValid())
        return;
    bool fired = false;
    const qsizetype waiting = m_reminders.size();
    for (UserEvent &event : m_events) {
        if (!event.remind || event.fired)
            continue;
        const QDateTime due = dueTime(event);
        if (due > m_now)
            continue;
        const qint64 late = due.secsTo(m_now);
        // O do dia todo pode ser perdido até o fim do dia.
        const qint64 window = event.minute < 0 ? due.secsTo(QDateTime(event.date.addDays(1), QTime(0, 0)))
                                               : kMissedSeconds;
        if (late <= window)
            m_reminders << Reminder{event.title, event.date, event.minute, late > kOnTimeSeconds};
        event.fired = fired = true;
    }
    if (fired)
        edited();
    if (m_reminders.size() != waiting)
        emit reminderChanged();
}

QVariantMap CalendarModel::reminder() const
{
    if (m_reminders.isEmpty())
        return {};
    const Reminder &first = m_reminders.first();
    QString text = timeOf(first.minute);
    if (first.missed)
        text += tr("  ·  Perdido");
    return {{QStringLiteral("title"), first.title},
            {QStringLiteral("text"), text},
            {QStringLiteral("missed"), first.missed}};
}

QDate CalendarModel::reminderDate() const
{
    return m_reminders.isEmpty() ? QDate() : m_reminders.first().date;
}

void CalendarModel::dismissReminder()
{
    if (m_reminders.isEmpty())
        return;
    m_reminders.removeFirst();
    emit reminderChanged();
}

// ---- Opções ----

void CalendarModel::setShowEvents(bool on)
{
    if (on == m_showEvents)
        return;
    m_showEvents = on;
    emit optionsChanged();
}

void CalendarModel::setBigDay(bool on)
{
    if (on == m_bigDay)
        return;
    m_bigDay = on;
    emit optionsChanged();
}

void CalendarModel::setHidePastAfter(int choice)
{
    choice = qBound(0, choice, 3);
    if (choice == m_hidePastAfter)
        return;
    m_hidePastAfter = choice;
    emit optionsChanged();
    emit eventsChanged();
}

void CalendarModel::setTodayColor(int choice, const QColor &custom)
{
    choice = qBound(0, choice, 2);
    if (choice == m_todayChoice && custom == m_customToday)
        return;
    m_todayChoice = choice;
    m_customToday = custom;
    emit optionsChanged();
}

void CalendarModel::setAccent(const QColor &accent)
{
    if (accent == m_accent || !accent.isValid())
        return;
    m_accent = accent;
    emit optionsChanged();
}

QColor CalendarModel::todayColor() const
{
    return m_todayChoice == 1 ? m_accent : m_todayChoice == 2 ? m_customToday : kUserRed;
}

QColor CalendarModel::todayInk() const
{
    // O número sobre o círculo: escuro em uma cor clara (mod: luminância acima de 0,62).
    const QColor color = todayColor();
    const double luminance = 0.2126 * color.redF() + 0.7152 * color.greenF() + 0.0722 * color.blueF();
    return luminance > 0.62 ? QColor::fromRgbF(0.02f, 0.02f, 0.03f) : QColor(Qt::white);
}
