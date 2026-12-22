// Os papéis de parede de uma pasta (islandWallpaper; mod: ListWallpapers, WallpaperPanel e
// Island::ChangeWallpaper e StepWallpaper, 72353-73389 e 111390-111450): as imagens da pasta
// escolhida, em páginas de 4 por 3 no painel aberto pelo item da pílula, com a transição em
// cima; a escolhida, ou a próxima pela roda no item, vira o papel de parede desta tela, uma
// troca de cada vez. Quem troca de verdade é o aplicativo (sinal changeRequested, e changeDone
// quando acaba); a pasta fica guardada por ele (wallpaper_binding.h).
#pragma once

#include <QObject>
#include <QStringList>
#include <QUrl>
#include <QVariantList>

#include <functional>

class WallpapersModel : public QObject {
    Q_OBJECT
    // A pasta do painel e o nome dela (mod: PathFindFileName, 73301); vazia, nenhuma escolhida.
    Q_PROPERTY(QString folder READ folder NOTIFY changed)
    Q_PROPERTY(QString folderName READ folderName NOTIFY changed)
    // Quantas imagens a pasta tem, a página à mostra e quantas há (mod: PageCount, 73053).
    Q_PROPERTY(int count READ count NOTIFY changed)
    Q_PROPERTY(int page READ page NOTIFY changed)
    Q_PROPERTY(int pageCount READ pageCount NOTIFY changed)
    // As da página, cada uma {path, name, thumb}.
    Q_PROPERTY(QVariantList pictures READ pictures NOTIFY changed)
    // Lendo a pasta (mod: m_loading, 73184).
    Q_PROPERTY(bool loading READ loading NOTIFY changed)
    // islandWallpaperTransition: 0 esmaecer, 1 círculo, 2 deslizar, 3 zoom (mod 72370).
    Q_PROPERTY(int transition READ transition NOTIFY changed)

public:
    using QObject::QObject;

    // Mod: kColumns, kRows e kPageSize (73046-73048), kWallpaperMax (72363).
    static constexpr int kColumns = 4;
    static constexpr int kRows = 3;
    static constexpr int kPageSize = kColumns * kRows;
    static constexpr int kMost = 300;
    enum Transition { Fade, Circle, Slide, Zoom, TransitionCount };

    // As imagens de uma pasta, na ordem do gerenciador de arquivos, até kMost (mod:
    // ListWallpapers, 72373).
    static QStringList list(const QString &folder);
    // Os tipos de arquivo aceitos, como filtros ("*.jpg").
    static QStringList types();

    // O valor guardado "wallpaperFolder" (mod 72978) e a opção da transição.
    void setFolder(const QString &folder) { m_stored = folder; }
    QString storedFolder() const { return m_stored; }
    void setTransition(int transition);
    // A pasta das miniaturas freedesktop (como a das pastas); vazia, só as próprias imagens.
    void setThumbnailRoot(const QString &root) { m_thumbRoot = root; }

    QString folder() const { return m_folder; }
    QString folderName() const;
    int count() const { return int(m_paths.size()); }
    int page() const { return m_page; }
    int pageCount() const { return (count() + kPageSize - 1) / kPageSize; }
    QVariantList pictures() const;
    bool loading() const { return m_loading; }
    int transition() const { return m_transition; }
    bool busy() const { return m_busy; }

    // O painel abrindo: lida de novo se a pasta mudou ou não tinha nada (mod: OnOpen, 72975).
    void panelOpened();
    // A roda no painel: a página seguinte (para baixo) ou a anterior (mod: OnWheel, 73008).
    Q_INVOKABLE bool turnPage(int delta);
    // O clique numa imagem da página: o painel fecha e ela entra (mod: OnMouseUp, 73280).
    Q_INVOKABLE void choose(int cell);
    // O clique num botão da transição (mod 73276).
    Q_INVOKABLE void chooseTransition(int transition);
    // O botão "Pasta": o aplicativo abre o seletor e devolve em folderPicked (mod 73258).
    Q_INVOKABLE void pickFolder() { emit pickFolderRequested(); }
    Q_INVOKABLE void folderPicked(const QUrl &folder);
    // A roda no item da pílula: a próxima ou a anterior, a pasta lida na primeira vez (mod:
    // StepWallpaper, 111428).
    Q_INVOKABLE void step(int step);
    // A troca pedida acabou (mod: WM_APP_WALLPAPER_DONE, 118938): a próxima pode vir.
    void changeDone() { m_busy = false; }

signals:
    void changed();
    // Uma imagem entra como papel de parede desta tela, com a transição escolhida.
    void changeRequested(const QString &path, int transition);
    void pickFolderRequested();
    // Para guardar: a pasta escolhida no seletor e a transição escolhida no painel.
    void folderChosen(const QString &folder);
    void transitionChosen(int transition);
    // A roda num item sem imagens: o painel, para escolher a pasta (mod 118927).
    void openPanelRequested();
    void closeRequested();

private:
    struct Picture {
        QString path, thumb;
    };
    // A pasta lida numa thread (uma unidade de rede dormindo demora; mod 72455).
    void read(const QString &folder, std::function<void(const QList<Picture> &)> done);
    void readPanel();
    // Mod: Island::ChangeWallpaper (111392): uma de cada vez.
    void change(const QStringList &paths, int index);

    QString m_stored, m_folder, m_thumbRoot;
    QStringList m_paths;
    QList<Picture> m_pictures;
    int m_page = 0;
    int m_generation = 0;
    bool m_loading = false;
    int m_transition = Circle; // mod: o padrão 1 (121013)
    // A lista da roda, a última escolhida e uma troca em curso (mod: m_wallpapers,
    // m_wallpaperIndex, m_wallpaperListThread e m_wallpaperThread, 74515-74520).
    QStringList m_list;
    int m_index = -1;
    bool m_listing = false;
    bool m_busy = false;
};
