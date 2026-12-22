#include "updates_model.h"

#include <QDateTime>
#include <QVariantMap>

#include <algorithm>

qint64 UpdatesModel::now() const
{
    return m_clock ? m_clock() : QDateTime::currentMSecsSinceEpoch();
}

QVariantList UpdatesModel::everyHours() const
{
    QVariantList hours;
    for (const int h : kUpdatesEveryHours)
        hours << h;
    return hours;
}

// Um nome por linha, até 64 (mod: LoadIgnoredUpdates, 57775).
void UpdatesModel::setIgnoredText(const QString &text)
{
    QStringList names;
    for (const QString &line : text.split(u'\n')) {
        if (!line.isEmpty() && names.size() < kMaxIgnored)
            names << line;
    }
    if (names == m_ignored)
        return;
    m_ignored = names;
    notify();
}

void UpdatesModel::setEvery(int index)
{
    index = std::clamp(index, 0, int(std::size(kUpdatesEveryHours)) - 1);
    if (index == m_every)
        return;
    m_every = index;
    emit changed();
}

void UpdatesModel::setChecking(bool checking)
{
    if (checking == m_checking)
        return;
    m_checking = checking;
    notify();
}

// O que acabou de ser olhado vira a lista (mod: 58137-58160): as que foram ao Discover voltam a
// "Atualizar", como as do mod voltam ao estado 0.
void UpdatesModel::setChecked(UpdatesOutcome outcome, const QList<PackageUpdate> &updates)
{
    // As marcadas continuam marcadas (mod: 58143); a que foi atualizada e continua pedindo a mesma
    // versão espera ser fechada (mod: 58146, estado 5); o resto volta a esperar (mod: 58140).
    QHash<QString, Progress> before;
    before.swap(m_progress);
    QStringList still;
    for (const PackageUpdate &u : updates) {
        if (m_ticked.contains(u.name))
            still << u.name;
        const Progress old = before.value(u.name);
        if (old.state == UpdateState::Updating)
            m_progress.insert(u.name, old);
        else if (old.state != UpdateState::Failed && m_ran.value(u.name) == u.available)
            m_progress.insert(u.name, Progress{UpdateState::Closing, -1, 0, QString()});
    }
    m_ticked = still;
    m_updates = updates;
    m_outcome = outcome;
    m_checked = true;
    m_checking = false;
    m_checkedAt = now();
    m_inDiscover.clear();
    notify();
}

int UpdatesModel::counted() const
{
    return int(std::count_if(m_updates.begin(), m_updates.end(),
                             [this](const PackageUpdate &u) { return !m_ignored.contains(u.name); }));
}

// As ignoradas por último, cada grupo na ordem de antes (mod: GetUpdates, 57770).
QList<UpdatesModel::Row> UpdatesModel::ordered() const
{
    QList<Row> rows;
    for (const PackageUpdate &u : m_updates) {
        const Progress progress = m_progress.value(u.name);
        rows.append({u, m_ignored.contains(u.name), m_inDiscover.contains(u.name), m_ticked.contains(u.name), progress.state,
                     progress.percent, stateText(progress), progress.error});
    }
    std::stable_partition(rows.begin(), rows.end(), [](const Row &r) { return !r.ignored; });
    return rows;
}

QString UpdatesModel::statusText() const
{
    if (!m_updates.isEmpty())
        return QString();
    if (!m_checked)
        return tr("Ainda não verificado");
    if (m_outcome == UpdatesOutcome::Missing)
        return m_gurim ? tr("O Gurim Update não abriu") : tr("O PackageKit não está rodando");
    if (m_outcome == UpdatesOutcome::Failed)
        return m_gurim ? tr("O Gurim Update não conseguiu listar") : tr("O PackageKit não conseguiu listar");
    return tr("Tudo atualizado");
}

QVariantList UpdatesModel::rows() const
{
    QVariantList list;
    const int n = counted();
    QString title = m_gurim ? tr("Sistema e apps (Gurim Update)") : tr("Pacotes (PackageKit)");
    if (n)
        title += QStringLiteral("  ·  ") + QString::number(n);
    const int ticked = tickedCount();
    const QString allText = ticked ? tr("Atualizar marcados") + QStringLiteral(" (") + QString::number(ticked) + u')' : tr("Atualizar tudo");
    list << QVariantMap{{"kind", "title"}, {"text", title}, {"all", n > 1}, {"allText", allText}};
    bool inIgnored = false;
    for (const Row &row : ordered()) {
        if (row.ignored && !inIgnored) {
            inIgnored = true;
            list << QVariantMap{{"kind", "ignoredTitle"}, {"text", tr("Ignorados (não contam)")}};
        }
        // "versão  →  nova" (mod: 58605); sem a instalada, só a nova.
        const QString versions = row.update.version.isEmpty()
            ? row.update.available
            : row.update.version + QStringLiteral("  →  ") + row.update.available;
        // A caixa só com mais de uma e sem ser ignorada (mod: 58468 e 58579).
        const bool tickable = n > 1 && !row.ignored;
        list << QVariantMap{{"kind", "app"}, {"id", row.update.name}, {"name", row.update.name}, {"versions", versions},
                            {"ignored", row.ignored}, {"inDiscover", row.inDiscover}, {"tickable", tickable},
                            {"ticked", row.ticked}, {"state", int(row.state)}, {"percent", row.percent},
                            {"stateText", row.text}, {"error", row.error}};
    }
    if (m_updates.isEmpty())
        list << QVariantMap{{"kind", "status"}, {"text", statusText()},
                            {"button", m_checked && m_outcome == UpdatesOutcome::Failed}};
    list << QVariantMap{{"kind", "discover"}};
    if (m_store)
        list << QVariantMap{{"kind", "store"}};
    return list;
}

QString UpdatesModel::signature() const
{
    QString text = QString::number(m_checking) + QString::number(m_updates.size());
    for (const Row &row : ordered())
        // O estado conta, a caixa e o andamento não (mod: 58186-58188).
        text += row.update.name + QString::number(row.ignored) + QString::number(row.inDiscover) + QString::number(int(row.state));
    return text;
}

// Mudou algo: o painel se refaz, e outra lista faz o conteúdo entrar de mansinho (mod: Refresh, 58179).
void UpdatesModel::notify()
{
    const QString sig = signature();
    const bool other = sig != m_signature;
    m_signature = sig;
    emit changed();
    if (other)
        emit listChanged();
}

void UpdatesModel::panelOpened()
{
    if (!m_checking && (!m_checked || !m_inDiscover.isEmpty() || hasState(UpdateState::Done) || now() - m_checkedAt > kStaleMs))
        emit checkRequested();
}

void UpdatesModel::check()
{
    if (!m_checking)
        emit checkRequested();
}

// O texto da linha no lugar de "Atualizar" (mod: 58621-58623: "No terminal", "Feche para concluir").
QString UpdatesModel::stateText(const Progress &progress)
{
    switch (progress.state) {
    case UpdateState::Updating: {
        // PkStatusEnum: 8 baixando; 9 instalando, 10 atualizando, 16 gravando.
        const QString what = progress.status == 8 ? tr("Baixando")
            : (progress.status == 9 || progress.status == 10 || progress.status == 16) ? tr("Instalando") : tr("Atualizando");
        return progress.percent >= 0 ? what + u' ' + QString::number(progress.percent) + u'%' : what + QStringLiteral("…");
    }
    case UpdateState::Done:
        return tr("Atualizado");
    case UpdateState::Failed:
        return tr("Tentar de novo");
    case UpdateState::Closing:
        return tr("Feche para concluir");
    case UpdateState::Waiting:
        break;
    }
    return QString();
}

bool UpdatesModel::hasState(UpdateState state) const
{
    return std::any_of(m_progress.cbegin(), m_progress.cend(), [state](const Progress &p) { return p.state == state; });
}

int UpdatesModel::tickedCount() const
{
    return int(std::count_if(m_updates.begin(), m_updates.end(),
                             [this](const PackageUpdate &u) { return m_ticked.contains(u.name) && !m_ignored.contains(u.name); }));
}

// Pede ao PackageKit os pacotes (os que esperam ou falharam, não ignorados), um pedido de cada vez
// (uma transação só). O pedido desmarca as linhas (mod: 58091).
void UpdatesModel::startUpdate(const QStringList &names)
{
    if (hasState(UpdateState::Updating))
        return;
    QStringList ids;
    for (const PackageUpdate &u : std::as_const(m_updates)) {
        if (!names.contains(u.name) || m_ignored.contains(u.name) || u.id.isEmpty())
            continue;
        const UpdateState state = m_progress.value(u.name).state;
        if (state != UpdateState::Waiting && state != UpdateState::Failed)
            continue;
        m_progress.insert(u.name, Progress{UpdateState::Updating, -1, 0, QString()});
        m_ticked.removeAll(u.name);
        m_ran.insert(u.name, u.available);
        ids << u.id;
    }
    if (ids.isEmpty())
        return;
    notify();
    emit updateRequested(ids);
}

void UpdatesModel::updateApp(const QString &name)
{
    startUpdate({name});
}

// As marcadas, ou todas (não as ignoradas) (mod: 58234-58249).
void UpdatesModel::updateAll()
{
    QStringList names;
    for (const PackageUpdate &u : std::as_const(m_updates))
        if (m_ticked.contains(u.name) && !m_ignored.contains(u.name))
            names << u.name;
    if (names.isEmpty())
        for (const PackageUpdate &u : std::as_const(m_updates))
            names << u.name;
    startUpdate(names);
}

// Marcar ou desmarcar (mod: 58259-58270): só com mais de uma, e não as ignoradas.
void UpdatesModel::toggleTick(const QString &name)
{
    const bool known = std::any_of(m_updates.begin(), m_updates.end(), [&](const PackageUpdate &u) { return u.name == name; });
    if (!known || counted() <= 1 || m_ignored.contains(name) || m_progress.value(name).state == UpdateState::Updating)
        return;
    if (!m_ticked.removeOne(name))
        m_ticked << name;
    notify();
}

void UpdatesModel::setUpdateProgress(int percent, uint status)
{
    for (auto it = m_progress.begin(); it != m_progress.end(); ++it) {
        if (it->state == UpdateState::Updating) {
            it->percent = percent;
            it->status = status;
        }
    }
    notify();
}

// Acabou a transação (as linhas "atualizando"): feita, falhou (com o que o PackageKit disse), ou o
// PackageKit nem abriu e o Discover faz (issue 85).
void UpdatesModel::setUpdateEnded(UpdateResult result, const QString &detail)
{
    QStringList names;
    for (auto it = m_progress.begin(); it != m_progress.end(); ++it) {
        if (it->state != UpdateState::Updating)
            continue;
        names << it.key();
        if (result == UpdateResult::Ok) {
            *it = Progress{UpdateState::Done, 100, 0, QString()};
        } else if (result == UpdateResult::Failed) {
            *it = Progress{UpdateState::Failed, -1, 0, detail.isEmpty() ? tr("Não atualizou") : detail};
            m_ran.remove(it.key());
        }
    }
    if (result == UpdateResult::Unresponsive) {
        for (const QString &name : std::as_const(names)) {
            m_progress.remove(name);
            m_ran.remove(name);
            if (!m_inDiscover.contains(name))
                m_inDiscover << name;
        }
        notify();
        if (!names.isEmpty())
            emit discoverRequested();
        return;
    }
    notify();
}

void UpdatesModel::setGurim(bool gurimUpdate, bool store)
{
    if (gurimUpdate == m_gurim && store == m_store)
        return;
    m_gurim = gurimUpdate;
    m_store = store;
    emit changed();
}

void UpdatesModel::openStoreAndClose()
{
    emit closeRequested();
    emit storeRequested();
}

void UpdatesModel::openDiscover()
{
    emit discoverRequested();
}

void UpdatesModel::openDiscoverAndClose()
{
    emit closeRequested();
    emit discoverRequested();
}

void UpdatesModel::toggleIgnored(const QString &name)
{
    const bool ignore = !m_ignored.contains(name);
    m_ignored.removeAll(name);
    if (ignore) {
        m_ignored << name;
        m_ticked.removeAll(name); // não está mais entre as marcadas (mod: 57803)
        if (m_ignored.size() > kMaxIgnored)
            m_ignored.removeFirst();
    }
    emit ignoredChosen(ignoredText());
    notify();
}

void UpdatesModel::chooseEvery(int index)
{
    if (index < 0 || index >= int(std::size(kUpdatesEveryHours)) || index == m_every)
        return;
    m_every = index;
    emit everyChosen(index);
    emit changed();
}
