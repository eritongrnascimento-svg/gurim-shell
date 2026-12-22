// O estado do som, em valores simples: o que a fonte de som informa e o modelo mostra.
// Volumes de 0 a 1 (1 = 100%; o servidor pode informar mais que isso).
#pragma once

#include <QList>
#include <QString>

struct SoundOutput {
    QString id; // o nome do dispositivo no servidor
    QString name;
    bool isDefault = false;
    QString glyph = QStringLiteral("kGlyphSpeakers"); // o ícone do tipo do dispositivo
    bool operator==(const SoundOutput &) const = default;
};

// O ícone da saída pelo tipo do dispositivo (mod, 45335-45350): fones e headset têm os fones, e
// monitor ou tevê (HDMI, DisplayPort) têm o monitor. `formFactor` é o `device.form_factor` do
// PulseAudio; o nome do dispositivo cobre as saídas HDMI que não o informam.
inline QString soundOutputGlyph(const QString &formFactor, const QString &deviceName)
{
    if (formFactor == QLatin1String("headphone") || formFactor == QLatin1String("headset"))
        return QStringLiteral("kGlyphHeadphones");
    if (formFactor == QLatin1String("tv") || deviceName.contains(QLatin1String("hdmi"), Qt::CaseInsensitive)
        || deviceName.contains(QLatin1String("displayport"), Qt::CaseInsensitive))
        return QStringLiteral("kGlyphMonitor");
    return QStringLiteral("kGlyphSpeakers");
}

// O som de um aplicativo.
struct SoundStream {
    quint32 id = 0;
    QString name;   // o nome do aplicativo
    QString icon;   // nome de ícone do tema, quando o aplicativo informa
    QString binary; // o executável e o processo, para casar com um reprodutor de mídia
    qint64 pid = 0;
    double volume = 1;
    bool muted = false;
    bool operator==(const SoundStream &) const = default;
};

struct SoundState {
    bool available = false; // há um servidor de som e um dispositivo de saída
    double volume = 0;      // do dispositivo de saída padrão
    bool muted = false;
    QList<SoundOutput> outputs;
    // As entradas (microfones e a fonte virtual do Gurim Effects), sem os monitores das saídas.
    QList<SoundOutput> inputs;
    QList<SoundStream> streams;
    // A entrada padrão (o microfone) e o mudo dela; falso sem entrada.
    bool microphone = false;
    bool microphoneMuted = false;
    bool operator==(const SoundState &) const = default;
};
