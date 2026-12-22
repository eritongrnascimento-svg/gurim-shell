#include "web_pictures.h"

#include "notification_hints.h"

#include <QImage>
#include <QNetworkAccessManager>
#include <QNetworkReply>

WebPictures::WebPictures(QNetworkAccessManager *network, QObject *parent)
    : QObject(parent), m_network(network)
{
}

void WebPictures::setEnabled(bool on)
{
    m_enabled = on;
}

void WebPictures::forget(const Key &key)
{
    if (QNetworkReply *reply = m_pending.take(key)) {
        reply->disconnect(this);
        reply->abort();
        reply->deleteLater();
    }
}

void WebPictures::watch(NotificationSource &source)
{
    NotificationSource *from = &source;
    connect(from, &NotificationSource::closed, this, [this, from](uint id) { forget({from, id}); });
    connect(from, &NotificationSource::notified, this, [this, from](const Notification &n) {
        const Key key{from, n.id};
        forget(key); // a que substitui outra vale mais que a foto da antiga
        const QUrl url(n.webPicture);
        if (!m_enabled || !n.image.isEmpty() || url.scheme() != QLatin1String("https"))
            return;
        QNetworkRequest request(url);
        // Um pedido simples: nada sobre o usuário ou a máquina vai junto (como os ícones).
        request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("ilha"));
        // O mod espera 2 s por resposta (HttpsGet, 91614).
        request.setTransferTimeout(2000);
        QNetworkReply *reply = m_network->get(request);
        m_pending.insert(key, reply);
        connect(reply, &QNetworkReply::downloadProgress, this, [this, key](qint64 received, qint64 total) {
            if (received > kMostBytes || total > kMostBytes)
                forget(key);
        });
        connect(reply, &QNetworkReply::finished, this, [this, key, reply, n] {
            m_pending.remove(key);
            reply->deleteLater();
            if (reply->error() != QNetworkReply::NoError
                || reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 200)
                return;
            const QImage image = QImage::fromData(reply->read(kMostBytes + 1));
            if (image.isNull())
                return;
            Notification withPicture = n;
            withPicture.image = pictureData(image);
            withPicture.webPicture.clear();
            withPicture.updateOnly = true;
            emit key.first->notified(withPicture);
        });
    });
}
