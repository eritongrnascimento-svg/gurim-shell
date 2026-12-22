// Lê um calendário iCalendar (.ics) com o KCalendarCore, no lugar do leitor próprio do mod
// (IcsEvent, linha 36491): cada ocorrência entre duas datas, já no fuso dado, e o nome da
// agenda (X-WR-CALNAME). Nada, se o texto não é um calendário.
#pragma once

#include "modelo/calendar_entry.h"

#include <QByteArray>
#include <QTimeZone>
#include <optional>

struct IcsAgenda {
    QString name;
    CalendarEntries entries;
};

std::optional<IcsAgenda> readIcs(const QByteArray &ics, const QDateTime &from, const QDateTime &to,
                                 const QTimeZone &zone);
