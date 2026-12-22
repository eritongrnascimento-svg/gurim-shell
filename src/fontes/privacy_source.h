// Uma das três coisas que o indicador de privacidade vigia (mod: PrivacyUse, 58792: o microfone, a
// câmera e a localização, cada um com os apps que o usam, 58783-58791). A fonte diz os apps de agora
// (cada um uma vez, na ordem em que apareceram) e, quando não dá para observar, o motivo; só olha
// enquanto alguém quer (mod: UpdatePrivacyWatch, 110638: sem a opção em nenhuma ilha o vigia sai e
// o que ele sabia some). Nada é guardado nem enviado. Quem pede o barramento ou o servidor é quem
// constrói: o aplicativo passa os da sessão e os testes, os falsos.
#pragma once

#include <QObject>
#include <QSet>
#include <QStringList>

class PrivacySource : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;

    // Os apps usando agora: sem repetir, na ordem de chegada (mod: JoinNames, 58970).
    QStringList apps() const { return m_apps; }
    // Vazio quando dá para observar; senão, por que não (opção esmaecida com o motivo, decisão 0002).
    QString unavailable() const { return m_unavailable; }
    bool available() const { return m_unavailable.isEmpty(); }
    // O que a fonte vê mas não por inteiro (a câmera sem o nome do app pelo portal); vazio quando nada falta.
    QString limit() const { return m_limit; }

    // Olha enquanto algum cliente quer; o último que sai esvazia `apps()`.
    void setWanted(QObject *client, bool wanted);
    bool watching() const { return !m_clients.isEmpty(); }

signals:
    void changed();
    // Só o motivo (ou o que falta ver) mudou: a opção pode esmaecer, voltar ou mostrar o aviso.
    void availableChanged();

protected:
    // Começa a olhar (o primeiro cliente) e para (o último saiu); `publish` entrega o que viu.
    virtual void start() = 0;
    virtual void stop() = 0;
    void publish(const QStringList &apps, const QString &unavailable, const QString &limit = {});

    // O primeiro nome de cada app, sem vazios nem repetidos.
    static QStringList distinct(const QStringList &names);

private:
    QStringList m_apps;
    QString m_unavailable;
    QString m_limit;
    QSet<QObject *> m_clients;
};
