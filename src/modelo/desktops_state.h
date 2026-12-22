// As áreas de trabalho virtuais como o KWin as informa, em valores simples: o que o modelo mostra.
// No mod é um VirtualDesktops (65561: a atual, o ID dela e o nome de cada uma, "" para a que não
// tem nome próprio); aqui o ID é o do KWin e cada área leva o seu, que é o que o KWin pede para
// trocar, renomear e fechar.
#pragma once

#include <QList>
#include <QMetaType>
#include <QString>

struct DesktopInfo {
    QString id;
    // "" para a área sem nome próprio (mod: names, 65567).
    QString name;
    bool operator==(const DesktopInfo &) const = default;
};

struct DesktopsState {
    // O KWin está no barramento e respondeu (sem ele, nenhuma área: o mod daria uma só, 65649,
    // mas aqui não há o que trocar, e a opção esmaece, decisão 0002).
    bool available = false;
    QString currentId;
    QList<DesktopInfo> desktops;
    // A posição da atual na lista, ou -1 (mod: current, 65562).
    int current() const
    {
        for (int i = 0; i < desktops.size(); ++i)
            if (desktops[i].id == currentId)
                return i;
        return -1;
    }
    bool operator==(const DesktopsState &) const = default;
};
Q_DECLARE_METATYPE(DesktopsState)
