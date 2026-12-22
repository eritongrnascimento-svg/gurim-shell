// Liga o lançador de apps de uma ilha ao que fica guardado e às fontes do sistema: os favoritos
// ficam em `store`, as configurações da ilha principal, para todas as ilhas (mod: valor da conta,
// não do perfil, launcherFavorites, 68604), a lista vem dos .desktop (DesktopApps), e abrir um app
// ou mostrar o programa dele entram como `start` e `showFile`: o aplicativo passa os de verdade,
// os testes uns que só anotam o pedido. Usado pelo aplicativo e pelos testes.
#pragma once

#include "armazenamento/settings_store.h"
#include "fontes/desktop_apps.h"
#include "modelo/island_model.h"

#include <QObject>

#include <functional>

inline void bindAppLauncher(DesktopApps &source, SettingsStore &store, IslandModel &model,
                         std::function<bool(const LauncherApp &)> start, std::function<bool(const LauncherApp &)> showFile)
{
    LauncherModel *launcher = model.launcher();
    const QString key = QStringLiteral("launcherFavorites");
    launcher->setFavoritesText(store.value(key).toString());
    QObject::connect(&store, &SettingsStore::valueChanged, launcher, [launcher, &store, key](const QString &changed) {
        if (changed == key)
            launcher->setFavoritesText(store.value(key).toString());
    });
    QObject::connect(launcher, &LauncherModel::favoritesChosen, &store, [&store, key](const QString &text) { store.setValue(key, text); });
    // Quem pede lê; todas as ilhas recebem a mesma lista (as que não querem, ignoram).
    QObject::connect(launcher, &LauncherModel::readRequested, &source, &DesktopApps::readAsync);
    QObject::connect(&source, &DesktopApps::listed, launcher, &LauncherModel::setApps);
    launcher->setStarter(std::move(start));
    launcher->setFileShower(std::move(showFile));
}
