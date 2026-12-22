// O tocador de verdade dos sons das notificações: Qt Multimedia, no dispositivo de saída
// padrão, com o tema de sons do KDE ([Sounds] Theme no kdeglobals, "ocean" sem ele).
#pragma once

#include "notification_sound.h"

class QAudioOutput;
class QMediaPlayer;

class QtSoundPlayer : public NotificationSoundPlayer {
    Q_OBJECT
public:
    explicit QtSoundPlayer(QObject *parent = nullptr);
    void play(const QString &sound, bool looping) override;
    void stop() override;

private:
    QMediaPlayer *m_player;
    QAudioOutput *m_output;
};
