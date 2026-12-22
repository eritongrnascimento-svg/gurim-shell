// O texto do relógio da pílula e a hora como a ilha a escreve em todo lugar
// (mod: Island::UpdateClock, linha 103611, e FormatClockTime, linha 37261).
#pragma once

#include <QDateTime>
#include <QLocale>
#include <QString>

// As opções do relógio, com o valor padrão do mod.
struct ClockOptions {
    bool time = true;        // islandClock: desligada, só a data
    int format = 0;          // islandClockFormat: 0 o da região, 1 24 horas, 2 12 horas
    bool seconds = false;    // clockSeconds
    bool weekday = true;     // clockWeekday
    bool date = true;        // clockDate: dia e mês
    bool year = false;       // clockYear
    int dateOrder = 0;       // islandDateOrder: 0 o da região, 1 D M A, 2 M D A, 3 A M D
    bool monthNumber = false; // islandMonthNumber
};

// "20:01", "20:01:50", "8:01 PM".
QString clockTimeText(const QTime &time, bool seconds, int format, const QLocale &locale);

// "sáb 3 out 2026  20:01:50". Sem data válida, só a hora.
QString clockText(const QDate &date, const QTime &time, const ClockOptions &options,
                  const QLocale &locale);
