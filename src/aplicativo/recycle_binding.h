// Liga a lixeira de uma ilha à fonte do sistema (trash_source.h), uma só para todas as ilhas (mod:
// a contagem é da ilha principal e vai a todas, OnRecycleCounted, 102073): a contagem vai a todos
// os modelos; o que cada um pede (contar, esvaziar) vai à fonte; e a fonte só vigia enquanto
// alguma ilha mostra a lixeira (UpdateRecycleWatch, 101975). Abrir fica com quem usa (main.cpp):
// os testes não abrem nada. Usado pelo aplicativo e pelos testes.
#pragma once

#include "armazenamento/settings_store.h"
#include "fontes/trash_source.h"
#include "modelo/island_model.h"

inline void bindRecycleBin(TrashSource &source, IslandModel &model)
{
    RecycleBinModel *bin = model.recycleBin();
    QObject::connect(&source, &TrashSource::counted, bin, &RecycleBinModel::setContents);
    QObject::connect(&source, &TrashSource::emptied, bin, &RecycleBinModel::emptyFinished);
    QObject::connect(bin, &RecycleBinModel::countRequested, &source, &TrashSource::recount);
    QObject::connect(bin, &RecycleBinModel::emptyRequested, &source, &TrashSource::emptyAll);
}

// A fonte vigia enquanto a opção da ilha principal está ligada, ou a lixeira da dock está à mostra.
inline void bindRecycleWatch(SettingsStore &store, TrashSource &source)
{
    auto apply = [&store, &source] {
        const auto on = [&store](const char *key) { return store.value(QLatin1String(key)).toInt() != 0; };
        if (on("islandRecycleBin") || (on("dockOn") && on("dockTrash")))
            source.start();
        else
            source.stop();
    };
    apply();
    QObject::connect(&store, &SettingsStore::valueChanged, &source, [apply](const QString &key) {
        if (key == QLatin1String("islandRecycleBin") || key == QLatin1String("dockOn") || key == QLatin1String("dockTrash"))
            apply();
    });
}
