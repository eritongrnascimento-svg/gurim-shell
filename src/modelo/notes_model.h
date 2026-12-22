// As anotações (islandNotes; mod: Note e NotesPanel, 51266-51901): a caixa onde se escreve
// (o rascunho, que não se perde ao fechar o painel), a que está sendo editada e a lista, a
// mais nova primeiro. Quem guarda é o aplicativo (lists_binding.h): o texto vem por setText e
// volta pelo sinal edited.
#pragma once

#include <QDateTime>
#include <QLocale>
#include <QObject>
#include <QVariantList>

class NotesModel : public QObject {
    Q_OBJECT
    // Cada uma: id, when ("06/10/2026  14:50") e text.
    Q_PROPERTY(QVariantList notes READ notes NOTIFY changed)
    Q_PROPERTY(QString draft READ draft WRITE setDraft NOTIFY draftChanged)
    // O id da anotação na caixa; 0 escrevendo uma nova.
    Q_PROPERTY(double editing READ editing NOTIFY draftChanged)
    Q_PROPERTY(int maxLength READ maxLength CONSTANT)
public:
    using QObject::QObject;

    static constexpr int kMaxNotes = 100;      // mod: kMaxNotes (51271)
    static constexpr int kMaxLength = 2000;    // mod: kMaxNoteLength (51272)

    // O valor guardado (mod: "notes"): "id\tdata\ttexto" por linha; id e data em milissegundos.
    void setText(const QString &text);
    QString text() const;
    void setNow(const QDateTime &now) { m_now = now; }
    void setLocale(const QLocale &locale);

    QVariantList notes() const;
    QString draft() const { return m_draft; }
    void setDraft(const QString &text);
    double editing() const { return double(m_editing); }
    int maxLength() const { return kMaxLength; }

    // Adiciona o rascunho no topo ou salva a editada (mod: Add, 51505); só espaços, nada.
    Q_INVOKABLE void commit();
    // A anotação na caixa, para editar (mod 51343).
    Q_INVOKABLE void edit(double id);
    // Cancelar ou Esc (mod: StopEditing, 51535).
    Q_INVOKABLE void stopEditing();
    Q_INVOKABLE void remove(double id);
    Q_INVOKABLE void copy(double id);

    // [texto, cursor] depois do botão Tópicos (mod: ToggleTopic, 51448) e de um Enter (51388).
    Q_INVOKABLE static QVariantList toggleTopic(const QString &text, int caret);
    Q_INVOKABLE static QVariantList newLine(const QString &text, int caret);

signals:
    void changed();
    void draftChanged();
    // A lista mudou aqui: o aplicativo a guarda.
    void edited();
    void copyRequested(const QString &text);

private:
    struct Note {
        qint64 id = 0;
        qint64 stamp = 0;
        QString text;
    };
    void setEditing(qint64 id, const QString &draft);
    void store();

    QList<Note> m_notes;
    QString m_draft;
    qint64 m_editing = 0;
    QDateTime m_now = QDateTime::currentDateTime();
    QLocale m_locale;
};
