// Liga o vidro (decisão 0006) ao que o sistema diz: o efeito Desfoque do KWin carregado e o perfil
// de economia de energia (no mod, os efeitos de transparência do Windows e a economia de energia
// dele, g_transparencyEffects e g_energySaver, 29043 e 29227). Sem o efeito ou na economia, o vidro
// não aparece e a ilha fica com a cor escolhida (LiquidGlassOn, 29251). Usado pelo aplicativo e
// pelos testes.
#pragma once

#include "catalogo/options_catalog.h"
#include "fontes/blur_effect_source.h"
#include "fontes/system_sources.h"
#include "modelo/island_model.h"

#include <QObject>

inline bool energySaverOn(const PowerSource &power)
{
    return power.state().profile == QLatin1String("power-saver");
}

// A aparência da ilha de uma tela (cada tela tem o seu modelo).
inline void bindGlass(BlurEffectSource &effect, PowerSource &power, IslandModel &model)
{
    LookModel *look = model.look();
    auto apply = [&effect, &power, look] { look->setGlassEnvironment(effect.loaded(), energySaverOn(power)); };
    QObject::connect(&effect, &BlurEffectSource::changed, look, apply);
    QObject::connect(&power, &PowerSource::changed, look, apply);
    apply();
}

// As Configurações: o vidro esmaecido com o motivo, e o nome da linha dele (mod: 79231-79243).
inline void bindGlassOptions(BlurEffectSource &effect, PowerSource &power, OptionsCatalog &catalog)
{
    auto apply = [&effect, &power, &catalog] {
        catalog.setFact(QStringLiteral("blurOff"), !effect.loaded());
        catalog.setFact(QStringLiteral("energySaver"), energySaverOn(power));
    };
    QObject::connect(&effect, &BlurEffectSource::changed, &catalog, apply);
    QObject::connect(&power, &PowerSource::changed, &catalog, apply);
    apply();
}
