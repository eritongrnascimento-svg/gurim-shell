// Liga a fonte de mídia ao modelo da ilha: o estado vai ao modelo ao iniciar e a cada
// mudança; os pedidos do modelo (botões, linha do tempo, roda, capa) vão à fonte.
// Só um gesto do usuário gera pedido: ligar e receber mudanças nunca controlam um reprodutor.
// Usado pelo aplicativo e pelos testes.
#pragma once

#include "fontes/media_source.h"
#include "modelo/island_model.h"

inline void bindMediaSource(MediaSource &source, IslandModel &model)
{
    MediaModel *media = model.media();
    auto apply = [&source, media] { media->setState(source.state()); };
    QObject::connect(&source, &MediaSource::changed, media, apply);
    apply();
    QObject::connect(media, &MediaModel::playPauseRequested, &source, &MediaSource::playPause);
    QObject::connect(media, &MediaModel::previousRequested, &source, &MediaSource::previous);
    QObject::connect(media, &MediaModel::nextRequested, &source, &MediaSource::next);
    QObject::connect(media, &MediaModel::positionRequested, &source, &MediaSource::setPosition);
    QObject::connect(media, &MediaModel::raiseRequested, &source, &MediaSource::raise);
}
