// Um evento como o calendário o mostra: uma ocorrência, já na hora local. Vem dos eventos
// do usuário, de uma agenda .ics ou dos feriados (mod: CalendarEvent e AgendaEvent).
#pragma once

#include <QColor>
#include <QDateTime>
#include <QList>
#include <QString>

struct CalendarEntry {
    // O evento do usuário que a ocorrência repete; vazio nas agendas e nos feriados.
    QString id;
    QString title;
    QDateTime start;
    QDateTime end;
    bool allDay = false;
    // O lembrete (o sino) toca no início, ou às 9h no dia inteiro; `fired` depois de tocar.
    // Só os eventos do usuário têm.
    bool remind = false;
    bool fired = false;
    // A cor da agenda; inválida nos eventos do usuário, que usam a cor de destaque.
    QColor color;
    // O nome da agenda, ou vazio para os eventos do usuário.
    QString agenda;
    bool holiday = false;

    bool readOnly() const { return id.isEmpty(); }
    bool operator==(const CalendarEntry &) const = default;
};

using CalendarEntries = QList<CalendarEntry>;
