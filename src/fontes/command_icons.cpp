#include "command_icons.h"

#include <QDir>
#include <QFileInfo>
#include <QIcon>
#include <QMimeDatabase>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>

namespace CommandIcons {

namespace {

QString firstOf(const QStringList &names, const std::function<bool(const QString &)> &hasIcon)
{
    for (const QString &name : names)
        if (!name.isEmpty() && hasIcon(name))
            return name;
    return {};
}

// Um arquivo ou pasta: o ícone do tipo.
QString ofFile(const QFileInfo &info, const std::function<bool(const QString &)> &hasIcon)
{
    const QMimeType type = QMimeDatabase().mimeTypeForFile(info);
    return firstOf({type.iconName(), type.genericIconName()}, hasIcon);
}

QString ofProgram(const QString &path, const std::function<bool(const QString &)> &hasIcon)
{
    const QFileInfo info(path);
    // O ícone de mesmo nome (firefox, gimp), senão o dos executáveis.
    return firstOf({info.completeBaseName(), info.fileName(), QStringLiteral("application-x-executable")}, hasIcon);
}

} // namespace

QString of(const QString &target, bool terminal, const std::function<bool(const QString &)> &hasIcon)
{
    if (terminal || target.isEmpty())
        return {};
    // Um link ou uma página (mod: o programa do protocolo): o navegador, para a web.
    static const QRegularExpression scheme(QStringLiteral("^([A-Za-z0-9+.-]{2,}):"));
    if (const QRegularExpressionMatch m = scheme.match(target); m.hasMatch()) {
        const QString name = m.captured(1).toLower();
        if (name == QLatin1String("http") || name == QLatin1String("https"))
            return firstOf({QStringLiteral("internet-web-browser"), QStringLiteral("text-html"), QStringLiteral("applications-internet")}, hasIcon);
        return {};
    }
    QString path = target;
    if (!QDir::isAbsolutePath(path) && path.contains(u'/'))
        path = QDir::home().filePath(path);
    // Um programa pelo nome ("notepad", "firefox"): o PATH.
    if (!QDir::isAbsolutePath(path)) {
        const QString found = QStandardPaths::findExecutable(path);
        return found.isEmpty() ? QString() : ofProgram(found, hasIcon);
    }
    const QFileInfo info(path);
    if (!info.exists())
        return {};
    if (info.isDir())
        return ofFile(info, hasIcon);
    if (info.suffix() == QLatin1String("desktop")) {
        const QSettings desktop(path, QSettings::IniFormat);
        const QString icon = desktop.value(QStringLiteral("Desktop Entry/Icon")).toString();
        // Um nome do tema ou um caminho que existe.
        return QDir::isAbsolutePath(icon) ? (QFileInfo::exists(icon) ? icon : QString()) : firstOf({icon}, hasIcon);
    }
    if (info.isExecutable())
        return ofProgram(path, hasIcon);
    return ofFile(info, hasIcon);
}

QString of(const QString &target, bool terminal)
{
    return of(target, terminal, [](const QString &name) { return QIcon::hasThemeIcon(name); });
}

} // namespace CommandIcons
