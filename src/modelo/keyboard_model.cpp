#include "keyboard_model.h"

#include <QCoreApplication>
#include <QLocale>
#include <QVariantMap>

QString KeyboardModel::labelOf(const KeyboardLayoutInfo &layout)
{
    if (!layout.language.isEmpty())
        return layout.language.toUpper();
    return (layout.displayName.isEmpty() ? layout.shortName : layout.displayName).toUpper();
}

QString KeyboardModel::modeLabel(const InputMode &mode)
{
    // Mod 110581-110590: o modo 1 (a língua) ou o outro (letras em inglês).
    if (mode.language == u"zh")
        return mode.native ? QStringLiteral("中") : QStringLiteral("英");
    if (mode.language == u"ja")
        return mode.native ? QStringLiteral("あ") : QStringLiteral("A");
    if (mode.language == u"ko")
        return mode.native ? QStringLiteral("가") : QStringLiteral("A");
    return {};
}

QString KeyboardModel::bubbleText() const
{
    const QString text = this->text();
    // O nome da língua como ela se chama nela, com o país se há um ("português (Brasil)", como o
    // LOCALE_SNATIVELANGUAGENAME do mod, 110622); sem a língua conhecida, o nome longo do Plasma.
    const auto nativeName = [](const QString &localeName, const QString &fallback) {
        const QLocale locale(localeName);
        if (localeName.isEmpty() || locale.language() == QLocale::C)
            return fallback;
        const QString country = localeName.contains(u'_') ? locale.nativeTerritoryName() : QString();
        return country.isEmpty() ? locale.nativeLanguageName() : locale.nativeLanguageName() + QStringLiteral(" (") + country + QLatin1Char(')');
    };
    if (!m_mode.language.isEmpty()) {
        // Mod 110626-110629: no outro modo, "Letras em inglês" no lugar do nome.
        if (!m_mode.native)
            return text + QStringLiteral("  ") + QCoreApplication::translate("keyboard", "Letras em inglês");
        const QString name = nativeName(m_mode.locale, text);
        return name.startsWith(text) ? name : text + QStringLiteral("  ") + name;
    }
    const KeyboardLayoutInfo &layout = m_state.layouts[m_state.current];
    const QString name = nativeName(layout.locale, layout.longName.isEmpty() ? layout.shortName : layout.longName);
    return name.startsWith(text) ? name : text + QStringLiteral("  ") + name;
}

QString KeyboardModel::text() const
{
    // O método de entrada de chinês, japonês ou coreano mostra o modo, com quantos layouts houver
    // (mod: os `case` de 110581-110590 vêm antes do `layouts > 1`).
    if (!m_mode.language.isEmpty())
        return modeLabel(m_mode);
    // Só com outros para trocar (mod: `layouts > 1`, 110591).
    if (m_state.layouts.size() < 2 || m_state.current < 0 || m_state.current >= m_state.layouts.size())
        return {};
    return labelOf(m_state.layouts[m_state.current]);
}

QVariantList KeyboardModel::rows() const
{
    QVariantList list;
    for (int i = 0; i < m_state.layouts.size(); ++i) {
        const KeyboardLayoutInfo &layout = m_state.layouts[i];
        list.append(QVariantMap{{QStringLiteral("index"), i},
                                {QStringLiteral("language"), layout.longName.isEmpty() ? layout.shortName : layout.longName},
                                {QStringLiteral("name"), layout.shortName},
                                {QStringLiteral("current"), i == m_state.current}});
    }
    return list;
}

void KeyboardModel::setState(const KeyboardState &state)
{
    update(state, m_mode);
}

void KeyboardModel::setInputMode(const InputMode &mode)
{
    update(m_state, mode);
}

void KeyboardModel::update(const KeyboardState &state, const InputMode &mode)
{
    if (state == m_state && mode == m_mode)
        return;
    const KeyboardState before = m_state;
    const QString textBefore = text();
    m_state = state;
    m_mode = mode;
    emit changed();
    // Só quando o texto muda de um para outro (mod: `told`, 110614) e a lista é a mesma: lista nova,
    // ou o item que aparece, não é troca.
    if (!textBefore.isEmpty() && !text().isEmpty() && text() != textBefore && before.layouts == state.layouts)
        emit announced(bubbleText());
}

void KeyboardModel::activate(int index)
{
    if (index < 0 || index >= count())
        return;
    emit closeRequested();
    emit layoutRequested(index);
}

void KeyboardModel::openSettings()
{
    emit closeRequested();
    emit settingsRequested();
}
