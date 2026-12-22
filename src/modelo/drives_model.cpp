#include "drives_model.h"

#include <QCoreApplication>
#include <QLocale>
#include <QVariantMap>

#include <algorithm>

QString DrivesModel::name(const DriveInfo &drive)
{
    return (drive.label.isEmpty() ? QCoreApplication::translate("DrivesModel", "Unidade USB") : drive.label)
        + QStringLiteral(" (") + drive.device + QLatin1Char(')');
}

QString DrivesModel::sizeText(qulonglong size)
{
    return QLocale().formattedDataSize(qint64(size), 1, QLocale::DataSizeSIFormat);
}

bool DrivesModel::present(const QString &key) const
{
    return std::any_of(m_drives.cbegin(), m_drives.cend(), [&key](const DriveInfo &drive) { return drive.key == key; });
}

void DrivesModel::addGone(const DriveInfo &drive)
{
    m_gone.append(drive);
    m_goneLeft = kGoneSeconds;
}

void DrivesModel::setDrives(const QList<DriveInfo> &drives)
{
    // Os que voltaram saem da lista dos que foram (mod 59884).
    m_gone.removeIf([&drives](const DriveInfo &gone) {
        return std::any_of(drives.cbegin(), drives.cend(), [&gone](const DriveInfo &d) { return d.key == gone.key; });
    });
    const QList<DriveInfo> before = m_drives;
    m_drives = drives;
    for (const DriveInfo &drive : before)
        if (!present(drive.key) && state(drive.key) == State::Removable && m_open)
            addGone(drive);
    // (59896: o que sumiu esquece como o ejetar foi.)
    for (auto it = m_states.begin(); it != m_states.end();)
        it = present(it.key()) ? std::next(it) : m_states.erase(it);
    emit changed();
}

void DrivesModel::setOpen(bool open)
{
    if (open == m_open)
        return;
    m_open = open;
    // O painel começa sem os ejetados de antes (mod 59933).
    if (!m_gone.isEmpty()) {
        m_gone.clear();
        m_goneLeft = 0;
        emit changed();
    }
}

void DrivesModel::arrived(const DriveInfo &drive)
{
    if (m_notify)
        emit noticeRequested(tr("Pendrive conectado"), name(drive), drive.key);
}

QVariantList DrivesModel::rows() const
{
    const auto text = [](State state) {
        return state == State::Ejecting    ? tr("Ejetando…")
            : state == State::Removable    ? tr("Pode remover com segurança")
            : state == State::InUse        ? tr("Em uso: feche o que está aberto nele")
                                           : QString();
    };
    const auto word = [](State state) {
        return state == State::Ejecting    ? QStringLiteral("ejecting")
            : state == State::Removable    ? QStringLiteral("removable")
            : state == State::InUse        ? QStringLiteral("inuse")
                                           : QString();
    };
    QVariantList rows;
    for (const DriveInfo &drive : m_drives) {
        const State s = state(drive.key);
        rows << QVariantMap{{QStringLiteral("key"), drive.key}, {QStringLiteral("name"), name(drive)},
                            {QStringLiteral("size"), sizeText(drive.size)}, {QStringLiteral("state"), word(s)},
                            {QStringLiteral("stateText"), text(s)}, {QStringLiteral("gone"), false}};
    }
    // Os ejetados que saíram: sempre "pode remover" (mod 60217-60227).
    for (const DriveInfo &drive : m_gone)
        rows << QVariantMap{{QStringLiteral("key"), drive.key}, {QStringLiteral("name"), name(drive)},
                            {QStringLiteral("size"), QString()}, {QStringLiteral("state"), QStringLiteral("removable")},
                            {QStringLiteral("stateText"), text(State::Removable)}, {QStringLiteral("gone"), true}};
    return rows;
}

void DrivesModel::open(const QString &key)
{
    if (!present(key))
        return;
    emit closeRequested();
    emit openRequested(key);
}

void DrivesModel::eject(const QString &key)
{
    const auto it = std::find_if(m_drives.cbegin(), m_drives.cend(), [&key](const DriveInfo &d) { return d.key == key; });
    if (!m_ejecting.isEmpty() || it == m_drives.cend())
        return;
    m_ejecting = key;
    m_ejectingDrive = *it;
    m_states.insert(key, State::Ejecting);
    emit changed();
    emit ejectRequested(key);
}

void DrivesModel::ejectDone(const QString &key, bool removable)
{
    if (key != m_ejecting)
        return;
    m_ejecting.clear();
    if (present(key)) {
        m_states.insert(key, removable ? State::Removable : State::InUse);
    } else if (removable && m_open) {
        // O sistema o tirou da lista antes de a resposta chegar: ainda diz que pode remover.
        addGone(m_ejectingDrive);
    }
    emit changed();
}

void DrivesModel::advance(double seconds)
{
    if (m_goneLeft <= 0)
        return;
    m_goneLeft -= seconds;
    if (m_goneLeft > 0)
        return;
    m_goneLeft = 0;
    if (m_gone.isEmpty())
        return;
    m_gone.clear();
    emit changed();
    // A lista fecha depois do último ejetado (mod: 59945-59950).
    if (m_drives.isEmpty())
        emit closeRequested();
}
