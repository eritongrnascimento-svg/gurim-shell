// Um servidor HTTP local, no lugar do jsDelivr: responde qualquer GET com o mesmo
// corpo e conta os pedidos. Só escuta em 127.0.0.1, em uma porta livre.
#pragma once

#include <QHostAddress>
#include <QStringList>
#include <QTcpServer>
#include <QTcpSocket>
#include <QUrl>

class ServidorDePacotes : public QObject {
public:
    explicit ServidorDePacotes(const QByteArray &corpo)
        : m_corpo(corpo)
    {
        if (!m_servidor.listen(QHostAddress::LocalHost))
            qFatal("o servidor de teste não conseguiu uma porta");
        connect(&m_servidor, &QTcpServer::newConnection, this, [this] {
            while (QTcpSocket *cliente = m_servidor.nextPendingConnection()) {
                connect(cliente, &QTcpSocket::readyRead, cliente, [this, cliente] { atende(cliente); });
                connect(cliente, &QTcpSocket::disconnected, cliente, &QObject::deleteLater);
            }
        });
    }

    QUrl endereco() const
    {
        return QUrl(QStringLiteral("http://127.0.0.1:%1").arg(m_servidor.serverPort()));
    }
    int pedidos() const { return m_caminhos.size(); }
    QStringList caminhos() const { return m_caminhos; }
    // Este caminho passa a responder com o estado dado (vazio: nenhum).
    void recusa(const QString &caminho, int estado = 404)
    {
        m_recusado = caminho;
        m_estado = estado;
    }

private:
    void atende(QTcpSocket *cliente)
    {
        QByteArray &lido = m_lidos[cliente];
        lido += cliente->readAll();
        // Várias conexões mantidas: um pedido termina na linha em branco.
        int fim;
        while ((fim = lido.indexOf("\r\n\r\n")) >= 0) {
            const QString caminho = QString::fromUtf8(lido.left(lido.indexOf("\r\n")).split(' ').value(1));
            lido.remove(0, fim + 4);
            m_caminhos << caminho;
            const bool recusado = caminho == m_recusado;
            const QByteArray corpo = recusado ? QByteArray("nada aqui") : m_corpo;
            cliente->write("HTTP/1.1 " + (recusado ? QByteArray::number(m_estado) + " Recusado\r\n" : QByteArray("200 OK\r\n"))
                           + QByteArray("Content-Type: image/svg+xml\r\nContent-Length: ")
                           + QByteArray::number(corpo.size()) + "\r\n\r\n" + corpo);
        }
    }

    QTcpServer m_servidor;
    QByteArray m_corpo;
    QString m_recusado;
    int m_estado = 404;
    QStringList m_caminhos;
    QHash<QTcpSocket *, QByteArray> m_lidos;
};
