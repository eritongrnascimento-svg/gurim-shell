// Chamadas D-Bus sem bloquear, usadas pelas fontes do sistema da Central.
#pragma once

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <functional>

namespace DBusCalls {
inline const QString kProperties = QStringLiteral("org.freedesktop.DBus.Properties");

// Pergunta as propriedades de uma interface sem bloquear; `done` recebe se respondeu.
inline void getAll(QDBusConnection bus, const QString &service, const QString &path, const QString &interface, QObject *context,
            std::function<void(bool, const QVariantMap &)> done)
{
    QDBusMessage call = QDBusMessage::createMethodCall(service, path, kProperties, QStringLiteral("GetAll"));
    call << interface;
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(call), context);
    QObject::connect(watcher, &QDBusPendingCallWatcher::finished, context, [done](QDBusPendingCallWatcher *w) {
        const QDBusPendingReply<QVariantMap> reply = *w;
        w->deleteLater();
        done(!reply.isError(), reply.isError() ? QVariantMap() : reply.value());
    });
}

// Um método sem esperar pela resposta, ou com `done` para o valor devolvido.
inline void call(QDBusConnection bus, const QString &service, const QString &path, const QString &interface, const QString &method,
          const QVariantList &args, QObject *context = nullptr, std::function<void(const QDBusMessage &)> done = {})
{
    QDBusMessage message = QDBusMessage::createMethodCall(service, path, interface, method);
    message.setArguments(args);
    if (!done) {
        bus.asyncCall(message);
        return;
    }
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(message), context);
    QObject::connect(watcher, &QDBusPendingCallWatcher::finished, context, [done](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        done(w->reply());
    });
}

// Pergunta de novo quando o serviço chega ou sai, e a cada mudança de propriedade dele.
inline void watch(QDBusConnection bus, const QString &service, const QString &path, QObject *source, const char *reloadSlot)
{
    auto *watcher = new QDBusServiceWatcher(service, bus, QDBusServiceWatcher::WatchForOwnerChange, source);
    QObject::connect(watcher, SIGNAL(serviceOwnerChanged(QString, QString, QString)), source, reloadSlot);
    bus.connect(service, path, kProperties, QStringLiteral("PropertiesChanged"), source, reloadSlot);
}

// O arquivo selecionado no gerenciador de arquivos (org.freedesktop.FileManager1, que o
// Dolphin atende); `url` é um file://.
inline void showInFileManager(QDBusConnection bus, const QString &url)
{
    call(bus, QStringLiteral("org.freedesktop.FileManager1"), QStringLiteral("/org/freedesktop/FileManager1"),
         QStringLiteral("org.freedesktop.FileManager1"), QStringLiteral("ShowItems"), {QStringList{url}, QString()});
}

} // namespace DBusCalls
