#include "desktop_apps.h"

#include <QCollator>
#include <QDir>
#include <QDirIterator>
#include <QFileSystemWatcher>
#include <QTimer>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QLocale>
#include <QPointer>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QThreadPool>

#include <algorithm>

namespace {
// As chaves de um grupo (o [Desktop Entry], ou o de uma ação), com os valores sem os escapes do formato.
QHash<QString, QString> readEntry(const QString &path, const QString &group = QStringLiteral("[Desktop Entry]"))
{
    QHash<QString, QString> entry;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return entry;
    bool inEntry = false;
    for (const QByteArray &raw : file.readAll().split('\n')) {
        const QString line = QString::fromUtf8(raw).trimmed();
        if (line.isEmpty() || line.startsWith(u'#'))
            continue;
        if (line.startsWith(u'[')) {
            inEntry = line == group;
            continue;
        }
        const qsizetype eq = line.indexOf(u'=');
        if (!inEntry || eq <= 0)
            continue;
        QString value = line.mid(eq + 1).trimmed(), plain;
        for (qsizetype i = 0; i < value.size(); ++i) {
            if (value[i] == u'\\' && i + 1 < value.size()) {
                const QChar next = value[++i];
                plain += next == u's' ? u' ' : next == u'n' ? u'\n' : next == u't' ? u'\t' : next == u'r' ? u'\r' : next;
            } else {
                plain += value[i];
            }
        }
        // O primeiro vale, como no KConfig.
        entry.insert(line.left(eq).trimmed(), plain);
    }
    return entry;
}

// As chaves de uma língua, da mais exata para a menos: lang_COUNTRY@MOD, lang_COUNTRY, lang@MOD, lang.
QStringList localeKeys(const QString &locale)
{
    QString text = locale;
    const qsizetype dot = text.indexOf(u'.');
    QString modifier;
    const qsizetype at = text.indexOf(u'@');
    if (at >= 0) {
        modifier = text.mid(at + 1);
        text = text.left(at);
    }
    if (dot >= 0)
        text = text.left(dot);
    const QString lang = text.section(u'_', 0, 0), country = text.section(u'_', 1);
    QStringList keys;
    if (lang.isEmpty())
        return keys;
    if (!country.isEmpty() && !modifier.isEmpty())
        keys << lang + u'_' + country + u'@' + modifier;
    if (!country.isEmpty())
        keys << lang + u'_' + country;
    if (!modifier.isEmpty())
        keys << lang + u'@' + modifier;
    keys << lang;
    return keys;
}

QString localized(const QHash<QString, QString> &entry, const QString &key, const QStringList &locales)
{
    for (const QString &locale : locales)
        if (const QString value = entry.value(key + u'[' + locale + u']'); !value.isEmpty())
            return value;
    return entry.value(key);
}

bool isTrue(const QHash<QString, QString> &entry, const QString &key)
{
    return entry.value(key) == QLatin1String("true");
}

QStringList list(const QString &value)
{
    return value.split(u';', Qt::SkipEmptyParts);
}

QStringList steamLibraries(const QStringList &roots)
{
    QStringList libraries;
    QSet<QString> seen;
    const auto add = [&libraries, &seen](const QString &path) {
        const QFileInfo info(path);
        if (!info.isDir())
            return;
        const QString canonical = info.canonicalFilePath();
        const QString value = canonical.isEmpty() ? QDir::cleanPath(path) : canonical;
        if (!seen.contains(value)) {
            seen.insert(value);
            libraries << value;
        }
    };
    static const QRegularExpression pathEntry(QStringLiteral("\\\"path\\\"\\s+\\\"([^\\\"]+)\\\""));
    for (const QString &root : roots) {
        add(root);
        QString config;
        for (const QString &candidate : {QDir(root).filePath(QStringLiteral("config/libraryfolders.vdf")),
                                         QDir(root).filePath(QStringLiteral("steamapps/libraryfolders.vdf"))}) {
            QFile file(candidate);
            if (file.open(QIODevice::ReadOnly)) {
                config = QString::fromUtf8(file.readAll());
                break;
            }
        }
        auto matches = pathEntry.globalMatch(config);
        while (matches.hasNext()) {
            QString path = matches.next().captured(1);
            path.replace(QStringLiteral("\\\\"), QStringLiteral("\\"));
            add(path);
        }
    }
    return libraries;
}

QString vdfValue(const QString &text, const QString &key)
{
    const QRegularExpression expression(QStringLiteral("\\\"%1\\\"\\s+\\\"([^\\\"]*)\\\"").arg(key));
    return expression.match(text).captured(1);
}

QString desktopEscape(QString value)
{
    value.replace(u'\\', QStringLiteral("\\\\"));
    value.replace(u'\n', QStringLiteral("\\n"));
    value.replace(u'\r', QStringLiteral("\\r"));
    value.replace(u'\t', QStringLiteral("\\t"));
    return value;
}

bool isSteamTool(const QString &name, const QString &installDir)
{
    const QString n = name.trimmed().toCaseFolded();
    const QString d = installDir.trimmed().toCaseFolded();
    return n.startsWith(QLatin1String("proton ")) || n.startsWith(QLatin1String("steam linux runtime"))
        || n.startsWith(QLatin1String("steamworks common redistributables")) || n.startsWith(QLatin1String("steamvr"))
        || d.startsWith(QLatin1String("proton")) || d.startsWith(QLatin1String("steamlinuxruntime"))
        || d.startsWith(QLatin1String("steamworks")) || d.startsWith(QLatin1String("steamvr"));
}

bool isGeneratedSteamShortcut(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) && file.readAll().contains("X-Gurim-AutoGenerated=steam-manifest");
}

QString steamGameIcon(const DesktopApps::Options &options, const QString &appId)
{
    for (const QString &root : options.steamRoots) {
        const QString cache = QDir(root).filePath(QStringLiteral("appcache/librarycache"));
        const QString appCache = QDir(cache).filePath(appId);
        // O nome SHA-1 do clienticon do jogo fica ao lado da arte de biblioteca.
        static const QRegularExpression clientIcon(QStringLiteral("^[a-f0-9]{40}\\.(?:jpg|png)$"),
                                                   QRegularExpression::CaseInsensitiveOption);
        QDirIterator files(appCache, {QStringLiteral("*.jpg"), QStringLiteral("*.png")}, QDir::Files);
        while (files.hasNext()) {
            const QString candidate = files.next();
            if (clientIcon.match(QFileInfo(candidate).fileName()).hasMatch())
                return candidate;
        }
        for (const QString &relative : {QStringLiteral("library_600x900.jpg"), QStringLiteral("header.jpg"),
                                        QStringLiteral("library_header.jpg"), QStringLiteral("logo.png"),
                                        appId + QStringLiteral("_icon.jpg"), appId + QStringLiteral("_icon.png")}) {
            const QString candidate = QDir(appCache).filePath(relative);
            if (QFileInfo(candidate).isFile())
                return candidate;
        }
    }
    return QStringLiteral("steam");
}

void updateGeneratedSteamIcon(const QString &path, const QString &icon)
{
    if (icon.isEmpty() || icon == QLatin1String("steam") || !isGeneratedSteamShortcut(path))
        return;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return;
    QStringList lines = QString::fromUtf8(file.readAll()).split(u'\n');
    bool changed = false;
    for (QString &line : lines)
        if (line == QLatin1String("Icon=steam")) {
            line = QStringLiteral("Icon=") + desktopEscape(icon);
            changed = true;
            break;
        }
    if (!changed)
        return; // uma pessoa que trocou o ícone mantém a própria escolha
    QSaveFile updated(path);
    if (updated.open(QIODevice::WriteOnly)) {
        updated.write(lines.join(u'\n').toUtf8());
        updated.commit();
    }
}

void appendSteamGames(const DesktopApps::Options &options, QList<LauncherApp> &apps)
{
    if (options.steamShortcutDir.isEmpty())
        return;
    if (!QDir().mkpath(options.steamShortcutDir))
        return;
    static const QRegularExpression runGame(QStringLiteral("steam://rungameid/(\\d+)"), QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression appLaunch(QStringLiteral("\\bsteam\\s+(?:--?applaunch)\\s+(\\d+)"), QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression manifestName(QStringLiteral("^appmanifest_(\\d+)\\.acf$"));
    QSet<QString> knownIds;
    for (const LauncherApp &app : apps)
        if (const auto match = runGame.match(app.exec); match.hasMatch())
            knownIds.insert(match.captured(1));
        else if (const auto launchMatch = appLaunch.match(app.exec); launchMatch.hasMatch())
            knownIds.insert(launchMatch.captured(1));

    const QStringList libraries = steamLibraries(options.steamRoots);
    for (const QString &library : libraries) {
        const QString steamapps = QDir(library).filePath(QStringLiteral("steamapps"));
        QDirIterator manifests(steamapps, {QStringLiteral("appmanifest_*.acf")}, QDir::Files);
        while (manifests.hasNext()) {
            const QString manifestPath = manifests.next();
            const auto idMatch = manifestName.match(QFileInfo(manifestPath).fileName());
            if (!idMatch.hasMatch())
                continue;
            const QString appId = idMatch.captured(1);
            QFile manifest(manifestPath);
            if (!manifest.open(QIODevice::ReadOnly))
                continue;
            const QString contents = QString::fromUtf8(manifest.readAll());
            bool flagsOk = false;
            const int flags = vdfValue(contents, QStringLiteral("StateFlags")).toInt(&flagsOk);
            const QString name = vdfValue(contents, QStringLiteral("name")).trimmed();
            const QString installDir = vdfValue(contents, QStringLiteral("installdir")).trimmed();
            if (!flagsOk || !(flags & 4) || name.isEmpty()) // bit 2: instalado pela Steam
                continue;

            const QString shortcutPath = QDir(options.steamShortcutDir).filePath(QStringLiteral("steam-%1.desktop").arg(appId));
            if (isSteamTool(name, installDir)) {
                const bool removeShortcut = isGeneratedSteamShortcut(shortcutPath);
                for (qsizetype i = apps.size(); i > 0; --i) {
                    const LauncherApp &existing = apps.at(i - 1);
                    const auto gameMatch = runGame.match(existing.exec);
                    const auto launchMatch = appLaunch.match(existing.exec);
                    const QString existingId = gameMatch.hasMatch() ? gameMatch.captured(1)
                        : launchMatch.hasMatch() ? launchMatch.captured(1) : QString();
                    if (existingId == appId && isGeneratedSteamShortcut(existing.desktopPath))
                        apps.removeAt(i - 1);
                }
                if (removeShortcut)
                    QFile::remove(shortcutPath);
                knownIds.remove(appId);
                continue;
            }

            const QString icon = steamGameIcon(options, appId);
            if (knownIds.contains(appId)) {
                for (LauncherApp &existing : apps) {
                    const QString existingId = runGame.match(existing.exec).hasMatch()
                        ? runGame.match(existing.exec).captured(1) : appLaunch.match(existing.exec).captured(1);
                    if (existingId == appId && existing.icon == QLatin1String("steam") && isGeneratedSteamShortcut(existing.desktopPath)) {
                        updateGeneratedSteamIcon(existing.desktopPath, icon);
                        existing.icon = icon;
                        break;
                    }
                }
                continue;
            }

            const QFileInfo shortcutInfo(shortcutPath);
            if (shortcutInfo.exists()) {
                if (!isGeneratedSteamShortcut(shortcutPath))
                    continue; // preserva atalhos criados ou editados pela pessoa
            }
            if (!shortcutInfo.exists()) {
                QSaveFile shortcut(shortcutPath);
                if (!shortcut.open(QIODevice::WriteOnly))
                    continue;
                const QByteArray data = QStringLiteral("[Desktop Entry]\nType=Application\nName=%1\nIcon=%2\nExec=steam steam://rungameid/%3\nCategories=Game;\nX-Gurim-AutoGenerated=steam-manifest\n")
                                            .arg(desktopEscape(name), desktopEscape(icon), appId).toUtf8();
                if (!shortcut.write(data) || !shortcut.commit())
                    continue;
            }

            LauncherApp app;
            app.name = name;
            app.icon = icon;
            app.exec = QStringLiteral("steam steam://rungameid/%1").arg(appId);
            app.categories = QStringLiteral("Game;");
            app.desktopPath = shortcutPath;
            for (const QString &dir : options.dirs)
                if (shortcutPath.startsWith(QDir(dir).absolutePath() + QDir::separator())) {
                    app.id = QDir(dir).relativeFilePath(shortcutPath);
                    app.id.replace(u'/', u'-');
                    break;
                }
            if (app.id.isEmpty())
                app.id = QStringLiteral("steam-%1.desktop").arg(appId);
            apps.append(app);
            knownIds.insert(appId);
        }
    }
}

// Os argumentos do Exec com os códigos de campo resolvidos (Desktop Entry, "Exec key").
QStringList execArguments(const LauncherApp &app)
{
    QStringList out;
    for (const QString &arg : QProcess::splitCommand(app.exec)) {
        if (arg == QLatin1String("%i")) {
            if (!app.icon.isEmpty())
                out << QStringLiteral("--icon") << app.icon;
            continue;
        }
        QString text;
        bool dropped = false;
        for (qsizetype i = 0; i < arg.size(); ++i) {
            if (arg[i] != u'%' || i + 1 >= arg.size()) {
                text += arg[i];
                continue;
            }
            const QChar code = arg[++i];
            if (code == u'%')
                text += u'%';
            else if (code == u'c')
                text += app.name;
            else if (code == u'k')
                text += app.desktopPath;
            else if (QStringLiteral("fFuUdDnNvm").contains(code))
                dropped = dropped || arg.size() == 2;
        }
        if (!dropped)
            out << text;
    }
    return out;
}
} // namespace

DesktopApps::DesktopApps(Options options, QObject *parent)
    : QObject(parent)
    , m_options(std::move(options))
{
}

DesktopApps::Options DesktopApps::systemOptions()
{
    Options options;
    options.dirs = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    options.desktops = qEnvironmentVariable("XDG_CURRENT_DESKTOP").split(u':', Qt::SkipEmptyParts);
    options.locale = QLocale::system().name();
    const QString home = QDir::homePath();
    options.steamRoots = {QDir(home).filePath(QStringLiteral(".steam/steam")),
                          QDir(home).filePath(QStringLiteral(".local/share/Steam")),
                          QDir(home).filePath(QStringLiteral(".var/app/com.valvesoftware.Steam/.local/share/Steam")),
                          QDir(home).filePath(QStringLiteral(".var/app/com.valvesoftware.Steam/data/Steam"))};
    options.steamShortcutDir = QDir(QStandardPaths::writableLocation(QStandardPaths::ApplicationsLocation))
                                   .filePath(QStringLiteral("steam"));
    options.findExecutable = [](const QString &name) { return QStandardPaths::findExecutable(name); };
    return options;
}

QList<LauncherApp> DesktopApps::read(const Options &options)
{
    const auto find = [&options](const QString &name) {
        if (QFileInfo info(name); name.startsWith(u'/'))
            return info.isExecutable() && info.isFile() ? name : QString();
        return options.findExecutable ? options.findExecutable(name) : QString();
    };
    const QStringList locales = localeKeys(options.locale);
    QList<LauncherApp> apps;
    // Cada id vale uma vez: o da pasta mais importante, mesmo se ele estiver escondido (Hidden=true
    // apaga o do sistema).
    QSet<QString> seen;
    for (const QString &dir : options.dirs) {
        const QDir root(dir);
        QStringList files;
        for (QDirIterator it(dir, {QStringLiteral("*.desktop")}, QDir::Files, QDirIterator::Subdirectories); it.hasNext();)
            files << it.next();
        files.sort();
        for (const QString &path : files) {
            QString id = root.relativeFilePath(path);
            id.replace(u'/', u'-');
            if (seen.contains(id))
                continue;
            seen.insert(id);
            const QHash<QString, QString> entry = readEntry(path);
            if (entry.value(QStringLiteral("Type")) != QLatin1String("Application") || isTrue(entry, QStringLiteral("NoDisplay"))
                || isTrue(entry, QStringLiteral("Hidden")))
                continue;
            const QStringList only = list(entry.value(QStringLiteral("OnlyShowIn"))), not_ = list(entry.value(QStringLiteral("NotShowIn")));
            const auto inDesktop = [&options](const QStringList &names) {
                return std::any_of(names.begin(), names.end(), [&options](const QString &n) { return options.desktops.contains(n); });
            };
            if ((!only.isEmpty() && !inDesktop(only)) || inDesktop(not_))
                continue;
            if (const QString tryExec = entry.value(QStringLiteral("TryExec")); !tryExec.isEmpty() && find(tryExec).isEmpty())
                continue;
            LauncherApp app;
            app.id = id;
            app.name = localized(entry, QStringLiteral("Name"), locales);
            app.icon = localized(entry, QStringLiteral("Icon"), locales);
            app.exec = entry.value(QStringLiteral("Exec"));
            app.workDir = entry.value(QStringLiteral("Path"));
            app.desktopPath = path;
            app.terminal = isTrue(entry, QStringLiteral("Terminal"));
            app.wmClass = entry.value(QStringLiteral("StartupWMClass"));
            app.categories = entry.value(QStringLiteral("Categories"));
            // As ações (Actions=a;b;), cada uma com o nome na língua do usuário; sem nome, fica de fora.
            for (const QString &id : entry.value(QStringLiteral("Actions")).split(u';', Qt::SkipEmptyParts)) {
                const QString name = localized(readEntry(path, QStringLiteral("[Desktop Action %1]").arg(id.trimmed())),
                                               QStringLiteral("Name"), locales);
                if (!name.isEmpty() && app.actions.size() < 8)
                    app.actions.append({id.trimmed(), name});
            }
            // Sem Exec só vale o DBusActivatable: o KIO ativa o app pelo D-Bus, como o menu do Plasma.
            if (app.name.isEmpty() || (app.exec.isEmpty() && !isTrue(entry, QStringLiteral("DBusActivatable"))))
                continue;
            // O botão da pasta: o programa do Exec num caminho local (o do Flatpak, que é só o `flatpak`, não).
            if (!entry.contains(QStringLiteral("X-Flatpak")))
                if (const QStringList args = execArguments(app); !args.isEmpty())
                    app.file = find(args.first());
            apps.append(app);
        }
    }
    appendSteamGames(options, apps);
    QCollator collator{QLocale(options.locale)};
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    collator.setIgnorePunctuation(false);
    // shortcut: o acento só desempata (o mod o ignora, NORM_IGNORENONSPACE); o QCollator não tem
    // como ignorá-lo, e na ordem comum de letras o resultado é o mesmo.
    std::stable_sort(apps.begin(), apps.end(), [&collator](const LauncherApp &a, const LauncherApp &b) {
        return collator.compare(a.name, b.name) < 0;
    });
    return apps;
}

void DesktopApps::watch()
{
    if (m_watcher)
        return;
    m_watcher = new QFileSystemWatcher(this);
    m_settle = new QTimer(this);
    m_settle->setSingleShot(true);
    // O apt troca vários arquivos seguidos: lê uma vez só, quando as mudanças param.
    m_settle->setInterval(2000);
    connect(m_settle, &QTimer::timeout, this, &DesktopApps::readAsync);
    const auto watchDirs = [this] {
        for (const QString &dir : m_options.dirs) {
            if (!QFileInfo(dir).isDir())
                continue;
            QStringList dirs{dir};
            for (QDirIterator it(dir, QDir::Dirs | QDir::NoDotAndDotDot, QDirIterator::Subdirectories); it.hasNext();)
                dirs << it.next();
            for (const QString &d : dirs)
                if (!m_watcher->directories().contains(d))
                    m_watcher->addPath(d);
        }
        for (const QString &root : m_options.steamRoots) {
            for (const QString &dir : {QDir(root).filePath(QStringLiteral("config"))})
                if (QFileInfo(dir).isDir() && !m_watcher->directories().contains(dir))
                    m_watcher->addPath(dir);
        }
        for (const QString &library : steamLibraries(m_options.steamRoots)) {
            const QString dir = QDir(library).filePath(QStringLiteral("steamapps"));
            if (QFileInfo(dir).isDir() && !m_watcher->directories().contains(dir))
                m_watcher->addPath(dir);
        }
    };
    watchDirs();
    connect(m_watcher, &QFileSystemWatcher::directoryChanged, this, [this, watchDirs] {
        watchDirs(); // uma subpasta nova (raro) também passa a ser observada
        m_settle->start();
    });
}

void DesktopApps::readAsync()
{
    QThreadPool::globalInstance()->start([self = QPointer(this), options = m_options] {
        const QList<LauncherApp> apps = read(options);
        if (self)
            QMetaObject::invokeMethod(self.data(), [self, apps] {
                if (self)
                    emit self->listed(apps);
            }, Qt::QueuedConnection);
    });
}

QStringList DesktopApps::command(const LauncherApp &app, const QString &terminal)
{
    QStringList args = execArguments(app);
    if (app.terminal && !args.isEmpty())
        args = QStringList{terminal, QStringLiteral("-e")} + args;
    return args;
}

bool DesktopApps::startAction(const LauncherApp &app, const QString &action, ProcessLauncher &launcher)
{
    return launcher.openAppAction(app.desktopPath, action);
}

bool DesktopApps::start(const LauncherApp &app, ProcessLauncher &launcher)
{
    // Pelo .desktop, não pelo Exec montado: o KIO cuida dos códigos de campo, do terminal, da
    // pasta (Path) e do escopo do systemd.
    return launcher.openApp(app.desktopPath);
}
