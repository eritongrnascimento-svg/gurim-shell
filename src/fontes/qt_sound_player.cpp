#include "qt_sound_player.h"

#include <KConfigGroup>
#include <KSharedConfig>
#include <QAudioOutput>
#include <QMediaPlayer>
#include <QUrl>

QtSoundPlayer::QtSoundPlayer(QObject *parent)
    : NotificationSoundPlayer(parent)
    , m_player(new QMediaPlayer(this))
    , m_output(new QAudioOutput(this))
{
    m_player->setAudioOutput(m_output);
}

void QtSoundPlayer::play(const QString &sound, bool looping)
{
    const QString theme = KSharedConfig::openConfig(QStringLiteral("kdeglobals"))
                              ->group(QStringLiteral("Sounds"))
                              .readEntry("Theme", QStringLiteral("ocean"));
    const QString file = notificationSoundFile(sound, theme);
    if (file.isEmpty())
        return;
    // Um som novo corta o anterior.
    m_player->stop();
    m_player->setSource(QUrl::fromLocalFile(file));
    // O tocador guarda as voltas: o som de uma vez volta a 1 (mod: SND_LOOP só no do alarme).
    m_player->setLoops(looping ? QMediaPlayer::Infinite : QMediaPlayer::Once);
    m_player->play();
}

void QtSoundPlayer::stop()
{
    if (m_player->loops() != QMediaPlayer::Once)
        m_player->stop();
}
