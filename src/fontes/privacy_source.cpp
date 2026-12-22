#include "privacy_source.h"

void PrivacySource::setWanted(QObject *client, bool wanted)
{
    const bool was = watching();
    if (wanted && !m_clients.contains(client)) {
        m_clients.insert(client);
        connect(client, &QObject::destroyed, this, [this](QObject *gone) { setWanted(gone, false); });
    } else if (!wanted) {
        m_clients.remove(client);
    }
    if (watching() && !was) {
        start();
    } else if (!watching() && was) {
        stop();
        // Mod 110649: sem o vigia, o que ele sabia some.
        if (!m_apps.isEmpty()) {
            m_apps.clear();
            emit changed();
        }
    }
}

void PrivacySource::publish(const QStringList &apps, const QString &unavailable, const QString &limit)
{
    const QStringList names = distinct(apps);
    const bool reasonChanged = unavailable != m_unavailable || limit != m_limit;
    const bool appsChanged = names != m_apps;
    m_apps = names;
    m_unavailable = unavailable;
    m_limit = limit;
    if (appsChanged)
        emit changed();
    if (reasonChanged)
        emit availableChanged();
}

QStringList PrivacySource::distinct(const QStringList &names)
{
    QStringList out;
    for (const QString &name : names) {
        const QString trimmed = name.trimmed();
        if (!trimmed.isEmpty() && !out.contains(trimmed))
            out << trimmed;
    }
    return out;
}
