#include "profiles.h"

#include "settings_store.h"

#include <QFile>
#include <algorithm>

namespace {

const QString kProfiles = QStringLiteral("profiles");
const QString kActive = QStringLiteral("profileActive");
const QString kNextId = QStringLiteral("profileNextId");
const QString kRules = QStringLiteral("autoProfiles");
const QString kStyle = QStringLiteral("islandBar");
constexpr int kMaxRules = 40;
constexpr int kWaitMs = 700;          // mod: kAutoProfileWaitMs
constexpr int kResetArmedMs = 4000;   // mod: o segundo clique de Redefinir
constexpr qint64 kMaxBackupBytes = 16 << 20;

QString valueName(int id) { return QStringLiteral("profile%1").arg(id); }

// Mod: EscapeProfileText e UnescapeProfileText (98476).
QString escape(const QString &text)
{
    QString escaped;
    for (QChar c : text)
        escaped += c == u'\\' ? QStringLiteral("\\\\") : c == u'\n' ? QStringLiteral("\\n")
                 : c == u'\t' ? QStringLiteral("\\t") : QString(c);
    return escaped;
}

QString unescape(QStringView text)
{
    QString plain;
    for (qsizetype i = 0; i < text.size(); ++i) {
        if (text[i] == u'\\' && i + 1 < text.size()) {
            ++i;
            plain += text[i] == u'n' ? QChar(u'\n') : text[i] == u't' ? QChar(u'\t') : text[i];
        } else {
            plain += text[i];
        }
    }
    return plain;
}

bool same(const QString &a, const QString &b) { return a.compare(b, Qt::CaseInsensitive) == 0; }

} // namespace

Profiles::Profiles(SettingsStore *store, const QStringList &profileKeys, const QStringList &resetKeys,
                   QObject *parent)
    : QObject(parent)
    , m_store(store)
    , m_profileKeys(profileKeys)
    , m_resetKeys(resetKeys)
{
    read();
    readRules();
    m_foregroundWait.setSingleShot(true);
    m_foregroundWait.setInterval(kWaitMs);
    connect(&m_foregroundWait, &QTimer::timeout, this, &Profiles::checkForeground);
    m_resetArmed.setSingleShot(true);
    m_resetArmed.setInterval(kResetArmedMs);
    connect(&m_resetArmed, &QTimer::timeout, this, &Profiles::resetArmedChanged);
    connect(store, &SettingsStore::valueChanged, this, [this](const QString &key) {
        if (key == kProfiles || key == kActive) {
            read();
            emit changed();
        } else if (key == kRules) {
            readRules();
            emit changed();
        } else {
            follow(key);
        }
    });
}

QVariantList Profiles::list() const
{
    QVariantList list;
    for (const Profile &p : m_list)
        list.append(QVariantMap{{QStringLiteral("id"), p.id}, {QStringLiteral("name"), p.name}});
    return list;
}

QStringList Profiles::names() const
{
    QStringList names;
    for (const Profile &p : m_list)
        names << p.name;
    return names;
}

int Profiles::indexOf(int id) const
{
    for (qsizetype i = 0; i < m_list.size(); ++i)
        if (m_list[i].id == id)
            return int(i);
    return -1;
}

// "profiles": um id e um nome por linha, separados por tabulação (mod: LoadProfiles).
void Profiles::read()
{
    m_list.clear();
    const QStringList lines = m_store->value(kProfiles).toString().split(u'\n', Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        const qsizetype tab = line.indexOf(u'\t');
        const int id = line.left(tab).toInt();
        if (tab > 0 && tab + 1 < line.size() && id > 0 && indexOf(id) < 0 && m_list.size() < kMaxProfiles)
            m_list.append({id, line.mid(tab + 1)});
    }
    m_active = m_store->value(kActive).toInt();
    if (indexOf(m_active) < 0)
        m_active = -1;
}

void Profiles::save()
{
    QString text;
    for (const Profile &p : m_list)
        text += QString::number(p.id) + u'\t' + p.name + u'\n';
    m_store->setValues({{kProfiles, text}, {kActive, m_active}});
    emit changed();
}

void Profiles::setActive(int id)
{
    m_active = id;
    save();
}

// Uma linha por valor: "i" (número) ou "s" (texto), o nome, "=" e o valor (mod: CaptureProfile).
QString Profiles::capture() const
{
    QString data;
    for (const QString &key : m_profileKeys) {
        const QVariant v = m_store->value(key);
        data += v.typeId() == QMetaType::QString ? u's' + key + u'=' + escape(v.toString()) + u'\n'
                                                 : u'i' + key + u'=' + QString::number(v.toInt()) + u'\n';
    }
    return data;
}

// Mod: ParseProfileLines (98758); as outras linhas ficam de fora.
Profiles::Values Profiles::parse(const QString &text)
{
    Values values;
    for (QStringView line : QStringView(text).split(u'\n')) {
        const qsizetype equals = line.indexOf(u'=');
        if (line.size() < 2 || equals < 1)
            continue;
        const QString name = line.mid(1, equals - 1).toString();
        const QStringView value = line.mid(equals + 1);
        if (line[0] == u'i')
            values.insert(name, value.toInt());
        else if (line[0] == u's')
            values.insert(name, unescape(value));
    }
    return values;
}

bool Profiles::load(const Values &values)
{
    Values wanted;
    for (const QString &key : m_profileKeys)
        if (values.contains(key))
            wanted.insert(key, values.value(key));
    if (wanted.isEmpty())
        return false;
    m_applying = true;
    m_store->setValues(wanted);
    m_applying = false;
    return true;
}

void Profiles::follow(const QString &key)
{
    if (m_applying || !m_profileKeys.contains(key))
        return;
    // Um estilo escolhido com perfil próprio: o perfil dele primeiro, depois o estilo; o
    // perfil em uso fica com o estilo que tinha (mod: Part::StyleSegment, 90176).
    if (key == kStyle) {
        const int style = m_store->value(kStyle).toInt();
        const int wanted = ruleFor(u's', QString::number(style));
        if (wanted >= 0 && wanted != m_active) {
            m_autoApp.clear();
            load(parse(m_store->storedText(valueName(wanted))));
            setActive(wanted);
            m_store->setValue(kStyle, style); // segue no perfil dele
            return;
        }
    }
    // shortcut: gravado a cada mudança; o mod junta as de um controle arrastado (SaveProfileSoon).
    // Trocar por uma espera curta se o arquivo pesar ao arrastar.
    if (m_active >= 0)
        m_store->setStoredText(valueName(m_active), capture());
}

int Profiles::add()
{
    if (!canAdd())
        return -1;
    // Nunca um id já usado (mod: profileNextId).
    int id = std::max(1, m_store->value(kNextId).toInt());
    for (const Profile &p : m_list)
        id = std::max(id, p.id + 1);
    m_store->setValue(kNextId, id + 1);
    m_store->setStoredText(valueName(id), capture());
    QString name;
    for (int number = 1; name.isEmpty(); ++number) {
        const QString candidate = tr("Perfil %1").arg(number);
        if (std::none_of(m_list.begin(), m_list.end(), [&](const Profile &p) { return p.name == candidate; }))
            name = candidate;
    }
    m_list.append({id, name});
    setActive(id);
    return id;
}

bool Profiles::apply(int id)
{
    if (indexOf(id) < 0 || !load(parse(m_store->storedText(valueName(id)))))
        return false;
    m_autoApp.clear();
    m_autoBeforeSettings.clear();
    setActive(id);
    return true;
}

QList<int> Profiles::ids() const
{
    QList<int> list;
    for (const Profile &profile : m_list)
        list << profile.id;
    return list;
}

QVariantHash Profiles::values(int id) const
{
    return indexOf(id) < 0 ? Values() : parse(m_store->storedText(valueName(id)));
}

void Profiles::setValue(int id, const QString &key, const QVariant &value)
{
    if (indexOf(id) < 0 || !m_profileKeys.contains(key))
        return;
    Values values = parse(m_store->storedText(valueName(id)));
    values.insert(key, value);
    QString data;
    for (const QString &name : m_profileKeys) {
        if (!values.contains(name))
            continue;
        const QVariant v = values.value(name);
        data += v.typeId() == QMetaType::QString ? u's' + name + u'=' + escape(v.toString()) + u'\n'
                                                 : u'i' + name + u'=' + QString::number(v.toInt()) + u'\n';
    }
    m_store->setStoredText(valueName(id), data);
    emit changed(); // as outras telas com o mesmo perfil o mostram
}

void Profiles::update(int id)
{
    if (indexOf(id) < 0)
        return;
    m_store->setStoredText(valueName(id), capture());
    setActive(id);
}

void Profiles::rename(int id, const QString &name)
{
    QString clean;
    for (QChar c : name)
        clean += c.unicode() < 0x20 ? QChar(u' ') : c;
    clean = clean.trimmed().left(kMaxName);
    const int index = indexOf(id);
    if (clean.isEmpty() || index < 0 || m_list[index].name == clean)
        return;
    m_list[index].name = clean;
    save();
}

void Profiles::remove(int id)
{
    const int index = indexOf(id);
    if (index < 0)
        return;
    m_list.removeAt(index);
    m_store->setStoredText(valueName(id), QString());
    if (m_active == id)
        m_active = -1;
    save();
    writeRules(); // as regras dele saem junto
}

// "autoProfiles": o id, o tipo e o valor, separados por tabulação, um por linha (mod: 42306).
void Profiles::readRules()
{
    m_rules.clear();
    for (const QString &line : m_store->value(kRules).toString().split(u'\n', Qt::SkipEmptyParts)) {
        const QStringList parts = line.split(u'\t');
        if (parts.size() == 3 && parts[1].size() == 1 && !parts[2].isEmpty() && m_rules.size() < kMaxRules)
            m_rules.append({parts[0].toInt(), parts[1][0], parts[2]});
    }
}

void Profiles::writeRules()
{
    m_rules.removeIf([this](const Rule &rule) { return indexOf(rule.id) < 0; });
    QString text;
    for (const Rule &rule : m_rules)
        text += QString::number(rule.id) + u'\t' + rule.kind + u'\t' + rule.value + u'\n';
    m_store->setValue(kRules, text);
    emit changed();
}

bool Profiles::has(int id, QChar kind, const QString &value) const
{
    return std::any_of(m_rules.begin(), m_rules.end(), [&](const Rule &rule) {
        return rule.id == id && rule.kind == kind && same(rule.value, value);
    });
}

int Profiles::ruleFor(QChar kind, const QString &value) const
{
    for (const Rule &rule : m_rules)
        if (rule.kind == kind && same(rule.value, value) && indexOf(rule.id) >= 0)
            return rule.id;
    return -1;
}

QVariantMap Profiles::rules(int id) const
{
    QVariantList styles;
    QStringList apps;
    for (const Rule &rule : m_rules) {
        if (rule.id == id && rule.kind == u's')
            styles.append(rule.value.toInt());
        else if (rule.id == id && rule.kind == u'a')
            apps << rule.value;
    }
    return {{QStringLiteral("styles"), styles}, {QStringLiteral("apps"), apps},
            {QStringLiteral("stays"), has(id, u'k', QStringLiteral("1"))}};
}

// Mod: SetAutoProfileRule (42372). Um app ou estilo dado a este perfil sai do outro.
void Profiles::setStyleRule(int id, int style, bool on)
{
    if (indexOf(id) < 0)
        return;
    const QString value = QString::number(style);
    m_rules.removeIf([&](const Rule &rule) { return rule.kind == u's' && same(rule.value, value); });
    if (on && m_rules.size() < kMaxRules)
        m_rules.append({id, u's', value});
    writeRules();
}

void Profiles::setAppRule(int id, const QString &appId, bool on)
{
    if (indexOf(id) < 0 || appId.isEmpty())
        return;
    m_rules.removeIf([&](const Rule &rule) { return rule.kind == u'a' && same(rule.value, appId); });
    if (on && m_rules.size() < kMaxRules)
        m_rules.append({id, u'a', appId});
    writeRules();
    // O app já na frente vale já: as janelas da Ilha não mudam o app em primeiro plano, então
    // voltar a ele não seria uma troca (no mod, as Configurações são um app e a volta conta).
    if (on && same(appId, m_foreground))
        m_foregroundWait.start();
}

void Profiles::setStays(int id, bool stays)
{
    if (indexOf(id) < 0)
        return;
    m_rules.removeIf([&](const Rule &rule) { return rule.kind == u'k' && rule.id == id; });
    if (stays && m_rules.size() < kMaxRules)
        m_rules.append({id, u'k', QStringLiteral("1")});
    writeRules();
}

void Profiles::noteForegroundApp(const QString &appId)
{
    // (O estado das janelas muda a toda hora; só a troca de app recomeça a espera.)
    if (appId == m_foreground)
        return;
    m_foreground = appId;
    m_foregroundWait.start();
    if (!appId.isEmpty() && appId != m_lastApp) {
        m_lastApp = appId;
        emit changed();
    }
}

// O app em primeiro plano com perfil próprio: aplicado, guardando o de antes (ou as
// configurações, se nenhum estava em uso) para quando outro app vier, a não ser que ele
// fique (mod: CheckAutoProfile, 101092).
void Profiles::checkForeground()
{
    const QString app = m_foreground;
    if (m_list.isEmpty() || app.isEmpty() || same(app, m_autoApp))
        return;
    if (const int wanted = ruleFor(u'a', app); wanted >= 0) {
        if (m_autoApp.isEmpty()) {
            m_autoBefore = m_active;
            m_autoBeforeSettings = m_active < 0 ? capture() : QString();
        }
        m_autoApp = app;
        if (wanted != m_active && load(parse(m_store->storedText(valueName(wanted)))))
            setActive(wanted);
        return;
    }
    if (m_autoApp.isEmpty())
        return;
    const bool stays = has(m_active, u'k', QStringLiteral("1"));
    const QString settings = std::exchange(m_autoBeforeSettings, QString());
    m_autoApp.clear();
    if (stays)
        return;
    if (indexOf(m_autoBefore) >= 0) {
        if (load(parse(m_store->storedText(valueName(m_autoBefore)))))
            setActive(m_autoBefore);
    } else if (!settings.isEmpty() && load(parse(settings))) {
        setActive(-1);
    }
}

// Mod: CaptureBackup (99088). Todas as chaves guardadas e o texto de cada perfil.
QString Profiles::backupText() const
{
    QString data = kBackupHeader + u'\n';
    for (const SettingsStore *store : QList<SettingsStore *>{m_store} + m_backupStores)
        for (const QString &key : store->keys()) {
            const QVariant v = store->value(key);
            data += v.typeId() == QMetaType::QString ? u's' + key + u'=' + escape(v.toString()) + u'\n'
                                                     : u'i' + key + u'=' + QString::number(v.toInt()) + u'\n';
        }
    for (const Profile &p : m_list)
        data += u's' + valueName(p.id) + u'=' + escape(m_store->storedText(valueName(p.id))) + u'\n';
    return data;
}

// Mod: RestoreBackup (99113). Os perfis daqui dão lugar aos do backup, se ele tem a lista.
bool Profiles::restoreBackup(const QString &text)
{
    const Values values = text.startsWith(kBackupHeader + u'\n') ? parse(text) : Values();
    if (values.isEmpty()) {
        setStatus(tr("Não é um backup da Ilha"));
        return false;
    }
    m_foregroundWait.stop();
    m_autoApp.clear();
    m_autoBeforeSettings.clear();
    m_applying = true;
    if (values.contains(kProfiles)) {
        for (const Profile &p : m_list)
            m_store->setStoredText(valueName(p.id), QString());
        int count = 0;
        for (const QString &line : values.value(kProfiles).toString().split(u'\n', Qt::SkipEmptyParts)) {
            const int id = line.section(u'\t', 0, 0).toInt();
            if (id > 0 && count++ < kMaxProfiles)
                m_store->setStoredText(valueName(id), values.value(valueName(id)).toString());
        }
    }
    m_store->setValues(values);
    for (SettingsStore *store : std::as_const(m_backupStores))
        store->setValues(values);
    m_applying = false;
    read();
    readRules();
    emit changed();
    setStatus(QStringLiteral("✓ Importado"));
    return true;
}

bool Profiles::exportTo(const QUrl &file)
{
    QFile out(file.toLocalFile());
    const QByteArray data = backupText().toUtf8();
    const bool ok = out.open(QIODevice::WriteOnly | QIODevice::Truncate) && out.write(data) == data.size();
    setStatus(ok ? tr("✓ Exportado") : tr("Não foi possível gravar o arquivo"));
    return ok;
}

bool Profiles::importFrom(const QUrl &file)
{
    QFile in(file.toLocalFile());
    if (!in.open(QIODevice::ReadOnly) || in.size() > kMaxBackupBytes) {
        setStatus(tr("Não foi possível ler o arquivo"));
        return false;
    }
    return restoreBackup(QString::fromUtf8(in.readAll()));
}

bool Profiles::askReset()
{
    if (!m_resetArmed.isActive()) {
        m_resetArmed.start();
        emit resetArmedChanged();
        return false;
    }
    m_resetArmed.stop();
    emit resetArmedChanged();
    resetSettings();
    return true;
}

// Mod: ResetIslandSettings (99178). Sem perfil em uso antes, para ele não seguir os padrões.
void Profiles::resetSettings()
{
    m_autoApp.clear();
    m_autoBeforeSettings.clear();
    setActive(-1);
    m_applying = true;
    m_store->reset(m_resetKeys);
    m_applying = false;
    setStatus(tr("✓ Configurações de volta ao padrão"));
}

void Profiles::setStatus(const QString &text)
{
    m_backupStatus = text;
    emit backupStatusChanged();
}
