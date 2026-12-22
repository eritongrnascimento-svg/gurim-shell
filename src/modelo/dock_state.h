// Uma janela de aplicativo como a dock a vê (decisão 0008): também as minimizadas e as de outras
// áreas de trabalho. `appId` é o nome do .desktop que o app declara (sem ".desktop"; vazio se não
// declara) e `windowClass`, a classe da janela.
#pragma once

#include <QString>

struct AppWindow {
    QString id; // o do KWin, como em WindowInfo
    QString appId;
    QString windowClass;
    QString title;
    bool minimized = false;
    bool attention = false; // a janela pede atenção
    bool onCurrentDesktop = true;
    bool operator==(const AppWindow &) const = default;
};
