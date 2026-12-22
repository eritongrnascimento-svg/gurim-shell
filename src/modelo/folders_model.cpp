#include "folders_model.h"

#include <QStandardPaths>
#include <QBuffer>
#include <QCollator>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QIcon>
#include <QImage>
#include <QImageReader>
#include <QtEndian>
#include <QMimeDatabase>
#include <QStorageInfo>
#include <QThreadPool>
#include <QXmlStreamReader>

#include <algorithm>
#include <iterator>

namespace {
const QString kPlacePrefix = QStringLiteral("place:");
const QString kFilePrefix = QStringLiteral("file:");
const QString kUrlPrefix = QStringLiteral("url:");
const QString kRunPrefix = QStringLiteral("run:");
const QString kThisPc = QStringLiteral("place:thispc");
constexpr int kListMax = 200;       // mod: kFolderListMax (66617)
constexpr int kReadMax = 50000;     // mod: kFolderReadMax (66618)
constexpr int kMostFavorites = 40;  // mod: kMostFavoriteFiles (66384)
constexpr int kChangeMs = 300;      // mod: kFolderChangeMs (71087)
constexpr int kCopiedMs = 1500;     // mod: kCopiedMs (71052)
constexpr int kFolderOpenMs = 600;  // mod: kFolderOpenMs (67291)
constexpr int kLookMost = 1000;

// Os lugares do mod (kFolderPlaces, 66329-66379) com par no Plasma: as pastas do usuário (pelas
// pastas conhecidas, que seguem a escolha dele), "Este computador" (as unidades montadas), a
// lixeira e as páginas das Configurações do sistema e do Discover. Ficam de fora o Painel de
// Controle, Programas e Recursos e Conexões de rede: no Plasma são as mesmas Configurações,
// Aplicativos instalados e Rede já listados.
struct PlaceInfo {
    const char *token;
    const char *open; // nulo: a pasta conhecida de mesmo nome, navegável
    int glyph;
    const char *name;
};
constexpr PlaceInfo kPlaces[] = {
    {"desktop", nullptr, 0xE7F4, QT_TRANSLATE_NOOP("FoldersModel", "Área de Trabalho")},
    {"documents", nullptr, 0xE8A5, QT_TRANSLATE_NOOP("FoldersModel", "Documentos")},
    {"downloads", nullptr, 0xE896, QT_TRANSLATE_NOOP("FoldersModel", "Downloads")},
    {"pictures", nullptr, 0xE91B, QT_TRANSLATE_NOOP("FoldersModel", "Imagens")},
    {"music", nullptr, 0xE8D6, QT_TRANSLATE_NOOP("FoldersModel", "Músicas")},
    {"videos", nullptr, 0xE714, QT_TRANSLATE_NOOP("FoldersModel", "Vídeos")},
    {"home", nullptr, 0xE80F, QT_TRANSLATE_NOOP("FoldersModel", "Pasta pessoal")},
    {"thispc", "place:thispc", 0xE7F8, QT_TRANSLATE_NOOP("FoldersModel", "Este computador")},
    {"recycle", "trash:/", 0xE74D, QT_TRANSLATE_NOOP("FoldersModel", "Lixeira")},
    {"settings", "run:systemsettings", 0xE713, QT_TRANSLATE_NOOP("FoldersModel", "Configurações do sistema")},
    {"network", "run:systemsettings kcm_networkmanagement", 0xE701, QT_TRANSLATE_NOOP("FoldersModel", "Rede e internet")},
    {"bluetooth", "run:systemsettings kcm_bluetooth", 0xE702, QT_TRANSLATE_NOOP("FoldersModel", "Bluetooth e dispositivos")},
    {"display", "run:systemsettings kcm_kscreen", 0xE7F4, QT_TRANSLATE_NOOP("FoldersModel", "Tela")},
    {"sound", "run:systemsettings kcm_pulseaudio", 0xE767, QT_TRANSLATE_NOOP("FoldersModel", "Som")},
    {"personalization", "run:systemsettings kcm_lookandfeel", 0xE771, QT_TRANSLATE_NOOP("FoldersModel", "Personalização")},
    {"apps", "run:plasma-discover --mode Installed", 0xE71D, QT_TRANSLATE_NOOP("FoldersModel", "Aplicativos instalados")},
    {"update", "run:plasma-discover --mode Update", 0xE895, QT_TRANSLATE_NOOP("FoldersModel", "Atualizações")},
    {"devices", "run:kinfocenter", 0xE772, QT_TRANSLATE_NOOP("FoldersModel", "Informações do sistema")},
    {"power", "run:systemsettings kcm_powerdevilprofilesconfig", 0xE7E8, QT_TRANSLATE_NOOP("FoldersModel", "Opções de energia")},
};

const PlaceInfo *findPlace(const QString &token)
{
    for (const PlaceInfo &place : kPlaces)
        if (token == QLatin1String(place.token))
            return &place;
    return nullptr;
}

QString tr(const char *text) { return QCoreApplication::translate("FoldersModel", text); }

// Os nomes dos lugares de sistema do Dolphin, que o arquivo guarda em inglês (o Dolphin os
// traduz ao mostrar).
QString placeTitle(const QString &title)
{
    static const QHash<QString, const char *> names{
        {QStringLiteral("Network"), QT_TRANSLATE_NOOP("FoldersModel", "Rede")},
        {QStringLiteral("Root"), QT_TRANSLATE_NOOP("FoldersModel", "Raiz")},
        {QStringLiteral("Recent Files"), QT_TRANSLATE_NOOP("FoldersModel", "Arquivos recentes")},
        {QStringLiteral("Recent Locations"), QT_TRANSLATE_NOOP("FoldersModel", "Locais recentes")},
    };
    const char *name = names.value(title);
    return name ? tr(name) : title;
}

// Mod: kFolderLookGlyphs e kFolderLookColors (67697-67707).
constexpr int kLookGlyphs[] = {
    0xE8B7, 0xE838, 0xE8F4, 0xE8F1, 0xE8A5, 0xE7C3, 0xE91B, 0xE8B9, 0xE714, 0xE722, 0xE8D6, 0xE720, 0xE7F6, 0xE896,
    0xE80F, 0xE7F4, 0xE7F8, 0xEDA2, 0xE88E, 0xE753, 0xE734, 0xEB51, 0xE8EC, 0xE7C1, 0xE943, 0xE7FC, 0xEA86, 0xE945,
    0xE77B, 0xE716, 0xE715, 0xE774, 0xE7BE, 0xE719, 0xE821, 0xE825, 0xE787, 0xE81C, 0xE72E, 0xE713,
};
constexpr int kLookColors[] = {0xFF453A, 0xFF9F0A, 0xFFD60A, 0x30D158, 0x64D2FF,
                               0x0A84FF, 0x5E5CE6, 0xBF5AF2, 0xFF375F, 0xAC8E68};

// Mod: FolderFilterOf (66488): pela extensão; as outras pelo tipo MIME.
int filterOf(const QString &name, const QMimeType &mime)
{
    static const std::pair<int, const char *> kinds[] = {
        {FoldersModel::Pictures, ".jpg.jpeg.jfif.png.gif.bmp.webp.heic.heif.avif.tif.tiff.ico.svg.raw.dng.cr2.nef.arw.psd."},
        {FoldersModel::Videos, ".mp4.mkv.avi.mov.wmv.webm.flv.m4v.mpg.mpeg.3gp.ts.mts.m2ts."},
        {FoldersModel::Music, ".mp3.wav.flac.aac.ogg.oga.m4a.wma.opus.mid.midi.aiff."},
        {FoldersModel::Documents, ".pdf.doc.docx.xls.xlsx.ppt.pptx.odt.ods.odp.rtf.txt.md.csv.epub.xps.one."},
        {FoldersModel::Compressed, ".zip.rar.7z.tar.gz.tgz.bz2.xz.zst.cab.iso."},
    };
    const qsizetype dot = name.lastIndexOf(u'.');
    if (dot > 0 && dot < name.size() - 1) {
        const QByteArray key = name.mid(dot).toLower().toUtf8() + '.';
        for (const auto &[filter, list] : kinds)
            if (QByteArray(list).contains(key))
                return filter;
    }
    const QString type = mime.name();
    if (type.startsWith(QLatin1String("image/")))
        return FoldersModel::Pictures;
    if (type.startsWith(QLatin1String("video/")))
        return FoldersModel::Videos;
    if (type.startsWith(QLatin1String("audio/")))
        return FoldersModel::Music;
    if (type.startsWith(QLatin1String("text/")))
        return FoldersModel::Documents;
    if (mime.inherits(QStringLiteral("application/x-archive")) || mime.inherits(QStringLiteral("application/zip"))
        || mime.inherits(QStringLiteral("application/x-compressed-tar")))
        return FoldersModel::Compressed;
    return FoldersModel::Other;
}

// Mod: FolderFilterShows (66536).
bool filterShows(int filter, const FoldersModel::Entry &item)
{
    if (filter == FoldersModel::All || (item.kind != FoldersModel::File && item.kind != FoldersModel::Folder))
        return true;
    return item.filter == filter;
}

// Mod: SortFolderItems (66569): as pastas primeiro (por último ao contrário) ou junto com os
// arquivos; o resto (unidades, "Mais...") como estava; empate: pelo nome.
void sortItems(QList<FoldersModel::Entry> &items, const FoldersModel::Order &order)
{
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    auto group = [&](const FoldersModel::Entry &item) {
        return item.kind == FoldersModel::Folder ? (order.mixed ? 1 : 0) : item.kind == FoldersModel::File ? 1 : 2;
    };
    std::stable_sort(items.begin(), items.end(), [&](const FoldersModel::Entry &a, const FoldersModel::Entry &b) {
        const int ga = group(a), gb = group(b);
        if (ga != gb)
            return ga == 2 || gb == 2 || !order.descending ? ga < gb : ga > gb;
        if (ga == 2)
            return false;
        int key = 0;
        switch (order.sort) {
        case FoldersModel::Date: key = a.modified < b.modified ? -1 : a.modified > b.modified ? 1 : 0; break;
        case FoldersModel::Type: key = collator.compare(a.type, b.type); break;
        case FoldersModel::Size: key = a.size < b.size ? -1 : a.size > b.size ? 1 : 0; break;
        default: key = collator.compare(a.name, b.name); break;
        }
        if (key == 0)
            return order.sort != FoldersModel::Name && collator.compare(a.name, b.name) < 0;
        return order.descending ? key > 0 : key < 0;
    });
}

// Os textos (tEXt, zTXt e iTXt) de um PNG, lidos dos pedaços dele sem abrir a imagem. (O QImageReader
// parte as chaves no ":", e as das miniaturas são "Thumb::URI" e "Thumb::MTime".)
QHash<QByteArray, QByteArray> pngTexts(const QString &file)
{
    QHash<QByteArray, QByteArray> texts;
    QFile in(file);
    if (!in.open(QIODevice::ReadOnly) || in.read(8) != QByteArray("\x89PNG\r\n\x1a\n", 8))
        return texts;
    while (true) {
        const QByteArray head = in.read(8);
        if (head.size() < 8)
            break;
        const quint32 length = qFromBigEndian<quint32>(head.constData());
        const QByteArray type = head.mid(4);
        if (type == "IEND" || length > 1 << 20)
            break;
        if (type == "tEXt" || type == "zTXt" || type == "iTXt") {
            const QByteArray data = in.read(length);
            in.skip(4);
            const qsizetype zero = data.indexOf('\0');
            if (zero <= 0)
                continue;
            QByteArray text = data.mid(zero + 1);
            bool compressed = type == "zTXt";
            if (type == "zTXt") {
                text = text.mid(1); // o método, sempre 0 (zlib)
            } else if (type == "iTXt") {
                // A marca de comprimido, o método, a língua e a chave traduzida.
                compressed = !text.isEmpty() && text.at(0) == 1;
                const qsizetype language = text.indexOf('\0', 2);
                const qsizetype translated = language < 0 ? -1 : text.indexOf('\0', language + 1);
                if (translated < 0)
                    continue;
                text = text.mid(translated + 1);
            }
            if (compressed) {
                // O qUncompress quer o tamanho na frente; 4 KB basta para começar.
                QByteArray sized(4, '\0');
                qToBigEndian<quint32>(4096, sized.data());
                text = qUncompress(sized + text);
            }
            texts.insert(data.left(zero), text);
        } else if (!in.skip(qint64(length) + 4)) {
            break;
        }
    }
    return texts;
}

} // namespace

// A miniatura de um arquivo no cache freedesktop (a do Dolphin e das outras apps), aceita só
// se ela diz ser deste arquivo nesta data (Thumb::URI e Thumb::MTime).
QString cachedThumbnail(const QString &root, const QString &path, qint64 modifiedSecs, const QStringList &flavors)
{
    const QByteArray uri = QUrl::fromLocalFile(path).toEncoded();
    const QString name = QString::fromLatin1(QCryptographicHash::hash(uri, QCryptographicHash::Md5).toHex()) + QLatin1String(".png");
    for (const QString &flavor : flavors) {
        const QString file = root + u'/' + flavor + u'/' + name;
        if (!QFileInfo::exists(file))
            continue;
        const QHash<QByteArray, QByteArray> texts = pngTexts(file);
        if (texts.value("Thumb::URI") == uri && texts.value("Thumb::MTime") == QByteArray::number(modifiedSecs))
            return file;
    }
    return {};
}

// Quem lê pastas (QImageReader): as fotos que o próprio Qt abre, em segundo plano.
bool qtReadsImage(const QString &name)
{
    static const QList<QByteArray> formats = QImageReader::supportedImageFormats();
    const qsizetype dot = name.lastIndexOf(u'.');
    return dot > 0 && formats.contains(name.mid(dot + 1).toLower().toLatin1());
}

namespace {

// Uma miniatura: um arquivo, ou a feita pelo KIO, já como data: URL.
QUrl imageUrl(const QString &image)
{
    return image.isEmpty() ? QUrl() : image.startsWith(QLatin1String("data:")) ? QUrl(image) : QUrl::fromLocalFile(image);
}

QString fold(const QString &text)
{
    QString out;
    for (const QChar c : text.normalized(QString::NormalizationForm_D))
        if (c.category() != QChar::Mark_NonSpacing)
            out += c;
    return out.toCaseFolded();
}

// Mod: MatchesSearch: todas as palavras, sem caixa nem acentos.
bool matches(const QString &text, const QString &query)
{
    const QString hay = fold(text);
    for (const QString &word : fold(query).split(u' ', Qt::SkipEmptyParts))
        if (!hay.contains(word))
            return false;
    return true;
}

bool cut(const QList<FoldersModel::Entry> &items) { return !items.isEmpty() && items.last().kind == FoldersModel::More; }

QString folderKey(QString path)
{
    while (path.size() > 1 && path.endsWith(u'/'))
        path.chop(1);
    return path;
}

// Mod: FavoriteFilePlace (67593): lá; sumiu (apagado, movido); ou numa unidade que não está
// montada agora (guardado, sem aparecer, até ela voltar).
enum class Favorite { Here, Gone, Away };
Favorite favoritePlace(const QString &path)
{
    if (QFileInfo::exists(path))
        return Favorite::Here;
    for (const QString &mounts : {QStringLiteral("/run/media/"), QStringLiteral("/media/"), QStringLiteral("/mnt/")}) {
        if (!path.startsWith(mounts))
            continue;
        // /run/media/<usuário>/<unidade>/..., /media/<unidade>/... ou /mnt/<unidade>/...
        const int depth = mounts == QLatin1String("/run/media/") ? 2 : 1;
        const QStringList parts = path.mid(mounts.size()).split(u'/');
        if (parts.size() > depth && !QFileInfo::exists(mounts + parts.mid(0, depth).join(u'/')))
            return Favorite::Away;
    }
    return Favorite::Gone;
}
} // namespace

FoldersModel::Order FoldersModel::Order::of(int value)
{
    Order order;
    if ((value & 0xF) < SortCount)
        order.sort = value & 0xF;
    order.descending = value & 0x10;
    order.mixed = value & 0x20;
    return order;
}

struct FoldersModel::Job {
    QString path;
    int column = 0;
    int generation = 0;
    Order order;
    int filter = All;
    bool quiet = false;
    int filtered = All;
    HiddenShown showHidden;
    bool thumbnails = false;
    QString thumbRoot;
    Volumes volumes;
    std::shared_ptr<std::atomic<bool>> stop;
    QList<Entry> items;

    // Mod: FolderListThreadProc (67346): o que há na pasta, ou as unidades do "Este computador".
    void run()
    {
        if (path == kThisPc) {
            const auto volumesNow = volumes ? volumes() : QList<std::pair<QString, QString>>();
            for (const auto &[name, root] : volumesNow)
                items.append({Drive, name, root});
            return;
        }
        QDir::Filters filters = QDir::AllEntries | QDir::NoDotAndDotDot | QDir::System;
        if (showHidden && showHidden(path))
            filters |= QDir::Hidden;
        QDirIterator it(path, filters);
        QList<Entry> folders, files;
        bool more = false;
        const QMimeDatabase mimes;
        while (it.hasNext()) {
            it.next();
            const qsizetype count = folders.size() + files.size();
            if (count >= kReadMax) {
                more = true;
                break;
            }
            if (count % 256 == 255 && stop && *stop)
                break;
            const QFileInfo info = it.fileInfo();
            const bool isFolder = info.isDir();
            Entry entry{isFolder ? Folder : File, info.fileName(), info.absoluteFilePath()};
            entry.modified = info.lastModified().toMSecsSinceEpoch();
            if (isFolder) {
                entry.filter = Folders;
                entry.mime = QStringLiteral("inode/directory");
                entry.type = tr("Pasta");
            } else {
                entry.size = info.size();
                const QMimeType mime = mimes.mimeTypeForFile(info, QMimeDatabase::MatchExtension);
                entry.mime = mime.name();
                entry.type = mime.comment();
                entry.filter = filterOf(entry.name, mime);
            }
            (isFolder ? folders : files).append(entry);
        }
        if (stop && *stop)
            return;
        items = folders + files;
        sortItems(items, order);
        // Mod 67444-67463: demais para a coluna, os primeiros do tipo mostrado.
        if (items.size() > kListMax && filter != All) {
            items.removeIf([this](const Entry &item) { return !filterShows(filter, item); });
            filtered = filter;
        }
        if (items.size() > kListMax) {
            items.resize(kListMax);
            more = true;
        }
        // As miniaturas dos que ficam (mod: ThumbnailCache, 67062): a do cache, ou a própria
        // foto, lida depois em segundo plano pela imagem.
        if (thumbnails) {
            for (Entry &item : items) {
                if (item.kind != File)
                    continue;
                const qint64 secs = item.modified / 1000;
                const bool photo = qtReadsImage(item.name);
                const QString normal = cachedThumbnail(thumbRoot, item.path, secs, {QStringLiteral("normal"), QStringLiteral("large")});
                const QString large = cachedThumbnail(thumbRoot, item.path, secs, {QStringLiteral("large"), QStringLiteral("x-large")});
                item.thumb = !normal.isEmpty() ? normal : photo ? item.path : QString();
                item.big = !large.isEmpty() ? large : photo ? item.path : item.thumb;
            }
        }
        if (more)
            items.append({More, tr("Mais no gerenciador de arquivos"), path});
    }
};

FoldersModel::FoldersModel(QObject *parent)
    : QObject(parent)
{
    m_copiedTimer.setSingleShot(true);
    m_copiedTimer.setInterval(kCopiedMs);
    connect(&m_copiedTimer, &QTimer::timeout, this, [this] {
        m_copiedPath.clear();
        m_copiedButton.clear();
        emitChanged();
    });
    m_changeTimer.setSingleShot(true);
    m_changeTimer.setInterval(kChangeMs);
    connect(&m_changeTimer, &QTimer::timeout, this, [this] {
        for (int i = 1; i < m_columns.size(); ++i) {
            if (std::exchange(m_columns[i].changed, false))
                reloadColumn(i);
        }
    });
    m_dropOpenTimer.setSingleShot(true);
    m_dropOpenTimer.setInterval(kFolderOpenMs);
    connect(&m_dropOpenTimer, &QTimer::timeout, this, [this] {
        // Mod 71310: arquivos parados numa pasta, ela abre ao lado.
        if (m_dropRow >= 0 && navigable(m_dropColumn, m_dropRow) && m_columns[m_dropColumn].opened != m_dropRow) {
            openColumn(m_dropColumn, m_dropRow);
            emitChanged();
        }
    });
    // Muitas miniaturas chegando: o painel desenhado de novo uma vez.
    m_madeTimer.setSingleShot(true);
    m_madeTimer.setInterval(0);
    connect(&m_madeTimer, &QTimer::timeout, this, &FoldersModel::emitChanged);
}

FoldersModel::~FoldersModel()
{
    *m_stop = true;
    // Os jobs de miniatura não sobrevivem ao modelo (nem avisam de arquivos que já se foram).
    emit thumbnailsCancelled();
}

void FoldersModel::emitChanged()
{
    // As linhas à mostra pedem as miniaturas que faltam, como o mod ao desenhá-las.
    for (int i = 1; i < m_columns.size(); ++i)
        askThumbnails(i);
    emit changed();
}

// Mod: ThumbnailCache::Get (67062): as linhas à mostra sem miniatura do cache, cada uma pedida
// uma vez (a foto, mostrada por inteiro enquanto isso, também).
void FoldersModel::askThumbnails(int index)
{
    const Column &column = m_columns[index];
    if (!m_thumbnails || !m_shown || column.loading || !column.lookPin.isEmpty() || column.menu)
        return;
    QStringList paths;
    const qsizetype end = std::min<qsizetype>(column.items.size(), column.top + m_visibleRows);
    for (qsizetype row = column.top; row < end; ++row) {
        const Entry &item = column.items[row];
        if (item.kind != File || (!item.thumb.isEmpty() && item.thumb != item.path) || m_thumbAsked.contains(item.path))
            continue;
        m_thumbAsked.insert(item.path, item.modified);
        paths << item.path;
    }
    if (!paths.isEmpty())
        emit thumbnailsWanted(paths);
}

void FoldersModel::setThumbnail(const QString &path, const QImage &image)
{
    if (image.isNull() || !m_thumbAsked.contains(path))
        return;
    QByteArray png;
    QBuffer buffer(&png);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "PNG");
    const QString made = QLatin1String("data:image/png;base64,") + QString::fromLatin1(png.toBase64());
    const qint64 modified = m_thumbAsked.value(path);
    m_made.insert(path + u'\n' + QString::number(modified), made);
    for (Column &column : m_columns)
        for (QList<Entry> *list : {&column.items, &column.all})
            for (Entry &item : *list)
                if (item.kind == File && item.path == path && item.modified == modified)
                    item.thumb = item.big = made;
    m_madeTimer.start();
}

// Mod: DropFolderAt (70234-70290): a pasta de uma linha (uma pasta, um fixado, uma unidade), ou a
// da coluna em volta dos arquivos dela; `spot` a linha (também uma que só abre, como "Este
// computador"), -3 a coluna inteira, -1 nenhum lugar. Nunca a pasta onde um dos arquivos já está,
// ele mesmo ou dentro dele (o mod só confere o que sai do painel; o resto, o Explorador recusa).
QString FoldersModel::dropFolderAt(int columnIndex, int row, const QList<QUrl> &urls, int *spot) const
{
    *spot = -1;
    if (columnIndex < 0 || columnIndex >= m_columns.size())
        return {};
    const Column &column = m_columns[columnIndex];
    const Entry *item = row >= 0 && !column.menu ? itemAt(columnIndex, row) : nullptr;
    QString folder;
    if (item && navigable(columnIndex, row)) {
        *spot = row;
        const QString path = itemPath(*item);
        if (path.startsWith(u'/'))
            folder = path;
    } else if (columnIndex > 0 && !column.loading && column.path.startsWith(u'/') && column.lookPin.isEmpty()
               && (!item || item->kind == File || item->kind == More)) {
        *spot = -3;
        folder = column.path;
    }
    if (folder.isEmpty())
        return {};
    const QString key = folderKey(folder);
    QStringList outs;
    for (const QUrl &url : urls)
        if (url.isLocalFile())
            outs << folderKey(url.toLocalFile());
    if (!m_dragOut.isEmpty())
        outs << folderKey(m_dragOut);
    for (const QString &out : std::as_const(outs)) {
        if (key == QFileInfo(out).absolutePath() || key == out || key.startsWith(out + u'/')) {
            *spot = -1;
            return {};
        }
    }
    return folder;
}

// O que o Explorador faz ao soltar numa pasta: no mesmo disco (o do primeiro arquivo) move, em
// outro copia; Ctrl copia e Shift move; o que o arrasto não permitir, o outro.
int FoldersModel::dropAction(const QList<QUrl> &urls, const QString &folder, int actions) const
{
    // Quem move é o KIO; a fonte ouve "copiado". Uma que só deixa mover apagaria o original sem
    // esperar o KIO terminar: essa não solta aqui (nunca perder dados).
    if (!(actions & Qt::CopyAction))
        return 0;
    const Qt::KeyboardModifiers held = m_modifiers ? m_modifiers() : Qt::NoModifier;
    const bool sameVolume = !urls.isEmpty() && urls.first().isLocalFile()
        && QStorageInfo(urls.first().toLocalFile()).rootPath() == QStorageInfo(folder).rootPath();
    int action = held & Qt::ControlModifier ? Qt::CopyAction
        : held & Qt::ShiftModifier          ? Qt::MoveAction
        : sameVolume                        ? Qt::MoveAction
                                            : Qt::CopyAction;
    return actions & action ? action : Qt::CopyAction;
}

int FoldersModel::filesOver(int columnIndex, int row, const QList<QUrl> &urls, int actions)
{
    m_filesOver = true;
    // Mod 69504: o menu de uma coluna sai; as linhas dela são onde os arquivos vão.
    bool changed = false;
    for (Column &c : m_columns)
        changed = std::exchange(c.menu, false) || changed;
    int spot = -1;
    const QString folder = dropFolderAt(columnIndex, row, urls, &spot);
    const int column = spot == -1 ? -1 : columnIndex;
    if (column != m_dropColumn || spot != m_dropRow) {
        m_dropColumn = column;
        m_dropRow = spot;
        m_dropOpenTimer.stop();
        if (spot >= 0 && navigable(column, spot) && m_columns[column].opened != spot)
            m_dropOpenTimer.start();
        changed = true;
    }
    m_dropFolder = folder;
    if (changed)
        emitChanged();
    return folder.isEmpty() ? 0 : dropAction(urls, folder, actions);
}

// Mod: EndDropHover (70291).
void FoldersModel::endDropHover()
{
    m_filesOver = false;
    m_dropFolder.clear();
    m_dropOpenTimer.stop();
    if (m_dropColumn != -1 || m_dropRow != -1) {
        m_dropColumn = m_dropRow = -1;
        emitChanged();
    }
}

void FoldersModel::filesGone()
{
    endDropHover();
    emit dragLeft(false);
}

// Mod: DropAt e NoteDropped (69554-69590, 70322): para a pasta deles; a pasta da linha abre ao
// lado, e eles acendem quando aparecem nela.
int FoldersModel::dropFiles(const QList<QUrl> &urls, int actions)
{
    const QString folder = m_dropFolder;
    const int column = m_dropColumn, row = m_dropRow;
    const int action = folder.isEmpty() ? 0 : dropAction(urls, folder, actions);
    if (action) {
        emit dropRequested(urls, QUrl::fromLocalFile(folder), action);
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        for (qsizetype i = 0; i < urls.size() && i < 100; ++i)
            m_dropped << Dropped{folderKey(folder), QFileInfo(folderKey(urls[i].path())).fileName(), now};
    }
    endDropHover();
    if (action && row >= 0 && navigable(column, row) && m_columns[column].opened != row) {
        openColumn(column, row);
        emitChanged();
    }
    emit dragLeft(action != 0);
    return action;
}

// Mod: RevealDropped (70348): os soltos nesta pasta que já aparecem nela acendem, o primeiro
// trazido à vista; os nunca vistos, esquecidos depois de um minuto.
void FoldersModel::revealDropped(int index)
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    m_dropped.removeIf([now](const Dropped &dropped) { return now - dropped.at > 60000; });
    Column &column = m_columns[index];
    const QString folder = folderKey(column.path);
    int serial = 0;
    for (qsizetype i = 0; i < m_dropped.size();) {
        const Dropped &dropped = m_dropped[i];
        const auto found = dropped.folder != folder ? column.items.cend()
            : std::find_if(column.items.cbegin(), column.items.cend(), [&](const Entry &item) { return item.name == dropped.name; });
        if (found == column.items.cend()) {
            ++i;
            continue;
        }
        const int row = int(found - column.items.cbegin());
        const int rows = std::max(1, m_visibleRows - 1);
        if (!serial && (row < column.top || row >= column.top + rows))
            column.top = std::clamp(row - rows / 2, 0, std::max<int>(0, column.items.size() - rows));
        if (!serial)
            serial = ++m_serial;
        column.dropped.insert(found->path, serial);
        m_dropped.removeAt(i);
    }
}

void FoldersModel::setThumbnails(bool on)
{
    if (on == m_thumbnails)
        return;
    m_thumbnails = on;
    // As colunas lidas sem elas são lidas de novo.
    for (int i = 1; i < m_columns.size(); ++i)
        reloadColumn(i);
    emitChanged();
}

void FoldersModel::setPinsText(const QString &text)
{
    if (text == m_pinsText && m_pinsLoaded)
        return;
    m_pinsText = text;
    m_pinsLoaded = true;
    if (!m_columns.isEmpty()) {
        reloadPinsKeepingColumns();
        emitChanged();
    }
}

void FoldersModel::setLooksText(const QString &text)
{
    m_looksText = text;
    // Mod: LoadFolderLooks (67712): só ícones da faixa da fonte e cores.
    m_looks.clear();
    for (const QString &line : text.split(u'\n', Qt::SkipEmptyParts)) {
        const QStringList parts = line.split(u'\t');
        if (parts.size() < 3 || parts[0].isEmpty() || m_looks.size() >= kLookMost)
            continue;
        Look look{parts[0]};
        const uint glyph = parts[1].toUInt(nullptr, 16);
        if (glyph >= 0xE000 && glyph <= 0xF8FF)
            look.glyph = int(glyph);
        if (parts[2] != QLatin1String("-")) {
            bool ok = false;
            const uint color = parts[2].toUInt(&ok, 16);
            if (ok && color <= 0xFFFFFF)
                look.color = int(color);
        }
        if (look.glyph || look.color >= 0)
            m_looks.append(look);
    }
    if (!m_columns.isEmpty()) {
        applyLooks(m_columns[0]);
        emitChanged();
    }
}

// Mod: LoadFolderPins (67553): a primeira linha é uma marca; sem nada, alguns lugares.
QString FoldersModel::pinsText() const
{
    QString text = QStringLiteral("pins");
    for (const QString &pin : m_pins + m_hiddenPins)
        text += u'\n' + pin;
    return text;
}

void FoldersModel::savePins()
{
    m_pinsText = pinsText();
    emit pinsChosen(m_pinsText);
}

void FoldersModel::saveLooks()
{
    QString text;
    for (const Look &look : std::as_const(m_looks)) {
        text += (text.isEmpty() ? QString() : QStringLiteral("\n")) + look.pin + u'\t'
            + QString::number(look.glyph, 16).toUpper() + u'\t'
            + (look.color >= 0 ? QStringLiteral("%1").arg(look.color, 6, 16, QLatin1Char('0')).toUpper() : QStringLiteral("-"));
    }
    m_looksText = text;
    emit looksChosen(text);
}

// Mod: LoadPins (70395).
void FoldersModel::loadPins()
{
    m_pins.clear();
    m_hiddenPins.clear();
    Column pins;
    QStringList lines = m_pinsText.split(u'\n');
    if (m_pinsText.isEmpty())
        lines = {QStringLiteral("pins"), kPlacePrefix + QLatin1String("desktop"), kPlacePrefix + QLatin1String("documents"),
                 kPlacePrefix + QLatin1String("downloads"), kThisPc};
    bool gone = false;
    const QMimeDatabase mimes;
    for (qsizetype i = 1; i < lines.size(); ++i) {
        const QString &pin = lines[i];
        if (pin.isEmpty())
            continue;
        if (pin.startsWith(kFilePrefix)) {
            const QString path = pin.mid(kFilePrefix.size());
            switch (favoritePlace(path)) {
            case Favorite::Here: {
                m_pins << pin;
                Entry entry{File, QFileInfo(path).fileName(), path, true};
                const QMimeType mime = mimes.mimeTypeForFile(path, QMimeDatabase::MatchExtension);
                entry.mime = mime.name();
                entry.type = mime.comment();
                entry.filter = filterOf(entry.name, mime);
                pins.items << entry;
                break;
            }
            case Favorite::Away: m_hiddenPins << pin; break;
            case Favorite::Gone: gone = true; break;
            }
        } else if (pin.startsWith(kPlacePrefix)) {
            if (const PlaceInfo *place = findPlace(pin.mid(kPlacePrefix.size()))) {
                m_pins << pin;
                pins.items << Entry{Place, tr(place->name), QLatin1String(place->token), true};
            }
        } else if (pin.startsWith(kUrlPrefix)) {
            // Um lugar do Plasma que não é pasta (Rede, Recentes): "url:<endereço>\t<nome>".
            const qsizetype tab = pin.indexOf(u'\t');
            m_pins << pin;
            pins.items << Entry{Place, tab > 0 ? pin.mid(tab + 1) : pin.mid(kUrlPrefix.size()), pin.left(tab > 0 ? tab : pin.size()), true};
        } else if (pin.startsWith(u'/')) {
            m_pins << pin;
            const QString name = QFileInfo(folderKey(pin)).fileName();
            pins.items << Entry{Folder, name.isEmpty() ? pin : name, pin, true};
        }
    }
    applyLooks(pins);
    pins.items << Entry{AddFolder, tr("Adicionar pasta")} << Entry{Places, tr("Locais do Plasma")};
    pins.all = pins.items;
    pins.serial = ++m_serial;
    m_columns = {pins};
    m_first = 0;
    ++m_generation;
    if (gone)
        savePins();
}

void FoldersModel::reloadPinsKeepingColumns()
{
    const QString opened = m_columns.size() > 1 ? m_columns[1].path : QString();
    const QList<Column> rest = m_columns.mid(1);
    const int serial = m_columns.isEmpty() ? 0 : m_columns[0].serial;
    loadPins();
    m_columns[0].serial = serial ? serial : m_columns[0].serial; // a coluna não entra de novo
    m_columns += rest;
    if (!opened.isEmpty()) {
        const QList<Entry> &items = m_columns[0].items;
        for (int i = 0; i < items.size(); ++i)
            if (items[i].pinned && itemPath(items[i]) == opened)
                m_columns[0].opened = i;
    }
    resetFirst();
}

void FoldersModel::applyLooks(Column &pins) const
{
    for (int i = 0; i < pins.items.size() && i < m_pins.size(); ++i) {
        pins.items[i].glyph = 0;
        pins.items[i].color = -1;
        for (const Look &look : m_looks) {
            if (look.pin == m_pins[i]) {
                pins.items[i].glyph = look.glyph;
                pins.items[i].color = look.color;
            }
        }
    }
    pins.all = pins.items;
}

void FoldersModel::setShown(bool shown)
{
    if (shown == m_shown)
        return;
    m_shown = shown;
    if (shown) {
        // Mod: OnOpen (69350): a ordem escolhida por último, os fixados lidos de novo.
        loadPins();
        m_search.clear();
        m_asking = false;
        m_askRemember = true;
        m_dragOnce = 0;
        m_dragging = false;
        m_dragOut.clear();
        m_dropped.clear();
        m_dropColumn = m_dropRow = -1;
    } else {
        m_changeTimer.stop();
        m_dropOpenTimer.stop();
        m_filesOver = false;
        // As leituras longas desistem (mod: m_readStop, 71121), e as miniaturas pedidas também
        // (mod: ThumbnailCache::Stop, 67119).
        *m_stop = true;
        m_stop = std::make_shared<std::atomic<bool>>(false);
        m_thumbAsked.clear();
        m_made.clear();
        emit thumbnailsCancelled();
    }
    watchColumns();
    emitChanged();
}

const FoldersModel::Entry *FoldersModel::itemAt(int column, int row) const
{
    if (column < 0 || column >= m_columns.size() || row < 0 || row >= m_columns[column].items.size())
        return nullptr;
    return &m_columns[column].items[row];
}

// Mod: Navigable (70155).
bool FoldersModel::navigable(int column, int row) const
{
    const Entry *item = itemAt(column, row);
    if (!item)
        return false;
    if (item->kind == Place || item->kind == PlaceToPin) {
        if (item->path.startsWith(u'/'))
            return true;
        const PlaceInfo *place = findPlace(item->path);
        return place && (!place->open || item->path == QLatin1String("thispc"));
    }
    return item->kind == Folder || item->kind == Drive || item->kind == Places;
}

// Mod: ItemPath (70171): o caminho a listar ou o que abrir.
QString FoldersModel::itemPath(const Entry &item) const
{
    if (item.kind != Place && item.kind != PlaceToPin)
        return item.path;
    if (item.path.startsWith(u'/') || item.path.startsWith(kUrlPrefix))
        return item.path;
    const PlaceInfo *place = findPlace(item.path);
    if (!place)
        return {};
    if (place->open)
        return QLatin1String(place->open);
    return m_known.value(item.path);
}

void FoldersModel::openPath(const QString &path)
{
    // as informações do sistema abrem no app do Gurim; sem ele, no do Plasma
    if (path == QLatin1String("run:kinfocenter") && !QStandardPaths::findExecutable(QStringLiteral("gurim-sobre")).isEmpty())
        emit runRequested({QStringLiteral("gurim-sobre")});
    else if (path.startsWith(kRunPrefix))
        emit runRequested(path.mid(kRunPrefix.size()).split(u' '));
    else if (path == kThisPc)
        emit openRequested(QUrl::fromLocalFile(QStringLiteral("/")));
    else if (path.startsWith(kUrlPrefix))
        emit openRequested(QUrl(path.mid(kUrlPrefix.size())));
    else if (path.startsWith(u'/'))
        emit openRequested(QUrl::fromLocalFile(path));
    else
        emit openRequested(QUrl(path));
}

void FoldersModel::setSearch(const QString &text)
{
    const QString limited = text.left(80); // mod: EditTextChar(..., 80) (69460)
    if (limited == m_search || !searchShown())
        return;
    // Mod: SearchAgain (70188): as linhas que a busca traz entram.
    QStringList before;
    for (const Entry &item : std::as_const(m_columns.last().items))
        before << item.path;
    m_search = limited;
    applySearch();
    Column &last = m_columns.last();
    last.arrivals.clear();
    for (const Entry &item : std::as_const(last.items))
        if (!before.contains(item.path))
            last.arrivals << item.path;
    last.arrivalsSerial = ++m_serial;
    emitChanged();
}

// Mod: ApplySearch (70008): na última pasta, por nome ou por tipo ("*.pdf" ou ".pdf").
void FoldersModel::applySearch()
{
    const QString query = m_search.trimmed();
    QString type;
    if (query.startsWith(QLatin1String("*.")))
        type = query.mid(1);
    else if (query.startsWith(u'.') && query.size() > 1)
        type = query;
    for (int i = 1; i < m_columns.size(); ++i) {
        Column &column = m_columns[i];
        if (!column.lookPin.isEmpty())
            continue;
        const bool searched = i + 1 == m_columns.size() && !query.isEmpty();
        column.items.clear();
        for (const Entry &item : std::as_const(column.all)) {
            if (!filterShows(column.filter, item))
                continue;
            const bool found = !searched || item.kind == More
                || (!type.isEmpty() ? item.name.endsWith(type, Qt::CaseInsensitive) : matches(item.name, query));
            if (found)
                column.items << item;
        }
        if (searched)
            column.top = 0;
    }
}

void FoldersModel::addColumn(Column column)
{
    column.serial = ++m_serial;
    m_columns << column;
    resetFirst();
    m_search.clear();
    applySearch();
    watchColumns();
}

FoldersModel::Column FoldersModel::readColumn(const QString &path, int index)
{
    Column column;
    column.path = path;
    column.loading = true;
    column.loadingSince = QDateTime::currentMSecsSinceEpoch();
    column.order = m_order; // na ordem escolhida por último
    m_columns.resize(index);
    return column;
}

// Mod: OpenColumn (70735).
void FoldersModel::openColumn(int columnIndex, int row)
{
    if (const Entry *found = itemAt(columnIndex, row); found && !m_search.isEmpty() && columnIndex > 0) {
        const QString path = found->path;
        m_search.clear();
        applySearch();
        const QList<Entry> &all = m_columns[columnIndex].items;
        for (int i = 0; i < all.size(); ++i)
            if (all[i].path == path)
                row = i;
    }
    const Entry *item = itemAt(columnIndex, row);
    if (!item || m_columns[columnIndex].opened == row)
        return;
    const Entry entry = *item;
    m_columns.resize(columnIndex + 1);
    m_columns[columnIndex].opened = row;
    ++m_generation;
    if (entry.kind == Places) {
        // Os lugares ainda não fixados: os do Dolphin (user-places.xbel) e os do mod com par.
        Column column;
        QStringList seen;
        auto add = [&](const Entry &place, const QString &pin) {
            if (m_pins.contains(pin) || seen.contains(pin))
                return;
            seen << pin;
            column.items << place;
        };
        QFile file(m_placesFile);
        if (file.open(QIODevice::ReadOnly)) {
            QXmlStreamReader xml(&file);
            QString href, title;
            bool hidden = false;
            int depth = 0;
            while (!xml.atEnd()) {
                xml.readNext();
                if (xml.isStartElement()) {
                    if (xml.name() == QLatin1String("bookmark")) {
                        href = xml.attributes().value(QLatin1String("href")).toString();
                        title.clear();
                        hidden = false;
                        depth = 1;
                    } else if (depth && xml.name() == QLatin1String("title")) {
                        title = xml.readElementText();
                    } else if (depth && xml.name() == QLatin1String("IsHidden")) {
                        hidden = xml.readElementText() == QLatin1String("true");
                    }
                } else if (xml.isEndElement() && xml.name() == QLatin1String("bookmark") && depth) {
                    depth = 0;
                    const QUrl url(href);
                    if (hidden || !url.isValid())
                        continue;
                    if (url.isLocalFile()) {
                        const QString path = folderKey(url.toLocalFile());
                        const QString token = m_known.key(path);
                        if (!token.isEmpty())
                            add(Entry{PlaceToPin, tr(findPlace(token)->name), token}, kPlacePrefix + token);
                        else
                            add(Entry{PlaceToPin, path == QLatin1String("/") ? placeTitle(QStringLiteral("Root")) : title, path},
                                path);
                    } else if (url.scheme() == QLatin1String("trash")) {
                        add(Entry{PlaceToPin, tr("Lixeira"), QStringLiteral("recycle")}, kPlacePrefix + QLatin1String("recycle"));
                    } else {
                        const QString name = placeTitle(title);
                        add(Entry{PlaceToPin, name, kUrlPrefix + href}, kUrlPrefix + href + u'\t' + name);
                    }
                }
            }
        }
        for (const PlaceInfo &place : kPlaces)
            add(Entry{PlaceToPin, tr(place.name), QLatin1String(place.token)}, kPlacePrefix + QLatin1String(place.token));
        column.all = column.items;
        addColumn(column);
        return;
    }
    Column column = readColumn(itemPath(entry), columnIndex + 1);
    addColumn(column);
    read(columnIndex + 1, false);
}

void FoldersModel::read(int index, bool quiet)
{
    Column &column = m_columns[index];
    auto job = std::make_shared<Job>();
    job->path = column.path;
    job->column = index;
    job->generation = m_generation;
    job->order = column.order;
    job->filter = column.filter;
    job->quiet = quiet;
    job->showHidden = m_showHidden;
    job->thumbnails = m_thumbnails;
    job->thumbRoot = m_thumbRoot;
    job->volumes = m_volumes;
    job->stop = m_stop;
    if (quiet)
        column.reading = true;
    QPointer<FoldersModel> self(this);
    QThreadPool::globalInstance()->start([job, self] {
        job->run();
        QMetaObject::invokeMethod(
            QCoreApplication::instance(),
            [job, self] {
                if (self)
                    self->received(job);
            },
            Qt::QueuedConnection);
    });
}

// Mod: ReloadColumn (69850): lida de novo, mostrada como estava até lá.
void FoldersModel::reloadColumn(int index)
{
    Column &column = m_columns[index];
    if (column.path.isEmpty() || column.loading || !column.lookPin.isEmpty())
        return;
    if (column.reading) {
        column.readAgain = true;
        return;
    }
    read(index, true);
}

// Mod: WM_APP_FOLDER_LIST (71173-71246).
void FoldersModel::received(const std::shared_ptr<Job> &job)
{
    if (job->column >= m_columns.size()
        || (job->quiet ? m_columns[job->column].path != job->path : job->generation != m_generation))
        return;
    Column &column = m_columns[job->column];
    bool again = false;
    if (job->quiet) {
        column.reading = false;
        again = std::exchange(column.readAgain, false);
    }
    const bool reordered = !(job->order == column.order);
    if (reordered)
        sortItems(job->items, column.order);
    const bool readAgain = (reordered && cut(job->items))
        || (job->filter != column.filter && (cut(job->items) || job->filtered != All));
    column.readFilter = job->filtered;
    column.arrivals.clear();
    if (job->quiet) {
        for (const Entry &item : std::as_const(job->items))
            if (std::none_of(column.all.begin(), column.all.end(),
                             [&](const Entry &old) { return old.path == item.path && old.kind == item.kind; }))
                column.arrivals << item.path;
        column.arrivalsSerial = ++m_serial;
    } else {
        column.serial = ++m_serial;
    }
    const int top = column.top;
    column.all = job->items;
    // A data e o tamanho como a linha os mostra (mod: FolderItemDate e StrFormatByteSize,
    // 71216-71229).
    const QDate today = m_today.isValid() ? m_today : QDate::currentDate();
    for (Entry &item : column.all) {
        if (item.kind != File && item.kind != Folder)
            continue;
        const QDateTime when = QDateTime::fromMSecsSinceEpoch(item.modified);
        const QString clock = m_locale.toString(when.time(), QLocale::ShortFormat);
        item.date = (when.date() == today ? tr("Hoje") : m_locale.toString(when.date(), QLocale::ShortFormat)) + u' ' + clock;
        if (item.kind == File)
            item.sizeText = m_locale.formattedDataSize(item.size, 2, QLocale::DataSizeTraditionalFormat);
        // A miniatura já feita nesta abertura do painel, se o arquivo não mudou.
        if (const QString made = m_made.value(item.path + u'\n' + QString::number(item.modified)); !made.isEmpty())
            item.thumb = item.big = made;
    }
    column.loading = false;
    applySearch();
    if (job->quiet) {
        column.top = std::clamp(top, 0, std::max<int>(0, column.items.size() - 1));
        findOpened(job->column, false);
    }
    if (job->column < m_columns.size()) {
        revealDropped(job->column);
        if (readAgain || again)
            reloadColumn(job->column);
    }
    emitChanged();
}

// Mod: FindOpened (69969).
void FoldersModel::findOpened(int index, bool scroll)
{
    Column &column = m_columns[index];
    if (index + 1 >= m_columns.size()) {
        column.opened = -1;
        return;
    }
    const QString path = m_columns[index + 1].path;
    column.opened = -1;
    for (int i = 0; i < column.items.size(); ++i) {
        if (!path.isEmpty() && itemPath(column.items[i]) == path) {
            column.opened = i;
            break;
        }
    }
    if (column.opened < 0) {
        m_columns.resize(index + 1);
        ++m_generation;
        resetFirst();
        watchColumns();
        return;
    }
    if (scroll) {
        const int shown = std::max(1, m_visibleRows - 1);
        column.top = std::clamp(column.opened - shown / 2, 0, std::max<int>(0, column.items.size() - shown));
    }
}

// Mod: Reorder (70710).
void FoldersModel::reorder(int index, const Order &order, int filter)
{
    Column &column = m_columns[index];
    const bool filtered = filter != column.filter;
    column.order = order;
    column.filter = filter;
    if (!(m_order == order)) {
        m_order = order;
        emit orderChosen(order.value());
    }
    sortItems(column.all, column.order);
    column.top = 0;
    column.serial = ++m_serial;
    column.arrivals.clear();
    applySearch();
    if (index + 1 < m_columns.size())
        findOpened(index, true);
    if (cut(column.all) || (filtered && column.readFilter != All))
        reloadColumn(index);
    emitChanged();
}

// Mod: WatchColumns (69877): as pastas à mostra, e as dos favoritos, só com o painel aberto.
void FoldersModel::watchColumns()
{
    QStringList paths;
    for (int i = 1; m_shown && i < m_columns.size(); ++i) {
        const QString &path = m_columns[i].path;
        if (path.startsWith(u'/') && !paths.contains(path))
            paths << path;
    }
    for (const QString &pin : std::as_const(m_pins)) {
        if (!m_shown || !pin.startsWith(kFilePrefix))
            continue;
        const QString folder = QFileInfo(pin.mid(kFilePrefix.size())).absolutePath();
        if (!paths.contains(folder))
            paths << folder;
    }
    if (paths == m_watched)
        return;
    delete m_watcher;
    m_watcher = nullptr;
    m_watched = paths;
    if (paths.isEmpty())
        return;
    m_watcher = new QFileSystemWatcher(paths, this);
    connect(m_watcher, &QFileSystemWatcher::directoryChanged, this, &FoldersModel::folderChanged);
}

// Mod: WM_APP_FOLDER_CHANGED (71247): a coluna lida de novo daqui a pouco (uma vez para muitas).
void FoldersModel::folderChanged(const QString &path)
{
    const QString changed = folderKey(path);
    const bool favorites = checkFavorites(changed);
    bool marked = false;
    for (int i = 1; i < m_columns.size(); ++i) {
        if (folderKey(m_columns[i].path) == changed) {
            m_columns[i].changed = true;
            marked = true;
        }
    }
    if (marked && m_shown && !m_changeTimer.isActive())
        m_changeTimer.start();
    if (favorites)
        emitChanged();
}

// Mod: CheckFavorites (70499).
bool FoldersModel::checkFavorites(const QString &folder)
{
    if (m_asking)
        return false;
    bool changed = false;
    for (const QString &pin : std::as_const(m_pins)) {
        if (!pin.startsWith(kFilePrefix))
            continue;
        const QString path = pin.mid(kFilePrefix.size());
        if (folderKey(QFileInfo(path).absolutePath()) == folder && favoritePlace(path) != Favorite::Here)
            changed = true;
    }
    if (changed)
        reloadPinsKeepingColumns();
    return changed;
}

bool FoldersModel::isFavorite(const QString &path) const
{
    return m_pins.contains(kFilePrefix + path);
}

// Mod: ToggleFavorite (70527).
void FoldersModel::toggleFavorite(const QString &path)
{
    const QString pin = kFilePrefix + path;
    if (m_pins.contains(pin)) {
        m_pins.removeAll(pin);
    } else {
        const qsizetype files = std::count_if(m_pins.begin(), m_pins.end(),
                                              [](const QString &each) { return each.startsWith(kFilePrefix); })
            + m_hiddenPins.size();
        if (files >= kMostFavorites) {
            emit noticeRequested(tr("Os favoritos estão cheios"), tr("Até 40 arquivos favoritos"));
            return;
        }
        m_pins << pin;
    }
    savePins();
    reloadPinsKeepingColumns();
    watchColumns();
}

void FoldersModel::activate(int columnIndex, int row, const QString &button)
{
    if (std::any_of(m_columns.begin(), m_columns.end(), [](const Column &c) { return c.menu; })) {
        closeMenus();
        return;
    }
    if (columnIndex < 0 || columnIndex >= m_columns.size())
        return;
    // "Abrir no gerenciador de arquivos": a pasta da coluna (mod 71507).
    if (row == -2) {
        const QString path = m_columns[columnIndex].path;
        emit closeRequested();
        openPath(path.isEmpty() ? QDir::homePath() : path);
        return;
    }
    const Entry *found = itemAt(columnIndex, row);
    if (!found)
        return;
    const Entry item = *found;
    switch (item.kind) {
    case AddFolder:
        emit pickFolderRequested();
        return;
    case Places:
        openColumn(columnIndex, row);
        emitChanged();
        return;
    case PlaceToPin:
        if (button != QLatin1String("pin"))
            break;
        m_pins << (item.path.startsWith(u'/') ? item.path
                   : item.path.startsWith(kUrlPrefix) ? item.path + u'\t' + item.name
                                                      : kPlacePrefix + item.path);
        savePins();
        loadPins();
        watchColumns();
        emitChanged();
        return;
    default:
        break;
    }
    // Um favorito usado: ainda está lá? (mod 71557)
    if (item.pinned && item.kind == File && button != QLatin1String("remove")) {
        const Favorite place = favoritePlace(item.path);
        if (place != Favorite::Here) {
            if (place == Favorite::Gone) {
                m_pins.removeAt(row);
                savePins();
                reloadPinsKeepingColumns();
                emitChanged();
            }
            emit noticeRequested(place == Favorite::Gone ? tr("Favorito movido ou excluído")
                                                         : tr("A unidade do favorito não está conectada"),
                                 item.name);
            return;
        }
    }
    if (button == QLatin1String("pin") && item.kind == File) {
        toggleFavorite(item.path);
        emitChanged();
        return;
    }
    if (button == QLatin1String("edit") && item.pinned) {
        if (m_columns.size() > 1 && m_columns[1].lookPin == m_pins.value(row)) {
            closeLook();
            return;
        }
        // Mod: OpenLook (70612): os ícones e as cores numa coluna ao lado.
        m_columns.resize(1);
        m_columns[0].opened = row;
        Column column;
        column.lookPin = m_pins.value(row);
        column.serial = ++m_serial;
        ++m_generation;
        m_columns << column;
        m_first = 0;
        m_search.clear();
        watchColumns();
        emitChanged();
        return;
    }
    if (button == QLatin1String("remove") && item.pinned) {
        const QString pin = m_pins.value(row);
        m_pins.removeAt(row);
        savePins();
        setLook(pin, 0, -1);
        loadPins();
        watchColumns();
        emitChanged();
        return;
    }
    if (button == QLatin1String("pin")) {
        if (!m_pins.contains(item.path)) {
            m_pins << item.path;
            savePins();
            reloadPinsKeepingColumns();
            emitChanged();
        }
        return;
    }
    if (button == QLatin1String("copyFile") || button == QLatin1String("copyPath")) {
        if (button == QLatin1String("copyFile"))
            emit copyFileRequested(item.path);
        else
            emit copyTextRequested(item.path);
        m_copiedPath = item.path;
        m_copiedButton = button;
        m_copiedTimer.start();
        emitChanged();
        return;
    }
    if (navigable(columnIndex, row)) {
        openColumn(columnIndex, row);
        emitChanged();
        return;
    }
    const QString path = itemPath(item);
    if (path.isEmpty())
        return;
    emit closeRequested();
    openPath(path);
}

void FoldersModel::back()
{
    if (m_columns.size() <= 1)
        return;
    m_columns.removeLast();
    m_columns.last().opened = -1;
    ++m_generation;
    m_search.clear();
    applySearch();
    resetFirst();
    watchColumns();
    emitChanged();
}

void FoldersModel::toggleMenu(int column)
{
    if (column < 0 || column >= m_columns.size())
        return;
    const bool open = !m_columns[column].menu;
    for (Column &c : m_columns)
        c.menu = false;
    m_columns[column].menu = open;
    emitChanged();
}

void FoldersModel::closeMenus()
{
    bool closed = false;
    for (Column &c : m_columns)
        closed = std::exchange(c.menu, false) || closed;
    if (closed)
        emitChanged();
}

void FoldersModel::switchDirection(int column)
{
    if (column < 0 || column >= m_columns.size())
        return;
    Order order = m_columns[column].order;
    order.descending = !order.descending;
    reorder(column, order, m_columns[column].filter);
}

// Mod: MenuRows (70642): as ordens, pastas junto, e os tipos mostrados.
QVariantList FoldersModel::menuRows() const
{
    static const char *sorts[] = {QT_TRANSLATE_NOOP("FoldersModel", "Nome"),
                                  QT_TRANSLATE_NOOP("FoldersModel", "Data de modificação"),
                                  QT_TRANSLATE_NOOP("FoldersModel", "Tipo"), QT_TRANSLATE_NOOP("FoldersModel", "Tamanho")};
    static const char *filters[] = {
        QT_TRANSLATE_NOOP("FoldersModel", "Tudo"), QT_TRANSLATE_NOOP("FoldersModel", "Pastas"),
        QT_TRANSLATE_NOOP("FoldersModel", "Imagens"), QT_TRANSLATE_NOOP("FoldersModel", "Vídeos"),
        QT_TRANSLATE_NOOP("FoldersModel", "Documentos"), QT_TRANSLATE_NOOP("FoldersModel", "Músicas"),
        QT_TRANSLATE_NOOP("FoldersModel", "Compactados"), QT_TRANSLATE_NOOP("FoldersModel", "Outros arquivos")};
    QVariantList rows;
    auto row = [&](const QString &part, int value, const QString &text) {
        rows << QVariantMap{{QStringLiteral("part"), part}, {QStringLiteral("value"), value}, {QStringLiteral("text"), text}};
    };
    row(QStringLiteral("caption"), 0, tr("Ordenar por"));
    for (int i = 0; i < SortCount; ++i)
        row(QStringLiteral("sort"), i, tr(sorts[i]));
    row(QStringLiteral("mixed"), 0, tr("Pastas junto com os arquivos"));
    row(QStringLiteral("caption"), 1, tr("Mostrar"));
    for (int i = 0; i < FilterCount; ++i)
        row(QStringLiteral("filter"), i, tr(filters[i]));
    return rows;
}

// Mod 71451-71478: a ordem já escolhida vai ao contrário; uma nova começa como o Explorador
// (datas e tamanhos, os mais novos e maiores primeiro).
void FoldersModel::chooseMenu(int columnIndex, int k)
{
    const QVariantList rows = menuRows();
    if (columnIndex < 0 || columnIndex >= m_columns.size() || k < 0 || k >= rows.size())
        return;
    const QVariantMap row = rows[k].toMap();
    const QString part = row.value(QStringLiteral("part")).toString();
    const int value = row.value(QStringLiteral("value")).toInt();
    Column &column = m_columns[columnIndex];
    Order order = column.order;
    int filter = column.filter;
    if (part == QLatin1String("sort")) {
        if (order.sort == value) {
            order.descending = !order.descending;
        } else {
            order.sort = value;
            order.descending = value == Date || value == Size;
        }
    } else if (part == QLatin1String("mixed")) {
        order.mixed = !order.mixed;
    } else if (part == QLatin1String("filter")) {
        filter = value;
    } else {
        return;
    }
    column.menu = false;
    reorder(columnIndex, order, filter);
}

QString FoldersModel::orderWay(int column) const
{
    const Order order = column >= 0 && column < m_columns.size() ? m_columns[column].order : Order();
    switch (order.sort) {
    case Date: return order.descending ? tr("Mais recentes primeiro") : tr("Mais antigos primeiro");
    case Size: return order.descending ? tr("Maiores primeiro") : tr("Menores primeiro");
    default: return order.descending ? tr("De Z a A") : tr("De A a Z");
    }
}

QString FoldersModel::orderBy(int column) const
{
    const int sort = column >= 0 && column < m_columns.size() ? m_columns[column].order.sort : Name;
    return sort == Date ? tr("Pela data de modificação") : sort == Type ? tr("Pelo tipo") : sort == Size ? tr("Pelo tamanho")
                                                                                                         : tr("Pelo nome");
}

bool FoldersModel::scroll(int columnIndex, int steps, int shown)
{
    if (columnIndex < 0 || columnIndex >= m_columns.size())
        return false;
    Column &column = m_columns[columnIndex];
    if (column.menu || !column.lookPin.isEmpty())
        return false;
    const int top = std::clamp(column.top - steps, 0, std::max<int>(0, column.items.size() - shown));
    if (top == column.top)
        return false;
    column.top = top;
    emitChanged();
    return true;
}

// Mod 71358-71391: o fixado solto no novo lugar; a coluna aberta dele o segue.
void FoldersModel::movePin(int from, int to)
{
    if (from == to || from < 0 || to < 0 || from >= m_pins.size() || to >= m_pins.size())
        return;
    m_pins.move(from, to);
    savePins();
    const int opened = m_columns[0].opened;
    const QList<Column> rest = m_columns.mid(1);
    const int serial = m_columns[0].serial;
    loadPins();
    m_columns[0].serial = serial;
    if (opened >= 0)
        m_columns[0].opened = opened == from ? to
            : from < opened && opened <= to ? opened - 1
            : to <= opened && opened < from ? opened + 1
                                            : opened;
    m_columns += rest;
    resetFirst();
    emitChanged();
}

// Mod: StartFileDrag (69784).
void FoldersModel::startDrag(int column, int row)
{
    const Entry *item = itemAt(column, row);
    if (column <= 0 || !item || (item->kind != File && item->kind != Folder) || m_asking)
        return;
    const int choice = m_dragOnce ? m_dragOnce : m_dragChoice;
    if (choice == 0 || choice == 3) { // mod: FolderDragAsks (43250)
        m_asking = true;
        m_askRemember = choice == 0;
        emitChanged();
        return;
    }
    m_dragOnce = 0;
    m_dragging = true;
    m_dragOut = item->path; // mod: m_dragOut (71098), que não cai onde já está
    emitChanged();
    emit dragRequested(item->path, choice == 2 ? Qt::MoveAction : Qt::CopyAction);
}

void FoldersModel::dragDone()
{
    if (!m_dragging)
        return;
    m_dragging = false;
    m_dragOut.clear();
    emitChanged();
}

// Mod 71333-71352: lembrada (também nas configurações), ou só para o próximo arrasto.
void FoldersModel::answer(int choice)
{
    if (!m_asking || (choice != 1 && choice != 2))
        return;
    if (m_askRemember) {
        m_dragChoice = choice;
        emit dragChoiceChosen(choice);
    } else {
        m_dragOnce = choice;
    }
    m_asking = false;
    emitChanged();
}

void FoldersModel::toggleRemember()
{
    m_askRemember = !m_askRemember;
    emitChanged();
}

void FoldersModel::addPin(const QUrl &folder)
{
    const QString path = folder.toLocalFile();
    if (path.isEmpty() || m_pins.contains(path))
        return;
    m_pins << path;
    savePins();
    reloadPinsKeepingColumns();
    emitChanged();
}

// Mod: SetLook (70576).
void FoldersModel::setLook(const QString &pin, int glyph, int color)
{
    m_looks.removeIf([&](const Look &look) { return look.pin == pin || !m_pins.contains(look.pin); });
    if ((glyph || color >= 0) && m_pins.contains(pin))
        m_looks << Look{pin, glyph, color};
    saveLooks();
    if (!m_columns.isEmpty())
        applyLooks(m_columns[0]);
    emitChanged();
}

QVariantMap FoldersModel::lookOf(const QString &pin) const
{
    for (const Look &look : m_looks)
        if (look.pin == pin)
            return {{QStringLiteral("glyph"), look.glyph}, {QStringLiteral("color"), look.color}};
    return {{QStringLiteral("glyph"), 0}, {QStringLiteral("color"), -1}};
}

// Mod: CloseLook (70604).
void FoldersModel::closeLook()
{
    m_columns.resize(1);
    m_columns[0].opened = -1;
    ++m_generation;
    emitChanged();
}

QVariantList FoldersModel::lookGlyphs() const
{
    QVariantList list;
    for (int glyph : kLookGlyphs)
        list << glyph;
    return list;
}

QVariantList FoldersModel::lookColors() const
{
    QVariantList list;
    for (int color : kLookColors)
        list << color;
    return list;
}

QVariantMap FoldersModel::entryMap(const Entry &item, int column, int row) const
{
    const Column &c = m_columns[column];
    // Mod 72080-72084: ordenadas por data, tipo ou tamanho, isso no fim da linha.
    const QString info = c.order.sort == Date ? item.date : c.order.sort == Type ? item.type
        : c.order.sort == Size                ? item.sizeText
                                              : QString();
    int glyph = item.glyph;
    if (!glyph && (item.kind == Place || item.kind == PlaceToPin)) {
        if (const PlaceInfo *place = findPlace(item.path))
            glyph = place->glyph;
        else if (item.path.startsWith(kUrlPrefix))
            glyph = item.path.contains(QLatin1String("recentlyused")) ? 0xE81C : 0xE774;
        else
            glyph = 0xE8B7;
    }
    if (!glyph)
        glyph = item.kind == Folder && item.pinned ? 0xE8B7
            : item.kind == Drive                   ? 0xEDA2
            : item.kind == AddFolder               ? 0xE710
            : item.kind == Places                  ? 0xE80F
            : item.kind == More                    ? 0xE712
                                                   : 0;
    static QHash<QString, QString> icons;
    QString icon;
    if (item.kind == File || (item.kind == Folder && !item.pinned)) {
        if (!icons.contains(item.mime)) {
            const QMimeType mime = QMimeDatabase().mimeTypeForName(item.mime);
            // Sem o ícone no tema (nem o genérico), o glifo do tipo.
            icons.insert(item.mime, QIcon::hasThemeIcon(mime.iconName())          ? mime.iconName()
                                    : QIcon::hasThemeIcon(mime.genericIconName()) ? mime.genericIconName()
                                                                                  : QString());
        }
        icon = icons.value(item.mime);
        if (icon.isEmpty())
            glyph = item.kind == Folder ? 0xE8B7 : 0xE8A5;
    }
    return {{QStringLiteral("kind"), item.kind},
            {QStringLiteral("name"), item.name},
            {QStringLiteral("path"), item.path},
            {QStringLiteral("pinned"), item.pinned},
            {QStringLiteral("info"), info},
            {QStringLiteral("icon"), icon},
            {QStringLiteral("glyph"), glyph},
            {QStringLiteral("color"), item.pinned ? item.color : -1},
            {QStringLiteral("thumb"), m_thumbnails ? imageUrl(item.thumb) : QUrl()},
            {QStringLiteral("big"), m_thumbnails ? imageUrl(item.big) : QUrl()},
            {QStringLiteral("navigable"), navigable(column, row)},
            {QStringLiteral("favorite"), item.kind == File && isFavorite(item.path)},
            {QStringLiteral("pinnedHere"), item.kind == Folder && m_pins.contains(item.path)}};
}

QVariantList FoldersModel::columns() const
{
    QVariantList list;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    for (int i = 0; i < m_columns.size(); ++i) {
        const Column &c = m_columns[i];
        QVariantList items;
        for (int row = 0; row < c.items.size(); ++row)
            items << entryMap(c.items[row], i, row);
        list << QVariantMap{{QStringLiteral("path"), c.path},
                            {QStringLiteral("items"), items},
                            {QStringLiteral("empty"), c.all.isEmpty()},
                            {QStringLiteral("loading"), c.loading},
                            {QStringLiteral("loadingSince"), c.loading ? now - c.loadingSince : 0},
                            {QStringLiteral("sort"), c.order.sort},
                            {QStringLiteral("descending"), c.order.descending},
                            {QStringLiteral("mixed"), c.order.mixed},
                            {QStringLiteral("filter"), c.filter},
                            {QStringLiteral("menu"), c.menu},
                            {QStringLiteral("lookPin"), c.lookPin},
                            {QStringLiteral("opened"), c.opened},
                            {QStringLiteral("top"), c.top},
                            {QStringLiteral("serial"), c.serial},
                            {QStringLiteral("arrivals"), c.arrivals},
                            {QStringLiteral("arrivalsSerial"), c.arrivalsSerial},
                            {QStringLiteral("dropped"), c.dropped}};
    }
    return list;
}
