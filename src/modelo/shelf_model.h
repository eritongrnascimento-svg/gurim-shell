// A prateleira (islandShelf; mod: g_shelf, AddToShelf, PruneShelf e ShelfPanel, 67765-68575):
// os arquivos e pastas soltos na pílula, guardados pelo caminho (não cópias), o mais novo
// primeiro e até o limite escolhido (islandShelfLimit: 5, 10, 20 ou 30; o mais antigo sai), para
// arrastar depois para outro app, como o Yoink do macOS. Quem guarda é o aplicativo
// (lists_binding.h, bindShelf): o texto vem por setText e volta pelo sinal edited.
#pragma once

#include <QObject>
#include <QStringList>
#include <QUrl>
#include <QVariantList>

class ShelfModel : public QObject {
    Q_OBJECT
    // Cada um, o mais novo primeiro: path, name, folder (onde está), folderItem (é pasta), icon
    // (o ícone do tipo no tema) e thumb (a miniatura; vazia sem ela ou com
    // islandFolderThumbnails desligada).
    Q_PROPERTY(QVariantList files READ files NOTIFY changed)
    Q_PROPERTY(int count READ count NOTIFY changed)
    // Copiados ou movidos? (mod: m_asking e m_askRemember, 68564-68568).
    Q_PROPERTY(bool asking READ asking NOTIFY changed)
    Q_PROPERTY(bool askRemember READ askRemember NOTIFY changed)
    // Um arquivo saindo arrastado agora (mod: m_dragging, 68562).
    Q_PROPERTY(bool dragging READ dragging NOTIFY changed)
public:
    using QObject::QObject;

    // Mod: kShelfLimits (27803) e kShelfPathMost (67774).
    static constexpr int kLimits[] = {5, 10, 20, 30};
    static constexpr int kPathMost = 1024;

    // O valor guardado (mod: "shelf", 67788): um caminho por linha.
    void setText(const QString &text);
    QString text() const { return m_paths.join(u'\n'); }
    // islandShelfLimit (um índice de kLimits); um limite menor tira os mais antigos (mod 67806).
    void setLimitChoice(int choice);
    int limit() const;
    // As opções das pastas que valem aqui também: islandFolderThumbnails e islandFolderDrag (0
    // perguntar na primeira vez, 1 copiar, 2 mover, 3 perguntar sempre; mod 43240).
    void setThumbnails(bool on);
    void setThumbnailRoot(const QString &root);
    void setDragChoice(int choice) { m_dragChoice = choice; }

    QVariantList files() const { return m_files; }
    int count() const { return int(m_paths.size()); }
    QStringList paths() const { return m_paths; }
    bool asking() const { return m_asking; }
    bool askRemember() const { return m_askRemember; }
    bool dragging() const { return m_dragging; }

    // Os arquivos soltos (só os locais): à frente, o já guardado vem para a frente; quantos
    // entraram (mod: AddToShelf, 67817).
    Q_INVOKABLE int add(const QList<QUrl> &urls);
    Q_INVOKABLE void remove(const QString &path);
    Q_INVOKABLE void clear();
    // O painel abrindo: os que sumiram do lugar saem e a pergunta fecha (mod: OnOpen, 68035).
    void panelOpened();
    // O clique (não arrasto) abre o arquivo e fecha o painel (mod: OnMouseUp, 68306).
    Q_INVOKABLE void open(const QString &path);
    // Arrastado para fora depois de 6 px (mod: DragOut, 68365): pergunta, ou pede o arrasto.
    Q_INVOKABLE void startDrag(const QString &path);
    // O arrasto acabou com `action` (Qt::DropAction): movido, ou sumido do lugar, sai (68408).
    Q_INVOKABLE void dragDone(int action);
    // A resposta: 1 copiados, 2 movidos (mod 68281-68292).
    Q_INVOKABLE void answer(int choice);
    Q_INVOKABLE void toggleRemember();

signals:
    void changed();
    // A lista mudou aqui: o aplicativo a guarda.
    void edited();
    // Chegaram arquivos soltos: o painel aberto volta ao começo (mod: Refresh(true), 67985).
    void added();
    // O aplicativo começa o arrasto do sistema (QDrag) e devolve o resultado em dragDone.
    void dragRequested(const QString &path, int action);
    // "Lembrar minha escolha": vai para islandFolderDrag (mod: SetIslandPref, 68284).
    void dragChoiceChosen(int choice);
    void openRequested(const QUrl &url);
    void closeRequested();

private:
    void setPaths(const QStringList &paths, bool store);
    void rebuild();

    QStringList m_paths;
    QVariantList m_files;
    int m_limitChoice = 1; // mod: kShelfLimitNormal (27804)
    bool m_thumbnails = true;
    QString m_thumbRoot;
    int m_dragChoice = 0;
    int m_dragOnce = 0;
    bool m_asking = false;
    bool m_askRemember = true;
    bool m_dragging = false;
    QString m_dragPath;
};
