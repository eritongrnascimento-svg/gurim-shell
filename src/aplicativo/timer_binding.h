// Liga o timer da ilha principal às configurações e aos avisos: as durações e os alarmes vêm
// de `store` (as configurações da ilha principal, como o mod: um valor da conta, fora dos
// perfis) e voltam a ele quando a pessoa muda; um backup restaurado os lê de novo (mod 60747).
// O fim de um timer e um alarme viram avisos da ilha principal, com o som e os botões. Usado
// pelo aplicativo e pelos testes.
#pragma once

#include "armazenamento/settings_store.h"
#include "modelo/island_model.h"

inline void bindTimer(SettingsStore &store, IslandModel &model)
{
    TimerModel *timer = model.timer();
    auto loadLengths = [&store, timer] {
        timer->setLengths(store.value(QStringLiteral("timerLength")).toInt(),
                          store.value(QStringLiteral("pomodoroFocus")).toInt(),
                          store.value(QStringLiteral("pomodoroBreak")).toInt());
    };
    loadLengths();
    timer->setAlarmsText(store.value(QStringLiteral("alarms")).toString());
    // Só o que mudou: os alarmes guardados não levam junto as durações ainda por guardar.
    QObject::connect(&store, &SettingsStore::valueChanged, timer, [loadLengths, timer](const QString &key, const QVariant &value) {
        if (key == QLatin1String("timerLength") || key == QLatin1String("pomodoroFocus")
            || key == QLatin1String("pomodoroBreak"))
            loadLengths();
        else if (key == QLatin1String("alarms"))
            timer->setAlarmsText(value.toString());
    });
    // As três de uma vez: uma por uma, a primeira gravada leria as outras de volta do arquivo.
    QObject::connect(timer, &TimerModel::lengthsEdited, &store, [&store, timer] {
        store.setValues({{QStringLiteral("timerLength"), timer->timerLength()},
                         {QStringLiteral("pomodoroFocus"), timer->focusLength()},
                         {QStringLiteral("pomodoroBreak"), timer->breakLength()}});
    });
    QObject::connect(timer, &TimerModel::alarmsEdited, &store,
                     [&store, timer] { store.setValue(QStringLiteral("alarms"), timer->alarmsText()); });
    QObject::connect(timer, &TimerModel::rang, model.notifications(), &NotificationsModel::alarm);
    QObject::connect(model.notifications(), &NotificationsModel::noticeActionRequested, timer,
                     &TimerModel::noticeAction);
}
