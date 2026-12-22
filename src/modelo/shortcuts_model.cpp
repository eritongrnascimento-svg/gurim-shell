#include "shortcuts_model.h"

#include "records.h"
#include "text_search.h"

#include <QDateTime>
#include <QFile>
#include <QHash>
#include <QKeySequence>

#include <algorithm>

namespace {
bool matches(const QString &text, const QString &query)
{
    return TextSearch::matches(text, query);
}
} // namespace

void ShortcutsModel::setText(const QString &text)
{
    if (text == this->text())
        return;
    m_shortcuts.clear();
    for (const QStringList &r : Records::parse(text, 3))
        m_shortcuts.append({r[0].toLongLong(), r[1], r[2]});
    emit changed();
}

QString ShortcutsModel::text() const
{
    QList<QStringList> records;
    for (const Shortcut &s : m_shortcuts)
        records.append({QString::number(s.id), s.keys, s.description});
    return Records::format(records);
}

QVariantList ShortcutsModel::shortcuts() const
{
    return shown(QString());
}

QVariantList ShortcutsModel::shown(const QString &filter) const
{
    QVariantList list;
    for (const Shortcut &s : m_shortcuts)
        if (filter.isEmpty() || matches(s.keys + u' ' + s.description, filter))
            list.append(QVariantMap{{QStringLiteral("id"), double(s.id)},
                                    {QStringLiteral("keys"), s.keys},
                                    {QStringLiteral("description"), s.description}});
    return list;
}

qint64 ShortcutsModel::newId() const
{
    // O instante é o id (mod: NowStamp); dois no mesmo milissegundo não se confundem.
    qint64 id = QDateTime::currentMSecsSinceEpoch();
    for (const Shortcut &s : m_shortcuts)
        id = std::max(id, s.id + 1);
    return id;
}

void ShortcutsModel::store()
{
    emit changed();
    emit edited();
}

void ShortcutsModel::add(const QString &keys, const QString &description)
{
    if (keys.isEmpty() || m_shortcuts.size() >= kMaxShortcuts)
        return;
    m_shortcuts.append({newId(), keys, description});
    store();
}

void ShortcutsModel::change(double id, const QString &keys, const QString &description)
{
    if (keys.isEmpty())
        return;
    for (Shortcut &s : m_shortcuts)
        if (s.id == qint64(id)) {
            s.keys = keys;
            s.description = description;
            store();
        }
}

void ShortcutsModel::remove(double id)
{
    if (m_shortcuts.removeIf([id](const Shortcut &s) { return s.id == qint64(id); }))
        store();
}

void ShortcutsModel::clearImportStatus()
{
    if (m_importStatus.isEmpty())
        return;
    m_importStatus.clear();
    emit importStatusChanged();
}

void ShortcutsModel::importFile(const QUrl &file)
{
    QFile f(file.toLocalFile());
    if (!f.open(QIODevice::ReadOnly))
        return; // mod: nada lido, nada muda (54272)
    QByteArray bytes = f.read(256 * 1024);
    QString text;
    // UTF-16 com a marca, ou UTF-8 com ou sem ela (mod: ReadTextFile, 54180).
    if (bytes.startsWith("\xFF\xFE"))
        text = QString::fromUtf16(reinterpret_cast<const char16_t *>(bytes.constData() + 2), (bytes.size() - 2) / 2);
    else
        text = QString::fromUtf8(bytes.startsWith("\xEF\xBB\xBF") ? bytes.mid(3) : bytes);
    addFound(parseFile(text));
}

void ShortcutsModel::importFromPlasma()
{
    if (m_importing)
        return;
    m_importing = true;
    emit importStatusChanged();
    emit importRequested();
}

void ShortcutsModel::addFound(const QList<QStringList> &found, bool ok)
{
    m_importing = false;
    if (!ok) {
        m_importStatus = tr("Os atalhos do Plasma não responderam");
        emit importStatusChanged();
        return;
    }
    // Os novos (não as mesmas teclas e palavras de novo).
    int added = 0;
    for (const QStringList &f : found) {
        const bool known = std::any_of(m_shortcuts.begin(), m_shortcuts.end(), [&](const Shortcut &s) {
            return s.keys == f.value(0) && s.description == f.value(1);
        });
        if (!known && !f.value(0).isEmpty() && m_shortcuts.size() < kMaxShortcuts) {
            m_shortcuts.append({newId(), f.value(0), f.value(1)});
            ++added;
        }
    }
    store();
    m_importStatus = QString::number(added) + tr(" atalhos importados");
    emit importStatusChanged();
}

QString ShortcutsModel::keyName(int key) const
{
    switch (key) {
    case Qt::Key_Meta:
    case Qt::Key_Super_L:
    case Qt::Key_Super_R:
        return QStringLiteral("Meta"); // o Win do mod
    case Qt::Key_Control:
        return QStringLiteral("Ctrl");
    case Qt::Key_Alt:
    case Qt::Key_AltGr:
        return QStringLiteral("Alt");
    case Qt::Key_Shift:
        return QStringLiteral("Shift");
    case Qt::Key_Left:
        return QStringLiteral("←");
    case Qt::Key_Right:
        return QStringLiteral("→");
    case Qt::Key_Up:
        return QStringLiteral("↑");
    case Qt::Key_Down:
        return QStringLiteral("↓");
    case Qt::Key_Space:
        return tr("Espaço");
    case Qt::Key_Return:
    case Qt::Key_Enter:
        return QStringLiteral("Enter");
    case Qt::Key_Tab:
    case Qt::Key_Backtab:
        return QStringLiteral("Tab");
    case Qt::Key_Escape:
        return QStringLiteral("Esc");
    default:
        break;
    }
    if ((key >= Qt::Key_0 && key <= Qt::Key_9) || (key >= Qt::Key_A && key <= Qt::Key_Z))
        return QString(QChar(key));
    if (key >= Qt::Key_F1 && key <= Qt::Key_F35)
        return QStringLiteral("F%1").arg(key - Qt::Key_F1 + 1);
    // As demais pelo nome que o Qt lhes dá (o GetKeyNameText do mod).
    const QString name = QKeySequence(key).toString(QKeySequence::NativeText);
    return name.isEmpty() ? QStringLiteral("0x%1").arg(key, 2, 16, QLatin1Char('0')).toUpper() : name;
}

QString ShortcutsModel::tidyWritten(const QString &keys)
{
    QString tidy;
    for (qsizetype i = 0; i < keys.size(); ++i) {
        const QChar c = keys[i];
        const bool nearPlus = c == u' ' && ((i + 1 < keys.size() && keys[i + 1] == u'+') || tidy.endsWith(u'+'));
        if (!nearPlus)
            tidy += c;
    }
    while (tidy.endsWith(u' '))
        tidy.chop(1);
    return tidy;
}

QString ShortcutsModel::tidyKeys(const QString &keys)
{
    static const QHash<QString, QString> kNames{
        {QStringLiteral("alt"), QStringLiteral("Alt")},       {QStringLiteral("ctrl"), QStringLiteral("Ctrl")},
        {QStringLiteral("control"), QStringLiteral("Ctrl")},  {QStringLiteral("shift"), QStringLiteral("Shift")},
        // O Win do mod é o Meta do Plasma.
        {QStringLiteral("win"), QStringLiteral("Meta")},      {QStringLiteral("lwin"), QStringLiteral("Meta")},
        {QStringLiteral("rwin"), QStringLiteral("Meta")},     {QStringLiteral("super"), QStringLiteral("Meta")},
        {QStringLiteral("meta"), QStringLiteral("Meta")},
        {QStringLiteral("return"), QStringLiteral("Enter")},  {QStringLiteral("enter"), QStringLiteral("Enter")},
        {QStringLiteral("left"), QStringLiteral("←")},        {QStringLiteral("right"), QStringLiteral("→")},
        {QStringLiteral("up"), QStringLiteral("↑")},          {QStringLiteral("down"), QStringLiteral("↓")},
        {QStringLiteral("space"), QStringLiteral("Space")},   {QStringLiteral("tab"), QStringLiteral("Tab")},
        {QStringLiteral("escape"), QStringLiteral("Esc")},    {QStringLiteral("esc"), QStringLiteral("Esc")},
        {QStringLiteral("oem_1"), QStringLiteral(";")},       {QStringLiteral("oem_2"), QStringLiteral("/")},
        {QStringLiteral("oem_3"), QStringLiteral("`")},       {QStringLiteral("oem_4"), QStringLiteral("[")},
        {QStringLiteral("oem_5"), QStringLiteral("\\")},      {QStringLiteral("oem_6"), QStringLiteral("]")},
        {QStringLiteral("oem_7"), QStringLiteral("'")},       {QStringLiteral("oem_plus"), QStringLiteral("Plus")},
        {QStringLiteral("oem_minus"), QStringLiteral("-")},   {QStringLiteral("oem_comma"), QStringLiteral("Comma")},
        {QStringLiteral("oem_period"), QStringLiteral(".")}};
    QStringList tidy;
    for (const QString &part : keys.split(u'+')) {
        QString key = part.trimmed();
        if (key.isEmpty())
            continue;
        const auto named = kNames.constFind(key.toLower());
        if (named != kNames.cend())
            key = *named;
        else
            key[0] = key[0].toUpper();
        tidy << key;
    }
    return tidy.join(u'+');
}

QList<QStringList> ShortcutsModel::parseFile(const QString &text)
{
    QList<QStringList> found;
    for (QString line : text.split(u'\n')) {
        while (line.endsWith(u'\r') || line.endsWith(u' '))
            line.chop(1);
        qsizetype start = 0;
        while (start < line.size() && (line[start] == u' ' || line[start] == u'\t'))
            ++start;
        // "#" começa um comentário, "." uma opção, "[" um modo.
        if (start == line.size() || line[start] == u'#' || line[start] == u'.' || line[start] == u'[')
            continue;
        const qsizetype colon = line.indexOf(u':', start);
        if (colon < 0 || colon == start)
            continue;
        const QString keys = tidyKeys(line.mid(start, colon - start));
        QString what = line.mid(colon + 1);
        if (const qsizetype comment = what.indexOf(QStringLiteral(" #")); comment >= 0)
            what.truncate(comment);
        qsizetype whatStart = 0;
        while (whatStart < what.size() && (what[whatStart] == u' ' || what[whatStart] == u'\t'))
            ++whatStart;
        what = what.mid(whatStart);
        // As teclas são palavras curtas unidas por "+".
        if (keys.isEmpty() || keys.size() > 60 || what.isEmpty() || keys.contains(u' '))
            continue;
        found.append({keys, what.left(200)});
    }
    return found;
}
