// Uma fonte das letras de mentira: anota os pedidos e responde quando o teste manda.
#pragma once

#include "fontes/lyrics_source.h"

class FakeLyricsSource : public LyricsSource {
public:
    QList<LyricsRequest> fetches;

    void fetch(const LyricsRequest &request) override { fetches << request; }
    void answer(const SongLyrics &lyrics) { emit answered(lyrics); }
};
