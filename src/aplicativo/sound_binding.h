// Liga a fonte de som ao modelo da ilha: o estado vai ao modelo ao iniciar e a cada
// mudança; os pedidos do modelo (roda, botão do meio, painel de som) vão à fonte.
// Só um gesto do usuário gera pedido: ligar e receber mudanças nunca escrevem na fonte.
// Usado pelo aplicativo e pelos testes.
#pragma once

#include "fontes/sound_source.h"
#include "modelo/island_model.h"

inline void bindSoundSource(SoundSource &source, IslandModel &model)
{
    SoundModel *sound = model.sound();
    auto apply = [&source, sound] { sound->setState(source.state()); };
    QObject::connect(&source, &SoundSource::changed, sound, apply);
    apply();
    QObject::connect(sound, &SoundModel::volumeRequested, &source, &SoundSource::setVolume);
    QObject::connect(sound, &SoundModel::mutedRequested, &source, &SoundSource::setMuted);
    QObject::connect(sound, &SoundModel::defaultOutputRequested, &source, &SoundSource::setDefaultOutput);
    QObject::connect(sound, &SoundModel::defaultInputRequested, &source, &SoundSource::setDefaultInput);
    QObject::connect(sound, &SoundModel::streamVolumeRequested, &source, &SoundSource::setStreamVolume);
    QObject::connect(sound, &SoundModel::streamMutedRequested, &source, &SoundSource::setStreamMuted);
    QObject::connect(sound, &SoundModel::microphoneMutedRequested, &source, &SoundSource::setMicrophoneMuted);
}
