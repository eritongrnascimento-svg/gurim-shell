// Um servidor HTTP mínimo em 127.0.0.1, para as agendas por link: responde sempre o mesmo
// corpo (ou o do caminho, em `bodies`) e conta os pedidos. Nenhum teste fala com a internet.
#pragma once

#include <QHash>
#include <QStringList>
#include <QTcpServer>
#include <QTcpSocket>

class FakeHttpServer : public QTcpServer {
public:
    QByteArray body;
    int status = 200;
    int requests = 0;
    // O corpo de cada caminho (sem a consulta); os outros caminhos levam `body`.
    QHash<QString, QByteArray> bodies;
    // Antes de `bodies`: o corpo do primeiro trecho que aparece no caminho com a consulta (dois
    // pedidos ao mesmo caminho com consultas diferentes).
    QList<std::pair<QString, QByteArray>> bodiesFor;
    // O código de cada caminho (sem a consulta); os outros levam `status`.
    QHash<QString, int> statuses;
    // Os caminhos pedidos, com a consulta, na ordem.
    QStringList paths;

    FakeHttpServer()
    {
        listen(QHostAddress::LocalHost);
        connect(this, &QTcpServer::newConnection, this, [this] {
            while (QTcpSocket *socket = nextPendingConnection()) {
                connect(socket, &QTcpSocket::readyRead, socket, [this, socket] {
                    const QByteArray pedido = socket->readAll();
                    if (!pedido.contains("\r\n\r\n"))
                        return; // shortcut: o pedido chega inteiro em um pacote no laço local
                    ++requests;
                    const QString path = QString::fromUtf8(pedido.left(pedido.indexOf("\r\n")).split(' ').value(1));
                    paths << path;
                    const QString semConsulta = path.section(QLatin1Char('?'), 0, 0);
                    QByteArray body = bodies.value(semConsulta, this->body);
                    for (const auto &[trecho, corpo] : std::as_const(bodiesFor)) {
                        if (path.contains(trecho)) {
                            body = corpo;
                            break;
                        }
                    }
                    socket->write("HTTP/1.1 " + QByteArray::number(statuses.value(semConsulta, status)) + " X\r\nContent-Type: text/calendar\r\n"
                                  "Connection: close\r\nContent-Length: " + QByteArray::number(body.size())
                                  + "\r\n\r\n" + body);
                    socket->disconnectFromHost();
                });
                connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
            }
        });
    }

    QString url(const QString &path = QStringLiteral("/agenda.ics")) const
    {
        return QStringLiteral("http://127.0.0.1:%1%2").arg(serverPort()).arg(path);
    }
};
