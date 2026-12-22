// Os perfis e o backup (mod: Profiles e kBackupValues, 98419-99211), sobre o armazenamento
// e com as chaves do mod: "profiles" (id e nome por linha), "profileActive", "profileNextId",
// "profile<id>" (os valores do perfil, uma linha "i" ou "s" por valor) e "autoProfiles"
// (o que liga um perfil sozinho). O perfil em uso guarda cada mudança na hora.
#pragma once

#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <QVariant>

class SettingsStore;

class Profiles : public QObject {
    Q_OBJECT
    // [{id, name}], na ordem em que foram criados.
    Q_PROPERTY(QVariantList list READ list NOTIFY changed)
    Q_PROPERTY(int active READ active NOTIFY changed)
    Q_PROPERTY(bool canAdd READ canAdd NOTIFY changed)
    // Redefinir pediu o segundo clique (mod: "Sure?", 4 s).
    Q_PROPERTY(bool resetArmed READ resetArmed NOTIFY resetArmedChanged)
    // O que o último exportar, importar ou redefinir fez, para a linha do backup.
    Q_PROPERTY(QString backupStatus READ backupStatus NOTIFY backupStatusChanged)
    // O último app em primeiro plano (não a Ilha), para "+ app" no lápis.
    Q_PROPERTY(QString lastApp READ lastApp NOTIFY changed)
public:
    static constexpr int kMaxProfiles = 10;
    static constexpr int kMaxName = 32;
    // Cabeçalho próprio: backups do mod do Windows não são lidos.
    static inline const QString kBackupHeader = QStringLiteral("Ilha backup");

    // `profileKeys`: o que um perfil guarda; `resetKeys`: o que Redefinir volta ao padrão.
    Profiles(SettingsStore *store, const QStringList &profileKeys, const QStringList &resetKeys,
             QObject *parent = nullptr);

    QVariantList list() const;
    int active() const { return m_active; }
    bool canAdd() const { return m_list.size() < kMaxProfiles; }
    bool resetArmed() const { return m_resetArmed.isActive(); }
    QString backupStatus() const { return m_backupStatus; }
    QString lastApp() const { return m_lastApp; }
    QStringList names() const;
    int indexOf(int id) const;
    QList<int> ids() const;
    // Os valores guardados no perfil (vazio se ele não existe): a ilha de outra tela com perfil
    // próprio (aba Monitores).
    QVariantHash values(int id) const;
    // Um valor do perfil mudado dentro dele, sem tocar o armazenamento da principal: o que se muda
    // numa tela com perfil próprio (mod: SaveOwnProfile, 100214).
    void setValue(int id, const QString &key, const QVariant &value);

    // "+": as configurações atuais num perfil novo ("Perfil 1", ou o primeiro número livre),
    // que passa a ser o em uso. -1 sem lugar.
    Q_INVOKABLE int add();
    // Um clique: as configurações do perfil voltam, e ele passa a ser o em uso. Aplicado à mão,
    // o perfil do app em primeiro plano não volta mais ao de antes.
    Q_INVOKABLE bool apply(int id);
    // "Salvar o atual nele".
    Q_INVOKABLE void update(int id);
    // Sem tabulações e quebras de linha, aparado, até 32 letras; vazio mantém o nome.
    Q_INVOKABLE void rename(int id, const QString &name);
    Q_INVOKABLE void remove(int id);

    // O lápis: o que liga o perfil sozinho. {styles: [islandBar], apps: [ids], stays}.
    // Um app ou um estilo liga um perfil só; dado a outro, sai deste.
    Q_INVOKABLE QVariantMap rules(int id) const;
    Q_INVOKABLE void setStyleRule(int id, int style, bool on);
    Q_INVOKABLE void setAppRule(int id, const QString &appId, bool on);
    // Depois do app: fica no perfil dele (true) ou volta ao de antes.
    Q_INVOKABLE void setStays(int id, bool stays);
    // O app em primeiro plano (vazio: a própria Ilha ou nenhum). Olhado depois de ele ficar
    // um momento na frente (mod: kAutoProfileWaitMs): passar por apps com Alt+Tab não troca.
    void noteForegroundApp(const QString &appId);

    // Outro armazenamento cujas chaves também vão no backup e voltam dele (as listas do usuário,
    // listsFile), sem perfil nem Redefinir.
    void addBackupStore(SettingsStore *store) { m_backupStores.append(store); }
    // O arquivo de backup: as configurações, os perfis, os eventos e as agendas.
    QString backupText() const;
    // false se não é um backup da Ilha; nada muda então.
    bool restoreBackup(const QString &text);
    Q_INVOKABLE bool exportTo(const QUrl &file);
    Q_INVOKABLE bool importFrom(const QUrl &file);
    // Redefinir pede dois cliques em até 4 s; o segundo volta as configurações ao padrão,
    // sem perfil em uso, mantendo eventos, agendas e perfis. true quando redefiniu.
    Q_INVOKABLE bool askReset();
    void resetSettings();

signals:
    void changed();
    void resetArmedChanged();
    void backupStatusChanged();

private:
    struct Profile {
        int id;
        QString name;
    };
    struct Rule {
        int id;
        QChar kind; // 'a' app, 's' estilo, 'k' fica depois do app
        QString value;
    };
    using Values = QVariantHash;

    QString capture() const;
    static Values parse(const QString &text);
    // Os valores do perfil no armazenamento, de uma vez, sem que o em uso os siga.
    bool load(const Values &values);
    void follow(const QString &key);
    void save();
    void setActive(int id);
    void read();
    void readRules();
    void writeRules();
    int ruleFor(QChar kind, const QString &value) const;
    bool has(int id, QChar kind, const QString &value) const;
    void checkForeground();
    void setStatus(const QString &text);

    SettingsStore *m_store;
    QList<SettingsStore *> m_backupStores;
    QStringList m_profileKeys;
    QStringList m_resetKeys;
    QList<Profile> m_list;
    QList<Rule> m_rules;
    int m_active = -1;
    bool m_applying = false;
    // O perfil ligado pelo app em primeiro plano, e o de antes, para voltar.
    QString m_foreground, m_autoApp, m_lastApp;
    int m_autoBefore = -1;
    QString m_autoBeforeSettings;
    QTimer m_foregroundWait;
    QTimer m_resetArmed;
    QString m_backupStatus;
};
