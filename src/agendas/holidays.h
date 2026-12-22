// Os feriados do país, do KHolidays e sem internet, no lugar do serviço online do mod
// (HolidayRequest, linha 35172). Só os feriados oficiais, como os do mod, mais os nacionais
// que o KHolidays ainda não marca como oficiais (Consciência Negra no Brasil) e sem os
// estaduais que ele marca como nacionais (Revolução Constitucionalista, de São Paulo).
#pragma once

#include "modelo/calendar_entry.h"

// `country`: o código de duas letras do território; `language`, como "pt_BR". Um país sem
// feriados no KHolidays não tem nenhum.
CalendarEntries holidays(const QString &country, const QString &language, const QDate &from,
                         const QDate &to);
