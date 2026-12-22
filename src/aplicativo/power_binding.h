// Liga o botão de energia de uma ilha ao sistema (session_power.h), um só para todas as ilhas: o que o
// sistema permite vai ao modelo (o esmaecido), o menu aberto pergunta de novo (mod: OnOpen, 49314) e
// a ação pedida, depois da confirmação e do menu fechado, vai ao sistema. Usado pelo aplicativo e
// pelos testes; só os testes com serviços simulados chegam a pedir algo.
#pragma once

#include "catalogo/options_catalog.h"
#include "fontes/session_power.h"
#include "modelo/island_model.h"

#include <QCoreApplication>

static_assert(int(SessionPower::Count) == int(PowerModel::Count) && int(SessionPower::SignOut) == int(PowerModel::SignOut),
              "as ações do modelo e da fonte têm a mesma ordem");

inline void bindPower(SessionPower &source, IslandModel &model)
{
    PowerModel *power = model.power();
    auto allowed = [&source, power] {
        for (int action = 0; action < PowerModel::Count; ++action)
            power->setAllowed(action, source.allowed(SessionPower::Action(action)));
    };
    allowed();
    QObject::connect(&source, &SessionPower::allowedChanged, power, allowed);
    QObject::connect(power, &PowerModel::refreshRequested, &source, &SessionPower::refresh);
    QObject::connect(power, &PowerModel::runRequested, &source,
                     [&source](int action) { source.run(SessionPower::Action(action)); });
}

// O que o sistema não faz esmaece a opção da ação com o motivo (decisão 0002), e sem nenhuma ação o botão
// também: o login1 diz que não (Can*) ou não está, e o Plasma não oferece o bloqueio ou o encerramento.
inline void bindPowerOptions(SessionPower &source, OptionsCatalog &catalog)
{
    struct Entry {
        SessionPower::Action action;
        const char *id;
        const char *reason;
    };
    static const Entry entries[] = {
        {SessionPower::Sleep, "pref:PowerSleep", QT_TRANSLATE_NOOP("bindings", "O sistema não deixa suspender")},
        {SessionPower::Hibernate, "pref:PowerHibernate", QT_TRANSLATE_NOOP("bindings", "O sistema não deixa hibernar (sem swap ou sem resume=)")},
        {SessionPower::Restart, "pref:PowerRestart", QT_TRANSLATE_NOOP("bindings", "O sistema não deixa reiniciar")},
        {SessionPower::ShutDown, "pref:PowerShutDown", QT_TRANSLATE_NOOP("bindings", "O sistema não deixa desligar")},
        {SessionPower::Lock, "pref:PowerLock", QT_TRANSLATE_NOOP("bindings", "O Plasma não oferece o bloqueio de tela (org.freedesktop.ScreenSaver)")},
        {SessionPower::SignOut, "pref:PowerSignOut", QT_TRANSLATE_NOOP("bindings", "O Plasma não oferece o encerramento da sessão (org.kde.Shutdown)")},
    };
    auto apply = [&source, &catalog] {
        bool any = false;
        for (const Entry &entry : entries) {
            const bool allowed = source.allowed(entry.action);
            any = any || allowed;
            catalog.setSourceMissing({QString::fromLatin1(entry.id)},
                                     allowed ? QString() : QCoreApplication::translate("bindings", entry.reason));
        }
        catalog.setSourceMissing({QStringLiteral("pref:Power")},
                                 any ? QString() : QCoreApplication::translate("bindings", "O sistema não oferece nenhuma ação de energia"));
    };
    QObject::connect(&source, &SessionPower::allowedChanged, &catalog, apply);
    apply();
}
