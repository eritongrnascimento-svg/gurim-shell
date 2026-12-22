// Um evdev.xml pequeno, no formato do xkeyboard-config (/usr/share/X11/xkb/rules/evdev.xml), numa
// pasta temporária: os testes nunca dependem do arquivo do sistema.
#pragma once

#include <QFile>
#include <QString>
#include <QTemporaryDir>

inline QString evdevDeTeste()
{
    static QTemporaryDir pasta;
    const QString caminho = pasta.filePath(QStringLiteral("evdev.xml"));
    if (QFile::exists(caminho))
        return caminho;
    const auto layout = [](const char *nome, const char *linguas, const char *paises, const char *variantes = "") {
        return QStringLiteral("<layout><configItem><name>%1</name><languageList>%2</languageList><countryList>%3</countryList></configItem>"
                              "<variantList>%4</variantList></layout>")
            .arg(QLatin1String(nome), QLatin1String(linguas), QLatin1String(paises), QLatin1String(variantes));
    };
    QFile arquivo(caminho);
    if (!arquivo.open(QIODevice::WriteOnly))
        return {};
    const QString xml =
        QStringLiteral("<?xml version=\"1.0\" encoding=\"UTF-8\"?><xkbConfigRegistry version=\"1.1\">"
                       "<modelList><model><configItem><name>pc105</name></configItem></model></modelList><layoutList>")
        + layout("us", "<iso639Id>eng</iso639Id>", "<iso3166Id>US</iso3166Id>",
                 // Uma variante com língua própria (o havaiano) e uma sem (herda a do layout).
                 "<variant><configItem><name>haw</name><languageList><iso639Id>haw</iso639Id></languageList></configItem></variant>"
                 "<variant><configItem><name>intl</name></configItem></variant>")
        + layout("br", "<iso639Id>por</iso639Id>", "<iso3166Id>BR</iso3166Id>")
        + layout("de", "<iso639Id>ger</iso639Id>", "<iso3166Id>DE</iso3166Id>")
        + layout("cn", "<iso639Id>chi</iso639Id>", "<iso3166Id>CN</iso3166Id>")
        + layout("jp", "<iso639Id>jpn</iso639Id>", "<iso3166Id>JP</iso3166Id>")
        + layout("kr", "<iso639Id>kor</iso639Id>", "<iso3166Id>KR</iso3166Id>")
        // Vários países: só a língua.
        + layout("ara", "<iso639Id>ara</iso639Id>", "<iso3166Id>AE</iso3166Id><iso3166Id>EG</iso3166Id>")
        // Sem língua no xkeyboard-config: o nome do layout é a reserva.
        + layout("xx", "", "") + QStringLiteral("</layoutList></xkbConfigRegistry>");
    arquivo.write(xml.toUtf8());
    return caminho;
}
