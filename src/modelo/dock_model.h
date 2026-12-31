// A dock (decisão 0008): a faixa de ícones na borda de baixo, no estilo do macOS, separada da ilha.
// Aqui só o que ela mostra e como: os apps fixados, na ordem guardada, depois os outros apps abertos,
// e a aparência escolhida na aba Dock. De onde vêm os apps e as janelas, onde ficam as opções e como
// um app abre entram de fora (aplicativo/dock_binding.h); os testes dão apps e janelas de mentira e
// um abridor que só anota.
#pragma once

#include "dock_state.h"
#include "launcher_state.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <QVariant>

#include <algorithm>
#include <functional>
#include <optional>

// A aparência da dock, com os padrões do catálogo (catalogo/regras_manuais.py, DA_ILHA).
struct DockLook {
    int iconSize = 48;          // px, em repouso
    int iconGap = 8;            // px entre um ícone e o seguinte
    int backgroundOpacity = 18; // %, a tinta sobre o vidro da prateleira
    int corner = 22;            // px
    int glassStyle = 0;         // 0: Liquid Glass atual; 1: acompanha o vidro da Ilha
    bool dropActivate = true;    // ativa a janela ao passar arquivos sobre o ícone aberto
    int bottomGap = 2;          // px até a borda de baixo da tela
    int maxWidth = 100;         // % da largura da tela
    bool dots = true;           // o ponto sob os apps abertos
    // Gurim OS: a marca do app aberto (0 ponto, 1 traço, 2 um ponto por janela, 3 brilho, 4 traço que
    // cresce em foco) e o nome do app sob o mouse.
    int indicator = 0;
    bool labels = true;
    bool separator = true;      // a linha entre os fixados e os outros apps abertos
    int magnification = 170;    // %, o ícone sob o mouse; 100 desliga
    int magnificationRange = 150; // px, até onde a onda chega
    bool bounce = true;         // o ícone pula enquanto o app abre
    // Gurim OS (layout Gurim 11): a dock vira uma barra flutuante na largura da tela, com os ícones no
    // centro e sem a ampliação.
    bool bar = false;
    // Gurim OS: o botão dos apps abre o menu de apps (um painel no meio) em vez da grade em tela cheia, e
    // se ele mostra o monitor, o calendário e as notificações.
    bool appMenu = false;
    bool appMenuWidgets = true;
    bool operator==(const DockLook &) const = default;
};

class DockModel : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool on READ on NOTIFY onChanged)
    // Da esquerda para a direita: [{kind: "app", id, name, icon, open, active, attention},
    // {kind: "separator"}, no começo {kind: "launcher", id: "launcher", name, icon} (o botão dos apps) ou,
    // no fim, {kind: "trash", id: "trash", name, icon}]. `open`: o app tem
    // janela; `active`: uma delas está em foco; `windows`: quantas; `pinned`: é um fixado (dá para arrastar).
    Q_PROPERTY(QVariantList items READ items NOTIFY itemsChanged)
    // Um app clicado na dock ainda não abriu (a dock que se esconde espera por ele).
    Q_PROPERTY(bool launching READ launching NOTIFY launchingChanged)
    Q_PROPERTY(bool dots READ dots NOTIFY lookChanged)
    Q_PROPERTY(int indicator READ indicator NOTIFY lookChanged)
    Q_PROPERTY(bool labels READ labels NOTIFY lookChanged)
    Q_PROPERTY(double magnification READ magnification NOTIFY lookChanged)
    Q_PROPERTY(int magnificationRange READ magnificationRange NOTIFY lookChanged)
    Q_PROPERTY(int iconSize READ iconSize NOTIFY lookChanged)
    Q_PROPERTY(int iconGap READ iconGap NOTIFY lookChanged)
    Q_PROPERTY(double backgroundOpacity READ backgroundOpacity NOTIFY lookChanged)
    // O desfoque pedido e possível agora (o efeito Desfoque carregado, fora da economia de energia).
    Q_PROPERTY(bool glassShown READ glassShown NOTIFY lookChanged)
    Q_PROPERTY(int corner READ corner NOTIFY lookChanged)
    Q_PROPERTY(int glassStyle READ glassStyle NOTIFY lookChanged)
    Q_PROPERTY(bool dropActivate READ dropActivate NOTIFY lookChanged)
    Q_PROPERTY(bool bar READ bar NOTIFY lookChanged)
    Q_PROPERTY(bool appMenu READ appMenu NOTIFY lookChanged)
    Q_PROPERTY(bool appMenuWidgets READ appMenuWidgets NOTIFY lookChanged)
    // Os favoritos do menu de apps que estão instalados, na ordem: [{id, name, icon}].
    Q_PROPERTY(QVariantList favoriteApps READ favoriteApps NOTIFY favoritesChanged)
    // Gurim OS: os itens à direita da barra do Gurim 11 (as chaves de kBarItems ligadas, na ordem dela).
    Q_PROPERTY(QStringList barItems READ barItems NOTIFY barItemsChanged)
    Q_PROPERTY(int bottomGap READ bottomGap NOTIFY lookChanged)
    Q_PROPERTY(double maxWidthShare READ maxWidthShare NOTIFY lookChanged)

public:
    // O valor guardado em `dockPinned` enquanto o usuário não mexeu nos fixados: os iniciais.
    static inline const QString kInitialPins = QStringLiteral("*");

    explicit DockModel(QObject *parent = nullptr);

    // Os itens que a barra do Gurim 11 pode mostrar, na ordem em que aparecem.
    static inline const QStringList kBarItems = {
        QStringLiteral("midia"), QStringLiteral("clima"), QStringLiteral("cpu"), QStringLiteral("ram"),
        QStringLiteral("vram"), QStringLiteral("velocidade"), QStringLiteral("rede"), QStringLiteral("som"),
        QStringLiteral("bateria"), QStringLiteral("relogio"), QStringLiteral("bandeja")};
    QStringList barItems() const { return m_barItems; }
    // O valor guardado em `dockBarItems`: chaves separadas por vírgula; as desconhecidas ficam de fora.
    void setBarItemsText(const QString &text);
    // Liga ou desliga um item (o menu de itens da barra); o texto novo vai por barItemsRequested.
    Q_INVOKABLE void toggleBarItem(const QString &key);

    // Gurim OS: a grade de apps. O modo ("auto" ou "categoria") e as pastas do usuário (id → pasta).
    Q_PROPERTY(QString groupMode READ groupMode NOTIFY gridFoldersChanged)
    Q_PROPERTY(int gridFoldersVersion READ gridFoldersVersion NOTIFY gridFoldersChanged)
    QString groupMode() const { return m_groupMode; }
    int gridFoldersVersion() const { return m_gridFoldersVersion; }
    void setGroupMode(const QString &mode);
    // O valor guardado em `gradePastas`: "id\tpasta" por linha.
    void setGridFoldersText(const QString &text);
    Q_INVOKABLE void requestGroupMode(const QString &mode);
    // Põe o app na pasta (vazia: tira de qualquer pasta do usuário).
    Q_INVOKABLE void moveToFolder(const QString &id, const QString &folder);
    // Muda o nome de uma pasta do usuário (vazio: desfaz a pasta).
    Q_INVOKABLE void renameFolder(const QString &folder, const QString &name);
    Q_INVOKABLE QStringList userFolders() const;
    // O menu de um arquivo achado pela busca ("arquivo:<caminho>").
    Q_INVOKABLE void fileCommand(const QString &command, const QString &path);

    bool on() const { return m_on; }
    void setOn(bool on);

    // Todos os apps instalados (DesktopApps); só os fixados que existem entre eles aparecem.
    void setApps(const QList<LauncherApp> &apps);
    // Os fixados guardados, um id de .desktop por linha; kInitialPins: os iniciais (setInitialPins).
    void setPinnedText(const QString &text);
    // Os fixados de quem nunca mexeu neles: os apps padrão do sistema (dock_binding.h).
    void setInitialPins(const QStringList &ids);
    QStringList pinned() const;
    // As janelas dos apps abertos (o script do KWin) e a que está em foco.
    void setWindows(const QList<AppWindow> &windows, const QString &activeId);
    // O script do KWin não respondeu (ainda, ou saiu): nenhuma janela, e as que vierem depois já
    // estavam abertas, não pulam.
    void forgetWindows();
    // "Só os apps da área de trabalho atual": as janelas de outras áreas não contam.
    void setCurrentDesktopOnly(bool only);
    // O botão dos apps no começo da dock: abre a grade de apps em tela cheia.
    void setLauncher(bool shown);
    static inline const QString kLauncher = QStringLiteral("launcher");
    // Os apps instalados cujo nome casa com a busca (sem maiúsculas nem acentos; vazia: todos), em ordem
    // de nome, para a grade: [{id, name, icon}].
    Q_INVOKABLE QVariantList appsMatching(const QString &query) const;
    // Abre o app `id` (a grade).
    Q_INVOKABLE void startApp(const QString &id);
    // A lixeira no fim da dock: à mostra, e com algo dentro (o ícone de cheia).
    void setTrash(bool shown, bool full);
    // O "Esvaziar" do menu dela: já perguntou (o clique seguinte esvazia) e se há o que esvaziar.
    void setTrashState(bool asking, bool canEmpty);
    static inline const QString kTrash = QStringLiteral("trash");

    DockLook look() const { return m_look; }
    void setLook(const DockLook &look);
    void setBlurAvailable(bool available);

    QVariantList items() const;
    int iconSize() const { return m_look.iconSize; }
    int iconGap() const { return m_look.iconGap; }
    bool dots() const { return m_look.dots; }
    int indicator() const { return m_look.indicator; }
    bool labels() const { return m_look.labels; }
    double magnification() const { return std::max(100, m_look.magnification) / 100.0; }
    int magnificationRange() const { return m_look.magnificationRange; }
    double backgroundOpacity() const { return m_look.backgroundOpacity / 100.0; }
    // O KWin desfoca atrás da prateleira; sem isso o vidro fica com o fundo quase liso.
    bool glassShown() const { return m_blurAvailable; }
    int corner() const { return m_look.corner; }
    int glassStyle() const { return m_look.glassStyle; }
    bool dropActivate() const { return m_look.dropActivate; }
    bool bar() const { return m_look.bar; }
    bool appMenu() const { return m_look.appMenu; }
    bool appMenuWidgets() const { return m_look.appMenuWidgets; }
    // Trocar o menu de apps pela grade (e voltar), e mostrar ou não os cartões dele: vale na hora e fica guardado.
    Q_INVOKABLE void requestAppMenu(bool on);
    Q_INVOKABLE void requestAppMenuWidgets(bool on);
    // Os favoritos do menu de apps guardados em `dockMenuFavorites`, um id de .desktop por linha;
    // kInitialPins: os iniciais (os fixados da dock e os apps mais usados que estiverem instalados).
    void setFavoritesText(const QString &text);
    QStringList favorites() const;
    QVariantList favoriteApps() const;
    // Arrastar: o favorito passa à posição `to` entre os que o menu mostra.
    Q_INVOKABLE void moveFavorite(const QString &id, int to);
    Q_INVOKABLE void toggleFavorite(const QString &id);
    int bottomGap() const { return m_look.bottomGap; }
    double maxWidthShare() const { return m_look.maxWidth / 100.0; }

    // Como um app abre (de verdade, DesktopApps::start); falso se não deu para iniciar.
    void setStarter(std::function<bool(const LauncherApp &)> start) { m_start = std::move(start); }
    // Como uma ação do app abre (DesktopApps::startAction).
    void setActionStarter(std::function<bool(const LauncherApp &, const QString &)> start) { m_startAction = std::move(start); }
    // Fixar e desafixar (o menu). O que muda vai a quem guarda por pinsChanged; a primeira mudança de
    // quem nunca mexeu parte dos fixados iniciais.
    void pin(const QString &id);
    void unpin(const QString &id);
    // Arrastar um fixado: ele passa à posição `to` entre os fixados que a dock mostra.
    Q_INVOKABLE void movePin(const QString &id, int to);
    // Arquivos soltos na lixeira da dock: só os locais vão (trashDropRequested).
    Q_INVOKABLE void dropOnTrash(const QList<QUrl> &urls);
    // As janelas do item `id`, pelo título, para a lista que o clique num app com várias mostra:
    // [{id: "window:<id da janela>", text, enabled, stays}]. Escolhida uma, runMenu a traz para a frente.
    Q_INVOKABLE QVariantList windowMenu(const QString &id) const;
    // O item de ícone que representa a janela, para publicar sua geometria ao KWin.
    Q_INVOKABLE QString itemIdForWindow(const QString &windowId) const;
    // O clique no item de posição `index` (a de `items`): o app fechado abre; o aberto vem para a
    // frente; o que já está em foco é minimizado.
    Q_INVOKABLE void click(int index);
    Q_INVOKABLE void activateOpenWindow(int index);
    // O botão do meio: outra janela do app (o app é aberto de novo).
    Q_INVOKABLE void newWindow(int index);
    // O menu do item `id` (o do app, ou kTrash), para o botão direito: [{id, text, enabled, stays}];
    // um `id` vazio é uma linha separadora. `stays`: o menu fica aberto depois do clique.
    Q_INVOKABLE QVariantList menu(const QString &id) const;
    Q_INVOKABLE void runMenu(const QString &id, const QString &entry);
    bool launching() const { return !m_launching.isEmpty(); }
    // Os apps clicados que não abriram no tempo dos pulos de espera são esquecidos: a dock não fica
    // à mostra para sempre por um app que não abre. Chamado por um temporizador; público para os testes.
    void expireLaunches();

signals:
    void onChanged();
    void itemsChanged();
    void lookChanged();
    // O que os cliques pedem ao KWin, pelo id da janela.
    void activateRequested(const QString &windowId);
    void minimizeRequested(const QString &windowId);
    void closeRequested(const QString &windowId);
    // Os fixados mudaram por aqui (menu, arrastar): o texto novo de `dockPinned`.
    void pinsChanged(const QString &text);
    void barItemsChanged();
    void favoritesChanged();
    // O texto novo de `dockMenuFavorites`.
    void favoritesRequested(const QString &text);
    void appMenuRequested(bool on);
    void appMenuWidgetsRequested(bool on);
    void barItemsRequested(const QString &text);
    // O ícone do app `id` pula `groups` grupos de três pulos: enquanto o app clicado abre (muitos, até
    // bounceSettled dizer que abriu) e quando um app abre por fora da dock.
    void bounceRequested(const QString &id, int groups);
    void bounceSettled(const QString &id);
    // O app `id` passou a pedir atenção: o que acontece depende de a dock estar à mostra (DockHiding).
    void attentionRequested(const QString &id);
    // O que os menus mostram mudou.
    void menuChanged();
    // A lixeira: abrir no gerenciador de arquivos; o clique em "Esvaziar" (quem pergunta e esvazia é
    // o RecycleBinModel da ilha principal).
    void trashOpenRequested();
    // Gurim OS: os itens a mais do menu de um app ("desktop", "folder", "shortcut", "edit",
    // "properties", "uninstall"), com o .desktop e o programa dele.
    void appCommandRequested(const QString &command, const QString &desktopPath, const QString &file);
    void gridFoldersChanged();
    void groupModeRequested(const QString &mode);
    void gridFoldersRequested(const QString &text);
    // "Mover para a pasta…": quem pergunta o nome é o aplicativo (kdialog).
    void folderNameRequested(const QString &id);
    void trashEmptyClicked();
    void trashDropRequested(const QList<QUrl> &files);
    void launchingChanged();

private:
    // Um ícone da dock: o app (de um .desktop, ou feito da janela quando nenhum .desktop casa) e as
    // janelas dele que contam.
    struct Entry {
        LauncherApp app;
        bool separator = false;
        QList<AppWindow> windows;
        bool trash = false;
        bool launcher = false;
        bool operator==(const Entry &) const = default;
    };
    QList<Entry> entries() const;
    const LauncherApp *appOf(const AppWindow &window) const;
    // O item `id` entre os que a dock mostra agora; nulo se saiu.
    std::optional<Entry> entryOf(const QString &id) const;
    void setPins(const QStringList &ids);
    template <typename Change> void change(Change apply);

    bool m_on = false;
    QList<LauncherApp> m_apps;
    QString m_pinnedText = kInitialPins;
    QString m_favoritesText = kInitialPins;
    void setFavorites(const QStringList &ids);
    QString m_groupMode = QStringLiteral("auto");
    QHash<QString, QString> m_gridFolders;
    int m_gridFoldersVersion = 0;
    QString gridFoldersText() const;
    QStringList m_barItems;
    QStringList m_initialPins;
    QList<AppWindow> m_windows;
    QString m_activeId;
    bool m_currentDesktopOnly = false;
    bool m_trash = false, m_trashFull = false, m_trashAsking = false, m_trashCanEmpty = false;
    bool m_launcher = false;
    // Os apps clicados que ainda não abriram, e se as janelas já foram relatadas uma vez (os apps que
    // já estavam abertos quando a dock chegou não pulam).
    QStringList m_launching;
    bool m_windowsKnown = false;
    DockLook m_look;
    bool m_blurAvailable = false;
    std::function<bool(const LauncherApp &)> m_start;
    std::function<bool(const LauncherApp &, const QString &)> m_startAction;
    QTimer m_launchTimer;
};
