#include "recycle_bin_model.h"

#include <QLocale>
#include <algorithm>
#include <cmath>
#include <iterator>

RecycleBinModel::RecycleBinModel(QObject *parent)
    : QObject(parent)
{
    for (QTimer *timer : {&m_askTimer, &m_doneTimer})
        timer->setSingleShot(true);
    m_askTimer.setInterval(kAskMs);
    m_doneTimer.setInterval(kDoneMs);
    // Passados os 4 s, a pergunta some (mod: OnTimer, 62750-62754).
    connect(&m_askTimer, &QTimer::timeout, this, [this] {
        if (m_asking) {
            m_asking = false;
            emit changed();
        }
    });
    // Depois dos 3 s dizendo que esvaziou, volta ao que tem (mod: kDoneTimerId, 62745).
    connect(&m_doneTimer, &QTimer::timeout, this, [this] {
        m_justDone = false;
        emit changed();
    });
}

void RecycleBinModel::setDelays(int askMs, int doneMs)
{
    m_askTimer.setInterval(askMs);
    m_doneTimer.setInterval(doneMs);
}

bool RecycleBinModel::sizeEnough() const
{
    return m_kilobytes >= kMinMegabytes[m_minSize] * 1024LL;
}

void RecycleBinModel::setMinSizeChoice(int choice)
{
    // Mod 98272: fora da lista, o limite mais perto.
    m_minSize = std::clamp(choice, 0, int(std::size(kMinMegabytes)) - 1);
    if (sizeEnough() != m_shown) {
        m_shown = sizeEnough();
        emit shownChanged();
    }
}

void RecycleBinModel::setContents(qlonglong items, qlonglong kilobytes)
{
    if (items == m_items && kilobytes == m_kilobytes)
        return;
    m_items = items;
    m_kilobytes = kilobytes;
    if (sizeEnough() != m_shown) {
        m_shown = sizeEnough();
        emit shownChanged();
    }
    emit changed();
}

QString RecycleBinModel::describe(qlonglong items, qlonglong kilobytes)
{
    if (items <= 0)
        return tr("Vazia");
    const QString count = items == 1 ? tr("1 item") : tr("%1 itens").arg(items);
    // StrFormatByteSizeW (mod 60554): três algarismos, sem arredondar para cima.
    const double bytes = double(kilobytes) * 1024;
    QString size;
    if (bytes < 1024)
        size = tr("%1 bytes").arg(qlonglong(bytes));
    else {
        static const char *const units[] = {"KB", "MB", "GB", "TB", "PB"};
        double value = bytes / 1024;
        int unit = 0;
        while (value >= 1000 && unit < 4) {
            value /= 1024;
            ++unit;
        }
        const int decimals = value >= 100 ? 0 : value >= 10 ? 1 : 2;
        const double scale = decimals == 0 ? 1 : decimals == 1 ? 10 : 100;
        size = QLocale().toString(std::floor(value * scale) / scale, 'f', decimals) + u' ' + QLatin1String(units[unit]);
    }
    return count + QString::fromUtf8(" · ") + size;
}

QString RecycleBinModel::text() const
{
    // Mod 62631-62639: esvaziando, não deu, esvaziou há pouco, ainda não contada, ou o que tem.
    if (m_emptying)
        return tr("Esvaziando…");
    if (m_failed)
        return tr("Não deu para esvaziar");
    if (m_justDone)
        return tr("✓ Esvaziada");
    return m_items < 0 ? QString() : describe(m_items, m_kilobytes);
}

QString RecycleBinModel::count() const
{
    return m_items > 0 ? QString::number(m_items) : QString();
}

QString RecycleBinModel::tip() const
{
    // Mod 110818: o nome e, abaixo, o que tem.
    return tr("Lixeira") + (m_items >= 0 ? u'\n' + describe(m_items, m_kilobytes) : QString());
}

void RecycleBinModel::panelOpened()
{
    m_asking = m_failed = m_justDone = false;
    m_askTimer.stop();
    m_doneTimer.stop();
    emit changed();
    // Contada de novo ao abrir: uma mudança que o sistema não avisou (mod 118572).
    emit countRequested();
}

void RecycleBinModel::panelClosed()
{
    m_asking = false;
    m_askTimer.stop();
    m_doneTimer.stop();
}

void RecycleBinModel::open()
{
    emit closeRequested();
    emit openRequested(QUrl(QStringLiteral("trash:/")));
}

void RecycleBinModel::emptyClicked()
{
    if (!canEmpty())
        return;
    if (!m_asking) {
        m_asking = true;
        m_askTimer.start();
        emit changed();
        return;
    }
    m_asking = false;
    m_askTimer.stop();
    m_emptying = true;
    m_failed = false;
    emit changed();
    emit emptyRequested();
}

void RecycleBinModel::emptyFinished(bool ok)
{
    if (!m_emptying)
        return;
    m_emptying = false;
    m_failed = !ok;
    if (ok) {
        m_justDone = true;
        m_doneTimer.start();
        emit emptiedOk();
    }
    emit changed();
    emit countRequested(); // o sistema também avisa que ela mudou (mod 62773)
}
