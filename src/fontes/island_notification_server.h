// A ilha como o serviço de notificações (org.freedesktop.Notifications), com a opção "A ilha
// cuida das notificações e dos sons" ligada (decisão 0007). Pede o nome na fila e sem permitir
// troca (docs/pesquisa/devolucao-das-notificacoes.md, situações 2 e 4). Se o plasmashell é o dono,
// o reinicia (um reinício por ligada, nunca em laço): a ilha herda o nome enquanto ele está
// morto e o novo é recusado. Desligada com a ilha dona, solta o nome, garante Notificações na
// bandeja e reinicia o plasmashell para ele retomar. Sair ou cair não devolve nada.
// Enquanto é a dona: recebe as notificações, manda as respostas escritas no aviso
// (NotificationReplied, a extensão do KDE) e guarda o "Não incomodar" (Inhibit, Inhibited).
#pragma once

#include "notification_source.h"

#include <QDBusConnection>
#include <QHash>
#include <QSet>

class PlasmashellRestarter;
class QDBusServiceWatcher;
class IslandNotificationsAdaptor;

class IslandNotificationServer : public NotificationSource {
    Q_OBJECT
public:
    explicit IslandNotificationServer(const QDBusConnection &bus, QObject *parent = nullptr);
    ~IslandNotificationServer() override;

    // A ilha é a dona do serviço agora.
    bool available() const override { return m_owning; }
    // Outro programa (o plasmashell) é o dono: a ilha só observa, ou espera na fila.
    bool heldByOther() const;
    // islandOwnsNotifications: ligada, pede o nome; desligada, o solta (ou sai da fila) e, se
    // era a dona, reinicia o plasmashell. Sem a porta (setRestarter), nunca o reinicia.
    void setWanted(bool on);
    void setRestarter(PlasmashellRestarter *restarter) { m_restarter = restarter; }
    // Ligada, o nome é de outro e o reinício (ou a falta dele) já não muda isso: a ilha só observa.
    bool failedToTake() const { return m_object && heldByOther() && m_tried && !m_restarting; }
    // O plasmashell está sendo reiniciado para a ilha tomar o nome.
    bool restarting() const { return m_restarting; }
    // Desligada, a devolução não pôde garantir Notificações na bandeja: recolocar à mão.
    bool trayMissing() const { return m_trayMissing; }

    void invokeDefault(uint id) override;
    void reply(uint id, const QString &text) override;
    void dismiss(uint id) override;

    // Chamados pelo objeto /org/freedesktop/Notifications.
    uint receive(const Notification &notification, uint replacesId);
    void closeByApp(uint id);
    uint inhibit(const QString &sender);
    void uninhibit(uint cookie);
    bool inhibited() const { return !m_inhibitions.isEmpty(); }

private:
    void release();
    void takeFromPlasmashell();
    void setOwner(const QString &owner);
    void inhibitedChanged();

    QDBusConnection m_bus;
    QDBusServiceWatcher *m_watcher;
    QObject *m_object = nullptr; // o objeto publicado, só enquanto a ilha quer o nome
    IslandNotificationsAdaptor *m_adaptor = nullptr;
    QString m_owner;             // o dono do nome agora; vazio sem dono
    bool m_owning = false;
    PlasmashellRestarter *m_restarter = nullptr;
    bool m_tried = false;      // desta ligada, o reinício já foi pedido (ou não cabia): não repete
    bool m_restarting = false; // o reinício para tomar o nome está em andamento
    bool m_trayMissing = false; // a última devolução não confirmou Notificações na bandeja
    int m_ownerQuery = 0; // uma troca de dono vista depois da pergunta inicial vale mais
    uint m_lastId = 0;
    QSet<uint> m_live; // as notificações que a ilha mostra
    uint m_lastCookie = 0;
    QHash<uint, QString> m_inhibitions; // o pedido e quem pediu
    QDBusServiceWatcher *m_inhibitors;  // quem pediu e sai do barramento solta o pedido
};
