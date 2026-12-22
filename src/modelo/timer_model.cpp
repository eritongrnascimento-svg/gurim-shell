#include "timer_model.h"

#include "clock_text.h"

#include <QCoreApplication>
#include <algorithm>
#include <cmath>
#include <ctime>

namespace {
constexpr int kDay = 24 * 60;
// Mod: kAlarmsMostMinutes (114108). Depois de uma suspensão, não todos os alarmes da noite; uma
// hora e meia, para o relógio que pula para a frente ainda tocar o seu.
constexpr qint64 kMostMinutes = 90;
const QString kOrange = QStringLiteral("#FF9F0A");

// O dia da semana do Qt (1 segunda a 7 domingo) como o do mod (0 domingo a 6 sábado).
int weekday(const QDate &date)
{
    return date.dayOfWeek() % 7;
}

// Mod: AlarmDueOn (114113). Se o alarme cai num dos minutos de `from` a `to` (contados desde o
// dia 0 juliano), num dos dias dele; `today` e `day` são os de `to`.
bool dueOn(const TimerModel::Alarm &alarm, qint64 from, qint64 to, qint64 today, int day)
{
    for (qint64 key = from; key <= to; ++key) {
        if (alarm.minute != int(key % kDay))
            continue;
        const int d = int(((day + key / kDay - today) % 7 + 7) % 7);
        if (!alarm.days || (alarm.days >> d & 1))
            return true;
    }
    return false;
}
} // namespace

TimerModel::TimerModel(QObject *parent)
    : QObject(parent)
{
}

void TimerModel::setNow(const QDateTime &now, double monotonic)
{
    if (!now.isValid())
        return;
    m_now = monotonic;
    m_date = now;
    checkAlarms(now);
    checkEnds();
    // O que se vê muda a cada segundo enquanto um corre.
    const QString shown = shownKey();
    if (shown != m_shown)
        edited();
}

double TimerModel::monotonicSeconds()
{
    timespec t{};
    clock_gettime(CLOCK_BOOTTIME, &t);
    return t.tv_sec + t.tv_nsec / 1e9;
}

QString TimerModel::shownKey() const
{
    return text(Timer) + u'|' + text(Stopwatch) + u'|' + text(Pomodoro);
}

void TimerModel::edited()
{
    m_shown = shownKey();
    if (!anyActive())
        m_activity = false; // mod 62272: sem nenhum correndo, o painel todo
    emit changed();
}

// "corre,começo,contado" de cada relógio, o Pomodoro e o minuto dos alarmes, numa linha.
QString TimerModel::stateText() const
{
    QStringList parts;
    for (const Clock &c : m_clocks)
        parts << QString::number(c.running ? 1 : 0) << QString::number(c.startedAt, 'f', 3)
              << QString::number(c.counted, 'f', 3);
    parts << QString::number(m_onBreak ? 1 : 0) << QString::number(m_rounds) << QString::number(m_alarmsMinute);
    return parts.join(u',');
}

void TimerModel::restoreState(const QString &text)
{
    const QStringList parts = text.split(u',');
    if (parts.size() != 3 * 3 + 3)
        return;
    for (int i = 0; i < 3; ++i) {
        m_clocks[i].running = parts[i * 3] == QLatin1String("1");
        m_clocks[i].startedAt = parts[i * 3 + 1].toDouble();
        m_clocks[i].counted = std::max(0.0, parts[i * 3 + 2].toDouble());
    }
    m_onBreak = parts[9] == QLatin1String("1");
    m_rounds = std::max(0, parts[10].toInt());
    m_alarmsMinute = parts[11].toLongLong();
    edited();
}

void TimerModel::setClockFormat(int format, const QLocale &locale)
{
    if (format == m_format && locale == m_locale)
        return;
    m_format = format;
    m_locale = locale;
    emit changed();
}

void TimerModel::setLengths(int timer, int focus, int pause)
{
    timer = std::clamp(timer, 1, kLongest);
    focus = std::clamp(focus, 1, kLongest);
    pause = std::clamp(pause, 1, kLongest);
    if (timer == m_seconds && focus == m_focusSeconds && pause == m_breakSeconds)
        return;
    m_seconds = timer;
    m_focusSeconds = focus;
    m_breakSeconds = pause;
    edited();
}

// Mod: Alarms (60751). Sem os dias (antes da 3.0), todos os dias.
void TimerModel::setAlarmsText(const QString &text)
{
    if (text == alarmsText())
        return;
    QList<Alarm> alarms;
    for (const QString &line : text.split(u'\n', Qt::SkipEmptyParts)) {
        if (alarms.size() >= kMaxAlarms)
            break;
        int values[4] = {0, 0, 0, kEveryDay};
        int count = 0;
        qsizetype at = 0;
        for (; count < 4; ++count) {
            if (count) {
                if (at >= line.size() || line.at(at) != u',')
                    break;
                ++at;
            }
            qsizetype end = at;
            while (end < line.size() && (line.at(end).isDigit() || (end == at && line.at(end) == u'-')))
                ++end;
            bool ok = false;
            const int value = line.mid(at, end - at).toInt(&ok);
            if (!ok)
                break;
            values[count] = value;
            at = end;
        }
        if (count < 3 || values[0] < 0 || values[0] >= kDay)
            continue;
        Alarm alarm{values[0], values[1] != 0, values[2] != 0, values[3] & kEveryDay, QString()};
        if (count == 4 && at < line.size() && line.at(at) == u',')
            alarm.name = line.mid(at + 1).left(kMaxAlarmName);
        alarms.append(alarm);
    }
    m_alarms = alarms;
    edited();
}

// Mod: SaveAlarms (60794).
QString TimerModel::alarmsText() const
{
    QString text;
    for (const Alarm &a : m_alarms)
        text += QStringLiteral("%1,%2,%3,%4,%5\n").arg(a.minute).arg(a.on ? 1 : 0).arg(a.sound ? 1 : 0).arg(a.days).arg(a.name);
    return text;
}

// Mod: TimerLength (60634).
int TimerModel::length(int mode) const
{
    return mode == Timer ? m_seconds : mode == Pomodoro ? (m_onBreak ? m_breakSeconds : m_focusSeconds) : 0;
}

double TimerModel::counted(int mode) const
{
    const Clock &c = clock(mode);
    return c.counted + (c.running ? std::max(0.0, m_now - c.startedAt) : 0);
}

double TimerModel::left(int mode) const
{
    const int l = length(mode);
    return l ? std::max(0.0, l - counted(mode)) : -1;
}

QString TimerModel::durationText(double seconds)
{
    const int whole = int(std::max(0.0, seconds));
    if (whole >= 3600)
        return QStringLiteral("%1:%2:%3").arg(whole / 3600).arg(whole / 60 % 60, 2, 10, u'0').arg(whole % 60, 2, 10, u'0');
    return QStringLiteral("%1:%2").arg(whole / 60).arg(whole % 60, 2, 10, u'0');
}

// Mod: TimerText (60688): o que falta (o cronômetro: o contado).
QString TimerModel::text(int mode) const
{
    const double l = left(mode);
    return l >= 0 ? durationText(std::ceil(l)) : durationText(counted(mode));
}

// Mod: TimerModeName (60694).
QString TimerModel::modeName(int mode) const
{
    return mode == Stopwatch ? tr("Cronômetro") : mode == Pomodoro ? (m_onBreak ? tr("Pausa") : tr("Foco")) : tr("Timer");
}

// Mod: PillTimers (60708): o que acaba primeiro (com os que acabam no mesmo segundo); o
// cronômetro quando só ele corre.
QList<int> TimerModel::pillTimers() const
{
    QList<int> shown;
    double first = 1e18;
    for (int mode : {Timer, Pomodoro})
        if (active(mode))
            first = std::min(first, std::ceil(left(mode)));
    for (int mode : {Timer, Pomodoro})
        if (active(mode) && std::ceil(left(mode)) == first)
            shown.append(mode);
    if (shown.isEmpty() && active(Stopwatch))
        shown.append(Stopwatch);
    return shown;
}

int TimerModel::pillMode() const
{
    const QList<int> shown = pillTimers();
    return shown.isEmpty() ? -1 : shown.first();
}

QString TimerModel::pillName() const
{
    const int mode = pillMode();
    return mode < 0 ? QString() : modeName(mode);
}

QString TimerModel::pillText() const
{
    const int mode = pillMode();
    return mode < 0 ? QString() : text(mode);
}

// Mod: DrawHiddenPillContents (103334): o que falta, do topo em sentido horário; o
// cronômetro, a volta inteira.
double TimerModel::share(int mode) const
{
    const int l = length(mode);
    return mode == Stopwatch || l <= 0 ? 1.0 : std::clamp(left(mode) / l, 0.0, 1.0);
}

double TimerModel::pillShare() const
{
    const int mode = pillMode();
    return mode < 0 ? 0 : share(mode);
}

QVariantList TimerModel::modes() const
{
    QVariantList list;
    for (int mode : {Timer, Stopwatch, Pomodoro}) {
        list.append(QVariantMap{{QStringLiteral("mode"), mode},
                                {QStringLiteral("running"), running(mode)},
                                {QStringLiteral("active"), active(mode)},
                                {QStringLiteral("text"), text(mode)},
                                {QStringLiteral("name"), modeName(mode)},
                                {QStringLiteral("share"), share(mode)},
                                {QStringLiteral("counted"), counted(mode)}});
    }
    return list;
}

QVariantList TimerModel::pill() const
{
    QVariantList list;
    for (int mode : pillTimers())
        list.append(QVariantMap{{QStringLiteral("mode"), mode},
                                {QStringLiteral("name"), modeName(mode)},
                                {QStringLiteral("text"), text(mode)}});
    return list;
}

// Mod: Layout (62255-62271): os que correm, o que acaba primeiro antes, e o cronômetro por último.
QVariantList TimerModel::activityModes() const
{
    QList<int> shown;
    for (int mode : {Timer, Pomodoro})
        if (active(mode))
            shown.append(mode);
    std::stable_sort(shown.begin(), shown.end(), [this](int a, int b) { return left(a) < left(b); });
    if (active(Stopwatch))
        shown.append(Stopwatch);
    const QVariantList all = modes();
    QVariantList list;
    for (int mode : shown)
        list.append(all.at(mode));
    return list;
}

// Mod: Layout (62292-62303) e DrawActivity (61956-61988): o próximo alarme ligado, dentro de um
// dia, com a hora e quanto falta (UntilText, 60479, com os textos do tempo até o próximo).
QVariantMap TimerModel::nextAlarm() const
{
    int soonest = 24 * 60 + 1;
    int index = -1;
    for (int i = 0; m_date.isValid() && i < m_alarms.size(); ++i) {
        const int until = minutesUntil(m_alarms[i], m_date);
        if (m_alarms[i].on && until < soonest) {
            soonest = until;
            index = i;
        }
    }
    if (index < 0)
        return {};
    const Alarm &a = m_alarms[index];
    const auto said = [](const char *text) { return QCoreApplication::translate("IslandModel", text); };
    const QString until = soonest <= 0 ? said("começando agora")
        : soonest < 60                 ? said("em %1 min").arg(soonest)
        : soonest % 60 == 0            ? said("em %1 h").arg(soonest / 60)
                                       : said("em %1 h %2 min").arg(soonest / 60).arg(soonest % 60);
    const QString marker = alarmMarker(a.minute);
    const QString time = marker.isEmpty() ? alarmTime(a.minute) : alarmTime(a.minute) + u' ' + marker;
    return {{QStringLiteral("index"), index},
            {QStringLiteral("title"), a.name.isEmpty() ? tr("Alarme") : a.name},
            {QStringLiteral("text"), time + QStringLiteral(" · ") + until},
            {QStringLiteral("on"), a.on}};
}

void TimerModel::showActivity(int mode)
{
    showTab(mode == Stopwatch ? StopwatchTab : mode == Pomodoro ? PomodoroTab : TimerTab);
    m_activity = anyActive();
    emit changed();
}

void TimerModel::showTab(int tab)
{
    m_activity = false;
    if (tab >= 0)
        setTab(tab);
    emit changed();
}

void TimerModel::showAll()
{
    m_activity = false;
    emit changed();
}

void TimerModel::start(int mode)
{
    Clock &c = clock(mode);
    if (!c.running) {
        c.running = true;
        c.startedAt = m_now;
    }
}

void TimerModel::reset(int mode)
{
    clock(mode) = Clock();
}

// Mod: OnMouseUp, kPrimary e kSecondary (61195-61209).
void TimerModel::primary(int mode)
{
    Clock &c = clock(mode);
    if (c.running) {
        c.counted = counted(mode);
        c.running = false;
    } else if (length(mode) > 0 || mode == Stopwatch) {
        start(mode);
    }
    edited();
}

void TimerModel::secondary(int mode)
{
    reset(mode);
    if (mode == Pomodoro) {
        m_onBreak = false;
        m_rounds = 0;
    }
    edited();
}

void TimerModel::setPreset(int minutes)
{
    setLength(0, minutes * 60);
    saveLengths();
}

void TimerModel::setLength(int which, int seconds)
{
    seconds = std::clamp(seconds, 1, kLongest);
    int &length = which == 1 ? m_focusSeconds : which == 2 ? m_breakSeconds : m_seconds;
    if (length == seconds)
        return;
    length = seconds;
    m_lengthsDirty = true;
    edited();
}

void TimerModel::saveLengths()
{
    if (!m_lengthsDirty)
        return;
    m_lengthsDirty = false;
    emit lengthsEdited();
}

void TimerModel::noticeAction(const QString &key)
{
    if (key == QLatin1String("timer-repeat")) {
        reset(Timer);
        start(Timer);
    } else if (key == QLatin1String("pomodoro-stop")) {
        reset(Pomodoro);
        m_onBreak = false;
        m_rounds = 0;
    } else {
        return;
    }
    edited();
}

void TimerModel::saveAlarm(int index, int minute, bool sound, int days, const QString &name)
{
    minute = std::clamp(minute, 0, kDay - 1);
    days &= kEveryDay;
    const QString trimmed = name.trimmed().left(kMaxAlarmName);
    if (index >= 0 && index < m_alarms.size()) {
        Alarm &a = m_alarms[index];
        a.minute = minute;
        a.sound = sound;
        a.days = days;
        a.name = trimmed;
    } else if (m_alarms.size() < kMaxAlarms) {
        m_alarms.append({minute, true, sound, days, trimmed});
    }
    std::stable_sort(m_alarms.begin(), m_alarms.end(), [](const Alarm &a, const Alarm &b) { return a.minute < b.minute; });
    edited();
    emit alarmsEdited();
}

void TimerModel::toggleAlarm(int index)
{
    if (index < 0 || index >= m_alarms.size())
        return;
    m_alarms[index].on = !m_alarms[index].on;
    edited();
    emit alarmsEdited();
}

void TimerModel::toggleAlarmSound(int index)
{
    if (index < 0 || index >= m_alarms.size())
        return;
    m_alarms[index].sound = !m_alarms[index].sound;
    edited();
    emit alarmsEdited();
}

void TimerModel::removeAlarm(int index)
{
    if (index < 0 || index >= m_alarms.size())
        return;
    m_alarms.removeAt(index);
    edited();
    emit alarmsEdited();
}

void TimerModel::setTab(int tab)
{
    tab = qBound(0, tab, 3);
    if (tab == m_tab)
        return;
    m_tab = tab;
    emit tabChanged();
}

// Mod: AlarmMinutesUntil (60881).
int TimerModel::minutesUntil(const Alarm &alarm, const QDateTime &now)
{
    const int nowMinute = now.time().hour() * 60 + now.time().minute();
    const int first = (alarm.minute - nowMinute + kDay - 1) % kDay + 1;
    for (int week = 0; week < 7; ++week) {
        const int until = first + week * kDay;
        const int day = (weekday(now.date()) + (nowMinute + until) / kDay) % 7;
        if (!alarm.days || (alarm.days >> day & 1))
            return until;
    }
    return first;
}

QString TimerModel::alarmTime(int minute) const
{
    const QString text = clockTimeText(QTime(minute / 60, minute % 60), false, m_format, m_locale);
    const qsizetype space = text.lastIndexOf(u' ');
    return space < 0 ? text : text.left(space);
}

QString TimerModel::alarmMarker(int minute) const
{
    const QString text = clockTimeText(QTime(minute / 60, minute % 60), false, m_format, m_locale);
    const qsizetype space = text.lastIndexOf(u' ');
    return space < 0 ? QString() : text.mid(space + 1);
}

// Mod: ClockShows12Hours (60908).
bool TimerModel::twelveHours() const
{
    return !alarmMarker(13 * 60).isEmpty();
}

// Mod: Weekdays (60820): o primeiro dia da semana do idioma e as iniciais.
QVariantList TimerModel::weekdays() const
{
    QVariantList list;
    const int first = m_locale.firstDayOfWeek() % 7;
    for (int i = 0; i < 7; ++i) {
        const int day = (first + i) % 7;
        list.append(QVariantMap{{QStringLiteral("day"), day},
                                {QStringLiteral("letter"), m_locale.dayName(day ? day : 7, QLocale::NarrowFormat)}});
    }
    return list;
}

// Mod: AlarmDaysText (60855).
QString TimerModel::daysText(int days) const
{
    if (days == kEveryDay)
        return tr("Todos os dias");
    if (!days)
        return tr("Uma vez");
    if (days == kWeekdays)
        return tr("Dias úteis");
    if (days == kWeekends)
        return tr("Fins de semana");
    QStringList names;
    const int first = m_locale.firstDayOfWeek() % 7;
    for (int i = 0; i < 7; ++i) {
        const int day = (first + i) % 7;
        if (days >> day & 1)
            names << m_locale.dayName(day ? day : 7, QLocale::ShortFormat).remove(u'.');
    }
    return names.join(QStringLiteral(", "));
}

QVariantList TimerModel::alarms() const
{
    QVariantList list;
    for (const Alarm &a : m_alarms) {
        // Mod 62076: "Acordar · AM · Dias úteis · sem som".
        QString when = daysText(a.days);
        if (const QString marker = alarmMarker(a.minute); !marker.isEmpty())
            when = marker + QStringLiteral(" · ") + when;
        if (!a.name.isEmpty())
            when = a.name + QStringLiteral(" · ") + when;
        if (!a.sound)
            when += tr(" · sem som");
        list.append(QVariantMap{{QStringLiteral("minute"), a.minute},
                                {QStringLiteral("on"), a.on},
                                {QStringLiteral("sound"), a.sound},
                                {QStringLiteral("days"), a.days},
                                {QStringLiteral("name"), a.name},
                                {QStringLiteral("time"), alarmTime(a.minute)},
                                {QStringLiteral("marker"), alarmMarker(a.minute)},
                                {QStringLiteral("when"), when}});
    }
    return list;
}

// Mod: CheckAlarms (114131). Cada minuto desde a última olhada, para um pulado ainda tocar; um
// minuto de novo (o relógio voltando) não toca duas vezes; a primeira olhada só anota o minuto.
// O aviso tem o Parar, e o som toca de novo até ele, por um minuto no máximo (114181-114190).
void TimerModel::checkAlarms(const QDateTime &now)
{
    const qint64 today = now.date().toJulianDay();
    const qint64 key = today * kDay + now.time().hour() * 60 + now.time().minute();
    if (key <= m_alarmsMinute)
        return;
    const qint64 from = m_alarmsMinute < 0 ? key + 1 : std::max(m_alarmsMinute + 1, key - kMostMinutes + 1);
    // Os minutos mais para trás que os olhados agora (uma suspensão longa): tocaram para ninguém.
    const qint64 skippedFrom = std::max(m_alarmsMinute + 1, from - 7 * kDay);
    const qint64 skippedTo = m_alarmsMinute < 0 ? -1 : from - 1;
    m_alarmsMinute = key;
    const int day = weekday(now.date());
    bool onceRang = false;
    for (Alarm &alarm : m_alarms) {
        if (!alarm.on)
            continue;
        if (!dueOn(alarm, from, key, today, day)) {
            // Um de uma vez só que passou sem ser visto desliga, sem tocar um dia depois.
            if (!alarm.days && dueOn(alarm, skippedFrom, skippedTo, today, day)) {
                alarm.on = false;
                onceRang = true;
            }
            continue;
        }
        if (!alarm.days) {
            alarm.on = false; // de uma vez só: desliga, como o do iPhone
            onceRang = true;
        }
        const QString time = alarmTime(alarm.minute);
        const QString marker = alarmMarker(alarm.minute);
        emit rang(QStringLiteral("clock"), kOrange, alarm.name.isEmpty() ? tr("Alarme") : alarm.name,
                  marker.isEmpty() ? time : time + u' ' + marker,
                  alarm.sound ? QStringLiteral("alarm-clock-elapsed") : QString(), true,
                  {QVariantMap{{QStringLiteral("text"), tr("Parar")}, {QStringLiteral("key"), QStringLiteral("alarm-stop")}}},
                  true);
    }
    if (onceRang) {
        edited();
        emit alarmsEdited();
    }
}

// Mod: CheckTimer (114230). O fim de cada um, o seu aviso; o Pomodoro passa para a próxima parte
// a partir de quando esta acabou (notado um pouco depois; não depois de uma suspensão longa).
// Os botões do iPhone (114243-114266); dois acabando juntos, dois avisos na fila e um som só
// (114276-114279).
void TimerModel::checkEnds()
{
    const auto button = [](const QString &text, const QString &key) {
        return QVariant(QVariantMap{{QStringLiteral("text"), text}, {QStringLiteral("key"), key}});
    };
    bool ended = false;
    for (int mode : {Timer, Pomodoro}) {
        Clock &c = clock(mode);
        const int l = length(mode);
        if (!c.running || !l || counted(mode) < l)
            continue;
        QString title;
        QString text;
        QVariantList actions;
        if (mode == Pomodoro) {
            actions = {button(tr("Parar"), QStringLiteral("pomodoro-stop")), button(tr("OK"), QString())};
            const double over = counted(mode) - l;
            if (!m_onBreak)
                ++m_rounds;
            m_onBreak = !m_onBreak;
            c.counted = 0;
            c.startedAt = m_now - (over > 0 && over < 60 ? over : 0);
            title = m_onBreak ? tr("Hora da pausa") : tr("De volta ao foco");
            text = modeName(mode) + QStringLiteral(" · ") + this->text(mode);
        } else {
            actions = {button(tr("Repetir"), QStringLiteral("timer-repeat")), button(tr("Parar"), QString())};
            title = tr("Acabou o tempo");
            text = durationText(l);
            reset(mode);
        }
        // Mod 114279: o som do fim (MessageBeep), sempre, um só para os que acabam juntos.
        emit rang(QStringLiteral("timer"), kOrange, title, text, ended ? QString() : QStringLiteral("dialog-information"),
                  false, actions, false);
        ended = true;
    }
}
