#include "lyrics_model.h"

#include "media_model.h"

#include <QVariantMap>

LyricsModel::LyricsModel(MediaModel *media, QObject *parent) : QObject(parent), m_media(media)
{
    connect(media, &MediaModel::changed, this, &LyricsModel::update);
    connect(media, &MediaModel::positionChanged, this, [this] { follow(); });
}

void LyricsModel::setOptions(bool on, int size, int width, int color, int ownColor, bool inTitle, bool icon)
{
    if (on == m_on && size == m_size && width == m_width && color == m_color && ownColor == m_ownColor
        && inTitle == m_inTitle && icon == m_icon)
        return;
    m_on = on;
    m_size = std::clamp(size, 0, 2);
    m_width = std::clamp(width, 0, 3);
    m_color = std::clamp(color, 0, 2);
    m_ownColor = ownColor;
    m_inTitle = inTitle;
    m_icon = icon;
    update();
}

void LyricsModel::setApps(const QString &text)
{
    QList<App> apps;
    for (const QString &line : text.split(QLatin1Char('\n'))) {
        if (apps.size() < kAppsKept && line.size() > 2 && line.at(1) == QLatin1Char('|'))
            apps.append({line.mid(2), line.at(0) == QLatin1Char('1')});
    }
    const bool same = apps.size() == m_apps.size()
        && std::equal(apps.begin(), apps.end(), m_apps.begin(),
                      [](const App &a, const App &b) { return a.id == b.id && a.off == b.off; });
    if (same)
        return;
    m_apps = apps;
    update();
}

QString LyricsModel::appId() const
{
    // shortcut: o app pelo .desktop do reprodutor MPRIS (ou o nome dele, sem .desktop); o mod usa
    // o AppUserModelID do Windows.
    return m_media->appId();
}

bool LyricsModel::appOff(const QString &id) const
{
    for (const App &app : m_apps)
        if (app.id == id)
            return app.off;
    return false;
}

// Mod: NoteLyricsApp (56322).
void LyricsModel::noteApp(const QString &id)
{
    if (id.isEmpty() || std::any_of(m_apps.begin(), m_apps.end(), [&id](const App &a) { return a.id == id; }))
        return;
    if (m_apps.size() >= kAppsKept) {
        const auto on = std::find_if(m_apps.begin(), m_apps.end(), [](const App &a) { return !a.off; });
        if (on == m_apps.end())
            return;
        m_apps.erase(on);
    }
    m_apps.append({id, false});
    QString text;
    for (const App &app : std::as_const(m_apps))
        text += (app.off ? QStringLiteral("1|") : QStringLiteral("0|")) + app.id + QLatin1Char('\n');
    emit appsChosen(text);
}

QString LyricsModel::artistOf(const QString &artist)
{
    QString out = artist.section(QStringLiteral(" — "), 0, 0).section(QStringLiteral(" • "), 0, 0);
    const QLatin1String topic(" - Topic");
    if (out.size() > topic.size() && out.endsWith(topic))
        out.chop(topic.size());
    return out;
}

LyricsModel::Skip LyricsModel::skipFor(const QString &title, const QString &artist, const QString &appName,
                                       double duration, bool appOff)
{
    if (appOff)
        return SkipApp;
    const QString t = Lyrics::folded(title);
    const QString a = Lyrics::folded(artistOf(artist));
    const QString app = Lyrics::folded(appName);
    // shortcut: o MPRIS não diz se é um vídeo (o mod pergunta ao app, 56023); só a duração e o
    // artista separam as músicas.
    if (t.isEmpty() || a.isEmpty() || t == a || (!app.isEmpty() && (t == app || a == app))
        || (duration > 0 && (duration < kMinSeconds || duration > kMaxSeconds)))
        return SkipNotSong;
    return SkipNone;
}

int LyricsModel::lineAt(const SongLyrics &lyrics, double at)
{
    if (!lyrics.synced)
        return -1;
    int index = -1;
    for (int i = 0; i < lyrics.lines.size(); ++i) {
        if (lyrics.lines.at(i).at > at + 0.05)
            break;
        index = i;
    }
    return index;
}

// Mod: Island::UpdateLyrics (112641).
LyricsRequest LyricsModel::request() const
{
    return {m_key, m_media->title(), artistOf(m_media->artist()), m_media->duration()};
}

void LyricsModel::refresh()
{
    // (Um pedido feito antes da fonte ser ligada se perdeu: de novo.)
    if (m_searching)
        emit fetchRequested(request());
    else
        update();
}

void LyricsModel::update()
{
    const QList<LyricLine> before = m_lyrics.lines;
    if (!m_on || !m_media->present() || m_media->title().isEmpty()) {
        m_key.clear();
        m_lyrics = {};
        m_skip = SkipNone;
        m_searching = false;
        emit changed();
        if (m_lyrics.lines != before)
            emit linesChanged();
        follow(true);
        return;
    }
    const QString app = appId();
    noteApp(app);
    const QString key = m_media->title() + QLatin1Char('\n') + m_media->artist();
    const Skip skip = skipFor(m_media->title(), m_media->artist(), m_media->appName(), m_media->duration(),
                              appOff(app));
    if (skip != SkipNone) {
        if (key != m_key || skip != m_skip) {
            m_key = key;
            m_lyrics = {};
            m_lyrics.key = key;
            m_skip = skip;
        }
        m_searching = false;
    } else if (key != m_key || m_skip != SkipNone) {
        m_key = key;
        m_skip = SkipNone;
        m_lyrics = {};
        m_lyrics.key = key;
        const auto kept = std::find_if(m_kept.begin(), m_kept.end(), [&key](const SongLyrics &l) { return l.key == key; });
        m_searching = kept == m_kept.end();
        if (m_searching)
            emit fetchRequested(request());
        else
            m_lyrics = *kept;
    }
    emit changed();
    if (m_lyrics.lines != before)
        emit linesChanged();
    // (Também o título na pílula, que pode ter saído ou voltado: inTitle e itemShown.)
    follow(true);
}

void LyricsModel::answer(const SongLyrics &lyrics)
{
    // Uma falha não fica guardada: a música é procurada de novo (mod: CopyLyrics, 56419).
    m_kept.removeIf([&lyrics](const SongLyrics &l) { return l.key == lyrics.key; });
    if (!lyrics.failed) {
        m_kept.append(lyrics);
        if (m_kept.size() > kKept)
            m_kept.removeFirst();
    }
    if (lyrics.key != m_key || m_skip != SkipNone) {
        // A fonte procura uma de cada vez e deixa de lado as pedidas enquanto procura: a de agora,
        // pedida de novo, com a opção e o app conferidos agora (mod: UpdateLyrics, 112684).
        if (m_on && m_searching && m_skip == SkipNone && !m_key.isEmpty())
            emit fetchRequested(request());
        return;
    }
    m_lyrics = lyrics;
    m_searching = false;
    m_failedAt = m_clock;
    emit changed();
    emit linesChanged();
    follow();
}

void LyricsModel::advanceTime(double seconds)
{
    m_clock += seconds;
    // Mod 112680: não deu da última vez; de novo, um tempo depois.
    if (m_on && m_lyrics.failed && !m_searching && !m_key.isEmpty() && m_clock - m_failedAt > kRetrySeconds) {
        m_searching = true;
        m_lyrics.failed = false;
        emit fetchRequested(request());
        emit changed();
    }
}

// Mod: StepLyrics (112742) e LyricsPanel::FollowLine (56793).
void LyricsModel::follow(bool force)
{
    const int current = lineAt(m_lyrics, m_media->position() + kLead);
    QString line;
    if (m_on && !m_icon && current >= 0 && m_media->playing())
        line = m_lyrics.lines.at(current).text;
    if (current == m_current && line == m_line && !force)
        return;
    m_current = current;
    m_line = line;
    emit lineChanged();
}

void LyricsModel::seekTo(int line)
{
    if (line < 0 || line >= m_lyrics.lines.size() || !canSeek())
        return;
    m_media->seek((m_lyrics.lines.at(line).at + 0.05) / m_media->duration());
}

bool LyricsModel::itemShown() const
{
    // Mod 101436: como ícone, enquanto a música tem letra; senão só com uma linha cantada, e não
    // no lugar do título.
    if (m_icon)
        return iconShown();
    return m_on && !m_line.isEmpty() && !inTitle();
}

bool LyricsModel::inTitle() const
{
    return m_on && m_inTitle && !m_line.isEmpty() && m_media->titleShown();
}

int LyricsModel::maxWidth() const
{
    static constexpr int kMaxWidths[] = {360, 180, 260, 360}; // mod: kLyricsMaxWidths (35357)
    return kMaxWidths[m_width];
}

QString LyricsModel::title() const
{
    return m_media->title();
}

QString LyricsModel::artist() const
{
    return m_media->artist();
}

QVariantList LyricsModel::lines() const
{
    QVariantList out;
    for (const LyricLine &line : m_lyrics.lines)
        out.append(QVariantMap{{QStringLiteral("text"), line.text}, {QStringLiteral("at"), line.at}});
    return out;
}

bool LyricsModel::canSeek() const
{
    return m_lyrics.synced && m_media->canSeek() && m_media->duration() > 0;
}

QString LyricsModel::status() const
{
    if (m_searching)
        return tr("Procurando a letra…");
    if (m_skip == SkipApp)
        return tr("As letras estão desligadas para este app (nas configurações, O que está tocando)");
    if (m_skip == SkipNotSong)
        return tr("As letras só são buscadas para músicas (com artista, de 45 s a 20 min, sem vídeos)");
    if (m_key.isEmpty())
        return QString();
    if (m_lyrics.failed)
        return tr("Não deu para acessar o lrclib.net");
    if (m_lyrics.instrumental && m_lyrics.lines.isEmpty())
        return tr("Instrumental");
    if (m_lyrics.lines.isEmpty())
        return tr("Nenhuma letra encontrada para esta música");
    return QString();
}
