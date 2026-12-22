#include "desktop_margins.h"

#include "dbus_calls.h"

#include <QDBusServiceWatcher>

namespace {
const QString kService = QStringLiteral("org.kde.plasmashell");
}

DesktopMargins::DesktopMargins(const QDBusConnection &bus, QObject *parent)
    : QObject(parent)
    , m_bus(bus)
{
    m_timer.setSingleShot(true);
    m_timer.setInterval(400); // as peças mudam juntas (troca de estilo): um script só
    connect(&m_timer, &QTimer::timeout, this, &DesktopMargins::send);
    // O plasmashell reiniciado lê a configuração gravada; mesmo assim manda de novo, por garantia.
    auto *watcher = new QDBusServiceWatcher(kService, m_bus, QDBusServiceWatcher::WatchForRegistration, this);
    connect(watcher, &QDBusServiceWatcher::serviceRegistered, this, [this] {
        m_sent.clear();
        QTimer::singleShot(3000, this, [this] { m_timer.start(); });
    });
}

QString DesktopMargins::key(const QRect &screen)
{
    return QStringLiteral("%1,%2,%3,%4").arg(screen.x()).arg(screen.y()).arg(screen.width()).arg(screen.height());
}

void DesktopMargins::set(const QRect &screen, const QString &piece, const QMargins &margins)
{
    const QString k = key(screen);
    m_screens.insert(k, screen);
    QHash<QString, QMargins> &pieces = m_pieces[k];
    if (pieces.contains(piece) && pieces.value(piece) == margins)
        return;
    pieces.insert(piece, margins);
    m_timer.start();
}

void DesktopMargins::forget(const QRect &screen, const QString &piece)
{
    const QString k = key(screen);
    if (m_pieces.contains(k) && m_pieces[k].remove(piece))
        m_timer.start();
}

QMargins DesktopMargins::total(const QRect &screen) const
{
    QMargins t;
    for (const QMargins &m : m_pieces.value(key(screen))) {
        t.setLeft(std::max(t.left(), m.left()));
        t.setTop(std::max(t.top(), m.top()));
        t.setRight(std::max(t.right(), m.right()));
        t.setBottom(std::max(t.bottom(), m.bottom()));
    }
    return t;
}

QString DesktopMargins::script(const QRect &screen, const QMargins &m)
{
    // Os desktops desta tela (todas as atividades). Só grava se mudou: escrever recarrega o desktop.
    return QStringLiteral(
               "var ds = desktops().filter(function (d) {\n"
               "    var r = screenGeometry(d.screen);\n"
               "    return r.x == %1 && r.y == %2 && r.width == %3 && r.height == %4;\n"
               "});\n"
               "var m = {gurimMargemTopo: %5, gurimMargemBase: %6, gurimMargemEsquerda: %7, gurimMargemDireita: %8};\n"
               "ds.forEach(function (d) {\n"
               "    d.currentConfigGroup = [\"General\"];\n"
               "    var mudou = false;\n"
               "    for (var k in m) {\n"
               "        if (parseInt(d.readConfig(k, 0)) != m[k]) { d.writeConfig(k, m[k]); mudou = true; }\n"
               "    }\n"
               "    if (mudou) { try { d.reloadConfig(); } catch (e) {} }\n"
               "});\n"
               "print(ds.length);\n")
        .arg(screen.x())
        .arg(screen.y())
        .arg(screen.width())
        .arg(screen.height())
        .arg(m.top())
        .arg(m.bottom())
        .arg(m.left())
        .arg(m.right());
}

void DesktopMargins::send()
{
    for (auto it = m_screens.cbegin(); it != m_screens.cend(); ++it) {
        const QMargins t = total(it.value());
        if (m_sent.contains(it.key()) && m_sent.value(it.key()) == t)
            continue;
        const QString k = it.key();
        DBusCalls::call(m_bus, kService, QStringLiteral("/PlasmaShell"), QStringLiteral("org.kde.PlasmaShell"),
                        QStringLiteral("evaluateScript"), {script(it.value(), t)}, this,
                        [this, k, t](const QDBusMessage &reply) {
                            // Sem plasmashell (ou recusou): tenta de novo quando ele voltar.
                            if (reply.type() == QDBusMessage::ReplyMessage)
                                m_sent.insert(k, t);
                        });
    }
}
