// O som de uma notificação, com a ilha cuidando delas: o arquivo que ela pede, ou um som do
// tema de sons (especificação freedesktop), procurado no tema do KDE e depois no freedesktop.
#pragma once

#include <QObject>
#include <QString>

// O arquivo a tocar para `sound` (ver Notification::sound); vazio quando não há.
QString notificationSoundFile(const QString &sound, const QString &theme);

// Quem toca. O de verdade (ilha_tocador) só o aplicativo liga: nenhum teste toca no dispositivo.
class NotificationSoundPlayer : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    // `looping`: de novo até stop (o de um alarme); um som novo corta o anterior.
    virtual void play(const QString &sound, bool looping) = 0;
    // Para o som que se repete; um que toca uma vez vai até o fim.
    virtual void stop() = 0;
};
