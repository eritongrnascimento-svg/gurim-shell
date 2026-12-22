// Uma rede de teste: todo pedido, de qualquer endereço, vai por http ao servidor local
// (FakeHttpServer). Nenhum pedido sai da máquina.
#pragma once

#include <QNetworkAccessManager>
#include <QNetworkRequest>

class RedeDeTeste : public QNetworkAccessManager {
public:
    QUrl servidor;

protected:
    QNetworkReply *createRequest(Operation op, const QNetworkRequest &original, QIODevice *data) override
    {
        QNetworkRequest pedido(original);
        QUrl url = pedido.url();
        url.setScheme(QStringLiteral("http"));
        url.setHost(servidor.host());
        url.setPort(servidor.port());
        pedido.setUrl(url);
        return QNetworkAccessManager::createRequest(op, pedido, data);
    }
};
