// O progresso dos trabalhos que o Plasma mostra, no lugar do que o mod lê das barras que o Windows
// desenha sob os botões da barra de tarefas (ITaskbarList3, 12936-12984), sem tomar o lugar de
// ninguém no barramento:
//  - os trabalhos do KDE (cópias do Dolphin, o que o KIO faz, o que a própria ilha copia, issue 98)
//    são chamadas dos apps ao servidor de trabalhos do plasmashell (`org.kde.JobViewServerV2` e,
//    em cada trabalho, `org.kde.JobViewV3.update` e `terminate`; os apps antigos, `org.kde.JobViewV2`).
//    Nenhum sinal os publica: a ilha só os OBSERVA, numa conexão própria que vira monitor
//    (`org.freedesktop.DBus.Monitoring.BecomeMonitor`, do próprio barramento), só com as chamadas
//    dessas interfaces. Nunca registra `org.kde.JobViewServer` nem `org.kde.kuiserver`, e nunca
//    manda nada por essa conexão;
//  - o progresso que os apps põem no ícone (`com.canonical.Unity.LauncherEntry.Update`, um sinal que
//    o plasmashell também escuta para a barra de tarefas: Chromium, Chrome, Brave...), o equivalente
//    direto do progresso do botão da barra de tarefas; é por ele que os navegadores aparecem.
// Soma tudo como o mod (PublishProgress, 13056-13179): o pior estado e o menor valor. Quem constrói
// passa o barramento; os testes, um privado com um servidor de trabalhos simulado. Só olha enquanto
// alguém quer (mod: g_progressWanted, 12962).
#pragma once

#include "modelo/fill_model.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusServiceWatcher>
#include <QDBusVirtualObject>
#include <QHash>
#include <QObject>
#include <QSet>
#include <QVariantMap>

class JobProgress : public QObject {
    Q_OBJECT
public:
    explicit JobProgress(const QDBusConnection &bus, QObject *parent = nullptr);
    ~JobProgress() override;

    ProgressReading reading() const { return m_reading; }
    // Os trabalhos do KDE dá para observar (o barramento deixou virar monitor); enquanto ninguém
    // pergunta, sim.
    bool jobsAvailable() const { return m_jobsAvailable; }
    QString jobsReason() const { return m_jobsReason; }

    // Olha só enquanto alguém quer (um cliente por ilha com a opção ligada).
    void setWanted(QObject *client, bool wanted);
    bool watching() const { return !m_clients.isEmpty(); }
    // Quanto um trabalho que acabou com erro fica vermelho (o Plasma não tem estado para segurar).
    void setErrorHoldMs(int ms) { m_errorHoldMs = ms; }

signals:
    void changed();
    void availabilityChanged();

private slots:
    void onLauncherEntry(const QString &uri, const QVariantMap &properties, const QDBusMessage &message);
    void onServiceGone(const QString &service);

private:
    struct Entry {
        QString owner;
        int state = ProgressState::Indeterminate;
        int permille = 0;
        bool copy = false;
        bool browser = false;
        bool suspended = false;
        bool hasPercent = false;
        bool error = false;
    };
    void start();
    void stop();
    void onJobCall(const QDBusMessage &message);
    void applyJob(const QString &key, const QString &owner, const QVariantMap &properties);
    void endJob(const QString &key, bool failed);
    void remove(const QString &key);
    void dropOwner(const QString &owner);
    void recompute();
    void setJobsAvailable(bool available, const QString &reason);
    void watchOwner(const QString &owner);

    QDBusConnection m_bus;
    QSet<QObject *> m_clients;
    QHash<QString, Entry> m_entries;
    QSet<QString> m_watched;
    QDBusServiceWatcher *m_watcher = nullptr;
    QString m_monitorName;
    QDBusVirtualObject *m_monitor = nullptr;
    ProgressReading m_reading;
    bool m_jobsAvailable = true;
    QString m_jobsReason;
    int m_errorHoldMs = 5000;
};
