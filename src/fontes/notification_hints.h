// Uma notificação do jeito que chega pelo D-Bus (Notify da especificação freedesktop), lida
// em valores simples. Serve à observação do Plasma e à ilha como serviço de notificações.
#pragma once

#include "modelo/notification_state.h"

#include <QImage>
#include <QStringList>
#include <QVariantMap>

Notification notificationFromDBus(uint id, const QString &appName, const QString &appIcon, const QString &summary, const QString &body,
                                  const QStringList &actions, const QVariantMap &hints);

// Uma foto como data: PNG, reduzida a 96 px.
QString pictureData(QImage image);
