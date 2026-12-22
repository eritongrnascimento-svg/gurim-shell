#include "shortcut_source.h"

#include <KGlobalAccel>
#include <KGlobalShortcutInfo>
#include <QAction>
#include <QDBusArgument>
#include <QDBusMetaType>
#include <QDBusObjectPath>

#include <algorithm>
#include <memory>

#include "dbus_calls.h"

static const QString kComponent = QStringLiteral("ilha");

// Como aparece em Configurações do Sistema → Atalhos.
static QAction *globalAction(QObject *parent, const QString &name, const QString &text)
{
    auto *action = new QAction(parent);
    action->setObjectName(name);
    action->setText(text);
    action->setProperty("componentName", kComponent);
    action->setProperty("componentDisplayName", QStringLiteral("Ilha"));
    return action;
}

// Vazio tira o atalho, também o que o KGlobalAccel lembra de outra partida (uma tecla que era
// livre e agora é de outro programa). removeAllShortcuts nada faz com uma ação que este
// processo não registrou (KGlobalAccelPrivate::remove), daí o setShortcut vazio antes.
static void setGlobalShortcut(QAction *action, const QKeySequence &keys)
{
    if (!keys.isEmpty()) {
        KGlobalAccel::self()->setShortcut(action, {keys}, KGlobalAccel::NoAutoloading);
        return;
    }
    KGlobalAccel::self()->setShortcut(action, {}, KGlobalAccel::NoAutoloading);
    KGlobalAccel::self()->removeAllShortcuts(action);
}

KGlobalAccelShortcuts::KGlobalAccelShortcuts(QObject *parent)
    : GlobalShortcutSource(parent),
      m_minimize(globalAction(this, QStringLiteral("minimizar"), tr("Minimizar e restaurar a ilha"))),
      m_clickThrough(globalAction(this, QStringLiteral("deixarOsCliquesPassarem"),
                                  tr("Deixar os cliques passarem pela pílula"))),
      m_notifications(globalAction(this, QStringLiteral("notificacoes"), tr("Abrir as notificações da ilha"))),
      m_control(globalAction(this, QStringLiteral("central"), tr("Abrir a Central de controle da ilha")))
{
    connect(m_minimize, &QAction::triggered, this, &GlobalShortcutSource::minimizeTriggered);
    connect(m_clickThrough, &QAction::triggered, this, &GlobalShortcutSource::clickThroughTriggered);
    connect(m_notifications, &QAction::triggered, this, [this] { emit panelTriggered(false); });
    connect(m_control, &QAction::triggered, this, [this] { emit panelTriggered(true); });
}

void KGlobalAccelShortcuts::setMinimizeShortcut(const QKeySequence &keys) { setGlobalShortcut(m_minimize, keys); }

void KGlobalAccelShortcuts::setClickThroughShortcut(const QKeySequence &keys)
{
    setGlobalShortcut(m_clickThrough, keys);
}

void KGlobalAccelShortcuts::setPanelShortcut(bool control, const QKeySequence &keys)
{
    setGlobalShortcut(control ? m_control : m_notifications, keys);
}

void KGlobalAccelShortcuts::setCommandShortcuts(const QList<QKeySequence> &keys)
{
    constexpr int kMax = 16;
    // Um lugar por comando com teclas, criado ao precisar; os que sobram ficam sem teclas.
    for (int slot = 0; slot < std::min<int>(keys.size(), kMax); ++slot) {
        if (slot >= m_commands.size()) {
            QAction *action = globalAction(this, QStringLiteral("comando%1").arg(slot + 1), tr("Comando %1 da ilha").arg(slot + 1));
            connect(action, &QAction::triggered, this, [this, slot] { emit commandTriggered(slot); });
            m_commands << action;
        }
        setGlobalShortcut(m_commands[slot], keys[slot]);
    }
    for (int slot = keys.size(); slot < m_commands.size(); ++slot)
        setGlobalShortcut(m_commands[slot], {});
}

QString KGlobalAccelShortcuts::takenBy(const QKeySequence &keys) const
{
    if (keys.isEmpty())
        return {};
    const QList<KGlobalShortcutInfo> owners = KGlobalAccel::globalShortcutsByKey(keys);
    // Só um programa aberto conta, como no mod (ShortcutTaken, linhas 104625-104641: só o
    // registro vivo do RegisterHotKey); a tecla de um componente inativo fica com a Ilha.
    // shortcut: globalShortcutsByKey devolve um componente só; se for um inativo e outro ativo
    // também tiver a tecla, este não é visto. Consultar allComponents se isso aparecer.
    for (const KGlobalShortcutInfo &owner : owners)
        if (owner.componentUniqueName() != kComponent && KGlobalAccel::isComponentActive(owner.componentUniqueName()))
            return owner.componentFriendlyName() + QStringLiteral(": ") + owner.friendlyName();
    return {};
}

void KGlobalAccelShortcuts::readPlasmaShortcuts()
{
    readGlobalShortcuts(QDBusConnection::sessionBus(), this,
                        [this](const QList<QStringList> &found, bool ok) { emit plasmaShortcutsRead(found, ok); });
}

// Pela interface D-Bus, não pela KGlobalAccel (ela não lista os componentes): allComponents e,
// de cada um, allShortcutInfos, a(ssssssaiai) (KGlobalShortcutInfo: ação, nome, componente,
// nome do componente, contexto, nome do contexto, teclas e teclas padrão).
void readGlobalShortcuts(const QDBusConnection &bus, QObject *context,
                         const std::function<void(const QList<QStringList> &, bool)> &done)
{
    const QString service = QStringLiteral("org.kde.kglobalaccel");
    DBusCalls::call(bus, service, QStringLiteral("/kglobalaccel"), QStringLiteral("org.kde.KGlobalAccel"),
                    QStringLiteral("allComponents"), {}, context, [bus, service, context, done](const QDBusMessage &reply) {
        // Sem o serviço, ou com a interface mudada, não respondeu (decisão 0002).
        if (reply.type() != QDBusMessage::ReplyMessage || reply.signature() != QLatin1String("ao")) {
            done({}, false);
            return;
        }
        const auto paths = qdbus_cast<QList<QDBusObjectPath>>(reply.arguments().value(0));
        if (paths.isEmpty()) {
            done({}, true);
            return;
        }
        // Cada componente no seu lugar, para a ordem não depender de quem responde antes.
        auto each = std::make_shared<QList<QList<QStringList>>>(paths.size());
        auto waiting = std::make_shared<qsizetype>(paths.size());
        auto changed = std::make_shared<bool>(false);
        for (qsizetype i = 0; i < paths.size(); ++i) {
            DBusCalls::call(bus, service, paths[i].path(), QStringLiteral("org.kde.kglobalaccel.Component"),
                            QStringLiteral("allShortcutInfos"), {}, context, [i, each, waiting, changed, done](const QDBusMessage &r) {
                if (r.type() == QDBusMessage::ReplyMessage && r.signature() != QLatin1String("a(ssssssaiai)"))
                    *changed = true;
                else if (r.type() == QDBusMessage::ReplyMessage) {
                    const QDBusArgument infos = r.arguments().value(0).value<QDBusArgument>();
                    infos.beginArray();
                    while (!infos.atEnd()) {
                        QString action, name, component, componentName, ctx, ctxName;
                        QList<int> keys, defaults;
                        infos.beginStructure();
                        infos >> action >> name >> component >> componentName >> ctx >> ctxName >> keys >> defaults;
                        infos.endStructure();
                        for (const int key : keys)
                            if (key != 0)
                                (*each)[i].append({QKeySequence(key).toString(QKeySequence::NativeText),
                                                   componentName + QStringLiteral(": ") + name});
                    }
                    infos.endArray();
                }
                if (--*waiting == 0) {
                    QList<QStringList> found;
                    for (const auto &list : *each)
                        found += list;
                    done(*changed ? QList<QStringList>() : found, !*changed);
                }
            });
        }
    });
}
