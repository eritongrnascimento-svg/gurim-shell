#include "holidays.h"

#include <KHolidays/HolidayRegion>

#include <algorithm>

CalendarEntries holidays(const QString &country, const QString &language, const QDate &from,
                         const QDate &to)
{
    const QString code = KHolidays::HolidayRegion::defaultRegionCode(country.toLower(), language);
    if (code.isEmpty())
        return {};
    const KHolidays::HolidayRegion region(code);
    KHolidays::Holiday::List official = region.rawHolidays(from, to, QStringLiteral("public"));
    // O KHolidays dá o 20 de novembro do Brasil como comemorativo, mas a Lei 14.759/2023 o fez
    // feriado nacional a partir de 2024. E dá como oficial o 9 de julho (Revolução
    // Constitucionalista), que é feriado só de São Paulo: fica como data comemorativa.
    if (country.compare(QLatin1String("BR"), Qt::CaseInsensitive) == 0) {
        official.erase(std::remove_if(official.begin(), official.end(),
                                      [](const KHolidays::Holiday &holiday) {
                                          return holiday.name().contains(
                                              QStringLiteral("Revolução Constitucionalista"));
                                      }),
                       official.end());
        for (const KHolidays::Holiday &holiday : region.rawHolidays(from, to, QStringLiteral("commemorative"))) {
            const QDate day = holiday.observedStartDate();
            if (day.month() == 11 && day.day() == 20 && day.year() >= 2024
                && holiday.name().contains(QStringLiteral("Consciência Negra")))
                official << holiday;
        }
    }
    CalendarEntries entries;
    for (const KHolidays::Holiday &holiday : official) {
        CalendarEntry entry;
        entry.title = holiday.name();
        entry.allDay = true;
        entry.holiday = true;
        entry.start = QDateTime(holiday.observedStartDate(), QTime(0, 0));
        entry.end = QDateTime(holiday.observedEndDate().addDays(1), QTime(0, 0));
        entries << entry;
    }
    std::sort(entries.begin(), entries.end(),
              [](const CalendarEntry &a, const CalendarEntry &b) { return a.start < b.start; });
    return entries;
}
