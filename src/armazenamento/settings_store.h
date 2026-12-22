// Armazenamento: lê e grava as opções em um arquivo de configuração do KDE, em
// chaves planas com os nomes do mod, e avisa quem observa quando um valor muda,
// seja por setValue, seja porque o arquivo foi alterado por fora.
#pragma once

#include <QHash>
#include <QList>
#include <QObject>
#include <QVariant>
#include <memory>

class KConfig;
class QFileSystemWatcher;

// Uma opção como o catálogo a descreverá. O tipo é o do valor padrão.
struct OptionSpec {
    QString key;
    QVariant defaultValue;
};

class SettingsStore : public QObject {
    Q_OBJECT
public:
    // O arquivo da Ilha na pasta de configuração do usuário (~/.config/ilharc).
    static QString defaultFile();

    // `file` vazio: os valores ficam só na memória.
    SettingsStore(const QString &file, const QList<OptionSpec> &options, QObject *parent = nullptr);
    ~SettingsStore() override;

    // Opção desconhecida: valor inválido na leitura, gravação ignorada.
    Q_INVOKABLE QVariant value(const QString &key) const;
    // Grava no arquivo na hora; não há botão de salvar.
    Q_INVOKABLE void setValue(const QString &key, const QVariant &value);
    // Vários de uma vez, gravados juntos: quem observa só é avisado com todos já no lugar
    // (um perfil aplicado não aparece pela metade).
    void setValues(const QVariantHash &values);
    // As chaves voltam ao padrão: saem do arquivo, como no mod (Wh_DeleteValue).
    void reset(const QStringList &keys);
    // As chaves conhecidas, na ordem em que foram dadas.
    QStringList keys() const;

    // Textos com chave que não é opção (profile<id>, que muda de perfil para perfil); sem
    // aviso de mudança. Texto vazio apaga a chave.
    QString storedText(const QString &key) const;
    void setStoredText(const QString &key, const QString &text);

signals:
    void valueChanged(const QString &key, const QVariant &value);

private:
    void reload();
    void watch();

    QString m_file;
    QList<OptionSpec> m_options;
    std::unique_ptr<KConfig> m_config;
    QFileSystemWatcher *m_watcher;
    QHash<QString, QVariant> m_values;
};
