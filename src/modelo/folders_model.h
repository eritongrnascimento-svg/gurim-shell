// As pastas e lugares da ilha (mod: FolderPlace a FoldersPanel, 66311-72351; islandFolders): os
// atalhos fixados pelo usuário (pastas, lugares do Plasma e arquivos favoritos) na primeira
// coluna, e o que há em cada pasta aberta numa coluna ao lado, como as colunas do Finder, até
// três à mostra. Cada pasta é lida numa thread e vigiada enquanto o painel está aberto; a ordem,
// o tipo mostrado e a busca são de cada coluna. O que mexe fora da ilha (abrir, copiar,
// arrastar, escolher pasta) sai por sinais, para o aplicativo fazer e os testes conferirem.
#pragma once

#include <QColor>
#include <QDateTime>
#include <QFileSystemWatcher>
#include <QImage>
#include <QHash>
#include <QLocale>
#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <QVariantList>

#include <atomic>
#include <functional>
#include <memory>

// Também da prateleira (shelf_model.cpp): a miniatura de `path` no cache freedesktop, na
// primeira das `flavors` que diz ser dele nesta data; e se o próprio Qt abre a foto.
QString cachedThumbnail(const QString &root, const QString &path, qint64 modifiedSecs, const QStringList &flavors);
bool qtReadsImage(const QString &name);

class FoldersModel : public QObject {
    Q_OBJECT
    // As colunas, cada uma {path, items, loading, loadingSlow, sort, descending, mixed, filter,
    // menu, lookPin, opened, top, serial, arrivals, dropped}; os itens {kind, name, path, pinned,
    // info, icon, glyph, color, thumb, big, navigable, favorite}.
    Q_PROPERTY(QVariantList columns READ columns NOTIFY changed)
    // Onde os arquivos arrastados sobre o painel cairiam (mod: m_dropSpot, 71096): a coluna e a
    // linha, ou a linha -3, a pasta da própria coluna; -1 em nenhum lugar.
    Q_PROPERTY(int dropColumn READ dropColumn NOTIFY changed)
    Q_PROPERTY(int dropRow READ dropRow NOTIFY changed)
    // A primeira coluna à mostra (até três; mod: kShownColumns, 70078).
    Q_PROPERTY(int first READ first NOTIFY changed)
    Q_PROPERTY(QString search READ search WRITE setSearch NOTIFY changed)
    Q_PROPERTY(bool searchShown READ searchShown NOTIFY changed)
    // A pergunta dos arquivos arrastados para fora (mod: m_asking, 71066).
    Q_PROPERTY(bool asking READ asking NOTIFY changed)
    Q_PROPERTY(bool askRemember READ askRemember NOTIFY changed)
    // Um arquivo sendo arrastado para fora (a superfície deixa passar o mouse fora do painel).
    Q_PROPERTY(bool dragging READ dragging NOTIFY changed)
    Q_PROPERTY(bool thumbnails READ thumbnails NOTIFY changed)
    // O arquivo ou caminho acabado de copiar e o botão usado (mod: m_copiedPath, 71049).
    Q_PROPERTY(QString copiedPath READ copiedPath NOTIFY changed)
    Q_PROPERTY(QString copiedButton READ copiedButton NOTIFY changed)

public:
    enum Kind { File, Folder, Drive, Place, PlaceToPin, AddFolder, Places, More };
    Q_ENUM(Kind)
    enum Filter { All, Folders, Pictures, Videos, Documents, Music, Compressed, Other, FilterCount };
    enum Sort { Name, Date, Type, Size, SortCount };

    // Mod: FolderOrder e FolderOrderValue (66441-66462), guardada em folderOrder.
    struct Order {
        int sort = Name;
        bool descending = false;
        bool mixed = false;
        bool operator==(const Order &) const = default;
        int value() const { return sort | (descending ? 0x10 : 0) | (mixed ? 0x20 : 0); }
        static Order of(int value);
    };

    struct Entry {
        int kind = File;
        QString name;
        // Um caminho, o token de um lugar ou o endereço de um lugar do Plasma.
        QString path;
        bool pinned = false;
        qint64 modified = 0; // ms desde a época
        qint64 size = 0;
        QString date, sizeText, type, mime;
        int filter = Other;
        int glyph = 0;
        int color = -1;
        QString thumb, big;
    };

    explicit FoldersModel(QObject *parent = nullptr);
    ~FoldersModel() override;

    // As fontes do sistema, trocadas nos testes: as pastas conhecidas (desktop, documents...),
    // o arquivo dos lugares do Dolphin, a pasta das miniaturas e as unidades do "Este computador".
    void setKnownFolders(const QHash<QString, QString> &folders) { m_known = folders; }
    void setPlacesFile(const QString &file) { m_placesFile = file; }
    void setThumbnailRoot(const QString &root) { m_thumbRoot = root; }
    using Volumes = std::function<QList<std::pair<QString, QString>>()>; // {nome, raiz}
    void setVolumes(Volumes volumes) { m_volumes = std::move(volumes); }
    // Os ocultos numa pasta (mod: SSF_SHOWALLOBJECTS, 67374): perguntado a cada leitura, na
    // thread dela.
    using HiddenShown = std::function<bool(const QString &folder)>;
    void setShowHidden(HiddenShown shown) { m_showHidden = std::move(shown); }
    // As teclas seguras agora (IslandModel::heldModifiers): Ctrl copia e Shift move ao soltar.
    void setModifiers(std::function<Qt::KeyboardModifiers()> held) { m_modifiers = std::move(held); }
    void setLocale(const QLocale &locale) { m_locale = locale; }
    void setToday(const QDate &today) { m_today = today; }

    // As opções: islandFolderThumbnails e islandFolderDrag (0 perguntar na primeira vez, 1
    // copiar, 2 mover, 3 perguntar sempre).
    void setThumbnails(bool on);
    void setDragChoice(int choice) { m_dragChoice = choice; }
    // O que fica guardado: folderPins, folderLooks e folderOrder (mod 67551-67762, 66448).
    void setPinsText(const QString &text);
    void setLooksText(const QString &text);
    void setOrderValue(int value) { m_order = Order::of(value); }
    QString pinsText() const;

    // O painel abriu ou fechou (mod: OnOpen e OnClose, 69350-69387).
    void setShown(bool shown);

    QVariantList columns() const;
    int first() const { return m_first; }
    QString search() const { return m_search; }
    void setSearch(const QString &text);
    bool searchShown() const { return m_columns.size() > 1 && m_columns.last().lookPin.isEmpty(); }
    bool asking() const { return m_asking; }
    bool askRemember() const { return m_askRemember; }
    bool dragging() const { return m_dragging; }
    bool thumbnails() const { return m_thumbnails; }
    QString copiedPath() const { return m_copiedPath; }
    QString copiedButton() const { return m_copiedButton; }

    // O clique numa linha (mod: OnMouseUp, 71330): `button` "" a linha, "remove", "pin", "edit",
    // "copyFile", "copyPath"; a linha -2 é "Abrir no gerenciador de arquivos".
    Q_INVOKABLE void activate(int column, int row, const QString &button = QString());
    // Voltar: a última coluna sai (mod 71403).
    Q_INVOKABLE void back();
    // O menu da ordem e a direção (mod 71433-71478): `k` a linha do menu (menuRows).
    Q_INVOKABLE void toggleMenu(int column);
    Q_INVOKABLE void closeMenus();
    Q_INVOKABLE void switchDirection(int column);
    Q_INVOKABLE void chooseMenu(int column, int k);
    Q_INVOKABLE QVariantList menuRows() const;
    // A roda: `steps` linhas, com `shown` linhas à mostra (mod: OnWheel, 69653).
    Q_INVOKABLE bool scroll(int column, int steps, int shown);
    // Um fixado arrastado para outra posição (mod 71358).
    Q_INVOKABLE void movePin(int from, int to);
    // Arrastado para fora depois de 6 px (mod: StartFileDrag, 69784): pergunta, ou pede o arrasto.
    Q_INVOKABLE void startDrag(int column, int row);
    Q_INVOKABLE void dragDone();
    // A pergunta: 1 copiar, 2 mover (mod 71333-71352).
    Q_INVOKABLE void answer(int choice);
    Q_INVOKABLE void toggleRemember();
    // A pasta escolhida em "Adicionar pasta" (mod: WM_APP_FOLDER_PICKED, 71280).
    Q_INVOKABLE void addPin(const QUrl &folder);
    // O ícone e a cor de um fixado (mod: SetLook, 70576): glyph 0 o de sempre, color -1 nenhuma.
    Q_INVOKABLE void setLook(const QString &pin, int glyph, int color);
    Q_INVOKABLE QVariantMap lookOf(const QString &pin) const;
    // "Outra cor": o aplicativo abre o seletor, fora do painel, e devolve em setLook (mod 71497).
    Q_INVOKABLE void pickColor(const QString &pin, const QColor &start) { emit pickColorRequested(pin, start); }
    Q_INVOKABLE void closeLook();
    Q_INVOKABLE QVariantList lookGlyphs() const;
    Q_INVOKABLE QVariantList lookColors() const;
    // A seta da ordem: quem vem primeiro e por quê (mod: OrderWay, 70690; 71918).
    Q_INVOKABLE QString orderWay(int column) const;
    Q_INVOKABLE QString orderBy(int column) const;
    // A visibilidade das linhas, para a roda e para trazer a aberta à vista.
    Q_INVOKABLE void setVisibleRows(int rows) { m_visibleRows = qMax(1, rows); }

    // Arquivos arrastados sobre o painel (mod: DragOverAt, DragGone e DropAt, 69498-69590): na
    // coluna `column`, na linha `row` dela (fora das linhas: a pasta da coluna). Devolvem o que
    // fariam lá (Qt::CopyAction, Qt::MoveAction ou 0), dentre `actions`, as que o arrasto permite.
    Q_INVOKABLE int filesOver(int column, int row, const QList<QUrl> &urls, int actions);
    Q_INVOKABLE void filesGone();
    Q_INVOKABLE int dropFiles(const QList<QUrl> &urls, int actions);
    bool filesOverNow() const { return m_filesOver; }
    int dropColumn() const { return m_dropColumn; }
    int dropRow() const { return m_dropRow; }
    // Ctrl+Z no painel: desfaz o último soltar (o mod deixa isso ao Explorador, 66894).
    Q_INVOKABLE void undo() { emit undoRequested(); }
    // A miniatura feita de um arquivo pedido em thumbnailsWanted (mod: ThumbnailCache::Take, 67094).
    void setThumbnail(const QString &path, const QImage &image);

signals:
    void changed();
    void openRequested(const QUrl &url);
    void runRequested(const QStringList &command);
    void copyFileRequested(const QString &path);
    void copyTextRequested(const QString &text);
    void pickFolderRequested();
    void pickColorRequested(const QString &pin, const QColor &start);
    // O arquivo arrastado para fora: Qt::CopyAction ou Qt::MoveAction (mod 69825).
    void dragRequested(const QString &path, int action);
    void dragChoiceChosen(int choice);
    void pinsChosen(const QString &text);
    void looksChosen(const QString &text);
    void orderChosen(int value);
    // Um aviso curto na ilha (mod: ShowIslandNotice, 70540 e 71569).
    void noticeRequested(const QString &title, const QString &text);
    void closeRequested();
    // Os arquivos soltos em `folder`, a copiar ou mover (mod: FolderDropTargetOf, 66893).
    void dropRequested(const QList<QUrl> &urls, const QUrl &folder, int action);
    void undoRequested();
    // Os arquivos deixaram o painel, soltos nele ou não (mod: CloseIfDragLeft, 69314).
    void dragLeft(bool dropped);
    // As miniaturas a fazer: as das linhas à mostra sem uma no cache (mod: ThumbnailCache::Get,
    // 67062); e as pedidas que não interessam mais (o painel fechou).
    void thumbnailsWanted(const QStringList &paths);
    void thumbnailsCancelled();

private:
    struct Column {
        QString path;
        QList<Entry> items, all;
        bool loading = false;
        qint64 loadingSince = 0;
        Order order;
        int filter = All;
        int readFilter = All;
        bool menu = false;
        QString lookPin;
        bool changed = false, reading = false, readAgain = false;
        int opened = -1;
        int top = 0;
        int serial = 0;
        // As linhas que chegaram na última leitura ou busca, e o número dessa chegada.
        QStringList arrivals;
        int arrivalsSerial = 0;
        // Os arquivos soltos que já apareceram nela: o caminho e o número de quando (mod:
        // DroppedLit, 70380).
        QVariantMap dropped;
    };
    struct Dropped {
        QString folder, name;
        qint64 at = 0;
    };
    struct Look {
        QString pin;
        int glyph = 0;
        int color = -1;
    };
    struct Job;

    void loadPins();
    void savePins();
    void reloadPinsKeepingColumns();
    void applyLooks(Column &pins) const;
    void saveLooks();
    void applySearch();
    void openColumn(int column, int row);
    void addColumn(Column column);
    Column readColumn(const QString &path, int index);
    void reloadColumn(int index);
    void read(int index, bool quiet);
    void received(const std::shared_ptr<Job> &job);
    void findOpened(int index, bool scroll);
    void reorder(int index, const Order &order, int filter);
    void watchColumns();
    void folderChanged(const QString &path);
    bool navigable(int column, int row) const;
    QString itemPath(const Entry &item) const;
    const Entry *itemAt(int column, int row) const;
    void toggleFavorite(const QString &path);
    bool isFavorite(const QString &path) const;
    bool checkFavorites(const QString &folder);
    void openPath(const QString &path);
    void resetFirst() { m_first = qMax<int>(0, m_columns.size() - 3); }
    void emitChanged();
    QString dropFolderAt(int column, int row, const QList<QUrl> &urls, int *spot) const;
    int dropAction(const QList<QUrl> &urls, const QString &folder, int actions) const;
    void endDropHover();
    void revealDropped(int index);
    void askThumbnails(int index);
    QVariantMap entryMap(const Entry &item, int column, int row) const;

    QHash<QString, QString> m_known;
    QString m_placesFile, m_thumbRoot;
    Volumes m_volumes;
    HiddenShown m_showHidden;
    QLocale m_locale;
    QDate m_today;
    bool m_thumbnails = true;
    int m_dragChoice = 0;
    QString m_pinsText, m_looksText;
    bool m_pinsLoaded = false;
    Order m_order;
    QStringList m_pins, m_hiddenPins;
    QList<Look> m_looks;
    QList<Column> m_columns;
    int m_first = 0;
    int m_generation = 0;
    int m_serial = 0;
    int m_visibleRows = 12;
    QString m_search;
    bool m_shown = false;
    bool m_asking = false;
    bool m_askRemember = true;
    int m_dragOnce = 0;
    bool m_dragging = false;
    QString m_copiedPath, m_copiedButton;
    QTimer m_copiedTimer;
    std::function<Qt::KeyboardModifiers()> m_modifiers;
    // O soltar (mod 71089-71111): a pasta e o lugar sob os arquivos, a pasta que abre depois de
    // kFolderOpenMs, o arquivo que saiu do próprio painel e os soltos ainda não vistos.
    int m_dropColumn = -1, m_dropRow = -1;
    QString m_dropFolder;
    bool m_filesOver = false;
    QTimer m_dropOpenTimer;
    QString m_dragOut;
    QList<Dropped> m_dropped;
    // As miniaturas pedidas (o caminho e a data do arquivo) e as feitas, como imagem em data: URL.
    QHash<QString, qint64> m_thumbAsked;
    QHash<QString, QString> m_made;
    QTimer m_madeTimer;
    QFileSystemWatcher *m_watcher = nullptr;
    QStringList m_watched;
    QTimer m_changeTimer;
    std::shared_ptr<std::atomic<bool>> m_stop = std::make_shared<std::atomic<bool>>(false);
};
