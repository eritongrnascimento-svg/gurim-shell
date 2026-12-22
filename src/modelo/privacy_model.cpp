#include "privacy_model.h"

void PrivacyModel::setUse(const PrivacyUse &use)
{
    if (use == m_use)
        return;
    // Mod 110671-110675: sem câmera os anéis acabam; a câmera que começa a ser usada os põe a girar.
    const bool cameraStarts = m_use.camera.isEmpty() && !use.camera.isEmpty();
    const double age = use.camera.isEmpty() ? -1 : cameraStarts ? 0 : m_cameraAge;
    m_use = use;
    emit changed();
    if (age != m_cameraAge) {
        m_cameraAge = age;
        emit cameraAgeChanged();
    }
}

QStringList PrivacyModel::kinds() const
{
    QStringList kinds;
    if (!m_use.microphone.isEmpty())
        kinds << QStringLiteral("microphone");
    if (!m_use.camera.isEmpty())
        kinds << QStringLiteral("camera");
    if (!m_use.location.isEmpty())
        kinds << QStringLiteral("location");
    return kinds;
}

QString PrivacyModel::appsOf(const QString &kind) const
{
    return kind == QLatin1String("microphone") ? m_use.microphone
        : kind == QLatin1String("camera")      ? m_use.camera
        : kind == QLatin1String("location")    ? m_use.location
                                               : QString();
}

QString PrivacyModel::nameOf(const QString &kind)
{
    return kind == QLatin1String("microphone") ? tr("Microfone")
        : kind == QLatin1String("camera")      ? tr("Câmera")
        : kind == QLatin1String("location")    ? tr("Localização")
                                               : QString();
}

QString PrivacyModel::text() const
{
    QString text;
    for (const QString &kind : kinds())
        text += (text.isEmpty() ? QString() : QStringLiteral("  ·  ")) + nameOf(kind) + QStringLiteral(": ") + appsOf(kind);
    return text;
}

void PrivacyModel::advance(double seconds)
{
    if (m_cameraAge < 0)
        return;
    m_cameraAge += seconds;
    if (m_cameraAge >= kBlinkSeconds)
        m_cameraAge = -1;
    emit cameraAgeChanged();
}

void PrivacyModel::open(const QString &kind)
{
    emit settingsRequested(kind);
}
