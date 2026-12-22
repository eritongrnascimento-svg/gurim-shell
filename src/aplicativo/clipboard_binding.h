// Liga o balão do que foi copiado ao Klipper: a fonte só ouve e lê enquanto a opção islandClipboard
// está ligada em alguma ilha (mod: UpdateClipboardWatch, 111660), e cada ilha mostra o balão (cada
// janela do mod tem o seu ouvinte, 111667). O texto vai direto à bolha, sem ser guardado. Sem o
// Klipper, a opção esmaece com o motivo (decisão 0002). Usado pelo aplicativo e pelos testes.
#pragma once

#include "armazenamento/settings_store.h"
#include "catalogo/options_catalog.h"
#include "fontes/klipper_clipboard.h"
#include "modelo/island_model.h"
#include "modelo/timer_model.h"

#include <QCoreApplication>

inline void bindClipboard(KlipperClipboard &source, SettingsStore &store, IslandModel &model)
{
    auto want = [&source, &store, &model] { source.setWanted(&model, store.value(QStringLiteral("islandClipboard")).toInt() != 0); };
    QObject::connect(&store, &SettingsStore::valueChanged, &model, [want](const QString &key) {
        if (key == QLatin1String("islandClipboard"))
            want();
    });
    want();
    QObject::connect(&source, &KlipperClipboard::copied, &model, [&store, &model](const QString &text) {
        model.showCopied(text, store.value(QStringLiteral("islandClipboard")).toInt() != 0,
                         store.value(QStringLiteral("notificationContent")).toInt() != 0, TimerModel::monotonicSeconds());
    });
}

// Sem o Klipper no barramento, a opção esmaece com o motivo (decisão 0002).
inline void bindClipboardOptions(KlipperClipboard &source, OptionsCatalog &catalog)
{
    auto apply = [&source, &catalog] {
        catalog.setSourceMissing({QStringLiteral("pref:Clipboard")},
                                 source.available() ? QString()
                                                    : QCoreApplication::translate("bindings", "O Klipper não está rodando; sem ele a ilha não vê o que foi copiado"));
    };
    QObject::connect(&source, &KlipperClipboard::availableChanged, &catalog, apply);
    apply();
}
