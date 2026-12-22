// Liga as listas de uma ilha ao arquivo das listas (listsFile, um só para todas as ilhas): o
// texto guardado vai ao modelo, também quando muda por fora (outra ilha), e o que muda no
// modelo volta ao arquivo. Usado pelo aplicativo e pelos testes.
#pragma once

#include "armazenamento/settings_store.h"
#include "modelo/island_model.h"

inline void bindLists(SettingsStore &lists, IslandModel &model)
{
    NotesModel *notes = model.notes();
    notes->setText(lists.value(QStringLiteral("notes")).toString());
    QObject::connect(&lists, &SettingsStore::valueChanged, notes, [notes](const QString &key, const QVariant &value) {
        if (key == QLatin1String("notes"))
            notes->setText(value.toString());
    });
    QObject::connect(notes, &NotesModel::edited, &lists,
                     [&lists, notes] { lists.setValue(QStringLiteral("notes"), notes->text()); });

    TasksModel *tasks = model.tasks();
    tasks->setText(lists.value(QStringLiteral("tasks")).toString());
    QObject::connect(&lists, &SettingsStore::valueChanged, tasks, [tasks](const QString &key, const QVariant &value) {
        if (key == QLatin1String("tasks"))
            tasks->setText(value.toString());
    });
    QObject::connect(tasks, &TasksModel::edited, &lists,
                     [&lists, tasks] { lists.setValue(QStringLiteral("tasks"), tasks->text()); });

    ShortcutsModel *shortcuts = model.shortcuts();
    shortcuts->setText(lists.value(QStringLiteral("shortcuts")).toString());
    QObject::connect(&lists, &SettingsStore::valueChanged, shortcuts, [shortcuts](const QString &key, const QVariant &value) {
        if (key == QLatin1String("shortcuts"))
            shortcuts->setText(value.toString());
    });
    QObject::connect(shortcuts, &ShortcutsModel::edited, &lists,
                     [&lists, shortcuts] { lists.setValue(QStringLiteral("shortcuts"), shortcuts->text()); });
}

// A prateleira de uma ilha ao arquivo dela (shelfFile, um só para todas as ilhas, como o mod
// mostra a mesma em cada uma: FollowShelf, 75781).
inline void bindShelf(SettingsStore &shelfStore, IslandModel &model)
{
    ShelfModel *shelf = model.shelf();
    shelf->setText(shelfStore.value(QStringLiteral("shelf")).toString());
    QObject::connect(&shelfStore, &SettingsStore::valueChanged, shelf, [shelf](const QString &key, const QVariant &value) {
        if (key == QLatin1String("shelf"))
            shelf->setText(value.toString());
    });
    QObject::connect(shelf, &ShelfModel::edited, &shelfStore,
                     [&shelfStore, shelf] { shelfStore.setValue(QStringLiteral("shelf"), shelf->text()); });
}
