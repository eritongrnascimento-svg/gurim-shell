#include "settings_store.h"

#include <KConfig>
#include <KConfigGroup>
#include <QDir>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QStandardPaths>

QString SettingsStore::defaultFile()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
        + QStringLiteral("/ilharc");
}

SettingsStore::SettingsStore(const QString &file, const QList<OptionSpec> &options, QObject *parent)
    : QObject(parent)
    , m_file(file)
    , m_options(options)
    // SimpleConfig: só este arquivo, sem herdar de kdeglobals nem dos padrões do sistema.
    , m_config(std::make_unique<KConfig>(file, KConfig::SimpleConfig))
    , m_watcher(new QFileSystemWatcher(this))
{
    reload();
    // Sem arquivo: só na memória, nada a vigiar.
    if (file.isEmpty())
        return;
    // Quem troca o arquivo inteiro (o KConfig, os editores) derruba a vigia do arquivo;
    // a da pasta vê a troca, e também a criação quando ele ainda não existe.
    const QString folder = QFileInfo(file).absolutePath();
    QDir().mkpath(folder);
    m_watcher->addPath(folder);
    connect(m_watcher, &QFileSystemWatcher::directoryChanged, this, &SettingsStore::reload);
    connect(m_watcher, &QFileSystemWatcher::fileChanged, this, &SettingsStore::reload);
    watch();
}

SettingsStore::~SettingsStore() = default;

QVariant SettingsStore::value(const QString &key) const
{
    return m_values.value(key);
}

void SettingsStore::setValue(const QString &key, const QVariant &value)
{
    const auto known = m_values.find(key);
    if (known == m_values.end())
        return;
    QVariant typed = value;
    if (!typed.convert(known->metaType()) || typed == *known)
        return;
    *known = typed;
    m_config->group(QString()).writeEntry(key, typed);
    m_config->sync();
    emit valueChanged(key, typed);
}

void SettingsStore::setValues(const QVariantHash &values)
{
    KConfigGroup group = m_config->group(QString());
    QList<std::pair<QString, QVariant>> changed;
    for (auto it = values.begin(); it != values.end(); ++it) {
        const auto known = m_values.find(it.key());
        if (known == m_values.end())
            continue;
        QVariant typed = it.value();
        if (!typed.convert(known->metaType()) || typed == *known)
            continue;
        *known = typed;
        group.writeEntry(it.key(), typed);
        changed.append({it.key(), typed});
    }
    if (changed.isEmpty())
        return;
    m_config->sync();
    for (const auto &[key, value] : changed)
        emit valueChanged(key, value);
}

void SettingsStore::reset(const QStringList &keys)
{
    KConfigGroup group = m_config->group(QString());
    QList<std::pair<QString, QVariant>> changed;
    for (const OptionSpec &option : m_options) {
        if (!keys.contains(option.key))
            continue;
        group.deleteEntry(option.key);
        QVariant &current = m_values[option.key];
        if (current != option.defaultValue) {
            current = option.defaultValue;
            changed.append({option.key, current});
        }
    }
    m_config->sync();
    for (const auto &[key, value] : changed)
        emit valueChanged(key, value);
}

QStringList SettingsStore::keys() const
{
    QStringList list;
    for (const OptionSpec &option : m_options)
        list << option.key;
    return list;
}

QString SettingsStore::storedText(const QString &key) const
{
    return m_config->group(QString()).readEntry(key, QString());
}

void SettingsStore::setStoredText(const QString &key, const QString &text)
{
    KConfigGroup group = m_config->group(QString());
    if (text.isEmpty())
        group.deleteEntry(key);
    else
        group.writeEntry(key, text);
    m_config->sync();
}

void SettingsStore::reload()
{
    // Chaves planas, sem grupo, como no mod.
    m_config->reparseConfiguration();
    const KConfigGroup group = m_config->group(QString());
    for (const OptionSpec &option : m_options) {
        const QVariant read = group.readEntry(option.key, option.defaultValue);
        // Só o que mudou de fato é avisado: a gravação da própria Ilha também passa por aqui.
        const bool changed = m_values.contains(option.key) && m_values.value(option.key) != read;
        m_values.insert(option.key, read);
        if (changed)
            emit valueChanged(option.key, read);
    }
    watch();
}

void SettingsStore::watch()
{
    if (m_watcher && !m_watcher->files().contains(m_file) && QFileInfo::exists(m_file))
        m_watcher->addPath(m_file);
}
