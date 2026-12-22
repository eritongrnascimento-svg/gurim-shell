// Os apps do lançador: os arquivos .desktop das pastas XDG (a especificação Desktop Entry, sem
// KService), cada app uma vez, pelo nome na língua do usuário (mod: LauncherListJob, 68726, que
// lê a pasta Apps do shell). A leitura roda fora da thread da ilha (como a do mod, numa thread do
// painel). Abrir um app é o `command` montado do Exec; o aplicativo o executa (nos testes, nada
// abre). Pastas, desktops, língua e a busca de programas entram como parâmetros, para os testes.
#pragma once

#include "modelo/launcher_state.h"
#include "process_launcher.h"

#include <QList>
#include <QObject>
#include <QStringList>

#include <functional>

class DesktopApps : public QObject {
    Q_OBJECT
public:
    struct Options {
        // As pastas de aplicativos, da mais importante para a menos (a do usuário primeiro).
        QStringList dirs;
        // XDG_CURRENT_DESKTOP, já separado (OnlyShowIn e NotShowIn).
        QStringList desktops;
        // "pt_BR" ou "pt_BR.UTF-8": o Name[pt_BR], depois o Name[pt], depois o Name.
        QString locale;
        // Raízes Steam (podem apontar para bibliotecas adicionais em config/libraryfolders.vdf).
        QStringList steamRoots;
        // Diretório para atalhos .desktop gerados a partir dos manifestos instalados.
        QString steamShortcutDir;
        // O caminho de um programa do PATH, ou vazio (TryExec e o botão da pasta).
        std::function<QString(const QString &)> findExecutable;
    };
    explicit DesktopApps(Options options, QObject *parent = nullptr);

    // As pastas, o desktop, a língua e o PATH da sessão.
    static Options systemOptions();
    // Todos os apps, em ordem de nome (sem maiúsculas nem acentos, números pelo valor; mod:
    // LauncherNameBefore, 68627).
    static QList<LauncherApp> read(const Options &options);
    // Lê fora da thread da ilha; `listed` chega pela fila (mod: WM_APP_LAUNCHER_LIST, 68609).
    void readAsync();
    // Observa as pastas de aplicativos: um app instalado ou removido (o apt, o Flatpak, a loja)
    // faz a lista ser lida de novo sozinha, um pouco depois da última mudança.
    void watch();
    // Programa e argumentos para abrir o app: o Exec sem os códigos de campo (%f, %U...), %i vira
    // --icon, %c o nome, e Terminal=true vai dentro do terminal dado.
    static QStringList command(const LauncherApp &app, const QString &terminal);
    // Abre o app pelo lançador dado (de verdade, o do KIO; nos testes, um falso); falso se não
    // deu para iniciar (mod: StartLauncherApp, 68798).
    static bool start(const LauncherApp &app, ProcessLauncher &launcher);
    // Abre uma ação do app (LauncherApp::actions), como o menu de contexto do Plasma faz.
    static bool startAction(const LauncherApp &app, const QString &action, ProcessLauncher &launcher);

signals:
    void listed(const QList<LauncherApp> &apps);

private:
    Options m_options;
    class QFileSystemWatcher *m_watcher = nullptr;
    class QTimer *m_settle = nullptr;
};
