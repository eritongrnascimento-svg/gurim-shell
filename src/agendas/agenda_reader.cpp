#include "agenda_reader.h"

#include <KCalendarCore/ICalFormat>
#include <KCalendarCore/MemoryCalendar>
#include <KCalendarCore/OccurrenceIterator>

std::optional<IcsAgenda> readIcs(const QByteArray &ics, const QDateTime &from, const QDateTime &to,
                                 const QTimeZone &zone)
{
    auto calendar = KCalendarCore::MemoryCalendar::Ptr(new KCalendarCore::MemoryCalendar(zone));
    KCalendarCore::ICalFormat format;
    if (!ics.trimmed().startsWith("BEGIN:VCALENDAR") || !format.fromRawString(calendar, ics))
        return std::nullopt;
    CalendarEntries entries;
    KCalendarCore::OccurrenceIterator occurrence(*calendar, from, to);
    while (occurrence.hasNext()) {
        occurrence.next();
        const KCalendarCore::Incidence::Ptr incidence = occurrence.incidence();
        if (incidence->type() != KCalendarCore::IncidenceBase::TypeEvent)
            continue;
        CalendarEntry entry;
        entry.title = incidence->summary();
        entry.allDay = incidence->allDay();
        entry.start = occurrence.occurrenceStartDate().toTimeZone(zone);
        entry.end = occurrence.occurrenceEndDate().toTimeZone(zone);
        if (entry.allDay) {
            // O dia do evento é o do calendário dele, não o do fuso local. O KCalendarCore dá o
            // último dia; o fim fica na meia-noite seguinte, como nos feriados.
            entry.start = QDateTime(occurrence.occurrenceStartDate().date(), QTime(0, 0), zone);
            entry.end = QDateTime(occurrence.occurrenceEndDate().date().addDays(1), QTime(0, 0), zone);
        }
        entries << entry;
    }
    std::sort(entries.begin(), entries.end(),
              [](const CalendarEntry &a, const CalendarEntry &b) { return a.start < b.start; });
    return IcsAgenda{calendar->nonKDECustomProperty("X-WR-CALNAME"), entries};
}
