// Fonte do sistema: a mídia. Os aplicativos com controle de mídia, o que cada um toca, e
// os comandos dirigidos a um deles (pelo `id` de MediaPlayer). Usada pelo item "o que está
// tocando" e pelo seu painel.
#pragma once

#include "modelo/media_state.h"

#include <QObject>

class MediaSource : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;

    virtual MediaState state() const = 0;

    virtual void playPause(const QString &player) = 0;
    virtual void previous(const QString &player) = 0;
    virtual void next(const QString &player) = 0;
    virtual void setPosition(const QString &player, double seconds) = 0;
    // Traz o aplicativo para a frente.
    virtual void raise(const QString &player) = 0;

signals:
    void changed();
};
