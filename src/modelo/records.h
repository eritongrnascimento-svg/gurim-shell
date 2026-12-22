// As listas do próprio usuário (anotações, tarefas) como o mod as guarda: uma entrada por
// linha, os campos separados por tabulação, com tabulações, quebras de linha e barras
// escapadas (mod: EscapeField, ParseRecords e RecordsText, 50905-50982).
#pragma once

#include <QDateTime>
#include <QList>
#include <QLocale>
#include <QString>
#include <QStringList>

namespace Records {

inline QString escape(const QString &text)
{
    QString escaped;
    for (QChar c : text) {
        if (c == u'\\')
            escaped += QStringLiteral("\\\\");
        else if (c == u'\n')
            escaped += QStringLiteral("\\n");
        else if (c == u'\t')
            escaped += QStringLiteral("\\t");
        else if (c != u'\r')
            escaped += c;
    }
    return escaped;
}

inline QString unescape(QStringView text)
{
    QString plain;
    for (qsizetype i = 0; i < text.size(); ++i) {
        if (text[i] == u'\\' && i + 1 < text.size()) {
            ++i;
            plain += text[i] == u'n' ? QChar(u'\n') : text[i] == u't' ? QChar(u'\t') : text[i];
        } else {
            plain += text[i];
        }
    }
    return plain;
}

// As entradas com `fields` campos; a última leva o resto da linha (mod: ParseRecords).
inline QList<QStringList> parse(const QString &text, int fields)
{
    QList<QStringList> records;
    for (QStringView line : QStringView(text).split(u'\n', Qt::SkipEmptyParts)) {
        QStringList record;
        qsizetype at = 0;
        while (record.size() + 1 < fields) {
            const qsizetype tab = line.indexOf(u'\t', at);
            if (tab < 0)
                break;
            record << unescape(line.mid(at, tab - at));
            at = tab + 1;
        }
        if (record.size() + 1 == fields) {
            record << unescape(line.mid(at));
            records << record;
        }
    }
    return records;
}

inline QString format(const QList<QStringList> &records)
{
    QString text;
    for (const QStringList &record : records) {
        QStringList escaped;
        for (const QString &field : record)
            escaped << escape(field);
        text += escaped.join(u'\t') + u'\n';
    }
    return text;
}

// "06/10/2026  17:38" no formato do idioma (mod: StampText, 50997); `stamp` em milissegundos.
inline QString stampText(const QLocale &locale, qint64 stamp)
{
    const QDateTime when = QDateTime::fromMSecsSinceEpoch(stamp);
    return locale.toString(when.date(), QLocale::ShortFormat) + u"  " + locale.toString(when.time(), QLocale::ShortFormat);
}

} // namespace Records
