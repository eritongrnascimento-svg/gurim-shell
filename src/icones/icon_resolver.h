// Ícones: resolve o nome de um ícone para uma imagem, conforme o pacote escolhido, a
// pasta do usuário e as trocas de cada ícone; baixa pacotes online sob pedido.
// A tabela (217 ícones do mod em seis grupos, os nomes em cada pacote) é
// catalogo/icones.json; o pacote embutido (Fluent) está em src/icones/fluent.
//
// Ordem de quem dá a imagem: a imagem própria do ícone; o pacote escolhido (emoji, pasta
// do usuário ou pacote baixado); o pacote embutido, para o que o pacote não tem.
// Nada aqui usa a rede antes de choosePack ou fetchPack com um pacote online (a partida pede o
// pacote configurado), ou de fetchWeatherSet.
#pragma once

#include <QColor>
#include <QHash>
#include <QImage>
#include <QJsonObject>
#include <QObject>
#include <QSet>
#include <QUrl>
#include <QVariant>

class QFileSystemWatcher;
class QNetworkAccessManager;

class IconResolver : public QObject {
    Q_OBJECT
    // Muda quando qualquer imagem pode ter mudado: quem desenha se religa a ela.
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    Q_PROPERTY(int pack READ pack NOTIFY changed)
    Q_PROPERTY(QString folder READ folder NOTIFY changed)
    Q_PROPERTY(QVariantList packs READ packs NOTIFY packsChanged)
    Q_PROPERTY(QStringList groups READ groups CONSTANT)
public:
    enum Pack { Emoji = 2, Embedded = 3, Folder = 12 };

    // A pasta de dados da Ilha (~/.local/share/ilha), onde ficam os pacotes baixados.
    static QString defaultDataDir();

    // Sem pasta de dados: só o pacote embutido, nada é baixado nem gravado.
    // `mirror`: outro servidor no lugar do jsDelivr (troca só esquema, máquina e porta dos
    // endereços dos pacotes; os caminhos são os mesmos).
    explicit IconResolver(const QString &dataDir = QString(), const QUrl &mirror = QUrl(),
                          QObject *parent = nullptr);
    ~IconResolver() override;

    int revision() const { return m_revision; }
    int pack() const { return m_pack; }
    QString folder() const { return m_folder; }
    QStringList groups() const;

    // O que as opções guardam: islandIconPack, islandIconFolder, islandIconColors e
    // islandIconFiles (linhas "E701|/caminho" e "E701|#RRGGBB", como no mod).
    void setPack(int pack);
    void setFolder(const QString &folder);
    void setOwnColors(bool own);
    void setOverrides(const QString &text);
    QString overrides() const;
    // Algum ícone tem imagem própria (o fato "customIconFiles" do catálogo).
    bool hasPictures() const { return !m_pictures.isEmpty(); }

    // `icon`: o nome ("wifi"), o código ("E701", "0xE701") ou a constante do mod
    // ("kGlyphPin"). Imagem quadrada de `size` pixels, só a forma, em `color` (ou na cor
    // própria do ícone); emojis e imagens do usuário saem como são com "cores próprias".
    // Ícone desconhecido: imagem nula.
    QImage image(const QString &icon, int size, const QColor &color) const;
    // O endereço da imagem para um Image do Qt Quick; muda quando a imagem muda.
    Q_INVOKABLE QString source(const QString &icon, const QColor &color) const;

    // Os conjuntos só do clima (13 Meteocons, 14 Weather Icons; mod: kWeatherSetMeteocons,
    // 33465): fora da lista de pacotes, baixados uma vez quando pedidos (fetchWeatherSet, só
    // com o clima ligado). A imagem de um ícone do céu num deles: nula se ainda não veio (o
    // emoji fica no lugar, mod: DrawWeatherPicture 34986); os Meteocons nas cores deles.
    void fetchWeatherSet(int set);
    Q_INVOKABLE bool hasWeatherPicture(const QString &icon, int set) const;
    QImage weatherImage(const QString &icon, int set, int size, const QColor &color) const;
    Q_INVOKABLE QString weatherSource(const QString &icon, int set, const QColor &color) const;

    // Os ícones de um grupo, na ordem do mod: [{name, emoji, picture, color, origin}].
    // origin: "picture" (imagem própria), "pack" (do pacote escolhido) ou "embedded".
    Q_INVOKABLE QVariantList icons(const QString &group) const;
    Q_INVOKABLE QVariantMap icon(const QString &icon) const;
    // [{value, name, detail, kind, chosen, downloaded, removable, downloading, failed,
    // progress}], o embutido primeiro. kind: embedded, emoji, online, folder.
    // removable: há arquivos baixados para apagar, mesmo de um download que não terminou.
    QVariantList packs() const;

    // Escolhe o pacote; um online ainda não baixado começa a baixar (só aqui).
    Q_INVOKABLE void choosePack(int pack);
    // Pacote online que ainda não está baixado: pede o download, sem escolhê-lo; os ícones
    // trocam quando chega. Pacote embutido ou já baixado: nada é pedido.
    void fetchPack(int pack);
    // Apaga um pacote baixado; se era o escolhido, volta o embutido.
    Q_INVOKABLE void removePack(int pack);
    Q_INVOKABLE void chooseFolder(const QUrl &folder);
    // A pasta que a Ilha oferece para os ícones do usuário, na pasta de dados
    // (<dados>/meus-icones); criada ao ser pedida. Vazia sem pasta de dados.
    Q_INVOKABLE QUrl ownFolder() const;
    // Grava na pasta do usuário os ícones atuais, um arquivo com o nome de cada ícone; o
    // que já existe lá fica como está (mod: SaveWindowsIcons). Quantos gravou; -1 se falhou.
    Q_INVOKABLE int saveIcons();
    Q_INVOKABLE void openFolder() { if (!m_folder.isEmpty()) emit openFolderRequested(m_folder); }

    Q_INVOKABLE void setPicture(const QString &icon, const QUrl &file);
    Q_INVOKABLE void setColor(const QString &icon, const QColor &color);
    // O "x": o ícone volta a ser o do pacote, sem imagem nem cor próprias.
    Q_INVOKABLE void reset(const QString &icon);

signals:
    void changed();
    // A lista de pacotes mudou (também a cada arquivo de um download, que não muda imagens).
    void packsChanged();
    // Para quem guarda as opções.
    void packChosen(int pack);
    void folderChosen(const QString &folder);
    void overridesChanged(const QString &text);
    void openFolderRequested(const QString &folder);

private:
    struct Download {
        int done = 0, total = 0, failed = 0;
    };
    QJsonObject find(const QString &icon) const;
    QJsonObject packInfo(int pack) const;
    QString packDir(const QJsonObject &pack) const;
    bool downloaded(const QJsonObject &pack) const;
    QString packFile(const QJsonObject &icon) const;
    QString weatherFile(const QString &icon, int set) const;
    QString packEmoji(const QJsonObject &icon) const;
    void scanFolder();
    void startDownload(const QJsonObject &pack);
    void bump();

    QString m_dataDir;
    QUrl m_mirror;
    QJsonObject m_table;
    QHash<QString, QJsonObject> m_byKey; // nome e código, em minúsculas
    int m_pack = Embedded;
    QString m_folder;
    bool m_ownColors = false;
    mutable QHash<QString, int> m_emojiKinds; // emoji → o que a fonte dá (EmojiKind)
    QHash<QString, QString> m_pictures; // código → arquivo
    QHash<QString, QColor> m_colors; // código → cor
    QStringList m_order; // códigos com troca, na ordem em que foram guardados
    QHash<QString, QString> m_folderFiles; // nome ou código em minúsculas → arquivo
    QFileSystemWatcher *m_watcher;
    QNetworkAccessManager *m_network = nullptr;
    QHash<int, Download> m_downloads;
    QSet<int> m_failed;
    int m_revision = 0;
};
