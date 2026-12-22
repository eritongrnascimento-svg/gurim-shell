#include "agendas.h"

#include "agenda_reader.h"

#include <QFile>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QUrl>

static constexpr int kMaxAgendas = 12;         // mod: kMaxAgendas
static constexpr qint64 kMaxBytes = 16 << 20;  // 16 MB por arquivo
static constexpr int kRefreshSeconds = 15 * 60;
static constexpr int kRetrySeconds = 10 * 60;  // depois de uma falha

static bool isLink(const QString &source)
{
    return source.startsWith(QLatin1String("https://"), Qt::CaseInsensitive)
        || source.startsWith(QLatin1String("http://"), Qt::CaseInsensitive)
        || source.startsWith(QLatin1String("webcal://"), Qt::CaseInsensitive);
}

Agendas::Agendas(const QTimeZone &zone, QObject *parent)
    : QObject(parent)
    , m_zone(zone)
    , m_network(new QNetworkAccessManager(this))
{
}

void Agendas::setAgendas(const QList<Agenda> &agendas)
{
    if (agendas == m_agendas)
        return;
    m_agendas = agendas;
    emit changed();
}

void Agendas::refresh(const QDateTime &now)
{
    for (const Agenda &agenda : std::as_const(m_agendas)) {
        const QString source = agenda.source;
        Fetched &fetched = m_fetched[source];
        if (!isLink(source)) {
            QFile file(source);
            if (!file.open(QIODevice::ReadOnly) || file.size() > kMaxBytes) {
                store(source, nullptr, now);
            } else {
                const QByteArray ics = file.readAll();
                store(source, &ics, now);
            }
            continue;
        }
        const int wait = fetched.status == Unreadable || fetched.status == NotIcs ? kRetrySeconds : kRefreshSeconds;
        if (fetched.readAt.isValid() && fetched.readAt.secsTo(now) < wait)
            continue;
        fetched.readAt = now;
        QUrl url(source);
        if (url.scheme().compare(QLatin1String("webcal"), Qt::CaseInsensitive) == 0)
            url.setScheme(QStringLiteral("https"));
        QNetworkRequest request(url);
        request.setTransferTimeout(30000);
        QNetworkReply *reply = m_network->get(request);
        ++m_pending;
        connect(reply, &QNetworkReply::downloadProgress, reply, [reply](qint64 received, qint64) {
            if (received > kMaxBytes)
                reply->abort();
        });
        connect(reply, &QNetworkReply::finished, this, [this, reply, source, now] {
            reply->deleteLater();
            --m_pending;
            if (reply->error() != QNetworkReply::NoError) {
                store(source, nullptr, now);
                return;
            }
            const QByteArray ics = reply->readAll();
            store(source, &ics, now);
        });
    }
}

void Agendas::store(const QString &source, const QByteArray *ics, const QDateTime &now)
{
    if (!m_fetched.contains(source))
        return; // a agenda saiu enquanto era lida
    Fetched &fetched = m_fetched[source];
    fetched.readAt = now;
    const QDateTime from(QDate(now.date().year() - 1, 1, 1), QTime(0, 0), m_zone);
    const QDateTime to(QDate(now.date().year() + 2, 1, 1), QTime(0, 0), m_zone);
    const std::optional<IcsAgenda> agenda = ics ? readIcs(*ics, from, to, m_zone) : std::nullopt;
    const Status status = !ics ? Unreadable : agenda ? Read : NotIcs;
    if (!agenda) {
        if (status == fetched.status && fetched.entries.isEmpty())
            return;
        fetched.status = status;
        fetched.entries.clear();
    } else {
        if (fetched.status == Read && fetched.name == agenda->name && fetched.entries == agenda->entries)
            return;
        fetched.status = Read;
        fetched.name = agenda->name;
        fetched.entries = agenda->entries;
    }
    emit changed();
}

QList<Agendas::Row> Agendas::rows() const
{
    QList<Row> rows;
    for (const Agenda &agenda : m_agendas) {
        const Fetched fetched = m_fetched.value(agenda.source);
        Row row{agenda.source, agenda.color, fetched.name, fetched.status, int(fetched.entries.size())};
        if (row.name.isEmpty())
            row.name = isLink(agenda.source) ? QUrl(agenda.source).host() : QFileInfo(agenda.source).completeBaseName();
        rows << row;
    }
    return rows;
}

CalendarEntries Agendas::entries() const
{
    CalendarEntries entries;
    const QList<Row> names = rows();
    for (int i = 0; i < m_agendas.size(); ++i) {
        for (CalendarEntry entry : m_fetched.value(m_agendas[i].source).entries) {
            entry.color = m_agendas[i].color;
            entry.agenda = names[i].name;
            entries << entry;
        }
    }
    return entries;
}

QString Agendas::format(const QList<Agenda> &agendas)
{
    QStringList lines;
    for (const Agenda &agenda : agendas)
        lines << QStringLiteral("u\t%1\t%2").arg(agenda.color.name().mid(1).toUpper(), agenda.source);
    return lines.join(QLatin1Char('\n'));
}

QList<Agendas::Agenda> Agendas::parse(const QString &text)
{
    QList<Agenda> agendas;
    for (const QString &line : text.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        const QStringList parts = line.split(QLatin1Char('\t'));
        if (parts.size() == 3 && !parts[2].isEmpty())
            agendas << Agenda{parts[2], QColor(QLatin1Char('#') + parts[1])};
    }
    return agendas;
}

Agendas::AddError Agendas::addError(const QString &source, const QList<Agenda> &agendas)
{
    // Um link só por https: a agenda costuma levar um endereço secreto.
    const bool secure = source.startsWith(QLatin1String("https://"), Qt::CaseInsensitive)
        || source.startsWith(QLatin1String("webcal://"), Qt::CaseInsensitive);
    if (!secure && (source.contains(QLatin1String("://")) || !QFileInfo(source).isAbsolute()))
        return NotHttps;
    for (const Agenda &agenda : agendas)
        if (agenda.source == source)
            return AlreadyAdded;
    return agendas.size() >= kMaxAgendas ? TooMany : NoError;
}

QColor Agendas::nextColor(const QList<Agenda> &agendas)
{
    static const QRgb palette[] = {0x0A84FF, 0xFF9F0A, 0xBF5AF2, 0xFF375F, 0x64D2FF, 0xFFD60A, 0xAC8E68};
    return QColor(palette[agendas.size() % std::size(palette)]);
}
