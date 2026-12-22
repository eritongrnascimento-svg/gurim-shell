// Leva as opções de ícones do armazenamento ao módulo Ícones, e o que a aba Ícones
// escolhe de volta ao armazenamento. Usado pelo aplicativo e pelos testes.
#pragma once

#include "armazenamento/settings_store.h"
#include "catalogo/options_catalog.h"
#include "icones/icon_resolver.h"

inline void bindIcons(SettingsStore &store, IconResolver &icons, OptionsCatalog *catalog = nullptr)
{
    auto apply = [&store, &icons, catalog] {
        // Guardado um pacote que a Ilha não tem (0 e 1, os do Windows): fica o embutido.
        icons.setPack(store.value(QStringLiteral("islandIconPack")).toInt());
        icons.setFolder(store.value(QStringLiteral("islandIconFolder")).toString());
        icons.setOwnColors(store.value(QStringLiteral("islandIconColors")).toInt() == 1);
        icons.setOverrides(store.value(QStringLiteral("islandIconFiles")).toString());
        // "Cores dos ícones" só vale com emoji, pasta ou alguma imagem própria.
        if (catalog)
            catalog->setFact(QStringLiteral("customIconFiles"), icons.hasPictures());
    };
    QObject::connect(&store, &SettingsStore::valueChanged, &icons, apply);
    QObject::connect(&icons, &IconResolver::packChosen, &store, [&store](int pack) {
        store.setValue(QStringLiteral("islandIconPack"), pack);
    });
    QObject::connect(&icons, &IconResolver::folderChosen, &store, [&store](const QString &folder) {
        store.setValue(QStringLiteral("islandIconFolder"), folder);
    });
    QObject::connect(&icons, &IconResolver::overridesChanged, &store, [&store](const QString &text) {
        store.setValue(QStringLiteral("islandIconFiles"), text);
    });
    // Os conjuntos do clima (islandWeatherIcons 2 Meteocons, 3 Weather Icons): baixados quando
    // escolhidos, ou de novo se falharam (mod: RequestWeatherPictures, 90015-90018), e só com o
    // clima ligado, que é a opção que deixa a ilha acessar a internet.
    auto weatherSet = [&store, &icons] {
        const int choice = store.value(QStringLiteral("islandWeatherIcons")).toInt();
        if (store.value(QStringLiteral("islandWeather")).toInt() != 0 && (choice == 2 || choice == 3))
            icons.fetchWeatherSet(choice == 2 ? 13 : 14);
    };
    QObject::connect(&store, &SettingsStore::valueChanged, &icons, [weatherSet](const QString &key) {
        if (key == QLatin1String("islandWeather") || key == QLatin1String("islandWeatherIcons"))
            weatherSet();
    });
    apply();
    // Pacote online guardado e ainda não baixado (instalação nova): baixa já na partida; sem rede
    // ficam os embutidos, e a próxima partida tenta de novo.
    icons.fetchPack(store.value(QStringLiteral("islandIconPack")).toInt());
    weatherSet();
}
