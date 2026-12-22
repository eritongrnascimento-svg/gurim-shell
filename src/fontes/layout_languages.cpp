#include "layout_languages.h"

#include <QFile>
#include <QLocale>
#include <QStringList>
#include <QXmlStreamReader>

namespace {
// O evdev.xml dá a língua em três letras (ISO 639-2: "por"); o mod, as duas de GetLocaleInfo ("pt").
QString twoLetters(const QString &code)
{
    const QLocale::Language language = QLocale::codeToLanguage(code, QLocale::AnyLanguageCode);
    const QString two = language == QLocale::AnyLanguage ? QString() : QLocale::languageToCode(language, QLocale::ISO639Part1);
    return two.isEmpty() ? code.toLower() : two;
}
} // namespace

LayoutLanguages::LayoutLanguages(const QString &evdevPath)
{
    QFile file(evdevPath);
    if (!file.open(QIODevice::ReadOnly))
        return;
    QXmlStreamReader xml(&file);
    QString layout;
    bool inVariant = false;
    // O configItem em leitura.
    bool inItem = false;
    QString name;
    QStringList languages;
    QStringList countries;
    while (!xml.atEnd()) {
        xml.readNext();
        const QStringView tag = xml.name();
        if (xml.isStartElement()) {
            if (tag == u"variant") {
                inVariant = true;
            } else if (tag == u"configItem") {
                inItem = true;
                name.clear();
                languages.clear();
                countries.clear();
            } else if (inItem && tag == u"name") {
                name = xml.readElementText();
            } else if (inItem && tag == u"iso639Id") {
                languages << xml.readElementText();
            } else if (inItem && tag == u"iso3166Id") {
                countries << xml.readElementText();
            }
        } else if (xml.isEndElement()) {
            if (tag == u"variant") {
                inVariant = false;
            } else if (tag == u"configItem") {
                inItem = false;
                if (!inVariant)
                    layout = name;
                if (languages.isEmpty() || name.isEmpty())
                    continue;
                LayoutLanguage found;
                found.language = twoLetters(languages.first());
                // Um país só: "pt_BR" (o nome nativo "português (Brasil)", como o do Windows); vários, só a língua.
                found.locale = countries.size() == 1 ? found.language + QLatin1Char('_') + countries.first() : found.language;
                m_table.insert(inVariant ? layout + QLatin1Char('(') + name + QLatin1Char(')') : layout, found);
            }
        }
    }
}

LayoutLanguage LayoutLanguages::of(const QString &layout) const
{
    if (const auto it = m_table.constFind(layout); it != m_table.cend())
        return *it;
    const qsizetype open = layout.indexOf(QLatin1Char('('));
    return open > 0 ? m_table.value(layout.left(open)) : LayoutLanguage();
}
