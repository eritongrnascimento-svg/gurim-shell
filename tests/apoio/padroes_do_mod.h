// As opções guardadas com os padrões do mod 3.1.1, para os testes que contam com a pílula solta,
// poucos itens e sem entalhes. A Ilha entrega outros padrões (os do usuário, issue 129):
// knownOptions() traz esses; os testes dos padrões da Ilha o usam direto.
#pragma once

#include "armazenamento/known_options.h"

#include <QHash>

// Chave: o valor do mod (o que knownOptions() trazia antes da issue 129). Os pacotes de ícones
// ficam no Fluent (3), o padrão da Ilha de antes; as cores e o vidro nunca mudaram.
inline QList<OptionSpec> padroesDoMod()
{
    static const QHash<QString, QVariant> doMod = [] {
        QHash<QString, QVariant> h;
        for (const char *chave :
             {"islandLauncher", "islandNetSpeed", "islandNotes", "islandShortcuts", "islandTasks",
              "islandTimer", "islandWeather", "usageCpu", "usageRam", "islandDesktops",
              "islandRecycleBin", "islandMicrophone", "islandPower", "islandPrivacy",
              "islandThemeButton", "islandVisualizer", "islandMediaAlways", "islandCountdown",
              "pillClipboard", "islandClockCenter", "islandBar", "islandNotches", "islandPillNotches",
              "bannerMinimized", "bannerWebPictures", "islandBannerPlace", "islandCapsLock",
              "islandNoticeDesktop", "islandStatusNotices", "islandWinA", "islandWinN",
              "islandChargeFill", "islandDownloadFill", "calendarHolidays", "islandCalendarBigDay",
              "islandWeatherCards", "islandWeatherIcons", "islandMediaStyle", "mediaButtons",
              "mediaTitle", "islandVisualizerSmooth", "animationsIsland", "islandOwnsNotifications",
              "dockOn", "gurimLook"})  // Gurim OS: o visual do Gurim fica desligado nos testes do mod
            h.insert(QLatin1String(chave), 0);
        h.insert(QStringLiteral("islandIconPack"), 3);
        for (const char *chave : {"islandOrder", "islandNotchSides", "lyricsApps", "vizApps"})
            h.insert(QLatin1String(chave), QString());
        return h;
    }();
    QList<OptionSpec> opcoes = knownOptions();
    for (OptionSpec &opcao : opcoes) {
        const auto it = doMod.constFind(opcao.key);
        if (it != doMod.constEnd())
            opcao.defaultValue = *it;
    }
    return opcoes;
}
