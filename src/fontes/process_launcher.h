// O jeito único de abrir apps e comandos da pessoa (issue 108). A ilha roda como serviço do
// systemd: o que ela abre com QProcess ficaria no grupo do serviço e morreria com ela. O de
// verdade (src/aplicativo/kio_process_launcher.h) usa o KIO, que põe cada um no seu próprio
// escopo, como o Plasma; os testes passam um falso, que só anota o pedido.
#pragma once

#include <QString>
#include <QUrl>
#include <QStringList>

class ProcessLauncher {
public:
    virtual ~ProcessLauncher() = default;
    // Abre o app do .desktop; falso se o arquivo não vale (o erro de depois só vai ao log).
    virtual bool openApp(const QString &desktopPath) = 0;
    // Abre uma ação do .desktop (um grupo [Desktop Action `action`]); falso se ela não existe.
    virtual bool openAppAction(const QString &desktopPath, const QString &action)
    {
        Q_UNUSED(desktopPath)
        Q_UNUSED(action)
        return false;
    }
    // Abre um programa solto, com argumentos e pasta de trabalho opcional.
    virtual bool run(const QString &program, const QStringList &args, const QString &workDir = {}) = 0;
    // Roda uma linha pelo shell, como ela é (pipes, &&, ~ e variáveis valem; mod: o cmd /c de
    // StartKomorebiCommand, 40955). Falso se a linha vem vazia.
    virtual bool runCommandLine(const QString &line) = 0;
    // Abre o endereço (arquivo, pasta, página) no app que a pessoa escolheu para o tipo.
    virtual bool openUrl(const QUrl &url) = 0;
};
