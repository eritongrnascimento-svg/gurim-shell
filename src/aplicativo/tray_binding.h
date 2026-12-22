// Liga a fonte da bandeja ao modelo da ilha: o estado vai ao modelo ao iniciar e a cada
// mudança; os gestos do modelo (clique, roda, menu) vão à fonte.
// Só um gesto do usuário chama um aplicativo. Usado pelo aplicativo e pelos testes.
#pragma once

#include "fontes/tray_source.h"
#include "modelo/island_model.h"

inline void bindTraySource(TraySource &source, IslandModel &model)
{
    TrayModel *tray = model.tray();
    auto apply = [&source, tray] { tray->setState(source.state()); };
    QObject::connect(&source, &TraySource::changed, tray, apply);
    apply();
    QObject::connect(tray, &TrayModel::activateRequested, &source, &TraySource::activate);
    QObject::connect(tray, &TrayModel::scrollRequested, &source, &TraySource::scroll);
    QObject::connect(tray, &TrayModel::contextMenuRequested, &source, &TraySource::contextMenu);
    QObject::connect(tray, &TrayModel::menuRequested, &source, &TraySource::openMenu);
    QObject::connect(tray, &TrayModel::menuEntryRequested, &source, &TraySource::clickMenuEntry);
    QObject::connect(tray, &TrayModel::menuCloseRequested, &source, &TraySource::closeMenu);
}
