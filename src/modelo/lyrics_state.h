// As letras das músicas, em valores simples: o que a fonte das letras traz e o modelo mostra
// (mod: LyricLine e SongLyrics, 55936-55955; LyricsRequest, 56436).
#pragma once

#include <QList>
#include <QMetaType>
#include <QString>

struct LyricLine {
    double at = -1; // quando é cantada, em segundos; -1 sem tempos
    QString text;
    bool operator==(const LyricLine &) const = default;
};

struct SongLyrics {
    QString key; // a música: título e artista (mod: LyricsKey, 55968)
    bool found = false;
    bool synced = false; // com os tempos (senão só as palavras)
    bool instrumental = false;
    QList<LyricLine> lines;
    // O lrclib.net não respondeu (sem rede, um erro): não é "sem letra"; procurada de novo depois
    // de um tempo (mod: kLyricsRetrySeconds, 55956).
    bool failed = false;
};
Q_DECLARE_METATYPE(SongLyrics)

// O que vai ao lrclib.net: só o título, o artista e a duração de uma música.
struct LyricsRequest {
    QString key;
    QString title;
    QString artist;
    double duration = 0; // em segundos; 0 sem duração
};
Q_DECLARE_METATYPE(LyricsRequest)

namespace Lyrics {
// Só as letras e os algarismos, em minúsculas: nomes comparados como se leem ("AC/DC" e "ac dc"
// iguais; mod: LyricsFolded, 55985).
inline QString folded(const QString &text)
{
    QString out;
    for (QChar c : text)
        if (c.isLetterOrNumber())
            out += c.toLower();
    return out;
}
} // namespace Lyrics
