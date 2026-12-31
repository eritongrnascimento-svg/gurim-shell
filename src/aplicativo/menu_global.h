// Gurim OS: o menu global do estilo Painel (islandBar 3), como a barra de menus do macOS.
//
// Os apps Qt só exportam a barra de menus por DBusMenu quando o serviço com.canonical.AppMenu.Registrar
// existe ao abrirem; no Wayland o próprio Qt (QtWaylandClient) avisa o KWin, pelo org_kde_kwin_appmenu,
// onde fica o menu de cada janela. Aqui a Ilha registra esse serviço enquanto o Painel está ligado e,
// pelo PlasmaWindowManagement, segue a janela ativa e lê o menu dela (GetLayout, AboutToShow, Event).
// Os apps X11 (XWayland) dão o endereço só ao registro: a Ilha o grava na janela, e o KWin o repassa.
// O compositor do Gurim Desktop não o repassa: aí a Ilha pergunta ao X11 qual janela está ativa e usa o
// endereço que ela mesma guardou.
// Apps abertos antes de ligar (ou depois de desligar) só mudam ao serem abertos de novo: o Qt guarda a
// resposta da primeira consulta.
#pragma once

#include <QDBusConnection>
#include <QDBusContext>
#include <QDBusObjectPath>
#include <QDBusServiceWatcher>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QVariantList>

#include <functional>

namespace KWayland::Client {
class ConnectionThread;
class Registry;
class PlasmaWindowManagement;
class PlasmaWindow;
}

// O serviço que faz os apps Qt exportarem o menu. No Wayland o endereço do menu vem do KWin; os apps no
// XWayland o dão aqui, e ele vai para a janela deles, onde o KWin o lê.
class AppMenuRegistrar : public QObject, protected QDBusContext {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "com.canonical.AppMenu.Registrar")
public:
    explicit AppMenuRegistrar(QObject *parent = nullptr);
    // A janela X11 ativa, se ela tem menu registrado e é do processo `pid`; 0 se não há.
    uint activeX11Window(uint pid) const;
    // O menu (serviço, caminho) registrado para a janela.
    QPair<QString, QString> menuOf(uint windowId) const { return m_windows.value(windowId); }
    bool hasX11Windows() const;
public slots:
    void RegisterWindow(uint windowId, const QDBusObjectPath &menuObjectPath);
    void UnregisterWindow(uint windowId);
    QString GetMenuForWindow(uint windowId, QDBusObjectPath &menuObjectPath);
private:
    void changed(); // quem usa o registro lê de novo (fora do D-Bus: não é signal)
    QHash<uint, QPair<QString, QString>> m_windows;
    QDBusServiceWatcher m_owners;
    std::function<void()> m_onChange;
    friend class GlobalMenu;
};

class GlobalMenu : public QObject {
    Q_OBJECT
    // Ligado no estilo Painel: registra o serviço e segue a janela ativa.
    Q_PROPERTY(bool enabled READ enabled NOTIFY enabledChanged)
    // O nome do app em foco ("Área de trabalho" sem janela) e se ele tem menu global.
    Q_PROPERTY(QString appName READ appName NOTIFY changed)
    Q_PROPERTY(bool hasMenu READ hasMenu NOTIFY changed)
    // O primeiro nível do menu: [{id, label, enabled, separator, toggle (0, 1 marca, 2 rádio), checked,
    // submenu, shortcut, children: [...]}], o mesmo formato em cada nível.
    Q_PROPERTY(QVariantList menus READ menus NOTIFY changed)
    // O menu aberto (vazio: nenhum): "gurim" (o do logo), "app" (o do nome) ou o id de um menu do app,
    // e onde ele abre (x na tela). `titles`: onde a faixa desenhou cada título [{key, x, width}],
    // para o mouse passar de um menu ao outro com um aberto.
    Q_PROPERTY(QString openKey READ openKey NOTIFY openChanged)
    Q_PROPERTY(qreal openX READ openX NOTIFY openChanged)
    Q_PROPERTY(QVariantList titles READ titles WRITE setTitles NOTIFY titlesChanged)
    Q_PROPERTY(qreal barHeight READ barHeight WRITE setBarHeight NOTIFY titlesChanged)
    // A tela (QScreen::name) da barra que pediu o menu: ele abre nela, não na tela da ilha principal.
    Q_PROPERTY(QString screen READ screen WRITE setScreen NOTIFY openChanged)
public:
    explicit GlobalMenu(QObject *parent = nullptr);
    ~GlobalMenu() override;

    void setEnabled(bool on);
    bool enabled() const { return m_enabled; }
    QString appName() const { return m_appName; }
    bool hasMenu() const { return !m_menus.isEmpty(); }
    QVariantList menus() const { return m_menus; }
    QString openKey() const { return m_openKey; }
    qreal openX() const { return m_openX; }
    QVariantList titles() const { return m_titles; }
    void setTitles(const QVariantList &titles);
    qreal barHeight() const { return m_barHeight; }
    void setBarHeight(qreal height);
    QString screen() const { return m_screen; }
    void setScreen(const QString &screen);

    // O menu do título `key` abre em x; "" fecha.
    Q_INVOKABLE void open(const QString &key, qreal x);
    Q_INVOKABLE void close() { open(QString(), 0); }
    // Um submenu vai abrir: o app pode preenchê-lo só agora.
    Q_INVOKABLE void prepare(int id);
    // Um item clicado: o menu fecha.
    Q_INVOKABLE void activate(int id);
    // O menu do nome do app: minimize, maximize, close.
    Q_INVOKABLE void windowAction(const QString &action);
    // O menu do Gurim agora é o SystemMenu (abaixo); fica aqui para quem ainda chamar por este.
    Q_INVOKABLE void systemAction(const QString &action);

signals:
    void enabledChanged();
    void changed();
    void openChanged();
    void titlesChanged();

private:
    void setupWayland();
    void follow(KWayland::Client::PlasmaWindow *window);
    void readWindow();
    void readAgain(); // a janela ativa é nova, ou o registro mudou
    void fetch();
    void clearMenu();

    bool m_enabled = false;
    bool m_ownsName = false;
    QDBusConnection m_bus;
    AppMenuRegistrar m_registrar;
    KWayland::Client::ConnectionThread *m_connection = nullptr;
    KWayland::Client::Registry *m_registry = nullptr;
    KWayland::Client::PlasmaWindowManagement *m_management = nullptr;
    QPointer<KWayland::Client::PlasmaWindow> m_window;
    QList<QMetaObject::Connection> m_windowConnections;
    QString m_service;
    QString m_path;
    QString m_appName;
    QVariantList m_menus;
    QString m_openKey;
    qreal m_openX = 0;
    QVariantList m_titles;
    qreal m_barHeight = 32;
    QString m_screen;
    QTimer m_fetchTimer;
    QTimer m_x11Timer;
    int m_x11Tries = 0;
    uint m_x11Window = 0; // a de m_window no X11, depois de achada
    quint64 m_fetchSerial = 0;
};

// Gurim OS: o menu do logo (o do sistema), um widget separado do menu global: estado, superfície e
// botão próprios (BotaoDoSistema.qml). Nada nele depende do app em foco, e nada no menu global o abre:
// antes os dois dividiam a mesma faixa e o mesmo "aberto", e o caminho do logo até o menu passava
// pelo nome do app e abria o menu da janela. A forma é a mesma da do GlobalMenu, para a superfície
// do menu aberto (MenuGlobalAberto.qml) servir aos dois.
class SystemMenu : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString appName READ appName CONSTANT)
    Q_PROPERTY(QVariantList menus READ menus CONSTANT)
    Q_PROPERTY(QString openKey READ openKey NOTIFY openChanged)
    Q_PROPERTY(qreal openX READ openX NOTIFY openChanged)
    Q_PROPERTY(QVariantList titles READ titles WRITE setTitles NOTIFY titlesChanged)
    Q_PROPERTY(qreal barHeight READ barHeight WRITE setBarHeight NOTIFY titlesChanged)
    // A tela do botão clicado: cada monitor tem o seu logo, e o menu abre embaixo dele.
    Q_PROPERTY(QString screen READ screen WRITE setScreen NOTIFY openChanged)
public:
    using QObject::QObject;
    QString appName() const { return {}; }
    QVariantList menus() const { return {}; }
    QString openKey() const { return m_open ? QStringLiteral("gurim") : QString(); }
    qreal openX() const { return m_openX; }
    QVariantList titles() const { return m_titles; }
    void setTitles(const QVariantList &titles);
    qreal barHeight() const { return m_barHeight; }
    void setBarHeight(qreal height);
    QString screen() const { return m_screen; }
    void setScreen(const QString &screen);

    // Só "gurim" abre; qualquer outra chave (ou "") fecha.
    Q_INVOKABLE void open(const QString &key, qreal x);
    Q_INVOKABLE void close() { open(QString(), 0); }
    Q_INVOKABLE void prepare(int) {}
    Q_INVOKABLE void activate(int) { close(); }
    Q_INVOKABLE void windowAction(const QString &) { close(); }
    // about, settings, store, update, forcequit, suspend, restart, shutdown, lock, logout.
    Q_INVOKABLE void systemAction(const QString &action);

signals:
    void openChanged();
    void titlesChanged();

private:
    bool m_open = false;
    qreal m_openX = 0;
    QVariantList m_titles;
    qreal m_barHeight = 32;
    QString m_screen;
};
