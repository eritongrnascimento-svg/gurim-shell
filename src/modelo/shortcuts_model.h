// Os atalhos do teclado para lembrar (islandShortcuts; mod: ShortcutNote e ShortcutsPanel,
// 54049-55235): as teclas e o que fazem, escritos pelo usuário, na ordem em que entraram; uma
// caixa os filtra. Importar acrescenta os de um arquivo (o formato do whkdrc do komorebi) ou,
// no Plasma, os atalhos globais do KGlobalAccel. Quem guarda é o aplicativo (lists_binding.h):
// o texto vem por setText e volta pelo sinal edited.
#pragma once

#include <QObject>
#include <QStringList>
#include <QUrl>
#include <QVariantList>

class ShortcutsModel : public QObject {
    Q_OBJECT
    // Cada um: id, keys ("Ctrl+K, Ctrl+S") e description.
    Q_PROPERTY(QVariantList shortcuts READ shortcuts NOTIFY changed)
    // "2 atalhos importados", depois de importar; vazio ao abrir o painel (mod: OnOpen, 54394).
    Q_PROPERTY(QString importStatus READ importStatus NOTIFY importStatusChanged)
    // Os atalhos do Plasma pedidos e ainda sem resposta (mod: m_importThread, 54963).
    Q_PROPERTY(bool importing READ importing NOTIFY importStatusChanged)
public:
    using QObject::QObject;

    static constexpr int kMaxShortcuts = 300; // mod: kMaxShortcuts (54058)

    // O valor guardado (mod: "shortcuts", 54597): "id\tteclas\to que faz" por linha.
    void setText(const QString &text);
    QString text() const;

    QVariantList shortcuts() const;
    // Os que têm todas as palavras de `filter` (mod: Shown, 54737).
    Q_INVOKABLE QVariantList shown(const QString &filter) const;
    // No fim, até 300; sem teclas, nada (mod: Commit, 54702-54734).
    Q_INVOKABLE void add(const QString &keys, const QString &description);
    Q_INVOKABLE void change(double id, const QString &keys, const QString &description);
    Q_INVOKABLE void remove(double id);

    QString importStatus() const { return m_importStatus; }
    bool importing() const { return m_importing; }
    Q_INVOKABLE void clearImportStatus();
    // Os atalhos de um arquivo de texto, até 256 KB (mod: ImportShortcutsThreadProc, 54241).
    Q_INVOKABLE void importFile(const QUrl &file);
    // Os atalhos globais do Plasma: pedidos por importRequested, voltam por addFound.
    Q_INVOKABLE void importFromPlasma();
    // Os achados ([teclas, o que faz]) que ainda não estão na lista; `ok` falso: a fonte não
    // respondeu (mod: OnAppMessage, 54967-55002).
    void addFound(const QList<QStringList> &found, bool ok = true);

    // O nome de uma tecla do Qt, como no teclado (mod: KeyName, 54293).
    Q_INVOKABLE QString keyName(int key) const;
    // As teclas escritas, sem espaço junto do "+" nem no fim (mod: Commit, 54703-54718).
    Q_INVOKABLE static QString tidyWritten(const QString &keys);
    // "alt + shift + h" como "Alt+Shift+H" (mod: TidyKeys, 54066).
    static QString tidyKeys(const QString &keys);
    // As linhas "teclas : o que fazem" de um arquivo (mod: ParseShortcutsFile, 54122).
    static QList<QStringList> parseFile(const QString &text);

signals:
    void changed();
    void importStatusChanged();
    // A lista mudou aqui: o aplicativo a guarda.
    void edited();
    // Importar do Plasma: o aplicativo pede ao KGlobalAccel e devolve em addFound.
    void importRequested();

private:
    struct Shortcut {
        qint64 id = 0;
        QString keys;
        QString description;
    };
    qint64 newId() const;
    void store();

    QList<Shortcut> m_shortcuts;
    QString m_importStatus;
    bool m_importing = false;
};
