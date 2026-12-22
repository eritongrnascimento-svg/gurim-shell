// O som na ilha: o que o item de volume e o painel de som mostram, e o que cada gesto
// pede (mod: Island::VolumeGlyph, UpdateVolumePercent, WM_MOUSEWHEEL e WM_MBUTTONUP).
// Não fala com o sistema: recebe o estado e emite pedidos; quem os liga à fonte de som é
// aplicativo/sound_binding.h.
#pragma once

#include "sound_state.h"

#include <QObject>
#include <QVariantList>

class SoundModel : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY changed)
    // O item na pílula: com a opção ligada e som disponível.
    Q_PROPERTY(bool itemShown READ itemShown NOTIFY changed)
    Q_PROPERTY(bool percentShown READ percentShown NOTIFY changed)
    Q_PROPERTY(double volume READ volume NOTIFY changed)
    Q_PROPERTY(bool muted READ muted NOTIFY changed)
    Q_PROPERTY(QString percentText READ percentText NOTIFY changed)
    Q_PROPERTY(int level READ level NOTIFY changed)
    // Listas de mapas: {id, name, isDefault} e {id, name, icon, volume, muted, percentText}.
    Q_PROPERTY(QVariantList outputs READ outputs NOTIFY changed)
    Q_PROPERTY(QVariantList inputs READ inputs NOTIFY changed)
    Q_PROPERTY(QVariantList streams READ streams NOTIFY changed)
    // O botão do microfone (mod: PillGroup::Microphone): com a opção e um microfone.
    Q_PROPERTY(bool microphoneShown READ microphoneShown NOTIFY changed)
    Q_PROPERTY(bool microphoneMuted READ microphoneMuted NOTIFY changed)
    // Há um microfone (o quadrado da Central esmaece sem ele), com a opção ligada ou não.
    Q_PROPERTY(bool microphonePresent READ microphonePresent NOTIFY changed)
public:
    using QObject::QObject;

    void setState(const SoundState &state);
    void setItemWanted(bool on);    // islandVolume
    void setPercentWanted(bool on); // islandVolumePercent
    void setMicrophoneWanted(bool on); // islandMicrophone

    const SoundState &state() const { return m_state; }
    bool available() const { return m_state.available; }
    bool itemShown() const { return m_itemWanted && m_state.available; }
    bool itemWanted() const { return m_itemWanted; } // islandVolume
    bool percentShown() const { return m_percentWanted; }
    bool microphoneWanted() const { return m_microphoneWanted; }
    // Mod 105726: sem microfone, o ícone some.
    bool microphoneShown() const { return m_microphoneWanted && m_state.microphone; }
    bool microphoneMuted() const { return m_state.microphoneMuted; }
    bool microphonePresent() const { return m_state.microphone; }
    double volume() const { return m_state.volume; }
    bool muted() const { return m_state.muted; }
    // "42%"; vazio sem som.
    QString percentText() const;
    // O desenho do volume: -1 mudo, 0 sem som, 1 a 3 ondas.
    int level() const;
    QVariantList outputs() const;
    QVariantList inputs() const;
    QVariantList streams() const;
    // O tempo passa pela ilha (IslandModel::advanceTime), com o Shift seguro segundo o
    // compositor: a saída escolhida com a roda vale ao soltá-lo.
    void advanceOutputStep(double seconds, bool shiftHeld);

    // A roda sobre o item: 2% por dente (120); com Shift, passa ao dispositivo de saída
    // seguinte (roda para baixo) ou ao anterior, mostrado na bolha de texto (outputBubble).
    Q_INVOKABLE void wheel(double delta, bool shift);
    Q_INVOKABLE void toggleMute();
    // O clique e o botão do meio no microfone (mod: ToggleMicrophone, 118499 e 117701).
    Q_INVOKABLE void toggleMicrophone();
    Q_INVOKABLE void changeVolume(double volume);
    Q_INVOKABLE void chooseOutput(const QString &id);
    Q_INVOKABLE void chooseInput(const QString &id);
    Q_INVOKABLE void changeStreamVolume(quint32 stream, double volume);
    Q_INVOKABLE void toggleStreamMute(quint32 stream);

signals:
    void changed();
    // Shift e a roda: o texto que a bolha de texto sob o item mostra (mod: ShowTextBubble, 111797 e
    // 111827): o nome do dispositivo a cada passo e "✓ nome" na escolha. Quem a mostra e por
    // quanto tempo é a bolha, no relógio da ilha.
    void outputBubble(const QString &text);
    // A roda sem a porcentagem ao lado do ícone: o volume, "79%", na mesma bolha por um momento
    // (mod: ShowTextBubble(m_volumeText.text, ...), 120033).
    void volumeBubble(const QString &text);
    // Os pedidos à fonte de som.
    void volumeRequested(double volume);
    void mutedRequested(bool muted);
    void defaultOutputRequested(const QString &id);
    void defaultInputRequested(const QString &id);
    void streamVolumeRequested(quint32 stream, double volume);
    void streamMutedRequested(quint32 stream, bool muted);
    void microphoneMutedRequested(bool muted);

private:
    SoundState m_state;
    bool m_itemWanted = true;
    bool m_percentWanted = false;
    bool m_microphoneWanted = false;
    double m_wheelRest = 0; // a parte de um dente de roda ainda sem efeito no dispositivo
    // A escolha da saída com Shift e a roda (mod: m_shiftOutputs e m_shiftStep): os
    // dispositivos de quando começou, o mostrado (-1 já escolhido) e o tempo desde o passo.
    QList<SoundOutput> m_stepOutputs;
    int m_stepIndex = -1;
    double m_stepSeconds = 0;
    bool m_stepShiftHeld = false;
    void stepOutput(int direction);
};
