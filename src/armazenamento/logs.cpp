#include "armazenamento/logs.h"

#include "armazenamento/monitors.h"
#include "armazenamento/settings_store.h"

#include <QClipboard>
#include <QDateTime>
#include <QDir>
#include <QGuiApplication>
#include <QMutex>
#include <QSaveFile>
#include <QSysInfo>

namespace {

QMutex s_mutex;
QStringList s_lines;
QtMessageHandler s_previous = nullptr;

void keepLine(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    static const char *const kTypes[] = {"debug", "warning", "critical", "fatal", "info"};
    {
        QMutexLocker lock(&s_mutex);
        s_lines.append(QStringLiteral("%1 %2: %3")
                           .arg(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss.zzz")),
                                QLatin1String(kTypes[qBound(0, int(type), 4)]), message));
        if (s_lines.size() > Logs::kKept)
            s_lines.removeFirst();
    }
    if (s_previous)
        s_previous(type, context, message);
}

} // namespace

void Logs::keep()
{
    QMutexLocker lock(&s_mutex);
    if (!s_previous)
        s_previous = qInstallMessageHandler(keepLine);
}

QStringList Logs::kept()
{
    QMutexLocker lock(&s_mutex);
    return s_lines;
}

Logs::Logs(SettingsStore *store, Monitors *monitors, const QStringList &keys, QObject *parent)
    : QObject(parent), m_store(store), m_monitors(monitors), m_keys(keys)
{
}

QString Logs::text() const
{
    QString text = QStringLiteral("Ilha " ILHA_VERSION "\n");
    text += QStringLiteral("%1, kernel %2, Qt %3, %4\n")
                .arg(QSysInfo::prettyProductName(), QSysInfo::kernelVersion(), QString::fromLatin1(qVersion()),
                     qEnvironmentVariable("XDG_SESSION_TYPE", QStringLiteral("?")));
    text += QStringLiteral("Monitors %1, islands %2\n\n")
                .arg(m_monitors ? m_monitors->screens().size() : 0)
                .arg(m_monitors ? m_monitors->islands().size() : 0);
    text += QStringLiteral("Settings\n");
    for (const QString &key : m_keys)
        text += QStringLiteral("%1=%2\n").arg(key, m_store->value(key).toString());
    text += QStringLiteral("\nLast lines logged\n") + kept().join(QLatin1Char('\n'));
    // A pasta pessoal vira ~: o nome de usuário não vai junto num relato de defeito.
    return text.replace(QDir::homePath(), QStringLiteral("~"));
}

void Logs::copy()
{
    QGuiApplication::clipboard()->setText(text());
    setStatus(tr("copiado"));
}

bool Logs::save(const QUrl &file)
{
    QSaveFile out(file.toLocalFile());
    const bool saved = out.open(QIODevice::WriteOnly) && out.write(text().toUtf8()) >= 0 && out.commit();
    setStatus(saved ? tr("salvo") : tr("não foi possível salvar"));
    return saved;
}

void Logs::setStatus(const QString &status)
{
    m_status = status;
    emit statusChanged();
}
