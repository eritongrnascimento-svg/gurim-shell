#include "menu_global.h"

#include <KDesktopFile>
#include <KWayland/Client/connection_thread.h>
#include <KWayland/Client/plasmawindowmanagement.h>
#include <KWayland/Client/registry.h>

#include <QCoreApplication>
#include <QDBusArgument>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusVariant>
#include <QDateTime>
#include <QProcess>
#include <QStandardPaths>

#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <tuple>
#include <xcb/xcb.h>

namespace {
const QString kRegistrar = QStringLiteral("com.canonical.AppMenu.Registrar");
const QString kRegistrarPath = QStringLiteral("/com/canonical/AppMenu/Registrar");
const QString kMenu = QStringLiteral("com.canonical.dbusmenu");
constexpr int kMaxDepth = 12;
// Abaixo disso os ids são do servidor X (a raiz, por exemplo); os apps Wayland registram 1, 2, 3...
constexpr uint kFirstClientId = 0x200000;
// O XWayland pode saber da janela ativa um pouco depois do compositor: novas consultas, em ms.
constexpr int kX11Retries[] = {80, 250, 600};

// O rótulo sem o '_' que marca a tecla ("__" é um '_' de verdade).
QString withoutMnemonic(const QString &label)
{
    QString out;
    for (qsizetype i = 0; i < label.size(); ++i) {
        if (label[i] != QLatin1Char('_'))
            out += label[i];
        else if (i + 1 < label.size() && label[i + 1] == QLatin1Char('_'))
            out += label[++i];
    }
    return out;
}

// O atalho do DBusMenu (aas: [["Control", "N"]]) como o Plasma o escreve: "Ctrl+N".
QString shortcutText(const QVariant &value)
{
    if (!value.canConvert<QDBusArgument>())
        return {};
    const QDBusArgument arg = value.value<QDBusArgument>();
    QStringList first;
    arg.beginArray();
    while (!arg.atEnd()) {
        QStringList keys;
        arg >> keys;
        if (first.isEmpty())
            first = keys;
    }
    arg.endArray();
    for (QString &key : first) {
        if (key == QLatin1String("Control"))
            key = QStringLiteral("Ctrl");
        else if (key.size() == 1)
            key = key.toUpper();
    }
    return first.join(QLatin1Char('+'));
}

// Uma linha de GetLayout, (ia{sv}av), com os filhos; falso se ela é escondida.
bool readEntry(const QDBusArgument &arg, QVariantMap &entry, int depth)
{
    int id = 0;
    QVariantMap props;
    QVariantList children;
    arg.beginStructure();
    arg >> id >> props;
    arg.beginArray();
    while (!arg.atEnd()) {
        QDBusVariant value;
        arg >> value;
        const QVariant child = value.variant();
        QVariantMap read;
        if (depth < kMaxDepth && child.canConvert<QDBusArgument>() && readEntry(child.value<QDBusArgument>(), read, depth + 1))
            children.append(read);
    }
    arg.endArray();
    arg.endStructure();
    auto text = [&props](const char *key) { return props.value(QLatin1String(key)).toString(); };
    entry.insert(QStringLiteral("id"), id);
    entry.insert(QStringLiteral("label"), withoutMnemonic(text("label")));
    entry.insert(QStringLiteral("separator"), text("type") == QLatin1String("separator"));
    entry.insert(QStringLiteral("enabled"), props.value(QStringLiteral("enabled"), true).toBool());
    entry.insert(QStringLiteral("toggle"), text("toggle-type") == QLatin1String("checkmark") ? 1
                                         : text("toggle-type") == QLatin1String("radio")     ? 2 : 0);
    entry.insert(QStringLiteral("checked"), props.value(QStringLiteral("toggle-state")).toInt() == 1);
    entry.insert(QStringLiteral("submenu"), text("children-display") == QLatin1String("submenu") || !children.isEmpty());
    entry.insert(QStringLiteral("shortcut"), shortcutText(props.value(QStringLiteral("shortcut"))));
    entry.insert(QStringLiteral("children"), children);
    return props.value(QStringLiteral("visible"), true).toBool();
}

// O nome do app pelo .desktop do appId (o do idioma do usuário); sem ele, o fim do appId.
QString nameOfApp(const QString &appId, const QString &title)
{
    if (appId.isEmpty())
        return title;
    QString id = appId;
    if (id.endsWith(QLatin1String(".desktop")))
        id.chop(8);
    const QString path = QStandardPaths::locate(QStandardPaths::GenericDataLocation,
                                                QStringLiteral("applications/") + id + QStringLiteral(".desktop"));
    if (!path.isEmpty()) {
        const QString name = KDesktopFile(path).readName();
        if (!name.isEmpty())
            return name;
    }
    QString last = id.section(QLatin1Char('.'), -1);
    if (!last.isEmpty())
        last[0] = last[0].toUpper();
    return last;
}

// Grava na janela X11 onde está o menu dela, como o kded do Plasma: o KWin lê estas propriedades e avisa
// pelo PlasmaWindowManagement, o mesmo caminho das janelas Wayland. Vazio: apaga. A conexão dura só a
// chamada (são raras): uma conexão aberta impediria o KWin de encerrar o XWayland ocioso.
void writeX11Menu(uint windowId, const QString &service, const QString &path)
{
    if (windowId < kFirstClientId || qEnvironmentVariableIsEmpty("DISPLAY"))
        return;
    xcb_connection_t *x = xcb_connect(nullptr, nullptr);
    if (!xcb_connection_has_error(x)) {
        const std::pair<QByteArray, QByteArray> values[] = {
            {"_KDE_NET_WM_APPMENU_SERVICE_NAME", service.toUtf8()},
            {"_KDE_NET_WM_APPMENU_OBJECT_PATH", path.toUtf8()},
        };
        for (const auto &[name, value] : values) {
            xcb_intern_atom_reply_t *atom = xcb_intern_atom_reply(x, xcb_intern_atom(x, false, name.size(), name.constData()), nullptr);
            if (!atom)
                break;
            const xcb_void_cookie_t cookie = value.isEmpty()
                ? xcb_delete_property_checked(x, windowId, atom->atom)
                : xcb_change_property_checked(x, XCB_PROP_MODE_REPLACE, windowId, atom->atom, XCB_ATOM_STRING, 8,
                                              value.size(), value.constData());
            std::free(atom);
            // A janela pode já ter fechado: o erro só diz isso.
            std::free(xcb_request_check(x, cookie));
        }
    }
    xcb_disconnect(x);
}

// Um valor de 32 bits de uma propriedade da janela; 0 se não existe.
uint readX11Number(xcb_connection_t *x, xcb_window_t window, const QByteArray &name, xcb_atom_t type)
{
    uint value = 0;
    xcb_intern_atom_reply_t *atom = xcb_intern_atom_reply(x, xcb_intern_atom(x, true, name.size(), name.constData()), nullptr);
    if (atom && atom->atom != XCB_ATOM_NONE) {
        xcb_get_property_reply_t *reply =
            xcb_get_property_reply(x, xcb_get_property(x, false, window, atom->atom, type, 0, 1), nullptr);
        if (reply && reply->format == 32 && xcb_get_property_value_length(reply) == 4)
            value = *static_cast<const uint32_t *>(xcb_get_property_value(reply));
        std::free(reply);
    }
    std::free(atom);
    return value;
}

// A janela X11 ativa e o processo dela (0 sem _NET_WM_PID). A conexão dura só a consulta, como acima.
std::pair<uint, uint> readActiveX11Window()
{
    std::pair<uint, uint> found{0, 0};
    if (qEnvironmentVariableIsEmpty("DISPLAY"))
        return found;
    int number = 0;
    xcb_connection_t *x = xcb_connect(nullptr, &number);
    if (!xcb_connection_has_error(x)) {
        xcb_screen_iterator_t screen = xcb_setup_roots_iterator(xcb_get_setup(x));
        for (; screen.rem && number > 0; --number)
            xcb_screen_next(&screen);
        if (screen.rem)
            found.first = readX11Number(x, screen.data->root, "_NET_ACTIVE_WINDOW", XCB_ATOM_WINDOW);
        if (found.first >= kFirstClientId)
            found.second = readX11Number(x, found.first, "_NET_WM_PID", XCB_ATOM_CARDINAL);
    }
    xcb_disconnect(x);
    return found;
}
} // namespace

AppMenuRegistrar::AppMenuRegistrar(QObject *parent)
    : QObject(parent)
{
    // O app que fecha ou cai sem se despedir sai do registro com as janelas dele.
    m_owners.setWatchMode(QDBusServiceWatcher::WatchForUnregistration);
    m_owners.setConnection(QDBusConnection::sessionBus());
    connect(&m_owners, &QDBusServiceWatcher::serviceUnregistered, this, [this](const QString &service) {
        m_owners.removeWatchedService(service);
        m_windows.removeIf([&service](const auto &entry) { return entry.value().first == service; });
    });
}

void AppMenuRegistrar::changed()
{
    if (m_onChange)
        m_onChange();
}

bool AppMenuRegistrar::hasX11Windows() const
{
    return std::any_of(m_windows.keyBegin(), m_windows.keyEnd(), [](uint id) { return id >= kFirstClientId; });
}

uint AppMenuRegistrar::activeX11Window(uint pid) const
{
    if (!hasX11Windows())
        return 0; // sem app X11 com menu, o XWayland ocioso nem é chamado
    const auto [window, owner] = readActiveX11Window();
    // O processo confere que é a mesma janela: logo após a troca de foco, a resposta pode ser a anterior.
    return window >= kFirstClientId && owner == pid && m_windows.contains(window) ? window : 0;
}

void AppMenuRegistrar::RegisterWindow(uint windowId, const QDBusObjectPath &menuObjectPath)
{
    const QString service = calledFromDBus() ? message().service() : QString();
    m_windows.insert(windowId, {service, menuObjectPath.path()});
    if (!service.isEmpty() && !m_owners.watchedServices().contains(service))
        m_owners.addWatchedService(service);
    writeX11Menu(windowId, service, menuObjectPath.path());
    if (windowId >= kFirstClientId)
        changed();
}

void AppMenuRegistrar::UnregisterWindow(uint windowId)
{
    if (m_windows.remove(windowId)) {
        writeX11Menu(windowId, {}, {});
        if (windowId >= kFirstClientId)
            changed();
    }
}

QString AppMenuRegistrar::GetMenuForWindow(uint windowId, QDBusObjectPath &menuObjectPath)
{
    const auto it = m_windows.constFind(windowId);
    if (it == m_windows.constEnd()) {
        menuObjectPath = QDBusObjectPath(QStringLiteral("/"));
        return {};
    }
    menuObjectPath = QDBusObjectPath(it->second);
    return it->first;
}

GlobalMenu::GlobalMenu(QObject *parent)
    : QObject(parent)
    , m_bus(QDBusConnection::sessionBus())
{
    m_fetchTimer.setSingleShot(true);
    m_fetchTimer.setInterval(30); // as mudanças do menu chegam em rajadas: uma leitura só
    connect(&m_fetchTimer, &QTimer::timeout, this, &GlobalMenu::fetch);
    m_x11Timer.setSingleShot(true);
    connect(&m_x11Timer, &QTimer::timeout, this, &GlobalMenu::readWindow);
    m_registrar.m_onChange = [this] {
        if (m_enabled)
            readAgain();
    };
}

GlobalMenu::~GlobalMenu()
{
    // Sem avisos ao sair: a janela do menu aberto já foi desfeita, e o aviso de "fechou" chegava a ela
    // (a Ilha caía ao sair, em QWindow::setVisible).
    blockSignals(true);
    setEnabled(false);
}

void GlobalMenu::setEnabled(bool on)
{
    if (on == m_enabled)
        return;
    m_enabled = on;
    if (on) {
        // Outro dono (o kded, com o applet de menu do Plasma) já serve aos apps: fica com ele.
        if (!m_bus.interface()->isServiceRegistered(kRegistrar)) {
            m_bus.registerObject(kRegistrarPath, &m_registrar, QDBusConnection::ExportAllSlots);
            m_ownsName = m_bus.registerService(kRegistrar);
            if (!m_ownsName)
                m_bus.unregisterObject(kRegistrarPath);
        }
        setupWayland();
        if (m_management)
            follow(m_management->activeWindow());
    } else {
        if (m_ownsName) {
            m_bus.unregisterService(kRegistrar);
            m_bus.unregisterObject(kRegistrarPath);
            m_ownsName = false;
        }
        follow(nullptr);
        close();
    }
    emit enabledChanged();
}

void GlobalMenu::setupWayland()
{
    if (m_registry)
        return;
    m_connection = KWayland::Client::ConnectionThread::fromApplication(this);
    if (!m_connection)
        return; // só no Wayland
    m_registry = new KWayland::Client::Registry(this);
    m_registry->create(m_connection);
    connect(m_registry, &KWayland::Client::Registry::plasmaWindowManagementAnnounced, this, [this](quint32 name, quint32 version) {
        m_management = m_registry->createPlasmaWindowManagement(name, version, this);
        connect(m_management, &KWayland::Client::PlasmaWindowManagement::activeWindowChanged, this, [this] {
            if (m_enabled)
                follow(m_management->activeWindow());
        });
    });
    m_registry->setup();
    m_connection->roundtrip();
    if (m_management)
        m_connection->roundtrip();
}

void GlobalMenu::follow(KWayland::Client::PlasmaWindow *window)
{
    // Sem janela ativa (a área de trabalho, um painel), o menu fica o da última janela que existe,
    // como no macOS ao clicar no fundo; só some quando ela fecha.
    if (window && window->appId() == QLatin1String("org.kde.plasmashell"))
        window = nullptr;
    if (!window && m_window && m_enabled)
        return;
    for (const auto &c : std::as_const(m_windowConnections))
        disconnect(c);
    m_windowConnections.clear();
    m_window = window;
    m_x11Window = 0;
    if (window) {
        using W = KWayland::Client::PlasmaWindow;
        m_windowConnections << connect(window, &W::applicationMenuChanged, this, &GlobalMenu::readAgain)
                            << connect(window, &W::appIdChanged, this, &GlobalMenu::readWindow)
                            << connect(window, &W::unmapped, this, [this] {
                                   m_window = nullptr;
                                   follow(m_management ? m_management->activeWindow() : nullptr);
                                   if (!m_window)
                                       readWindow();
                               });
    }
    readAgain();
}

void GlobalMenu::readAgain()
{
    m_x11Timer.stop();
    m_x11Tries = 0;
    readWindow();
}

void GlobalMenu::readWindow()
{
    const QString name = m_window ? nameOfApp(m_window->appId(), m_window->title())
                                  : QCoreApplication::translate("GlobalMenu", "Área de trabalho");
    QString service = m_window ? m_window->applicationMenuServiceName() : QString();
    QString path = m_window ? m_window->applicationMenuObjectPath() : QString();
    if (m_window && service.isEmpty() && m_ownsName && m_registrar.hasX11Windows()) {
        // O compositor não disse o menu desta janela: se ela é X11, o registro sabe.
        // Achada uma vez, vale enquanto ela for a da vez: com o menu aberto o foco sai dela.
        if (m_registrar.menuOf(m_x11Window).first.isEmpty())
            m_x11Window = m_registrar.activeX11Window(m_window->pid());
        std::tie(service, path) = m_registrar.menuOf(m_x11Window);
        if (service.isEmpty() && m_x11Tries < int(std::size(kX11Retries)))
            m_x11Timer.start(kX11Retries[m_x11Tries++]);
    }
    const bool nameChanged = name != m_appName;
    m_appName = name;
    if (service != m_service || path != m_path) {
        if (!m_service.isEmpty())
            for (const char *signal : {"LayoutUpdated", "ItemsPropertiesUpdated"})
                m_bus.disconnect(m_service, m_path, kMenu, QLatin1String(signal), &m_fetchTimer, SLOT(start()));
        m_service = service;
        m_path = path;
        m_menus.clear();
        if (!m_service.isEmpty() && !m_path.isEmpty()) {
            for (const char *signal : {"LayoutUpdated", "ItemsPropertiesUpdated"})
                m_bus.connect(m_service, m_path, kMenu, QLatin1String(signal), &m_fetchTimer, SLOT(start()));
            fetch();
        }
        close();
        emit changed();
    } else if (nameChanged) {
        emit changed();
    }
}

void GlobalMenu::fetch()
{
    if (m_service.isEmpty() || m_path.isEmpty())
        return;
    QDBusMessage layout = QDBusMessage::createMethodCall(m_service, m_path, kMenu, QStringLiteral("GetLayout"));
    layout << 0 << -1 << QStringList();
    const quint64 serial = ++m_fetchSerial;
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(layout), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, serial, service = m_service] {
        watcher->deleteLater();
        const QVariant root = watcher->reply().arguments().value(1);
        // Uma resposta velha, ou de outro app, fica fora.
        if (watcher->isError() || serial != m_fetchSerial || service != m_service || !root.canConvert<QDBusArgument>())
            return;
        QVariantMap read;
        readEntry(root.value<QDBusArgument>(), read, 0);
        QVariantList menus;
        for (const QVariant &child : read.value(QStringLiteral("children")).toList())
            if (!child.toMap().value(QStringLiteral("label")).toString().isEmpty())
                menus.append(child);
        m_menus = menus;
        emit changed();
    });
}

void GlobalMenu::setTitles(const QVariantList &titles)
{
    if (titles == m_titles)
        return;
    m_titles = titles;
    emit titlesChanged();
}

void GlobalMenu::setBarHeight(qreal height)
{
    if (qFuzzyCompare(height, m_barHeight))
        return;
    m_barHeight = height;
    emit titlesChanged();
}

void GlobalMenu::open(const QString &key, qreal x)
{
    if (key == m_openKey && qFuzzyCompare(x + 1, m_openX + 1))
        return;
    m_openKey = key;
    m_openX = x;
    bool isNumber = false;
    const int id = key.toInt(&isNumber);
    if (isNumber)
        prepare(id);
    emit openChanged();
}

void GlobalMenu::prepare(int id)
{
    if (m_service.isEmpty())
        return;
    QDBusMessage show = QDBusMessage::createMethodCall(m_service, m_path, kMenu, QStringLiteral("AboutToShow"));
    show << id;
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(show), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        watcher->deleteLater();
        // Verdadeiro: o app mudou o (sub)menu agora; lê de novo.
        if (!watcher->isError() && watcher->reply().arguments().value(0).toBool())
            m_fetchTimer.start();
    });
}

void GlobalMenu::activate(int id)
{
    close();
    if (m_service.isEmpty())
        return;
    QDBusMessage event = QDBusMessage::createMethodCall(m_service, m_path, kMenu, QStringLiteral("Event"));
    event << id << QStringLiteral("clicked") << QVariant::fromValue(QDBusVariant(0)) << uint(QDateTime::currentSecsSinceEpoch());
    m_bus.asyncCall(event);
}

void GlobalMenu::windowAction(const QString &action)
{
    close();
    if (!m_window)
        return;
    if (action == QLatin1String("minimize"))
        m_window->requestToggleMinimized();
    else if (action == QLatin1String("maximize"))
        m_window->requestToggleMaximized();
    else if (action == QLatin1String("close"))
        m_window->requestClose();
}

void GlobalMenu::systemAction(const QString &action)
{
    close();
    SystemMenu().systemAction(action);
}

void SystemMenu::systemAction(const QString &action)
{
    close();
    auto run = [](const QString &program, const QStringList &arguments = {}) { QProcess::startDetached(program, arguments); };
    auto prompt = [](const char *method) {
        QDBusConnection::sessionBus().asyncCall(QDBusMessage::createMethodCall(QStringLiteral("org.kde.LogoutPrompt"), QStringLiteral("/LogoutPrompt"),
                                                       QStringLiteral("org.kde.LogoutPrompt"), QLatin1String(method)));
    };
    if (action == QLatin1String("about"))
        run(QStandardPaths::findExecutable(QStringLiteral("gurim-sobre")).isEmpty() ? QStringLiteral("kinfocenter")
                                                                                   : QStringLiteral("gurim-sobre"));
    else if (action == QLatin1String("settings"))
        run(QStringLiteral("systemsettings"));
    else if (action == QLatin1String("store"))
        run(QStringLiteral("gtk-launch"), {QStringLiteral("lume-store")});
    else if (action == QLatin1String("update"))
        run(QStringLiteral("gtk-launch"), {QStringLiteral("gurim-update")});
    else if (action == QLatin1String("forcequit"))
        QDBusConnection::sessionBus().asyncCall(QDBusMessage::createMethodCall(QStringLiteral("org.kde.KWin"), QStringLiteral("/KWin"),
                                                       QStringLiteral("org.kde.KWin"), QStringLiteral("killWindow")));
    else if (action == QLatin1String("suspend"))
        run(QStringLiteral("systemctl"), {QStringLiteral("suspend")});
    else if (action == QLatin1String("restart"))
        prompt("promptReboot");
    else if (action == QLatin1String("shutdown"))
        prompt("promptShutDown");
    else if (action == QLatin1String("logout"))
        prompt("promptLogout");
    else if (action == QLatin1String("lock"))
        run(QStringLiteral("loginctl"), {QStringLiteral("lock-session")});
}

void SystemMenu::open(const QString &key, qreal x)
{
    const bool open = key == QLatin1String("gurim");
    if (open == m_open && (!open || qFuzzyCompare(x + 1, m_openX + 1)))
        return;
    m_open = open;
    if (open)
        m_openX = x;
    emit openChanged();
}

void SystemMenu::setTitles(const QVariantList &titles)
{
    if (titles == m_titles)
        return;
    m_titles = titles;
    emit titlesChanged();
}

void SystemMenu::setBarHeight(qreal height)
{
    if (qFuzzyCompare(height, m_barHeight))
        return;
    m_barHeight = height;
    emit titlesChanged();
}

// A tela muda junto com o pedido de abrir (o botão a informa antes): o aviso é o do "aberto", para a
// superfície do menu ir para a tela certa antes de aparecer.
void GlobalMenu::setScreen(const QString &screen)
{
    if (screen == m_screen)
        return;
    m_screen = screen;
    emit openChanged();
}

void SystemMenu::setScreen(const QString &screen)
{
    if (screen == m_screen)
        return;
    m_screen = screen;
    emit openChanged();
}
