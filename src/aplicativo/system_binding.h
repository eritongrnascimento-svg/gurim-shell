// Liga as fontes do sistema da Central de controle (luz noturna, "Não incomodar", brilho,
// energia) e o lançador dos atalhos ao modelo: o estado vai ao modelo ao iniciar e a cada
// mudança; os pedidos da Central vão às fontes. Só um gesto do usuário gera pedido.
// Usado pelo aplicativo e pelos testes.
#pragma once

#include "catalogo/options_catalog.h"
#include "fontes/system_sources.h"
#include "modelo/island_model.h"

#include <QCoreApplication>

inline void bindNightLightSource(SwitchSource &source, IslandModel &model)
{
    ControlCenterModel *center = model.controlCenter();
    auto apply = [&source, center] { center->setNightLight(source.state()); };
    QObject::connect(&source, &SwitchSource::changed, center, apply);
    apply();
    QObject::connect(center, &ControlCenterModel::nightLightRequested, &source, &SwitchSource::setOn);
}

inline void bindDoNotDisturbSource(SwitchSource &source, IslandModel &model)
{
    ControlCenterModel *center = model.controlCenter();
    auto apply = [&source, center] { center->setDoNotDisturb(source.state()); };
    QObject::connect(&source, &SwitchSource::changed, center, apply);
    apply();
    QObject::connect(center, &ControlCenterModel::doNotDisturbRequested, &source, &SwitchSource::setOn);
}

inline void bindBrightnessSource(BrightnessSource &source, IslandModel &model)
{
    ControlCenterModel *center = model.controlCenter();
    auto apply = [&source, center] { center->setBrightness(source.state()); };
    QObject::connect(&source, &BrightnessSource::changed, center, apply);
    apply();
    QObject::connect(center, &ControlCenterModel::brightnessRequested, &source, &BrightnessSource::setBrightness);
}

inline void bindPowerSource(PowerSource &source, IslandModel &model)
{
    ControlCenterModel *center = model.controlCenter();
    auto apply = [&source, center] { center->setPower(source.state()); };
    QObject::connect(&source, &PowerSource::changed, center, apply);
    apply();
    QObject::connect(center, &ControlCenterModel::profileRequested, &source, &PowerSource::setProfile);
}

// Os atalhos que o sistema tem são vistos uma vez, ao ligar.
inline void bindLauncher(ActionLauncher &launcher, IslandModel &model)
{
    ControlCenterModel *center = model.controlCenter();
    QStringList launchable;
    for (const QString &key : ControlCenterModel::buttonKeys())
        if (launcher.canLaunch(key) && (key != QLatin1String("darkMode") || launcher.canLaunch(QStringLiteral("lightMode"))))
            launchable << key;
    // Gurim OS: o botão da conta no menu de apps e o clique direito dele.
    for (const char *key : {"account", "accountLock", "accountLook", "accountNotices"})
        if (launcher.canLaunch(QLatin1String(key)))
            launchable << QLatin1String(key);
    center->setLaunchable(launchable);
    QObject::connect(center, &ControlCenterModel::launchRequested, &launcher, &ActionLauncher::launch);
}

// Sem o brilho, a opção do ícone do brilho na pílula fica esmaecida com o motivo (decisão
// 0002). "Não incomodar" e a luz noturna não têm opção: só o bloco na Central esmaece.
// Os botões da Central sem um controle que funcione (o hotspot, um atalho que o sistema não
// tem) também: não vão à pílula, e a opção de cada um esmaece.
inline void bindControlOptions(IslandModel &model, OptionsCatalog &catalog)
{
    ControlCenterModel *center = model.controlCenter();
    auto apply = [center, &catalog] {
        catalog.setSourceMissing({QStringLiteral("pref:Brightness")},
                                 center->brightnessAvailable() ? QString()
                                     : center->brightnessResponds() ? QCoreApplication::translate("bindings", "Nenhuma tela permite ajustar o brilho")
                                                                    : QCoreApplication::translate("bindings", "O Plasma não informa o brilho"));
        for (const QString &key : ControlCenterModel::pillActionKeys()) {
            const int reason = center->reasonOf(key);
            // "Sem equivalente" já vem do catálogo.
            catalog.setSourceMissing({key == QLatin1String("winXMenu") ? QStringLiteral("pref:ActionStartMenuKeys")
                                                                      : QStringLiteral("pref:Action") + key.at(0).toUpper() + key.mid(1)},
                                     reason == ControlCenterModel::NotYet ? QCoreApplication::translate("bindings", "Ainda não disponível")
                                         : reason == ControlCenterModel::NotInstalled ? QCoreApplication::translate("bindings", "Não instalado")
                                                                                      : QString());
        }
        // O botão de claro e escuro é o atalho do modo escuro da Central.
        catalog.setSourceMissing({QStringLiteral("pref:ThemeButton")},
                                 center->reasonOf(QStringLiteral("darkMode")) == ControlCenterModel::NotInstalled
                                     ? QCoreApplication::translate("bindings", "Não instalado")
                                     : QString());
    };
    QObject::connect(center, &ControlCenterModel::changed, &catalog, apply);
    apply();
}
