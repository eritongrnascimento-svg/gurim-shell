// As tarefas (islandTasks; mod: Task e TasksPanel, 51909-52629): as em andamento, a mais nova
// primeiro, e depois as dez últimas concluídas. Marcada, a tarefa desce para o topo das
// concluídas; desmarcada, volta ao fim das em andamento. Quem guarda é o aplicativo
// (lists_binding.h): o texto vem por setText e volta pelo sinal edited.
#pragma once

#include <QDateTime>
#include <QLocale>
#include <QObject>
#include <QVariantList>

class TasksModel : public QObject {
    Q_OBJECT
    // Cada uma: id, title, done e when ("06/10/2026  14:50", quando foi criada).
    Q_PROPERTY(QVariantList tasks READ tasks NOTIFY changed)
    Q_PROPERTY(int inProgress READ inProgress NOTIFY changed)
    Q_PROPERTY(int completed READ completed NOTIFY changed)
    Q_PROPERTY(int maxLength READ maxLength CONSTANT)
    // As marcadas que ainda não desceram (o visto enchendo), pelos ids. Aviso próprio: as
    // linhas do painel não são refeitas a cada marca (perderiam o segundo clique).
    Q_PROPERTY(QVariantList completing READ completing NOTIFY completingChanged)
public:
    using QObject::QObject;

    static constexpr int kMaxTasks = 200;    // mod: kMaxTasks (51915)
    static constexpr int kMaxLength = 300;   // mod: kMaxTaskLength (51916)
    static constexpr int kMaxDone = 10;      // mod: kMaxDoneTasks (51918)

    // O valor guardado (mod: "tasks"): "id\tdata\tfeita\ttítulo" por linha, em milissegundos.
    void setText(const QString &text);
    QString text() const;
    // O tempo passa: as marcadas há 0,6 s descem.
    void setNow(const QDateTime &now);
    void setLocale(const QLocale &locale);

    QVariantList tasks() const;
    int inProgress() const;
    int completed() const;
    int maxLength() const { return kMaxLength; }
    QVariantList completing() const;

    // Mod: Commit (52209); os espaços do começo saem, só espaços não vira tarefa.
    Q_INVOKABLE void add(const QString &title);
    Q_INVOKABLE void rename(double id, const QString &title);
    // Mod: MoveTask (52145).
    Q_INVOKABLE void setDone(double id, bool done);
    // O círculo (mod: Toggle, 52163): a em andamento é marcada e desce depois de 0,6 s
    // (kTaskCompleteSeconds, 51922), ou fica se clicada de novo antes; a concluída volta na hora.
    Q_INVOKABLE void check(double id);
    Q_INVOKABLE void remove(double id);

signals:
    void changed();
    void completingChanged();
    // A lista mudou aqui: o aplicativo a guarda.
    void edited();

private:
    struct Task {
        qint64 id = 0;
        qint64 stamp = 0;
        bool done = false;
        QString title;
    };
    void keepLatestDone();
    void store();

    QList<Task> m_tasks;
    // Mod: m_completing (52375): o id e quando foi marcada.
    QList<std::pair<qint64, QDateTime>> m_completing;
    QDateTime m_now = QDateTime::currentDateTime();
    QLocale m_locale;
};
