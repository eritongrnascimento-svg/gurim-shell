#include "notes_model.h"

#include "records.h"

#include <algorithm>

namespace {
// A marca de um tópico, no começo da linha (mod: kTopicMark, 51274).
const QString kTopicMark = QStringLiteral("• ");

// Onde começa a linha do cursor (mod: LineStart, 51441).
qsizetype lineStart(const QString &text, qsizetype caret)
{
    return caret > 0 ? text.lastIndexOf(u'\n', caret - 1) + 1 : 0;
}
} // namespace

void NotesModel::setText(const QString &text)
{
    if (text == this->text())
        return;
    m_notes.clear();
    // (Até 100 anotações, como o mod lê; mod: Load, 51481.)
    for (const QStringList &r : Records::parse(text, 3))
        if (m_notes.size() < kMaxNotes)
            m_notes.append({r[0].toLongLong(), r[1].toLongLong(), r[2]});
    emit changed();
}

QString NotesModel::text() const
{
    QList<QStringList> records;
    for (const Note &n : m_notes)
        records.append({QString::number(n.id), QString::number(n.stamp), n.text});
    return Records::format(records);
}

void NotesModel::setLocale(const QLocale &locale)
{
    m_locale = locale;
    emit changed();
}

QVariantList NotesModel::notes() const
{
    QVariantList list;
    for (const Note &n : m_notes) {
        list.append(QVariantMap{{QStringLiteral("id"), double(n.id)},
                                {QStringLiteral("when"), Records::stampText(m_locale, n.stamp)},
                                {QStringLiteral("text"), n.text}});
    }
    return list;
}

void NotesModel::setDraft(const QString &text)
{
    const QString clipped = text.left(kMaxLength);
    if (clipped == m_draft)
        return;
    m_draft = clipped;
    emit draftChanged();
}

void NotesModel::setEditing(qint64 id, const QString &draft)
{
    m_editing = id;
    m_draft = draft;
    emit draftChanged();
}

void NotesModel::commit()
{
    if (m_draft.trimmed().isEmpty())
        return;
    const qint64 now = m_now.toMSecsSinceEpoch();
    if (m_editing) {
        for (Note &n : m_notes)
            if (n.id == m_editing) {
                n.text = m_draft;
                n.stamp = now;
            }
    } else {
        if (m_notes.size() >= kMaxNotes)
            m_notes.removeLast();
        // O instante é o id (mod: NowStamp); dois no mesmo milissegundo não se confundem.
        qint64 id = now;
        for (const Note &n : m_notes)
            id = std::max(id, n.id + 1);
        m_notes.prepend({id, now, m_draft});
    }
    setEditing(0, QString());
    store();
}

void NotesModel::edit(double id)
{
    for (const Note &n : m_notes)
        if (n.id == qint64(id))
            setEditing(n.id, n.text);
}

void NotesModel::stopEditing()
{
    setEditing(0, QString());
}

void NotesModel::remove(double id)
{
    if (m_editing == qint64(id))
        stopEditing();
    if (m_notes.removeIf([id](const Note &n) { return n.id == qint64(id); }))
        store();
}

void NotesModel::copy(double id)
{
    for (const Note &n : m_notes)
        if (n.id == qint64(id))
            emit copyRequested(n.text);
}

void NotesModel::store()
{
    emit changed();
    emit edited();
}

QVariantList NotesModel::toggleTopic(const QString &text, int caret)
{
    QString t = text;
    const qsizetype start = lineStart(t, caret);
    if (QStringView(t).mid(start).startsWith(kTopicMark)) {
        t.remove(start, kTopicMark.size());
        return {t, int(caret >= start + kTopicMark.size() ? caret - kTopicMark.size() : start)};
    }
    if (t.size() + kTopicMark.size() > kMaxLength)
        return {t, caret};
    t.insert(start, kTopicMark);
    return {t, int(caret + kTopicMark.size())};
}

QVariantList NotesModel::newLine(const QString &text, int caret)
{
    QString t = text;
    const qsizetype start = lineStart(t, caret);
    const qsizetype afterMark = start + kTopicMark.size();
    const bool topic = QStringView(t).mid(start).startsWith(kTopicMark);
    // Enter num tópico vazio acaba com os tópicos.
    if (topic && caret == afterMark && (afterMark == t.size() || t[afterMark] == u'\n')) {
        t.remove(start, kTopicMark.size());
        return {t, int(start)};
    }
    const QString inserted = topic ? u'\n' + kTopicMark : QStringLiteral("\n");
    if (t.size() + inserted.size() > kMaxLength)
        return {t, caret};
    t.insert(caret, inserted);
    return {t, int(caret + inserted.size())};
}
