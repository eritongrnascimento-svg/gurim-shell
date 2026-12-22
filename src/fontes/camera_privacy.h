// Os apps usando a câmera: os processos com um `/dev/video*` aberto, olhando só os links de
// `<proc>/<pid>/fd` (leitura de /proc, sem abrir nem tocar a câmera), no lugar do monitor de
// atividade de sensores do Media Foundation que o mod usa (58986; CameraActivity, 59160-59270,
// avisa a cada processo que começa ou para de transmitir). A raiz do /proc entra pelo construtor: o
// aplicativo passa `/proc` e os testes uma árvore de mentira, então nenhum teste lê a sessão.
//
// Aberturas/fechamentos e hotplug vêm de inotify. O olhar periódico original fica ativo
// durante o uso da câmera ou se os eventos não estiverem disponíveis; em repouso há uma
// ressincronização de segurança esparsa. Nenhum nó de câmera é aberto pelo observador.
// Um app que usa a câmera pelo PipeWire (o portal de câmera do Flatpak e dos navegadores) abre o
// /dev/video* pelo servidor, não por si: o /proc só vê o servidor ("PipeWire"). O nome do app vem do
// registro do PipeWire (`CameraClients`, issue 105; decisão 0002): sem ele, fica "PipeWire" e a opção
// diz que o nome do app não pôde ser lido.
#pragma once

#include "privacy_source.h"

#include <QList>
#include <QTimer>
#include <QSocketNotifier>
#include <memory>

// Um app ligado a um nó de vídeo em uso no PipeWire (as propriedades do cliente dele).
struct CameraClient {
    QString app;         // application.name
    QString portalAppId; // pipewire.access.portal.app_id (o id do Flatpak, quando veio pelo portal)
    qint64 pid = 0;      // application.process.id, 0 se não disse
};

// Os clientes do PipeWire que usam uma câmera: o aplicativo passa o de verdade (pipewire_camera_clients.h,
// que só observa o registro) e nenhum teste liga ao PipeWire real. Só olha enquanto `setWatching(true)`.
class CameraClients : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    virtual void setWatching(bool watching) = 0;
    // Vazio quando o servidor responde; senão, por que não.
    virtual QString unavailable() const = 0;
    virtual QList<CameraClient> clients() const = 0;
signals:
    void changed();
};

class CameraPrivacy : public PrivacySource {
    Q_OBJECT
public:
    // `clients`: o registro do PipeWire para dar nome ao app do portal; sem ele (nulo), fica "PipeWire".
    CameraPrivacy(const QString &procRoot, int intervalMs, CameraClients *clients = nullptr, QObject *parent = nullptr,
                  const QString &videoRoot = QString());
    ~CameraPrivacy() override;

    bool eventDriven() const { return m_eventFd >= 0; }
    quint64 scanCount() const { return m_scanCount; }

    // Olha agora, em todos os processos (os testes, o primeiro olhar e cada evento).
    void rescan();

    // O nome mostrado de um processo (o programa, ou "PipeWire" para o servidor que abre pelo app).
    static QString displayName(const QString &program);

protected:
    void start() override;
    void stop() override;

private:
    QString probe() const;
    bool startEvents();
    void stopEvents();
    void readEvents();
    void poll();
    bool usersUnchanged() const;
    bool hasVideoNodes() const;
    void schedulePoll(bool inUse, bool fallback);
    QString limitNow() const;

    CameraClients *m_clients;
    QString m_root;
    QTimer m_timer, m_eventRescan;
    QString m_videoRoot;
    int m_intervalMs;
    int m_eventFd = -1, m_devWatch = -1;
    bool m_rebuildEvents = false;
    std::unique_ptr<QSocketNotifier> m_notifier;
    quint64 m_scanCount = 0;
    QHash<qint64, QString> m_users; // quem segura a câmera pelo /proc: o pid e o nome do programa
    int m_quickPolls = 0;
    const qint64 m_ownPid;
};
