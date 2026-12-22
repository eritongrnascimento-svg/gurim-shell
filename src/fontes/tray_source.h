// Fonte do sistema: a bandeja. Os ícones dos aplicativos e os gestos dirigidos a um deles
// (pelo `id` de TrayItem), com o ponto da tela onde o gesto aconteceu.
#pragma once

#include "modelo/tray_state.h"

#include <QObject>

class TraySource : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;

    virtual TrayState state() const = 0;

    // O clique, o botão do meio e a roda, como o painel do Plasma os envia.
    virtual void activate(const QString &item, int x, int y) = 0;
    virtual void secondaryActivate(const QString &item, int x, int y) = 0;
    virtual void scroll(const QString &item, int delta, Qt::Orientation orientation) = 0;
    // O aplicativo sem menu desenha o seu (ContextMenu).
    virtual void contextMenu(const QString &item, int x, int y) = 0;
    // O menu do aplicativo no estado: aberto, ou um submenu dele (`parent`) pedido ao
    // aplicativo, que pode preenchê-lo só agora. Fechado, sai do estado.
    virtual void openMenu(const QString &item, int parent) = 0;
    virtual void clickMenuEntry(const QString &item, int entry) = 0;
    virtual void closeMenu() = 0;

signals:
    void changed();
};
