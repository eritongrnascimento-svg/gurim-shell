// Fonte do sistema: o nível do som que está tocando, para o visualizador de áudio (mod: o
// medidor de pico da saída padrão e o de cada sessão de áudio, IAudioMeterInformation, 113629
// e 114072). Só ouve enquanto alguém pede; os picos chegam uns 30 por segundo.
#pragma once

#include <QHash>
#include <QObject>

class AudioLevelSource : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;

    // Dá para ouvir o som da saída padrão (a fonte "monitor" dela). Falso: as opções do
    // visualizador ficam esmaecidas com o motivo (decisão 0002).
    virtual bool available() const = 0;
    // Ouvir ou parar: só com o visualizador ligado ou a linha com a música.
    virtual void setListening(bool on) = 0;

signals:
    void availableChanged();
    // Os picos de agora, de 0 a 1: o da saída padrão e o de cada som de aplicativo, pelo id
    // de SoundStream.
    void peaks(double output, const QHash<quint32, double> &streams);
};
