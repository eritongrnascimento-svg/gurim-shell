#include "dock_model.h"

#include <QFileInfo>

#include "molas/dock_motion.h"
#include "text_search.h"

#include <QHash>
#include <QStandardPaths>
#include <algorithm>

// O botão dos apps, no clique direito: não é um app nem a lixeira.
static const QString kAppsButton = QStringLiteral("botaoDosApps");

namespace {
bool same(const QString &a, const QString &b)
{
    return !a.isEmpty() && a.compare(b, Qt::CaseInsensitive) == 0;
}
const QLatin1String kDesktop(".desktop");
const QLatin1String kOverview("gurim-visao-geral.desktop");
}

DockModel::DockModel(QObject *parent)
    : QObject(parent)
{
    m_launchTimer.setSingleShot(true);
    m_launchTimer.setInterval(int(molas::kDockLaunchWaitGroups * molas::kDockBounceGroupSeconds * 1000));
    connect(&m_launchTimer, &QTimer::timeout, this, &DockModel::expireLaunches);
}

void DockModel::expireLaunches()
{
    if (m_launching.isEmpty())
        return;
    m_launching.clear();
    emit launchingChanged();
}

// Aplica uma mudança no que entra e avisa só se o que a dock mostra mudou.
template <typename Change> void DockModel::change(Change apply)
{
    const QList<Entry> before = entries();
    const QString activeBefore = m_activeId;
    const bool known = m_windowsKnown;
    // As janelas de antes, e se pediam atenção: uma janela que já existia não é um app abrindo, mesmo
    // que o ícone dela mude (a lista de apps chegou, a área de trabalho trocou).
    QHash<QString, bool> windowsBefore;
    for (const AppWindow &window : m_windows)
        windowsBefore.insert(window.id, window.attention);
    apply();
    const QList<Entry> after = entries();
    if (after != before || m_activeId != activeBefore) {
        emit itemsChanged();
        emit menuChanged();
    }
    // Os pulos, depois de a dock já ter o ícone: o app que abriu e o que passou a pedir atenção. Os
    // apps que já estavam abertos quando a dock chegou não pulam.
    for (const Entry &entry : after) {
        if (entry.separator || entry.windows.isEmpty())
            continue;
        bool opened = true, asks = false;
        for (const AppWindow &window : entry.windows) {
            opened = opened && !windowsBefore.contains(window.id);
            asks = asks || (window.attention && !windowsBefore.value(window.id));
        }
        if (opened) {
            if (m_launching.removeAll(entry.app.id) > 0) {
                emit bounceSettled(entry.app.id);
                if (m_launching.isEmpty())
                    emit launchingChanged();
            } else if (m_look.bounce && known)
                emit bounceRequested(entry.app.id, 1);
        }
        if (asks && known)
            emit attentionRequested(entry.app.id);
    }
}

void DockModel::setOn(bool on)
{
    if (on == m_on)
        return;
    m_on = on;
    emit onChanged();
}

void DockModel::setApps(const QList<LauncherApp> &apps)
{
    // Visão geral é um controle da sessão. NoDisplay mantém o atalho fora
    // dos lançadores. Só a dock o resolve, pelo arquivo do pacote.
    QList<LauncherApp> available = apps;
    const QString overviewPath = QStringLiteral("/usr/share/gurim-desktop/ocultar/applications/gurim-visao-geral.desktop");
    if (qEnvironmentVariable("XDG_CURRENT_DESKTOP").split(QLatin1Char(':')).contains(QStringLiteral("Gurim"))
        && QFileInfo::exists(overviewPath)
        && std::none_of(available.cbegin(), available.cend(), [](const LauncherApp &app) { return app.id == kOverview; })) {
        LauncherApp overview;
        overview.id = kOverview;
        overview.name = tr("Visão geral");
        overview.icon = QStringLiteral("gurim-visao-geral");
        overview.desktopPath = overviewPath;
        available.append(overview);
    }
    if (available == m_apps)
        return;
    change([&] { m_apps = available; });
    emit menuChanged(); // a grade de apps mostra a lista nova
    emit favoritesChanged();
}

void DockModel::setBarItemsText(const QString &text)
{
    const QStringList asked = text.split(QLatin1Char(','), Qt::SkipEmptyParts);
    QStringList items;
    for (const QString &key : kBarItems)
        if (asked.contains(key))
            items << key;
    if (items == m_barItems)
        return;
    m_barItems = items;
    emit barItemsChanged();
}

void DockModel::toggleBarItem(const QString &key)
{
    if (!kBarItems.contains(key))
        return;
    QStringList items = m_barItems;
    if (!items.removeAll(key))
        items << key;
    QStringList ordered;
    for (const QString &known : kBarItems)
        if (items.contains(known))
            ordered << known;
    emit barItemsRequested(ordered.join(QLatin1Char(',')));
}

void DockModel::setPinnedText(const QString &text)
{
    if (text != m_pinnedText)
        change([&] { m_pinnedText = text; });
    if (m_favoritesText == kInitialPins)
        emit favoritesChanged();
}

void DockModel::setInitialPins(const QStringList &ids)
{
    if (ids != m_initialPins)
        change([&] { m_initialPins = ids; });
    if (m_favoritesText == kInitialPins)
        emit favoritesChanged();
}

void DockModel::setWindows(const QList<AppWindow> &windows, const QString &activeId)
{
    if (windows != m_windows || activeId != m_activeId)
        change([&] {
            m_windows = windows;
            m_activeId = activeId;
        });
    m_windowsKnown = true;
}

void DockModel::forgetWindows()
{
    setWindows({}, QString());
    m_windowsKnown = false;
}

void DockModel::setLauncher(bool shown)
{
    if (shown != m_launcher)
        change([&] { m_launcher = shown; });
}

QVariantList DockModel::appsMatching(const QString &query) const
{
    // Gurim OS: pela qualidade do encontro (nome igual, começo, começo de palavra, dentro, iniciais) e,
    // sem o nome, pelo programa que o app abre ("dolphin" acha "Gerenciador de arquivos").
    QList<std::pair<int, const LauncherApp *>> found;
    for (const LauncherApp &app : m_apps) {
        if (app.id == kOverview)
            continue;
        int rank = TextSearch::score(app.name, query);
        if (rank < 0 && !app.file.isEmpty()) {
            const int byProgram = TextSearch::score(QFileInfo(app.file).fileName(), query);
            if (byProgram >= 0 && byProgram <= 1)
                rank = 5;
        }
        if (rank >= 0)
            found.push_back({rank, &app});
    }
    std::stable_sort(found.begin(), found.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
    QVariantList list;
    for (const auto &[rank, item] : std::as_const(found)) {
        const LauncherApp &app = *item;
            list << QVariantMap{{QStringLiteral("id"), app.id}, {QStringLiteral("name"), app.name}, {QStringLiteral("icon"), app.icon},
                                // para as pastas automáticas da grade (desenho/pastas.js)
                                {QStringLiteral("exec"), app.exec}, {QStringLiteral("path"), app.desktopPath},
                                {QStringLiteral("categories"), app.categories},
                                {QStringLiteral("folder"), m_gridFolders.value(app.id)}};
    }
    return list;
}

void DockModel::startApp(const QString &id)
{
    for (const LauncherApp &app : m_apps) {
        if (app.id == id) {
            if (m_start)
                m_start(app);
            return;
        }
    }
}

void DockModel::setTrash(bool shown, bool full)
{
    if (shown != m_trash || full != m_trashFull)
        change([&] {
            m_trash = shown;
            m_trashFull = full;
        });
}

void DockModel::setTrashState(bool asking, bool canEmpty)
{
    if (asking == m_trashAsking && canEmpty == m_trashCanEmpty)
        return;
    m_trashAsking = asking;
    m_trashCanEmpty = canEmpty;
    emit menuChanged();
}

QVariantList DockModel::menu(const QString &id) const
{
    const auto entry = [](const char *id, const QString &text, bool enabled = true, bool stays = false) {
        return QVariantMap{{QStringLiteral("id"), QLatin1String(id)}, {QStringLiteral("text"), text},
                           {QStringLiteral("enabled"), enabled}, {QStringLiteral("stays"), stays}};
    };
    QVariantList list;
    const std::optional<Entry> item = id == kTrash ? std::nullopt : entryOf(id);
    if (item) {
        const bool real = !item->app.desktopPath.isEmpty(); // de um .desktop, não feito da janela
        if (real) {
            list << entry("new", tr("Nova janela"));
            for (const LauncherAction &action : item->app.actions)
                list << QVariantMap{{QStringLiteral("id"), QStringLiteral("action:") + action.id}, {QStringLiteral("text"), action.name},
                                    {QStringLiteral("enabled"), true}, {QStringLiteral("stays"), false}};
            list << entry("", QString());
            list << (pinned().contains(id) ? entry("unpin", tr("Desafixar da dock")) : entry("pin", tr("Fixar na dock")));
            if (m_look.appMenu)
                list << entry("favorite", favorites().contains(id) ? tr("Tirar dos favoritos") : tr("Pôr nos favoritos"));
            // Gurim OS: o que mais se faz com um atalho (quem executa é o aplicativo: appCommandRequested).
            list << entry("desktop", tr("Adicionar à área de trabalho"));
            if (!item->app.file.isEmpty())
                list << entry("folder", tr("Abrir a pasta do programa"));
            list << entry("shortcut", tr("Mostrar o atalho no Dolphin"));
            // Só com o editor de menus do KDE instalado (o Gurim OS não o traz).
            if (!QStandardPaths::findExecutable(QStringLiteral("kmenuedit")).isEmpty())
                list << entry("edit", tr("Editar o atalho"));
            list << entry("properties", tr("Propriedades"));
            list << entry("tofolder", tr("Mover para a pasta…"));
            if (m_gridFolders.contains(id))
                list << entry("outfolder", tr("Tirar da pasta “%1”").arg(m_gridFolders.value(id)));
            list << entry("", QString());
            list << entry("uninstall", tr("Desinstalar…"));
        }
        if (!item->windows.isEmpty())
            list << entry("close", item->windows.size() > 1 ? tr("Fechar todas as janelas") : tr("Fechar"));
    }
    if (id.startsWith(QLatin1String("arquivo:"))) {
        list << entry("fopen", tr("Abrir"));
        list << entry("ffolder", tr("Abrir a pasta"));
        list << entry("fcopy", tr("Copiar o caminho"));
        list << entry("fprops", tr("Propriedades"));
        return list;
    }
    if (id.startsWith(QLatin1String("pasta:")) && m_gridFolders.values().contains(id.mid(6))) {
        list << entry("frename", tr("Renomear a pasta…"));
        list << entry("fundo", tr("Desfazer a pasta"));
        return list;
    }
    // O clique direito no botão dos apps: a troca entre o menu e a grade.
    if (id == kAppsButton) {
        list << (m_look.appMenu ? entry("usegrid", tr("Usar a grade em tela cheia")) : entry("usemenu", tr("Usar o menu de apps")));
        return list;
    }
    if (id == kTrash && m_trash) {
        list << entry("open", tr("Abrir a lixeira"));
        // Como no painel da lixeira da pílula: o primeiro clique pergunta, o segundo esvazia.
        list << entry("empty", m_trashAsking ? tr("Clique de novo para esvaziar") : tr("Esvaziar a lixeira"), m_trashCanEmpty,
                      !m_trashAsking);
    }
    return list;
}

QVariantList DockModel::windowMenu(const QString &id) const
{
    QVariantList list;
    if (const std::optional<Entry> item = entryOf(id))
        for (const AppWindow &window : item->windows)
            list << QVariantMap{{QStringLiteral("id"), QStringLiteral("window:") + window.id},
                                {QStringLiteral("text"), window.title.isEmpty() ? item->app.name : window.title},
                                {QStringLiteral("enabled"), true}, {QStringLiteral("stays"), false}};
    return list;
}

QString DockModel::itemIdForWindow(const QString &windowId) const
{
    for (const Entry &entry : entries())
        for (const AppWindow &window : entry.windows)
            if (window.id == windowId)
                return entry.app.id;
    return {};
}

std::optional<DockModel::Entry> DockModel::entryOf(const QString &id) const
{
    for (const Entry &entry : entries())
        if (!entry.separator && !entry.trash && !entry.launcher && entry.app.id == id)
            return entry;
    // A grade de apps também usa o menu de contexto para apps que ainda não estão fixados.
    // Para eles, as ações do .desktop e Fixar na dock continuam disponíveis.
    for (const LauncherApp &app : m_apps)
        if (app.id == id)
            return Entry{app, false, {}};
    return std::nullopt;
}

void DockModel::setPins(const QStringList &ids)
{
    const QString text = ids.join(QLatin1Char('\n'));
    if (text == m_pinnedText)
        return;
    setPinnedText(text);
    emit pinsChanged(text);
}

void DockModel::pin(const QString &id)
{
    QStringList ids = pinned();
    if (id.isEmpty() || ids.contains(id))
        return;
    setPins(ids << id);
}

void DockModel::unpin(const QString &id)
{
    QStringList ids = pinned();
    if (ids.removeAll(id) > 0)
        setPins(ids);
}

void DockModel::setFavoritesText(const QString &text)
{
    if (text == m_favoritesText)
        return;
    m_favoritesText = text;
    emit favoritesChanged();
    emit menuChanged();
}

QStringList DockModel::favorites() const
{
    if (m_favoritesText != kInitialPins) {
        QStringList ids;
        for (const QString &id : m_favoritesText.split(QLatin1Char('\n'), Qt::SkipEmptyParts))
            if (!ids.contains(id))
                ids << id;
        return ids;
    }
    // Quem nunca mexeu: os fixados da dock e depois os apps de sempre, só os instalados, até encher as
    // três linhas do menu.
    static const QStringList kUsual = {
        QStringLiteral("io.github.gurim.Files.desktop"), QStringLiteral("google-chrome.desktop"), QStringLiteral("firefox.desktop"),
        QStringLiteral("steam.desktop"), QStringLiteral("lume-store.desktop"), QStringLiteral("io.github.gurim.Terminal.desktop"),
        QStringLiteral("io.github.gurim.Player.desktop"), QStringLiteral("io.github.gurim.Fotos.desktop"),
        QStringLiteral("io.github.gurim.Captura.desktop"), QStringLiteral("io.github.gurim.Agenda.desktop"),
        QStringLiteral("io.github.gurim.NotePad.desktop"), QStringLiteral("io.github.gurim.Notes.desktop"),
        QStringLiteral("io.github.gurim.Calculadora.desktop"), QStringLiteral("io.github.gurim.PDF.desktop"),
        QStringLiteral("io.github.gurim.Camera.desktop"), QStringLiteral("io.github.gurim.Archive.desktop"),
        QStringLiteral("io.github.gurim.Effects.desktop"), QStringLiteral("gurim-gpu.desktop"),
        QStringLiteral("io.github.gurim.Monitor.desktop"), QStringLiteral("gurim-jogos.desktop"),
        QStringLiteral("io.github.gurim.Smart.desktop"), QStringLiteral("gurim-update.desktop"),
        QStringLiteral("gurim-layout.desktop"), QStringLiteral("gurim-welcome.desktop"), QStringLiteral("systemsettings.desktop")};
    QStringList ids;
    for (const QString &id : pinned() + kUsual) {
        const bool installed = std::any_of(m_apps.begin(), m_apps.end(), [&id](const LauncherApp &app) { return app.id == id; });
        if (installed && id != kOverview && !ids.contains(id) && ids.size() < 24)
            ids << id;
    }
    return ids;
}

QVariantList DockModel::favoriteApps() const
{
    QVariantList list;
    for (const QString &id : favorites())
        for (const LauncherApp &app : m_apps)
            if (app.id == id) {
                list << QVariantMap{{QStringLiteral("id"), app.id}, {QStringLiteral("name"), app.name}, {QStringLiteral("icon"), app.icon}};
                break;
            }
    return list;
}

void DockModel::setFavorites(const QStringList &ids)
{
    // Vazio, uma linha em branco: "nenhum favorito" não é o mesmo que "nunca mexeu".
    const QString text = ids.isEmpty() ? QStringLiteral("\n") : ids.join(QLatin1Char('\n'));
    if (text == m_favoritesText)
        return;
    setFavoritesText(text);
    emit favoritesRequested(text);
}

void DockModel::requestAppMenu(bool on)
{
    if (on == m_look.appMenu)
        return;
    DockLook look = m_look;
    look.appMenu = on;
    setLook(look);
    emit appMenuRequested(on);
}

void DockModel::requestAppMenuWidgets(bool on)
{
    if (on == m_look.appMenuWidgets)
        return;
    DockLook look = m_look;
    look.appMenuWidgets = on;
    setLook(look);
    emit appMenuWidgetsRequested(on);
}

void DockModel::moveFavorite(const QString &id, int to)
{
    // Como movePin: os que não estão instalados não contam na posição e ficam guardados no fim.
    QStringList shown, hidden;
    for (const QString &favorite : favorites()) {
        const bool installed = std::any_of(m_apps.begin(), m_apps.end(), [&favorite](const LauncherApp &app) { return app.id == favorite; });
        (installed ? shown : hidden) << favorite;
    }
    const qsizetype from = shown.indexOf(id);
    if (from < 0)
        return;
    shown.move(from, std::clamp<qsizetype>(to, 0, shown.size() - 1));
    setFavorites(shown + hidden);
}

void DockModel::toggleFavorite(const QString &id)
{
    QStringList ids = favorites();
    if (ids.removeAll(id) == 0)
        ids << id;
    setFavorites(ids);
}

void DockModel::movePin(const QString &id, int to)
{
    // Os fixados à mostra, na ordem; os guardados que não estão instalados vão para o fim da lista.
    const QStringList all = pinned();
    QStringList shown, hidden;
    for (const QString &pin : all) {
        const bool installed = std::any_of(m_apps.begin(), m_apps.end(), [&pin](const LauncherApp &app) { return app.id == pin; });
        (installed ? shown : hidden) << pin;
    }
    const qsizetype from = shown.indexOf(id);
    if (from < 0)
        return;
    shown.move(from, std::clamp<qsizetype>(to, 0, shown.size() - 1));
    setPins(shown + hidden);
}

void DockModel::dropOnTrash(const QList<QUrl> &urls)
{
    QList<QUrl> files;
    for (const QUrl &url : urls)
        if (url.isLocalFile() && !files.contains(url))
            files << url;
    if (m_trash && !files.isEmpty())
        emit trashDropRequested(files);
}

void DockModel::runMenu(const QString &id, const QString &entry)
{
    if (id == kAppsButton) {
        requestAppMenu(entry == QLatin1String("usemenu"));
        return;
    }
    if (id.startsWith(QLatin1String("arquivo:"))) {
        fileCommand(entry, id.mid(8));
        return;
    }
    if (id.startsWith(QLatin1String("pasta:"))) {
        if (entry == QLatin1String("fundo"))
            renameFolder(id.mid(6), QString());
        else if (entry == QLatin1String("frename"))
            emit folderNameRequested(id);
        return;
    }
    if (const std::optional<Entry> item = id == kTrash ? std::nullopt : entryOf(id)) {
        if (entry == QLatin1String("new")) {
            if (m_start && !item->app.desktopPath.isEmpty())
                m_start(item->app);
        } else if (entry.startsWith(QLatin1String("action:"))) {
            if (m_startAction)
                m_startAction(item->app, entry.mid(7));
        } else if (entry == QLatin1String("pin")) {
            if (!item->app.desktopPath.isEmpty())
                pin(id);
        } else if (entry == QLatin1String("unpin")) {
            unpin(id);
        } else if (entry == QLatin1String("favorite")) {
            toggleFavorite(id);
        } else if (entry == QLatin1String("tofolder")) {
            emit folderNameRequested(id);
        } else if (entry == QLatin1String("outfolder")) {
            moveToFolder(id, QString());
        } else if (entry == QLatin1String("desktop") || entry == QLatin1String("folder") || entry == QLatin1String("shortcut")
                   || entry == QLatin1String("edit") || entry == QLatin1String("properties") || entry == QLatin1String("uninstall")) {
            if (!item->app.desktopPath.isEmpty())
                emit appCommandRequested(entry, item->app.desktopPath, item->app.file);
        } else if (entry == QLatin1String("close")) {
            for (const AppWindow &window : item->windows)
                emit closeRequested(window.id);
        } else if (entry.startsWith(QLatin1String("window:"))) {
            for (const AppWindow &window : item->windows)
                if (window.id == entry.mid(7))
                    emit activateRequested(window.id);
        }
        return;
    }
    if (id == kTrash && m_trash) {
        if (entry == QLatin1String("open"))
            emit trashOpenRequested();
        else if (entry == QLatin1String("empty") && m_trashCanEmpty)
            emit trashEmptyClicked();
    }
}

void DockModel::setCurrentDesktopOnly(bool only)
{
    if (only != m_currentDesktopOnly)
        change([&] { m_currentDesktopOnly = only; });
}

QStringList DockModel::pinned() const
{
    if (m_pinnedText == kInitialPins)
        return m_initialPins;
    QStringList ids;
    for (const QString &line : m_pinnedText.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        const QString id = line.trimmed();
        if (!id.isEmpty() && !ids.contains(id))
            ids << id;
    }
    return ids;
}

void DockModel::setLook(const DockLook &look)
{
    if (look == m_look)
        return;
    const bool separator = look.separator != m_look.separator;
    m_look = look;
    emit lookChanged();
    if (separator)
        emit itemsChanged();
}

void DockModel::setBlurAvailable(bool available)
{
    if (available == m_blurAvailable)
        return;
    m_blurAvailable = available;
    emit lookChanged();
}

// O app de uma janela: o .desktop com o nome que a janela declara; senão o que diz ter janelas dessa
// classe (StartupWMClass); senão o .desktop com o nome da classe. Nulo se nenhum casa.
const LauncherApp *DockModel::appOf(const AppWindow &window) const
{
    for (const LauncherApp &app : m_apps)
        if (same(app.id, window.appId + kDesktop))
            return &app;
    for (const LauncherApp &app : m_apps)
        if (same(app.wmClass, window.windowClass) || same(app.wmClass, window.appId))
            return &app;
    for (const LauncherApp &app : m_apps)
        if (same(app.id, window.windowClass + kDesktop))
            return &app;
    return nullptr;
}

// Os fixados na ordem guardada (o que foi desinstalado some sem sair da lista guardada), a linha, e os
// outros apps abertos, na ordem em que o KWin dá as janelas.
QList<DockModel::Entry> DockModel::entries() const
{
    QList<Entry> list;
    for (const QString &id : pinned()) {
        for (const LauncherApp &app : m_apps) {
            if (app.id == id) {
                list << Entry{app, false, {}};
                break;
            }
        }
    }
    const int pinnedCount = list.size();
    for (const AppWindow &window : m_windows) {
        if (m_currentDesktopOnly && !window.onCurrentDesktop)
            continue;
        LauncherApp app;
        if (const LauncherApp *found = appOf(window)) {
            app = *found;
        } else {
            // Sem .desktop: um ícone feito da janela, com o nome que ela declara (o tema de ícones
            // costuma ter um com esse nome; senão, a inicial).
            const QString name = window.appId.isEmpty() ? window.windowClass : window.appId;
            app.id = QStringLiteral("window:") + name.toLower();
            app.name = window.windowClass.isEmpty() ? window.title : window.windowClass;
            app.icon = name;
        }
        auto entry = std::find_if(list.begin(), list.end(), [&app](const Entry &e) { return e.app.id == app.id; });
        if (entry == list.end()) {
            list << Entry{app, false, {}};
            entry = list.end() - 1;
        }
        entry->windows << window;
    }
    if (m_look.separator && pinnedCount > 0 && list.size() > pinnedCount)
        list.insert(pinnedCount, Entry{{}, true, {}});
    if (m_launcher) {
        // No começo, antes de uma linha.
        if (m_look.separator && !list.isEmpty())
            list.prepend(Entry{{}, true, {}});
        LauncherApp launcher;
        launcher.id = kLauncher;
        launcher.name = QStringLiteral("GurimPad");
        launcher.icon = QStringLiteral("gurim-logo");
        Entry first{launcher, false, {}};
        first.launcher = true;
        list.prepend(first);
    }
    if (m_trash) {
        // No fim, depois de uma linha, como no macOS.
        if (m_look.separator && !list.isEmpty())
            list << Entry{{}, true, {}};
        LauncherApp trash;
        trash.id = kTrash;
        trash.name = tr("Lixeira");
        trash.icon = m_trashFull ? QStringLiteral("user-trash-full") : QStringLiteral("user-trash");
        list << Entry{trash, false, {}, true};
    }
    return list;
}

QVariantList DockModel::items() const
{
    QVariantList list;
    const QStringList pins = pinned();
    for (const Entry &entry : entries()) {
        if (entry.separator) {
            list << QVariantMap{{QStringLiteral("kind"), QStringLiteral("separator")}};
            continue;
        }
        bool active = false, attention = false;
        for (const AppWindow &window : entry.windows) {
            active = active || window.id == m_activeId;
            attention = attention || window.attention;
        }
        list << QVariantMap{{QStringLiteral("kind"), entry.trash ? QStringLiteral("trash")
                                                      : entry.launcher ? QStringLiteral("launcher") : QStringLiteral("app")},
                            {QStringLiteral("id"), entry.app.id},
                            {QStringLiteral("name"), entry.app.name},
                            {QStringLiteral("icon"), entry.app.icon},
                            {QStringLiteral("open"), !entry.windows.isEmpty()},
                            {QStringLiteral("windows"), entry.windows.size()},
                            {QStringLiteral("pinned"), !entry.trash && !entry.launcher && pins.contains(entry.app.id)},
                            {QStringLiteral("active"), active},
                            {QStringLiteral("attention"), attention}};
    }
    return list;
}

void DockModel::click(int index)
{
    const QList<Entry> list = entries();
    if (index < 0 || index >= list.size() || list.at(index).separator)
        return;
    const Entry &entry = list.at(index);
    if (entry.trash) {
        emit trashOpenRequested();
        return;
    }
    if (entry.launcher)
        return; // a grade abre por cima da dock: quem a abre é o desenho
    // A Visão geral alterna um estado do compositor. Não há janela para
    // encerrar a espera de abertura nem motivo para segurar a dock.
    if (entry.app.id == kOverview) {
        if (m_start)
            m_start(entry.app);
        return;
    }
    if (entry.windows.isEmpty()) {
        // Pula até abrir (mod: OnDockPressed e kLaunchWaitBounceGroups).
        if (m_start && m_start(entry.app)) {
            const bool was = launching();
            if (!m_launching.contains(entry.app.id))
                m_launching << entry.app.id;
            m_launchTimer.start();
            if (!was)
                emit launchingChanged();
            if (m_look.bounce)
                emit bounceRequested(entry.app.id, molas::kDockLaunchWaitGroups);
        }
        return;
    }
    for (const AppWindow &window : entry.windows) {
        if (window.id == m_activeId) {
            emit minimizeRequested(window.id);
            return;
        }
    }
    // A primeira janela à mostra na área de trabalho atual; senão a primeira (o KWin a restaura e
    // vai até a área dela). Qual, entre várias, é escolha da lista de janelas (issue 06 da dock).
    for (const AppWindow &window : entry.windows) {
        if (!window.minimized && window.onCurrentDesktop) {
            emit activateRequested(window.id);
            return;
        }
    }
    emit activateRequested(entry.windows.first().id);
}


void DockModel::activateOpenWindow(int index)
{
    const QList<Entry> list = entries();
    if (index < 0 || index >= list.size())
        return;
    const Entry &entry = list.at(index);
    if (entry.separator || entry.launcher || entry.trash || entry.windows.isEmpty())
        return;
    for (const AppWindow &window : entry.windows) {
        if (!window.minimized && window.onCurrentDesktop) {
            emit activateRequested(window.id);
            return;
        }
    }
    emit activateRequested(entry.windows.first().id);
}


void DockModel::newWindow(int index)
{
    const QList<Entry> list = entries();
    // Uma janela sem .desktop não tem o que abrir de novo.
    if (index < 0 || index >= list.size() || list.at(index).separator || list.at(index).app.desktopPath.isEmpty() || !m_start)
        return;
    m_start(list.at(index).app);
}

// Gurim OS: a grade de apps (modo de agrupar e as pastas do usuário).
void DockModel::setGroupMode(const QString &mode)
{
    const QString m = mode == QLatin1String("categoria") ? mode : QStringLiteral("auto");
    if (m == m_groupMode)
        return;
    m_groupMode = m;
    ++m_gridFoldersVersion;
    emit gridFoldersChanged();
}

void DockModel::requestGroupMode(const QString &mode)
{
    setGroupMode(mode);
    emit groupModeRequested(m_groupMode);
}

QString DockModel::gridFoldersText() const
{
    QStringList lines;
    for (auto it = m_gridFolders.cbegin(); it != m_gridFolders.cend(); ++it)
        lines << it.key() + QLatin1Char('\t') + it.value();
    lines.sort();
    return lines.join(QLatin1Char('\n'));
}

void DockModel::setGridFoldersText(const QString &text)
{
    QHash<QString, QString> folders;
    for (const QString &line : text.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        const qsizetype tab = line.indexOf(QLatin1Char('\t'));
        if (tab > 0 && !line.mid(tab + 1).trimmed().isEmpty())
            folders.insert(line.left(tab), line.mid(tab + 1).trimmed());
    }
    if (folders == m_gridFolders)
        return;
    m_gridFolders = folders;
    ++m_gridFoldersVersion;
    emit gridFoldersChanged();
    emit menuChanged();
}

void DockModel::moveToFolder(const QString &id, const QString &folder)
{
    const QString name = folder.trimmed().left(40);
    if (name.isEmpty())
        m_gridFolders.remove(id);
    else
        m_gridFolders.insert(id, name);
    ++m_gridFoldersVersion;
    emit gridFoldersChanged();
    emit menuChanged();
    emit gridFoldersRequested(gridFoldersText());
}

void DockModel::renameFolder(const QString &folder, const QString &name)
{
    const QString novo = name.trimmed().left(40);
    for (auto it = m_gridFolders.begin(); it != m_gridFolders.end();) {
        if (it.value() == folder) {
            if (novo.isEmpty()) {
                it = m_gridFolders.erase(it);
                continue;
            }
            it.value() = novo;
        }
        ++it;
    }
    ++m_gridFoldersVersion;
    emit gridFoldersChanged();
    emit menuChanged();
    emit gridFoldersRequested(gridFoldersText());
}

QStringList DockModel::userFolders() const
{
    QStringList names = m_gridFolders.values();
    names.removeDuplicates();
    names.sort(Qt::CaseInsensitive);
    return names;
}

void DockModel::fileCommand(const QString &command, const QString &path)
{
    emit appCommandRequested(command, path, path);
}
