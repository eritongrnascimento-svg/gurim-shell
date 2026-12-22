#include "lrclib_lyrics.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QUrl>

#include <algorithm>
#include <cmath>

namespace {

// Mod: kLyricsMaxLines e kLyricsMaxLineLength (55959): uma resposta da internet, cortada.
constexpr qsizetype kMaxLines = 2000;
constexpr qsizetype kMaxLineLength = 500;

// O corpo de uma resposta 200 como JSON; nulo em qualquer outro caso.
QJsonDocument json(QNetworkReply *reply)
{
    if (reply->error() != QNetworkReply::NoError
        || reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 200)
        return {};
    return QJsonDocument::fromJson(reply->read(4 * 1024 * 1024));
}

QString encoded(const QString &text)
{
    return QString::fromLatin1(QUrl::toPercentEncoding(text));
}

// Mod 56481. (Sem arg(): a consulta codificada tem "%20".)
QString titleQuery(const LyricsRequest &request)
{
    return QStringLiteral("artist_name=") + encoded(request.artist) + QStringLiteral("&track_name=")
        + encoded(request.title);
}

// O título até o primeiro extra ("Música (Remasterizada)", "Música - Ao Vivo").
QString cutAtMarks(const QString &text, std::initializer_list<const char *> marks)
{
    qsizetype cut = text.size();
    for (const char *mark : marks) {
        const qsizetype at = text.indexOf(QLatin1String(mark));
        if (at > 0)
            cut = std::min(cut, at);
    }
    return text.left(cut);
}

// Mod: LyricsBareTitle (56033).
QString bareTitle(const QString &title)
{
    return Lyrics::folded(cutAtMarks(title, {" - ", " (", " [", " feat."}));
}

// A letra de uma música do lrclib: com os tempos, ou só as palavras (mod: 56448-56480).
bool take(const QJsonObject &song, SongLyrics &lyrics)
{
    if (song.isEmpty())
        return false;
    lyrics.instrumental = song.value(QLatin1String("instrumental")).toBool();
    lyrics.lines = LrclibLyrics::parseLrc(song.value(QLatin1String("syncedLyrics")).toString());
    lyrics.synced = !lyrics.lines.isEmpty();
    if (!lyrics.synced) {
        const QString plain = song.value(QLatin1String("plainLyrics")).toString();
        for (QString words : plain.split(QLatin1Char('\n'))) {
            if (words.endsWith(QLatin1Char('\r')))
                words.chop(1);
            if (lyrics.lines.size() < kMaxLines)
                lyrics.lines.append({-1, words.left(kMaxLineLength)});
        }
        if (plain.isEmpty())
            lyrics.lines.clear();
    }
    lyrics.found = !lyrics.lines.isEmpty() || lyrics.instrumental;
    return lyrics.found;
}

} // namespace

LrclibLyrics::LrclibLyrics(QNetworkAccessManager *network, QObject *parent) : LyricsSource(parent), m_network(network)
{
}

QList<LyricLine> LrclibLyrics::parseLrc(const QString &text)
{
    static const QRegularExpression stamp(QStringLiteral("^(\\d+):(\\d+(?:\\.\\d*)?)$"));
    QList<LyricLine> lines;
    for (QStringView line : QStringView(text).split(QLatin1Char('\n'))) {
        QList<double> times;
        while (line.size() > 2 && line.front() == QLatin1Char('[')) {
            const qsizetype close = line.indexOf(QLatin1Char(']'));
            if (close < 0)
                break;
            // Só tempos que fazem sentido ("[ar: Banda]" não é um).
            const QRegularExpressionMatch m = stamp.match(line.mid(1, close - 1));
            if (m.hasMatch()) {
                const double at = m.captured(1).toInt() * 60.0 + m.captured(2).toDouble();
                if (std::isfinite(at) && at >= 0 && at < 24 * 60 * 60)
                    times.append(at);
            }
            line = line.mid(close + 1);
        }
        const QString words = line.trimmed().left(kMaxLineLength).toString();
        for (double at : std::as_const(times))
            if (lines.size() < kMaxLines)
                lines.append({at, words});
    }
    std::stable_sort(lines.begin(), lines.end(), [](const LyricLine &a, const LyricLine &b) { return a.at < b.at; });
    return lines;
}

bool LrclibLyrics::matches(const QJsonObject &song, const QString &title, const QString &artist, double duration)
{
    const QString foundTitle = song.value(QLatin1String("trackName")).toString();
    const QString bare = bareTitle(title);
    const bool sameTitle = !Lyrics::folded(title).isEmpty()
        && (Lyrics::folded(foundTitle) == Lyrics::folded(title) || (!bare.isEmpty() && bareTitle(foundTitle) == bare));
    const QString found = Lyrics::folded(song.value(QLatin1String("artistName")).toString());
    bool sameArtist = !found.isEmpty() && found == Lyrics::folded(artist);
    QString parts = artist.toLower();
    for (const char *mark : {" feat. ", " feat ", " ft. ", " & ", " x ", " and ", ",", ";", "/"})
        parts.replace(QLatin1String(mark), QStringLiteral("\n"));
    for (const QString &piece : parts.split(QLatin1Char('\n'))) {
        if (sameArtist || found.isEmpty())
            break;
        const QString part = Lyrics::folded(piece);
        // Um nome curto só inteiro: "a" está em todo nome.
        sameArtist = !part.isEmpty()
            && (part == found
                || (std::min(part.size(), found.size()) >= 3 && (found.contains(part) || part.contains(found))));
    }
    const double foundDuration = song.value(QLatin1String("duration")).toDouble();
    const bool sameLength = duration <= 0 || foundDuration <= 0 || std::fabs(foundDuration - duration) <= 10;
    return sameTitle && sameArtist && sameLength;
}

QString LrclibLyrics::looseQuery(const QString &title, const QString &artist)
{
    return cutAtMarks(title, {" - ", " (", " [", " feat.", " ft."}) + QLatin1Char(' ')
        + cutAtMarks(artist, {" feat. ", " feat ", " ft. ", " & ", " x ", ",", ";", "/"});
}

QNetworkReply *LrclibLyrics::get(const QString &path, const QString &query)
{
    // A consulta já codificada: "&" e "+" de um título vão como %26 e %2B.
    QNetworkRequest request(QUrl(QStringLiteral("https://lrclib.net") + path + QLatin1Char('?') + query,
                                 QUrl::StrictMode));
    // Um pedido simples: nada sobre o usuário ou a máquina vai junto (como o clima).
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("ilha"));
    request.setTransferTimeout(15000);
    return m_network->get(request);
}

void LrclibLyrics::fetch(const LyricsRequest &request)
{
    // Uma de cada vez: a pedida enquanto outra é procurada fica de lado, e o modelo a pede de
    // novo quando a resposta chega, conferindo antes a opção e o app (mod: WM_APP_LYRICS e
    // UpdateLyrics, 112684). Assim nada que foi desligado no meio tempo sai.
    if (!m_busy)
        start(request);
}

void LrclibLyrics::start(const LyricsRequest &request)
{
    m_busy = true;
    SongLyrics lyrics;
    lyrics.key = request.key;
    // Mod 56484: a música exata só com a duração.
    if (request.duration <= 0) {
        search(request, false, lyrics);
        return;
    }
    QNetworkReply *reply = get(QStringLiteral("/api/get"), titleQuery(request) + QStringLiteral("&duration=")
                                   + QString::number(std::lround(request.duration)));
    connect(reply, &QNetworkReply::finished, this, [this, reply, request, lyrics]() mutable {
        reply->deleteLater();
        if (take(json(reply).object(), lyrics))
            finish(lyrics);
        else
            search(request, false, lyrics);
    });
}

// Mod 56493-56538: a busca (ou a solta), primeiro uma com tempos, só a mesma música.
void LrclibLyrics::search(const LyricsRequest &request, bool loose, SongLyrics lyrics)
{
    const QString query = loose ? QStringLiteral("q=") + encoded(looseQuery(request.title, request.artist))
                                : titleQuery(request);
    QNetworkReply *reply = get(QStringLiteral("/api/search"), query);
    connect(reply, &QNetworkReply::finished, this, [this, reply, request, loose, lyrics]() mutable {
        reply->deleteLater();
        const QJsonDocument answer = json(reply);
        if (!answer.isArray()) {
            // Mod 56512: a busca sem resposta é uma falha; a solta, só "sem letra".
            lyrics.failed = !loose;
            finish(lyrics);
            return;
        }
        const QJsonArray results = answer.array();
        for (int pass = 0; pass < 2 && !lyrics.found; ++pass) {
            for (const QJsonValue &value : results) {
                const QJsonObject song = value.toObject();
                if (pass == 0 && song.value(QLatin1String("syncedLyrics")).toString().isEmpty())
                    continue;
                if (matches(song, request.title, request.artist, request.duration) && take(song, lyrics))
                    break;
            }
        }
        if (!lyrics.found && !loose)
            search(request, true, lyrics);
        else
            finish(lyrics);
    });
}

void LrclibLyrics::finish(const SongLyrics &lyrics)
{
    m_busy = false;
    emit answered(lyrics);
}
