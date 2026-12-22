// Os lugares próprios de cada app (aba Posição, "Posição e ícones por app"), guardados como
// o mod os guarda na chave appPlaces: um app por linha, separado por tabulações, com x e y em
// milésimos, os campos de cada letra e, por fim, o identificador do app (mod: ParseAppPlaces
// e EncodeAppPlaces, 44150 e 44280). Os campos que a Ilha não usa voltam como vieram.
#pragma once

#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>

// Quantos grupos a pílula tem (mod: kPillGroups, 42068; PillOrder::kGroups).
constexpr int kAppPlaceGroups = 62;
// As partes da mídia de um app (mod: kAppMediaButtons e kAppMediaTitle, 44060).
constexpr int kAppMediaButtons = 1;
constexpr int kAppMediaTitle = 2;
// Cada estilo guarda a sua lista (mod: kAppPlacesIsland, Fixed e Bar, 42799).
enum AppPlacesStyle { AppPlacesIsland = 0, AppPlacesFixed = 1, AppPlacesBar = 2 };

struct AppPlace {
    QString appId;
    int x = 500; // milésimos, como placeX e placeY
    int y = 0;
    // Letra e número (mod: ParseAppPlaces, 44167-44213): a (os grupos escondidos, com os ícones
    // escolhidos para o app), h (só escondidos), k (quantos grupos havia quando a escolha foi
    // guardada), c (o relógio: 1 segundos, 2 dia da semana, 4 dia e mês, 8 ano), e (o relógio no
    // meio, 0 ou 1), m (a mídia: 1 botões, 2 capa e título), g (a distância das bordas), s (o
    // tamanho da ilha, em %) e o (a ordem dos itens, como islandOrder).
    QMap<QChar, QString> fields;

    int number(QChar letter, int none = -1) const
    {
        return fields.contains(letter) ? fields.value(letter).toInt() : none;
    }
    quint64 hidden() const
    {
        const QString value = fields.value(QLatin1Char('a'), fields.value(QLatin1Char('h')));
        return value.toULongLong();
    }
    bool hides(int group) const { return hidden() & (quint64(1) << group); }
    // Com os ícones escolhidos ("a"): os que não escondeu são só dele, ligados ou não para todos
    // (mod: IslandPlace::own, 101340). Só com "h" o app apenas esconde.
    bool own() const { return fields.contains(QLatin1Char('a')); }
    void setHidden(quint64 groups)
    {
        fields.remove(QLatin1Char('h'));
        fields.insert(QLatin1Char('a'), QString::number(groups));
        fields.insert(QLatin1Char('k'), QString::number(kAppPlaceGroups));
    }
    // Quantos grupos havia quando a escolha foi guardada; antes de o "k" existir, o mod deduz: a
    // partir da 2.1 se algum dos grupos dela está escondido, senão da 2.0, que tinha menos
    // (mod: 44207-44213; 45 e 55 são NetSpeed e AiUsage).
    int known() const
    {
        if (fields.contains(QLatin1Char('k')))
            return qBound(0, number(QLatin1Char('k')), kAppPlaceGroups);
        return hidden() >> 45 ? 55 : 45;
    }
    // O que o app tem de próprio fora dos ícones, ou -1 como em todos (mod: IslandPlace::media,
    // center, gap e size, com as mesmas faixas de leitura).
    int media() const { return fields.contains(QLatin1Char('m')) ? number(QLatin1Char('m')) & 3 : -1; }
    int center() const { return fields.contains(QLatin1Char('e')) ? (number(QLatin1Char('e')) ? 1 : 0) : -1; }
    int gap() const { return fields.contains(QLatin1Char('g')) ? qBound(0, number(QLatin1Char('g')), 48) : -1; }
    int size() const { return fields.contains(QLatin1Char('s')) ? qBound(70, number(QLatin1Char('s')), 150) : -1; }
    QString order() const { return fields.value(QLatin1Char('o')); }
};

// O mod aceita até 24 apps (kMaxAppPlaces).
constexpr int kMaxAppPlaces = 24;

inline QList<AppPlace> parseAppPlaces(const QString &stored)
{
    QList<AppPlace> list;
    for (const QString &line : stored.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        QStringList parts = line.split(QLatin1Char('\t'));
        if (parts.size() < 3 || parts.last().isEmpty() || list.size() >= kMaxAppPlaces)
            continue;
        AppPlace place;
        place.x = qBound(0, parts.takeFirst().toInt(), 1000);
        place.y = qBound(0, parts.takeFirst().toInt(), 1000);
        place.appId = parts.takeLast();
        for (const QString &field : parts)
            if (field.size() > 1)
                place.fields.insert(field.at(0), field.mid(1));
        list.append(place);
    }
    return list;
}

inline QString encodeAppPlaces(const QList<AppPlace> &list)
{
    QString stored;
    for (const AppPlace &place : list) {
        stored += QString::number(place.x) + QLatin1Char('\t') + QString::number(place.y) + QLatin1Char('\t');
        // O "k" só vai com os ícones escolhidos, com todos os grupos de hoje (mod: 44286).
        for (auto field = place.fields.cbegin(); field != place.fields.cend(); ++field)
            if (field.key() != QLatin1Char('k'))
                stored += field.key() + field.value() + QLatin1Char('\t');
        if (place.own())
            stored += QStringLiteral("k") + QString::number(kAppPlaceGroups) + QLatin1Char('\t');
        stored += place.appId + QLatin1Char('\n');
    }
    return stored;
}

// O app de mesmo identificador, sem olhar maiúsculas (mod: FindAppPlace); -1 se não há.
inline int findAppPlace(const QList<AppPlace> &list, const QString &appId)
{
    if (appId.isEmpty())
        return -1;
    for (int i = 0; i < list.size(); ++i)
        if (list.at(i).appId.compare(appId, Qt::CaseInsensitive) == 0)
            return i;
    return -1;
}

// A opção de ligar cada grupo para todos os apps, por grupo do mod (PillGroupPref, 42397): é por ela
// que o lugar próprio do app em foco liga ou desliga o grupo (mod: GroupWanted, 101322-101349).
// O uso (9) tem três opções e o mostrar-os-três do app fica com UsageModel::setForApp. A mídia tem
// o grupo da nota (7) e, à parte, a capa com o título (52) e os botões (53), que o app escolhe por
// MediaPartWanted (74956): para esses dois o valor vem do campo "m", não dos ícones escolhidos. O
// relógio (5) não tem opção que o desligue para todos; os botões da Central na pílula (PillAction,
// 42185) têm cada um a sua, pill<Chave>.
struct AppPlaceOption {
    const char *key;
    int group;
};
inline constexpr AppPlaceOption kAppPlaceOptions[] = {
    {"islandApps", 0}, {"islandTray", 1}, {"islandNetwork", 2}, {"islandVolume", 3}, {"islandBattery", 4},
    {"islandBell", 6}, {"islandMedia", 7}, {"islandPower", 8}, {"usageCpu", 9}, {"usageRam", 9},
    {"usageVram", 9}, {"islandThemeButton", 10},
    {"islandMicrophone", 11}, {"islandNotes", 12}, {"islandTasks", 13}, {"islandShortcuts", 14},
    {"islandWeather", 15}, {"islandUpdates", 16}, {"islandProfiles", 17}, {"islandBrightness", 18},
    {"islandInputMethod", 19}, {"islandPrivacy", 20}, {"islandUsbDrives", 21}, {"islandDesktops", 22},
    {"pillNetwork", 23}, {"islandFolders", 24}, {"islandWallpaper", 25}, {"pillBluetooth", 26},
    {"pillNightLight", 27}, {"pillHotspot", 28}, {"pillAirplane", 29}, {"pillProject", 30},
    {"pillCast", 31}, {"pillCaptions", 32}, {"pillAccessibility", 33}, {"pillScreenshot", 34},
    {"pillLock", 35}, {"pillEmoji", 36}, {"pillClipboard", 37}, {"pillTaskManager", 38},
    {"pillCalculator", 39}, {"pillExplorer", 40}, {"pillKomorebi", 41}, {"islandKomorebiLayout", 42},
    {"islandFocusedApp", 43}, {"pillShowDesktop", 44}, {"islandNetSpeed", 45}, {"islandWorldClocks", 46},
    {"islandCountdown", 47}, {"islandRecycleBin", 48}, {"pillOnScreenKeyboard", 49}, {"islandTimer", 50},
    {"islandVisualizer", 51}, {"mediaTitle", 52}, {"mediaButtons", 53}, {"islandLyrics", 54},
    {"islandAiUsage", 55}, {"islandCommands", 56}, {"islandShelf", 57}, {"pillTouchKeyboard", 58},
    {"pillWindowsSettings", 59}, {"pillWinXMenu", 60}, {"islandLauncher", 61},
};
constexpr int kMediaTitleGroup = 52;
constexpr int kMediaButtonsGroup = 53;
constexpr int kUsageAppGroup = 9;

// O grupo de uma opção da lista acima, ou -1.
inline int appPlaceGroupOf(const char *key)
{
    for (const AppPlaceOption &option : kAppPlaceOptions)
        if (qstrcmp(option.key, key) == 0)
            return option.group;
    return -1;
}

// Os grupos desligados para todos os apps, um bit por grupo (mod: GloballyHiddenGroups, 44013);
// value(chave) dá o número guardado da opção.
template <typename Value> quint64 globallyHiddenGroups(Value value)
{
    quint64 mask = 0;
    for (const AppPlaceOption &option : kAppPlaceOptions)
        if (option.group != kUsageAppGroup && value(option.key) == 0)
            mask |= quint64(1) << option.group;
    if (value("usageCpu") == 0 && value("usageRam") == 0 && value("usageVram") == 0)
        mask |= quint64(1) << kUsageAppGroup;
    return mask;
}

// O valor de uma opção para o app em foco: escondida no app, desligada; com os ícones escolhidos,
// ligada (mod: GroupWanted, 101336-101342). A capa com o título e os botões da mídia são só do app
// quando ele escolheu (mod: MediaPartWanted, 74956). -1 deixa o valor guardado.
inline int appPlaceOptionOverride(const AppPlace &app, const char *key)
{
    const int group = appPlaceGroupOf(key);
    if (group < 0)
        return -1;
    if (group == kMediaTitleGroup || group == kMediaButtonsGroup) {
        if (app.media() < 0)
            return -1;
        return app.media() & (group == kMediaTitleGroup ? kAppMediaTitle : kAppMediaButtons) ? 1 : 0;
    }
    if (app.hides(group))
        return 0;
    return app.own() && group != kUsageAppGroup ? 1 : -1;
}

// Os apps como estão guardados, com o que os grupos que vieram depois da escolha deles fazem: seguem a
// escolha para todos (escondidos quando desligados lá), em vez de aparecer só porque o app não
// os conhecia (mod: LoadPlaces, 44266-44276). value(chave) dá o número guardado da opção.
template <typename Value> QList<AppPlace> loadAppPlaces(const QString &stored, Value value)
{
    QList<AppPlace> places = parseAppPlaces(stored);
    const quint64 off = globallyHiddenGroups(value);
    for (AppPlace &place : places)
        if (place.own() && place.known() < kAppPlaceGroups)
            place.setHidden(place.hidden() | (off & ~((quint64(1) << place.known()) - 1)));
    return places;
}
