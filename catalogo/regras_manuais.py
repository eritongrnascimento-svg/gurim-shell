"""O que o extrator não consegue ler como tabela no código do mod.

Três tipos de conteúdo, todos escritos à mão:
1. o que no mod é código procedural (regras que esmaecem, escolhas irregulares,
   padrões que não são um literal), com a linha do código de onde saiu;
2. as remoções decididas na especificação (a linha da Dock do mod);
3. a disponibilidade de cada opção no Plasma e no núcleo (decisão deste projeto);
4. as opções próprias da Ilha, que o mod não tem: a aba Dock (decisão 0008).

Os números de linha são de docs/referencia/mac-island-dock-3.1.1.wh.cpp.md.
"""

# ---------------------------------------------------------------------------
# Condições (viram JSON como estão)
# ---------------------------------------------------------------------------


def on(pref):
    return {"pref": pref, "on": True}


def off(pref):
    return {"pref": pref, "on": False}


def eq(pref, valor):
    return {"pref": pref, "eq": valor}


def ne(pref, valor):
    return {"pref": pref, "ne": valor}


def gt(pref, valor):
    return {"pref": pref, "gt": valor}


def cond(nome):
    return {"cond": nome}


def fato(nome):
    return {"fact": nome}


def todos(*c):
    return {"all": list(c)}


def algum(*c):
    return {"any": list(c)}


def nao(c):
    return {"not": c}


BARRA = cond("bar")
ENTALHES = cond("notches")

# Condições com nome, usadas pelas regras. NotchCountWanted: 42791-42795.
CONDICOES = {
    "bar": {"expr": eq("Bar", 1), "line": 120746,
            "pt": "O estilo é Barra"},
    "fixed": {"expr": eq("Bar", 2), "line": 120747,
              "pt": "O estilo é Fixo"},
    "notches": {
        "expr": algum(todos(eq("Bar", 2), gt("Notches", 0)),
                      todos(eq("Bar", 0), gt("PillNotches", 0))),
        "line": 42791,
        "pt": "A ilha tem entalhes (o estilo Fixo e o estilo Ilha guardam cada um a sua "
              "escolha; a Barra nunca tem)"},
    "mediaPanelCanOpen": {"expr": algum(on("Media"), on("MediaTitle")), "line": 43990,
                          "pt": "Algo abre o painel de mídia"},
    "iconColorsMatter": {
        "expr": algum(eq("IconPack", 2), eq("IconPack", 12), fato("customIconFiles")),
        "line": 43381,
        "pt": "A escolha de cores dos ícones muda algo: pacote Emoji, Sua pasta, ou "
              "imagens próprias em ícones avulsos"},
}

# Estados do sistema que as regras consultam e que não são valores de opções.
FATOS = {
    "otherIsland": {"line": 75840,
                    "pt": "As Configurações abertas são as da ilha de outro monitor, não da "
                          "principal (OtherIslandShown)"},
    "noBattery": {"line": 43849, "pt": "O computador não tem bateria (BatteryPercentNow() < 0)"},
    "komorebiMissing": {"line": 46122,
                        "pt": "O komorebi não está instalado (g_komorebiFound == 0); na Ilha, o KWin não oferece o "
                              "mosaico (o script não respondeu, ou o Plasma não tem a API dos blocos)"},
    "blurOff": {"line": 46013,
                "pt": "O efeito Desfoque do KWin não está carregado (no mod, os efeitos de "
                      "transparência do Windows desligados: !g_transparencyEffects)"},
    "energySaver": {"line": 29043,
                    "pt": "O perfil de energia é o de economia (g_energySaver); o vidro cede à "
                          "cor lisa"},
    "customIconFiles": {"line": 43384,
                        "pt": "Algum ícone tem imagem própria (g_iconFiles.files não vazio)"},
}

# "Sim, mudar" é um algoritmo único (NeedOf 85883-85921, NeedsFor 85925-85962,
# ApplyNeeds 85973-86003, RestoreNeeds 86007-86016); cada caso só diz o alvo.
SIM_MUDAR = {
    "lines": "85883-86016",
    "pt": [
        "Repete no máximo 8 vezes: acha o primeiro caso que esmaece a opção e aplica a "
        "mudança do alvo dele (campo change); para quando a opção deixa de estar esmaecida, "
        "quando o caso não tem mudança, ou quando a mesma opção seria mudada duas vezes.",
        "change.toggle: inverte a opção alvo (ligada vira desligada e vice-versa). Não é "
        "'ligar': nos casos 'Desligado enquanto X está ligado' o alvo é desligado.",
        "change.try com Bar: experimenta os estilos na ordem 0 (Ilha), 2 (Fixo), 1 (Barra), "
        "pulando o atual, e fica com o primeiro que tira aquele motivo.",
        "change.try com activeNotches: experimenta 1, 2, 3, 0 na opção de entalhes do estilo "
        "em uso (Notches no estilo Fixo, PillNotches nos demais), do mesmo jeito.",
        "change nulo: o motivo só leva à opção alvo (ou a lugar nenhum); 'Sim, mudar' não "
        "resolve e a lista fica incompleta.",
        "Ao final, se a opção é uma chave, não está mais esmaecida e está desligada, ela "
        "mesma é ligada.",
        "'Restaurar o que mudou' desfaz as mudanças da última para a primeira, pulando a que "
        "foi mudada de novo desde então.",
        "A linha esmaecida mostra o motivo e, quando o caso tem alvo, o texto '  › o que "
        "mudar' ('  › what to change') depois dele (85851-85867).",
    ],
}

# ---------------------------------------------------------------------------
# Regras que esmaecem
# ---------------------------------------------------------------------------
# Cada opção tem uma lista ordenada de casos. A opção fica esmaecida quando
# algum caso vale; o primeiro que vale dá o motivo e o alvo (a ordem reproduz
# DisabledReason 85142-85474 e DisabledTarget 85564-85816). Os predicados vêm de
# PrefDisabled 46004-46134, ChoiceDisabled 43813-43896, SliderDisabled
# 45980-46001 e DisabledIndex 85819-85847.

ESTILO = {"kind": "style"}
ALVO_ENTALHES = {"kind": "choice", "choice": "Notches"}
ALVO_BANDEJA = {"kind": "choice", "choice": "TrayStyle"}
ALVO_PACOTE = {"kind": "choice", "choice": "IconPack"}

T_BARRA_NAO_MINIMIZA = ("The bar doesn't minimize", "A barra não minimiza")
T_SEM_ENTALHES = ("Off with the notches (Fixed style)", "Desligado com os entalhes (estilo Fixa)")
T_PRECISA_ENTALHES = ("Needs the notches (Fixed style)", "Precisa dos entalhes (estilo Fixa)")
T_NAO_NA_BARRA = ("Not for the Bar style", "Não no estilo Barra")
T_SO_NA_BARRA = ("Only for the Bar style", "Só no estilo Barra")
T_BARRA_DESLIGA = ("Off with the bar style", "Desligado no estilo barra")


def precisa(pref, linha):
    return [{"when": off(pref), "needs": pref, "line": linha}]


def motivo(quando, textos, alvo, linha, nota=None):
    c = {"when": quando, "reason": textos, "target": alvo, "line": linha}
    if nota:
        c["note"] = nota
    return c


# Acrescentado pelo extrator, antes dos demais casos, às opções de
# MainIslandOnly (45949-45972); motivo em 85319-85322, sem alvo (85685-85687).
CASO_SO_ILHA_PRINCIPAL = motivo(
    fato("otherIsland"),
    ("Only on the main island: change it in its settings",
     "Só na ilha principal: mude nas configurações dela"),
    None, 85319)

REGRAS = {
    # --- Chaves (PrefDisabled) ---
    "pref:FollowMouse": [
        {"when": on("AllMonitors"), "offWhile": "AllMonitors", "line": 85329,
         "target": {"kind": "monitors"}},
        motivo(ENTALHES, T_SEM_ENTALHES, ALVO_ENTALHES, 85332),
    ],
    "pref:FreeDrag": [motivo(ENTALHES, T_SEM_ENTALHES, ALVO_ENTALHES, 85333)],
    "pref:VerticalSides": [motivo(ENTALHES, T_SEM_ENTALHES, ALVO_ENTALHES, 85334)],
    "pref:NotchEach": [motivo(nao(ENTALHES), T_PRECISA_ENTALHES, ALVO_ENTALHES, 85336)],
    "pref:NotchHideEmpty": [motivo(nao(ENTALHES), T_PRECISA_ENTALHES, ALVO_ENTALHES, 85337)],
    "pref:MinimizeButton": [motivo(BARRA, T_BARRA_NAO_MINIMIZA, ESTILO, 85340)],
    "pref:ZoneAsPill": [motivo(BARRA, T_BARRA_NAO_MINIMIZA, ESTILO, 85341)],
    "pref:ArrowPins": [
        motivo(BARRA, T_BARRA_NAO_MINIMIZA, ESTILO, 85370),
        {"when": off("AutoHide"), "needs": "AutoHide", "line": 85374},
        {"when": off("MinimizeButton"), "needs": "MinimizeButton", "line": 85374},
    ],
    "pref:BarCorners": [motivo(
        algum(ne("Bar", 1), off("ClockCenter")),
        ("Needs the bar style and the clock in the middle",
         "Precisa do estilo barra e do relógio no meio"),
        ESTILO, 85343,
        "O mod tem um só motivo e um só alvo (o estilo) para as duas condições (46022-46025). "
        "Já no estilo Barra e com o relógio fora do meio, 'Sim, mudar' não acha o que mudar.")],
    "pref:ClockSeconds": precisa("Clock", 85349),
    "pref:CountdownEvents": precisa("Countdown", 85351),
    "pref:CountdownAlarms": precisa("Countdown", 85352),
    "pref:CountdownTimer": [
        {"when": off("Countdown"), "needs": "Countdown", "line": 85418},
        {"when": on("Timer"), "offWhile": "Timer", "line": 85422},
    ],
    "pref:AiClaude": precisa("AiUsage", 85415),
    "pref:AiCodex": precisa("AiUsage", 85416),
    "pref:FocusedTitle": precisa("FocusedApp", 85354),
    "pref:WeatherCards": precisa("Weather", 85356),
    "pref:DndSilent": precisa("OwnNotifications", 85358),
    "pref:DownloadStalled": precisa("DownloadFill", 85360),
    "pref:FolderThumbnails": precisa("Folders", 85362),
    "pref:TimerLine": precisa("Timer", 85364),
    "pref:LyricsIcon": precisa("Lyrics", 85368),
    "pref:MediaAlways": precisa("Media", 85377),
    "pref:MediaPlayOnly": precisa("MediaButtons", 85379),
    "pref:PowerSleep": precisa("Power", 85381),
    "pref:PowerHibernate": precisa("Power", 85382),
    "pref:PowerRestart": precisa("Power", 85383),
    "pref:PowerShutDown": precisa("Power", 85384),
    "pref:PowerLock": precisa("Power", 85385),
    "pref:PowerSignOut": precisa("Power", 85386),
    "pref:PowerConfirm": precisa("Power", 85387),
    "pref:BannerMarquee": precisa("Banner", 85389),
    "pref:BarClearDesktop": [{
        "when": algum(off("BarClear"), ne("Bar", 1), on("LiquidGlass")), "needs": "BarClear",
        "line": 85391,
        "note": "O mod tem um só motivo e alvo (BarClear) para três condições (46066-46067 e "
                "46130-46133). Fora do estilo Barra, ou com o vidro ligado, ligar BarClear não "
                "resolve."}],
    "pref:HideClockEdge": [{
        "when": algum(off("HideClock"),
                      todos(nao(BARRA), algum(off("AutoHide"), ENTALHES))),
        "needs": "HideClock", "line": 85393,
        "note": "O mod tem um só motivo e alvo (HideClock) para as condições de 46068-46069 "
                "e 46128-46129."}],
    "pref:MediaCoverOnly": precisa("MediaTitle", 85395),
    "pref:NoticeCharger": precisa("StatusNotices", 85397),
    "pref:NoticeLowBattery": precisa("StatusNotices", 85399),
    "pref:NoticeBluetooth": precisa("StatusNotices", 85401),
    "pref:NoticeDnd": precisa("StatusNotices", 85403),
    "pref:NoticeDesktop": precisa("StatusNotices", 85405),
    "pref:BellWindows": precisa("Bell", 85407),
    "pref:WorldClocksInClock": precisa("WorldClocks", 85409),
    "pref:VlcTitle": precisa("Media", 85411),
    "pref:MusicLine": precisa("Media", 85413),
    "pref:VolumePercent": precisa("Volume", 85423),
    "pref:BatteryPercent": precisa("Battery", 85425),
    "pref:TrayOpen": [
        {"when": off("Tray"), "needs": "Tray", "line": 85427},
        motivo(ne("TrayStyle", 0),
               ("Only with the icons opening in the pill", "Só com os ícones abrindo na pílula"),
               ALVO_BANDEJA, 85430),
    ],
    "pref:MonthNumber": precisa("ClockDate", 85447),
    "pref:MediaMarquee": [motivo(
        off("MediaTitle"), None, None, 46109,
        "Não exprimível como o mod faz: PrefDisabled esmaece a opção (46109-46110), mas "
        "DisabledReason e DisabledTarget não têm caso para ela; no mod a linha fica esmaecida "
        "sem motivo e sem 'Sim, mudar'.")],
    "pref:LyricsInTitle": [
        {"when": off("Lyrics"), "needs": "Lyrics", "line": 85460},
        {"when": off("MediaTitle"), "needs": "MediaTitle", "line": 85460},
    ],
    "pref:VisualizerSmooth": precisa("Visualizer", 85458),
    "pref:BannerMinimized": precisa("Banner", 85468),
    "pref:WebPictures": precisa("Banner", 85469),
    "pref:HideWindowsBanners": [
        {"when": off("Banner"), "needs": "Banner", "line": 85464},
        {"when": on("OwnNotifications"), "offWhile": "OwnNotifications", "line": 85466},
    ],
    "pref:KomorebiLayout": [motivo(
        fato("komorebiMissing"),
        ("komorebi isn't installed", "O komorebi não está instalado"), None, 85324)],
    "pref:KomorebiHideEmpty": precisa("KomorebiLayout", 85327),
    "pref:HideClock": [
        {"when": todos(nao(BARRA), off("AutoHide")), "needs": "AutoHide", "line": 85454},
        motivo(todos(nao(BARRA), ENTALHES),
               ("Not with the notches", "Não com os entalhes"), ALVO_ENTALHES, 85457),
    ],
    "pref:BarClear": [
        motivo(ne("Bar", 1), T_SO_NA_BARRA, ESTILO, 85449),
        motivo(on("LiquidGlass"), ("Not with the Liquid Glass", "Não com o Liquid Glass"),
               {"kind": "pref", "pref": "LiquidGlass"}, 85452,
               "O alvo do mod (85793-85796) é o vidro: 'Sim, mudar' o desliga."),
    ],
    # --- O vidro (decisão 0006) ---
    "pref:GlassTranslucent": precisa("LiquidGlass", 85347),
    "pref:GlassLight": precisa("LiquidGlass", 85366),
    "pref:Frosted": [
        # O mod abre Personalização > Cores (89914); aqui, a página dos efeitos do KWin
        # (kcm_kwin_effects), que a Ilha só abre, nunca muda.
        motivo(todos(fato("blurOff"), off("LiquidGlass"), ne("Bar", 0), nao(ENTALHES),
                     nao(todos(eq("Bar", 2), on("AutoHide")))),
               ("Needs the Blur effect of KWin: click to open Desktop Effects",
                "Precisa do efeito Desfoque do KWin: clique para abrir Efeitos da Área de Trabalho"),
               {"kind": "kwinEffects"}, 85433,
               "O mod diz 'efeitos de transparência do Windows' e abre Personalização > Cores "
               "(FrostedNeedsOnlyTransparency, 85135)."),
        motivo(algum(ENTALHES, fato("blurOff"), on("LiquidGlass"), off("Bar"),
                     todos(eq("Bar", 2), on("AutoHide"))),
               ("Only with the Glass off (it blurs them already), on the bar or on the Fixed "
                "style without notches and not hiding as a line",
                "Só com o Vidro desligado (ele já desfoca), na barra ou no estilo Fixa sem "
                "entalhes e sem esconder como linha"),
               None, 85440),
    ],

    # --- Escolhas (ChoiceDisabled) ---
    "choice:AnimationLevel": precisa("Animations", 85178),
    "choice:DateOrder": [motivo(
        todos(off("ClockDate"), off("ClockYear")),
        ("Needs the date or the year on the clock", "Precisa da data ou do ano no relógio"),
        {"kind": "pref", "pref": "ClockDate"}, 85180)],
    "choice:WeatherUnit": precisa("Weather", 85183),
    "choice:WeatherIcons": precisa("Weather", 85184),
    "choice:IconColors": [motivo(
        nao(cond("iconColorsMatter")),
        ("Only for emoji and pictures of your own", "Só para emoji e imagens suas"),
        ALVO_PACOTE, 85186)],
    "choice:IconFolder": [motivo(
        ne("IconPack", 12),
        ("Only with Your folder as the pack", "Só com Sua pasta como pacote"),
        ALVO_PACOTE, 85189)],
    "choice:TrayStyle": precisa("Tray", 85192),
    "choice:Wallpaper": precisa("Wallpaper", 85194),
    "choice:Notches": [motivo(BARRA, T_NAO_NA_BARRA, ESTILO, 85196)],
    "choice:NotchOpen": [
        motivo(BARRA, T_NAO_NA_BARRA, ESTILO, 85198),
        motivo(nao(ENTALHES), ("Needs the notches", "Precisa dos entalhes"),
               ALVO_ENTALHES, 85201),
    ],
    "choice:HideWhen": [
        {"when": off("AutoHide"), "needs": "AutoHide", "line": 85229},
        motivo(algum(BARRA, cond("fixed")),
               ("Only for the Island style", "Só no estilo Ilha"), ESTILO, 85232),
        motivo(ENTALHES, ("Not with the notches", "Não com os entalhes"), ALVO_ENTALHES, 85235),
    ],
    "choice:LineFade": [motivo(BARRA, T_BARRA_NAO_MINIMIZA, ESTILO, 85202)],
    "choice:SetupHide": [motivo(BARRA, T_BARRA_NAO_MINIMIZA, None, 85203)],
    "choice:BatteryRing": [
        motivo(BARRA, T_NAO_NA_BARRA, ESTILO, 85205),
        motivo(fato("noBattery"),
               ("This computer has no battery", "Este computador não tem bateria"),
               ESTILO, 85209,
               "O alvo no mod é o estilo mesmo sem bateria (85605-85606); 'Sim, mudar' "
               "experimenta estilos e nenhum resolve."),
    ],
    "choice:BarAlign": [
        motivo(nao(BARRA), T_SO_NA_BARRA, ESTILO, 85211),
        motivo(todos(on("ClockCenter"), on("BarCorners")),
               ("Off with the items at the screen's corners",
                "Desligado com os itens nos cantos da tela"),
               {"kind": "pref", "pref": "BarCorners"}, 85215),
        motivo(todos(on("ClockCenter"), on("BarFixedSides")),
               ("Off with the items at the screen's corners",
                "Desligado com os itens nos cantos da tela"),
               {"kind": "pref", "pref": "BarFixedSides"}, 85215),
    ],
    "choice:BarSide": [motivo(nao(BARRA), T_SO_NA_BARRA, ESTILO, 85219)],
    "choice:BarInnerCorners": [motivo(nao(BARRA), T_SO_NA_BARRA, ESTILO, 85220)],
    "choice:BannerSize": precisa("Banner", 85222),
    "choice:BannerWidth": precisa("Banner", 85223),
    "choice:BannerCorners": precisa("Banner", 85224),
    "choice:BannerPlace": precisa("Banner", 85225),
    "choice:ShelfLimit": precisa("Shelf", 85227),
    "choice:FolderDrag": precisa("Folders", 85236),
    "choice:FillColor": precisa("DownloadFill", 85238),
    "choice:FillCopyColor": precisa("DownloadFill", 85239),
    "choice:FillChargeColor": precisa("ChargeFill", 85241),
    "choice:FillStyle": [motivo(
        todos(off("DownloadFill"), off("ChargeFill")),
        ("Needs a fill on (downloads or charging)",
         "Precisa de um preenchimento ligado (downloads ou carga)"),
        {"kind": "pref", "pref": "DownloadFill"}, 85254)],
    "choice:LyricsSize": precisa("Lyrics", 85243),
    "choice:LyricsColor": precisa("Lyrics", 85244),
    "choice:LyricsWidth": precisa("Lyrics", 85245),
    "choice:VisualizerColor": precisa("Visualizer", 85247),
    "choice:MediaStyle": [{"when": nao(cond("mediaPanelCanOpen")),
                           "needsEither": ["Media", "MediaTitle"], "line": 85249}],
    "choice:RecycleMinSize": precisa("RecycleBin", 85252),

    # --- Controles deslizantes (SliderDisabled) ---
    "slider:1": [motivo(BARRA, T_BARRA_DESLIGA, ESTILO, 85271),
                 motivo(ENTALHES, T_SEM_ENTALHES, ALVO_ENTALHES, 85273)],
    "slider:13": [motivo(BARRA, T_BARRA_DESLIGA, ESTILO, 85272),
                  motivo(ENTALHES, T_SEM_ENTALHES, ALVO_ENTALHES, 85273)],
    "slider:2": [
        {"when": off("Animations"), "needs": "Animations", "line": 85274},
        motivo({"choice": "AnimationLevel", "eq": 2},
               ("Off with no animations (“None”)", "Desligado sem animações (“Nenhuma”)"),
               {"kind": "choice", "choice": "AnimationLevel"}, 85277),
    ],
    "slider:5": precisa("AutoHide", 85279),
    "slider:6": [motivo(nao(ENTALHES), T_PRECISA_ENTALHES, ALVO_ENTALHES, 85281)],
    "slider:8": [motivo(BARRA, T_BARRA_NAO_MINIMIZA, ESTILO, 85284)],
    "slider:9": [motivo(BARRA, T_BARRA_NAO_MINIMIZA, ESTILO, 85285)],
    "slider:12": [motivo(BARRA, T_BARRA_DESLIGA, ESTILO, 85292)],
    "slider:11": [
        {"when": off("MediaTitle"), "needs": "MediaTitle", "line": 85287},
        motivo(on("MediaCoverOnly"),
               ("Off with only the cover on the pill", "Desligado com só a capa na pílula"),
               {"kind": "pref", "pref": "MediaCoverOnly"}, 85289),
    ],
    "slider:16": precisa("LiquidGlass", 85295),
    "slider:17": [motivo(ne("TrayStyle", 1),
                         ("Only with the Grid style", "Só com o estilo Grade"),
                         ALVO_BANDEJA, 85296)],
    "slider:18": precisa("Visualizer", 85304),
    "slider:20": precisa("Visualizer", 85305),
    "slider:21": precisa("Visualizer", 85306),
    "slider:22": precisa("Visualizer", 85307),
    "slider:23": precisa("MediaButtons", 85299),
    "slider:24": [{"when": nao(cond("mediaPanelCanOpen")),
                   "needsEither": ["Media", "MediaTitle"], "line": 85301}],

    # --- Linhas especiais (DisabledIndex 85829-85843) ---
    "shortcut:0": [CASO_SO_ILHA_PRINCIPAL,
                   {"when": off("MinimizeKey"), "needs": "MinimizeKey", "line": 85172}],
    "shortcut:1": [CASO_SO_ILHA_PRINCIPAL,
                   {"when": off("ClickThroughKey"), "needs": "ClickThroughKey", "line": 85172}],
    "appPlaces:0": [motivo(
        todos(eq("Bar", 0), gt("PillNotches", 0)),
        ("Not with the notches: each one keeps its place and items for every app",
         "Não com os entalhes: cada um fica no seu lugar, com os mesmos itens para todos os "
         "apps"),
        ALVO_ENTALHES, 85313)],
    "place:0": [
        motivo(BARRA, ("The bar is at the top", "A barra fica no topo"), None, 82773,
               "Fora de DisabledIndex: com a Barra a grade de posição não responde ao "
               "clique (82773), sem 'Sim, mudar'; o mod põe o motivo no nome da linha: "
               "'Place (the bar is at the top)' / 'Posição (a barra fica no topo)' (78978)."),
        motivo(ENTALHES, ("The notches are at the top", "Os entalhes ficam no topo"), None, 82773,
               "Como acima, com os entalhes: 'Place (the notches are at the top)' / "
               "'Posição (os entalhes ficam no topo)' (78981)."),
    ],
    "lyricsApps:1": precisa("Visualizer", 85833),
    "lyricsApps:0": precisa("Lyrics", 85837),
}
REGRAS["pref:BarFixedSides"] = [dict(REGRAS["pref:BarCorners"][0], line=85344)]
REGRAS["pref:CountdownPomodoro"] = [dict(c, line=85419) for c in REGRAS["pref:CountdownTimer"]]

# ---------------------------------------------------------------------------
# Padrões e chaves que não são um literal simples no código
# ---------------------------------------------------------------------------

# chave: (valor, linha, nota)
PADROES = {
    "clockSeconds": (-1, 120763, "-1: segue o formato de hora do sistema (ClockShowsSeconds); "
                                 "0 desligado; 1 ligado."),
    "islandTextSize": (100, 121043, "No código, sem valor gravado, vale o tamanho dos ícones "
                                    "(perfis antigos, 42927-42928); o usual é kTextSizeDefault."),
    "trayListIsland": (12, 43967, "No mod, 0 quer dizer 'ainda não gravado' (43972-43979); o "
                                  "padrão efetivo é kTrayListDefault."),
}

# Issue 129: o que o usuário montou na ilha dele vira o padrão da Ilha (instalação nova e
# Redefinir), de propósito diferente do mod. chave: (valor da Ilha, linha onde o mod lê o padrão,
# valor do mod). Ficam com o padrão do mod só a cor e o vidro. As chaves de texto (islandOrder,
# islandNotchSides, weatherPlace, lyricsApps, vizApps) não são do catálogo: ver known_options.h.
PADROES_DO_USUARIO = {
    "islandLauncher": (1, 120842, 0), "islandNetSpeed": (1, 120957, 0), "islandNotes": (1, 121137, 0),
    "islandShortcuts": (1, 121139, 0), "islandTasks": (1, 121138, 0), "islandTimer": (1, 121008, 0),
    "islandWeather": (1, 121140, 0), "usageCpu": (1, 121119, 0), "usageRam": (1, 121120, 0),
    "islandDesktops": (1, 120900, 0), "islandRecycleBin": (1, 121004, 0),
    "islandMicrophone": (1, 121122, 0), "islandPower": (1, 121114, 0), "islandPrivacy": (1, 120779, 0),
    "islandThemeButton": (1, 121118, 0), "islandVisualizer": (1, 121010, 0),
    "islandMediaAlways": (1, 120809, 0), "islandCountdown": (1, 120960, 0),
    "pillClipboard": (1, 121020, 0), "islandClockCenter": (1, 121113, 0),
    "islandBar": (2, 120745, 0), "islandNotches": (3, 121032, 0), "islandPillNotches": (3, 121034, 0),
    "bannerMinimized": (1, 120758, 0), "bannerWebPictures": (1, 120762, 0),
    "islandBannerPlace": (2, 120942, 0), "islandCapsLock": (1, 120908, 0),
    "islandNoticeDesktop": (1, 120853, 0), "islandStatusNotices": (1, 121006, 0),
    "islandWinA": (1, 120905, 0), "islandWinN": (1, 120904, 0), "islandChargeFill": (1, 120966, 0),
    "islandDownloadFill": (1, 120965, 0), "calendarHolidays": (1, 121123, 0),
    "islandCalendarBigDay": (1, 120792, 0), "islandWeatherCards": (1, 120790, 0),
    "islandWeatherIcons": (3, 120884, 0), "islandMediaStyle": (1, 120922, 0),
    "mediaButtons": (1, 120755, 0), "mediaTitle": (1, 102687, 0), "islandVisualizerSmooth": (1, 120995, 0),
    "islandOwnsNotifications": (1, 121149, 0),  # decisão 0007 (issue 132), com a nota própria abaixo
}
for _chave, (_valor, _linha, _do_mod) in PADROES_DO_USUARIO.items():
    PADROES[_chave] = (_valor, _linha,
                       f"Padrão da Ilha por decisão do usuário (issue 129); no mod é {_do_mod}.")
PADROES["islandOwnsNotifications"] = (1, 121149, "Padrão da Ilha pela decisão 0007 (issue 132): ela assume as "
                                                  "notificações do Plasma, reiniciando o plasmashell; no mod é 0.")

ANIMACOES = ("Valor único 'animationsIsland' (2986-2994): 1 + ligado + nível × 2 + quadros × 8 + "
             "velocidade × 32; 0 ou menos quer dizer 'ainda não gravado'. Padrões em 2973-2978: "
             "ligado 1, nível 0, velocidade 125, quadros 0 (a Ilha usa quadros 1, 90 por "
             "segundo, e o valor 4010, por decisão do usuário, issue 129). A especificação "
             "permite chaves separadas no lugar do valor empacotado.")

# IslandPref sem chave na tabela (nullptr): guardadas de outro jeito.
PREFS_SEM_CHAVE = {
    "Animations": {"storage": "packed", "storageNote": ANIMACOES, "default": {"value": 1, "line": 2974, "note": None}},
}

# Campos lidos por IslandSliderValue (84401-84431) cuja chave não está em LoadSettings.
CAMPOS_FORA_DE_LOADSETTINGS = {
    "g_islandOpacity": "islandOpacity",  # 121158
    "g_trayListIcons": "trayListIsland",  # 43972
}

# Ordem em que os nomes dos controles deslizantes aparecem em SettingName
# (79000-79090); o último texto do trecho é " (all monitors)".
ORDEM_NOMES_SLIDER = [23, 24, 18, 20, 21, 22, 17, 16, 15, 14, 13, 12, 11, 10, 9, 8, 19, 7, 6,
                      5, 4, 3, 2, 1, 0]

# Unidade mostrada ao lado do nome (79000-79085).
UNIDADES_SLIDER = {n: "%" for n in range(25)}
UNIDADES_SLIDER.update({1: "px", 9: "px", 11: "px", 3: "", 17: "",
                        5: "s"})
# Guardados em décimos e mostrados em segundos com uma casa ("%.1f s", 79004).
DECIMOS_SLIDER = {5}

SLIDERS = {
    2: {"key": "animationsIsland", "storage": "packed", "storageNote": ANIMACOES},
}

# ---------------------------------------------------------------------------
# Escolhas irregulares
# ---------------------------------------------------------------------------

# Expressões de ChoiceCount (43293-43377) que não são um número nem o tamanho de um vetor.
CONTAGENS = {
    "kCustomColors": 3,  # 2814
    "kMediaStyles": 5,  # 42969-42976
    "1 + kTextLanguages": 9,  # 23368
    "(int)std::size(kSetupItemSets) + 1": 4,  # 43266
    # (43372: a terceira opção só existe no estilo Ilha sem entalhes.)
    "!g_settings.islandReserve && NotchCountWanted() == 0 ? 3 : 2": 3,
}

IDIOMAS = ["English", "Português", "中文", "Deutsch", "Español", "Русский", "日本語", "Tiếng Việt"]
ACAO = "action"

# Onde uma linha guarda seu valor (campo storage); sem o campo, um inteiro na chave key.
ARMAZENAMENTOS = {
    "int": "Um inteiro na chave key.",
    "text": "Um texto na chave key.",
    "packed": "Um pedaço do valor único animationsIsland (ver storageNote).",
    "intPerStyle": "Um inteiro em uma de duas chaves (keys), conforme o estilo em uso.",
    "action": "Botões: nenhum fica escolhido e a linha em si não guarda nada.",
    "none": "Não é guardado.",
}

# Por escolha (nome sem o prefixo kChoice). options: (valor guardado, inglês, português),
# na ordem em que aparecem. Textos de ChoiceOption (43431-43691); onde o valor é guardado,
# do tratador do clique (89985-90166).
ESCOLHAS = {
    "AnimationLevel": {"storage": "packed", "storageNote": ANIMACOES, "key": "animationsIsland",
                       "default": {"value": 0, "line": 2975, "note": None}},
    "FrameRate": {
        "storage": "packed", "storageNote": ANIMACOES, "key": "animationsIsland",
        "default": {"value": 1, "line": 2977, "modValue": 0,
                    "note": "Padrão da Ilha por decisão do usuário (issue 129): 90 quadros por "
                            "segundo; no mod é 0 (a taxa da tela)."},
        "options": [(0, "Screen", "Tela"), (1, "90", "90"), (2, "60", "60"), (3, "30", "30")],
        "note": "O valor guardado é o índice; os quadros por segundo vêm de kFrameRates (2983)."},
    "Backup": {
        "storage": ACAO,
        "options": [(0, "Export", "Exportar"), (1, "Import", "Importar"),
                    (2, "Reset", "Redefinir")],
        "note": "Redefinir pede um segundo clique em até 4 s; nesse intervalo o botão mostra "
                "'Sure?' / 'Certeza?' (43443-43445, 89988-90004). O nome da linha dá lugar ao "
                "estado do backup quando há um."},
    "Colors": {
        "storage": ACAO,
        "note": "Cada botão abre o seletor de uma cor própria. Chaves islandColorBackground, "
                "islandColorText, islandColorIcons; padrões 0x1C1C1E, 0xFFFFFF, 0x64D2FF "
                "(2815-2818). O nome vira 'Hard to read: too alike' / 'Difícil de ler: cores "
                "parecidas' quando as cores ficam parecidas (79110-79112)."},
    "IconPack": {
        "storage": "int", "pref": "IconPack",
        "default": {"value": 11, "modValue": 0,
                    "note": "Padrão da Ilha por decisão do usuário (issue 129): Heroicons. No mod "
                            "o padrão é 0 (Windows), que não existe na Ilha (a especificação, "
                            "Substituições, o trocava pelo Fluent)."},
        "optionNotes": {
            "0": "Pacote 'Windows' (fonte Segoe Fluent Icons): não existe na Ilha; o pacote "
                 "Fluent embutido toma o lugar dele como padrão (especificação, Substituições).",
            "1": "Pacote 'Windows 10': não existe na Ilha.",
            "12": "'Sua pasta…': mostra o nome da pasta quando uma foi escolhida (43493-43495); "
                  "sem pasta, o clique abre o seletor de pasta (90024).",
        },
        "note": "Um pacote por linha (ChoiceRows 43390). Ao lado do nome vai o detalhe do "
                "pacote: autor, licença e quantos ícones tem (IconPackDetail 43401-43423). O "
                "nome da linha dá lugar ao estado do download (79120-79123)."},
    "IconFolder": {
        "storage": ACAO,
        "note": "Escolher a pasta, abri-la, salvar nela os ícones atuais (90032-90055). A pasta "
                "fica no texto 'islandIconFolder' (97587). O nome da linha mostra o caminho da "
                "pasta quando há uma (79128-79133)."},
    "TextFont": {
        "storage": "text", "key": "islandTextFont",
        "default": {"value": "", "line": 97602, "note": "Vazio: a fonte padrão."},
        "options": [(0, "Windows'", "A do Windows"), (1, "Choose…", "Escolher…")],
        "note": "O que é guardado é o nome da família (vazio na primeira opção). A segunda "
                "opção abre o seletor de fonte e passa a mostrar o nome escolhido (43551-43561, "
                "90072-90079). Na Ilha a fonte padrão é a Inter embutida."},
    "ClockFont": {
        "storage": "text", "key": "islandClockFont",
        "default": {"value": "", "line": 97602, "note": "Vazio: a fonte da ilha."},
        "options": [(0, "The island's", "A da ilha"), (1, "Choose…", "Escolher…")],
        "note": "Como TextFont."},
    "BannerSize": {
        "options": [(i, t, t) for i, t in enumerate(["50%", "75%", "100%", "125%", "150%", "200%"])],
        "note": "Nomes de kBannerSizeNames (27806); porcentagens em kBannerSizes (27800)."},
    "ShelfLimit": {"options": [(i, t, t) for i, t in enumerate(["5", "10", "20", "30"])]},
    "Language": {
        "storage": "int", "key": "islandLanguage",
        "default": {"value": 0, "line": 120876, "note": None},
        "options": [(0, "Automatic", "Automático")] + [(i + 1, t, t) for i, t in enumerate(IDIOMAS)],
        "note": "Vale para todas as ilhas; a ilha reinicia ao mudar (97655). O núcleo só traz "
                "português e inglês: os outros seis idiomas ficam para depois."},
    "NotesLanguage": {
        "storage": "none",
        "default": {"value": -1, "line": 26030, "note": "-1: o idioma dos textos da ilha."},
        "options": [(i, t, t) for i, t in enumerate(IDIOMAS)],
        "note": "Não é guardado: vale enquanto as Configurações estão abertas (90107-90109)."},
    "RecycleMinSize": {
        "options": [(0, "Always", "Sempre"), (1, "100 MB", "100 MB"), (2, "500 MB", "500 MB"),
                    (3, "1 GB", "1 GB"), (4, "5 GB", "5 GB")],
        "note": "Tamanhos de kRecycleMinMegabytes (35363)."},
    "VisualizerColor": {
        "storage": "int", "pref": "VisualizerColor",
        "options": [(0, "The icons'", "A dos ícones"),
                    (1, "Windows accent", "Destaque do Windows"),
                    (2, "Rainbow", "Arco-íris"), (3, "Customize…", "Personalizar…"),
                    (4, "The cover's", "A da capa")],
        "note": "Personalizar abre o seletor de cor antes de valer (90141-90147)."},
    "LyricsColor": {"storage": "int", "pref": "LyricsColor",
                    "note": "Personalizar abre o seletor de cor antes de valer (90116-90122)."},
    "FillColor": {"storage": "int", "pref": "FillColor",
                  "note": "Personalizar abre o seletor de cor antes de valer (90148-90158)."},
    "FillCopyColor": {"storage": "int", "pref": "FillCopyColor", "note": "Como FillColor."},
    "FillChargeColor": {"storage": "int", "pref": "FillChargeColor", "note": "Como FillColor."},
    "FolderDrag": {
        "storage": "int", "pref": "FolderDrag",
        "options": [(0, "Ask the first time", "Perguntar na primeira vez"),
                    (3, "Ask every time", "Perguntar sempre"),
                    (1, "Copy", "Copiar"), (2, "Move", "Mover")],
        "note": "A ordem mostrada não é a dos valores (kFolderDragShown, 43244)."},
    "Notches": {
        "storage": "intPerStyle", "pref": None, "key": None,
        "keys": ["islandNotches", "islandPillNotches"],
        "default": {"value": 3, "line": 121032, "modValue": 0,
                    "note": "As duas chaves têm padrão 3, decisão do usuário (issue 129); no mod "
                            "é 0."},
        "note": "No estilo Fixo lê e grava 'islandNotches' (IslandPref Notches); nos demais, "
                "'islandPillNotches' (PillNotches) (43752-43754, 90098-90101)."},
    "SetupStyle": {
        "storage": "int", "pref": "Bar",
        "options": [(0, "Island", "Ilha"), (2, "Fixed", "Fixa"), (1, "Bar", "Barra")],
        "note": "Mesma opção da linha Estilo; os botões vêm na ordem Ilha, Fixa, Barra "
                "(StyleSegmentStyle 43236, 90125-90128)."},
    "SetupItems": {
        "storage": ACAO,
        "note": "Liga os itens do conjunto e desliga os demais da lista kSetupItems "
                "(43253-43266): Essencial os 6 primeiros, Dia a dia os 12, Tudo todos; 'Manter "
                "como está' fica escolhido quando os itens não batem com nenhum conjunto."},
    "SetupHide": {
        "storage": ACAO,
        "note": "Grava AutoHide (índice > 0) e, se ligado, HideWhen = índice − 1 (90131-90135). "
                "A terceira opção só aparece no estilo Ilha sem entalhes (43369-43373)."},
    "SetupTheme": {
        "storage": "int", "pref": "Theme",
        "options": [(5, "Like Windows", "Como o Windows"), (2, "Light", "Claro"),
                    (0, "Dark", "Escuro")],
        "note": "Grava o tema: Auto, Claro ou Preto (90136-90140)."},
}

# Linhas de tipos especiais: nome (de SettingName, 78964-79317) e onde guardam.
ESTILOS = [(0, "Island", "Ilha"), (2, "Fixed", "Fixa"), (1, "Bar", "Barra"), (3, "Panel", "Painel")]  # Gurim OS: + Painel


def _nome(en, pt, linha, nota=None):
    d = {"name": {"en": en, "pt": pt}, "nameLine": linha}
    if nota:
        d["note"] = nota
    return d


ESPECIAIS = {
    "style:0": {
        "pref": "Bar", "key": "islandBar", "name": {"en": "Style", "pt": "Estilo"},
        "nameLine": 41511, "default": {"value": 2, "line": 120745, "modValue": 0,
                    "note": "Padrão da Ilha por decisão do usuário (issue 129); no mod é 0."},
        "choice": {"storage": "int", "options": [
            {"value": v, "en": en, "pt": pt} for v, en, pt in ESTILOS]},
        "note": "Três botões na ordem Ilha, Fixa, Barra; valores 0, 2, 1 (43236, 86022-86024). "
                "O glossário deste projeto chama o estilo de 'Fixo'; o texto do mod é 'Fixa'."},
    "theme:0": {
        "pref": "Theme", "key": "islandTheme", "name": {"en": "Colors", "pt": "Cores"},
        "nameLine": 41512, "default": {"value": 0, "line": 3182, "note": None},
        "note": "Amostras redondas; o nome da linha é seguido de ' · ' e o nome do tema "
                "(78972-78975). O tema 4 é o Vidro: uma névoa cinza quase opaca, sem desfoque (3224-3231)."},
    "place:0": _nome("Place", "Posição", 78977,
                     "O nome muda: '(a barra fica no topo)', '(os entalhes ficam no topo)', "
                     "'(ou arraste a pílula)' (78977-78986)."),
    "appPlaces:0": _nome("Place and icons per app", "Posição e ícones por app", 44097,
                         "No estilo Fixo, 'Icons per app (Fixed style)' / 'Ícones por app (estilo "
                         "Fixa)'; na Barra, 'Icons per app (Bar)' / 'Ícones por app (Barra)'; "
                         "seguido da quantidade entre parênteses. Textos guardados: appPlaces, "
                         "appPlacesFixed, appPlacesBar (44082-44084)."),
    "order:0": {"note": "Sem linha própria no mod: a ordem dos itens é a prévia sobre as abas "
                        "(81713). Texto guardado: islandOrder."},
    "profiles:0": {"note": "Sem nome próprio; o título é o da seção. Textos guardados: profiles, "
                           "profileActive, profile<id>."},
    "monitors:0": {"note": "Sem nome próprio; o título é o da seção. Página com o mapa das telas; "
                           "as opções FollowMouse, AllMonitors e outras ficam nela (ver otherKeys)."},
    "lyricsApps:1": _nome("Apps that bring the visualizer", "Apps que trazem o visualizador",
                          78989, "Texto guardado: vizApps."),
    "lyricsApps:0": _nome("Apps that look for lyrics", "Apps que buscam letras", 78991,
                          "Texto guardado: lyricsApps."),
    "shortcut:0": {**_nome("Keys", "Teclas", 79304), "key": "islandMinimizeShortcut",
                   "default": {"value": 330, "line": 41197,
                               "note": "Win+J (kShortcutWin << 8 | 'J'): modificadores no byte "
                                       "alto (1 Win, 2 Ctrl, 4 Alt, 8 Shift), tecla no baixo. Na "
                                       "Ilha, Meta+J."}},
    "shortcut:1": {**_nome("Keys", "Teclas", 79304), "key": "islandShortcut1",
                   "default": {"value": 0, "line": 99028, "note": "0: sem teclas."}},
    "icons:Status": _nome("Status", "Status", 56147),
    "icons:Media": _nome("What's playing", "O que está tocando", 56149),
    "icons:Controls": _nome("Control center", "Central de controle", 56151),
    "icons:Pill": _nome("Pill items", "Itens da pílula", 56153),
    "icons:Buttons": _nome("Panels and buttons", "Painéis e botões", 56155),
    "icons:Other": _nome("Settings", "Configurações", 56157),
    "about:0": _nome("Mac Island & Dock 3.1.1 by caliberda", "Mac Island & Dock 3.1.1 por caliberda",
                     79272, "Na Ilha: a versão da Ilha, a licença e o crédito ao mod."),
    "about:4": _nome("The mod's site · island.caliberda.com.br",
                     "Site do mod · island.caliberda.com.br", 79281),
    "about:1": _nome("Website · caliberda.com.br", "Site · caliberda.com.br", 79275),
    "about:2": _nome("Bugs and ideas · GitHub", "Bugs e ideias · GitHub", 79278),
    "about:3": _nome("Instagram · @cesar.kali", "Instagram · @cesar.kali", 79284),
    "logs:0": _nome("The island's logs", "Os logs da ilha", 79290,
                    "Seguido de ' · ' e o estado (copiado, salvo) quando há um."),
    "logs:1": {"note": "Sem nome: é o próprio texto dos logs (79287)."},
    "setup:0": {"note": "O nome é o título do passo do assistente (79256-79267): Welcome to Mac "
                        "Island & Dock / Boas-vindas ao Mac Island & Dock; Style / Estilo; Items "
                        "on the pill / Itens na pílula; Hiding and notifications / Esconder e "
                        "notificações; Look and dock / Aparência e dock; All set / Tudo pronto."},
}
for _i in range(7):
    ESPECIAIS[f"whatsNew:{_i}"] = {
        "note": "Um cartão por versão do mod ('Mac Island & Dock <versão>', 79292-79301). Na "
                "Ilha, as novidades são as da própria Ilha: a quantidade de cartões não é fixa."}

# ---------------------------------------------------------------------------
# Remoções decididas na especificação
# ---------------------------------------------------------------------------

REMOVIDAS = {
    "dock:0": "aba Dock",
}
OUTRAS_REMOVIDAS = {}
ABAS_REMOVIDAS = []  # a aba Dock voltou, com as opções próprias da Ilha (decisão 0008)
SECOES_REMOVIDAS = ["Dock"]
TEMAS_REMOVIDOS = []
SECOES = {}
ABAS = {
    "Monitors": {"onlyWithMultipleMonitors": True,
                 "note": "Só aparece com duas telas ou mais (SettingTabShown, 43098-43101)."},
}

# Mudanças de disposição causadas pelas remoções (aplicadas pelo extrator).
AJUSTES = {
    "pref:MinimizeKey": {
        "note": "O nome começa com 'Win+J', trocado pelas teclas gravadas quando o atalho muda "
                "(79226-79228). Na Ilha o padrão é Meta+J."},
    "pref:Holidays": {
        "note": "O texto do mod diz 'acessa a internet'; na Ilha os feriados vêm do KHolidays, "
                "sem internet (especificação, Compatibilidade)."},
    "pref:GroupApps": {
        "note": "A parte entre parênteses (apps do Vincular ao Celular) não tem equivalente no "
                "Plasma; o resto da opção vale."},
}

NOTAS = [
    "Os textos (nomes, descrições, valores das escolhas) são os do mod, sem adaptação. Vários "
    "citam o Windows ('Win+J', 'Destaque do Windows', 'Como o Windows', 'Explorador de "
    "Arquivos'); meta.textsMentioningWindows lista as opções. A troca pelo equivalente do "
    "Plasma é de quem montar as Configurações.",
    "O mod escreve 'Fixa' para o estilo que o glossário deste projeto chama de 'Fixo'.",
    "follows é verdadeiro quando a linha fica sob a opção anterior (da qual depende); "
    "followsLevel guarda o número do mod (1 ou 2), que o mod só usa como verdadeiro ou falso.",
    "Os valores guardados das escolhas e dos temas são os do mod, mesmo onde o valor não "
    "existe na Ilha (pacotes de ícones 0 e 1).",
    "13 das 266 linhas do mod não têm descrição na tabela kDescriptions: o texto do assistente, "
    "as quatro escolhas dele, os sete cartões de novidades e o texto dos logs.",
    "Nas Configurações da ilha de outro monitor, o mod acrescenta ' (all monitors)' / "
    "' (todos os monitores)' ao nome das opções compartilhadas (79211-79224, 79086-79088).",
    "O que o mod faz com uma linha esmaecida depende do tipo: o controle deslizante "
    "continua se movendo, valendo para depois (45973); a escolha não responde ao clique "
    "(43809); na chave, o clique na linha abre o que ela precisa, em vez de ligá-la "
    "(82881, OpenNeeds 85964).",
    "As dependências de interfaces internas do Plasma (decisão 0002: 'Não incomodar', brilho, "
    "luz noturna, layout do teclado, estado das janelas, observar notificações) não estão no "
    "catálogo: são estado de execução, a cargo de cada fonte do sistema.",
]

# ---------------------------------------------------------------------------
# Disponibilidade no Plasma e no núcleo
# ---------------------------------------------------------------------------
# Regra da especificação: toda opção do mod continua visível; a que não tem
# equivalente no Plasma, ou cujo item está fora do núcleo, é opção esmaecida
# com o motivo. basis diz de onde veio a classificação:
#   "spec": a especificação nomeia o item (Out of Scope, Substituições, histórias);
#   "inferred": a especificação não nomeia a opção; classificada por quem fez o
#               levantamento e sujeita a confirmação.

ESTADOS = {
    "available": {"pt": "Funciona no núcleo.", "reason": None},
    "notYet": {"pt": "O item está fora do núcleo: opção esmaecida.",
               "reason": {"en": "Not available yet", "pt": "Ainda não disponível"}},
    "noEquivalent": {"pt": "Sem equivalente no Plasma: opção esmaecida; a função não é construída.",
                     "reason": {"en": "No equivalent in Plasma", "pt": "Sem equivalente no Plasma"}},
}

# Fora do núcleo, pelo item citado em Out of Scope da especificação.
_FORA = {
}
_NOTAS_FORA = {}
FORA_DO_NUCLEO = {i: item for item, ids in _FORA.items() for i in ids}
# (Os que a especificação não cita, mas dependem de um item fora do núcleo; hoje nenhum.)
_FORA_INFERIDAS = set()

# id: (basis, detalhe) ou (basis, detalhe, motivo próprio {en, pt})
SEM_EQUIVALENTE = {
    "pref:ActionStartMenuKeys": ("spec", "Menu Win+X (especificação, Substituições)."),
    "pref:ActionCast": ("inferred", "Transmitir (Miracast) não tem interface pública no Plasma."),
    "pref:ActionCaptions": ("inferred", "Legendas ao vivo do Windows; o Plasma não tem."),
    "pref:ActionTouchKeyboard": (
        "inferred", "No Plasma o teclado touch e o teclado virtual são o mesmo; o botão "
                    "'Teclado virtual' cobre os dois."),
    "pref:BellWindows": (
        "inferred", "Abre a central de notificações do Windows; o Plasma não tem interface "
                    "pública para abrir o histórico de notificações do painel."),
    "pref:HideWindowsBanners": (
        "inferred", "Esconder os avisos do sistema enquanto a ilha só observa: sem interface "
                    "pública conhecida. Pode haver saída com Inhibit; a confirmar nas tarefas "
                    "de notificações."),
    "pref:VlcTitle": (
        "inferred", "Contorno para o VLC 3 não ter os controles de mídia do Windows; no Linux "
                    "o VLC já fala MPRIS."),
    "slider:16": (
        "spec", "A força do desfoque é uma configuração global do efeito Desfoque do KWin, "
                "não da janela: o protocolo (ext_background_effect_v1) só pede a região "
                "(decisão 0006). A chave islandGlassBlur continua guardada, nos perfis e no "
                "backup.",
        {"en": "KWin sets the blur strength for every window (System Settings > Desktop "
               "Effects > Blur)",
         "pt": "O KWin define a força do desfoque para todas as janelas (Configurações do "
               "Sistema > Efeitos > Desfoque)"}),
    "pref:ExternalBrightness": (
        "inferred", "Liga o DDC/CI próprio do mod; no Plasma o brilho de cada tela, externa ou "
                    "não, vem do próprio Plasma."),
}

# Disponíveis, mas a especificação não nomeia a opção: equivalente do KDE suposto.
DISPONIVEIS_INFERIDAS = {
    "pref:ActionHotspot": "Hotspot pelo NetworkManager.",
    "pref:ActionProject": "Troca de modo de telas do KScreen (o Meta+P do Plasma).",
    "pref:ActionAccessibility": "Abre a página de Acessibilidade das Configurações do Sistema.",
    "pref:ActionOnScreenKeyboard": "Teclado virtual do KWin.",
    "pref:Microphone": "Silenciar a entrada de áudio pelo PulseAudioQt.",
    "pref:FocusedApp": "Aplicativo em primeiro plano, pelo script do KWin.",
    "pref:FocusedTitle": "Título da janela em primeiro plano, pelo script do KWin.",
    "pref:Countdown": "Item 'tempo até o próximo': conta até os eventos do calendário, os "
                      "alarmes, o timer e o Pomodoro (issue 63).",
    "pref:CountdownEvents": "Depende só dos eventos do calendário, que são do núcleo.",
    "pref:ShortcutNotifications": "Atalho global Meta+N pelo KGlobalAccel.",
    "pref:ShortcutControl": "Atalho global Meta+A pelo KGlobalAccel.",
    "pref:ScreenshotFolder": "Abrir a imagem de um aviso de captura no gerenciador de arquivos.",
    "pref:WebPictures": "Baixar a imagem de um aviso quando ela é um endereço da internet.",
    "pref:ClickThroughKey": "Região de entrada vazia enquanto o atalho está ligado.",
    "pref:ThemeButton": "Troca entre claro e escuro (plasma-apply-colorscheme).",
    "pref:Profiles": "Botão de perfis na pílula; os perfis são do núcleo.",
}

# Valores de escolhas indisponíveis dentro de uma escolha disponível.
VALORES_INDISPONIVEIS = {
    "choice:Language": {v: "notYet" for v in range(3, 9)},
    "choice:NotesLanguage": {v: "notYet" for v in range(2, 8)},
    "choice:IconPack": {0: "noEquivalent", 1: "noEquivalent"},
}


def disponibilidade(opcao):
    ident = opcao["id"]
    if ident in FORA_DO_NUCLEO:
        return {"status": "notYet", "reason": ESTADOS["notYet"]["reason"],
                "basis": "inferred" if ident in _FORA_INFERIDAS else "spec",
                "note": _NOTAS_FORA.get(ident) or
                "Item fora do núcleo: " + FORA_DO_NUCLEO[ident] + "."}
    if ident in SEM_EQUIVALENTE:
        base, detalhe, *motivo_proprio = SEM_EQUIVALENTE[ident]
        return {"status": "noEquivalent",
                "reason": motivo_proprio[0] if motivo_proprio else ESTADOS["noEquivalent"]["reason"],
                "basis": base, "note": detalhe}
    if ident in DISPONIVEIS_INFERIDAS:
        return {"status": "available", "reason": None, "basis": "inferred",
                "note": DISPONIVEIS_INFERIDAS[ident]}
    return {"status": "available", "reason": None, "basis": "spec", "note": None}


# ---------------------------------------------------------------------------
# Opções próprias da Ilha: a aba Dock (decisão 0008)
# ---------------------------------------------------------------------------
# A dock da Ilha segue o macOS, não o mod: a aba Dock do mod é uma linha de texto
# (dock:0, removida) e suas opções ficam no Windhawk (YAML, 1237-2042), de onde vêm
# os padrões e as faixas citados em cada linha. O extrator acrescenta estas opções
# depois das do mod, com "origin": "ilha" e sem linha do código.
#
# Cada opção só fica disponível quando alguém a lê (testar_leitura_das_opcoes.py):
# as demais ficam em _DOCK_FORA, pela issue de .scratch/dock/issues que as constrói.

SECOES_DA_ILHA = [
    ("DockGeneral", "Dock", ("General", "Geral")),
    ("DockHide", "Dock", ("Hiding", "Esconder")),
    ("DockIcons", "Dock", ("Icons", "Ícones")),
    ("DockLook", "Dock", ("Look", "Aparência")),
    # Gurim OS: o visual do Gurim, na aba Aparência
    ("GurimLook", "Look", ("Gurim OS", "Gurim OS")),
    ("GurimCapture", "Look", ("Capture effects", "Captura e efeitos")),
    # Gurim OS: a busca da grade de apps e da barra do Gurim 11, na aba Apps e ferramentas
    ("GurimSearch", "Tools", ("Search", "Busca")),
]

FATOS["dockNoRoom"] = {
    "line": None,
    "pt": "Em todo monitor onde a dock apareceria, a ilha está na borda de baixo (decisão 0008)"}

T_DOCK_SEM_LUGAR = ("The island is at the bottom edge, where the dock goes",
                    "A ilha está na borda de baixo, onde a dock fica")


def _dock(tipo, nome, chave, padrao, secao, en, pt, den, dpt, segue=False, precisa_de="DockOn", **extra):
    regras = [{"when": off(precisa_de), "needs": precisa_de}] if precisa_de else []
    return {"kind": tipo, "pref": nome, "key": chave, "default": padrao, "section": secao,
            "name": (en, pt), "description": (den, dpt), "follows": segue, "rules": regras, **extra}


def _chave(*a, **k):
    return _dock("toggle", *a, **k)


def _desliza(nome, chave, faixa, unidade, *a, **k):
    minimo, maximo, padrao, passo = faixa
    return _dock("slider", nome, chave, padrao, *a,
                 slider={"min": minimo, "max": maximo, "default": padrao, "step": passo, "unit": unidade}, **k)


def _escolhe(nome, chave, padrao, valores, *a, **k):
    return _dock("choice", nome, chave, padrao, *a, options=valores, **k)


DA_ILHA = [
    # --- Geral ---
    _chave("DockOn", "dockOn", 1, "DockGeneral",
           "Show the dock", "Mostrar a dock",
           "A row of app icons at the bottom edge of the screen, macOS style",
           "Uma faixa de ícones de apps na borda de baixo da tela, no estilo do macOS",
           precisa_de=None,
           rules=[{"when": fato("dockNoRoom"), "reason": T_DOCK_SEM_LUGAR, "target": None}]),
    _chave("DockHidePanel", "dockHidePanel", 1, "DockGeneral",
           "Remove the Plasma panels", "Tirar os painéis do Plasma",
           "While the dock is on, every Plasma panel, on any edge and monitor, is saved and removed; they come back as they were when the "
           "dock is turned off. The desktop blinks for a few seconds each time. Off, the dock sits just above a panel at the bottom",
           "Enquanto a dock está ligada, todos os painéis do Plasma, de qualquer borda e monitor, são guardados e removidos; eles voltam como eram quando "
           "a dock é desligada. A área de trabalho pisca por alguns segundos a cada troca. Desligado, a dock fica logo acima de um painel embaixo"),
    # Gurim OS: o layout Gurim 11
    _chave("DockBar", "dockBar", 0, "DockGeneral",
           "Floating bar (Gurim 11 layout)", "Barra flutuante (layout Gurim 11)",
           "The dock becomes a floating bar across the screen, with the icons in the middle and no magnification",
           "A dock vira uma barra flutuante na largura da tela, com os ícones no meio e sem a ampliação", segue=True),
    _chave("DockPrimaryOnly", "dockPrimaryOnly", 0, "DockGeneral",
           "Only on the primary monitor", "Só no monitor principal",
           "Off, the dock is on every monitor that has an island",
           "Desligado, a dock fica em todo monitor que tem uma ilha", segue=True),
    _chave("DockCurrentDesktop", "dockCurrentDesktop", 0, "DockGeneral",
           "Only apps of the current desktop", "Só os apps da área de trabalho atual",
           "Off, the dock shows the open apps of every virtual desktop",
           "Desligado, a dock mostra os apps abertos de todas as áreas de trabalho", segue=True),
    _chave("DockLauncher", "dockLauncher", 1, "DockGeneral",
           "GurimPad button", "Botão do GurimPad",
           "A button at the start of the dock that opens the GurimPad: every app in a full-screen grid, "
           "with search for apps, files and settings. The Super key (the one with the logo) opens it too",
           "Um botão no começo da dock que abre o GurimPad: todos os apps em uma grade em tela cheia, "
           "com busca de apps, arquivos e configurações. A tecla Super (a do logo) também abre", segue=True),
    # Gurim OS: o menu de apps no meio da tela, no lugar da grade.
    _chave("DockAppMenu", "dockAppMenu", 0, "DockGeneral",
           "Apps menu instead of the full-screen grid", "Menu de apps no lugar da grade",
           "The button and the Super key open a menu in the middle of the screen: your favorites, which you drag "
           "into any order, every app and the same search. Off, they open the full-screen grid",
           "O botão e a tecla Super abrem um menu no meio da tela: os favoritos, que você arrasta para a ordem "
           "que quiser, todos os apps e a mesma busca. Desligado, abrem a grade em tela cheia",
           segue=True, precisa_de="DockLauncher"),
    _chave("DockAppMenuWidgets", "dockAppMenuWidgets", 1, "DockGeneral",
           "Widgets in the apps menu", "Widgets no menu de apps",
           "The computer monitor, the calendar and the notifications, below the favorites",
           "O monitor do computador, o calendário e as notificações, abaixo dos favoritos",
           segue=True, precisa_de="DockAppMenu"),
    _chave("DockTrash", "dockTrash", 1, "DockGeneral",
           "Trash", "Lixeira",
           "The trash at the end of the dock", "A lixeira no fim da dock", segue=True),
    # --- Esconder (mod: hiding, 1346-1497) ---
    _escolhe("DockHideWhen", "dockHideWhen", 3,
             [(0, "Never", "Nunca"), (1, "Mouse leaves", "O mouse sai"),
              (2, "Maximized window", "Janela maximizada"), (3, "Window over it", "Janela por cima")],
             "DockHide", "Hide the dock", "Esconder a dock",
             "Never: the dock keeps its strip and maximized windows stop above it",
             "Nunca: a dock reserva a sua faixa, e janelas maximizadas param acima dela"),
    _desliza("DockShowDelay", "dockShowDelay", (0, 2000, 0, 50), "ms", "DockHide",
             "Wait before showing", "Espera antes de mostrar",
             "How long the mouse stays at the edge before the dock comes back",
             "Quanto tempo o mouse fica na borda antes de a dock voltar", segue=True),
    _desliza("DockHideDelay", "dockHideDelay", (0, 5000, 400, 50), "ms", "DockHide",
             "Wait before hiding", "Espera antes de esconder",
             "How long the dock stays after the reason to show it is gone",
             "Quanto tempo a dock fica depois que o motivo para mostrá-la acaba", segue=True),
    _desliza("DockShowDuration", "dockShowDuration", (0, 1000, 260, 10), "ms", "DockHide",
             "Time to slide in", "Duração de entrar",
             "How long the dock takes to slide in", "Quanto a dock leva para entrar", segue=True),
    _desliza("DockHideDuration", "dockHideDuration", (0, 1000, 220, 10), "ms", "DockHide",
             "Time to slide out", "Duração de sair",
             "How long the dock takes to slide out", "Quanto a dock leva para sair", segue=True),
    _desliza("DockRevealHeight", "dockRevealHeight", (0, 24, 0, 1), "px", "DockHide",
             "Edge that brings it back", "Borda que traz de volta",
             "Height of the strip at the screen edge that shows the hidden dock; 0 is automatic: the last two rows",
             "Altura da faixa na borda da tela que mostra a dock escondida; 0 é automática: as duas últimas linhas", segue=True),
    _chave("DockFullscreenGuard", "dockFullscreenGuard", 1, "DockHide",
           "Stay hidden over full-screen apps", "Ficar escondida sobre apps em tela cheia",
           "The dock doesn't come up over games and videos in full screen",
           "A dock não sobe sobre jogos e vídeos em tela cheia"),
    # --- Ícones (mod: 1531-1616, 1650-1667, 1769-1803) ---
    _desliza("DockIconSize", "dockIconSize", (24, 96, 48, 4), "px", "DockIcons",
             "Icon size", "Tamanho dos ícones",
             "The size of the icons at rest", "O tamanho dos ícones em repouso"),
    _desliza("DockIconGap", "dockIconGap", (0, 32, 8, 1), "px", "DockIcons",
             "Space between icons", "Espaço entre os ícones",
             "The gap between one icon and the next", "A folga entre um ícone e o seguinte"),
    _desliza("DockMagnification", "dockMagnification", (100, 250, 170, 10), "%", "DockIcons",
             "Magnification", "Ampliação",
             "How much the icon under the mouse grows; 100% turns it off. Nothing grows while the icons don't fit the widest size",
             "O quanto o ícone sob o mouse cresce; 100% desliga. Nada cresce enquanto os ícones não cabem na largura máxima"),
    _desliza("DockMagnificationRange", "dockMagnificationRange", (40, 300, 150, 10), "px", "DockIcons",
             "Magnification reach", "Alcance da ampliação",
             "How far from the mouse the icons still grow", "Até que distância do mouse os ícones ainda crescem",
             segue=True),
    _chave("DockBounce", "dockBounce", 1, "DockIcons",
           "Bounce while an app opens", "Pular enquanto o app abre",
           "The icon bounces until the app's window shows up; an app asking for attention always bounces",
           "O ícone pula até a janela do app aparecer; o app que pede atenção pula sempre"),
    _chave("DockKeepOpen", "dockKeepOpen", 1, "DockIcons",
           "Keep the dock up while an app opens", "Manter a dock à mostra enquanto o app abre",
           "A dock that hides waits for the app before going away",
           "A dock que se esconde espera o app antes de sair"),
    _desliza("DockKeepOpenDuration", "dockKeepOpenDuration", (0, 5000, 1500, 100), "ms", "DockIcons",
             "How long it stays", "Por quanto tempo fica",
             "How long the dock stays after the app is open", "Quanto a dock fica depois que o app abriu",
             segue=True, precisa_de="DockKeepOpen"),
    _chave("DockDots", "dockDots", 1, "DockIcons",
           "Dot under open apps", "Ponto sob os apps abertos",
           "A small dot under the icon of each app that has a window",
           "Um ponto pequeno sob o ícone de cada app que tem janela"),
    # Gurim OS: outros jeitos de marcar o app aberto, e o nome do app sob o mouse.
    _escolhe("DockIndicator", "dockIndicator", 0,
             [(0, "Dot", "Ponto"), (1, "Dash", "Traço"), (2, "One dot per window", "Um ponto por janela"),
              (3, "Glow", "Brilho"), (4, "Dash that grows in focus", "Traço que cresce em foco")],
             "DockIcons", "Open app indicator", "Marca do app aberto",
             "How the dock marks an app that has a window",
             "Como a dock marca o app que tem janela",
             segue=True, precisa_de="DockDots"),
    _chave("DockLabels", "dockLabels", 1, "DockIcons",
           "App name on hover", "Nome do app ao passar o mouse",
           "A label with the app's name above the icon under the mouse",
           "Um rótulo com o nome do app acima do ícone sob o mouse"),
    _chave("DockSeparator", "dockSeparator", 1, "DockIcons",
           "Separator lines", "Linhas separadoras",
           "A thin line between the pinned apps, the other open apps and the trash",
           "Uma linha fina entre os apps fixados, os outros apps abertos e a lixeira"),
    _escolhe("DockAttention", "dockAttention", 0,
             [(0, "Icon peeks", "O ícone espia"), (1, "Dock shows", "A dock aparece"), (2, "Nothing", "Nada")],
             "DockIcons", "App asking for attention, dock hidden", "App pedindo atenção, com a dock escondida",
             "What happens when an app asks for attention while the dock is hidden",
             "O que acontece quando um app pede atenção com a dock escondida"),
    # --- Aparência (mod: 1684-1752) ---
    _desliza("DockBackgroundOpacity", "dockBackgroundOpacity", (0, 100, 18, 5), "%", "DockLook",
             "Background opacity", "Opacidade do fundo",
             "How much colour sits over the dock's glass; at 0 only the glass is left",
             "O quanto de cor fica sobre o vidro da dock; em 0 fica só o vidro"),
    _escolhe("DockGlassStyle", "dockGlassStyle", 0,
             [(0, "Current Liquid Glass", "Liquid Glass atual"),
              (1, "Island glass", "Vidro da Ilha")],
             "DockLook", "Dock style", "Estilo da dock",
             "Keep the current dock appearance, or follow the Island's light, edge, accent and corner settings",
             "Mantenha o visual atual da Dock ou siga a luz, as bordas, o destaque e os cantos da Ilha"),
    _chave("DockDropActivate", "dockDropActivate", 1, "DockLook",
           "Activate app on file hover", "Ativar app ao passar arquivo",
           "While dragging files, hovering over an open app brings its window to the front so you can drop the files there",
           "Ao arrastar arquivos, passar sobre um app aberto traz a janela dele à frente para você soltar os arquivos nela"),
    _desliza("DockCorner", "dockCorner", (0, 32, 22, 1), "px", "DockLook",
             "Rounded corners", "Cantos arredondados",
             "How round the corners of the dock are", "O quanto os cantos da dock são arredondados"),
    _desliza("DockBottomGap", "dockBottomGap", (0, 24, 2, 1), "px", "DockLook",
             "Gap to the screen edge", "Folga até a borda da tela",
             "The space between the dock and the bottom of the screen",
             "O espaço entre a dock e a borda de baixo da tela"),
    _desliza("DockMaxWidth", "dockMaxWidth", (30, 100, 100, 5), "%", "DockLook",
             "Widest it gets", "Largura máxima",
             "The most of the screen width the dock takes; icons past that scroll with the mouse wheel",
             "O máximo da largura da tela que a dock ocupa; os ícones além disso rolam com a roda do mouse"),
    # --- Gurim OS ---
    _chave("GurimLook", "gurimLook", 1, "GurimLook",
           "Gurim OS look", "Visual do Gurim OS",
           "The thin glass of Gurim OS: its colors, light or dark like the system, the accent color of the "
           "system, 4 px corners on panels and cards, a 1 px border and monospaced labels. On, it replaces the "
           "colors of the island theme",
           "O vidro fino do Gurim OS: as cores dele, claras ou escuras como o sistema, a cor de destaque do "
           "sistema, cantos de 4 px nos painéis e cartões, borda de 1 px e rótulos em fonte mono. Ligado, "
           "ele substitui as cores do tema da ilha",
           precisa_de=None),
    # Gurim OS: os dois vidros dos painéis, na seção Vidro do mod, logo depois de "Vidro claro".
    _escolhe("GlassStyle", "islandGlassStyle", 1,
             [(0, "Liquid Glass Reto", "Liquid Glass Reto"),
              (1, "Liquid Glass Suave", "Liquid Glass Suave")],
             "Glass", "Glass style", "Estilo do vidro",
             "Choose the current straight glass rim or a softer rounded glass without the bright rim",
             "Escolha o vidro reto atual ou o vidro suave com cantos arredondados e sem aro luminoso",
             segue=True, precisa_de="LiquidGlass", tab="Look", order=53),
    _chave("LiquidGlassObsProfile", "islandGlassObsProfile", 0, "GurimCapture",
           "Liquid Glass Skill OBS", "Liquid Glass Skill OBS",
           "Keep KWin blur effects active while OBS or another screen capture is running",
           "Mantém os efeitos de desfoque do KWin ativos enquanto o OBS ou outra captura de tela estiver rodando",
           segue=True, precisa_de=None),
    _chave("GurimAdaptiveText", "gurimAdaptiveText", 1, "GurimLook",
           "Text follows the wallpaper", "Texto acompanha o papel de parede",
           "When the theme's text would be hard to read over the wallpaper, the island, the dock and the bar switch to a light or dark text; the theme stays as it is",
           "Quando o texto do tema ficaria difícil de ler sobre o papel de parede, a ilha, a dock e a barra trocam para um texto claro ou escuro; o tema fica como está",
           precisa_de=None),
    _chave("GurimAccentText", "gurimAccentText", 0, "GurimLook",
           "Text in the accent color", "Textos na cor de destaque",
           "Texts and icons of the island, the panels and the settings use the accent color of the system, lightened or "
           "darkened as needed to stay easy to read. Off, they are black on light and white on dark",
           "Textos e ícones da ilha, dos painéis e das configurações usam a cor de destaque do sistema, clareada ou "
           "escurecida o quanto precisar para continuar fácil de ler. Desligado, ficam pretos no claro e brancos no escuro",
           precisa_de=None),
    # --- Gurim OS: a busca da grade de apps ---
    _chave("SearchFiles", "searchFiles", 1, "GurimSearch",
           "Search files in the home folder", "Buscar arquivos na pasta pessoal",
           "Besides apps and settings, the search also lists files of your home folder by name",
           "Além de apps e configurações, a busca também lista arquivos da sua pasta pessoal pelo nome",
           precisa_de=None),
    _chave("SearchSystemFiles", "searchSystemFiles", 0, "GurimSearch",
           "Show system files", "Mostrar arquivos do sistema",
           "Hidden files and folders, settings, databases, caches, logs and program internals also show up",
           "Arquivos e pastas ocultos, configurações, bancos de dados, caches, registros e partes internas de programas também aparecem",
           segue=True, precisa_de="SearchFiles"),
    _chave("SearchFolderNames", "searchFolderNames", 1, "GurimSearch",
           "Match the folder too", "Procurar também no nome da pasta",
           "A file whose folder has the words shows up after the ones whose name has them",
           "Um arquivo cuja pasta tem as palavras aparece depois dos que têm no nome",
           segue=True, precisa_de="SearchFiles"),
]

# As que ainda não têm quem as leia, pela issue que as constrói (.scratch/dock/issues).
_DOCK_FORA = {
}
FORA_DO_NUCLEO.update({i: item for item, ids in _DOCK_FORA.items() for i in ids})
