// O timer, o cronômetro e o Pomodoro (islandTimer) e os alarmes (mod: TimerClock e TimerState,
// 60558-60725; Alarm, 60727-60910; CheckAlarms e CheckTimer, 114100-114285). Um só para todas
// as ilhas, como no mod (g_timer e g_alarms). O tempo vem de setNow, o relógio da ilha (falso nos
// testes): cada um conta de quando começou, e fica certo também sem o painel aberto. Os alarmes
// seguem a hora local (mod: GetLocalTime, 114136); o timer, o cronômetro e o Pomodoro, um relógio
// monotônico (mod: NowSeconds, 3514), que um salto da hora do sistema não leva junto.
#pragma once

#include <QDateTime>
#include <QList>
#include <QLocale>
#include <QObject>
#include <QVariantList>

class TimerModel : public QObject {
    Q_OBJECT
    // Um mapa por modo (Timer, Stopwatch, Pomodoro): running, active, text, name, share (o que
    // falta da volta, para o anel) e o contado agora (counted, em s), de onde o painel conta os
    // centésimos do cronômetro.
    Q_PROPERTY(QVariantList modes READ modes NOTIFY changed)
    // Os da pílula (mod: PillTimers, 60708), cada um na sua vaga: {mode, name, text}.
    Q_PROPERTY(QVariantList pill READ pill NOTIFY changed)
    // O painel como as Live Activities do mod (ShowActivity, 60942): os que correm, o que acaba
    // primeiro antes e o cronômetro por último ({mode, name, text, running, share}), e o próximo
    // alarme ligado dentro de um dia ({index, title, text, on}; vazio sem ele).
    Q_PROPERTY(bool activity READ activity NOTIFY changed)
    Q_PROPERTY(QVariantList activityModes READ activityModes NOTIFY changed)
    Q_PROPERTY(QVariantMap nextAlarm READ nextAlarm NOTIFY changed)
    Q_PROPERTY(bool onBreak READ onBreak NOTIFY changed)
    Q_PROPERTY(int rounds READ rounds NOTIFY changed)
    Q_PROPERTY(int timerLength READ timerLength NOTIFY changed)
    Q_PROPERTY(int focusLength READ focusLength NOTIFY changed)
    Q_PROPERTY(int breakLength READ breakLength NOTIFY changed)
    // Um mapa por alarme: minute, on, sound, days, name, time (a hora como o relógio mostra),
    // marker (AM ou PM) e when ("Acordar · Dias úteis · sem som").
    Q_PROPERTY(QVariantList alarms READ alarms NOTIFY changed)
    // O que a pílula mostra (mod: PillTimers, 60708): o modo, -1 nenhum.
    Q_PROPERTY(int pillMode READ pillMode NOTIFY changed)
    Q_PROPERTY(QString pillName READ pillName NOTIFY changed)
    Q_PROPERTY(QString pillText READ pillText NOTIFY changed)
    Q_PROPERTY(double pillShare READ pillShare NOTIFY changed)
    Q_PROPERTY(int tab READ tab WRITE setTab NOTIFY tabChanged)
    Q_PROPERTY(bool twelveHours READ twelveHours NOTIFY changed)
    // Os dias da semana, do primeiro da semana do idioma: o número (0 domingo) e a inicial.
    Q_PROPERTY(QVariantList weekdays READ weekdays NOTIFY changed)

public:
    enum Mode { Timer = 0, Stopwatch = 1, Pomodoro = 2 };
    enum Tab { TimerTab = 0, StopwatchTab = 1, PomodoroTab = 2, AlarmsTab = 3 };
    // Mod: kAlarmEveryDay, kAlarmWeekdays, kAlarmWeekends, kMaxAlarms e kMaxAlarmName (60733-60744).
    static constexpr int kEveryDay = 0x7F;
    static constexpr int kWeekdays = 0x3E;
    static constexpr int kWeekends = 0x41;
    static constexpr int kMaxAlarms = 8;
    static constexpr int kMaxAlarmName = 32;
    static constexpr int kLongest = 24 * 3600 - 1; // kTimerLongest (60606)

    // Os dias: bit 0 domingo a bit 6 sábado; nenhum, uma vez só.
    struct Alarm {
        int minute = 7 * 60;
        bool on = true;
        bool sound = true;
        int days = kEveryDay;
        QString name;
    };

    explicit TimerModel(QObject *parent = nullptr);

    // `monotonic`, em segundos, conta o timer; sem ele (os testes), a própria hora.
    void setNow(const QDateTime &now, double monotonic);
    void setNow(const QDateTime &now) { setNow(now, now.toMSecsSinceEpoch() / 1000.0); }
    // O relógio monotônico do sistema que conta também a suspensão (CLOCK_BOOTTIME), como o
    // timer do mod, que acaba durante uma suspensão longa (114250). O mesmo depois do execv.
    static double monotonicSeconds();
    // O que corre (os três relógios, o Pomodoro e o último minuto dos alarmes), para a ilha
    // continuar depois de começar de novo (o idioma mudou; mod: "kept while the island
    // restarts", 60560 e 114100).
    QString stateText() const;
    void restoreState(const QString &text);
    // Como o relógio mostra as horas (24 ou 12) e o idioma dos dias.
    void setClockFormat(int format, const QLocale &locale);

    // O que fica guardado: timerLength, pomodoroFocus e pomodoroBreak (em segundos) e alarms
    // (mod: LoadTimerLengths e Alarms, 60608 e 60751: "minuto,ligado,som,dias,nome" por linha).
    void setLengths(int timer, int focus, int pause);
    void setAlarmsText(const QString &text);
    QString alarmsText() const;

    int timerLength() const { return m_seconds; }
    int focusLength() const { return m_focusSeconds; }
    int breakLength() const { return m_breakSeconds; }
    bool onBreak() const { return m_onBreak; }
    int rounds() const { return m_rounds; }

    bool running(int mode) const { return clock(mode).running; }
    bool active(int mode) const { return clock(mode).running || clock(mode).counted > 0; }
    bool anyActive() const { return active(Timer) || active(Stopwatch) || active(Pomodoro); }
    // Quanto dura o timer ou a parte do Pomodoro (0 no cronômetro), e quanto falta (-1 nele).
    int length(int mode) const;
    double left(int mode) const;
    double counted(int mode) const;
    QString text(int mode) const;
    QString modeName(int mode) const;
    QList<int> pillTimers() const;
    int pillMode() const;
    QString pillName() const;
    QString pillText() const;
    double pillShare() const;
    double share(int mode) const;

    const QList<Alarm> &alarmList() const { return m_alarms; }
    // Os minutos até o alarme tocar de novo, pelos dias dele (de 1: o minuto de agora já tocou).
    static int minutesUntil(const Alarm &alarm, const QDateTime &now);
    // "4:59" ou "1:02:03" (mod: DurationText, 60669).
    static QString durationText(double seconds);

    QVariantList modes() const;
    QVariantList pill() const;
    bool activity() const { return m_activity && anyActive(); }
    QVariantList activityModes() const;
    QVariantMap nextAlarm() const;
    QVariantList alarms() const;
    QVariantList weekdays() const;
    bool twelveHours() const;
    int tab() const { return m_tab; }
    void setTab(int tab);

    // O botão da direita (Iniciar, Pausar, Continuar) e o da esquerda (Cancelar, Zerar).
    Q_INVOKABLE void primary(int mode);
    Q_INVOKABLE void secondary(int mode);
    // O clique no tempo da pílula: as Live Activities, atrás delas a aba do modo (mod:
    // ShowActivity, 60947); no ícone ou no tempo até o próximo, a aba (ShowTab, 60936; -1 fica).
    Q_INVOKABLE void showActivity(int mode);
    Q_INVOKABLE void showTab(int tab);
    // "Mostrar tudo" (mod: kShowAll, 61164).
    Q_INVOKABLE void showAll();
    // Os atalhos do timer: 1, 5, 10 e 25 min, guardados na hora (mod: kPresets, 61260).
    Q_INVOKABLE void setPreset(int minutes);
    // O timer (0), o foco (1) ou a pausa (2), em segundos: um segundo ao menos. Vale na hora e
    // fica para guardar (mod: StepWheel, 61518: não uma escrita por passo de roda).
    Q_INVOKABLE void setLength(int which, int seconds);
    // Guarda as durações mudadas (mod: SaveWheelsTurned, 61539): ao soltar a roda arrastada, ao
    // digitar, ao fechar o painel e ao sair.
    Q_INVOKABLE void saveLengths();
    // Um botão do aviso do fim: "timer-repeat" ou "pomodoro-stop" (mod: OnOwnNoticeAction, 114289).
    void noticeAction(const QString &key);
    // Um alarme salvo: o novo (index -1) ou o editado, que fica ligado ou não (mod: 61231).
    Q_INVOKABLE void saveAlarm(int index, int minute, bool sound, int days, const QString &name);
    Q_INVOKABLE void toggleAlarm(int index);
    Q_INVOKABLE void toggleAlarmSound(int index);
    Q_INVOKABLE void removeAlarm(int index);
    // "Todos os dias", "Uma vez", "Dias úteis", "Fins de semana" ou os dias (mod: AlarmDaysText).
    Q_INVOKABLE QString daysText(int days) const;
    // A hora de um alarme como o relógio mostra (sem o AM e o PM) e o marcador.
    Q_INVOKABLE QString alarmTime(int minute) const;
    Q_INVOKABLE QString alarmMarker(int minute) const;

signals:
    void changed();
    void tabChanged();
    // Mudados pela pessoa: guardar.
    void lengthsEdited();
    void alarmsEdited();
    // O fim de um timer, a troca do Pomodoro ou um alarme: um aviso que fica até ser fechado,
    // com o som (vazio, nenhum; `looping`, de novo até o Parar); `quietable`: o "Não incomodar"
    // com islandDndSilent o cala. `actions`: os botões, {text, key}.
    void rang(const QString &glyph, const QString &color, const QString &title, const QString &text,
              const QString &sound, bool quietable, const QVariantList &actions, bool looping);

private:
    struct Clock {
        bool running = false;
        double startedAt = 0;
        double counted = 0;
    };
    const Clock &clock(int mode) const { return m_clocks[qBound(0, mode, 2)]; }
    Clock &clock(int mode) { return m_clocks[qBound(0, mode, 2)]; }
    void start(int mode);
    void reset(int mode);
    void checkAlarms(const QDateTime &now);
    void checkEnds();
    void edited();
    QString shownKey() const;

    Clock m_clocks[3];
    int m_seconds = 5 * 60;
    int m_focusSeconds = 25 * 60;
    int m_breakSeconds = 5 * 60;
    bool m_onBreak = false;
    int m_rounds = 0;
    QList<Alarm> m_alarms;
    qint64 m_alarmsMinute = -1; // o último minuto olhado; -1 antes da primeira olhada
    double m_now = 0;           // em segundos
    QDateTime m_date;
    QString m_shown;
    int m_tab = TimerTab;
    bool m_activity = false;
    bool m_lengthsDirty = false;
    int m_format = 0;
    QLocale m_locale;
};
