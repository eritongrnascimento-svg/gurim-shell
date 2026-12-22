// Um app do lançador (mod: LauncherApp, 68588), lido de um arquivo .desktop.
#pragma once

#include <QList>
#include <QString>

// Uma ação do app (um grupo [Desktop Action id] do .desktop): "Nova janela anônima", por exemplo.
struct LauncherAction {
    QString id;
    QString name;
    bool operator==(const LauncherAction &) const = default;
};

struct LauncherApp {
    // O nome do arquivo na pasta de aplicativos, com "/" trocado por "-" ("org.kde.dolphin.desktop"):
    // é a chave dos favoritos (no mod, o ID da pasta Apps).
    QString id;
    QString name;
    // O nome do ícone no tema, ou um caminho.
    QString icon;
    // O programa que o app abre, num caminho local, para o botão da pasta; vazio para o que não tem
    // programa no disco (no mod, os apps da Store; aqui, os do Flatpak).
    QString file;
    // O que o app executa e como (a chave Exec, a Path e a Terminal), para abrir.
    QString exec;
    QString workDir;
    QString desktopPath;
    bool terminal = false;
    // A classe das janelas do app (StartupWMClass), para a dock casar a janela com o app quando o nome
    // do .desktop não basta; vazio se o .desktop não a diz.
    QString wmClass;
    // Gurim OS: a chave Categories do .desktop ("Game;ActionGame;"), para agrupar a grade por categoria.
    QString categories;
    // As ações que o .desktop declara (Actions), para o menu da dock.
    QList<LauncherAction> actions;
    bool operator==(const LauncherApp &) const = default;
};
