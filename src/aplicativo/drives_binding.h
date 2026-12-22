// Liga os pendrives de uma ilha à fonte do sistema (UDisks2): a lista vai ao modelo, "Abrir" e
// "Ejetar" voltam à fonte, e a fonte só lista enquanto uma ilha quer (mod: UsbDrivesWatched e
// UpdateDrivesWatch, 111617-111641). O que abre o pendrive no gerenciador de arquivos entra
// como `opener`: o aplicativo passa o do sistema, os testes um que só anota. O aviso de um que
// chegou é só da ilha principal, a que lista no mod (OnDeviceChange, 110930). Usado pelo
// aplicativo e pelos testes.
#pragma once

#include "armazenamento/settings_store.h"
#include "catalogo/options_catalog.h"
#include "fontes/udisks_drives.h"
#include "modelo/island_model.h"

#include <QCoreApplication>
#include <QPointer>
#include <QUrl>

#include <functional>

inline void bindDrives(UdisksDrives &source, SettingsStore &store, IslandModel &model, bool main, std::function<void(const QUrl &)> opener)
{
    DrivesModel *drives = model.drives();
    // A fonte lista enquanto uma ilha quer, pelo ícone ou pelo aviso (mod: UsbDrivesWatched, 111619).
    auto want = [&source, &store, &model] {
        source.setWanted(&model, store.value(QStringLiteral("islandUsbDrives")).toInt() != 0
                                     || store.value(QStringLiteral("islandUsbNotify")).toInt() != 0);
    };
    QObject::connect(&store, &SettingsStore::valueChanged, &model, [want](const QString &key) {
        if (key == QLatin1String("islandUsbDrives") || key == QLatin1String("islandUsbNotify"))
            want();
    });
    want();
    // A lista é a de uma só fonte; cada ilha a recebe.
    QObject::connect(&source, &UdisksDrives::changed, drives, [&source, drives] { drives->setDrives(source.drives()); });
    drives->setDrives(source.drives());
    if (main)
        QObject::connect(&source, &UdisksDrives::arrived, drives, &DrivesModel::arrived);
    QObject::connect(drives, &DrivesModel::openRequested, &source,
                     [&source, opener = std::move(opener)](const QString &key) {
                         source.open(key, [opener](const QString &path) {
                             if (!path.isEmpty())
                                 opener(QUrl::fromLocalFile(path));
                         });
                     });
    QObject::connect(drives, &DrivesModel::ejectRequested, &source, [&source, drives = QPointer(drives)](const QString &key) {
        source.eject(key, [drives, key](bool removable) {
            if (drives)
                drives->ejectDone(key, removable);
        });
    });
}

// Sem o UDisks2, as duas opções esmaecem com o motivo (decisão 0002).
inline void bindDrivesOptions(UdisksDrives &source, OptionsCatalog &catalog)
{
    auto apply = [&source, &catalog] {
        catalog.setSourceMissing({QStringLiteral("pref:UsbDrives"), QStringLiteral("pref:UsbNotify")},
                                 source.available() ? QString()
                                                    : QCoreApplication::translate("bindings", "O UDisks2 não está rodando"));
    };
    QObject::connect(&source, &UdisksDrives::availableChanged, &catalog, apply);
    apply();
}
