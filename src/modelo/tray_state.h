// O estado da bandeja como a fonte o dá: os itens dos aplicativos, na ordem em que chegaram,
// e o menu aberto de um deles.
#pragma once

#include <QImage>
#include <QList>
#include <QString>

struct TrayItem {
    // StatusNotifierItem: Passive fica fora da pílula; NeedsAttention usa o ícone de atenção.
    enum Status { Passive, Active, NeedsAttention };
    QString id;    // "serviço/caminho", como o watcher anuncia: o alvo dos gestos
    QString key;   // o Id do aplicativo (ou o nome): o que fica gravado em trayPinned e trayOrder
    QString title; // o nome do aplicativo (Title, ou Id)
    Status status = Active;
    QImage icon;   // o ícone do estado atual, já resolvido pela fonte
    bool hasMenu = false;    // tem menu (com.canonical.dbusmenu)
    bool itemIsMenu = false; // o clique também abre o menu (ItemIsMenu)
};

// Uma linha do menu de um aplicativo (com.canonical.dbusmenu); as escondidas ficam fora.
struct TrayMenuEntry {
    enum Toggle { NoToggle, Check, Radio };
    int id = 0;
    QString label; // sem o '_' que marca a tecla
    bool enabled = true;
    bool separator = false;
    Toggle toggle = NoToggle;
    bool checked = false;
    bool submenu = false; // abre um submenu, que pode chegar vazio até ser pedido
    QList<TrayMenuEntry> children;
};

struct TrayState {
    QList<TrayItem> items;
    QString menuItem;           // o item cujo menu está aberto ("" nenhum)
    QList<TrayMenuEntry> menu;  // as linhas do primeiro nível desse menu
};
