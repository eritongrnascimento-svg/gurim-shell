// O que está tocando, em valores simples: o que a fonte de mídia informa e o modelo mostra.
#pragma once

#include <QList>
#include <QString>

// Um aplicativo com controle de mídia (no Plasma, um reprodutor MPRIS).
struct MediaPlayer {
    enum Status { Stopped, Paused, Playing };

    QString id;           // o nome dele no barramento
    QString identity;     // o nome do aplicativo
    QString desktopEntry; // o nome do .desktop, sem a extensão
    qint64 pid = 0;       // o processo dono do nome, para casar com o som do aplicativo
    Status status = Stopped;
    QString title;
    QString artist;
    QString artUrl;  // a capa: file:// ou http(s)://
    QString trackId; // a música, para pular a um ponto dela
    double position = 0; // em segundos, quando foi informada
    int positionSerial = 0; // muda a cada posição informada, mesmo igual à anterior
    double duration = 0; // em segundos; 0 sem linha do tempo
    bool canPrevious = false;
    bool canNext = false;
    bool canPlayPause = false;
    bool canSeek = false;
    bool canRaise = false;
    bool operator==(const MediaPlayer &) const = default;
};

struct MediaState {
    QList<MediaPlayer> players; // na ordem em que apareceram
    bool operator==(const MediaState &) const = default;
};
