// Fonte das letras (mod: LyricsThreadProc, 56444): traz a letra de uma música pelo título, o
// artista e a duração. Uma só para todas as ilhas (mod: a ilha principal procura para todas,
// 112689); só é chamada com a opção das letras ligada, e só para músicas.
#pragma once

#include "modelo/lyrics_state.h"

#include <QObject>

class LyricsSource : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;

    // Um pedido de cada vez: outro enquanto um está em curso fica de lado; quem pediu pede de
    // novo quando a resposta chega (mod: StartLyricsSearch, 112719, e WM_APP_LYRICS).
    virtual void fetch(const LyricsRequest &request) = 0;

signals:
    void answered(const SongLyrics &lyrics);
};
