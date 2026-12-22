// Liga as atualizações de uma ilha à fonte do sistema (PackageKit): uma fonte para todas as ilhas
// (mod: as atualizações são procuradas por uma ilha só, a principal, que avisa as outras:
// StartUpdatesJob, 102248, e UpdateUpdatesWatch, 101733). A fonte olha enquanto alguma ilha tem a
// opção ligada (`store`, a da ilha) e o que achou chega a todas; o que é da conta, não do perfil, fica
// em `account` (as configurações da ilha principal): "updatesIgnored" e "updatesCheckEvery"
// (mod: kBackupValues, 99016, e 121142). "Atualizar" pede os pacotes à fonte (PackageKit,
// UpdatePackages, só ao clique) e a linha segue a transação; se o PackageKit não responde, abre o
// Discover, que entra como `discover`: o aplicativo passa o de verdade, os testes um que só anota.
// Usado pelo aplicativo e pelos testes.
#pragma once

#include "armazenamento/settings_store.h"
#include "catalogo/options_catalog.h"
#include "fontes/package_updates.h"
#include "modelo/island_model.h"

#include <QCoreApplication>

#include <functional>

inline void bindUpdates(PackageUpdates &source, SettingsStore &store, SettingsStore &account, IslandModel &model,
                        std::function<void()> discover, std::function<void()> openStore = {})
{
    UpdatesModel *updates = model.updates();
    auto want = [&source, &store, &model] { source.setWanted(&model, store.value(QStringLiteral("islandUpdates")).toInt() != 0); };
    const QString ignoredKey = QStringLiteral("updatesIgnored");
    const QString everyKey = QStringLiteral("updatesCheckEvery");
    auto load = [&account, updates, &source, ignoredKey, everyKey](const QString &key) {
        if (key == ignoredKey)
            updates->setIgnoredText(account.value(ignoredKey).toString());
        else if (key == everyKey) {
            updates->setEvery(account.value(everyKey).toInt());
            source.setEvery(updates->every());
        }
    };
    QObject::connect(&store, &SettingsStore::valueChanged, &model, [want](const QString &key) {
        if (key == QLatin1String("islandUpdates"))
            want();
    });
    QObject::connect(&account, &SettingsStore::valueChanged, updates, load);
    want();
    load(ignoredKey);
    load(everyKey);
    updates->setChecking(source.checking());
    QObject::connect(&source, &PackageUpdates::checkingChanged, updates, [&source, updates] { updates->setChecking(source.checking()); });
    QObject::connect(&source, &PackageUpdates::checked, updates, &UpdatesModel::setChecked);
    QObject::connect(updates, &UpdatesModel::checkRequested, &source, &PackageUpdates::check);
    QObject::connect(updates, &UpdatesModel::updateRequested, &source, &PackageUpdates::updatePackages);
    QObject::connect(&source, &PackageUpdates::updateProgress, updates, &UpdatesModel::setUpdateProgress);
    QObject::connect(&source, &PackageUpdates::updateEnded, updates, &UpdatesModel::setUpdateEnded);
    QObject::connect(updates, &UpdatesModel::discoverRequested, updates, [discover = std::move(discover)] { discover(); });
    updates->setGurim(source.gurimUpdate(), bool(openStore));
    QObject::connect(updates, &UpdatesModel::storeRequested, updates, [store = std::move(openStore)] {
        if (store)
            store();
    });

    QObject::connect(updates, &UpdatesModel::ignoredChosen, &account, [&account, ignoredKey](const QString &text) { account.setValue(ignoredKey, text); });
    QObject::connect(updates, &UpdatesModel::everyChosen, &account, [&account, everyKey](int index) { account.setValue(everyKey, index); });
}

// Sem o PackageKit, a opção esmaece com o motivo (decisão 0002).
inline void bindUpdatesOptions(PackageUpdates &source, OptionsCatalog &catalog)
{
    auto apply = [&source, &catalog] {
        catalog.setSourceMissing({QStringLiteral("pref:Updates")},
                                 source.available() ? QString() : QCoreApplication::translate("bindings", "O PackageKit não está rodando"));
    };
    QObject::connect(&source, &PackageUpdates::availableChanged, &catalog, apply);
    apply();
}
