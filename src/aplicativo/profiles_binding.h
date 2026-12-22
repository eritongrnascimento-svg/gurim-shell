// Liga os perfis guardados ao modelo da ilha: o botão de perfis na pílula e o painel dele.
// Usado pelo aplicativo e pelos testes, para que os dois liguem o mesmo.
#pragma once

#include "armazenamento/profiles.h"
#include "modelo/island_model.h"

inline void bindProfiles(Profiles &profiles, IslandModel &model)
{
    auto show = [&profiles, &model] {
        model.setProfiles(profiles.names(), profiles.indexOf(profiles.active()), profiles.canAdd());
    };
    QObject::connect(&profiles, &Profiles::changed, &model, show);
    QObject::connect(&model, &IslandModel::profileChosen, &profiles, [&profiles](int index) {
        profiles.apply(profiles.list().value(index).toMap().value(QStringLiteral("id"), -1).toInt());
    });
    QObject::connect(&model, &IslandModel::profileAddRequested, &profiles, [&profiles] { profiles.add(); });
    show();
}
