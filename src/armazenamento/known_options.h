// As opções que a Ilha guarda: todas as chaves do catálogo, com o padrão da Ilha (o do usuário, issue 129, onde difere do mod).
#pragma once

#include "catalogo/options_catalog.h"

#include <QStandardPaths>

inline QList<OptionSpec> knownOptions()
{
    QList<OptionSpec> options = OptionsCatalog::storageOptions();
    // As três cores próprias (0xRRGGBB) ainda não são chaves no catálogo: só constam na
    // nota da linha "choice:Colors" (mod: kCustomColorKeys e kCustomColorDefaults, 2815-2818).
    options.append({{QStringLiteral("islandColorBackground"), 0x1C1C1E},
                    {QStringLiteral("islandColorText"), 0xFFFFFF},
                    {QStringLiteral("islandColorIcons"), 0x64D2FF}});
    // A pasta de ícones do usuário e as trocas de cada ícone: textos que o catálogo não
    // lista (mod: islandIconFolder e islandIconFiles, 97587 e 97618).
    options.append({{QStringLiteral("islandIconFolder"), QString()},
                    {QStringLiteral("islandIconFiles"), QString()}});
    // O entalhe de cada grupo de itens, um algarismo por grupo (mod: LoadNotchSides, 42769).
    // Também não é chave no catálogo. Padrão da Ilha por decisão do usuário (issue 129); no mod,
    // vazio: o padrão de cada grupo.
    options.append({QStringLiteral("islandNotchSides"),
                    QStringLiteral("02222101222211000022220200222222222222222200220002112222222221")});
    // A ordem dos itens, um caractere por grupo e um '-' por linha (mod: EncodePillOrder,
    // 42489); o mod a guarda em cada perfil (98508). Padrão da Ilha por decisão do usuário (issue
    // 129); no mod, vazio: a ordem usual.
    options.append({QStringLiteral("islandOrder"),
                    QStringLiteral("7c1V4089:;<=>?@ABCDE6G325FHIJKLMNOPQRSTUWXYZ[\\]^_`abdefghijklm")});
    // A bandeja: as chaves dos ícones fixados e a ordem deles, uma por linha (mod:
    // LoadTrayArrangement, 42655); o mod as guarda em cada perfil (98511).
    options.append({{QStringLiteral("trayPinned"), QString()}, {QStringLiteral("trayOrder"), QString()}});
    // O lugar da pílula, em milésimos da sala onde ela anda (0 esquerda ou topo, 1000 direita
    // ou baixo), e os lugares próprios de cada app, uma lista por estilo (mod: LoadPlaces, 44224, e
    // AppPlacesKey, 44083: appPlaces é a do estilo Ilha). A linha "Posição" do catálogo não tem chave.
    options.append({{QStringLiteral("placeX"), 500}, {QStringLiteral("placeY"), 0},
                    {QStringLiteral("appPlaces"), QString()}, {QStringLiteral("appPlacesFixed"), QString()},
                    {QStringLiteral("appPlacesBar"), QString()}});
    // Os controles da Central, na ordem: chaves separadas por vírgula, "none" nenhum (mod:
    // LoadControls, 82592; guardado em cada perfil). Vazio: os de saída.
    options.append({QStringLiteral("controls"), QString()});
    // A cidade do clima, escolhida pela busca no painel dele: "nome\tlatitude\tlongitude" (mod:
    // LoadWeatherPlace e SaveWeatherPlace, 55535-55550). Vazio: nenhuma ainda.
    options.append({QStringLiteral("weatherPlace"), QString()});
    // Os apps vistos tocando, para as letras: "1|app" desligado ou "0|app" ligado, um por linha
    // (mod: ReadAppSwitches, 56207). Padrão da Ilha por decisão do usuário (issue 129); no mod, vazio.
    options.append({QStringLiteral("lyricsApps"), QStringLiteral("0|brave-browser\n")});
    // Os apps que trazem o visualizador: "1|app" não escolhido ou "0|app" escolhido, um por
    // linha (mod: ReadAppSwitches e VizApps, 56207 e 56252). Padrão da Ilha por decisão do usuário
    // (issue 129); no mod, vazio.
    options.append({QStringLiteral("vizApps"),
                    QStringLiteral("1|brave\n1|kded6\n1|systemsettings\n")});
    // As pastas e lugares: os fixados ("pins" e um por linha: "place:<lugar>", "file:<arquivo
    // favorito>", "url:<endereço>\t<nome>" ou o caminho de uma pasta), o ícone e a cor de cada
    // um ("fixado\tglifo\tcor") e a última ordem escolhida (mod: folderPins, folderLooks e
    // folderOrder, 67551, 67709 e 66448).
    options.append({{QStringLiteral("folderPins"), QString()},
                    {QStringLiteral("folderLooks"), QString()},
                    {QStringLiteral("folderOrder"), 0}});
    // Os favoritos do lançador de apps, um id de .desktop por linha (mod: launcherFavorites, 68604;
    // valor da conta, fora dos perfis e do Redefinir).
    options.append({QStringLiteral("launcherFavorites"), QString()});
    // Os apps fixados na dock, um id de .desktop por linha (decisão 0008); "*": os iniciais, de quem
    // nunca mexeu neles (DockModel::kInitialPins). Como os favoritos do lançador, fora dos perfis e do
    // Redefinir.
    options.append({QStringLiteral("dockPinned"), QStringLiteral("*")});
    // Gurim OS: os favoritos do menu de apps, como os fixados; "*": os iniciais.
    options.append({QStringLiteral("dockMenuFavorites"), QStringLiteral("*")});
    // Gurim OS: o que a barra do Gurim 11 mostra à direita, na ordem, separado por vírgulas
    // (DockModel::kBarItems diz quais existem).
    options.append({QStringLiteral("dockBarItems"), QStringLiteral("cpu,rede,som,bateria,relogio")});
    // Gurim OS: a grade de apps. `gradeAgrupar`: "auto" (só as pastas de contêiner e de programa) ou
    // "categoria" (todos por categoria). `gradePastas`: as pastas que o usuário criou, "id\tpasta" por linha.
    options.append({QStringLiteral("gradeAgrupar"), QStringLiteral("auto")});
    options.append({QStringLiteral("gradePastas"), QString()});
    // Os relógios de outras cidades: um fuso (IANA) por linha e, se tem nome escolhido, "\tnome"; no
    // mod são os relógios adicionais do Windows, lidos do registro (ReadWorldClocks, 60378).
    options.append({QStringLiteral("worldClockZones"), QString()});
    // A pasta dos papéis de parede (mod: o valor "wallpaperFolder", 72978 e 99018).
    options.append({QStringLiteral("wallpaperFolder"), QString()});
    // O timer e o Pomodoro (em segundos) e os alarmes, "minuto,ligado,som,dias,nome" por linha
    // (mod: LoadTimerLengths e Alarms, 60608 e 60751).
    options.append({{QStringLiteral("timerLength"), 5 * 60},
                    {QStringLiteral("pomodoroFocus"), 25 * 60},
                    {QStringLiteral("pomodoroBreak"), 5 * 60},
                    {QStringLiteral("alarms"), QString()}});
    // O calendário (mod: LoadCalendarPrefs e os valores "events" e "agendas", 37196 a 37692):
    // os eventos do usuário, as agendas .ics, a cor de hoje e o prazo dos passados. As
    // opções do próprio calendário (a engrenagem) não são chaves no catálogo.
    options.append({{QStringLiteral("events"), QString()},
                    {QStringLiteral("agendas"), QString()},
                    {QStringLiteral("calendarToday"), 0},
                    {QStringLiteral("calendarTodayColor"), 0xFF453A},
                    {QStringLiteral("calendarHidePastAfter"), 0}});
    // Os perfis (mod: LoadProfiles e AutoProfileRules, 98426 e 42306): "id\tnome" por linha,
    // o perfil em uso (-1 nenhum), o próximo id (nunca um já usado) e as regras que ligam um
    // perfil sozinho. Os valores de cada perfil ficam em profile<id>, fora desta lista.
    options.append({{QStringLiteral("profiles"), QString()},
                    {QStringLiteral("profileActive"), -1},
                    {QStringLiteral("profileNextId"), 1},
                    {QStringLiteral("autoProfiles"), QString()}});
    // As atualizações (mod: "updatesIgnored" e "updatesCheckEvery", 57775 e 121142): os pacotes que a pessoa
    // ignorou (um nome por linha, até 64) e de quanto em quanto tempo se olha (o índice de 1, 3, 6, 12
    // ou 24 horas). Valores da conta: nenhum perfil os guarda e Redefinir não os apaga.
    options.append({{QStringLiteral("updatesIgnored"), QString()}, {QStringLiteral("updatesCheckEvery"), 0}});
    // Mostrar o que as notificações dizem, na engrenagem da lista (mod: notificationContent,
    // 102663); não é chave no catálogo.
    options.append({QStringLiteral("notificationContent"), 1});
    // As telas (mod: g_islandMonitor, LoadNotificationScreens e LoadMonitorProfile, 100068 a
    // 100152): a tela da ilha (o nome do conector; vazio, a principal do sistema), as ilhas que
    // mostram as notificações (a principal e as outras telas, uma por linha) e o perfil de cada
    // outra tela ("id\ttela" por linha).
    options.append({{QStringLiteral("islandMonitor"), QString()},
                    {QStringLiteral("notifyMainIsland"), 1},
                    {QStringLiteral("notifyScreens"), QString()},
                    {QStringLiteral("monitorProfiles"), QString()}});
    return options;
}

// As listas do próprio usuário (mod: os valores "notes", "tasks" e "shortcuts", 51484, 52120 e
// 54597), num arquivo
// da Ilha ao lado do ilharc: fora das configurações, nenhum perfil as guarda e Redefinir não as
// apaga; vão no backup (Profiles::addBackupStore; mod: kBackupValues, 99012).
inline QList<OptionSpec> listOptions()
{
    // E os comandos do usuário ("commands", 52866): uma entrada por linha, como as outras listas.
    return {{QStringLiteral("notes"), QString()}, {QStringLiteral("tasks"), QString()},
            {QStringLiteral("shortcuts"), QString()}, {QStringLiteral("commands"), QString()}};
}

inline QString listsFile()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/ilhalistasrc");
}

// A prateleira (mod: o valor "shelf" da conta, 67769: um caminho por linha), num arquivo à parte:
// fora dos perfis, do Redefinir e do backup, porque é para o momento.
inline QList<OptionSpec> shelfOptions()
{
    return {{QStringLiteral("shelf"), QString()}};
}

inline QString shelfFile()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/ilhaprateleirarc");
}

// O que nem um perfil guarda nem Redefinir apaga. Um valor novo do usuário que não é
// configuração (como eventos e agendas) precisa entrar aqui, ou Redefinir o apaga (mod: kBackupValues e ResetIslandSettings,
// 99011 e 99178): eventos, agendas, perfis, atalhos, o idioma, e as notificações e o perfil
// de cada tela. Vão no backup.
inline QStringList keptKeys()
{
    return {QStringLiteral("events"), QStringLiteral("agendas"), QStringLiteral("calendarToday"),
            QStringLiteral("calendarTodayColor"), QStringLiteral("calendarHidePastAfter"),
            QStringLiteral("profiles"), QStringLiteral("profileActive"), QStringLiteral("profileNextId"),
            QStringLiteral("autoProfiles"), QStringLiteral("islandMinimizeShortcut"),
            QStringLiteral("islandShortcut1"), QStringLiteral("islandLanguage"),
            QStringLiteral("islandKomorebiHideEmpty"), QStringLiteral("notifyMainIsland"),
            QStringLiteral("notifyScreens"), QStringLiteral("monitorProfiles"),
            QStringLiteral("weatherPlace"), QStringLiteral("timerLength"), QStringLiteral("pomodoroFocus"),
            QStringLiteral("pomodoroBreak"), QStringLiteral("alarms"),
            QStringLiteral("lyricsApps"), QStringLiteral("vizApps"), QStringLiteral("folderPins"),
            QStringLiteral("folderLooks"), QStringLiteral("folderOrder"),
            QStringLiteral("wallpaperFolder"), QStringLiteral("launcherFavorites"), QStringLiteral("dockPinned"), QStringLiteral("dockMenuFavorites"), QStringLiteral("gradePastas"),
            QStringLiteral("updatesIgnored"), QStringLiteral("updatesCheckEvery")}; // mod: kBackupValues (99014-99034)
}

// Redefinir: todas as configurações voltam ao padrão, menos o que fica (keptKeys).
inline QStringList resetKeys()
{
    QStringList keys;
    const QStringList kept = keptKeys();
    for (const OptionSpec &option : knownOptions())
        if (!kept.contains(option.key))
            keys << option.key;
    return keys;
}

// O que um perfil guarda (mod: CaptureProfile, 98519): as configurações, não as notificações
// em si (nem as notas e tarefas), que não ficam no arquivo. Fora também o botão de perfis,
// para um perfil aplicado não tirar o botão que troca de perfil (98830), e, diferente do mod,
// quem cuida das notificações: um perfil que liga sozinho com um app não pode tirar o serviço
// do Plasma e devolvê-lo, reiniciando o plasmashell, a cada troca (decisões 0003 e 0007).
inline QStringList profileKeys()
{
    QStringList keys = resetKeys();
    keys.removeAll(QStringLiteral("islandProfiles"));
    keys.removeAll(QStringLiteral("islandOwnsNotifications"));
    return keys;
}
