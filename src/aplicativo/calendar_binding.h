// Liga o calendário ao armazenamento, às agendas .ics e aos feriados: os eventos do usuário
// e as agendas são guardados nos valores "events" e "agendas"; as agendas são lidas ao
// iniciar e a cada vez que o calendário abre; os feriados vêm do país dado.
// Usado pelo aplicativo e pelos testes.
#pragma once

#include "agendas/agendas.h"
#include "agendas/holidays.h"
#include "armazenamento/settings_store.h"
#include "modelo/island_model.h"

#include <QCoreApplication>
#include <QUrl>
#include <functional>
#include <memory>

inline QVariantList agendaRows(const Agendas &agendas)
{
    QVariantList rows;
    for (const Agendas::Row &row : agendas.rows())
        rows << QVariantMap{{QStringLiteral("name"), row.name},
                            {QStringLiteral("color"), row.color},
                            {QStringLiteral("status"), int(row.status)},
                            {QStringLiteral("count"), row.count}};
    return rows;
}

// `now`: o relógio da ilha. `country`: as duas letras do território do sistema.
inline void bindCalendar(SettingsStore &store, Agendas &agendas, IslandModel &model,
                         std::function<QDateTime()> now, const QString &country, const QString &language)
{
    CalendarModel *calendar = model.calendar();
    auto text = [&store](const char *key) { return store.value(QLatin1String(key)).toString(); };
    auto number = [&store](const char *key) { return store.value(QLatin1String(key)).toInt(); };
    // O ano dos feriados lidos; 0 sem feriados.
    auto holidayYear = std::make_shared<int>(0);
    auto loadHolidays = [&store, calendar, holidayYear, now, country, language] {
        const int year = store.value(QStringLiteral("calendarHolidays")).toInt() != 0 ? now().date().year() : 0;
        if (year == *holidayYear)
            return;
        *holidayYear = year;
        calendar->setHolidays(year ? holidays(country, language, QDate(year - 1, 1, 1), QDate(year + 1, 12, 31))
                                   : CalendarEntries());
    };
    auto apply = [&agendas, calendar, text, number, loadHolidays, now] {
        calendar->setEventsText(text("events"));
        calendar->setShowEvents(number("islandCalendarEvents") != 0);
        calendar->setBigDay(number("islandCalendarBigDay") != 0);
        calendar->setHidePastAfter(number("calendarHidePastAfter"));
        calendar->setTodayColor(number("calendarToday"), QColor(QRgb(number("calendarTodayColor"))));
        const QList<Agendas::Agenda> list = Agendas::parse(text("agendas"));
        if (list != agendas.agendas()) {
            agendas.setAgendas(list);
            agendas.refresh(now());
        }
        loadHolidays();
    };
    QObject::connect(&store, &SettingsStore::valueChanged, calendar, apply);
    QObject::connect(calendar, &CalendarModel::monthChanged, calendar, loadHolidays); // outro ano
    QObject::connect(calendar, &CalendarModel::eventsEdited, &store, [&store, calendar] {
        store.setValue(QStringLiteral("events"), calendar->eventsText());
    });
    QObject::connect(calendar, &CalendarModel::optionRequested, &store, &SettingsStore::setValue);

    auto showAgendas = [&agendas, calendar] {
        calendar->setAgendaRows(agendaRows(agendas));
        calendar->setAgendaEntries(agendas.entries());
    };
    QObject::connect(&agendas, &Agendas::changed, calendar, showAgendas);
    QObject::connect(&model, &IslandModel::panelChanged, &agendas, [&model, &agendas, now] {
        if (model.openPanel() == QLatin1String("calendar"))
            agendas.refresh(now());
    });
    QObject::connect(calendar, &CalendarModel::agendaAdded, &store, [&store, &agendas, calendar](QString source) {
        // Um arquivo arrastado do gerenciador de arquivos chega como file://.
        if (source.startsWith(QLatin1String("file://")))
            source = QUrl(source).toLocalFile();
        QList<Agendas::Agenda> list = agendas.agendas();
        const char *errors[] = {"", QT_TRANSLATE_NOOP("CalendarModel", "Só links https ou caminhos de arquivos"),
                                QT_TRANSLATE_NOOP("CalendarModel", "Já adicionada"),
                                QT_TRANSLATE_NOOP("CalendarModel", "Agendas demais")};
        const Agendas::AddError error = source.isEmpty() ? Agendas::NotHttps : Agendas::addError(source, list);
        calendar->setAgendaError(error == Agendas::NoError ? QString()
                                                           : QCoreApplication::translate("CalendarModel", errors[error]));
        if (error != Agendas::NoError)
            return;
        list << Agendas::Agenda{source, Agendas::nextColor(list)};
        store.setValue(QStringLiteral("agendas"), Agendas::format(list));
    });
    QObject::connect(calendar, &CalendarModel::agendaRemoved, &store, [&store, &agendas](int index) {
        QList<Agendas::Agenda> list = agendas.agendas();
        if (index >= 0 && index < list.size()) {
            list.removeAt(index);
            store.setValue(QStringLiteral("agendas"), Agendas::format(list));
        }
    });
    QObject::connect(calendar, &CalendarModel::agendaRecolored, &store,
                     [&store, &agendas](int index, const QColor &color) {
                         QList<Agendas::Agenda> list = agendas.agendas();
                         if (index >= 0 && index < list.size() && color.isValid()) {
                             list[index].color = color;
                             store.setValue(QStringLiteral("agendas"), Agendas::format(list));
                         }
                     });
    apply();
    showAgendas();
}
