// Substituto da fonte de atalhos globais: guarda as teclas pedidas e "aperta" o atalho. Como o
// KGlobalAccel do Plasma 6.8, aceita teclas que `taken` diz serem de outro: quem as recusa é a
// ilha.
#pragma once

#include "fontes/shortcut_source.h"

#include <QHash>

class FakeShortcuts : public GlobalShortcutSource {
public:
    void setMinimizeShortcut(const QKeySequence &keys) override
    {
        minimizeKeys = keys;
        ++registrations;
    }
    void setClickThroughShortcut(const QKeySequence &keys) override { clickThroughKeys = keys; }
    void setPanelShortcut(bool control, const QKeySequence &keys) override
    {
        (control ? controlKeys : notificationsKeys) = keys;
    }
    void setCommandShortcuts(const QList<QKeySequence> &keys) override { commandKeys = keys; }
    void pressCommand(int slot) { emit commandTriggered(slot); }
    QString takenBy(const QKeySequence &keys) const override { return taken.value(keys.toString()); }
    void readPlasmaShortcuts() override { emit plasmaShortcutsRead(plasmaShortcuts, !plasmaShortcutsMissing); }
    void press() { emit minimizeTriggered(); }
    void pressClickThrough() { emit clickThroughTriggered(); }
    void pressPanel(bool control) { emit panelTriggered(control); }

    QKeySequence minimizeKeys;
    QKeySequence clickThroughKeys;
    QKeySequence notificationsKeys;
    QKeySequence controlKeys;
    QList<QKeySequence> commandKeys;
    QHash<QString, QString> taken; // as teclas (toString) e quem as tem
    int registrations = 0;
    QList<QStringList> plasmaShortcuts; // [teclas, o que faz]
    bool plasmaShortcutsMissing = false;
};
