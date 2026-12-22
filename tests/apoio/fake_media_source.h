// Substituto da fonte de mídia: guarda o estado e anota cada comando pedido. É contra ele
// que os testes exercitam todo comando; nenhum teste controla um reprodutor de verdade.
#pragma once

#include "fontes/media_source.h"

#include <QStringList>

class FakeMediaSource : public MediaSource {
public:
    // Um reprodutor tocando: "Garota de Ipanema", de Tom Jobim, 3:20, aos 0:30.
    static MediaPlayer player(const QString &id, MediaPlayer::Status status = MediaPlayer::Playing)
    {
        MediaPlayer p;
        p.id = id;
        p.identity = QStringLiteral("Tocador ") + id;
        p.desktopEntry = id;
        p.status = status;
        p.title = QStringLiteral("Garota de Ipanema");
        p.artist = QStringLiteral("Tom Jobim");
        p.trackId = QStringLiteral("/musica/1");
        p.position = 30;
        p.duration = 200;
        p.canPrevious = p.canNext = p.canPlayPause = p.canSeek = p.canRaise = true;
        return p;
    }

    MediaState state() const override { return m_state; }
    // Cada comando, na ordem: "tocar/pausar um", "próxima um", "ponto um 100"...
    QStringList writes;

    // O sistema mudou por fora da ilha.
    void set(const MediaState &state)
    {
        m_state = state;
        emit changed();
    }
    void set(const QList<MediaPlayer> &players) { set(MediaState{players}); }

    void playPause(const QString &id) override { writes << QStringLiteral("tocar/pausar %1").arg(id); }
    void previous(const QString &id) override { writes << QStringLiteral("anterior %1").arg(id); }
    void next(const QString &id) override { writes << QStringLiteral("próxima %1").arg(id); }
    void setPosition(const QString &id, double seconds) override
    {
        writes << QStringLiteral("ponto %1 %2").arg(id).arg(seconds);
    }
    void raise(const QString &id) override { writes << QStringLiteral("para a frente %1").arg(id); }

private:
    MediaState m_state;
};
