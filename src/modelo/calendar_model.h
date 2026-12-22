// O que o painel do calendário mostra: a hora grande, a data por extenso, o mês à mostra,
// o dia escolhido com os seus eventos, os próximos eventos e feriados, e o lembrete dos
// eventos do usuário (mod: CalendarPanel, linha 37336). Faz parte do modelo da ilha: não
// desenha, não lê arquivos nem a rede; as agendas e os feriados chegam prontos.
#pragma once

#include "calendar_entry.h"

#include <QColor>
#include <QDate>
#include <QLocale>
#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

class CalendarModel : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString timeText READ timeText NOTIFY timeChanged)
    Q_PROPERTY(QString dateText READ dateText NOTIFY monthChanged)
    // "Outubro de 2026", as iniciais dos dias da semana e seis semanas de dias, cada um com
    // `day`, `inMonth`, `today`, `selected`, `hasEvents`, `holiday` e `color` (a da primeira
    // agenda com evento no dia, ou inválida).
    Q_PROPERTY(QString title READ title NOTIFY monthChanged)
    Q_PROPERTY(QStringList weekdays READ weekdays NOTIFY monthChanged)
    Q_PROPERTY(QVariantList days READ days NOTIFY monthChanged)
    // O mês à mostra contado em meses (ano * 12 + mês - 1): a troca desliza para o lado do sinal.
    Q_PROPERTY(int monthIndex READ monthIndex NOTIFY monthChanged)

    // O dia escolhido (hoje, ao abrir): "Eventos, 3 de outubro" e as linhas, cada uma com
    // `kind` (holiday, agenda, user ou more), `title`, `time`, `color`, `id`, `minute`,
    // `remind` e `fired`. Os passados escondidos contam em hiddenCount.
    Q_PROPERTY(QString dayTitle READ dayTitle NOTIFY eventsChanged)
    Q_PROPERTY(QVariantList dayEvents READ dayEvents NOTIFY eventsChanged)
    Q_PROPERTY(int hiddenCount READ hiddenCount NOTIFY eventsChanged)
    // O cartão: o dia escolhido por extenso, a semana e o primeiro feriado do dia.
    Q_PROPERTY(QString selectedWeekday READ selectedWeekday NOTIFY eventsChanged)
    Q_PROPERTY(QString selectedMonth READ selectedMonth NOTIFY eventsChanged)
    Q_PROPERTY(int selectedDay READ selectedDay NOTIFY eventsChanged)
    Q_PROPERTY(int selectedWeek READ selectedWeek NOTIFY eventsChanged)
    Q_PROPERTY(QString selectedHoliday READ selectedHoliday NOTIFY eventsChanged)
    // Os próximos eventos das agendas e os próximos feriados: `date`, `text`, `color`, `day`.
    Q_PROPERTY(QVariantList upcoming READ upcoming NOTIFY eventsChanged)
    Q_PROPERTY(QVariantList upcomingHolidays READ upcomingHolidays NOTIFY eventsChanged)
    Q_PROPERTY(int eventCount READ eventCount NOTIFY eventsChanged)
    Q_PROPERTY(int pastEventCount READ pastEventCount NOTIFY eventsChanged)
    Q_PROPERTY(int maxEvents READ maxEvents CONSTANT)

    // As agendas .ics: `name`, `color`, `status` (0 lendo, 1 não é .ics, 2 não foi possível
    // ler, 3 lida), `count`. O erro da última agenda adicionada, ou vazio.
    Q_PROPERTY(QVariantList agendaRows READ agendaRows NOTIFY agendasChanged)
    Q_PROPERTY(QString agendaError READ agendaError NOTIFY agendasChanged)

    // O lembrete à espera de ser fechado: `title`, `text` (a hora, "· Perdido") e `missed`.
    Q_PROPERTY(QVariantMap reminder READ reminder NOTIFY reminderChanged)

    // Opções: islandCalendarEvents, islandCalendarBigDay, calendarHidePastAfter, calendarToday.
    Q_PROPERTY(bool showEvents READ showEvents NOTIFY optionsChanged)
    Q_PROPERTY(bool bigDay READ bigDay NOTIFY optionsChanged)
    Q_PROPERTY(int hidePastAfter READ hidePastAfter NOTIFY optionsChanged)
    Q_PROPERTY(int todayChoice READ todayChoice NOTIFY optionsChanged)
    Q_PROPERTY(QColor todayColor READ todayColor NOTIFY optionsChanged)
    Q_PROPERTY(QColor todayInk READ todayInk NOTIFY optionsChanged)
    Q_PROPERTY(QColor customTodayColor READ customTodayColor NOTIFY optionsChanged)
public:
    using QObject::QObject;

    QString timeText() const { return m_timeText; }
    QString dateText() const;
    QString title() const;
    int monthIndex() const { return m_month.year() * 12 + m_month.month() - 1; }
    QStringList weekdays() const;
    QVariantList days() const;

    Q_INVOKABLE void previousMonth() { showMonth(m_month.addMonths(-1)); }
    Q_INVOKABLE void nextMonth() { showMonth(m_month.addMonths(1)); }
    // Volta ao mês de hoje, com hoje escolhido.
    Q_INVOKABLE void showToday() { showDate(m_today); }
    void showDate(const QDate &day);
    // O dia de uma linha dos próximos ("2026-10-05").
    Q_INVOKABLE void goToDay(const QString &isoDate) { showDate(QDate::fromString(isoDate, Qt::ISODate)); }
    // Um dia da grade (0 a 41) passa a ser o escolhido.
    Q_INVOKABLE void selectDay(int index);

    // Chamado pelo modelo da ilha a cada mudança da hora, do formato ou do idioma.
    void update(const QDateTime &now, const QString &timeText, int clockFormat, const QLocale &locale);

    QString dayTitle() const;
    QVariantList dayEvents() const;
    int hiddenCount() const;
    Q_INVOKABLE void showHidden();
    QString selectedWeekday() const;
    QString selectedMonth() const;
    int selectedDay() const { return m_selected.day(); }
    int selectedWeek() const { return m_selected.weekNumber(); }
    QString selectedHoliday() const;
    QVariantList upcoming() const;
    QVariantList upcomingHolidays() const;
    // O próximo evento com hora, do usuário ou de uma agenda, a no máximo `limit` minutos de
    // agora (contados em minutos inteiros, mod: NextTimedEvent 60442): falso sem nenhum.
    bool nextTimedEvent(int limit, QString *title, int *minutes, QDate *day) const;

    // Os eventos do usuário, no dia escolhido; `minute` é o minuto do dia, -1 o dia todo.
    // Devolve o id do evento novo, ou vazio com o calendário cheio.
    Q_INVOKABLE QString addEvent(const QString &title, int minute, bool remind);
    Q_INVOKABLE void updateEvent(const QString &id, const QString &title, int minute, bool remind);
    Q_INVOKABLE void removeEvent(const QString &id);
    Q_INVOKABLE void deletePastEvents();
    int eventCount() const { return int(m_events.size()); }
    int pastEventCount() const;
    static int maxEvents() { return 200; } // mod: kMaxEvents

    // O valor "events" do mod: uma linha por evento, id, ano, mês, dia, minuto, lembrete,
    // já tocou e título, separados por tabulação.
    QString eventsText() const;
    void setEventsText(const QString &text);

    void setAgendaEntries(const CalendarEntries &entries);
    void setHolidays(const CalendarEntries &entries);

    QVariantList agendaRows() const { return m_agendaRows; }
    QString agendaError() const { return m_agendaError; }
    void setAgendaRows(const QVariantList &rows);
    void setAgendaError(const QString &error);
    // Pedidos do painel; quem lê e guarda as agendas é a ligação com elas.
    Q_INVOKABLE void addAgenda(const QString &source) { emit agendaAdded(source.trimmed()); }
    Q_INVOKABLE void removeAgenda(int index) { emit agendaRemoved(index); }
    Q_INVOKABLE void recolorAgenda(int index, const QColor &color) { emit agendaRecolored(index, color); }

    QVariantMap reminder() const;
    QDate reminderDate() const;
    void dismissReminder();

    bool showEvents() const { return m_showEvents; }
    bool bigDay() const { return m_bigDay; }
    int hidePastAfter() const { return m_hidePastAfter; }
    int todayChoice() const { return m_todayChoice; }
    QColor todayColor() const;
    QColor todayInk() const;
    QColor customTodayColor() const { return m_customToday; }
    void setShowEvents(bool on);
    void setBigDay(bool on);
    // 0 nunca, 1 um dia, 2 sete dias, 3 trinta dias.
    void setHidePastAfter(int choice);
    // 0 vermelho, 1 a cor de destaque, 2 a escolhida.
    void setTodayColor(int choice, const QColor &custom);
    void setAccent(const QColor &accent);

    // Pedidos às opções, feitos pelo painel; quem guarda é a ligação com o armazenamento.
    Q_INVOKABLE void chooseHidePastAfter(int choice) { emit optionRequested(QStringLiteral("calendarHidePastAfter"), choice); }
    Q_INVOKABLE void chooseTodayColor(int choice) { emit optionRequested(QStringLiteral("calendarToday"), choice); }
    Q_INVOKABLE void chooseCustomTodayColor(const QColor &color)
    {
        emit optionRequested(QStringLiteral("calendarTodayColor"), int(color.rgb() & 0xFFFFFF));
        emit optionRequested(QStringLiteral("calendarToday"), 2);
    }

signals:
    void timeChanged();
    void monthChanged();
    void eventsChanged();
    void reminderChanged();
    void optionsChanged();
    // Um evento do usuário mudou: guardar eventsText.
    void eventsEdited();
    void optionRequested(const QString &key, const QVariant &value);
    void agendasChanged();
    void agendaAdded(const QString &source);
    void agendaRemoved(int index);
    void agendaRecolored(int index, const QColor &color);

private:
    struct UserEvent {
        qint64 id = 0;
        QDate date;
        int minute = -1;
        QString title;
        bool remind = true;
        bool fired = false;
    };
    struct Reminder {
        QString title;
        QDate date;
        int minute;
        bool missed;
    };
    void showMonth(const QDate &day);
    void edited();
    void checkReminders();
    QDateTime dueTime(const UserEvent &event) const;
    QString timeOf(int minute) const;
    QString shortDate(const QDate &date) const;
    bool hiddenAsPast(const QDateTime &end) const;
    CalendarEntries entriesOn(const QDate &day) const;

    QDate m_today;
    QDateTime m_now;
    QDate m_month; // o primeiro dia do mês à mostra
    QDate m_selected;
    QString m_timeText;
    int m_clockFormat = 0;
    QLocale m_locale;
    QList<UserEvent> m_events;
    CalendarEntries m_agendas;
    CalendarEntries m_holidays;
    QList<Reminder> m_reminders;
    QVariantList m_agendaRows;
    QString m_agendaError;
    bool m_showHidden = false;
    bool m_showEvents = true;
    bool m_bigDay = false;
    int m_hidePastAfter = 0;
    int m_todayChoice = 0;
    QColor m_customToday{0xFF453A};
    QColor m_accent{0x0A84FF};
};
