// As letras pelo serviço gratuito LRCLIB (lrclib.net, sem chave), o mesmo do mod: primeiro a
// música exata com a duração (/api/get), depois a busca pelo título e o artista e, sem nada, uma
// busca mais solta (/api/search; mod: LyricsThreadProc, 56444-56554). Só vai à rede quando
// pedido (fetch), o que só acontece com a opção das letras ligada.
#pragma once

#include "lyrics_source.h"

#include <QJsonObject>

class QNetworkAccessManager;
class QNetworkReply;

class LrclibLyrics : public LyricsSource {
    Q_OBJECT
public:
    explicit LrclibLyrics(QNetworkAccessManager *network, QObject *parent = nullptr);

    void fetch(const LyricsRequest &request) override;

    // As linhas de um texto LRC ("[mm:ss.xx] palavras"; uma linha pode ter vários tempos), na
    // ordem dos tempos; as vazias ficam (uma pausa na música). Mod: ParseLrc, 56344.
    static QList<LyricLine> parseLrc(const QString &text);
    // Se uma música achada pela busca é a pedida: o mesmo título (com ou sem os extras), um dos
    // artistas e a mesma duração com 10 s de folga. Mod: LyricsResultMatches, 56073.
    static bool matches(const QJsonObject &song, const QString &title, const QString &artist, double duration);
    // As palavras da busca solta: o título sem os extras e o primeiro artista (mod:
    // LyricsLooseQuery, 56047).
    static QString looseQuery(const QString &title, const QString &artist);

private:
    void start(const LyricsRequest &request);
    void search(const LyricsRequest &request, bool loose, SongLyrics lyrics);
    void finish(const SongLyrics &lyrics);
    QNetworkReply *get(const QString &path, const QString &query);

    QNetworkAccessManager *m_network;
    bool m_busy = false;
};
