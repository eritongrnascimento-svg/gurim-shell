// Abre apps e comandos pelo KIO (issue 108): `ApplicationLauncherJob` com o .desktop e
// `CommandLauncherJob` para o resto. Cada um vai para o próprio `app-*.scope` do systemd, fora do
// `ilha.service`: reiniciar ou parar a ilha não fecha o que ela abriu. Sem `KJobUiDelegate`, o
// job não abre janela; o erro (programa que não existe) vai ao log. Nunca usado pelos testes.
#pragma once

#include "fontes/process_launcher.h"

#include <KIO/ApplicationLauncherJob>
#include <KIO/CommandLauncherJob>
#include <KIO/OpenUrlJob>
#include <KService>

#include <QDebug>

class KioProcessLauncher : public ProcessLauncher {
public:
    bool openApp(const QString &desktopPath) override
    {
        const KService::Ptr service(new KService(desktopPath));
        if (!service->isValid())
            return false;
        auto *job = new KIO::ApplicationLauncherJob(service);
        watch(job, desktopPath);
        job->start();
        return true;
    }
    bool openAppAction(const QString &desktopPath, const QString &action) override
    {
        const KService::Ptr service(new KService(desktopPath));
        if (!service->isValid())
            return false;
        for (const KServiceAction &serviceAction : service->actions()) {
            if (serviceAction.name() != action)
                continue;
            auto *job = new KIO::ApplicationLauncherJob(serviceAction);
            watch(job, desktopPath + QLatin1Char('#') + action);
            job->start();
            return true;
        }
        return false;
    }
    bool run(const QString &program, const QStringList &args, const QString &workDir = {}) override
    {
        if (program.isEmpty())
            return false;
        auto *job = new KIO::CommandLauncherJob(program, args);
        if (!workDir.isEmpty())
            job->setWorkingDirectory(workDir);
        watch(job, program);
        job->start();
        return true;
    }
    // O CommandLauncherJob com uma linha só a dá "como está" ao shell (sh -c).
    bool runCommandLine(const QString &line) override
    {
        if (line.trimmed().isEmpty())
            return false;
        auto *job = new KIO::CommandLauncherJob(line);
        watch(job, line);
        job->start();
        return true;
    }

    // O OpenUrlJob escolhe o app pelo tipo e o abre pelo ApplicationLauncherJob (próprio escopo).
    bool openUrl(const QUrl &url) override
    {
        if (!url.isValid())
            return false;
        auto *job = new KIO::OpenUrlJob(url);
        watch(job, url.toString());
        job->start();
        return true;
    }

private:
    static void watch(KJob *job, const QString &what)
    {
        QObject::connect(job, &KJob::result, job, [what](KJob *j) {
            if (j->error())
                qWarning().noquote() << "ilha: não abriu" << what << "-" << j->errorString();
        });
    }
};
