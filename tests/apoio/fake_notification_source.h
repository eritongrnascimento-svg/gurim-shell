// Substituto da fonte de notificações: entrega notificações e fechamentos quando o teste
// manda, e anota cada ação padrão, resposta e limpeza pedidas.
#pragma once

#include "fontes/notification_source.h"

#include <QList>
#include <QStringList>

class FakeNotificationSource : public NotificationSource {
public:
    // Uma notificação de `app`, com a ação padrão.
    static Notification notification(uint id, const QString &app, const QString &summary = QStringLiteral("Oi"))
    {
        Notification n;
        n.id = id;
        n.appName = app;
        n.summary = summary;
        n.body = QStringLiteral("Tudo bem?");
        n.hasDefault = true;
        return n;
    }

    bool available() const override { return m_available; }
    void invokeDefault(uint id) override { invoked << id; }
    void reply(uint id, const QString &text) override { replies << QString::number(id) + QLatin1Char(' ') + text; }
    void dismiss(uint id) override { dismissed << id; }

    void setAvailable(bool available)
    {
        m_available = available;
        emit availableChanged();
    }
    void send(const Notification &n) { emit notified(n); }
    void revoke(uint id) { emit closed(id); }

    QList<uint> invoked;
    QStringList replies; // "id texto"
    QList<uint> dismissed;

private:
    bool m_available = false;
};
