// Liga os atalhos globais: as teclas guardadas vão para a fonte de atalhos; o de minimizar
// minimiza ou restaura as ilhas de todas as telas, o de deixar os cliques passarem liga e desliga isso, Meta+N
// abre as notificações dela e Meta+A a Central de controle. Usado pelo aplicativo e pelos
// testes.
#pragma once

#include "armazenamento/settings_store.h"
#include "fontes/shortcut_source.h"
#include "modelo/command_keys.h"
#include "modelo/island_model.h"

#include <utility>
#include <QCoreApplication>

#include <algorithm>
#include <functional>

// islandMinimizeShortcut, na codificação do mod (linha 41190): a tecla no byte de baixo
// (código de tecla virtual do Windows) e os modificadores no seguinte (1 Meta, 2 Ctrl,
// 4 Alt, 8 Shift). 330 é Meta+J.
// Qualquer tecla que o mod grava (a tabela é a dos comandos, modelo/command_keys.h); uma sem
// tecla do Qt vale "sem atalho".
inline QKeySequence storedShortcut(int stored)
{
    const int modifiers = stored >> 8;
    bool keypad = false;
    const int qtKey = CommandKeys::qtKeyOf(stored & 0xFF, &keypad);
    if (!qtKey)
        return {};
    Qt::KeyboardModifiers qtModifiers;
    qtModifiers.setFlag(Qt::MetaModifier, modifiers & 1);
    qtModifiers.setFlag(Qt::ControlModifier, modifiers & 2);
    qtModifiers.setFlag(Qt::AltModifier, modifiers & 4);
    qtModifiers.setFlag(Qt::ShiftModifier, modifiers & 8);
    qtModifiers.setFlag(Qt::KeypadModifier, keypad);
    return QKeySequence(QKeyCombination(qtModifiers, Qt::Key(qtKey)));
}

// islandShortcut1, o de deixar os cliques passarem: na mesma codificação, sem teclas (0) até
// gravarem algumas, e só com Meta, Ctrl ou Alt (mod: linha 120951).
inline QKeySequence storedClickThroughShortcut(int stored)
{
    return (stored & 0xFF) && (stored >> 8 & 7) && !(stored >> 12) ? storedShortcut(stored) : QKeySequence();
}

// As teclas, se ninguém mais as tem; as de outro programa ficam com ele (a ilha fica sem
// tecla) e um aviso diz de quem são. No mod, o gancho de teclado pega antes até as teclas de
// outro app (linhas 104709-104712); no Plasma não há como pegar antes, e o KGlobalAccel daria
// a mesma tecla aos dois.
// shortcut: o dono é conferido só quando a opção ou a tecla muda (e na partida); um programa
// que pegue a tecla depois não é notado. Reconferir se o KGlobalAccel avisar de mudanças.
// Na partida (`starting`), o aviso já dado dessa tecla com esse dono não se repete (fica guardado em
// `shortcutsTold`, no ilharc): o Meta+A do Plasma é das atividades, e o aviso voltava a cada sessão.
// Quando o usuário liga a opção ou troca a tecla, o aviso vem sempre.
inline QKeySequence freeShortcut(SettingsStore &store, GlobalShortcutSource &shortcuts, IslandModel &model,
                                 const QKeySequence &keys, bool starting)
{
    const QString owner = shortcuts.takenBy(keys);
    if (owner.isEmpty())
        return keys;
    const QString key = QStringLiteral("shortcutsTold");
    const QString entry = keys.toString() + QLatin1Char('=') + owner;
    QStringList told = store.storedText(key).split(QLatin1Char('|'), Qt::SkipEmptyParts);
    const bool known = told.contains(entry);
    if (!known)
        store.setStoredText(key, (told << entry).join(QLatin1Char('|')));
    if (starting && known)
        return {};
    model.notifications()->notice(
        QStringLiteral("keyboard"), QString(),
        QCoreApplication::translate("bindings", "%1 é de outro programa").arg(keys.toString(QKeySequence::NativeText)),
        QCoreApplication::translate("bindings", "Em uso por %1: troque em Configurações do Sistema → Atalhos").arg(owner));
    return {};
}

// O atalho de minimizar (mod: 118683): com alguma ilha aberta todas vão para a linha, e a Barra se
// esconde; senão todas voltam.
inline void minimizeAll(const QList<IslandModel *> &islands)
{
    const bool anyOpen = std::any_of(islands.begin(), islands.end(), [](const IslandModel *i) { return i->openToMinimize(); });
    for (IslandModel *island : islands)
        island->setMinimizedAll(anyOpen);
}

// `all`: as ilhas de todas as telas, a principal e as outras, na hora do atalho; sem ela, só `model`.
inline void bindShortcut(SettingsStore &store, GlobalShortcutSource &shortcuts, IslandModel &model,
                         std::function<QList<IslandModel *>()> all = {})
{
    auto apply = [&store, &shortcuts, &model, last = QKeySequence(), lastThrough = QKeySequence(), first = true]() mutable {
        const bool starting = std::exchange(first, false);
        auto option = [&store](const char *key) { return store.value(QLatin1String(key)).toInt(); };
        // islandMinimizeKey desligada (o padrão do mod): nenhum atalho registrado.
        const QKeySequence keys = option("islandMinimizeKey") != 0 ? storedShortcut(option("islandMinimizeShortcut"))
                                                                   : QKeySequence();
        if (keys != last) { // senão, outra opção mudou
            last = keys;
            shortcuts.setMinimizeShortcut(freeShortcut(store, shortcuts, model, keys, starting));
        }
        // O de deixar os cliques passarem só vale com a opção (mod: UpdateShortcutKeys, 104604).
        const QKeySequence through = option("islandClickThroughKey") != 0
            ? storedClickThroughShortcut(option("islandShortcut1"))
            : QKeySequence();
        if (through != lastThrough) {
            lastThrough = through;
            shortcuts.setClickThroughShortcut(freeShortcut(store, shortcuts, model, through, starting));
        }
    };
    QObject::connect(&store, &SettingsStore::valueChanged, &shortcuts, apply);
    apply();
    QObject::connect(&shortcuts, &GlobalShortcutSource::minimizeTriggered, &model, [&model, all] {
        minimizeAll(all ? all() : QList<IslandModel *>{&model});
    });

    // islandWinN e islandWinA (mod: 104600): Meta+N e Meta+A, cada um só com a sua opção; os
    // de outro programa ficam com ele (freeShortcut).
    for (const bool control : {false, true}) {
        const QLatin1String key = control ? QLatin1String("islandWinA") : QLatin1String("islandWinN");
        const QKeySequence keys(Qt::META | (control ? Qt::Key_A : Qt::Key_N));
        // Desligada na partida, nada a tirar: não fala com o KGlobalAccel.
        auto applyPanel = [&store, &shortcuts, &model, control, key, keys, last = 0, first = true]() mutable {
            const bool starting = std::exchange(first, false);
            const int on = store.value(key).toInt() != 0;
            if (on == last)
                return; // outra opção mudou
            last = on;
            shortcuts.setPanelShortcut(control, on ? freeShortcut(store, shortcuts, model, keys, starting) : QKeySequence());
        };
        QObject::connect(&store, &SettingsStore::valueChanged, &shortcuts, applyPanel);
        applyPanel();
    }
    QObject::connect(&shortcuts, &GlobalShortcutSource::panelTriggered, &model, &IslandModel::openFromShortcut);
    // Mod: linha 118676.
    QObject::connect(&shortcuts, &GlobalShortcutSource::clickThroughTriggered, &model,
                     &IslandModel::toggleClickThrough);
    // "Do Plasma" no painel dos atalhos: o KGlobalAccel no lugar do arquivo do mod (54447).
    QObject::connect(model.shortcuts(), &ShortcutsModel::importRequested, &shortcuts,
                     &GlobalShortcutSource::readPlasmaShortcuts);
    QObject::connect(&shortcuts, &GlobalShortcutSource::plasmaShortcutsRead, model.shortcuts(),
                     &ShortcutsModel::addFound);
}
