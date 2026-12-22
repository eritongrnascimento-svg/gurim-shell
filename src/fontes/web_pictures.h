// As fotos https de quem enviou (bannerWebPictures; mod: ToastImage 91499, DownloadPicture
// 91544): só com a opção, desligada por padrão; só https, até 4 MB, sem esperar muito, e
// guardadas só na memória. Fica entre as fontes e as ilhas: a notificação sai na hora, sem
// a foto, e de novo com ela quando chega (o modelo só atualiza a de mesmo número, sem outro
// aviso nem som). Uma só vez por notificação, por mais ilhas que haja.
#pragma once

#include "notification_source.h"

#include <QHash>
#include <QPair>

class QNetworkAccessManager;
class QNetworkReply;

class WebPictures : public QObject {
    Q_OBJECT
public:
    explicit WebPictures(QNetworkAccessManager *network, QObject *parent = nullptr);

    void setEnabled(bool on);
    // Baixa as fotos das notificações que esta fonte entrega.
    void watch(NotificationSource &source);

    static constexpr qint64 kMostBytes = 4 * 1024 * 1024;

private:
    using Key = QPair<NotificationSource *, uint>;
    void forget(const Key &key);
    QNetworkAccessManager *m_network;
    bool m_enabled = false;
    QHash<Key, QNetworkReply *> m_pending;
};
