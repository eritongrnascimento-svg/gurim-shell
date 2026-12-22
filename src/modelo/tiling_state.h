// O mosaico do KWin como o script o relata, em valores simples: o que a pílula e o menu mostram.
// No mod é o estado do komorebi (KomorebiState, 64612); aqui, um monitor por vez com o que o mod
// guarda dele (KomorebiMonitor, 64591): as áreas de trabalho com ou sem janelas
// (KomorebiWorkspace, 64584), a mostrada e o layout dela.
#pragma once

#include <QList>
#include <QMetaType>
#include <QRect>
#include <QString>

// Uma área de trabalho como o monitor a vê (mod: KomorebiWorkspace): o nome ("" sem um) e se tem
// janelas neste monitor.
struct TilingDesktop {
    QString id;
    QString name;
    bool windows = false;
    bool operator==(const TilingDesktop &) const = default;
};

struct TilingMonitor {
    // O monitor: o nome do conector (QScreen::name) e o lugar dele (mod: size e name, 64595).
    QString screen;
    QRect geometry;
    // As áreas de trabalho, a mostrada (id) e o layout dos blocos dela: o nome do mod (Columns,
    // Rows, Grid, BSP, VerticalStack, HorizontalStack, UltrawideVerticalStack,
    // RightMainVerticalStack), "Custom" para outro, "" sem blocos (mod: tiling desligado).
    QList<TilingDesktop> desktops;
    QString current;
    QString layout;
    // Uma janela toma o monitor todo (mod: monocle_container, 64708).
    bool monocle = false;
    // O mosaico está ligado: há blocos (mod: tile, 64705).
    bool tiling() const { return !layout.isEmpty(); }
    // A posição da área mostrada, ou -1 (mod: workspace, 64602).
    int currentIndex() const
    {
        for (int i = 0; i < desktops.size(); ++i)
            if (desktops[i].id == current)
                return i;
        return -1;
    }
    bool operator==(const TilingMonitor &) const = default;
};
Q_DECLARE_METATYPE(TilingMonitor)
