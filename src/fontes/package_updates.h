// As atualizações pelo PackageKit (org.freedesktop.PackageKit, no barramento do sistema; o mesmo que
// o Discover usa), no lugar do winget e do Windows Update do mod (UpdatesThreadProc, 58108). Duas
// coisas, separadas: LISTAR, lendo o que o PackageKit já sabe (a transação GetUpdates e depois
// Resolve, dos instalados, para a versão que cada uma troca; nunca RefreshCache), e ATUALIZAR os
// pacotes que a pessoa escolheu (updatePackages, decisão da issue 110; o mod abre o winget num
// terminal, UpdateInTerminal, 58065): UpdatePackages só sai de updatePackages(), que só o clique
// numa linha chama; nada na fonte o chama sozinho, ao abrir nem no relógio. Procuradas 20 s depois de
// alguém querer, e de novo a cada 1, 3, 6, 12 ou 24 horas (mod: UpdateUpdatesWatch, 101733, e
// UpdatesCheckSeconds, 57754), uma de cada vez, desistindo em 2 minutos (mod: RunWinget, 58117).
// Quem pede o barramento é quem constrói: o aplicativo passa o do sistema, os testes um privado
// com um PackageKit simulado. Sem o PackageKit no barramento, não está disponível (decisão 0002).
//
// As assinaturas e os valores dos enums foram conferidos contra os XMLs oficiais do PackageKit 1.4.1
// (/usr/share/dbus-1/interfaces/org.freedesktop.PackageKit.xml e ...Transaction.xml) e contra
// pk-enum.h: CreateTransaction() -> o; na transação SetHints(as), GetUpdates(t), Resolve(t, as),
// UpdatePackages(t, as); os sinais Package(u, s, s), ErrorCode(u, s), Finished(u, u); as
// propriedades Percentage (u; 101 é "não sei") e Status (u), avisadas por PropertiesChanged.
// Só não foi chamado contra um PackageKit de verdade (roteiro 65).
#pragma once

#include "modelo/updates_state.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QHash>
#include <QList>
#include <QObject>
#include <QSet>
#include <QTimer>

#include <functional>

class PackageUpdates : public QObject {
    Q_OBJECT
public:
    explicit PackageUpdates(const QDBusConnection &bus, QObject *parent = nullptr);

    // O PackageKit está no barramento (rodando, ou que o barramento sabe iniciar).
    bool available() const { return m_available; }
    bool checking() const { return m_checking; }

    // Olha enquanto alguém quer (mod: o item ligado em alguma ilha, UpdateUpdatesWatch, 101747);
    // sem ninguém, o relógio para e uma olhada em curso é deixada (mod: 58127).
    void setWanted(QObject *client, bool wanted);
    bool watching() const { return !m_clients.isEmpty(); }
    // A frequência escolhida, o índice de kEveryHours (mod: g_updatesEvery, 57752); mudada, a hora
    // da próxima é conferida na hora (mod: everyChanged, 102585).
    void setEvery(int index);
    // Olha agora, se não está olhando (mod: StartUpdatesJob, 102248).
    void check();

    // Atualiza estes pacotes (os ids completos de GetUpdates), só ao clique da pessoa: abre uma
    // transação, pede `UpdatePackages` com só confiáveis e `interactive=true` (é o que deixa o polkit
    // abrir a janela da senha, como no Discover) e segue a transação. Uma de cada vez. Sem o
    // PackageKit, `updateEnded(Unresponsive)`: quem chamou cai no Discover (issue 85).
    void updatePackages(const QStringList &ids);
    bool updating() const { return m_updating; }

    // No Gurim OS: a lista vem do Gurim Update (`<programa> --listar`, a mesma da janela dele: sem as
    // retidas, sem as em liberação gradual do Ubuntu, com os Flatpak e os apps do Gurim) e quem
    // instala é ele, sem abrir a janela (`--instalar`, mesma senha e mesmas travas); o que só a janela
    // trata (risco alto, remoção) responde `Unresponsive` e o modelo abre o Gurim Update. Vazio, o PackageKit.
    void useGurimUpdate(const QString &program);
    bool gurimUpdate() const { return !m_command.isEmpty(); }
    // Lê a saída do `gurim-update --listar` (linhas "   nome  versão -> nova"; "(novo)" sem versão).
    static QList<PackageUpdate> parseGurimList(const QString &text);

    // Para os testes: o 1º relógio (20 s), a desistência (2 min) e o "agora" em milissegundos.
    void setTiming(int startDelayMs, int timeoutMs);
    void setClock(std::function<qint64()> clock) { m_clock = std::move(clock); }

signals:
    void availableChanged();
    void checkingChanged();
    // Uma olhada acabou: a lista (vazia se não deu) e como foi (mod: WM_APP_UPDATES, 58164).
    void checked(UpdatesOutcome outcome, const QList<PackageUpdate> &updates);
    // O andamento da atualização (Percentage, 0-100, ou -1 se o PackageKit não sabe; Status, PkStatusEnum).
    void updateProgress(int percent, uint status);
    // Acabou: como e, se falhou, o que o PackageKit disse (ErrorCode) ou o erro do barramento.
    void updateEnded(UpdateResult result, const QString &detail);

private slots:
    void onTransactionSignal(const QDBusMessage &message);
    void scheduleFired();
    void onUpdateSignal(const QDBusMessage &message);

private:
    enum class Stage { Updates, Resolve };
    void setAvailable(bool available);
    void setChecking(bool checking);
    void begin(Stage stage);
    void listen(const QString &path, bool on);
    void finish(UpdatesOutcome outcome);
    void listenUpdate(const QString &path, bool on);
    void endUpdate(UpdateResult result, const QString &detail);
    void stageDone(bool success);
    qint64 now() const;

    void checkWithCommand();
    void updateWithCommand(const QStringList &ids);
    QString m_command;
    QDBusConnection m_bus;
    bool m_available = false;
    bool m_checking = false;
    QSet<QObject *> m_clients;
    QTimer m_schedule;
    QTimer m_timeout;
    int m_startDelayMs = 20 * 1000;
    int m_every = 0;
    qint64 m_checkedAt = 0;
    std::function<qint64()> m_clock;

    // A olhada em curso: quem a faz valer (uma desistida ou parada é esquecida), a transação
    // aberta e o que ela já disse.
    quint64 m_generation = 0;
    Stage m_stage = Stage::Updates;
    QString m_transaction;
    bool m_errored = false;
    QList<PackageUpdate> m_found;
    QSet<QString> m_foundNames;
    QHash<QString, QString> m_installed;

    // A atualização em curso (uma transação própria, sem a desistência de 2 min: a senha e a
    // instalação demoram).
    bool m_updating = false;
    quint64 m_updateGeneration = 0;
    QString m_updateTransaction;
    QString m_updateError;
    int m_updatePercent = -1;
    uint m_updateStatus = 0;
};
