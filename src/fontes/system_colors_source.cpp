#include "system_colors_source.h"

#include <QDBusArgument>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>

namespace {
const QString kService = QStringLiteral("org.freedesktop.portal.Desktop");
const QString kPath = QStringLiteral("/org/freedesktop/portal/desktop");
const QString kInterface = QStringLiteral("org.freedesktop.portal.Settings");
const QString kAppearance = QStringLiteral("org.freedesktop.appearance");

// Um valor que chega dentro de outro: o QtDBus entrega variantes e estruturas embrulhados.
QVariant unwrap(QVariant value)
{
    while (value.metaType() == QMetaType::fromType<QDBusVariant>())
        value = value.value<QDBusVariant>().variant();
    return value;
}
}

PortalSystemColors::PortalSystemColors(const QDBusConnection &bus, QObject *parent)
    : SystemColorsSource(parent)
    , m_bus(bus)
{
    // Sem o registro, o QtDBus não lê a resposta a{sa{sv}} de ReadAll.
    qDBusRegisterMetaType<QMap<QString, QVariantMap>>();
    m_bus.connect(kService, kPath, kInterface, QStringLiteral("SettingChanged"), this,
                  SLOT(settingChanged(QString, QString, QDBusVariant)));

    // O portal pode subir depois da Ilha, que inicia com a sessão: lê de novo quando ele chega.
    auto *arrival = new QDBusServiceWatcher(kService, m_bus, QDBusServiceWatcher::WatchForRegistration, this);
    connect(arrival, &QDBusServiceWatcher::serviceRegistered, this, &PortalSystemColors::read);
    read();
}

void PortalSystemColors::read()
{
    auto call = QDBusMessage::createMethodCall(kService, kPath, kInterface, QStringLiteral("ReadAll"));
    call << QStringList{kAppearance};
    call.setAutoStartService(false); // ler não pode iniciar serviço nenhum
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusPendingReply<QMap<QString, QVariantMap>> reply = *w;
        if (reply.isError())
            return;
        const QVariantMap values = reply.value().value(kAppearance);
        for (auto it = values.begin(); it != values.end(); ++it)
            apply(it.key(), it.value());
        m_available = true;
        emit changed();
    });
}

void PortalSystemColors::settingChanged(const QString &group, const QString &key,
                                        const QDBusVariant &value)
{
    if (group == kAppearance && apply(key, value.variant()))
        emit changed();
}

bool PortalSystemColors::apply(const QString &key, const QVariant &wrapped)
{
    const QVariant value = unwrap(wrapped);
    if (key == QLatin1String("color-scheme")) {
        // 0 sem preferência, 1 escuro, 2 claro.
        const bool dark = value.toUInt() != 2;
        if (dark == m_dark)
            return false;
        m_dark = dark;
        return true;
    }
    if (key == QLatin1String("accent-color")) {
        // (ddd), vermelho, verde e azul de 0 a 1; fora disso, sem cor de destaque.
        QColor accent;
        if (value.metaType() == QMetaType::fromType<QDBusArgument>()) {
            const auto argument = value.value<QDBusArgument>();
            double r = -1, g = -1, b = -1;
            argument.beginStructure();
            argument >> r >> g >> b;
            argument.endStructure();
            if (r >= 0 && r <= 1 && g >= 0 && g <= 1 && b >= 0 && b <= 1)
                accent = QColor::fromRgbF(r, g, b);
        }
        if (accent == m_accent)
            return false;
        m_accent = accent;
        return true;
    }
    return false;
}
