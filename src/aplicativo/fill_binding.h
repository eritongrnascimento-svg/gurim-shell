// Liga a pílula como barra de progresso (mod: UpdateFill, 113144) às fontes, que são uma só para todas
// as ilhas: o progresso dos trabalhos (downloads, cópias; fontes/job_progress.h) e a carga da bateria
// pela UPower, a mesma que a ilha já lê. A fonte dos trabalhos só olha enquanto alguma ilha tem
// "A pílula enche como uma barra de carregamento com downloads" ligada (mod: 102015-102026).
// Usado pelo aplicativo e pelos testes.
#pragma once

#include "catalogo/options_catalog.h"
#include "fontes/job_progress.h"
#include "fontes/system_sources.h"
#include "modelo/island_model.h"

#include <QCoreApplication>
#include <QObject>

// `uptime`: há quantos segundos o computador está ligado (-1: não se sabe). Logo depois de ligar, apps
// que se restauram dizem um progresso que não têm, e nenhum enche a pílula por 30 s (mod: 120201).
inline void bindFill(JobProgress &jobs, PowerSource &power, IslandModel &model, double uptime = -1)
{
    FillModel *fill = model.fill();
    // Mod: kBootUptimeMs (5819), 5 minutos.
    if (uptime >= 0 && uptime < 5 * 60)
        fill->suppressProgressFor(FillModel::kBootSeconds);
    QObject::connect(&jobs, &JobProgress::changed, fill, [&jobs, fill] { fill->setProgress(jobs.reading()); });
    auto charge = [&power, fill] {
        const PowerState state = power.state();
        fill->setCharge(state.battery, state.percent, state.chargingNow);
    };
    QObject::connect(&power, &PowerSource::changed, fill, charge);
    charge();
    // O que se observa é o que alguma ilha quer: uma só olhada para todas.
    auto wanted = [&jobs, fill] { jobs.setWanted(fill, fill->downloadWanted()); };
    QObject::connect(fill, &FillModel::changed, &jobs, wanted);
    wanted();
    fill->setProgress(jobs.reading());
}

// Os trabalhos do KDE que o barramento não deixou observar (só as cópias e o que o KIO faz; os
// navegadores vêm pelo ícone): a cor das cópias fica esmaecida com o motivo (decisão 0002).
inline void bindFillOptions(JobProgress &jobs, PowerSource &power, OptionsCatalog &catalog)
{
    // O anel da bateria fica esmaecido num computador sem bateria (mod: 43849, BatteryPercentNow() < 0).
    auto battery = [&power, &catalog] { catalog.setFact(QStringLiteral("noBattery"), !power.state().battery); };
    QObject::connect(&power, &PowerSource::changed, &catalog, battery);
    battery();
    auto apply = [&jobs, &catalog] {
        catalog.setSourceMissing({QStringLiteral("choice:FillCopyColor")},
                                 jobs.jobsAvailable() ? QString() : jobs.jobsReason());
    };
    QObject::connect(&jobs, &JobProgress::availabilityChanged, &catalog, apply);
    apply();
}
