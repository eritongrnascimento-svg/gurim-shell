#include "options_catalog.h"

#include "armazenamento/app_places.h"
#include "modelo/command_keys.h"
#include "modelo/pill_order.h"
#include "idioma/languages.h"

#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QPointF>
#include <QSet>
#include <algorithm>
#include <functional>

static void initResource()
{
    Q_INIT_RESOURCE(catalogo); // biblioteca estática: o recurso não se registra sozinho
}

namespace {

const QString kPacked = QStringLiteral("animationsIsland");

// Os itens que os conjuntos do assistente ligam, e quantos cada conjunto liga: Essencial, Dia a
// dia e Tudo (mod: kSetupItems e kSetupItemSets, 43253-43266).
const char *const kSetupItems[] = {
    "Clock", "Battery", "Network", "Volume", "Bell", "Media",
    "Countdown", "Weather", "Timer", "Folders", "NotificationApps", "MediaTitle",
    "ThemeButton", "Microphone", "Notes", "Tasks", "Shortcuts", "Brightness", "InputMethod", "Privacy",
    "UsbDrives", "Desktops", "NetSpeed", "RecycleBin", "Visualizer", "MediaButtons", "Power"};
constexpr int kSetupItemSets[] = {6, 12, int(std::size(kSetupItems))};
constexpr int kKeepItems = int(std::size(kSetupItemSets)); // "Manter como está"
// As opções de cada passo, depois do texto dele (mod: SetupShows, 86218).
const QList<QStringList> kSetupShown = {
    {},
    {QStringLiteral("choice:SetupStyle")},
    {QStringLiteral("choice:SetupItems")},
    {QStringLiteral("choice:SetupHide"), QStringLiteral("pref:ShortcutNotifications"),
     QStringLiteral("pref:ShortcutControl"), QStringLiteral("pref:Banner"), QStringLiteral("pref:HideWindowsBanners")},
    {QStringLiteral("choice:SetupTheme"), QStringLiteral("pref:WindowColor")},
    {},
};
const QString kSetupDone = QStringLiteral("setupDone");
const QString kWhatsNewTold = QStringLiteral("whatsNewTold"); // a última versão avisada (mod: 73695)
// As cores próprias: fundo, texto e ícones (mod: kCustomColorKeys, 2815), e o tema "Minhas
// cores" (ThemeId::Custom), que escolher uma delas liga (mod: SetCustomColor, 97674).
const char *const kCustomColorKeys[] = {"islandColorBackground", "islandColorText", "islandColorIcons"};
constexpr int kThemeCustom = 7;

const QJsonObject &root()
{
    static const QJsonObject loaded = [] {
        initResource();
        QFile file(QStringLiteral(":/ilha/catalogo.json"));
        if (!file.open(QIODevice::ReadOnly))
            qFatal("catalogo.json não está embutido no executável");
        return QJsonDocument::fromJson(file.readAll()).object();
    }();
    return loaded;
}

// Um texto do catálogo ({"en": ..., "pt": ...}) no idioma dado; sem ele, em inglês.
QString localized(const QJsonValue &text, const QString &language)
{
    const QJsonObject texts = text.toObject();
    for (const QString &code : {language, QStringLiteral("en"), QStringLiteral("pt")})
        if (texts.contains(code))
            return texts.value(code).toString();
    return QString();
}

// Os textos do mod que falam do Windows, trocados pelos equivalentes do Plasma (catálogo:
// meta.notes; especificação, Substituições), na ordem da lista. `id` vazio: em qualquer opção,
// porque os motivos das outras citam o nome. Ficam os que nomeiam o que não existe aqui: os
// pacotes Windows e Windows 10 (e os textos da aba Ícones, trocados em Cartao.qml), o estilo
// Windows 11, o menu Win+X e o contorno do VLC 3.
struct Swap {
    const char *id;
    const char *pt, *ptNew;
    const char *en, *enNew;
};
const Swap kSwaps[] = {
    {"", "Win+J", "Meta+J", "Win+J", "Meta+J"},
    {"", "Win+N", "Meta+N", "Win+N", "Meta+N"},
    {"", "Win+A", "Meta+A", "Win+A", "Meta+A"},
    {"", "(as do Windows ficam quietas)", "(as do Plasma ficam quietas)", "(Windows' stay quiet)", "(Plasma's stay quiet)"},
    {"", "(os relógios adicionais do Windows)", "(os fusos do relógio do Plasma)", "(Windows' additional clocks)",
     "(the Plasma clock's time zones)"},
    {"", "Destaque do Windows", "Destaque do Plasma", "Windows accent", "Plasma accent"},
    // O vidro (decisão 0006): o desfoque é o do KWin, e precisa do efeito Desfoque dele.
    {"", "(desfoque do Windows: precisa dos efeitos de transparência dele)", "(o desfoque do KWin: precisa do efeito Desfoque dele)",
     "(Windows' blur: needs its transparency effects)", "(KWin's blur: needs its Blur effect)"},
    {"", "precisa da transparência do Windows", "precisa do efeito Desfoque do KWin", "needs Windows transparency",
     "needs KWin's Blur effect"},
    {"theme:0", "o contrário do Windows", "o contrário do Plasma", "the other way from Windows", "the other way from Plasma"},
    {"choice:SetupTheme", "Como o Windows", "Como o Plasma", "Like Windows", "Like Plasma"},
    {"choice:TextFont", "A do Windows", "A da Ilha (Inter)", "Windows'", "The island's (Inter)"},
    {"pref:InputMethod", "o indicador do Windows", "o indicador do Plasma", "Windows' input indicator", "Plasma's input indicator"},
    {"pref:InputMethod", "", "", "the Windows indicator", "the Plasma indicator"},
    {"pref:ThemeButton", "alterna o Windows", "alterna o Plasma", "switches Windows", "switches Plasma"},
    {"pref:BellWindows", "do próprio Windows", "do próprio Plasma", "Windows' own", "Plasma's own"},
    {"pref:BellWindows", "notificações do Windows", "notificações do Plasma", "Windows' notification", "Plasma's notification"},
    {"choice:FillCopyColor", "pelo Windows (a janela de cópia)", "pelo gerenciador de arquivos (o progresso da cópia)",
     "by Windows (its copy window)", "by the file manager (its copy progress)"},
    {"pref:Desktops", " (Windows 11 24H2 ou mais novo)", "", " (Windows 11 24H2 and later)", ""},
    {"pref:FolderThumbnails", "como no Explorador", "como no gerenciador de arquivos", "as in Explorer", "as in the file manager"},
    {"choice:WeatherUnit", "Windows", "Plasma", "Windows' measurement", "Plasma's measurement"},
    {"choice:WeatherUnit", "", "", "Windows", "Plasma"},
    {"pref:Updates", "Atualizações (winget e Windows Update)", "Atualizações (as do Discover)",
     "Updates (winget and Windows Update)", "Updates (Discover's)"},
    {"pref:Updates", "Mostra atualizações pendentes de apps e do Windows pelo winget e Windows Update",
     "Mostra as atualizações pendentes de apps e do sistema, as mesmas do Discover",
     "Shows pending app and Windows updates from winget and Windows Update",
     "Shows pending app and system updates, the same as Discover"},
    {"pref:ActionExplorer", "abre o Explorador de Arquivos", "abre o gerenciador de arquivos", "opens File Explorer",
     "opens the file manager"},
    {"pref:ActionExplorer", "Explorador de Arquivos", "Gerenciador de arquivos", "File Explorer", "File manager"},
    {"pref:ActionWindowsSettings", "Configurações do Windows", "Configurações do sistema", "Windows' Settings", "System Settings"},
    {"pref:ActionWindowsSettings", "", "", "Windows Settings", "System Settings"},
    {"lyricsApps:1", "sem os controles de mídia do Windows", "sem MPRIS", "without Windows' media controls", "without MPRIS"},
    {"choice:ClockFormat", "Windows", "Plasma", "Windows", "Plasma"},
    {"pref:WorldClocks", "os relógios adicionais que você incluiu no Windows",
     "os fusos horários que você incluiu no relógio do Plasma", "the extra clocks you added in Windows",
     "the time zones you added to the Plasma clock"},
    {"pref:OwnNotifications", "o Windows fica quieto", "o Plasma fica quieto", "Windows stays quiet", "Plasma stays quiet"},
    {"pref:ShortcutNotifications", "em vez das do Windows", "em vez das do Plasma", "instead of Windows'", "instead of Plasma's"},
    {"pref:ShortcutControl", "em vez da do Windows", "em vez da do Plasma", "instead of Windows'", "instead of Plasma's"},
    {"pref:GroupApps", " (os apps do celular do Vincular ao Celular juntos)", "", " (Phone Link's phone apps together)", ""},
    {"pref:GroupApps", ", inclusive os apps do celular do Vincular ao Celular", "", ", Phone Link's phone apps included", ""},
    {"pref:ScreenshotFolder", "no Explorador", "no gerenciador de arquivos", "in Explorer", "in the file manager"},
    {"pref:HideWindowsBanners", "os avisos do Windows", "os avisos do Plasma", "the Windows banners", "the Plasma banners"},
    {"pref:HideWindowsBanners", "do próprio Windows", "do próprio Plasma", "Windows' own", "Plasma's own"},
    // O komorebi do mod é o mosaico do KWin aqui (decisão 0004): o que cada opção faz, dito como o
    // KWin o faz. O nome do layout, que os motivos das outras citam, troca em qualquer opção.
    {"", "komorebi: o layout na pílula (um menu troca)", "KWin: o layout na pílula (um menu troca)",
     "komorebi: its layout on the pill (a menu changes it)", "KWin: its layout on the pill (a menu changes it)"},
    {"pref:ActionKomorebi", "komorebi (iniciar, parar, recarregar)", "Mosaico do KWin (iniciar, parar, recarregar)",
     "komorebi (start, stop, reload)", "KWin tiling (start, stop, reload)"},
    {"pref:ActionKomorebi", "para iniciar, parar ou recarregar o komorebi", "para iniciar, parar ou recarregar o mosaico do KWin",
     "to start, stop or reload komorebi", "to start, stop or reload KWin's tiling"},
    {"pref:KomorebiWhkd", "komorebi: com o whkd (os atalhos dele)", "KWin: com o atalho do mosaico (Meta+T)",
     "komorebi: with whkd (its shortcuts)", "KWin: with the tiling shortcut (Meta+T)"},
    {"pref:KomorebiWhkd", "Os botões do komorebi também iniciam e param o whkd, o ajudante de atalhos",
     "Iniciar também abre o editor de blocos do KWin, pelo atalho dele (Meta+T)",
     "The komorebi buttons also start and stop whkd, its shortcut helper",
     "Starting also opens KWin's tile editor, through its shortcut (Meta+T)"},
    {"pref:KomorebiMasir", "komorebi: com o masir (o foco segue o mouse)", "KWin: com o foco que segue o mouse",
     "komorebi: with masir (focus follows the mouse)", "KWin: with focus follows mouse"},
    {"pref:KomorebiMasir", "Os botões do komorebi também iniciam e param o masir, e o foco segue o mouse",
     "Iniciar e parar também ligam e desligam o foco que segue o mouse do KWin",
     "The komorebi buttons also start and stop masir, so focus follows the mouse",
     "Starting and stopping also turn KWin's focus follows mouse on and off"},
    {"pref:KomorebiLayout", "Mostra as áreas e o layout do komorebi na pílula, um menu o troca",
     "Mostra as áreas de trabalho e o layout do mosaico do KWin na pílula, um menu o troca",
     "Shows komorebi's workspaces and layout on the pill, a menu changes it",
     "Shows the workspaces and the layout of KWin's tiling on the pill, a menu changes it"},
    {"pref:KomorebiLayout", "O komorebi não está instalado", "O mosaico do KWin não está disponível", "komorebi isn't installed",
     "KWin's tiling isn't available"},
    {"pref:KomorebiHideEmpty", "komorebi: esconder as áreas de trabalho sem janelas", "KWin: esconder as áreas de trabalho sem janelas",
     "komorebi: hide the workspaces without windows", "KWin: hide the workspaces without windows"},
    {"pref:KomorebiHideEmpty", "Deixa de fora as áreas do komorebi sem janelas", "Deixa de fora da pílula as áreas de trabalho sem janelas",
     "Leaves out komorebi workspaces that have no windows", "Leaves out workspaces that have no windows"},
};

// Um texto {"en": ..., "pt": ...} com as trocas da opção `id`.
QJsonValue swapped(const QJsonValue &value, const QString &id)
{
    if (!value.isObject())
        return value;
    QJsonObject texts = value.toObject();
    for (const char *language : {"pt", "en"}) {
        const QString key = QLatin1String(language);
        if (!texts.value(key).isString())
            continue;
        QString text = texts.value(key).toString();
        for (const Swap &s : kSwaps) {
            const bool pt = key == QLatin1String("pt");
            const char *from = pt ? s.pt : s.en;
            if (*from && (!*s.id || id == QLatin1String(s.id)))
                text.replace(QString::fromUtf8(from), QString::fromUtf8(pt ? s.ptNew : s.enNew));
        }
        texts.insert(key, text);
    }
    return texts;
}

// O catálogo com as trocas: nomes, descrições, escolhas e motivos.
QJsonObject adapted(QJsonObject root)
{
    QJsonArray options = root.value(QLatin1String("options")).toArray();
    for (auto it = options.begin(); it != options.end(); ++it) {
        QJsonObject o = it->toObject();
        const QString id = o.value(QLatin1String("id")).toString();
        for (const char *field : {"name", "description"})
            o.insert(QLatin1String(field), swapped(o.value(QLatin1String(field)), id));
        QJsonObject choice = o.value(QLatin1String("choice")).toObject();
        QJsonArray choices = choice.value(QLatin1String("options")).toArray();
        for (auto c = choices.begin(); c != choices.end(); ++c)
            *c = swapped(*c, id);
        if (!choice.isEmpty()) {
            choice.insert(QLatin1String("options"), choices);
            o.insert(QLatin1String("choice"), choice);
        }
        QJsonArray dimming = o.value(QLatin1String("dimming")).toArray();
        for (auto d = dimming.begin(); d != dimming.end(); ++d) {
            QJsonObject rule = d->toObject();
            rule.insert(QLatin1String("reason"), swapped(rule.value(QLatin1String("reason")), id));
            *d = rule;
        }
        if (o.contains(QLatin1String("dimming")))
            o.insert(QLatin1String("dimming"), dimming);
        *it = o;
    }
    root.insert(QLatin1String("options"), options);
    return root;
}

// int, text, packed, intPerStyle, action ou none (catalogo/LEIAME.md).
QString storageKind(const QJsonObject &option)
{
    if (option.contains(QLatin1String("storage")))
        return option.value(QLatin1String("storage")).toString();
    const QJsonObject choice = option.value(QLatin1String("choice")).toObject();
    if (choice.contains(QLatin1String("storage")))
        return choice.value(QLatin1String("storage")).toString();
    return QStringLiteral("int");
}

// O pedaço de animationsIsland que cada opção da aba Animações guarda.
struct Packed : PackedAnimations {
    using PackedAnimations::PackedAnimations;
    int &field(const QString &id)
    {
        if (id == QLatin1String("pref:Animations"))
            return on;
        if (id == QLatin1String("choice:AnimationLevel"))
            return level;
        if (id == QLatin1String("choice:FrameRate"))
            return frames;
        return speed; // slider:2
    }
};

QString folded(const QString &text)
{
    QString out;
    for (const QChar c : text.normalized(QString::NormalizationForm_D))
        if (c.category() != QChar::Mark_NonSpacing)
            out += c.toLower();
    return out;
}

QString searchText(const QJsonObject &option)
{
    QStringList parts;
    for (const char *field : {"name", "description"})
        for (const char *language : {"pt", "en"})
            parts << option.value(QLatin1String(field)).toObject().value(QLatin1String(language)).toString();
    for (const QJsonValue &choice : option.value(QLatin1String("choice")).toObject().value(QLatin1String("options")).toArray())
        parts << choice.toObject().value(QLatin1String("pt")).toString()
              << choice.toObject().value(QLatin1String("en")).toString();
    return folded(parts.join(QLatin1Char('\n')));
}

QString choiceText(const QJsonObject &option, int value, const QString &language)
{
    for (const QJsonValue &choice : option.value(QLatin1String("choice")).toObject().value(QLatin1String("options")).toArray())
        if (choice.toObject().value(QLatin1String("value")).toInt() == value)
            return localized(choice, language);
    return QString::number(value);
}

// Nome das linhas especiais que o mod não nomeia.
QString kindName(const QString &kind)
{
    static const QHash<QString, const char *> names{
        {QStringLiteral("profiles"), QT_TRANSLATE_NOOP("OptionsCatalog", "Perfis")},
        {QStringLiteral("order"), QT_TRANSLATE_NOOP("OptionsCatalog", "Prévia da ilha e ordem dos itens")},
        {QStringLiteral("monitors"), QT_TRANSLATE_NOOP("OptionsCatalog", "Monitores")},
        {QStringLiteral("setup"), QT_TRANSLATE_NOOP("OptionsCatalog", "Assistente de configuração")},
        {QStringLiteral("whatsNew"), QT_TRANSLATE_NOOP("OptionsCatalog", "Novidades")},
        {QStringLiteral("logs"), QT_TRANSLATE_NOOP("OptionsCatalog", "Logs")},
    };
    const char *name = names.value(kind);
    return name ? QCoreApplication::translate("OptionsCatalog", name) : kind;
}

} // namespace

QList<OptionSpec> OptionsCatalog::storageOptions()
{
    QList<OptionSpec> list;
    QSet<QString> seen;
    auto add = [&](const QString &key, const QVariant &defaultValue) {
        if (!key.isEmpty() && !seen.contains(key)) {
            seen.insert(key);
            list.append({key, defaultValue});
        }
    };
    // animationsIsland guarda os padrões de suas opções juntos (a Ilha liga os 90 quadros: issue 129).
    Packed packedDefault(0);
    for (const QJsonValue &value : root().value(QLatin1String("options")).toArray()) {
        const QJsonObject option = value.toObject();
        if (storageKind(option) == QLatin1String("packed"))
            packedDefault.field(option.value(QLatin1String("id")).toString()) =
                option.value(QLatin1String("default")).toObject().value(QLatin1String("value")).toInt();
    }
    for (const QJsonValue &value : root().value(QLatin1String("options")).toArray()) {
        const QJsonObject option = value.toObject();
        const QString kind = storageKind(option);
        const QJsonValue standard = option.value(QLatin1String("default")).toObject().value(QLatin1String("value"));
        if (kind == QLatin1String("packed"))
            add(kPacked, packedDefault.pack());
        else if (kind == QLatin1String("text"))
            add(option.value(QLatin1String("key")).toString(), standard.toString());
        else if (kind == QLatin1String("int"))
            add(option.value(QLatin1String("key")).toString(), standard.toInt());
        // intPerStyle: as duas chaves estão em otherKeys. action e none: nada guardado.
    }
    for (const QJsonValue &value : root().value(QLatin1String("otherKeys")).toArray()) {
        const QJsonObject other = value.toObject();
        add(other.value(QLatin1String("key")).toString(),
            other.value(QLatin1String("default")).toObject().value(QLatin1String("value")).toInt());
    }
    return list;
}

OptionsCatalog::OptionsCatalog(SettingsStore *store, QObject *parent)
    : QObject(parent)
    , m_store(store)
    , m_root(adapted(root()))
{
    for (const QJsonValue &value : m_root.value(QLatin1String("options")).toArray()) {
        const QJsonObject option = value.toObject();
        m_byId.insert(option.value(QLatin1String("id")).toString(), option);
        const QString pref = option.value(QLatin1String("pref")).toString();
        if (!pref.isEmpty() && !m_byPref.contains(pref)) // a linha da aba vem antes da do assistente
            m_byPref.insert(pref, option);
    }
    for (const QJsonValue &value : m_root.value(QLatin1String("otherKeys")).toArray())
        m_byPref.insert(value.toObject().value(QLatin1String("pref")).toString(), value.toObject());
    connect(store, &SettingsStore::valueChanged, this, &OptionsCatalog::bump);
}

void OptionsCatalog::setLanguage(const QString &code)
{
    m_language = code;
    emit tabsChanged();
    bump();
}

QString OptionsCatalog::text(const QJsonValue &texts) const
{
    return localized(texts, m_language);
}

void OptionsCatalog::bump()
{
    ++m_revision;
    emit revisionChanged();
}

QVariantList OptionsCatalog::tabs() const
{
    QVariantList list;
    for (const QJsonValue &value : m_root.value(QLatin1String("tabs")).toArray()) {
        const QJsonObject tab = value.toObject();
        const QString id = tab.value(QLatin1String("id")).toString();
        if (id == QLatin1String("Monitors") && m_monitorCount < 2)
            continue;
        list.append(QVariantMap{{QStringLiteral("id"), id},
                                {QStringLiteral("title"), text(tab.value(QLatin1String("title")))},
                                {QStringLiteral("glyph"), tab.value(QLatin1String("glyph")).toString()}});
    }
    return list;
}

// As chaves guardadas das opções das abas dadas, sem repetição.
static QStringList keysOfTabs(const QJsonObject &root, const QStringList &tabs)
{
    QStringList keys;
    for (const QJsonValue &value : root.value(QLatin1String("options")).toArray()) {
        const QJsonObject option = value.toObject();
        const QString key = option.value(QLatin1String("key")).toString();
        if (!key.isEmpty() && tabs.contains(option.value(QLatin1String("tab")).toString()) && !keys.contains(key))
            keys.append(key);
    }
    return keys;
}

QVariantList OptionsCatalog::resettableTabs() const
{
    // O assistente e as novidades só guardam o que já foi visto; não são configurações.
    static const QStringList fora{QStringLiteral("Setup"), QStringLiteral("WhatsNew")};
    QVariantList list;
    for (const QVariant &tab : tabs()) {
        const QString id = tab.toMap().value(QStringLiteral("id")).toString();
        if (!fora.contains(id) && !keysOfTabs(m_root, {id}).isEmpty())
            list.append(tab);
    }
    return list;
}

void OptionsCatalog::resetTabs(const QStringList &tabs)
{
    const QStringList keys = keysOfTabs(m_root, tabs);
    if (keys.isEmpty())
        return;
    m_store->reset(keys);
    m_restore.clear();
    m_restoreOption.clear();
    bump();
}

void OptionsCatalog::setMonitorCount(int count)
{
    if (count == m_monitorCount)
        return;
    m_monitorCount = count;
    emit tabsChanged();
    bump();
}

void OptionsCatalog::setFact(const QString &name, bool holds)
{
    if (m_facts.value(name) == holds)
        return;
    m_facts.insert(name, holds);
    bump();
}

void OptionsCatalog::setSourceMissing(const QStringList &ids, const QString &reason)
{
    for (const QString &id : ids) {
        if (reason.isEmpty())
            m_sourceMissing.remove(id);
        else
            m_sourceMissing.insert(id, reason);
    }
    bump();
}

void OptionsCatalog::setSourceNote(const QStringList &ids, const QString &note)
{
    for (const QString &id : ids) {
        if (note.isEmpty())
            m_sourceNote.remove(id);
        else
            m_sourceNote.insert(id, note);
    }
    bump();
}

QString OptionsCatalog::unavailableReason(const QJsonObject &o) const
{
    const QJsonObject availability = o.value(QLatin1String("availability")).toObject();
    if (availability.value(QLatin1String("status")).toString() != QLatin1String("available"))
        return text(availability.value(QLatin1String("reason"))) + QLatin1String(""); // nunca nulo
    return m_sourceMissing.value(o.value(QLatin1String("id")).toString());
}

QJsonObject OptionsCatalog::option(const QString &id) const
{
    return m_byId.value(id);
}

QVariant OptionsCatalog::stored(const QString &key, const Overlay &overlay) const
{
    const auto planned = overlay.constFind(key);
    return planned != overlay.constEnd() ? *planned : m_store->value(key);
}

int OptionsCatalog::prefValue(const QString &pref, const Overlay &overlay) const
{
    const QJsonObject target = m_byPref.value(pref);
    if (!target.contains(QLatin1String("id"))) // otherKeys: um inteiro na chave
        return stored(target.value(QLatin1String("key")).toString(), overlay).toInt();
    return optionValue(target, overlay).toInt();
}

// A chave em uso de uma escolha guardada por estilo: Fixo usa a primeira, os demais a segunda.
static QString styleKey(const QJsonObject &option, int bar)
{
    return option.value(QLatin1String("keys")).toArray().at(bar == 2 ? 0 : 1).toString();
}

QVariant OptionsCatalog::optionValue(const QJsonObject &option, const Overlay &overlay) const
{
    const QString kind = storageKind(option);
    const QString key = option.value(QLatin1String("key")).toString();
    if (kind == QLatin1String("packed"))
        return Packed(stored(kPacked, overlay).toInt()).field(option.value(QLatin1String("id")).toString());
    if (kind == QLatin1String("intPerStyle"))
        return stored(styleKey(option, prefValue(QStringLiteral("Bar"), overlay)), overlay).toInt();
    if (key.isEmpty() || kind == QLatin1String("action") || kind == QLatin1String("none"))
        return {};
    if (kind == QLatin1String("text")) // a primeira escolha é "a padrão" (texto vazio)
        return stored(key, overlay).toString().isEmpty() ? 0 : 1;
    return stored(key, overlay).toInt();
}

std::pair<QString, QVariant> OptionsCatalog::writeFor(const QJsonObject &option, const QVariant &value,
                                                     const Overlay &overlay) const
{
    const QString kind = storageKind(option);
    const QString key = option.value(QLatin1String("key")).toString();
    int number = value.toInt();
    if (option.value(QLatin1String("kind")).toString() == QLatin1String("toggle"))
        number = value.toBool() ? 1 : 0;
    if (option.contains(QLatin1String("slider"))) {
        const QJsonObject slider = option.value(QLatin1String("slider")).toObject();
        number = qBound(slider.value(QLatin1String("min")).toInt(), number, slider.value(QLatin1String("max")).toInt());
    }
    if (kind == QLatin1String("packed")) {
        Packed packed(stored(kPacked, overlay).toInt());
        packed.field(option.value(QLatin1String("id")).toString()) = number;
        return {kPacked, packed.pack()};
    }
    if (kind == QLatin1String("intPerStyle"))
        return {styleKey(option, prefValue(QStringLiteral("Bar"), overlay)), number};
    if (kind == QLatin1String("text"))
        return {number == 0 ? key : QString(), QString()};
    if (kind == QLatin1String("int"))
        return {key, number};
    return {};
}

// A linha "Posição" não tem chave: grava o lugar da pílula, em milésimos (mod: LoadPlaces).
static const QString kPlaceRow = QStringLiteral("place:0");

QVariant OptionsCatalog::value(const QString &id) const
{
    if (id == kPlaceRow)
        return QPointF(m_store->value(QStringLiteral("placeX")).toInt() / 1000.0,
                       m_store->value(QStringLiteral("placeY")).toInt() / 1000.0);
    if (id == QLatin1String("choice:SetupItems")) {
        for (int set = 0; set < kKeepItems; ++set) {
            bool same = true;
            for (int i = 0; i < int(std::size(kSetupItems)); ++i)
                same = same && (prefValue(QLatin1String(kSetupItems[i]), {}) > 0) == (i < kSetupItemSets[set]);
            if (same)
                return set;
        }
        return kKeepItems;
    }
    if (id == QLatin1String("choice:SetupHide")) {
        // A linha, e quando ela vem; "janela por cima" não está entre as do assistente.
        const int when = prefValue(QStringLiteral("HideWhen"), {});
        return prefValue(QStringLiteral("AutoHide"), {}) <= 0 ? 0 : when <= 1 ? when + 1 : -1;
    }
    if (id == QLatin1String("choice:NotesLanguage") && !m_unsaved.contains(id)) {
        for (int choice = 1; !Languages::code(choice).isEmpty(); ++choice)
            if (Languages::code(choice) == m_language)
                return choice - 1; // as notas não têm o Automático
        return 0;
    }
    if (m_unsaved.contains(id))
        return m_unsaved.value(id);
    const QJsonObject o = option(id);
    const QVariant v = optionValue(o, {});
    if (v.isValid() && o.value(QLatin1String("kind")).toString() == QLatin1String("toggle"))
        return v.toInt() > 0;
    return v;
}

void OptionsCatalog::setValue(const QString &id, const QVariant &value)
{
    if (id == kPlaceRow) {
        // Um dos nove pontos, da esquerda para a direita e de cima para baixo (mod: 90192).
        // Esmaecida, a grade não responde (mod: 82773).
        const int dot = value.toInt();
        if (dot < 0 || dot > 8 || state(id).value(QStringLiteral("dimmed")).toBool())
            return;
        m_store->setValue(QStringLiteral("placeX"), dot % 3 * 500);
        m_store->setValue(QStringLiteral("placeY"), dot / 3 * 500);
        return;
    }
    if (id == QLatin1String("choice:SetupItems")) {
        m_store->setValues(setupItems(value.toInt()));
        return;
    }
    if (id == QLatin1String("choice:SetupHide")) {
        const auto [autoHide, on] = writeFor(m_byPref.value(QStringLiteral("AutoHide")), value.toInt() > 0, {});
        QVariantHash values{{autoHide, on}};
        if (value.toInt() > 0) {
            const auto [when, which] = writeFor(m_byPref.value(QStringLiteral("HideWhen")), value.toInt() - 1, {});
            values.insert(when, which);
        }
        m_store->setValues(values);
        return;
    }
    if (storageKind(option(id)) == QLatin1String("none")) {
        m_unsaved.insert(id, value.toInt()); // vale enquanto a Ilha roda
        bump();
        return;
    }
    // "Personalizar…" das cores da letra e do visualizador: o seletor de cor primeiro, e só vale
    // escolhida (mod: 90116-90122 e 90141-90147).
    if ((id == QLatin1String("choice:LyricsColor") && value.toInt() == 2)
        || (id == QLatin1String("choice:VisualizerColor") && value.toInt() == 3) || (fillKind(id) >= 0 && value.toInt() == 3)) {
        emit actionRequested(id, value.toInt());
        return;
    }
    const auto [key, toStore] = writeFor(option(id), value, {});
    if (key.isEmpty())
        emit actionRequested(id, value.toInt());
    else
        m_store->setValue(key, toStore);
}

QString OptionsCatalog::keysText(int stored) const
{
    return CommandKeys::clean(stored) ? CommandKeys::text(stored) : QString();
}

int OptionsCatalog::keysOf(int qtKey, int modifiers) const
{
    return CommandKeys::clean(CommandKeys::comboOf(qtKey, Qt::KeyboardModifiers(modifiers)));
}

bool OptionsCatalog::holds(const QJsonObject &when, const Overlay &overlay) const
{
    if (when.contains(QLatin1String("all")) || when.contains(QLatin1String("any"))) {
        const bool all = when.contains(QLatin1String("all"));
        for (const QJsonValue &part : when.value(QLatin1String(all ? "all" : "any")).toArray())
            if (holds(part.toObject(), overlay) != all)
                return !all;
        return all;
    }
    if (when.contains(QLatin1String("not")))
        return !holds(when.value(QLatin1String("not")).toObject(), overlay);
    if (when.contains(QLatin1String("cond")))
        return holds(m_root.value(QLatin1String("meta")).toObject().value(QLatin1String("conditions")).toObject()
                         .value(when.value(QLatin1String("cond")).toString()).toObject()
                         .value(QLatin1String("expr")).toObject(),
                     overlay);
    if (when.contains(QLatin1String("fact")))
        return m_facts.value(when.value(QLatin1String("fact")).toString());

    const int current = when.contains(QLatin1String("choice"))
        ? optionValue(option(QLatin1String("choice:") + when.value(QLatin1String("choice")).toString()), overlay).toInt()
        : prefValue(when.value(QLatin1String("pref")).toString(), overlay);
    if (when.contains(QLatin1String("on")))
        return (current > 0) == when.value(QLatin1String("on")).toBool();
    if (when.contains(QLatin1String("eq")))
        return current == when.value(QLatin1String("eq")).toInt();
    if (when.contains(QLatin1String("ne")))
        return current != when.value(QLatin1String("ne")).toInt();
    if (when.contains(QLatin1String("gt")))
        return current > when.value(QLatin1String("gt")).toInt();
    return false;
}

int OptionsCatalog::dimmingCase(const QJsonObject &option, const Overlay &overlay) const
{
    const QJsonArray cases = option.value(QLatin1String("dimming")).toArray();
    for (int i = 0; i < cases.size(); ++i)
        if (holds(cases.at(i).toObject().value(QLatin1String("when")).toObject(), overlay))
            return i;
    return -1;
}

QVariantMap OptionsCatalog::state(const QString &id) const
{
    const QJsonObject o = option(id);
    const QString missing = unavailableReason(o);
    const bool available = missing.isNull();
    QVariantMap state{{QStringLiteral("available"), available},
                      {QStringLiteral("dimmed"), !available},
                      {QStringLiteral("reason"), QString()},
                      {QStringLiteral("note"), m_sourceNote.value(id)}};
    if (!available) {
        state[QStringLiteral("reason")] = missing;
        return state;
    }
    const int index = dimmingCase(o, {});
    if (index >= 0) {
        const QJsonObject rule = o.value(QLatin1String("dimming")).toArray().at(index).toObject();
        QString reason = text(rule.value(QLatin1String("reason")));
        // Como no mod (85851-85867): com alvo, o motivo aponta o que mudar.
        if (!reason.isEmpty() && rule.value(QLatin1String("target")).isObject())
            reason += QStringLiteral("  › ") + tr("o que mudar"); // "  ›" separa o motivo, ver needs()
        state[QStringLiteral("dimmed")] = true;
        state[QStringLiteral("reason")] = reason;
    }
    return state;
}

OptionsCatalog::Plan OptionsCatalog::plan(const QJsonObject &o) const
{
    Plan plan;
    if (!unavailableReason(o).isNull())
        return plan;

    Overlay overlay;
    QSet<QString> changed;
    auto change = [&](const QJsonObject &target, const QVariant &value, const QString &text) {
        // otherKeys não tem id: um inteiro direto na chave.
        const auto [key, toStore] = target.contains(QLatin1String("id"))
            ? writeFor(target, value, overlay)
            : std::pair<QString, QVariant>{target.value(QLatin1String("key")).toString(), value.toInt()};
        plan.changes.append({key, stored(key, overlay), toStore, text});
        overlay.insert(key, toStore);
    };

    for (int round = 0; round < 8; ++round) {
        const int index = dimmingCase(o, overlay);
        if (index < 0)
            break;
        const QJsonObject rule = o.value(QLatin1String("dimming")).toArray().at(index).toObject();
        const QJsonObject how = rule.value(QLatin1String("change")).toObject();
        if (how.isEmpty())
            return plan;

        QString pref = how.value(QLatin1String("toggle")).toString();
        int next = 0;
        QString text;
        if (!pref.isEmpty()) {
            next = prefValue(pref, overlay) > 0 ? 0 : 1;
            const QString name = this->text(m_byPref.value(pref).value(QLatin1String("name")));
            text = next ? tr("Ligar “%1”").arg(name) : tr("Desligar “%1”").arg(name);
        } else {
            pref = how.value(QLatin1String("try")).toString();
            QJsonObject shown = m_byPref.value(pref); // a linha que dá nome à mudança
            if (pref == QLatin1String("activeNotches")) {
                pref = prefValue(QStringLiteral("Bar"), overlay) == 2 ? QStringLiteral("Notches")
                                                                      : QStringLiteral("PillNotches");
                shown = option(QStringLiteral("choice:Notches"));
            }
            const int current = prefValue(pref, overlay);
            const QJsonObject target = m_byPref.value(pref);
            bool found = false;
            for (const QJsonValue &candidate : how.value(QLatin1String("values")).toArray()) {
                if (candidate.toInt() == current)
                    continue;
                Overlay tried = overlay;
                tried.insert(target.value(QLatin1String("key")).toString(), candidate.toInt());
                if (!holds(rule.value(QLatin1String("when")).toObject(), tried)) {
                    next = candidate.toInt();
                    found = true;
                    break;
                }
            }
            if (!found)
                return plan;
            text = QStringLiteral("“%1”: %2").arg(this->text(shown.value(QLatin1String("name"))),
                                                  choiceText(shown, next, m_language));
        }
        if (changed.contains(pref))
            return plan;
        changed.insert(pref);
        change(m_byPref.value(pref), next, text);
    }
    if (dimmingCase(o, overlay) >= 0)
        return plan;
    plan.complete = true;
    if (o.value(QLatin1String("kind")).toString() == QLatin1String("toggle") && optionValue(o, overlay).toInt() <= 0)
        change(o, true, tr("Ligar “%1”").arg(text(o.value(QLatin1String("name")))));
    return plan;
}

QVariantMap OptionsCatalog::needs(const QString &id) const
{
    const QJsonObject o = option(id);
    const Plan p = plan(o);
    QStringList texts;
    for (const Change &change : p.changes)
        texts << change.text;
    const QString name = text(o.value(QLatin1String("name")));
    const bool available = state(id).value(QStringLiteral("available")).toBool();
    // O motivo que leva a uma página do sistema, não a uma opção (o vidro fosco sem o efeito Desfoque).
    QString page;
    if (available) {
        const int index = dimmingCase(o, {});
        if (index >= 0
            && o.value(QLatin1String("dimming")).toArray().at(index).toObject().value(QLatin1String("target")).toObject()
                    .value(QLatin1String("kind")).toString() == QLatin1String("kwinEffects"))
            page = QStringLiteral("kcm_kwin_effects");
    }
    return {{QStringLiteral("page"), page},
            {QStringLiteral("title"),
             !available ? state(id).value(QStringLiteral("reason")).toString()
             : texts.isEmpty() ? state(id).value(QStringLiteral("reason")).toString().section(QStringLiteral("  ›"), 0, 0)
             : name.isEmpty() ? tr("Para usar isto, mude:")
                              : tr("Para usar “%1”, mude:").arg(name)},
            {QStringLiteral("changes"), texts},
            {QStringLiteral("complete"), p.complete},
            {QStringLiteral("canChange"), !texts.isEmpty()}};
}

void OptionsCatalog::applyNeeds(const QString &id)
{
    const Plan p = plan(option(id));
    if (p.changes.isEmpty())
        return;
    for (const Change &change : p.changes)
        m_store->setValue(change.key, change.after);
    m_restore = p.changes;
    m_restoreOption = id;
    bump();
}

void OptionsCatalog::restoreNeeds()
{
    // Da última para a primeira, pulando o que foi mudado de novo desde então.
    for (auto change = m_restore.crbegin(); change != m_restore.crend(); ++change)
        if (m_store->value(change->key) == change->after)
            m_store->setValue(change->key, change->before);
    m_restore.clear();
    m_restoreOption.clear();
    bump();
}

QVariantMap OptionsCatalog::row(const QJsonObject &o) const
{
    const QString kind = o.value(QLatin1String("kind")).toString();
    QString name = text(o.value(QLatin1String("name")));
    // O vidro ligado que não aparece diz por quê, no nome (mod: 79231-79243).
    if (o.value(QLatin1String("id")).toString() == QLatin1String("pref:LiquidGlass")
        && optionValue(o, {}).toInt() > 0) {
        if (m_facts.value(QStringLiteral("energySaver")))
            name += tr(" · cor lisa enquanto a economia de energia está ligada");
        else if (m_facts.value(QStringLiteral("blurOff")))
            name += tr(" · cor lisa: o efeito Desfoque do KWin está desligado (Configurações do Sistema > Efeitos)");
    }
    QVariantMap row{{QStringLiteral("id"), o.value(QLatin1String("id")).toString()},
                    {QStringLiteral("kind"), kind},
                    {QStringLiteral("tab"), o.value(QLatin1String("tab")).toString()},
                    {QStringLiteral("name"), name.isEmpty() ? kindName(kind) : name},
                    {QStringLiteral("description"), text(o.value(QLatin1String("description")))},
                    {QStringLiteral("follows"), o.value(QLatin1String("follows")).toBool()},
                    // O ícone do cartão, como o mod o dá (código ou constante); vazio se não tem.
                    {QStringLiteral("glyph"), o.value(QLatin1String("glyph")).toString()}};

    QString control = QStringLiteral("placeholder");
    if (kind == QLatin1String("place") || kind == QLatin1String("appPlaces") || kind == QLatin1String("profiles")
        || kind == QLatin1String("monitors") || kind == QLatin1String("about") || kind == QLatin1String("logs")
        || kind == QLatin1String("whatsNew") || kind == QLatin1String("setup") || kind == QLatin1String("shortcut")) {
        // A grade de nove pontos, a lista por app, os perfis, o mapa das telas, e as abas finais.
        control = kind;
    } else if (o.value(QLatin1String("id")).toString() == QLatin1String("lyricsApps:0")) {
        // A lista dos apps que buscam letras.
        control = QStringLiteral("lyricsApps");
    } else if (o.value(QLatin1String("id")).toString() == QLatin1String("lyricsApps:1")) {
        // A lista dos apps que trazem o visualizador.
        control = QStringLiteral("vizApps");
    } else if (kind == QLatin1String("toggle")) {
        control = QStringLiteral("toggle");
    } else if (kind == QLatin1String("slider")) {
        control = QStringLiteral("slider");
        const QJsonObject slider = o.value(QLatin1String("slider")).toObject();
        for (const char *field : {"min", "max", "step", "default"})
            row.insert(QLatin1String(field), slider.value(QLatin1String(field)).toInt());
        row.insert(QStringLiteral("unit"), slider.value(QLatin1String("unit")).toString());
        row.insert(QStringLiteral("tenths"), slider.value(QLatin1String("tenths")).toBool());
    } else if (kind == QLatin1String("choice") || kind == QLatin1String("style") || kind == QLatin1String("theme")) {
        // Os idiomas: um valor vale quando a Ilha tem os textos dele (traducoes/), não pelo catálogo.
        const QString id = o.value(QLatin1String("id")).toString();
        const bool languages = id == QLatin1String("choice:Language") || id == QLatin1String("choice:NotesLanguage");
        const int firstLanguage = id == QLatin1String("choice:NotesLanguage") ? 1 : 0; // as notas não têm o Automático
        const QStringList withTexts = languages ? Languages::available() : QStringList();
        QVariantList options;
        for (const QJsonValue &value : o.value(QLatin1String("choice")).toObject().value(QLatin1String("options")).toArray()) {
            const QJsonObject choice = value.toObject();
            options.append(QVariantMap{{QStringLiteral("value"), choice.value(QLatin1String("value")).toInt()},
                                       {QStringLiteral("text"), text(choice)},
                                       {QStringLiteral("name"), choice.value(QLatin1String("id")).toString()},
                                       {QStringLiteral("disabled"),
                                        languages ? !withTexts.contains(Languages::code(choice.value(QLatin1String("value")).toInt() + firstLanguage))
                                                        && choice.value(QLatin1String("value")).toInt() + firstLanguage > 0
                                                  : choice.contains(QLatin1String("status"))}});
        }
        row.insert(QStringLiteral("options"), options);
        // A lista longa (os pacotes de ícones) fica uma por linha, como no mod (FitChoice, 78794).
        // Onde os avisos aparecem: uma tela pequena com os nove pontos (mod: 81174).
        control = kind == QLatin1String("theme") ? QStringLiteral("swatches")
            : row.value(QStringLiteral("id")) == QLatin1String("choice:BannerPlace") ? QStringLiteral("bannerPlace")
            : options.size() > 10 ? QStringLiteral("list") : QStringLiteral("segmented");
    }
    row.insert(QStringLiteral("control"), control);
    // O Sobre: a versão e a licença da Ilha e, em ordem, de onde ela vem: é um fork da Ilha de Heber
    // Freitas, que replica para o Plasma o mod Mac Island & Dock do Windhawk, de caliberda (GPL-3.0,
    // conferido no cabeçalho do mod: "@license GPL-3.0"). Os sites abrem num clique.
    const QString id = row.value(QStringLiteral("id")).toString();
    if (id == QLatin1String("about:0")) {
        row.insert(QStringLiteral("name"), QStringLiteral("Ilha do Gurim " ILHA_VERSION));
        row.insert(QStringLiteral("description"), tr("Software livre, sob a licença GPL-3.0 · Parte da Gurim Shell, do Gurim OS"));
    } else if (id == QLatin1String("about:4")) {
        row.insert(QStringLiteral("name"), tr("Fork da Ilha · Heber Freitas"));
        row.insert(QStringLiteral("description"),
                   tr("Esta Ilha é um fork da Ilha de Heber Freitas, a réplica para o KDE Plasma do mod do Windhawk"));
    } else if (id == QLatin1String("about:1")) {
        row.insert(QStringLiteral("name"), tr("Mod original · Mac Island & Dock, por caliberda"));
        row.insert(QStringLiteral("description"), tr("Mod do Windhawk, sob a licença GPL-3.0 · island.caliberda.com.br"));
    } else if (id == QLatin1String("about:2")) {
        row.insert(QStringLiteral("name"), tr("Site do autor do mod · caliberda.com.br"));
        row.insert(QStringLiteral("description"), tr("Os outros projetos de caliberda e um link do Discord"));
    } else if (id == QLatin1String("about:3")) {
        row.insert(QStringLiteral("name"), tr("Instagram do autor do mod · @cesar.kali"));
        row.insert(QStringLiteral("description"), tr("Para falar com caliberda e acompanhar os projetos dele"));
    }
    static const QHash<QString, QString> kLinks{
        {QStringLiteral("about:1"), QStringLiteral("https://island.caliberda.com.br")},
        {QStringLiteral("about:2"), QStringLiteral("https://caliberda.com.br")},
        {QStringLiteral("about:3"), QStringLiteral("https://www.instagram.com/cesar.kali")}};
    if (kLinks.contains(id))
        row.insert(QStringLiteral("url"), kLinks.value(id));
    if (id == QLatin1String("logs:0")) // o mod cita o log do Windhawk
        row.insert(QStringLiteral("description"),
                   tr("Um resumo do computador, as configurações da ilha e as últimas 300 linhas de log dela"));
    if (id == QLatin1String("logs:1"))
        row.insert(QStringLiteral("name"), tr("O texto dos logs"));
    return row;
}

QVariantList OptionsCatalog::rows(const QString &tab, const QString &search) const
{
    const QString wanted = folded(search.trimmed());
    QHash<QString, QJsonObject> sections;
    for (const QJsonValue &value : m_root.value(QLatin1String("sections")).toArray())
        sections.insert(value.toObject().value(QLatin1String("id")).toString(), value.toObject());

    QVariantList list;
    if (wanted.isEmpty()) {
        // A prévia fica no topo das abas que alteram a ilha: as que vêm antes de Monitores.
        bool before = false;
        for (const QJsonValue &value : m_root.value(QLatin1String("tabs")).toArray()) {
            const QString id = value.toObject().value(QLatin1String("id")).toString();
            if (id == QLatin1String("Monitors"))
                break;
            before |= id == tab;
        }
        if (before)
            list.append(row(option(QStringLiteral("order:0"))));
    }

    QString lastSection;
    for (const QJsonValue &value : m_root.value(QLatin1String("options")).toArray()) {
        const QJsonObject o = value.toObject();
        const QString section = o.value(QLatin1String("section")).toString();
        if (o.value(QLatin1String("kind")).toString() == QLatin1String("order"))
            continue;
        // As novidades são as da Ilha: um cartão por versão dela. (O about:2, os bugs e ideias do mod, virou
        // o site do autor do mod, nos créditos.)
        const QString id = o.value(QLatin1String("id")).toString();
        if (o.value(QLatin1String("kind")).toString() == QLatin1String("whatsNew") && id != QLatin1String("whatsNew:0"))
            continue;
        if (section == QLatin1String("Monitors") && m_monitorCount < 2)
            continue;
        if (wanted.isEmpty() ? o.value(QLatin1String("tab")).toString() != tab
                             : section == QLatin1String("Setup") || !searchText(o).contains(wanted))
            continue;
        if (section != lastSection) {
            lastSection = section;
            if (sections.value(section).value(QLatin1String("hasLabel")).toBool())
                list.append(QVariantMap{{QStringLiteral("kind"), QStringLiteral("label")},
                                        {QStringLiteral("id"), QStringLiteral("label:") + section},
                                        {QStringLiteral("name"), text(sections.value(section).value(QLatin1String("title")))}});
        }
        if (id == QLatin1String("whatsNew:0"))
            list.append(whatsNew());
        else
            list.append(row(o));
    }
    return list;
}

QStringList OptionsCatalog::unresolvedReferences() const
{
    QStringList missing;
    const QJsonObject meta = m_root.value(QLatin1String("meta")).toObject();
    std::function<void(const QJsonObject &)> check = [&](const QJsonObject &when) {
        for (const char *group : {"all", "any"})
            for (const QJsonValue &part : when.value(QLatin1String(group)).toArray())
                check(part.toObject());
        if (when.contains(QLatin1String("not")))
            check(when.value(QLatin1String("not")).toObject());
        if (when.contains(QLatin1String("pref")) && !m_byPref.contains(when.value(QLatin1String("pref")).toString()))
            missing << QLatin1String("pref ") + when.value(QLatin1String("pref")).toString();
        if (when.contains(QLatin1String("choice"))
            && !m_byId.contains(QLatin1String("choice:") + when.value(QLatin1String("choice")).toString()))
            missing << QLatin1String("choice ") + when.value(QLatin1String("choice")).toString();
        if (when.contains(QLatin1String("cond"))
            && !meta.value(QLatin1String("conditions")).toObject().contains(when.value(QLatin1String("cond")).toString()))
            missing << QLatin1String("cond ") + when.value(QLatin1String("cond")).toString();
        if (when.contains(QLatin1String("fact"))
            && !meta.value(QLatin1String("facts")).toObject().contains(when.value(QLatin1String("fact")).toString()))
            missing << QLatin1String("fact ") + when.value(QLatin1String("fact")).toString();
    };
    for (const QJsonValue &condition : meta.value(QLatin1String("conditions")).toObject())
        check(condition.toObject().value(QLatin1String("expr")).toObject());
    for (const QJsonObject &o : m_byPref)
        for (const QJsonValue &value : o.value(QLatin1String("dimming")).toArray()) {
            check(value.toObject().value(QLatin1String("when")).toObject());
            const QJsonObject how = value.toObject().value(QLatin1String("change")).toObject();
            const QString pref = how.contains(QLatin1String("toggle")) ? how.value(QLatin1String("toggle")).toString()
                                                                       : how.value(QLatin1String("try")).toString();
            if (!how.isEmpty() && pref != QLatin1String("activeNotches") && !m_byPref.contains(pref))
                missing << QLatin1String("change ") + pref;
        }
    for (const QJsonObject &o : m_byId)
        for (const QJsonValue &value : o.value(QLatin1String("dimming")).toArray())
            check(value.toObject().value(QLatin1String("when")).toObject());
    missing.removeDuplicates();
    return missing;
}

// Posição e ícones por app (mod: a vista AppPlaces, 82946 e 90355-90486).

constexpr int kClockGroup = 5; // PillGroup do mod

int OptionsCatalog::appPlacesStyle() const
{
    const int style = m_store->value(QStringLiteral("islandBar")).toInt(); // 0 Ilha, 1 Barra, 2 Fixo
    return style == 1 || style == 3 ? AppPlacesBar : style == 2 ? AppPlacesFixed : AppPlacesIsland; // 3: Painel (Gurim OS)
}

// Mod: AppPlacesKey (44083).
QString OptionsCatalog::appPlacesKey() const
{
    const int style = appPlacesStyle();
    return style == AppPlacesFixed ? QStringLiteral("appPlacesFixed")
        : style == AppPlacesBar    ? QStringLiteral("appPlacesBar")
                                   : QStringLiteral("appPlaces");
}

QList<AppPlace> OptionsCatalog::loadedAppPlaces() const
{
    return loadAppPlaces(m_store->value(appPlacesKey()).toString(),
                         [this](const char *key) { return m_store->value(QLatin1String(key)).toInt(); });
}

QString OptionsCatalog::appPlacesTitle() const
{
    const int style = appPlacesStyle();
    const QString name = style == AppPlacesFixed ? tr("Ícones por app (estilo Fixo)")
        : style == AppPlacesBar                  ? tr("Ícones por app (Barra)")
                                                 : tr("Posição e ícones por app");
    return name + QStringLiteral(" (%1)").arg(loadedAppPlaces().size());
}

int OptionsCatalog::globalClockParts() const
{
    auto on = [this](const char *key) { return m_store->value(QLatin1String(key)).toInt() > 0; };
    return (on("clockSeconds") ? 1 : 0) | (on("clockWeekday") ? 2 : 0) | (on("clockDate") ? 4 : 0)
        | (on("clockYear") ? 8 : 0);
}

QString OptionsCatalog::nameOfKey(const QString &key) const
{
    for (const QJsonObject &o : m_byId)
        if (o.value(QLatin1String("key")).toString() == key)
            return text(o.value(QLatin1String("name")));
    return key;
}

// Os interruptores de grupo de cada app, um por grupo, na ordem do mod (mod: AppItemChip, 90364, e
// StripShows): aceso quando o grupo aparece com o app em foco, apagado e riscado quando não. A capa
// com o título e os botões da mídia (52 e 53) têm interruptores à parte.
QVariantList OptionsCatalog::appGroupChips(const AppPlace &place) const
{
    QVariantList chips;
    int last = -1;
    QList<AppPlaceOption> sorted;
    for (const AppPlaceOption &option : kAppPlaceOptions)
        if (option.group != kMediaTitleGroup && option.group != kMediaButtonsGroup)
            sorted.append(option);
    sorted.append({"islandClock", kClockGroup});
    std::stable_sort(sorted.begin(), sorted.end(), [](const auto &a, const auto &b) { return a.group < b.group; });
    const int clockParts = place.number(QLatin1Char('c'), globalClockParts());
    for (const AppPlaceOption &option : std::as_const(sorted)) {
        if (option.group == last)
            continue;
        last = option.group;
        // Mod 101357: o relógio de todos é a hora ou algum dia à mostra; sem opção que o desligue.
        const bool global = option.group == kClockGroup
            ? m_store->value(QStringLiteral("islandClock")).toInt() != 0 || (clockParts & 14)
            : option.group == kUsageAppGroup ? !(globallyHiddenGroups([this](const char *key) {
                                                    return m_store->value(QLatin1String(key)).toInt();
                                                }) >> kUsageAppGroup & 1)
                                             : m_store->value(QLatin1String(option.key)).toInt() != 0;
        const QString key = option.group == kUsageAppGroup ? QStringLiteral("usageCpu") : QLatin1String(option.key);
        chips.append(QVariantMap{
            {QStringLiteral("group"), option.group},
            {QStringLiteral("name"), option.group == kUsageAppGroup ? tr("Uso do sistema") : nameOfKey(key)},
            {QStringLiteral("on"), !place.hides(option.group) && (place.own() || global)}});
    }
    return chips;
}

// A capa com o título (1) ou os botões (0) da mídia no app: o dele, ou o de todos (mod: MediaPartWanted).
static bool mediaPartOn(const SettingsStore *store, const AppPlace &place, int part)
{
    if (place.media() >= 0)
        return place.media() & (part ? kAppMediaTitle : kAppMediaButtons);
    return store->value(QLatin1String(part ? "mediaTitle" : "mediaButtons")).toInt() != 0;
}

// Os itens à mostra do app na ordem dele ou, sem ordem própria, na de todos (mod: StripShows e
// DecodePillOrder); as linhas separadoras não entram na tira.
QVariantList OptionsCatalog::appOrder(const AppPlace &place, const QVariantList &chips) const
{
    QSet<int> shown;
    QHash<int, QString> names;
    for (const QVariant &chip : chips) {
        const QVariantMap c = chip.toMap();
        names.insert(c.value(QStringLiteral("group")).toInt(), c.value(QStringLiteral("name")).toString());
        if (c.value(QStringLiteral("on")).toBool())
            shown.insert(c.value(QStringLiteral("group")).toInt());
    }
    names.insert(kMediaButtonsGroup, nameOfKey(QStringLiteral("mediaButtons")));
    names.insert(kMediaTitleGroup, nameOfKey(QStringLiteral("mediaTitle")));
    if (mediaPartOn(m_store, place, 0))
        shown.insert(kMediaButtonsGroup);
    if (mediaPartOn(m_store, place, 1))
        shown.insert(kMediaTitleGroup);
    QVariantList strip;
    const QString text = place.order().isEmpty() ? m_store->value(QStringLiteral("islandOrder")).toString()
                                                 : place.order();
    for (int entry : PillOrder::decode(text))
        if (shown.contains(entry) && names.contains(entry))
            strip.append(QVariantMap{{QStringLiteral("group"), entry}, {QStringLiteral("name"), names.value(entry)}});
    return strip;
}

QVariantList OptionsCatalog::appPlaces() const
{
    QVariantList list;
    const int global = globalClockParts();
    const bool spot = appPlacesKeepSpot();
    for (const AppPlace &place : loadedAppPlaces()) {
        const int clock = place.number(QLatin1Char('c'), global);
        const QVariantList chips = appGroupChips(place);
        const int gap = place.gap(), size = place.size();
        list.append(QVariantMap{
            {QStringLiteral("app"), place.appId},
            {QStringLiteral("place"), QPointF(place.x / 1000.0, place.y / 1000.0)},
            {QStringLiteral("chips"), chips},
            {QStringLiteral("seconds"), bool(clock & 1)},
            {QStringLiteral("weekday"), bool(clock & 2)},
            {QStringLiteral("date"), bool(clock & 4)},
            {QStringLiteral("year"), bool(clock & 8)},
            {QStringLiteral("center"), place.center() >= 0 ? place.center() != 0
                                                           : m_store->value(QStringLiteral("islandClockCenter")).toInt() != 0},
            {QStringLiteral("mediaButtons"), mediaPartOn(m_store, place, 0)},
            {QStringLiteral("mediaTitle"), mediaPartOn(m_store, place, 1)},
            {QStringLiteral("spot"), spot},
            {QStringLiteral("gap"), gap >= 0 ? gap : m_store->value(QStringLiteral("islandGap")).toInt()},
            {QStringLiteral("gapOwn"), gap >= 0},
            {QStringLiteral("gapUsual"), m_store->value(QStringLiteral("islandGap")).toInt()},
            {QStringLiteral("size"), size >= 0 ? size : m_store->value(QStringLiteral("islandSize")).toInt()},
            {QStringLiteral("sizeOwn"), size >= 0},
            {QStringLiteral("sizeUsual"), m_store->value(QStringLiteral("islandSize")).toInt()},
            {QStringLiteral("order"), appOrder(place, chips)},
            {QStringLiteral("ownOrder"), !place.order().isEmpty()}});
    }
    return list;
}

QStringList OptionsCatalog::recentApps() const
{
    const QList<AppPlace> places = loadedAppPlaces();
    QStringList apps;
    for (const QString &app : m_recentApps)
        if (findAppPlace(places, app) < 0)
            apps << app;
    return apps;
}

void OptionsCatalog::noteForegroundApp(const QString &appId)
{
    // A própria Ilha (as Configurações na frente) não entra.
    if (appId.isEmpty() || appId.compare(QLatin1String("ilha"), Qt::CaseInsensitive) == 0)
        return;
    if (m_recentApps.value(0) == appId)
        return;
    m_recentApps.removeAll(appId);
    m_recentApps.prepend(appId);
    while (m_recentApps.size() > 8)
        m_recentApps.removeLast();
    bump();
}

template <typename Edit> void OptionsCatalog::editAppPlaces(Edit edit)
{
    QList<AppPlace> places = loadedAppPlaces();
    edit(places);
    m_store->setValue(appPlacesKey(), encodeAppPlaces(places));
    bump();
}

void OptionsCatalog::addAppPlace(const QString &appId)
{
    editAppPlaces([&](QList<AppPlace> &places) {
        if (appId.isEmpty() || findAppPlace(places, appId) >= 0 || places.size() >= kMaxAppPlaces)
            return;
        AppPlace place;
        place.appId = appId;
        place.x = m_store->value(QStringLiteral("placeX")).toInt();
        place.y = m_store->value(QStringLiteral("placeY")).toInt();
        // Mod 90478: os grupos desligados para todos ficam escondidos no app.
        const quint64 hidden = globallyHiddenGroups(
            [this](const char *key) { return m_store->value(QLatin1String(key)).toInt(); });
        place.setHidden(hidden);
        places.append(place);
    });
}

void OptionsCatalog::removeAppPlace(int index)
{
    editAppPlaces([index](QList<AppPlace> &places) {
        if (index >= 0 && index < places.size())
            places.removeAt(index);
    });
}

// Uma lista de apps com chave, "1|app" desligado e "0|app" ligado, um por linha (mod:
// ReadAppSwitches e SaveAppSwitches, 56207 e 56225).
static QVariantList appSwitches(const SettingsStore *store, const QString &key)
{
    QVariantList list;
    for (const QString &line : store->value(key).toString().split(QLatin1Char('\n'))) {
        if (line.size() > 2 && line.at(1) == QLatin1Char('|'))
            list.append(QVariantMap{{QStringLiteral("app"), line.mid(2)},
                                    {QStringLiteral("on"), line.at(0) != QLatin1Char('1')}});
    }
    return list;
}

static void setAppSwitch(SettingsStore *store, const QString &key, int index, bool on)
{
    QString text;
    const QVariantList apps = appSwitches(store, key);
    for (int i = 0; i < apps.size(); ++i) {
        const QVariantMap app = apps.at(i).toMap();
        const bool appOn = i == index ? on : app.value(QStringLiteral("on")).toBool();
        text += (appOn ? QStringLiteral("0|") : QStringLiteral("1|")) + app.value(QStringLiteral("app")).toString()
            + QLatin1Char('\n');
    }
    store->setValue(key, text);
}

// Os apps que buscam letras (mod: SettingKind::LyricsApps, 87211).
QVariantList OptionsCatalog::lyricsApps() const
{
    return appSwitches(m_store, QStringLiteral("lyricsApps"));
}

void OptionsCatalog::setLyricsAppOn(int index, bool on)
{
    setAppSwitch(m_store, QStringLiteral("lyricsApps"), index, on);
}

void OptionsCatalog::setAppPlace(int index, int dot)
{
    editAppPlaces([index, dot](QList<AppPlace> &places) {
        if (index < 0 || index >= places.size() || dot < 0 || dot > 8)
            return;
        places[index].x = dot % 3 * 500;
        places[index].y = dot / 3 * 500;
    });
}

void OptionsCatalog::toggleAppGroup(int index, int group)
{
    const quint64 globallyHidden = globallyHiddenGroups(
        [this](const char *key) { return m_store->value(QLatin1String(key)).toInt(); });
    editAppPlaces([index, group, globallyHidden](QList<AppPlace> &places) {
        if (index < 0 || index >= places.size() || group < 0 || group >= 64)
            return;
        // Os ícones escolhidos pela primeira vez partem dos ligados para todos (mod: ToggleAppGroup, 81033).
        AppPlace &place = places[index];
        quint64 hidden = place.hidden();
        if (!place.own())
            hidden |= globallyHidden;
        place.setHidden(hidden ^ (quint64(1) << group));
    });
}

void OptionsCatalog::toggleAppClock(int index, int part)
{
    const int global = globalClockParts();
    editAppPlaces([index, part, global](QList<AppPlace> &places) {
        if (index < 0 || index >= places.size() || part < 0 || part > 3)
            return;
        // O relógio próprio parte do de todos (mod: 90382).
        const int clock = places[index].number(QLatin1Char('c'), global) ^ (1 << part);
        places[index].fields.insert(QLatin1Char('c'), QString::number(clock));
    });
}

void OptionsCatalog::toggleAppClockCenter(int index)
{
    const bool global = m_store->value(QStringLiteral("islandClockCenter")).toInt() != 0;
    editAppPlaces([index, global](QList<AppPlace> &places) {
        if (index < 0 || index >= places.size())
            return;
        // Mod 90379: o relógio no meio ou não, a partir do de todos.
        const int center = places[index].center();
        places[index].fields.insert(QLatin1Char('e'), (center >= 0 ? center != 0 : global) ? QStringLiteral("0")
                                                                                          : QStringLiteral("1"));
    });
}

void OptionsCatalog::toggleAppMedia(int index, int part)
{
    const int global = (m_store->value(QStringLiteral("mediaButtons")).toInt() != 0 ? kAppMediaButtons : 0)
        | (m_store->value(QStringLiteral("mediaTitle")).toInt() != 0 ? kAppMediaTitle : 0);
    editAppPlaces([index, part, global](QList<AppPlace> &places) {
        if (index < 0 || index >= places.size() || part < 0 || part > 1)
            return;
        // Mod 90386-90395: a escolha própria parte da de todos.
        const int media = places[index].media() >= 0 ? places[index].media() : global;
        places[index].fields.insert(QLatin1Char('m'), QString::number(media ^ (part ? kAppMediaTitle : kAppMediaButtons)));
    });
}

// A distância das bordas e o tamanho só no estilo que guarda o lugar do app (mod: AppPlaceKeepsSpot).
static void setAppField(QList<AppPlace> &places, int index, QChar letter, int value, int low, int high)
{
    if (index < 0 || index >= places.size())
        return;
    if (value < 0)
        places[index].fields.remove(letter);
    else
        places[index].fields.insert(letter, QString::number(qBound(low, value, high)));
}

void OptionsCatalog::setAppGap(int index, int pixels)
{
    if (appPlacesKeepSpot())
        editAppPlaces([&](QList<AppPlace> &places) { setAppField(places, index, QLatin1Char('g'), pixels, 0, 48); });
}

void OptionsCatalog::setAppSize(int index, int percent)
{
    if (appPlacesKeepSpot())
        editAppPlaces([&](QList<AppPlace> &places) { setAppField(places, index, QLatin1Char('s'), percent, 70, 150); });
}

void OptionsCatalog::moveAppItem(int index, int group, int step)
{
    const QVariantList all = appPlaces();
    const QVariantList shown = index >= 0 && index < all.size()
        ? all.at(index).toMap().value(QStringLiteral("order")).toList() : QVariantList();
    const QString global = m_store->value(QStringLiteral("islandOrder")).toString();
    editAppPlaces([&](QList<AppPlace> &places) {
        if (index < 0 || index >= places.size() || (step != -1 && step != 1))
            return;
        // O vizinho à mostra no sentido pedido: o item troca de lugar com ele (mod: a tira de cada app).
        int at = -1;
        for (int i = 0; i < shown.size(); ++i)
            if (shown.at(i).toMap().value(QStringLiteral("group")).toInt() == group)
                at = i;
        if (at < 0 || at + step < 0 || at + step >= shown.size())
            return;
        const int other = shown.at(at + step).toMap().value(QStringLiteral("group")).toInt();
        QList<int> order = PillOrder::decode(places[index].order().isEmpty() ? global : places[index].order());
        order.swapItemsAt(order.indexOf(group), order.indexOf(other));
        places[index].fields.insert(QLatin1Char('o'), PillOrder::encode(order));
    });
}

void OptionsCatalog::resetAppOrder(int index)
{
    editAppPlaces([index](QList<AppPlace> &places) {
        if (index >= 0 && index < places.size())
            places[index].fields.remove(QLatin1Char('o'));
    });
}

QString OptionsCatalog::notesLanguage() const
{
    return Languages::code(value(QStringLiteral("choice:NotesLanguage")).toInt() + 1);
}

QVariantHash OptionsCatalog::setupItems(int set) const
{
    QVariantHash values;
    for (int i = 0; i < int(std::size(kSetupItems)); ++i) {
        const QJsonObject item = m_byPref.value(QLatin1String(kSetupItems[i]));
        const QString key = item.value(QLatin1String("key")).toString();
        if (set < kKeepItems) {
            const auto [where, on] = writeFor(item, i < kSetupItemSets[set], {});
            values.insert(where, on);
        } else if (m_setupFrom.contains(key)) {
            values.insert(key, m_setupFrom.value(key)); // como o assistente os achou
        }
    }
    return values;
}

QString OptionsCatalog::setupText(int step) const
{
    auto tabTitle = [this](const QString &id) {
        for (const QJsonValue &tab : m_root.value(QLatin1String("tabs")).toArray())
            if (tab.toObject().value(QLatin1String("id")).toString() == id)
                return text(tab.toObject().value(QLatin1String("title")));
        return id;
    };
    auto more = [&](const QStringList &tabs) {
        QStringList names;
        for (const QString &tab : tabs)
            names << tabTitle(tab);
        return tr("Mais opções em: %1").arg(names.join(QStringLiteral(", ")));
    };
    QStringList lines;
    switch (step) {
    case 0:
        lines << tr("Boas-vindas à Ilha")
              << tr("A ilha é a pílula no topo da tela: o relógio, a central de controle, suas notificações e o que está tocando")
              << tr("Um clique num item abre ele; quando você não a usa, a pílula pode encolher numa linha fina")
              << tr("Um clique com o botão direito na ilha mostra uma engrenagem: ela abre estas configurações")
              << tr("Este assistente define as escolhas principais em poucos passos, e cada uma muda a ilha na hora; todo o resto fica nas abas à esquerda");
        break;
    case 1:
        lines << text(option(QStringLiteral("choice:SetupStyle")).value(QLatin1String("name")))
              << tr("Ilha: uma pílula flutuando no topo, as janelas passam por baixo dela")
              << tr("Fixa: presa na borda de cima, guardando o espaço dela (as janelas ficam abaixo)")
              << tr("Barra: ao longo de toda a borda de cima, como a barra de menus do macOS")
              << more({QStringLiteral("Style"), QStringLiteral("Place")});
        break;
    case 2:
        lines << text(option(QStringLiteral("choice:SetupItems")).value(QLatin1String("name")))
              << tr("Essencial: o relógio, a bateria, a central de controle, o volume, o sino das notificações e o que está tocando")
              << tr("Dia a dia: também o tempo até o próximo evento, os apps com notificações e a capa da música (o clima, o timer e as pastas ficam ligados para quando chegarem)")
              << tr("Tudo: quase todos os itens, dos controles do brilho e do microfone aos que ainda não estão disponíveis")
              << tr("Manter como está: os itens que a pílula tinha antes")
              << more({QStringLiteral("System"), QStringLiteral("Desktop"), QStringLiteral("Tools")});
        break;
    case 3:
        lines << tr("Esconder e notificações")
              << tr("A pílula pode ficar, ou virar uma linha fina enquanto o mouse está longe ou enquanto uma janela está maximizada; o mouse na linha a traz de volta")
              << tr("Os avisos mostram cada notificação nova saindo da pílula")
              << tr("Meta+N e Meta+A podem abrir as notificações e a central de controle da ilha")
              << more({QStringLiteral("Hide"), QStringLiteral("Notifications"), QStringLiteral("Banners")});
        break;
    case 4:
        lines << tabTitle(QStringLiteral("Look"))
              << tr("Cores: como o Plasma (claro ou escuro junto com ele), sempre claro ou sempre escuro, ou as cores do app da frente")
              << more({QStringLiteral("Look"), QStringLiteral("Icons")});
        break;
    default: {
        // O que foi escolhido (mod: 86356-86401).
        auto chosen = [&](const QString &name, const QString &value) {
            lines << QStringLiteral("%1: %2").arg(name, value);
        };
        auto named = [&](const QString &id) { return text(option(id).value(QLatin1String("name"))); };
        auto choice = [&](const QString &id, int value) { return choiceText(option(id), value, m_language); };
        auto pref = [&](const char *name) {
            chosen(text(m_byPref.value(QLatin1String(name)).value(QLatin1String("name"))),
                   prefValue(QLatin1String(name), {}) > 0 ? tr("ligado") : tr("desligado"));
        };
        const QJsonArray setupThemes = option(QStringLiteral("choice:SetupTheme"))
                                           .value(QLatin1String("choice")).toObject().value(QLatin1String("options")).toArray();
        lines << tr("Tudo pronto");
        chosen(named(QStringLiteral("choice:SetupStyle")),
               choice(QStringLiteral("choice:SetupStyle"), value(QStringLiteral("choice:SetupStyle")).toInt()));
        chosen(named(QStringLiteral("choice:SetupItems")),
               choice(QStringLiteral("choice:SetupItems"), value(QStringLiteral("choice:SetupItems")).toInt()));
        const int hide = value(QStringLiteral("choice:SetupHide")).toInt();
        chosen(tabTitle(QStringLiteral("Hide")),
               hide >= 0 ? choice(QStringLiteral("choice:SetupHide"), hide)
                         : choice(QStringLiteral("choice:HideWhen"), prefValue(QStringLiteral("HideWhen"), {})));
        pref("Banner");
        pref("ShortcutNotifications");
        pref("ShortcutControl");
        // Com o nome que o passo deu à escolha ("Escuro"); fora dele, o da aba Aparência.
        const int theme = prefValue(QStringLiteral("Theme"), {});
        const bool themeInSetup = std::any_of(setupThemes.cbegin(), setupThemes.cend(), [theme](const QJsonValue &c) {
            return c.toObject().value(QLatin1String("value")).toInt() == theme;
        });
        chosen(named(QStringLiteral("choice:SetupTheme")),
               choice(themeInSetup ? QStringLiteral("choice:SetupTheme") : QStringLiteral("theme:0"), theme));
        pref("WindowColor");
        lines << tr("Concluir mantém tudo isso; Cancelar volta o que havia antes");
    }
    }
    return lines.join(QLatin1Char('\n'));
}

QVariantList OptionsCatalog::setupRows(int step) const
{
    step = qBound(0, step, kSetupSteps - 1);
    QVariantMap words = row(option(QStringLiteral("setup:0")));
    const QStringList lines = setupText(step).split(QLatin1Char('\n'));
    words.insert(QStringLiteral("name"), lines.first());
    words.insert(QStringLiteral("description"), lines.mid(1).join(QLatin1Char('\n')));
    QVariantList list{words};
    for (const QString &id : kSetupShown.at(step)) {
        QVariantMap shown = row(option(id));
        // A linha só com uma janela maximizada é do estilo Ilha sem entalhes (mod: 43369-43373).
        if (id == QLatin1String("choice:SetupHide")
            && (prefValue(QStringLiteral("Bar"), {}) != 0 || prefValue(QStringLiteral("PillNotches"), {}) != 0)) {
            QVariantList options = shown.value(QStringLiteral("options")).toList();
            options.removeIf([](const QVariant &o) { return o.toMap().value(QStringLiteral("value")).toInt() == 2; });
            shown.insert(QStringLiteral("options"), options);
        }
        list.append(shown);
    }
    return list;
}

void OptionsCatalog::startSetup()
{
    m_setupFrom.clear();
    for (const OptionSpec &spec : storageOptions())
        m_setupFrom.insert(spec.key, m_store->value(spec.key));
}

void OptionsCatalog::finishSetup(bool cancel)
{
    if (cancel) {
        QVariantHash back;
        for (auto it = m_setupFrom.cbegin(); it != m_setupFrom.cend(); ++it)
            if (m_store->value(it.key()) != it.value())
                back.insert(it.key(), it.value());
        m_store->setValues(back);
    }
    m_setupFrom.clear();
    m_store->setStoredText(kSetupDone, QStringLiteral("1"));
    bump();
}

bool OptionsCatalog::setupPending() const
{
    return m_store->storedText(kSetupDone).isEmpty();
}

bool OptionsCatalog::takeWhatsNewNotice()
{
    const QString version = QStringLiteral(ILHA_VERSION);
    // Primeira partida (nada avisado ainda): só guarda a versão, sem avisar. O assistente não
    // conta mais: ele pode ficar pendente para sempre.
    const bool first = m_store->storedText(kWhatsNewTold).isEmpty();
    if (!first && (m_store->value(QStringLiteral("islandWhatsNewNotice")).toInt() == 0
                   || m_store->storedText(kWhatsNewTold) == version))
        return false;
    m_store->setStoredText(kWhatsNewTold, version);
    return !first;
}

// Os apps que trazem o visualizador (mod: SettingKind::LyricsApps com a lista 1, 87211): a mesma
// lista das letras, na chave vizApps.
QVariantList OptionsCatalog::vizApps() const
{
    return appSwitches(m_store, QStringLiteral("vizApps"));
}

void OptionsCatalog::setVizAppOn(int index, bool on)
{
    setAppSwitch(m_store, QStringLiteral("vizApps"), index, on);
}

QString OptionsCatalog::visualizerColor() const
{
    const int rgb = m_store->value(QStringLiteral("islandVisualizerOwnColor")).toInt() & 0xFFFFFF;
    return QStringLiteral("#%1").arg(rgb, 6, 16, QLatin1Char('0'));
}

// Escolhida, a cor própria do visualizador passa a valer (mod: 90923-90926).
void OptionsCatalog::setVisualizerColor(const QString &color)
{
    bool ok = false;
    const int rgb = int(color.mid(1).toUInt(&ok, 16) & 0xFFFFFF); // "#rrggbb" ou "#aarrggbb"
    if (!color.startsWith(QLatin1Char('#')) || !ok)
        return;
    m_store->setValues({{QStringLiteral("islandVisualizerOwnColor"), rgb}, {QStringLiteral("islandVisualizerColor"), 3}});
}

namespace {
const char *const kFillOwnKeys[] = {"islandFillOwnColor", "islandFillCopyOwnColor", "islandFillChargeOwnColor"};
const char *const kFillChoiceKeys[] = {"islandFillColor", "islandFillCopyColor", "islandFillChargeColor"};
}

int OptionsCatalog::fillKind(const QString &id)
{
    return id == QLatin1String("choice:FillColor") ? 0 : id == QLatin1String("choice:FillCopyColor") ? 1 : id == QLatin1String("choice:FillChargeColor") ? 2 : -1;
}

QString OptionsCatalog::fillColor(int kind) const
{
    const int rgb = m_store->value(QLatin1String(kFillOwnKeys[qBound(0, kind, 2)])).toInt() & 0xFFFFFF;
    return QStringLiteral("#%1").arg(rgb, 6, 16, QLatin1Char('0'));
}

// Escolhida, a cor própria do tipo passa a valer (mod: 90927-90936).
void OptionsCatalog::setFillColor(int kind, const QString &color)
{
    bool ok = false;
    const int rgb = int(color.mid(1).toUInt(&ok, 16) & 0xFFFFFF);
    if (!color.startsWith(QLatin1Char('#')) || !ok || kind < 0 || kind > 2)
        return;
    m_store->setValues({{QLatin1String(kFillOwnKeys[kind]), rgb}, {QLatin1String(kFillChoiceKeys[kind]), 3}});
}

QString OptionsCatalog::lyricsColor() const
{
    const int rgb = m_store->value(QStringLiteral("islandLyricsOwnColor")).toInt() & 0xFFFFFF;
    return QStringLiteral("#%1").arg(rgb, 6, 16, QLatin1Char('0'));
}

// Escolhida, a cor própria da letra passa a valer (mod: 90118 e o seletor, 76586).
void OptionsCatalog::setLyricsColor(const QString &color)
{
    bool ok = false;
    const int rgb = int(color.mid(1).toUInt(&ok, 16) & 0xFFFFFF);
    if (!color.startsWith(QLatin1Char('#')) || !ok)
        return;
    m_store->setValues({{QStringLiteral("islandLyricsOwnColor"), rgb}, {QStringLiteral("islandLyricsColor"), 2}});
}

QString OptionsCatalog::customColor(int which) const
{
    if (which < 0 || which >= int(std::size(kCustomColorKeys)))
        return {};
    const int rgb = m_store->value(QLatin1String(kCustomColorKeys[which])).toInt() & 0xFFFFFF;
    return QStringLiteral("#%1").arg(rgb, 6, 16, QLatin1Char('0'));
}

void OptionsCatalog::setCustomColor(int which, const QString &color)
{
    bool ok = false;
    const int rgb = int(color.mid(1).toUInt(&ok, 16) & 0xFFFFFF); // "#rrggbb" ou "#aarrggbb"
    if (which < 0 || which >= int(std::size(kCustomColorKeys)) || !color.startsWith(QLatin1Char('#')) || !ok)
        return;
    m_store->setValues({{QLatin1String(kCustomColorKeys[which]), rgb},
                        {QStringLiteral("islandTheme"), kThemeCustom}});
}

QVariantList OptionsCatalog::whatsNew() const
{
    QFile file(QStringLiteral(":/ilha/novidades.json"));
    if (!file.open(QIODevice::ReadOnly))
        return {};
    const QString language = notesLanguage();
    const QVariantMap card = row(option(QStringLiteral("whatsNew:0")));
    QVariantList cards;
    const QJsonArray versions = QJsonDocument::fromJson(file.readAll()).object().value(QLatin1String("versions")).toArray();
    for (int i = 0; i < versions.size(); ++i) {
        const QJsonObject version = versions.at(i).toObject();
        const QJsonObject notes = version.value(QLatin1String("notes")).toObject();
        QStringList lines;
        for (const QJsonValue &line : notes.value(notes.contains(language) ? language : QStringLiteral("en")).toArray())
            lines << QStringLiteral("• ") + line.toString();
        QVariantMap shown = card;
        shown.insert(QStringLiteral("id"), QStringLiteral("whatsNew:%1").arg(i));
        shown.insert(QStringLiteral("name"), QStringLiteral("Ilha ") + version.value(QLatin1String("version")).toString());
        shown.insert(QStringLiteral("description"), lines.join(QLatin1Char('\n')));
        cards.append(shown);
    }
    return cards;
}
