// O lançador de apps da ilha (islandLauncher; mod: LauncherPanel, 68833, e as funções de 68625 a
// 68720): a caixa que busca, os favoritos (a estrela), depois todos os apps em ordem de nome. Sem
// nada digitado, os favoritos e depois todos, cada grupo sob o seu título; digitado, os que têm
// cada palavra no nome, favoritos primeiro e os que começam pelo que se digitou antes dos outros.
// Quem lê os .desktop e abre os apps é o aplicativo (launcher_binding.h): aqui só a lista, a
// escolha, as teclas e os favoritos.
#pragma once

#include "launcher_state.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>

#include <functional>

class LauncherModel : public QObject {
    Q_OBJECT
    // O que se vê: os títulos {header, favorites} e os apps {header, entry, id, name, icon,
    // favorite, hasFile}; `entry` é o lugar do app entre os mostrados.
    Q_PROPERTY(QVariantList rows READ rows NOTIFY changed)
    Q_PROPERTY(QString query READ query WRITE setQuery NOTIFY changed)
    // A linha escolhida (acesa; Enter abre); o mouse também escolhe.
    Q_PROPERTY(int selected READ selected NOTIFY changed)
    Q_PROPERTY(int shownCount READ shownCount NOTIFY changed)
    // Lendo a lista pela primeira vez: "Carregando..." (mod: 69235).
    Q_PROPERTY(bool loading READ loading NOTIFY changed)

public:
    using QObject::QObject;

    // Quantos favoritos, no máximo (mod: kMaxLauncherFavorites, 68601).
    static constexpr int kMaxFavorites = 64;
    // A lista lida há menos que isto vale ao abrir de novo (mod: kLauncherRereadSeconds, 68607).
    static constexpr double kRereadSeconds = 60;

    // A opção ligada; desligada, o que foi lido é esquecido (mod: Release, 68988).
    void setWanted(bool on);
    bool wanted() const { return m_wanted; }
    // O painel abrindo ou fechando: ao abrir, a caixa vazia, a primeira linha escolhida, e a lista
    // lida de novo se a última leitura é velha (mod: OnOpen, 68848).
    void setOpen(bool open);
    bool isOpen() const { return m_open; }
    // A lista lida (mod: OnAppMessage, 68964): a primeira vez avisa `firstListed`; as outras
    // deixam a lista onde estava.
    void setApps(const QList<LauncherApp> &apps);
    // Os favoritos, um id por linha (mod: ParseLauncherFavorites, 68696).
    void setFavoritesText(const QString &text);
    static QStringList parseFavorites(const QString &text);
    // Para os testes: de onde vem o "agora", em milissegundos.
    void setClock(std::function<qint64()> clock) { m_clock = std::move(clock); }
    // Como abrir um app e como mostrar o programa dele (o aplicativo os dá; falso se não deu).
    void setStarter(std::function<bool(const LauncherApp &)> starter) { m_starter = std::move(starter); }
    void setFileShower(std::function<bool(const LauncherApp &)> shower) { m_shower = std::move(shower); }

    QVariantList rows() const { return m_rows; }
    QString query() const { return m_query; }
    void setQuery(const QString &query);
    int selected() const { return m_selected; }
    int shownCount() const { return int(m_shown.size()); }
    bool loading() const { return m_reading && m_apps.isEmpty(); }
    // Os apps na ordem que se vê (para os testes e a leitura de quem usa).
    QStringList shownNames() const;
    QStringList favorites() const { return m_favorites; }

    // Esc limpa o que se digitou antes de fechar (mod: OnKey, 68910): verdadeiro se limpou.
    Q_INVOKABLE bool escape();
    // Outra linha escolhida, dentro da lista (mod: Select, 69101).
    Q_INVOKABLE void select(int entry);
    // As setas e as páginas: `by` linhas a mais ou a menos; `rowsInView` dá a página (mod:
    // LauncherPageRows, 68829: as da vista menos uma, uma ao menos).
    Q_INVOKABLE void move(int by);
    Q_INVOKABLE static int pageRows(double room, double rowHeight);
    // Home e End: só com nada digitado, ou com Ctrl (senão movem o cursor).
    Q_INVOKABLE bool jumpAllowed(bool ctrl) const { return ctrl || m_query.trimmed().isEmpty(); }
    // Abre o app e fecha o painel; se não abriu, o painel fica (mod: Open, 69088).
    Q_INVOKABLE void open(int entry);
    Q_INVOKABLE void openSelected() { open(m_selected); }
    // A estrela: a lista fica onde está (mod: ToggleFavorite, 69076).
    Q_INVOKABLE void toggleFavorite(const QString &id);
    // O botão da pasta: o programa do app no gerenciador de arquivos, e o painel fecha (mod:
    // OnMouseUp, 68893).
    Q_INVOKABLE void showFile(int entry);

signals:
    void changed();
    void closeRequested();
    // Pede a leitura dos .desktop (mod: ReadList, 69020).
    void readRequested();
    // O que ficou guardado como favoritos (um id por linha).
    void favoritesChosen(const QString &text);
    // A primeira lista chegou: o conteúdo pulsa (mod: PulseContents, 68978).
    void firstListed();
    // A lista volta ao começo: outra busca ou o painel abrindo (mod: Filter(false), 69066).
    void scrolledToTop();

private:
    void filter(bool keepPlace);
    bool isFavorite(const QString &id) const { return m_favorites.contains(id); }
    qint64 now() const;

    QList<LauncherApp> m_apps;
    QStringList m_favorites;
    // Os mostrados, como lugares em m_apps, e quantos deles são os favoritos do começo.
    QList<int> m_shown;
    int m_favoritesShown = 0;
    QString m_query;
    int m_selected = 0;
    QVariantList m_rows;
    bool m_wanted = false;
    bool m_open = false;
    bool m_reading = false;
    // Quando foi lida a lista, ou -1.
    qint64 m_readAt = -1;
    std::function<qint64()> m_clock;
    std::function<bool(const LauncherApp &)> m_starter;
    std::function<bool(const LauncherApp &)> m_shower;
};
