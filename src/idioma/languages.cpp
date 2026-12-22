#include "languages.h"

#include <QCoreApplication>
#include <QDir>
#include <QLibraryInfo>
#include <QStandardPaths>
#include <QTranslator>

#include <algorithm>

static void initResource()
{
    Q_INIT_RESOURCE(idiomas); // biblioteca estática: o recurso não se registra sozinho
}

namespace {

struct Entry {
    const char *code;
    QLocale::Language language;
    QLocale::Territory territory;
};
// Os oito do mod, na ordem da escolha (1 a 8), com o formato de datas de cada um.
constexpr Entry kLanguages[] = {
    {"en", QLocale::English, QLocale::UnitedStates}, {"pt", QLocale::Portuguese, QLocale::Brazil},
    {"zh", QLocale::Chinese, QLocale::China},        {"de", QLocale::German, QLocale::Germany},
    {"es", QLocale::Spanish, QLocale::Spain},        {"ru", QLocale::Russian, QLocale::Russia},
    {"ja", QLocale::Japanese, QLocale::Japan},       {"vi", QLocale::Vietnamese, QLocale::Vietnam},
};

const QString kFolder = QStringLiteral(":/ilha/idiomas");

// No Plasma, o texto dos botões padrão dos diálogos ("OK", "Cancelar") vem do KDE
// (KStandardGuiItem), traduzido no idioma do sistema. Este põe o catálogo do KDE no idioma
// da ilha; sem ele (no inglês, que é o original do KDE), o texto original.
// shortcut: só o catálogo kwidgetsaddons6_qt, o dos botões; outro texto do KDE que aparecer na ilha precisa do seu.
class KdeButtons : public QTranslator {
public:
    explicit KdeButtons(const QLocale &locale)
    {
        for (QString tag : locale.uiLanguages()) {
            const QString file = QStandardPaths::locate(
                QStandardPaths::GenericDataLocation,
                QStringLiteral("locale/%1/LC_MESSAGES/kwidgetsaddons6_qt.qm").arg(tag.replace(u'-', u'_')));
            if (!file.isEmpty() && load(file))
                return;
        }
    }
    bool isEmpty() const override { return false; }
    QString translate(const char *context, const char *source, const char *disambiguation, int n) const override
    {
        const QString text = QTranslator::translate(context, source, disambiguation, n);
        return text.isEmpty() && qstrcmp(context, "KStandardGuiItem") == 0 ? QString::fromUtf8(source) : text;
    }
};

QString fileFor(const QString &code)
{
    return kFolder + QStringLiteral("/ilha_") + code + QStringLiteral(".qm");
}

} // namespace

QString Languages::code(int choice)
{
    return choice >= 1 && choice <= int(std::size(kLanguages)) ? QString::fromLatin1(kLanguages[choice - 1].code)
                                                                 : QString();
}

QStringList Languages::available()
{
    initResource();
    QStringList codes{QStringLiteral("pt")};
    for (const QString &file : QDir(kFolder).entryList({QStringLiteral("ilha_*.qm")}, QDir::Files, QDir::Name))
        codes << file.mid(5, file.size() - 8);
    return codes;
}

QString Languages::resolve(int choice, const QStringList &systemLanguages)
{
    const QStringList codes = available();
    if (codes.contains(code(choice)))
        return code(choice);
    for (const QString &tag : systemLanguages) {
        const QLocale locale(tag);
        // Chinês, só o simplificado, como no mod.
        if (locale.language() == QLocale::Chinese && locale.script() != QLocale::SimplifiedHanScript)
            continue;
        const QString wanted = QLocale::languageToCode(locale.language(), QLocale::ISO639Part1);
        if (codes.contains(wanted))
            return wanted;
    }
    return QStringLiteral("en");
}

QLocale Languages::dateLocale(int choice, const QLocale &system)
{
    if (!available().contains(code(choice)))
        return system;
    const Entry &entry = kLanguages[choice - 1];
    return QLocale(entry.language, entry.territory);
}

bool Languages::install(const QString &code)
{
    static QTranslator *current = nullptr;
    // Os textos do próprio Qt no idioma da ilha: os botões ("Cancel") no qtbase, o seletor de
    // cor ("Color") no qtdeclarative, que o catálogo "qt" não inclui; no Plasma, os do KDE.
    static QTranslator *qt[3] = {};
    if (code != QLatin1String("pt") && !available().contains(code))
        return false;
    for (QTranslator **translator : {&current, &qt[0], &qt[1], &qt[2]}) {
        if (*translator) {
            QCoreApplication::removeTranslator(*translator);
            delete *translator;
            *translator = nullptr;
        }
    }
    const auto entry = std::find_if(std::begin(kLanguages), std::end(kLanguages),
                                    [&](const Entry &e) { return code == QLatin1String(e.code); });
    const char *catalogs[2] = {"qtbase", "qtdeclarative"};
    for (int i = 0; i < 2 && entry != std::end(kLanguages); ++i) {
        qt[i] = new QTranslator;
        // Sem o pacote de traduções do Qt, esses textos ficam em inglês.
        if (!qt[i]->load(QLocale(entry->language, entry->territory), QLatin1String(catalogs[i]), QStringLiteral("_"),
                         QLibraryInfo::path(QLibraryInfo::TranslationsPath))
            || !QCoreApplication::installTranslator(qt[i])) {
            delete qt[i];
            qt[i] = nullptr;
        }
    }
    if (entry != std::end(kLanguages)) {
        qt[2] = new KdeButtons(QLocale(entry->language, entry->territory));
        QCoreApplication::installTranslator(qt[2]);
    }
    if (code == QLatin1String("pt"))
        return true;
    current = new QTranslator;
    if (!current->load(fileFor(code)) || !QCoreApplication::installTranslator(current)) {
        delete current;
        current = nullptr;
        return false;
    }
    return true;
}
