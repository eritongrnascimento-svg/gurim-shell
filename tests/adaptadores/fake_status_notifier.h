// A bandeja simulada, para o barramento privado dos testes: o watcher
// (org.kde.StatusNotifierWatcher, o papel do kded6) e itens de bandeja
// (org.kde.StatusNotifierItem), cada um com a sua conexão, como os de verdade.
#pragma once

#include <QDBusAbstractAdaptor>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QRgb>
#include <QStringList>

// Um ícone em pixels: a(iiay), ARGB32 na ordem de bytes da rede.
struct FakeIconPixmap {
    int width = 0;
    int height = 0;
    QByteArray data;

    // Um quadrado de uma cor só.
    static FakeIconPixmap filled(int side, QRgb color)
    {
        FakeIconPixmap p{side, side, {}};
        for (int i = 0; i < side * side; ++i)
            for (int c : {qAlpha(color), qRed(color), qGreen(color), qBlue(color)})
                p.data.append(char(c));
        return p;
    }
};
using FakeIconPixmaps = QList<FakeIconPixmap>;
Q_DECLARE_METATYPE(FakeIconPixmap)

inline QDBusArgument &operator<<(QDBusArgument &arg, const FakeIconPixmap &p)
{
    arg.beginStructure();
    arg << p.width << p.height << p.data;
    arg.endStructure();
    return arg;
}
inline const QDBusArgument &operator>>(const QDBusArgument &arg, FakeIconPixmap &p)
{
    arg.beginStructure();
    arg >> p.width >> p.height >> p.data;
    arg.endStructure();
    return arg;
}

// A dica do item: (sa(iiay)ss), o ícone, os pixels, o título e o texto.
struct FakeToolTip {
    QString iconName;
    FakeIconPixmaps pixmaps;
    QString title, text;
};
Q_DECLARE_METATYPE(FakeToolTip)

inline QDBusArgument &operator<<(QDBusArgument &arg, const FakeToolTip &t)
{
    arg.beginStructure();
    arg << t.iconName << t.pixmaps << t.title << t.text;
    arg.endStructure();
    return arg;
}
inline const QDBusArgument &operator>>(const QDBusArgument &arg, FakeToolTip &t)
{
    arg.beginStructure();
    arg >> t.iconName >> t.pixmaps >> t.title >> t.text;
    arg.endStructure();
    return arg;
}

class FakeWatcherAdaptor : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.StatusNotifierWatcher")
    Q_PROPERTY(QStringList RegisteredStatusNotifierItems READ items)
    Q_PROPERTY(bool IsStatusNotifierHostRegistered READ hostRegistered)
    Q_PROPERTY(int ProtocolVersion READ version)
public:
    FakeWatcherAdaptor(QObject *parent, QStringList *items, QStringList *hosts)
        : QDBusAbstractAdaptor(parent), m_items(items), m_hosts(hosts) {}
    QStringList items() const { return *m_items; }
    bool hostRegistered() const { return !m_hosts->isEmpty(); }
    int version() const { return 0; }
public slots:
    void RegisterStatusNotifierHost(const QString &service) { m_hosts->append(service); }
    void RegisterStatusNotifierItem(const QString &) {}
signals:
    void StatusNotifierItemRegistered(const QString &item);
    void StatusNotifierItemUnregistered(const QString &item);
    void StatusNotifierHostRegistered();
    void StatusNotifierHostUnregistered();

private:
    QStringList *m_items;
    QStringList *m_hosts;
};

class FakeStatusNotifierWatcher : public QObject {
    Q_OBJECT
public:
    static inline const QString kName = QStringLiteral("org.kde.StatusNotifierWatcher");

    FakeStatusNotifierWatcher()
        : m_bus(QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("falso-watcher")))
    {
        m_adaptor = new FakeWatcherAdaptor(this, &items, &hosts);
        m_bus.registerObject(QStringLiteral("/StatusNotifierWatcher"), this);
        m_bus.registerService(kName);
    }
    ~FakeStatusNotifierWatcher() override
    {
        m_bus.unregisterService(kName);
        QDBusConnection::disconnectFromBus(m_bus.name());
    }

    QString uniqueName() const { return m_bus.baseService(); }
    // Um item que se registrou ("serviço/caminho") e um que saiu.
    void add(const QString &item)
    {
        items.append(item);
        emit m_adaptor->StatusNotifierItemRegistered(item);
    }
    void remove(const QString &item)
    {
        items.removeOne(item);
        emit m_adaptor->StatusNotifierItemUnregistered(item);
    }

    QStringList items;
    QStringList hosts; // os nomes recebidos em RegisterStatusNotifierHost

private:
    QDBusConnection m_bus;
    FakeWatcherAdaptor *m_adaptor = nullptr;
};

// Uma linha do menu (com.canonical.dbusmenu): (ia{sv}av), os filhos como variantes de
// estruturas, e só as propriedades fora do padrão, como os aplicativos de verdade mandam.
struct FakeMenuEntry {
    int id = 0;
    QVariantMap props;
    QList<FakeMenuEntry> children;
};
Q_DECLARE_METATYPE(FakeMenuEntry)

inline QDBusArgument &operator<<(QDBusArgument &arg, const FakeMenuEntry &e)
{
    arg.beginStructure();
    arg << e.id << e.props;
    arg.beginArray(qMetaTypeId<QDBusVariant>());
    for (const FakeMenuEntry &child : e.children)
        arg << QDBusVariant(QVariant::fromValue(child));
    arg.endArray();
    arg.endStructure();
    return arg;
}
inline const QDBusArgument &operator>>(const QDBusArgument &arg, FakeMenuEntry &e)
{
    arg.beginStructure();
    arg >> e.id >> e.props;
    arg.beginArray();
    while (!arg.atEnd()) {
        QDBusVariant v;
        arg >> v;
    }
    arg.endArray();
    arg.endStructure();
    return arg;
}

// As propriedades do item e os gestos recebidos.
struct FakeItemValues {
    QString id, title, status = QStringLiteral("Active");
    QString iconName, iconThemePath, attentionIconName;
    FakeIconPixmaps iconPixmap, attentionIconPixmap;
    FakeToolTip toolTip;
    bool itemIsMenu = false;
    QString menu = QStringLiteral("/NO_DBUSMENU"); // o caminho do menu: sem menu, como o Plasma o entende
    QStringList calls; // "Activate 10 20", "SecondaryActivate 1 2", "Scroll 120 vertical"...
};

// O menu do aplicativo: uma árvore fixa, com um submenu que só se preenche depois do
// AboutToShow dele (como os da libdbusmenu). Anota cada chamada em `calls` do item.
class FakeMenuAdaptor : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "com.canonical.dbusmenu")
public:
    static constexpr int kLazy = 20; // "Mais", vazio até o AboutToShow(20)

    FakeMenuAdaptor(QObject *parent, QStringList *calls) : QDBusAbstractAdaptor(parent), m_calls(calls)
    {
        auto entry = [](int id, QVariantMap props, QList<FakeMenuEntry> children = {}) {
            return FakeMenuEntry{id, props, children};
        };
        const auto s = [](const char *t) { return QString::fromUtf8(t); };
        root = entry(0, {{s("children-display"), s("submenu")}},
                     {entry(1, {{s("label"), s("_Abrir")}}),
                      entry(2, {{s("type"), s("separator")}}),
                      entry(3, {{s("label"), s("Desativado")}, {s("enabled"), false}}),
                      entry(4, {{s("label"), s("Marcado")}, {s("toggle-type"), s("checkmark")}, {s("toggle-state"), 1}}),
                      entry(5, {{s("label"), s("Escolha")}, {s("toggle-type"), s("radio")}, {s("toggle-state"), 0}}),
                      entry(6, {{s("label"), s("Escondido")}, {s("visible"), false}}),
                      entry(kLazy, {{s("label"), s("Mais")}, {s("children-display"), s("submenu")}}),
                      entry(30, {{s("label"), s("Sair")}})});
    }
    FakeMenuEntry root;
    uint revision = 1;

    // A árvore mudou: o aviso que o aplicativo manda.
    void changed()
    {
        ++revision;
        emit LayoutUpdated(revision, 0);
    }

public slots:
    uint GetLayout(int parentId, int depth, const QStringList &, FakeMenuEntry &layout)
    {
        Q_UNUSED(depth);
        *m_calls << QStringLiteral("GetLayout %1").arg(parentId);
        layout = root;
        return revision;
    }
    bool AboutToShow(int id)
    {
        *m_calls << QStringLiteral("AboutToShow %1").arg(id);
        for (FakeMenuEntry &e : root.children)
            if (id == kLazy && e.id == kLazy && e.children.isEmpty()) {
                e.children = {FakeMenuEntry{21, {{QStringLiteral("label"), QStringLiteral("Dentro")}}, {}}};
                ++revision;
                return true;
            }
        return false;
    }
    void Event(int id, const QString &eventId, const QDBusVariant &data, uint timestamp)
    {
        Q_UNUSED(timestamp);
        *m_calls << QStringLiteral("Event %1 %2 %3").arg(id).arg(eventId, data.variant().toString());
    }
signals:
    void LayoutUpdated(uint revision, int parent);

private:
    QStringList *m_calls;
};

class FakeItemAdaptor : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.StatusNotifierItem")
    Q_PROPERTY(QString Category READ category)
    Q_PROPERTY(QString Id READ id)
    Q_PROPERTY(QString Title READ title)
    Q_PROPERTY(QString Status READ status)
    Q_PROPERTY(QString IconName READ iconName)
    Q_PROPERTY(QString IconThemePath READ iconThemePath)
    Q_PROPERTY(FakeIconPixmaps IconPixmap READ iconPixmap)
    Q_PROPERTY(QString AttentionIconName READ attentionIconName)
    Q_PROPERTY(FakeIconPixmaps AttentionIconPixmap READ attentionIconPixmap)
    Q_PROPERTY(FakeToolTip ToolTip READ toolTip)
    Q_PROPERTY(bool ItemIsMenu READ itemIsMenu)
    Q_PROPERTY(QDBusObjectPath Menu READ menu)
public:
    FakeItemAdaptor(QObject *parent, FakeItemValues *values) : QDBusAbstractAdaptor(parent), m(values) {}
    QString category() const { return QStringLiteral("ApplicationStatus"); }
    QString id() const { return m->id; }
    QString title() const { return m->title; }
    QString status() const { return m->status; }
    QString iconName() const { return m->iconName; }
    QString iconThemePath() const { return m->iconThemePath; }
    FakeIconPixmaps iconPixmap() const { return m->iconPixmap; }
    QString attentionIconName() const { return m->attentionIconName; }
    FakeIconPixmaps attentionIconPixmap() const { return m->attentionIconPixmap; }
    FakeToolTip toolTip() const { return m->toolTip; }
    bool itemIsMenu() const { return m->itemIsMenu; }
    QDBusObjectPath menu() const { return QDBusObjectPath(m->menu); }
public slots:
    void Activate(int x, int y) { m->calls << QStringLiteral("Activate %1 %2").arg(x).arg(y); }
    void SecondaryActivate(int x, int y) { m->calls << QStringLiteral("SecondaryActivate %1 %2").arg(x).arg(y); }
    void Scroll(int delta, const QString &orientation)
    {
        m->calls << QStringLiteral("Scroll %1 %2").arg(delta).arg(orientation);
    }
    void ContextMenu(int x, int y) { m->calls << QStringLiteral("ContextMenu %1 %2").arg(x).arg(y); }
signals:
    void NewTitle();
    void NewIcon();
    void NewAttentionIcon();
    void NewStatus(const QString &status);
    void NewToolTip();

private:
    FakeItemValues *m;
};

class FakeStatusNotifierItem : public QObject {
    Q_OBJECT
public:
    // Um aplicativo com o seu ícone em pixels. `name` vazio: só o nome único da conexão,
    // como os itens da libappindicator.
    explicit FakeStatusNotifierItem(const QString &app, const QString &name = QString(),
                                    const QString &path = QStringLiteral("/StatusNotifierItem"))
        : m_bus(QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("falso-item-") + app)),
          m_name(name), m_path(path)
    {
        qDBusRegisterMetaType<FakeIconPixmap>();
        qDBusRegisterMetaType<FakeIconPixmaps>();
        qDBusRegisterMetaType<FakeToolTip>();
        values.id = app;
        values.title = QStringLiteral("Aplicativo ") + app;
        values.iconPixmap = {FakeIconPixmap::filled(16, qRgb(255, 0, 0))};
        m_adaptor = new FakeItemAdaptor(this, &values);
        m_bus.registerObject(m_path, this);
        if (!m_name.isEmpty())
            m_bus.registerService(m_name);
    }
    ~FakeStatusNotifierItem() override
    {
        if (!m_name.isEmpty())
            m_bus.unregisterService(m_name);
        QDBusConnection::disconnectFromBus(m_bus.name());
    }

    // O que o watcher anuncia: "serviço/caminho".
    QString key() const { return (m_name.isEmpty() ? m_bus.baseService() : m_name) + m_path; }

    void setTitle(const QString &title)
    {
        values.title = title;
        emit m_adaptor->NewTitle();
    }
    void setIcon(const FakeIconPixmaps &pixmap, const QString &name = QString())
    {
        values.iconPixmap = pixmap;
        values.iconName = name;
        emit m_adaptor->NewIcon();
    }
    void setToolTipTitle(const QString &title)
    {
        values.toolTip.title = title;
        emit m_adaptor->NewToolTip();
    }
    void setStatus(const QString &status)
    {
        values.status = status;
        emit m_adaptor->NewStatus(status);
    }
    // O menu do aplicativo em /MenuBar. Antes de o watcher anunciar o item.
    FakeMenuAdaptor *addMenu()
    {
        qDBusRegisterMetaType<FakeMenuEntry>();
        auto *object = new QObject(this);
        m_menu = new FakeMenuAdaptor(object, &values.calls);
        m_bus.registerObject(QStringLiteral("/MenuBar"), object);
        values.menu = QStringLiteral("/MenuBar");
        return m_menu;
    }

    FakeItemValues values;

private:
    QDBusConnection m_bus;
    QString m_name;
    QString m_path;
    FakeItemAdaptor *m_adaptor = nullptr;
    FakeMenuAdaptor *m_menu = nullptr;
};
