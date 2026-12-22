// A mídia pelo MPRIS: cada aplicativo dono de um nome org.mpris.MediaPlayer2.* no
// barramento da sessão é um reprodutor (decisão 0002: o D-Bus público, sem a biblioteca
// do Plasma). Só lê e repassa comandos; quem escolhe o reprodutor é o modelo.
// Toda chamada é assíncrona: um reprodutor travado não trava a ilha.
#pragma once

#include "media_source.h"

#include <QDBusConnection>
#include <QHash>

class MprisPlayerWatch;

class MprisMediaSource : public MediaSource {
    Q_OBJECT
public:
    explicit MprisMediaSource(const QDBusConnection &bus, QObject *parent = nullptr);
    ~MprisMediaSource() override;

    MediaState state() const override;

    void playPause(const QString &player) override;
    void previous(const QString &player) override;
    void next(const QString &player) override;
    void setPosition(const QString &player, double seconds) override;
    void raise(const QString &player) override;

private slots:
    void nameOwnerChanged(const QString &name, const QString &oldOwner, const QString &newOwner);

private:
    friend class MprisPlayerWatch;
    void add(const QString &name);
    void remove(const QString &name);
    void call(const QString &player, const QString &interface, const QString &method,
              const QVariantList &arguments = {});

    QDBusConnection m_bus;
    QStringList m_order; // os nomes, na ordem em que apareceram
    QHash<QString, MprisPlayerWatch *> m_players;
};
