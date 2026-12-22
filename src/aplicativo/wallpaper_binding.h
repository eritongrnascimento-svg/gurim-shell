// Liga os papéis de parede de uma ilha ao que fica guardado: a pasta escolhida fica em `store`,
// as configurações da ilha principal, para todas as ilhas (mod: o valor "wallpaperFolder" da
// conta, não do perfil, 72978 e 99018). Usado pelo aplicativo e pelos testes.
#pragma once

#include "armazenamento/settings_store.h"
#include "modelo/island_model.h"

inline void bindWallpapers(SettingsStore &store, IslandModel &model)
{
    WallpapersModel *wallpapers = model.wallpapers();
    const QString key = QStringLiteral("wallpaperFolder");
    wallpapers->setFolder(store.value(key).toString());
    QObject::connect(&store, &SettingsStore::valueChanged, wallpapers, [wallpapers, key](const QString &changed, const QVariant &value) {
        if (changed == key)
            wallpapers->setFolder(value.toString());
    });
    QObject::connect(wallpapers, &WallpapersModel::folderChosen, &store,
                     [&store, key](const QString &folder) { store.setValue(key, folder); });
}
