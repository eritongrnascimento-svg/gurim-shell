#include "tiling_model.h"

#include <QVariantMap>

#include <iterator>

namespace {
// Os layouts do mod, na ordem do menu (kKomorebiLayouts, 64743): o nome no relato. O Scrolling
// não tem equivalente nos blocos do KWin, que não rolam: a linha fica no lugar, esmaecida.
struct LayoutInfo {
    const char *id;
    const char *name;
};
const LayoutInfo kLayouts[] = {
    {"Columns", QT_TRANSLATE_NOOP("TilingModel", "Colunas")},
    {"Rows", QT_TRANSLATE_NOOP("TilingModel", "Linhas")},
    {"Grid", QT_TRANSLATE_NOOP("TilingModel", "Grade")},
    {"BSP", QT_TRANSLATE_NOOP("TilingModel", "BSP")},
    {"VerticalStack", QT_TRANSLATE_NOOP("TilingModel", "Pilha vertical")},
    {"HorizontalStack", QT_TRANSLATE_NOOP("TilingModel", "Pilha horizontal")},
    {"UltrawideVerticalStack", QT_TRANSLATE_NOOP("TilingModel", "Pilha vertical ultrawide")},
    {"RightMainVerticalStack", QT_TRANSLATE_NOOP("TilingModel", "Pilha vertical, principal à direita")},
    {"Scrolling", QT_TRANSLATE_NOOP("TilingModel", "Rolagem")},
};
constexpr int kLayoutCount = int(std::size(kLayouts));
static_assert(kLayoutCount == TilingModel::Scrolling + 1);
// Depois de quanto tempo o recarregar conta como feito (mod: 76038) e quando se desiste (76039).
constexpr double kReloadSeconds = 3;
constexpr double kGiveUpSeconds = 15;
}

TilingModel::TilingModel(QObject *parent)
    : QObject(parent)
{
    m_busyTimer.setInterval(250);
    connect(&m_busyTimer, &QTimer::timeout, this, [this] {
        settle();
        emit changed();
    });
}

void TilingModel::setOptions(bool layout, bool hideEmpty, bool whkd, bool masir)
{
    if (layout == m_layoutWanted && hideEmpty == m_hideEmpty && whkd == m_whkd && masir == m_masir)
        return;
    m_layoutWanted = layout;
    m_hideEmpty = hideEmpty;
    m_whkd = whkd;
    const bool masirOff = m_masir && !masir;
    m_masir = masir;
    // Desligar a opção devolve a política de foco de antes.
    if (masirOff)
        emit focusFollowsMouseRequested(false);
    emit changed();
}

void TilingModel::setState(bool available, const TilingMonitor *monitor, bool anyTiling)
{
    const bool present = available && monitor;
    const TilingMonitor next = present ? *monitor : TilingMonitor();
    const bool running = available && anyTiling;
    if (available == m_available && present == m_present && next == m_monitor && running == m_running)
        return;
    m_available = available;
    m_present = present;
    m_monitor = next;
    const bool wasRunning = m_running;
    m_running = running;
    settle();
    // O foco que segue o mouse só vale com o mosaico em marcha e a opção ligada: na primeira vez que o
    // estado chega (a Ilha reiniciou com a política ligada) e ao parar, a de antes volta.
    const bool check = available && !m_focusChecked;
    if (check)
        m_focusChecked = true;
    if (available && !(m_masir && running) && (check || wasRunning))
        emit focusFollowsMouseRequested(false);
    emit changed();
}

// O botão que rodou acaba quando o estado diz que deu certo, ou depois de um tempo (mod:
// UpdateKomorebi, 76034).
void TilingModel::settle()
{
    if (m_busy < 0)
        return;
    const double seconds = m_busySince.elapsed() / 1000.0;
    if ((m_busy == Start && m_running) || (m_busy == Stop && !m_running) || (m_busy == Reload && m_running && seconds > kReloadSeconds)
        || seconds > kGiveUpSeconds)
        m_busy = -1;
    if (m_busy < 0)
        m_busyTimer.stop();
}

QString TilingModel::layoutTitle(const QString &id)
{
    for (const LayoutInfo &info : kLayouts)
        if (id == QLatin1String(info.id))
            return tr(info.name);
    return {};
}

QString TilingModel::dotTip(int index) const
{
    const QString name = index >= 0 && index < m_monitor.desktops.size() ? m_monitor.desktops[index].name : QString();
    return QStringLiteral("KWin · ")
        + (name.isEmpty() ? tr("Área de trabalho") + QLatin1Char(' ') + QString::number(index + 1) : name);
}

QVariantList TilingModel::dots() const
{
    QVariantList dots;
    // Com mais de uma, uma bolinha cada: a mostrada, as com janelas e as vazias (fora, se a opção
    // pede; a mostrada fica sempre).
    if (!m_present || m_monitor.desktops.size() <= 1)
        return dots;
    for (int i = 0; i < m_monitor.desktops.size(); ++i) {
        const TilingDesktop &desktop = m_monitor.desktops[i];
        const bool here = desktop.id == m_monitor.current;
        if (m_hideEmpty && !here && !desktop.windows)
            continue;
        dots << QVariantMap{{QStringLiteral("index"), i}, {QStringLiteral("id"), desktop.id}, {QStringLiteral("text"), dotTip(i)},
                            {QStringLiteral("here"), here}, {QStringLiteral("windows"), desktop.windows}};
    }
    return dots;
}

QString TilingModel::layoutName() const
{
    if (!m_present)
        return {};
    // O monocle antes do mosaico desligado, e esse antes do layout (mod: 64768).
    if (m_monitor.monocle)
        return QStringLiteral("Monocle");
    if (!m_monitor.tiling())
        return tr("Flutuante");
    const QString known = layoutTitle(m_monitor.layout);
    if (!known.isEmpty())
        return known;
    return m_monitor.layout == QLatin1String("Custom") ? tr("Personalizado") : m_monitor.layout;
}

int TilingModel::layoutIcon() const
{
    if (!m_present)
        return -1;
    if (m_monitor.monocle)
        return RowMonocle;
    if (!m_monitor.tiling())
        return Floating;
    for (int i = 0; i < kLayoutCount; ++i)
        if (m_monitor.layout == QLatin1String(kLayouts[i].id))
            return i;
    return -1;
}

QString TilingModel::tip() const
{
    return m_present ? QStringLiteral("KWin · ") + layoutName() : QStringLiteral("KWin");
}

QVariantList TilingModel::rows() const
{
    QVariantList rows;
    auto add = [&rows](const QString &id, const QString &name, int icon, bool checked, bool enabled, const QString &reason,
                       bool separator) {
        rows << QVariantMap{{QStringLiteral("id"), id}, {QStringLiteral("name"), name}, {QStringLiteral("icon"), icon},
                            {QStringLiteral("checked"), checked}, {QStringLiteral("enabled"), enabled},
                            {QStringLiteral("reason"), reason}, {QStringLiteral("separator"), separator}};
    };
    for (int i = 0; i < kLayoutCount; ++i) {
        const bool scrolling = i == Scrolling;
        add(QLatin1String(kLayouts[i].id), tr(kLayouts[i].name), i, m_present && m_monitor.layout == QLatin1String(kLayouts[i].id),
            !scrolling, scrolling ? tr("Sem equivalente no KWin: os blocos dele não rolam") : QString(), false);
    }
    add(QStringLiteral("tiling"), tr("Tiling (organizar as janelas)"), RowTiling, m_present && m_monitor.tiling(), true, QString(), true);
    add(QStringLiteral("monocle"), tr("Monocle (a janela em foco ocupa a tela)"), RowMonocle, m_present && m_monitor.monocle, true,
        QString(), false);
    add(QStringLiteral("pause"), tr("Pausado (todos os monitores)"), RowPause, false, false,
        tr("Sem equivalente no KWin: o mosaico dele não tem pausa"), false);
    return rows;
}

void TilingModel::chooseRow(int row)
{
    // Uma de cada vez e só com o monitor no relato (mod: 65392); uma linha esmaecida não faz nada.
    if (!m_present || row < 0 || row >= kLayoutCount + 3)
        return;
    if (row < kLayoutCount) {
        if (row == Scrolling)
            return;
        emit closeRequested();
        emit layoutRequested(m_monitor.screen, QLatin1String(kLayouts[row].id));
    } else if (row == RowTiling) {
        emit closeRequested();
        emit tilingRequested(m_monitor.screen, !m_monitor.tiling());
    } else if (row == RowMonocle) {
        emit closeRequested();
        emit monocleRequested(m_monitor.screen);
    }
}

void TilingModel::chooseDot(int index)
{
    if (!m_present || index < 0 || index >= m_monitor.desktops.size() || m_monitor.desktops[index].id == m_monitor.current)
        return;
    emit desktopRequested(m_monitor.desktops[index].id);
}

QVariantList TilingModel::buttons() const
{
    QVariantList buttons;
    for (int i = 0; i < 3; ++i)
        buttons << (m_available && m_busy < 0 && (i == Start ? !m_running : m_running));
    return buttons;
}

QString TilingModel::status() const
{
    if (!m_available)
        return tr("O mosaico do KWin não está disponível");
    QString text = tr("Mosaico do KWin");
    if (m_busy >= 0)
        text += QStringLiteral("  ·  ") + tr("Executando…");
    else if (!m_running)
        text += QStringLiteral("  ·  ") + tr("Parado");
    return text;
}

// Os comandos de um botão (mod: KomorebiCommands, 40753): iniciar, parar, ou parar e iniciar; o
// whkd (as teclas do mosaico, aqui o editor de blocos) e o masir (o foco que segue o mouse) vão
// junto ao iniciar, e o masir também ao parar.
void TilingModel::runButton(int button)
{
    if (button < Start || button > Reload || !buttons().value(button).toBool())
        return;
    if (button == Reload)
        emit allRequested(false);
    if (button == Stop) {
        emit allRequested(false);
        if (m_masir)
            emit focusFollowsMouseRequested(false);
    } else {
        if (button == Reload && m_masir)
            emit focusFollowsMouseRequested(false);
        emit allRequested(true);
        if (m_masir)
            emit focusFollowsMouseRequested(true);
        if (m_whkd)
            emit editorRequested();
    }
    m_busy = button;
    m_busySince.start();
    m_busyTimer.start();
    emit changed();
}
