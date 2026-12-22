#include "kwin_blur_effect.h"

#include "dbus_calls.h"

#include <QDBusServiceWatcher>

namespace {
const QString kService = QStringLiteral("org.kde.KWin");
const QString kPath = QStringLiteral("/Effects");
const QString kInterface = QStringLiteral("org.kde.kwin.Effects");
}

KwinBlurEffect::KwinBlurEffect(const QDBusConnection &bus, int pollMs, QObject *parent)
    : BlurEffectSource(parent)
    , m_bus(bus)
{
    // O KWin que chega ou sai, e o que muda nas propriedades do /Effects (os efeitos carregados).
    auto *watcher = new QDBusServiceWatcher(kService, m_bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, [this] { refresh(); });
    m_bus.connect(kService, kPath, DBusCalls::kProperties, QStringLiteral("PropertiesChanged"), this, SLOT(refresh()));
    // shortcut: o /Effects não tem sinal de efeito carregado ou descarregado (conferido no KWin 6.8):
    // pergunta de novo a cada `pollMs`; trocar por um sinal se o KWin passar a mandar.
    m_poll.setInterval(pollMs);
    connect(&m_poll, &QTimer::timeout, this, &KwinBlurEffect::refresh);
    m_poll.start();
    refresh();
}

void KwinBlurEffect::refresh()
{
    const auto apply = [this](bool loaded) {
        if (loaded == m_loaded)
            return;
        m_loaded = loaded;
        emit changed();
    };
    DBusCalls::call(m_bus, kService, kPath, kInterface, QStringLiteral("isEffectLoaded"), {QStringLiteral("blur")}, this,
                    [this, apply](const QDBusMessage &reply) {
                        // O Gurim pode usar o fork Better Blur DX, cujo ID D-Bus é próprio. O KWin
                        // reporta o efeito padrão como não carregado nesse caso, apesar de o fork
                        // aceitar exatamente as mesmas regiões de desfoque do KWindowEffects.
                        if (reply.type() == QDBusMessage::ReplyMessage && reply.arguments().value(0).toBool()) {
                            apply(true);
                            return;
                        }
                        DBusCalls::call(m_bus, kService, kPath, kInterface, QStringLiteral("isEffectLoaded"),
                                        {QStringLiteral("better_blur_dx")}, this,
                                        [apply](const QDBusMessage &fallback) {
                                            apply(fallback.type() == QDBusMessage::ReplyMessage
                                                  && fallback.arguments().value(0).toBool());
                                        });
                    });
}
