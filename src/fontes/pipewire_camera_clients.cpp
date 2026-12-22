#include "pipewire_camera_clients.h"

#include <QHash>
#include <QPair>

#include <pipewire/pipewire.h>

#include <cerrno>

namespace {
const char *lookup(const spa_dict *dict, const char *key)
{
    return dict ? spa_dict_lookup(dict, key) : nullptr;
}
QString text(const spa_dict *dict, const char *key)
{
    const char *value = lookup(dict, key);
    return value ? QString::fromUtf8(value) : QString();
}
const char *const kPortalAppId = "pipewire.access.portal.app_id";
}

struct PipeWireCameraClients::Impl {
    struct Node {
        QString mediaClass;
        QString app, portalAppId;
        qint64 pid = 0;
        uint32_t clientId = SPA_ID_INVALID;
        // Só os `Video/Source` têm o proxy (para ler o estado).
        pw_node *proxy = nullptr;
        spa_hook listener{};
        bool running = false;
        Impl *owner = nullptr;
    };
    struct Client {
        QString app, portalAppId;
        qint64 pid = 0;
    };

    pw_loop *loop = nullptr;
    pw_context *context = nullptr;
    pw_core *core = nullptr;
    pw_registry *registry = nullptr;
    spa_hook coreListener{};
    spa_hook registryListener{};
    QHash<uint32_t, Node *> nodes;
    QHash<uint32_t, Client> clients;
    QHash<uint32_t, QPair<uint32_t, uint32_t>> links; // id -> (nó que sai, nó que entra)
    PipeWireCameraClients *self = nullptr;
    bool broken = false;
    bool entered = false;

    static void onNodeInfo(void *data, const pw_node_info *info)
    {
        auto *node = static_cast<Node *>(data);
        const bool running = info->state == PW_NODE_STATE_RUNNING;
        if (running != node->running) {
            node->running = running;
            node->owner->self->m_notify.start();
        }
    }
    static constexpr pw_node_events nodeEvents = {.version = PW_VERSION_NODE_EVENTS, .info = onNodeInfo};

    void drop(uint32_t id)
    {
        if (Node *node = nodes.take(id)) {
            if (node->proxy) {
                spa_hook_remove(&node->listener);
                pw_proxy_destroy(reinterpret_cast<pw_proxy *>(node->proxy));
            }
            delete node;
        }
        clients.remove(id);
        links.remove(id);
    }

    static void onGlobal(void *data, uint32_t id, uint32_t, const char *type, uint32_t, const spa_dict *props)
    {
        auto *impl = static_cast<Impl *>(data);
        const QByteArray kind(type);
        if (kind == PW_TYPE_INTERFACE_Client) {
            impl->clients.insert(id, {text(props, PW_KEY_APP_NAME), text(props, kPortalAppId), text(props, PW_KEY_APP_PROCESS_ID).toLongLong()});
        } else if (kind == PW_TYPE_INTERFACE_Link) {
            impl->links.insert(id, {text(props, PW_KEY_LINK_OUTPUT_NODE).toUInt(), text(props, PW_KEY_LINK_INPUT_NODE).toUInt()});
        } else if (kind == PW_TYPE_INTERFACE_Node) {
            auto *node = new Node;
            node->owner = impl;
            node->mediaClass = text(props, PW_KEY_MEDIA_CLASS);
            node->app = text(props, PW_KEY_APP_NAME);
            node->portalAppId = text(props, kPortalAppId);
            node->pid = text(props, PW_KEY_APP_PROCESS_ID).toLongLong();
            if (lookup(props, PW_KEY_CLIENT_ID))
                node->clientId = text(props, PW_KEY_CLIENT_ID).toUInt();
            if (node->mediaClass == QLatin1String("Video/Source")) {
                // Ligar ao nó só lê o estado dele; não abre a câmera.
                node->proxy = static_cast<pw_node *>(pw_registry_bind(impl->registry, id, PW_TYPE_INTERFACE_Node, PW_VERSION_NODE, 0));
                if (node->proxy)
                    pw_node_add_listener(node->proxy, &node->listener, &nodeEvents, node);
            }
            impl->drop(id);
            impl->nodes.insert(id, node);
        } else {
            return;
        }
        impl->self->m_notify.start();
    }
    static void onGlobalRemove(void *data, uint32_t id)
    {
        auto *impl = static_cast<Impl *>(data);
        impl->drop(id);
        impl->self->m_notify.start();
    }
    static constexpr pw_registry_events registryEvents = {.version = PW_VERSION_REGISTRY_EVENTS, .global = onGlobal, .global_remove = onGlobalRemove};

    static void onCoreError(void *data, uint32_t id, int, int res, const char *)
    {
        auto *impl = static_cast<Impl *>(data);
        if (id == PW_ID_CORE && (res == -EPIPE || res == -ECONNRESET))
            impl->broken = true;
    }
    static constexpr pw_core_events coreEvents = {.version = PW_VERSION_CORE_EVENTS, .error = onCoreError};
};

PipeWireCameraClients::PipeWireCameraClients(QObject *parent) : CameraClients(parent)
{
    m_notify.setSingleShot(true);
    m_notify.setInterval(0);
    connect(&m_notify, &QTimer::timeout, this, &CameraClients::changed);
}

PipeWireCameraClients::~PipeWireCameraClients()
{
    disconnectFromServer();
}

void PipeWireCameraClients::setWatching(bool watching)
{
    if (watching && !m_impl) {
        connectToServer();
    } else if (!watching) {
        disconnectFromServer();
        m_unavailable.clear();
    }
}

void PipeWireCameraClients::connectToServer()
{
    static const bool initialized = (pw_init(nullptr, nullptr), true);
    Q_UNUSED(initialized)
    m_impl = std::make_unique<Impl>();
    Impl &impl = *m_impl;
    impl.self = this;
    impl.loop = pw_loop_new(nullptr);
    impl.context = impl.loop ? pw_context_new(impl.loop, nullptr, 0) : nullptr;
    // Um cliente comum que só lê o registro: nenhum fluxo, nenhum módulo.
    impl.core = impl.context ? pw_context_connect(impl.context, nullptr, 0) : nullptr;
    if (!impl.core) {
        disconnectFromServer();
        m_unavailable = tr("o PipeWire não respondeu");
        return;
    }
    m_unavailable.clear();
    pw_core_add_listener(impl.core, &impl.coreListener, &Impl::coreEvents, &impl);
    impl.registry = pw_core_get_registry(impl.core, PW_VERSION_REGISTRY, 0);
    pw_registry_add_listener(impl.registry, &impl.registryListener, &Impl::registryEvents, &impl);
    pw_loop_enter(impl.loop);
    impl.entered = true;
    m_notifier = std::make_unique<QSocketNotifier>(pw_loop_get_fd(impl.loop), QSocketNotifier::Read);
    connect(m_notifier.get(), &QSocketNotifier::activated, this, [this] {
        pw_loop_iterate(m_impl->loop, 0);
        if (m_impl->broken) {
            disconnectFromServer();
            m_unavailable = tr("o PipeWire fechou a conexão");
            m_notify.start();
        }
    });
}

void PipeWireCameraClients::disconnectFromServer()
{
    m_notifier.reset();
    if (!m_impl)
        return;
    Impl &impl = *m_impl;
    const QList<uint32_t> ids = impl.nodes.keys();
    for (uint32_t id : ids)
        impl.drop(id);
    if (impl.registry) {
        spa_hook_remove(&impl.registryListener);
        pw_proxy_destroy(reinterpret_cast<pw_proxy *>(impl.registry));
    }
    if (impl.core) {
        spa_hook_remove(&impl.coreListener);
        pw_core_disconnect(impl.core);
    }
    if (impl.entered)
        pw_loop_leave(impl.loop);
    if (impl.context)
        pw_context_destroy(impl.context);
    if (impl.loop)
        pw_loop_destroy(impl.loop);
    m_impl.reset();
}

QList<CameraClient> PipeWireCameraClients::clients() const
{
    QList<CameraClient> out;
    if (!m_impl)
        return out;
    for (auto link = m_impl->links.cbegin(); link != m_impl->links.cend(); ++link) {
        const Impl::Node *source = m_impl->nodes.value(link->first);
        const Impl::Node *sink = m_impl->nodes.value(link->second);
        if (!source || !source->running || !source->proxy || !sink)
            continue;
        CameraClient client{sink->app, sink->portalAppId, sink->pid};
        const auto owner = m_impl->clients.constFind(sink->clientId);
        if (owner != m_impl->clients.constEnd()) {
            if (client.app.isEmpty())
                client.app = owner->app;
            if (client.portalAppId.isEmpty())
                client.portalAppId = owner->portalAppId;
            if (client.pid == 0)
                client.pid = owner->pid;
        }
        out << client;
    }
    return out;
}
