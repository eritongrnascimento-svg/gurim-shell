#include "kwin_window_state.h"

#include "dbus_calls.h"

#include <KConfig>
#include <KConfigGroup>

#include <QCoreApplication>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>

namespace {
const QString kKWin = QStringLiteral("org.kde.KWin");

QDBusMessage scripting(const QString &method, const QVariantList &arguments = {})
{
    QDBusMessage call = QDBusMessage::createMethodCall(kKWin, QStringLiteral("/Scripting"),
                                                       QStringLiteral("org.kde.kwin.Scripting"), method);
    call.setArguments(arguments);
    return call;
}

QRect rect(const QJsonObject &o, const char *x = "x", const char *y = "y", const char *w = "w",
           const char *h = "h")
{
    return QRect(o.value(QLatin1String(x)).toInt(), o.value(QLatin1String(y)).toInt(),
                 o.value(QLatin1String(w)).toInt(), o.value(QLatin1String(h)).toInt());
}

// Uma janela ou superfície da própria Ilha. Pelo processo, não pelo nome: uma cópia renomeada
// (ilha-239e2c1) tem outra classe (mod: OnForegroundChanged, 101196).
bool own(const QJsonObject &o)
{
    return o.value(QLatin1String("pid")).toInteger() == QCoreApplication::applicationPid();
}
}

KWinWindowState::KWinWindowState(const QDBusConnection &bus, const QString &scriptFile, QObject *parent)
    : WindowStateSource(parent), m_bus(bus), m_scriptFile(scriptFile)
{
    if (!m_bus.registerObject(kPath, this, QDBusConnection::ExportScriptableSlots)
        || !m_bus.registerService(kService)) {
        qWarning("Ilha: não consegui o nome %s no D-Bus; o estado das janelas fica indisponível.",
                 qPrintable(kService));
        return;
    }
    // O KWin responde a uma chamada em 25 s: o script espera menos que isso.
    m_keepAlive.setSingleShot(true);
    m_keepAlive.setInterval(20000);
    connect(&m_keepAlive, &QTimer::timeout, this, &KWinWindowState::answer);
    // O KWin reiniciou: o script se foi com ele.
    auto *watcher = new QDBusServiceWatcher(kKWin, m_bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceUnregistered, this, &KWinWindowState::lose);
    connect(watcher, &QDBusServiceWatcher::serviceRegistered, this, &KWinWindowState::loadScript);
    loadScript();
}

KWinWindowState::~KWinWindowState()
{
    setFocusFollowsMouse(false); // a política de foco de antes volta ao sair
    if (!m_scriptFile.isEmpty())
        m_bus.send(scripting(QStringLiteral("unloadScript"), {kScriptName}));
    m_bus.unregisterObject(kPath);
    m_bus.unregisterService(kService);
}

void KWinWindowState::loadScript()
{
    if (m_scriptFile.isEmpty())
        return;
    // Uma cópia anterior (a Ilha travou, ou o usuário a ligou à mão) sai antes: só uma informa.
    m_bus.asyncCall(scripting(QStringLiteral("unloadScript"), {kScriptName}));
    tryLoad(5);
}

// O KWin pode recusar o nome enquanto ainda desfaz a cópia anterior: tenta de novo um pouco
// depois, algumas vezes. O script só é posto para rodar depois de carregado.
void KWinWindowState::tryLoad(int attemptsLeft)
{
    auto *loaded = new QDBusPendingCallWatcher(
        m_bus.asyncCall(scripting(QStringLiteral("loadScript"), {m_scriptFile, kScriptName})), this);
    connect(loaded, &QDBusPendingCallWatcher::finished, this, [this, attemptsLeft](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        const QDBusPendingReply<int> id = *call;
        if (!id.isError() && id.value() >= 0) {
            m_bus.asyncCall(scripting(QStringLiteral("start")));
            return;
        }
        // Sem o KWin no barramento não há o que repetir: a volta dele carrega o script.
        if (id.isError() && id.error().type() == QDBusError::ServiceUnknown)
            return;
        if (attemptsLeft > 1) {
            QTimer::singleShot(300, this, [this, attemptsLeft] { tryLoad(attemptsLeft - 1); });
            return;
        }
        qWarning("Ilha: o KWin não carregou o script das janelas (%s).",
                 qPrintable(id.isError() ? id.error().message() : QStringLiteral("recusado")));
    });
}

void KWinWindowState::lose()
{
    if (!m_available)
        return;
    m_available = false;
    m_windows.clear();
    m_screens.clear();
    m_foreground = {};
    m_mouseScreen.clear();
    m_panels.clear();
    m_appWindows.clear();
    m_tiling.clear();
    m_tilingReported = false;
    m_requests = {};
    emit changed();
}

void KWinWindowState::request(const QJsonObject &request)
{
    if (m_requests.size() >= 16) // sem script ninguém os pega: não deixa crescer
        m_requests.removeFirst();
    m_requests.append(request);
    if (m_isWaiting)
        answer();
}

void KWinWindowState::setTilingLayout(const QString &screen, const QString &layout)
{
    request({{QStringLiteral("op"), QStringLiteral("mosaicLayout")}, {QStringLiteral("screen"), screen}, {QStringLiteral("layout"), layout}});
}

void KWinWindowState::setTiling(const QString &screen, bool on)
{
    request({{QStringLiteral("op"), QStringLiteral("mosaicTiling")}, {QStringLiteral("screen"), screen}, {QStringLiteral("on"), on}});
}

void KWinWindowState::setTilingAll(bool on)
{
    request({{QStringLiteral("op"), QStringLiteral("mosaicAll")}, {QStringLiteral("on"), on}});
}

void KWinWindowState::toggleMonocle(const QString &screen)
{
    request({{QStringLiteral("op"), QStringLiteral("monocle")}, {QStringLiteral("screen"), screen}});
}

void KWinWindowState::openTileEditor()
{
    // Um atalho global do KWin; quem o atende é o kglobalaccel (a mesma via da Visão geral, em
    // kwin_desktops.cpp). O nome da ação é o que o KWin registra para o Meta+T.
    DBusCalls::call(m_bus, QStringLiteral("org.kde.kglobalaccel"), QStringLiteral("/component/kwin"),
                    QStringLiteral("org.kde.kglobalaccel.Component"), QStringLiteral("invokeShortcut"),
                    {QStringLiteral("Edit Tiles")});
}

// Mod: o masir (KomorebiMasir, 40758), que faz o foco seguir o mouse. No KWin é a política de
// foco do kwinrc, que ele relê por reconfigure. A de antes fica no arquivo de estado da Ilha (nunca
// no kwinrc), para voltar mesmo se a Ilha reiniciar ou cair com a opção ligada; sem arquivo de
// estado, nada se faz (não há onde guardá-la).
void KWinWindowState::setFocusFollowsMouse(bool on)
{
    if (m_stateFile.isEmpty())
        return;
    KConfig state(m_stateFile, KConfig::SimpleConfig);
    KConfigGroup mine = state.group(QStringLiteral("Mosaico"));
    const bool kept = mine.hasKey("FocusPolicyBefore");
    if (!on && !kept)
        return;
    KConfig config(m_kwinConfigFile.isEmpty() ? QStringLiteral("kwinrc") : m_kwinConfigFile, KConfig::NoGlobals);
    KConfigGroup group = config.group(QStringLiteral("Windows"));
    const int now = group.readEntry("FocusPolicy", 0);
    if (on) {
        if (now == 1)
            return; // já segue (de outra origem, ou já ligado por nós: o guardado continua valendo)
        mine.writeEntry("FocusPolicyBefore", now);
        state.sync(); // guardado antes de mexer no kwinrc: se a Ilha cair no meio, ainda volta
        group.writeEntry("FocusPolicy", 1);
    } else {
        // Se a pessoa mudou a política enquanto isso (não é mais 1), é dela: só esquecemos a nossa.
        const bool ours = now == 1;
        if (ours)
            group.writeEntry("FocusPolicy", mine.readEntry("FocusPolicyBefore", 0));
        config.sync();
        mine.deleteEntry("FocusPolicyBefore");
        state.sync();
        if (!ours)
            return;
    }
    config.sync();
    DBusCalls::call(m_bus, kKWin, QStringLiteral("/KWin"), kKWin, QStringLiteral("reconfigure"), {});
}

QString KWinWindowState::takeRequests()
{
    const QString text = QString::fromUtf8(QJsonDocument(m_requests).toJson(QJsonDocument::Compact));
    m_requests = {};
    return text;
}

void KWinWindowState::answer()
{
    if (!m_isWaiting)
        return;
    m_isWaiting = false;
    m_keepAlive.stop();
    m_bus.send(m_waiting.createReply(takeRequests()));
}

// Uma pergunta nova toma o lugar da anterior (o script recarregado): a velha recebe "[]".
QString KWinWindowState::Pedir(const QDBusMessage &message)
{
    answer();
    if (!m_requests.isEmpty())
        return takeRequests();
    message.setDelayedReply(true);
    m_waiting = message;
    m_isWaiting = true;
    m_keepAlive.start();
    return {};
}

void KWinWindowState::Informar(const QString &json)
{
    // Qualquer programa da sessão pode chamar: só entra o que tem a forma esperada.
    const QJsonObject report = QJsonDocument::fromJson(json.toUtf8()).object();
    if (report.value(QLatin1String("v")).toInt() != 1 || !report.value(QLatin1String("windows")).isArray()
        || !report.value(QLatin1String("screens")).isArray())
        return;

    m_windows.clear();
    for (const QJsonValue &value : report.value(QLatin1String("windows")).toArray()) {
        const QJsonObject o = value.toObject();
        if (own(o))
            continue;
        m_windows.append({rect(o), o.value(QLatin1String("max")).toBool(), o.value(QLatin1String("full")).toBool(),
                          o.value(QLatin1String("id")).toString(), o.value(QLatin1String("title")).toString()});
    }
    m_screens.clear();
    for (const QJsonValue &value : report.value(QLatin1String("screens")).toArray()) {
        const QJsonObject o = value.toObject();
        m_screens.append({rect(o), rect(o, "ax", "ay", "aw", "ah"), o.value(QLatin1String("name")).toString()});
    }
    m_mouseScreen = report.value(QLatin1String("mouse")).toString();
    // Os apps abertos, para a dock: sem as janelas da própria Ilha (as Configurações). Como o resto
    // do que vem de outro programa, com limite: 256 janelas e textos curtos.
    m_appWindows.clear();
    for (const QJsonValue &value : report.value(QLatin1String("apps")).toArray()) {
        const QJsonObject o = value.toObject();
        if (own(o) || m_appWindows.size() >= 256)
            continue;
        m_appWindows.append({o.value(QLatin1String("id")).toString().left(64), o.value(QLatin1String("app")).toString().left(128),
                             o.value(QLatin1String("cls")).toString().left(128), o.value(QLatin1String("title")).toString().left(256),
                             o.value(QLatin1String("min")).toBool(), o.value(QLatin1String("att")).toBool(),
                             o.value(QLatin1String("here")).toBool(true)});
    }
    m_panels.clear();
    for (const QJsonValue &value : report.value(QLatin1String("panels")).toArray())
        m_panels.append(rect(value.toObject()));
    const QJsonObject active = report.value(QLatin1String("active")).toObject();
    // A Ilha na frente (um painel aberto, as Configurações) não muda quem está na frente.
    // shortcut: se aquele app fecha enquanto isso, ele fica até outro ser ativado.
    if (!own(active))
        m_foreground = {active.value(QLatin1String("app")).toString(), active.value(QLatin1String("title")).toString(),
                        rect(active), active.value(QLatin1String("max")).toBool(),
                        active.value(QLatin1String("full")).toBool(),
                        active.value(QLatin1String("normal")).toBool(true), active.value(QLatin1String("desk")).toBool(),
                        active.value(QLatin1String("id")).toString()};
    // O mosaico (mod: ReadKomorebiState, 64658): só quando o KWin o oferece (o script manda `mosaic`
    // assim). Como o mod, o que vem de outro programa tem limite: 16 monitores (64667), textos
    // curtos (64684) e as áreas que o KWin deixa criar, 20 (o mod, 9 do komorebi).
    m_tilingReported = report.value(QLatin1String("mosaic")).isArray();
    m_tiling.clear();
    const QJsonArray monitors = report.value(QLatin1String("mosaic")).toArray();
    for (qsizetype i = 0; i < monitors.size() && i < 16; ++i) {
        const QJsonObject o = monitors.at(i).toObject();
        TilingMonitor monitor;
        monitor.screen = o.value(QLatin1String("name")).toString().left(64);
        monitor.geometry = rect(o);
        monitor.current = o.value(QLatin1String("desktop")).toString();
        monitor.layout = o.value(QLatin1String("layout")).toString().left(64);
        monitor.monocle = o.value(QLatin1String("monocle")).toBool();
        const QJsonArray desktops = o.value(QLatin1String("desktops")).toArray();
        for (qsizetype j = 0; j < desktops.size() && j < 20; ++j) {
            const QJsonObject d = desktops.at(j).toObject();
            monitor.desktops.append({d.value(QLatin1String("id")).toString(), d.value(QLatin1String("name")).toString().left(32),
                                     d.value(QLatin1String("windows")).toBool()});
        }
        m_tiling.append(monitor);
    }
    // O que o script guarda em memória (a forma de cada monitor e o monocle) fica aqui, e um script
    // recarregado (boot) o recebe de volta, antes de o relato dele valer.
    if (report.value(QLatin1String("boot")).toBool()) {
        if (!m_saved.isEmpty() || !m_monocle.isEmpty())
            request({{QStringLiteral("op"), QStringLiteral("restore")}, {QStringLiteral("saved"), m_saved}, {QStringLiteral("mono"), m_monocle}});
    } else if (m_tilingReported) {
        m_saved = {};
        m_monocle = {};
        for (qsizetype i = 0; i < monitors.size() && i < 16; ++i) {
            const QJsonObject o = monitors.at(i).toObject();
            const QString name = o.value(QLatin1String("name")).toString().left(64);
            const QJsonValue shape = o.value(QLatin1String("saved"));
            // Quem chama é qualquer programa da sessão: só uma forma de tamanho razoável é guardada.
            if (shape.isArray() && QJsonDocument(shape.toArray()).toJson(QJsonDocument::Compact).size() <= 2000)
                m_saved.insert(name, shape);
            if (o.value(QLatin1String("monoId")).isString())
                m_monocle.insert(name, o.value(QLatin1String("monoId")).toString().left(64));
        }
    }
    m_available = true;
    emit changed();
}
