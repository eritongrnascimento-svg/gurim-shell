// Leva as cores do sistema e a do aplicativo em primeiro plano à aparência da ilha,
// ao iniciar e a cada mudança. Usado pelo aplicativo e pelos testes.
#pragma once

#include "fontes/system_colors_source.h"
#include "fontes/window_color_source.h"
#include "modelo/island_model.h"

inline void bindLookSources(SystemColorsSource &system, WindowColorSource &window, IslandModel &model)
{
    LookModel *look = model.look();
    ControlCenterModel *center = model.controlCenter();
    auto applySystem = [&system, look, center] {
        if (system.available()) {
            look->setSystemColors(system.accentColor(), system.darkMode());
            center->setDarkMode(system.darkMode()); // o quadrado do modo escuro
        }
    };
    QObject::connect(&system, &SystemColorsSource::changed, look, applySystem);
    applySystem();

    // A fonte pode ficar disponível depois (o script do KWin responde) e deixar de estar.
    auto applyWindow = [&window, look] {
        look->setWindowColorAvailable(window.available());
        look->setWindowColor(window.color());
    };
    QObject::connect(&window, &WindowColorSource::changed, look, applyWindow);
    applyWindow();
}
