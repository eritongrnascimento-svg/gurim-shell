// Liga as áreas de trabalho virtuais de uma ilha à fonte do sistema (o VirtualDesktopManager do
// KWin), que só lê enquanto uma ilha quer: a lista vai ao modelo, trocar, criar, fechar, renomear e a visão de tarefas voltam à
// fonte, e o aviso de uma área trocada é só da ilha principal, a que vigia no mod
// (NoteDesktopSwitch, 114632: `!m_main` sai). A lista é uma só; cada ilha a recebe (mod: o
// WM_APP_DESKTOPS entrega a todas, 119012). Usado pelo aplicativo e pelos testes.
#pragma once

#include "armazenamento/settings_store.h"
#include "catalogo/options_catalog.h"
#include "fontes/kwin_desktops.h"
#include "modelo/island_model.h"

#include <QCoreApplication>

inline void bindDesktops(KwinDesktops &source, SettingsStore &store, IslandModel &model, bool main)
{
    DesktopsModel *desktops = model.desktops();
    // A fonte lê enquanto uma ilha quer, pelos pontos ou pelo aviso (mod: UpdateDesktopsWatch, 110948).
    auto want = [&source, &store, &model] {
        auto on = [&store](const char *key) { return store.value(QString::fromLatin1(key)).toInt() != 0; };
        source.setWanted(&model, on("islandDesktops") || (on("islandStatusNotices") && on("islandNoticeDesktop")));
    };
    QObject::connect(&store, &SettingsStore::valueChanged, &model, [want](const QString &key) {
        if (key == QLatin1String("islandDesktops") || key == QLatin1String("islandStatusNotices")
            || key == QLatin1String("islandNoticeDesktop"))
            want();
    });
    want();
    StatusNotices *notices = model.statusNotices();
    auto apply = [&source, desktops, notices, main] {
        const DesktopsState state = source.state();
        desktops->setState(state);
        if (main)
            notices->setDesktops(state);
    };
    QObject::connect(&source, &KwinDesktops::changed, desktops, apply);
    apply();
    QObject::connect(desktops, &DesktopsModel::switchRequested, &source, &KwinDesktops::switchTo);
    QObject::connect(desktops, &DesktopsModel::createRequested, &source, &KwinDesktops::create);
    QObject::connect(desktops, &DesktopsModel::removeRequested, &source, &KwinDesktops::remove);
    QObject::connect(desktops, &DesktopsModel::renameRequested, &source, &KwinDesktops::rename);
    QObject::connect(desktops, &DesktopsModel::overviewRequested, &source, &KwinDesktops::showOverview);
}

// A bolinha de uma área de trabalho na pílula leva a ela (mod: 118613), pela mesma fonte do painel
// das áreas; a ilha dá o pedido, a fonte troca.
inline void bindTilingDesktops(KwinDesktops &source, IslandModel &model)
{
    QObject::connect(model.tiling(), &TilingModel::desktopRequested, &source, &KwinDesktops::switchTo);
}

// Sem o KWin, as duas opções esmaecem com o motivo (decisão 0002).
inline void bindDesktopsOptions(KwinDesktops &source, OptionsCatalog &catalog)
{
    auto apply = [&source, &catalog] {
        catalog.setSourceMissing({QStringLiteral("pref:Desktops"), QStringLiteral("pref:NoticeDesktop")},
                                 source.available() ? QString()
                                                    : QCoreApplication::translate("bindings", "O KWin não respondeu sobre as áreas de trabalho"));
    };
    QObject::connect(&source, &KwinDesktops::availableChanged, &catalog, apply);
    apply();
}
