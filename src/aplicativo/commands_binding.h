// Liga os comandos do usuário de uma ilha ao que fica guardado e ao sistema: a lista fica no arquivo
// das listas (mod: o valor "commands" da conta, 52866: um só para todas as ilhas, fora dos perfis),
// abrir vai pelo ProcessLauncher (a porta da issue 108: nos testes, uma que só anota), o ícone sai
// do que o comando abre (CommandIcons), e as teclas dos comandos vão à fonte de atalhos globais, só
// pela ilha principal e só quando alguma ilha tem a opção ligada (mod: UpdateShortcutKeys, 104590,
// com AnyIslandLook; a tecla de um comando roda onde o mouse estiver, 118698). Usado pelo
// aplicativo e pelos testes.
#pragma once

#include "aplicativo/shortcut_binding.h"
#include "armazenamento/settings_store.h"
#include "fontes/command_icons.h"
#include "fontes/process_launcher.h"
#include "fontes/shortcut_source.h"
#include "modelo/command_keys.h"
#include "modelo/island_model.h"

#include <QCoreApplication>
#include <QHash>
#include <QMetaObject>
#include <QObject>
#include <QPointer>

#include <functional>
#include <memory>

// Quem quer as teclas dos comandos: cada ilha (com as opções dela, que podem ser as de um perfil)
// diz se tem a opção ligada, e a principal as registra (mod: AnyIslandLook, 104590). Uma só para todas.
struct CommandKeysHub {
    QList<QPointer<SettingsStore>> stores;
    QPointer<SettingsStore> main; // as da ilha principal: de onde vêm as teclas da ilha
    QPointer<QObject> context;    // onde reconferir depois que uma ilha some (a fonte de atalhos da principal)
    std::function<void()> apply;  // o registro, posto pela ilha principal

    bool wanted() const
    {
        for (const auto &store : stores)
            if (store && store->value(QStringLiteral("islandCommands")).toInt() != 0)
                return true;
        return false;
    }
    void changed() const
    {
        if (apply)
            apply();
    }
};

inline void bindCommands(SettingsStore &lists, SettingsStore &options, GlobalShortcutSource &shortcuts, IslandModel &model,
                         ProcessLauncher &launcher, bool main, CommandKeysHub &hub)
{
    CommandsModel *commands = model.commands();
    commands->setLauncher(&launcher);
    commands->setIconResolver([](const QString &target, bool terminal) { return CommandIcons::of(target, terminal); });
    const QString key = QStringLiteral("commands");
    commands->setText(lists.value(key).toString());
    QObject::connect(&lists, &SettingsStore::valueChanged, commands, [commands, key](const QString &changed, const QVariant &value) {
        if (changed == key)
            commands->setText(value.toString());
    });
    QObject::connect(commands, &CommandsModel::edited, &lists, [&lists, commands, key] { lists.setValue(key, commands->text()); });

    // Esta ilha entre as que pedem as teclas; a principal vem primeiro e é de onde saem as da ilha.
    hub.stores << &options;
    if (main) {
        hub.main = &options;
        hub.context = &shortcuts;
    }
    // Uma ilha que some (a de um perfil que sai): quem registra reconfere, depois que o ponteiro zera.
    QObject::connect(commands, &QObject::destroyed, [&hub] {
        if (hub.context)
            QMetaObject::invokeMethod(hub.context, [&hub] { hub.changed(); }, Qt::QueuedConnection);
    });

    // A checagem inversa (mod: SetIslandShortcut, 104678): uma tecla da ilha que um comando já usa é
    // recusada, e a anterior volta (antes de quem registra, para ele nunca ver a recusada). As que o
    // arquivo das opções já trouxe colidindo ficam, e a ilha pega antes (mais abaixo).
    if (main) {
        auto accepted = std::make_shared<QHash<QString, QVariant>>();
        for (const QString &name : {QStringLiteral("islandMinimizeShortcut"), QStringLiteral("islandShortcut1")})
            accepted->insert(name, options.value(name));
        QObject::connect(&options, &SettingsStore::valueChanged, commands,
                         [&options, &model, commands, accepted](const QString &changed, const QVariant &value) {
            if (!accepted->contains(changed))
                return;
            const int combo = value.toInt();
            if (!commands->usesShortcut(combo)) {
                accepted->insert(changed, value);
                return;
            }
            options.setValue(changed, accepted->value(changed));
            model.notifications()->notice(
                QStringLiteral("keyboard"), QString(),
                CommandKeys::text(combo) + u' ' + QCoreApplication::translate("bindings", "já usado por um dos seus comandos"),
                QString());
        });
    }

    // As teclas da ilha, para as de um comando não colidirem com elas (mod: CommandShortcutClashOf, 52808).
    SettingsStore &island = hub.main ? *hub.main : options;
    auto islandKeys = [&island, commands] {
        auto option = [&island](const char *name) { return island.value(QLatin1String(name)).toInt(); };
        CommandsModel::IslandKeys keys;
        keys.metaN = option("islandWinN") != 0;
        keys.metaA = option("islandWinA") != 0;
        keys.minimize = option("islandMinimizeKey") != 0 ? option("islandMinimizeShortcut") : 0;
        keys.clickThrough = option("islandClickThroughKey") != 0 ? option("islandShortcut1") : 0;
        commands->setIslandKeys(keys);
    };
    QObject::connect(&island, &SettingsStore::valueChanged, commands, islandKeys);
    islandKeys();
    // (Depois das teclas da ilha: o registro as lê do modelo da principal.)
    QObject::connect(&options, &SettingsStore::valueChanged, commands, [&hub] { hub.changed(); });
    commands->setTakenBy([&shortcuts](int combo) { return shortcuts.takenBy(storedShortcut(combo)); });
    if (!main)
        return;

    // Cada comando com teclas num lugar (os 16 primeiros); só com a opção ligada em alguma ilha. As
    // da ilha vêm antes (mod: o gancho olha as dela primeiro, 104513): o comando com a mesma fica
    // sem. As de outro programa ficam com ele (freeShortcut). A lista só é refeita quando mudam.
    struct Registered {
        QList<int> combos;
        bool first = true; // a partida: o aviso já dado não se repete (freeShortcut)
    };
    auto registered = std::make_shared<Registered>();
    hub.apply = [&hub, &options, &shortcuts, &model, commands, registered]() {
        const bool starting = std::exchange(registered->first, false);
        const QList<int> wanted = hub.wanted() ? commands->shortcuts() : QList<int>();
        QList<int> combos;
        for (const int combo : wanted)
            combos << (commands->islandHolds(combo) ? 0 : combo);
        if (combos == registered->combos)
            return;
        registered->combos = combos;
        QList<QKeySequence> keys;
        for (const int combo : combos)
            keys << (combo ? freeShortcut(options, shortcuts, model, storedShortcut(combo), starting) : QKeySequence());
        shortcuts.setCommandShortcuts(keys);
    };
    QObject::connect(commands, &CommandsModel::shortcutsChanged, &shortcuts, [&hub] { hub.changed(); });
    // (A principal some: o registro usa o modelo dela, então para.)
    QObject::connect(commands, &QObject::destroyed, [&hub] { hub.apply = nullptr; });
    hub.changed();
    QObject::connect(&shortcuts, &GlobalShortcutSource::commandTriggered, commands, [commands, registered](int slot) {
        if (slot >= 0 && slot < registered->combos.size() && registered->combos[slot])
            commands->runShortcut(registered->combos[slot]);
    });
}
