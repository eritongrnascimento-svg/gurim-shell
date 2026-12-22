#include "island_part.h"

#include "island_model.h"
#include "molas/spring.h"

#include <algorithm>

IslandPart::IslandPart(IslandModel *island, int place, QObject *parent)
    : QObject(parent), m_island(island), m_place(place)
{
}

QList<IslandPart *> IslandPart::group() const
{
    if (m_place >= 0 && !m_island->m_notchEach)
        return m_island->notches();
    return {const_cast<IslandPart *>(this)};
}

bool IslandPart::arrowKeepsOpen() const
{
    // Só com a seta lá para desfazer (mod: ArrowPinsOn, linha 74031).
    return m_island->m_arrowKeepsOpen && m_island->m_autoHide && m_island->m_minimizeButton;
}

// Entalhes que escondem juntos: o alfinete é de todos (mod: ArrowPinned).
bool IslandPart::keptOpen() const
{
    const QList<IslandPart *> parts = group();
    return arrowKeepsOpen()
        && std::any_of(parts.begin(), parts.end(), [](const IslandPart *part) { return part->m_keptOpen; });
}

// Os tempos da escolha "Apagar a linha depois de" (mod: kLineFadeSeconds).
bool IslandPart::lineFaded() const
{
    static constexpr int kSeconds[] = {0, 30, 120, 600};
    return m_island->m_lineFade > 0 && m_minimized && !m_island->bar()
        && m_lineAloneSeconds >= kSeconds[m_island->m_lineFade] - 1e-9;
}

qreal IslandPart::lineOpacity() const
{
    return lineFaded() ? 0.0 : m_island->m_lineOpacity / 100.0;
}

void IslandPart::ageLine(double seconds)
{
    if (!m_minimized || m_pointerOnLine || m_island->bar())
        return;
    const qreal opacity = lineOpacity();
    m_lineAloneSeconds += seconds;
    if (opacity != lineOpacity())
        emit lineOpacityChanged();
}

// Só o mouse na janela, aviso, arrasto e painel contam (mod: CheckAutoHide, 103188-103199): a
// engrenagem, não; o mouse sobre ela, que está na janela, sim.
bool IslandPart::inUse() const
{
    return m_pointerOnPill || m_pointerOnLine || keptOpen() || m_pointerOnGear
        || (this == m_island->panelPart() && !m_island->m_openPanel.isEmpty())
        || (hasClock() && m_island->reminderShown());
}

// A ilha inteira mostra todos, menos os que o app em primeiro plano esconde (mod: GroupWanted).
bool IslandPart::hasClock() const
{
    if (m_place < 0)
        return !(m_island->appPlace() && m_island->appPlace()->hides(IslandModel::Clock));
    return m_island->notchOf(IslandModel::Clock) == m_place;
}

bool IslandPart::hasVolume() const
{
    if (m_place < 0)
        return !(m_island->appPlace() && m_island->appPlace()->hides(IslandModel::Volume));
    return m_island->notchOf(IslandModel::Volume) == m_place;
}

bool IslandPart::hasControlCenter() const
{
    return m_place < 0 || m_island->notchOf(IslandModel::Network) == m_place;
}

bool IslandPart::inBatteryNotch() const
{
    return m_place < 0 || m_island->notchOf(IslandModel::Battery) == m_place;
}

bool IslandPart::hasMedia() const
{
    return m_place < 0 || m_island->notchOf(IslandModel::Media) == m_place;
}

bool IslandPart::hasTray() const
{
    if (m_place < 0)
        return !(m_island->appPlace() && m_island->appPlace()->hides(IslandModel::Tray));
    return m_island->notchOf(IslandModel::Tray) == m_place;
}

QStringList IslandPart::items() const
{
    // Uma linha aparece entre dois grupos à mostra nesta parte, a primeira de várias
    // seguidas; não antes do relógio mantido no meio, que sai dali (mod: 105313).
    const QList<int> &order = m_island->currentOrder();
    QStringList list;
    qsizetype waiting = -1;
    for (qsizetype i = 0; i < order.size(); ++i) {
        const int entry = order[i];
        if (PillOrder::isLine(entry)) {
            if (!list.isEmpty() && waiting < 0 && (m_place < 0 || m_island->entryNotch(i) == m_place))
                waiting = i;
        } else if (m_island->groupShown(entry)
                   && (m_place < 0 ? !(m_island->appPlace() && m_island->appPlace()->hides(entry))
                                   : m_island->notchOf(entry) == m_place)) {
            if (waiting >= 0 && !(entry == IslandModel::Clock && m_island->m_clockCenter))
                list.append(IslandModel::itemName(order[waiting]));
            waiting = -1;
            list.append(IslandModel::itemName(entry));
        }
    }
    return list;
}

void IslandPart::setItemMiddles(const QVariantMap &middles)
{
    m_itemMiddles.clear();
    for (auto it = middles.cbegin(); it != middles.cend(); ++it)
        m_itemMiddles.insert(it.key(), it.value().toDouble());
}

std::optional<double> IslandPart::itemMiddle(const QString &item) const
{
    const auto it = m_itemMiddles.constFind(item);
    if (it == m_itemMiddles.cend())
        return std::nullopt;
    return *it;
}

bool IslandPart::empty() const
{
    // Sem grupo à mostra aqui; sem grupo, também não há linha. A bandeja, o sino e os aplicativos
    // com notificações contam: uma notificação traz o entalhe de volta.
    return m_place >= 0 && items().isEmpty();
}

bool IslandPart::hasArrow() const
{
    // A seta de minimizar no fim da pílula é uma opção (mod: linha 106219).
    if (!m_island->m_minimizeButton)
        return false;
    if (m_place < 0 || m_island->m_notchEach)
        return true;
    const IslandPart *base = m_island->notch(m_island->notchOf(IslandModel::Bell));
    if (this == base)
        return true;
    // Com a base escondida por estar vazia, a seta vai para o primeiro entalhe com itens.
    if (!base->gone())
        return false;
    for (const IslandPart *part : m_island->notches())
        if (part != base && !part->empty())
            return part == this;
    return false;
}

bool IslandPart::gone() const
{
    if (m_place < 0 || !m_island->m_notchHideEmpty || !empty() || m_gearVisible || gearLeaving())
        return false;
    // A linha da base é o único caminho de volta dos entalhes que escondem juntos.
    const bool base = m_island->notchOf(IslandModel::Bell) == m_place;
    return !(m_minimized && base && !m_island->m_notchEach);
}

bool IslandPart::lineOpens() const
{
    const int only = m_island->m_notchOpen - 1;
    if (only < 0 || m_place < 0)
        return true;
    // O entalhe escolhido não existe com esta quantidade: todas abrem.
    const QList<IslandPart *> parts = m_island->notches();
    const bool exists = std::any_of(parts.begin(), parts.end(),
                                    [only](const IslandPart *part) { return part->m_place == only; });
    return !exists || m_place == only;
}

// Pílula e linha, como no mod (CheckAutoHide, SetMinimized e OnClick).

void IslandPart::setMinimized(bool minimized)
{
    // Longe das bordas, a ilha inteira não vira linha (mod: MinimizableAt).
    if (minimized && m_place < 0 && !m_island->minimizable())
        return;
    bool changed = false;
    for (IslandPart *part : group()) {
        part->m_awaySeconds = 0;
        if (minimized == part->m_minimized)
            continue;
        changed = true;
        const bool grown = part->lineGrown();
        const qreal opacity = part->lineOpacity();
        part->m_autoHidden = false;
        part->m_lineAloneSeconds = 0;
        part->m_minimized = minimized;
        // A engrenagem continua: sai por cima da linha (mod: GearBubbleRect, 111922).
        if (minimized && part == m_island->panelPart())
            m_island->closePanel();
        emit part->minimizedChanged();
        if (grown != part->lineGrown())
            emit part->lineGrownChanged();
        if (opacity != part->lineOpacity())
            emit part->lineOpacityChanged();
    }
    if (changed)
        m_island->partChanged(this);
}

void IslandPart::setPointerOnLine(bool on)
{
    if (on == m_pointerOnLine)
        return;
    const bool grown = lineGrown();
    const qreal opacity = lineOpacity();
    m_pointerOnLine = on;
    m_lineAloneSeconds = 0; // o mouse traz a linha apagada de volta
    if (opacity != lineOpacity())
        emit lineOpacityChanged();
    if (on && m_minimized && m_island->m_autoHide && !m_island->m_lineOpensOnClick && lineOpens())
        setMinimized(false);
    // A Barra escondida com só o relógio volta com o mouse, como a linha (mod: linha 103122).
    if (on && m_island->bar() && m_island->hiddenClock() && !m_island->m_lineOpensOnClick)
        m_island->toggleMinimized();
    if (grown != lineGrown())
        emit lineGrownChanged();
}

void IslandPart::tick(double seconds)
{
    if (!m_island->m_autoHide || m_island->bar())
        return;
    // Só enquanto uma janela atrapalha (islandHideWhen); na área de trabalho, aberta.
    const bool smart = m_island->smartHide();
    const bool inTheWay = smart && m_island->windowInTheWay();
    if (m_minimized) {
        // A janela saiu: volta, se escondeu sozinha (o minimizar do usuário fica).
        if (smart && m_autoHidden && !inTheWay)
            setMinimized(false);
        return;
    }
    const QList<IslandPart *> parts = group();
    // Deixando os cliques passarem, fica à mostra: o mouse não traria a linha de volta (mod: 103176).
    if (std::any_of(parts.begin(), parts.end(), [](const IslandPart *part) { return part->inUse(); })
        || (smart && !inTheWay) || m_island->m_clickThrough) {
        m_awaySeconds = 0;
        return;
    }
    m_awaySeconds += seconds;
    // Folga para a soma de frações não atrasar um ciclo.
    if (m_awaySeconds >= m_island->m_hideDelay / 10.0 - 1e-9) {
        setMinimized(true);
        for (IslandPart *part : parts)
            part->m_autoHidden = true;
    }
}

void IslandPart::clickLine()
{
    if (m_island->bar() && m_island->hiddenClock())
        m_island->toggleMinimized();
    if (lineOpens())
        setMinimized(false);
}

void IslandPart::clickArrow()
{
    if (m_island->bar())
        return;
    if (arrowKeepsOpen()) {
        const bool kept = !keptOpen();
        for (IslandPart *part : group()) {
            part->m_keptOpen = false;
            part->m_awaySeconds = 0;
        }
        m_keptOpen = kept;
        for (IslandPart *part : group())
            emit part->arrowChanged();
        return;
    }
    setMinimized(true);
}

// Mod: kGearBubbleIn, kGearBubbleStay, kGearBubbleLinger e kGearBubbleOut (linhas 27730 a 27733).
constexpr double kGearIn = 0.4, kGearStay = 4, kGearLinger = 1.5, kGearOut = 0.25;

// Entra com a mola do mod; sai encolhendo pela curva cúbica. Sem animações, as duas na hora
// (AnimationSeconds, 2956-2962); nas parciais, a mola sem passar do tamanho, como as da ilha.
// A engrenagem (GearAmount, 111930) e a dica (TipAmount, 117064) têm a mesma conta, com tempos seus.
static double bubbleAmount(int level, double in, double out, double inSeconds, double outSeconds)
{
    if (level >= molas::None)
        return out < 0 ? 1 : 0;
    double amount = in < inSeconds ? springOut(in / inSeconds, level == molas::Partial ? 1 : 0.78) : 1;
    if (out >= 0)
        amount = std::min(amount, 1 - easeInOutCubic(std::min(1.0, out / outSeconds)));
    return std::max(amount, 0.0);
}

double IslandPart::gearAmount(double in, double out) const
{
    return bubbleAmount(m_island->animationLevel(), in, out, kGearIn, kGearOut);
}

// Mod: kTipIn e kTipOut (27736 e 27737).
double IslandPart::tipAmount(double in, double out) const
{
    return bubbleAmount(m_island->animationLevel(), in, out, 0.3, 0.15);
}

bool IslandPart::gearClickable() const
{
    return (m_gearVisible || gearLeaving()) && m_textBubble.isEmpty() && gearAmount(m_gearIn, m_gearOut) > 0.5;
}

// Outro clique recomeça os 4 s; a entrada, só se ela saía (mod: ShowGearBubble, 111838-111842).
// Com um painel aberto, ele fica (o mod não o fecha).
void IslandPart::showGear()
{
    // A engrenagem tira o texto da bolha (mod: ShowGearBubble, 111835).
    const bool hadText = !m_textBubble.isEmpty();
    m_textBubble.clear();
    if (hadText)
        emit textBubbleChanged();
    if (!m_gearVisible)
        m_gearIn = 0;
    m_gearOut = -1;
    m_gearSeconds = kGearStay;
    setGearVisible(true);
}

// Sai (mod: HideGearBubble, 111847-111851). O lugar dela fica 0,25 s, sem a velocidade das
// animações, como no mod (112467); a curva vai na velocidade escolhida.
void IslandPart::hideGear()
{
    if (!m_gearVisible)
        return;
    m_gearOut = 0;
    m_gearSeconds = kGearOut;
    setGearVisible(false);
}

// Com o mouse nela, não falta menos que 1,5 s (mod: linha 112463).
void IslandPart::ageGear(double seconds)
{
    if (!m_gearVisible && m_gearSeconds <= 0)
        return;
    const bool clickable = gearClickable();
    const double animated = seconds * m_island->animationSpeed() / 100.0;
    m_gearIn += animated;
    m_gearSeconds -= seconds;
    if (!m_gearVisible) {
        m_gearOut += animated;
        if (m_gearSeconds <= 1e-9) {
            m_gearSeconds = 0;
            // Fora de vez, o texto também (mod: 112470).
            const bool hadText = !m_textBubble.isEmpty();
            m_textBubble.clear();
            if (hadText)
                emit textBubbleChanged();
            emit gearVisibleChanged();
            if (m_place >= 0)
                m_island->partChanged(this);
            return;
        }
    } else {
        if (m_pointerOnGear && m_textBubble.isEmpty())
            m_gearSeconds = std::max(m_gearSeconds, kGearLinger);
        if (m_gearSeconds <= 1e-9) { // folga para a soma de frações
            hideGear();
            return;
        }
    }
    if (clickable != gearClickable())
        emit gearVisibleChanged();
}

// Mod: m_gearHideAt = now + 1.6 (110271). A bolha de texto e a engrenagem são uma só bolha, com
// o mesmo m_gearShownAt: mostrada com a engrenagem já à mostra, só troca o que há dentro, sem
// entrar de novo (110267-110270), e a espera cai para 1,6 s.
constexpr double kTextBubbleStay = 1.6;

void IslandPart::showTextBubble(const QString &text, qreal x)
{
    m_textBubble = text;
    m_textBubbleX = x; // m_gearX = x (110256)
    // Só a engrenagem sem texto recebe o mouse (HitTest, 117750).
    m_pointerOnGear = false;
    if (!m_gearVisible)
        m_gearIn = 0;
    m_gearOut = -1;
    m_gearSeconds = kTextBubbleStay;
    setGearVisible(true);
    emit textBubbleChanged();
    emit gearVisibleChanged();
}

void IslandPart::hideTextBubble(const QString &text)
{
    if (!textBubbleShown() || m_textBubble != text)
        return;
    hideGear();
    emit textBubbleChanged();
}

void IslandPart::setGearVisible(bool visible)
{
    if (visible == m_gearVisible)
        return;
    m_gearVisible = visible;
    if (!visible)
        m_pointerOnGear = false; // escondida, o aviso de que o mouse saiu pode não vir
    emit gearVisibleChanged();
    if (m_place >= 0)
        m_island->partChanged(this);
}
