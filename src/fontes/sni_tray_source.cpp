#include "sni_tray_source.h"

#include <QCoreApplication>
#include <QDBusArgument>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusServiceWatcher>
#include <QDBusVariant>
#include <QDateTime>
#include <QDirIterator>
#include <QFileInfo>
#include <QIcon>
#include <utility>

namespace {
const QString kWatcher = QStringLiteral("org.kde.StatusNotifierWatcher");
const QString kWatcherPath = QStringLiteral("/StatusNotifierWatcher");
const QString kItem = QStringLiteral("org.kde.StatusNotifierItem");
const QString kProperties = QStringLiteral("org.freedesktop.DBus.Properties");
const QString kMenu = QStringLiteral("com.canonical.dbusmenu");
// Mais fundo que isto não é um menu de verdade: o resto fica fora.
constexpr int kMaxMenuDepth = 16;
// Um ícone maior que isto não é um ícone de bandeja: recusado, para não alocar à toa.
constexpr int kMaxPixmap = 512;
// O tamanho em que um ícone do tema é desenhado; a pílula o reduz.
constexpr int kThemeIconSize = 64;

QVariantMap toMap(const QVariant &value)
{
    if (value.canConvert<QDBusArgument>())
        return qdbus_cast<QVariantMap>(value.value<QDBusArgument>());
    return value.toMap();
}

// O maior dos ícones em pixels (a(iiay): largura, altura, ARGB32 na ordem de bytes da rede).
QImage largestPixmap(const QVariant &value)
{
    QImage best;
    if (!value.canConvert<QDBusArgument>())
        return best;
    const QDBusArgument arg = value.value<QDBusArgument>();
    if (arg.currentType() != QDBusArgument::ArrayType)
        return best;
    arg.beginArray();
    while (!arg.atEnd()) {
        int width = 0, height = 0;
        QByteArray data;
        arg.beginStructure();
        arg >> width >> height >> data;
        arg.endStructure();
        if (width <= best.width() || width > kMaxPixmap || height <= 0 || height > kMaxPixmap
            || data.size() < qsizetype(width) * height * 4)
            continue;
        QImage image(width, height, QImage::Format_ARGB32);
        const auto *p = reinterpret_cast<const uchar *>(data.constData());
        for (int y = 0; y < height; ++y)
            for (int x = 0; x < width; ++x, p += 4)
                image.setPixel(x, y, qRgba(p[1], p[2], p[3], p[0]));
        best = image;
    }
    arg.endArray();
    return best;
}

// O título da dica, (sa(iiay)ss): o ícone, os pixels, o título e o texto. Vazio se não vier.
QString toolTipTitle(const QVariant &value)
{
    if (!value.canConvert<QDBusArgument>())
        return {};
    const QDBusArgument arg = value.value<QDBusArgument>();
    if (arg.currentType() != QDBusArgument::StructureType || arg.currentSignature() != QLatin1String("(sa(iiay)ss)"))
        return {};
    QString iconName, title, text;
    arg.beginStructure();
    arg >> iconName;
    arg.beginArray();
    while (!arg.atEnd()) {
        int width = 0, height = 0;
        QByteArray data;
        arg.beginStructure();
        arg >> width >> height >> data;
        arg.endStructure();
    }
    arg.endArray();
    arg >> title >> text;
    arg.endStructure();
    return title;
}

// Um ícone pelo nome: um arquivo, a pasta de ícones do aplicativo (o maior que houver nela)
// ou o tema de ícones da sessão.
// shortcut: a pasta do aplicativo é percorrida inteira a cada aviso, na linha da interface;
// trocar por uma busca só nas pastas de tamanho do tema se algum aplicativo trouxer muitas.
QImage namedIcon(const QString &name, const QString &themePath)
{
    if (name.isEmpty())
        return {};
    if (QFileInfo(name).isAbsolute())
        return QImage(name);
    QImage best;
    if (!themePath.isEmpty()) {
        QDirIterator files(themePath, {name + QLatin1String(".png"), name + QLatin1String(".svg")}, QDir::Files,
                           QDirIterator::Subdirectories);
        while (files.hasNext()) {
            const QImage image(files.next());
            if (image.width() > best.width())
                best = image;
        }
    }
    if (best.isNull())
        best = QIcon::fromTheme(name).pixmap(kThemeIconSize).toImage();
    return best;
}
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

// Uma linha de GetLayout, (ia{sv}av), com os filhos; falso se ela é escondida.
// Só as propriedades fora do padrão vêm (enabled e visible são verdadeiros sem elas).
bool readMenuEntry(const QDBusArgument &arg, TrayMenuEntry &entry, int depth)
{
    QVariantMap props;
    arg.beginStructure();
    arg >> entry.id >> props;
    arg.beginArray();
    while (!arg.atEnd()) {
        QDBusVariant value;
        arg >> value;
        const QVariant child = value.variant();
        TrayMenuEntry read;
        if (depth < kMaxMenuDepth && child.canConvert<QDBusArgument>()
            && readMenuEntry(child.value<QDBusArgument>(), read, depth + 1))
            entry.children.append(read);
    }
    arg.endArray();
    arg.endStructure();
    auto text = [&props](const char *key) { return props.value(QLatin1String(key)).toString(); };
    entry.label = withoutMnemonic(text("label"));
    entry.separator = text("type") == QLatin1String("separator");
    entry.enabled = props.value(QStringLiteral("enabled"), true).toBool();
    entry.toggle = text("toggle-type") == QLatin1String("checkmark") ? TrayMenuEntry::Check
                 : text("toggle-type") == QLatin1String("radio")     ? TrayMenuEntry::Radio
                                                                     : TrayMenuEntry::NoToggle;
    entry.checked = props.value(QStringLiteral("toggle-state")).toInt() == 1;
    entry.submenu = text("children-display") == QLatin1String("submenu") || !entry.children.isEmpty();
    return props.value(QStringLiteral("visible"), true).toBool();
}

// O caminho do menu (tipo o; alguns aplicativos mandam s). Sem menu: vazio.
QString menuPath(const QVariant &value)
{
    const QString path = value.canConvert<QDBusObjectPath>() ? value.value<QDBusObjectPath>().path() : value.toString();
    return path.isEmpty() || path == QLatin1String("/") || path == QLatin1String("/NO_DBUSMENU") ? QString() : path;
}
} // namespace

// Um item da bandeja: os seus valores, lidos de novo a cada aviso dele.
class SniItemWatch : public QObject {
    Q_OBJECT
public:
    SniItemWatch(SniTraySource *source, const QString &id) : QObject(source), m_source(source)
    {
        item.id = id;
        const qsizetype slash = id.indexOf(QLatin1Char('/'));
        m_service = id.left(slash);
        m_path = id.mid(slash);
        // Os avisos do item não trazem os valores: cada um pede tudo de novo.
        for (const char *signal : {"NewTitle", "NewIcon", "NewAttentionIcon", "NewStatus", "NewToolTip"})
            source->m_bus.connect(m_service, m_path, kItem, QLatin1String(signal), this, SLOT(refresh()));
        refresh();
    }

    QString service() const { return m_service; }
    QString path() const { return m_path; }
    TrayItem item;
    QString menuPath; // vazio: sem menu
    bool loaded = false; // lido uma vez: antes disso fica fora do estado

private slots:
    void refresh()
    {
        QDBusMessage getAll = QDBusMessage::createMethodCall(m_service, m_path, kProperties, QStringLiteral("GetAll"));
        getAll << kItem;
        auto *watcher = new QDBusPendingCallWatcher(m_source->m_bus.asyncCall(getAll), this);
        connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
            watcher->deleteLater();
            if (!watcher->isError())
                apply(toMap(watcher->reply().arguments().value(0)));
        });
    }

private:
    void apply(const QVariantMap &values)
    {
        auto text = [&values](const char *key) { return values.value(QLatin1String(key)).toString(); };
        // Como o painel do Plasma: o Title, senão o título da dica, e o Id por último.
        item.title = text("Title");
        if (item.title.isEmpty())
            item.title = toolTipTitle(values.value(QStringLiteral("ToolTip")));
        if (item.title.isEmpty())
            item.title = text("Id");
        // Uma chave por linha no que fica gravado: sem quebras nem tabulações.
        item.key = (text("Id").isEmpty() ? item.title : text("Id"))
                       .remove(QLatin1Char('\n')).remove(QLatin1Char('\t'));
        menuPath = ::menuPath(values.value(QStringLiteral("Menu")));
        item.hasMenu = !menuPath.isEmpty();
        item.itemIsMenu = values.value(QStringLiteral("ItemIsMenu")).toBool();
        const QString status = text("Status");
        item.status = status == QLatin1String("Passive")          ? TrayItem::Passive
                    : status == QLatin1String("NeedsAttention") ? TrayItem::NeedsAttention
                                                                  : TrayItem::Active;
        // Como o painel do Plasma: pelo nome, senão os pixels; pedindo atenção, o de atenção.
        const QString themePath = text("IconThemePath");
        QImage icon;
        if (item.status == TrayItem::NeedsAttention) {
            icon = namedIcon(text("AttentionIconName"), themePath);
            if (icon.isNull())
                icon = largestPixmap(values.value(QStringLiteral("AttentionIconPixmap")));
        }
        if (icon.isNull())
            icon = namedIcon(text("IconName"), themePath);
        if (icon.isNull())
            icon = largestPixmap(values.value(QStringLiteral("IconPixmap")));
        item.icon = icon;
        loaded = true;
        emit m_source->changed();
    }

    SniTraySource *m_source;
    QString m_service;
    QString m_path;
};

SniTraySource::SniTraySource(const QDBusConnection &bus, QObject *parent)
    : TraySource(parent), m_bus(bus),
      m_hostName(QStringLiteral("org.kde.StatusNotifierHost-%1").arg(QCoreApplication::applicationPid()))
{
    m_bus.registerService(m_hostName);
    for (auto [signal, slot] : {std::pair{"StatusNotifierItemRegistered", SLOT(itemRegistered(QString))},
                                std::pair{"StatusNotifierItemUnregistered", SLOT(itemUnregistered(QString))}})
        m_bus.connect(kWatcher, kWatcherPath, kWatcher, QLatin1String(signal), this, slot);
    auto *owner = new QDBusServiceWatcher(kWatcher, m_bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(owner, &QDBusServiceWatcher::serviceOwnerChanged, this, &SniTraySource::watcherOwnerChanged);
    registerHost();
}

SniTraySource::~SniTraySource()
{
    m_bus.unregisterService(m_hostName);
}

TrayState SniTraySource::state() const
{
    TrayState state;
    for (const QString &id : m_order)
        if (const SniItemWatch *watch = m_items.value(id); watch->loaded)
            state.items.append(watch->item);
    state.menuItem = m_menuItem;
    state.menu = m_menu;
    return state;
}

// Sem watcher a chamada só falha: nunca o inicia, e nunca toma o nome dele.
void SniTraySource::registerHost()
{
    QDBusMessage host = QDBusMessage::createMethodCall(kWatcher, kWatcherPath, kWatcher,
                                                       QStringLiteral("RegisterStatusNotifierHost"));
    host << m_hostName;
    host.setAutoStartService(false);
    m_bus.asyncCall(host);

    QDBusMessage get = QDBusMessage::createMethodCall(kWatcher, kWatcherPath, kProperties, QStringLiteral("Get"));
    get << kWatcher << QStringLiteral("RegisteredStatusNotifierItems");
    get.setAutoStartService(false);
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(get), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        watcher->deleteLater();
        if (watcher->isError())
            return;
        const QVariant items = watcher->reply().arguments().value(0).value<QDBusVariant>().variant();
        const QStringList ids = items.canConvert<QDBusArgument>() ? qdbus_cast<QStringList>(items.value<QDBusArgument>())
                                                                   : items.toStringList();
        for (const QString &id : ids)
            itemRegistered(id);
    });
}

void SniTraySource::watcherOwnerChanged(const QString &, const QString &, const QString &newOwner)
{
    clear();
    if (!newOwner.isEmpty())
        registerHost();
}

void SniTraySource::clear()
{
    closeMenu();
    if (m_order.isEmpty())
        return;
    qDeleteAll(m_items);
    m_items.clear();
    m_order.clear();
    emit changed();
}

void SniTraySource::itemRegistered(const QString &id)
{
    if (m_items.contains(id) || id.indexOf(QLatin1Char('/')) <= 0)
        return;
    m_order.append(id);
    m_items.insert(id, new SniItemWatch(this, id)); // avisa quando for lido
}

void SniTraySource::itemUnregistered(const QString &id)
{
    if (id == m_menuItem)
        closeMenu();
    if (SniItemWatch *watch = m_items.take(id)) {
        m_order.removeOne(id);
        delete watch;
        emit changed();
    }
}

void SniTraySource::call(const QString &item, const QString &method, const QVariantList &arguments)
{
    const SniItemWatch *watch = m_items.value(item);
    if (!watch)
        return;
    QDBusMessage message = QDBusMessage::createMethodCall(watch->service(), watch->path(), kItem, method);
    message.setArguments(arguments);
    m_bus.asyncCall(message);
}

void SniTraySource::activate(const QString &item, int x, int y)
{
    call(item, QStringLiteral("Activate"), {x, y});
}

void SniTraySource::secondaryActivate(const QString &item, int x, int y)
{
    call(item, QStringLiteral("SecondaryActivate"), {x, y});
}

void SniTraySource::scroll(const QString &item, int delta, Qt::Orientation orientation)
{
    call(item, QStringLiteral("Scroll"),
         {delta, orientation == Qt::Horizontal ? QStringLiteral("horizontal") : QStringLiteral("vertical")});
}

void SniTraySource::contextMenu(const QString &item, int x, int y)
{
    call(item, QStringLiteral("ContextMenu"), {x, y});
}

void SniTraySource::openMenu(const QString &item, int parent)
{
    const SniItemWatch *watch = m_items.value(item);
    if (!watch || watch->menuPath.isEmpty())
        return;
    if (item != m_menuItem) {
        closeMenu();
        m_menuItem = item;
        m_menuService = watch->service();
        m_menuPath = watch->menuPath;
        // O menu que muda no aplicativo é lido de novo, enquanto está aberto.
        for (const char *signal : {"LayoutUpdated", "ItemsPropertiesUpdated"})
            m_bus.connect(m_menuService, m_menuPath, kMenu, QLatin1String(signal), this, SLOT(fetchMenu()));
    }
    // O aplicativo pode preencher o (sub)menu só agora; o GetLayout vem depois, na ordem.
    QDBusMessage show = QDBusMessage::createMethodCall(m_menuService, m_menuPath, kMenu, QStringLiteral("AboutToShow"));
    show << parent;
    m_bus.asyncCall(show);
    fetchMenu();
}

void SniTraySource::fetchMenu()
{
    if (m_menuItem.isEmpty())
        return;
    QDBusMessage layout = QDBusMessage::createMethodCall(m_menuService, m_menuPath, kMenu, QStringLiteral("GetLayout"));
    layout << 0 << -1 << QStringList();
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(layout), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, item = m_menuItem] {
        watcher->deleteLater();
        // A resposta de um menu já fechado, ou de outro, fica fora.
        const QVariant root = watcher->reply().arguments().value(1);
        if (watcher->isError() || item != m_menuItem || !root.canConvert<QDBusArgument>())
            return;
        TrayMenuEntry read;
        readMenuEntry(root.value<QDBusArgument>(), read, 0);
        m_menu = read.children;
        emit changed();
    });
}

void SniTraySource::clickMenuEntry(const QString &item, int entry)
{
    if (item != m_menuItem || m_menuItem.isEmpty())
        return;
    QDBusMessage event = QDBusMessage::createMethodCall(m_menuService, m_menuPath, kMenu, QStringLiteral("Event"));
    event << entry << QStringLiteral("clicked") << QVariant::fromValue(QDBusVariant(0))
          << uint(QDateTime::currentSecsSinceEpoch());
    m_bus.asyncCall(event);
}

void SniTraySource::closeMenu()
{
    if (m_menuItem.isEmpty())
        return;
    for (const char *signal : {"LayoutUpdated", "ItemsPropertiesUpdated"})
        m_bus.disconnect(m_menuService, m_menuPath, kMenu, QLatin1String(signal), this, SLOT(fetchMenu()));
    m_menuItem.clear();
    m_menu.clear();
    emit changed();
}

#include "sni_tray_source.moc"
