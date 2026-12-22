// As atualizações da ilha (islandUpdates; mod: UpdatesData e UpdatesPanel, 57727-58698, o item em
// 105741, o ponto vermelho com a conta em 110072 e a abertura em OpenUpdates, 73756): o ícone na
// pílula com a conta das que esperam (as ignoradas não contam) e o painel com cada uma, a versão
// que troca, a caixa de marcar (58579), "Ignorar", "Atualizar", "Atualizar marcados"/"Atualizar
// tudo" (58540) e "Verificar a cada". Quem olha e quem atualiza é a fonte (fontes/package_updates.h,
// ligada em aplicativo/updates_binding.h): aqui só o que se mostra e o que a pessoa pediu. O mod
// atualiza no terminal com o winget (UpdateInTerminal, 58065; estados 0, 4 e 5, 57718); aqui o
// PackageKit atualiza os pacotes escolhidos, só ao clique, e a linha segue a transação. Se o
// PackageKit não abre a transação, o Discover (issue 85) faz o que a pessoa pediu.
#pragma once

#include "updates_state.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>

#include <functional>

class UpdatesModel : public QObject {
    Q_OBJECT
    // O painel, de cima para baixo (mod: Layout, 58348): {kind: "title"|"ignoredTitle"|"app"|"status"|
    // "discover", ...}. "title": text e all (o botão "Atualizar tudo", com mais de uma); "app": id, name,
    // versions, ignored e inDiscover; "status": text e button (o "Ver no Discover" de quando não listou).
    Q_PROPERTY(QVariantList rows READ rows NOTIFY changed)
    // Procurando agora (mod: UpdatesData::checking; o "…" anda no título).
    Q_PROPERTY(bool checking READ checking NOTIFY changed)
    // Quantas esperam sem ser ignoradas: o número no ponto vermelho (mod: OnUpdates, 102301).
    Q_PROPERTY(int count READ count NOTIFY changed)
    // A frequência escolhida, o índice de everyHours (mod: g_updatesEvery, 57752), e as horas de cada.
    Q_PROPERTY(int every READ every NOTIFY changed)
    Q_PROPERTY(QVariantList everyHours READ everyHours CONSTANT)
    // Quem instala ("Discover", ou "Gurim Update" no Gurim OS) e se há a loja (a Gurim Store).
    Q_PROPERTY(QString tool READ tool NOTIFY changed)
    Q_PROPERTY(bool store READ store NOTIFY changed)

public:
    using QObject::QObject;

    // Para o item da pílula: ligado, ele existe mesmo sem nenhuma à espera (mod: 42245).
    void setWanted(bool on) { m_wanted = on; }
    bool wanted() const { return m_wanted; }
    // No Gurim OS: a lista e as instalações são do Gurim Update, e o painel oferece a loja.
    void setGurim(bool gurimUpdate, bool store);
    QString tool() const { return m_gurim ? QStringLiteral("Gurim Update") : QStringLiteral("Discover"); }
    bool store() const { return m_store; }
    // "Abrir a Gurim Store" no fim da lista: fecha o painel e abre a loja nas atualizações.
    Q_INVOKABLE void openStoreAndClose();

    // As ignoradas (mod: "updatesIgnored", LoadIgnoredUpdates 57775: um nome por linha, até 64) e a
    // frequência escolhida ("updatesCheckEvery", 121142).
    void setIgnoredText(const QString &text);
    QString ignoredText() const { return m_ignored.join(u'\n') + (m_ignored.isEmpty() ? QString() : QStringLiteral("\n")); }
    void setEvery(int index);
    int every() const { return m_every; }
    QVariantList everyHours() const;

    // A fonte olhando ou parou (mod: 102268) e o que ela achou (mod: UpdatesThreadProc, 58137).
    void setChecking(bool checking);
    void setChecked(UpdatesOutcome outcome, const QList<PackageUpdate> &updates);
    // Para os testes: o "agora" em milissegundos Unix.
    void setClock(std::function<qint64()> clock) { m_clock = std::move(clock); }

    bool checking() const { return m_checking; }
    int count() const { return counted(); }
    int counted() const;
    QVariantList rows() const;
    // O que a lista diz quando não tem nenhuma (mod: Draw, 58549): "" com alguma.
    QString statusText() const;

    // Aberto o painel (mod: OpenUpdates, 73756): de novo se ainda não olhou, se algum foi ao
    // Discover (pode estar atualizado) ou se a olhada tem mais de meia hora.
    void panelOpened();
    // O botão de olhar de novo (mod: Part::Check, 58229).
    Q_INVOKABLE void check();
    // "Atualizar" de uma, e o botão do título: as marcadas, ou todas as não ignoradas (mod: 58234-58258).
    // Só estes dois (o clique) pedem a atualização. A caixa de marcar de uma linha (mod: Part::Tick, 58259).
    Q_INVOKABLE void updateApp(const QString &name);
    Q_INVOKABLE void updateAll();
    Q_INVOKABLE void toggleTick(const QString &name);
    // A fonte: o andamento da transação e como acabou (Unresponsive: cai no Discover).
    void setUpdateProgress(int percent, uint status);
    void setUpdateEnded(UpdateResult result, const QString &detail);
    // "Ver no Discover" (mod: Part::WingetTerminal, 58283).
    Q_INVOKABLE void openDiscover();
    // "Abrir o Discover" no fim da lista: fecha o painel (mod: Part::Windows, 58286).
    Q_INVOKABLE void openDiscoverAndClose();
    // O olho de cada linha (mod: SetUpdateIgnored, 57795; Part::Ignore, 58271).
    Q_INVOKABLE void toggleIgnored(const QString &name);
    // Um dos botões de "Verificar a cada" (mod: Part::Every, 58291).
    Q_INVOKABLE void chooseEvery(int index);

    // Meia hora (mod: 73765).
    static constexpr qint64 kStaleMs = 30 * 60 * 1000;
    static constexpr int kMaxIgnored = 64;

signals:
    void changed();
    // A lista é outra (não só uma ignorada ou olhar): o conteúdo entra de mansinho (mod: 58192).
    void listChanged();
    void checkRequested();
    void discoverRequested();
    void storeRequested();
    // Os ids completos dos pacotes a atualizar (só depois de um clique).
    void updateRequested(const QStringList &packageIds);
    void closeRequested();
    void ignoredChosen(const QString &text);
    void everyChosen(int index);

private:
    struct Progress {
        UpdateState state = UpdateState::Waiting;
        int percent = -1;
        uint status = 0;
        QString error;
    };
    struct Row {
        PackageUpdate update;
        bool ignored = false;
        bool inDiscover = false;
        bool ticked = false;
        UpdateState state = UpdateState::Waiting;
        int percent = -1;
        QString text; // o que a linha mostra no lugar de "Atualizar"
        QString error;
    };
    void startUpdate(const QStringList &names);
    int tickedCount() const;
    bool hasState(UpdateState state) const;
    static QString stateText(const Progress &progress);
    qint64 now() const;
    QList<Row> ordered() const;
    QString signature() const;
    void notify();

    bool m_wanted = false;
    bool m_gurim = false;
    bool m_store = false;
    bool m_checking = false;
    bool m_checked = false;
    UpdatesOutcome m_outcome = UpdatesOutcome::Ok;
    QList<PackageUpdate> m_updates;
    QStringList m_ignored;
    QStringList m_inDiscover;
    QStringList m_ticked;
    QHash<QString, Progress> m_progress;
    // O que foi pedido e a versão que ia chegar (mod: g_updatesRun, 58060): ainda listada com ela,
    // a linha espera (estado 5).
    QHash<QString, QString> m_ran;
    int m_every = 0;
    qint64 m_checkedAt = 0;
    QString m_signature;
    std::function<qint64()> m_clock;
};
