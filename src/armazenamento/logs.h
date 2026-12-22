// A aba Logs (mod: LogsText e KeptLogText, 99043): um resumo do computador, as configurações
// dos perfis e as últimas 300 linhas de log da Ilha. Tudo fica na memória; só um clique em
// Copiar ou Salvar leva o texto para a área de transferência ou para um arquivo.
#pragma once

#include <QObject>
#include <QStringList>
#include <QUrl>

class Monitors;
class SettingsStore;

class Logs : public QObject {
    Q_OBJECT
    // O que o último Copiar ou Salvar fez, para depois do nome da linha ("copiado", "salvo").
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)

public:
    static constexpr int kKept = 300;
    // Passa a guardar as linhas de log (qDebug, qInfo, qWarning...), sem tirá-las do terminal.
    static void keep();
    static QStringList kept();

    // keys: as opções que o texto mostra (as dos perfis, profileKeys, como o CaptureProfile do mod).
    Logs(SettingsStore *store, Monitors *monitors, const QStringList &keys, QObject *parent = nullptr);

    // Em inglês, como no mod: é o texto que vai num relato de defeito.
    Q_INVOKABLE QString text() const;
    Q_INVOKABLE void copy();
    Q_INVOKABLE bool save(const QUrl &file);
    QString status() const { return m_status; }

signals:
    void statusChanged();

private:
    void setStatus(const QString &status);

    SettingsStore *m_store;
    Monitors *m_monitors;
    QStringList m_keys;
    QString m_status;
};
