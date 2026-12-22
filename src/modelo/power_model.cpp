#include "power_model.h"

#include <utility>

PowerModel::PowerModel(QObject *parent)
    : QObject(parent)
{
    m_runTimer.setSingleShot(true);
    m_runTimer.setInterval(kRunDelayMs);
    connect(&m_runTimer, &QTimer::timeout, this, [this] {
        const int action = std::exchange(m_pending, -1);
        // O sistema pode ter deixado de permitir nesses 380 ms.
        if (usable(action))
            emit runRequested(action);
    });
}

QString PowerModel::name(int action)
{
    switch (action) {
    case Sleep: return tr("Suspender"); // mod 49432
    case Hibernate: return tr("Hibernar");
    case Restart: return tr("Reiniciar");
    case ShutDown: return tr("Desligar");
    case Lock: return tr("Bloquear");
    default: return tr("Sair");
    }
}

// Os ícones do mod (Glyph, 49412): 0xE708, 0xE74E, 0xE777, o de energia, 0xE72E e 0xF3B1.
QString PowerModel::iconName(int action)
{
    switch (action) {
    case Sleep: return QStringLiteral("moon");
    case Hibernate: return QStringLiteral("hibernate");
    case Restart: return QStringLiteral("update-restore");
    case ShutDown: return QStringLiteral("power");
    case Lock: return QStringLiteral("lock");
    default: return QStringLiteral("sign-out");
    }
}

QString PowerModel::tip()
{
    return tr("Botão de desligar"); // mod: kPillGroupInfo, 42101
}

QString PowerModel::hint()
{
    return tr("Apps com trabalho não salvo podem impedir."); // mod: Hint, 49486
}

QString PowerModel::question() const
{
    switch (m_confirm) { // mod: Question, 49446
    case Restart: return tr("Reiniciar agora?");
    case ShutDown: return tr("Desligar agora?");
    case SignOut: return tr("Sair agora?");
    default: return {};
    }
}

QString PowerModel::confirmName() const
{
    return m_confirm < 0 ? QString() : name(m_confirm); // mod: ConfirmName, 49457: o mesmo nome
}

bool PowerModel::usable(int action) const
{
    return action >= 0 && action < Count && m_on[action] && m_allowed[action];
}

bool PowerModel::asks(int action) const
{
    return m_confirmWanted && (action == Restart || action == ShutDown || action == SignOut);
}

bool PowerModel::anyUsable() const
{
    for (int i = 0; i < Count; ++i)
        if (usable(i))
            return true;
    return false;
}

int PowerModel::only() const
{
    int found = -1;
    for (int i = 0; i < Count; ++i) {
        if (!usable(i))
            continue;
        if (found >= 0)
            return -1;
        found = i;
    }
    return found;
}

bool PowerModel::runsOnClick() const
{
    const int one = only();
    return one >= 0 && !asks(one);
}

QVariantList PowerModel::rows() const
{
    QVariantList rows;
    bool above = false, separated = false;
    for (int i = 0; i < Count; ++i) {
        if (!m_on[i])
            continue;
        // Bloquear e sair ficam à parte dos outros, quando os dois grupos aparecem (49532).
        const bool separator = i >= Lock && above && !separated;
        separated = separated || separator;
        above = above || i < Lock;
        rows.append(QVariantMap{{QStringLiteral("action"), i},
                                {QStringLiteral("name"), name(i)},
                                {QStringLiteral("icon"), iconName(i)},
                                {QStringLiteral("allowed"), m_allowed[i]},
                                {QStringLiteral("separator"), separator}});
    }
    return rows;
}

// Muda o que o item e o clique dependem, e avisa se foi o caso.
void PowerModel::apply(const std::function<void()> &change)
{
    const bool shown = itemShown(), clicks = runsOnClick();
    change();
    if (m_confirm >= 0 && !usable(m_confirm))
        m_confirm = -1;
    emit changed();
    if (shown != itemShown() || clicks != runsOnClick())
        emit shownChanged();
}

void PowerModel::setActionOn(int action, bool on)
{
    if (action < 0 || action >= Count || m_on[action] == on)
        return;
    apply([&] { m_on[action] = on; });
}

void PowerModel::setAllowed(int action, bool allowed)
{
    if (action < 0 || action >= Count || m_allowed[action] == allowed)
        return;
    apply([&] { m_allowed[action] = allowed; });
}

void PowerModel::setConfirmWanted(bool wanted)
{
    if (m_confirmWanted == wanted)
        return;
    apply([&] { m_confirmWanted = wanted; });
    // Sem a pergunta ligada, a que estava aberta deixa de valer (mod: PowerAsks, 49131).
    if (!wanted && m_confirm >= 0) {
        m_confirm = -1;
        emit changed();
    }
}

void PowerModel::setWanted(bool wanted)
{
    if (m_wanted == wanted)
        return;
    apply([&] { m_wanted = wanted; });
}

void PowerModel::panelOpened()
{
    m_confirm = -1;
    emit changed();
    emit refreshRequested();
}

void PowerModel::panelClosed()
{
    if (m_confirm < 0)
        return;
    m_confirm = -1;
    emit changed();
}

void PowerModel::run(int action)
{
    m_pending = action;
    emit closeRequested();
    m_runTimer.start();
}

void PowerModel::activate(int action)
{
    if (!usable(action))
        return;
    if (asks(action)) {
        m_confirm = m_confirm == action ? -1 : action;
        emit changed();
        return;
    }
    run(action);
}

void PowerModel::cancel()
{
    if (m_confirm < 0)
        return;
    m_confirm = -1;
    emit changed();
}

void PowerModel::confirmed()
{
    if (m_confirm >= 0 && usable(m_confirm))
        run(m_confirm);
}

bool PowerModel::escape()
{
    if (m_confirm < 0)
        return false;
    cancel();
    return true;
}

void PowerModel::runOnly()
{
    if (runsOnClick())
        emit runRequested(only());
}
