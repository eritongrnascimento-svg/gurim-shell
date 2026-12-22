#include "notification_sound.h"

#include <QFileInfo>
#include <QStandardPaths>
#include <QUrl>

QString notificationSoundFile(const QString &sound, const QString &theme)
{
    if (sound == QLatin1String("silent"))
        return {};
    // Um arquivo vem de qualquer aplicativo: só vale se existe.
    if (sound.startsWith(QLatin1String("file://")) || sound.startsWith(QLatin1Char('/'))) {
        const QString file = sound.startsWith(QLatin1Char('/')) ? sound : QUrl(sound).toLocalFile();
        return QFileInfo(file).isFile() ? file : QString();
    }
    // O de sempre do Plasma para uma mensagem; um nome com barra não é nome do tema.
    const QString name = sound.isEmpty() ? QStringLiteral("message-new-instant") : sound;
    if (name.contains(QLatin1Char('/')))
        return {};
    for (const QString &t : {theme, QStringLiteral("freedesktop")}) {
        for (const char *ext : {"oga", "ogg", "wav"}) {
            const QString found = QStandardPaths::locate(
                QStandardPaths::GenericDataLocation,
                QStringLiteral("sounds/%1/stereo/%2.%3").arg(t, name, QLatin1String(ext)));
            if (!found.isEmpty())
                return found;
        }
    }
    return {};
}
