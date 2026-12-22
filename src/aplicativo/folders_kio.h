// O que as pastas e lugares fazem pelo KIO (docs/adr/0002): copiar ou mover os arquivos soltos
// numa pasta, com o diálogo de conflito do KDE e o desfazer, e fazer as miniaturas que ainda não
// estão no cache. Usado pelo aplicativo e pelos testes.
#pragma once

#include "modelo/folders_model.h"

#include <KFileItem>
#include <KIO/CopyJob>
#include <KIO/FileUndoManager>
#include <KIO/JobUiDelegateFactory>
#include <KIO/PreviewJob>

#include <QFile>
#include <QPixmap>
#include <QPointer>
#include <QStandardPaths>

// Os plugins de miniatura que o Dolphin usa (PreviewSettings/Plugins do dolphinrc), ou os de
// saída do KIO.
inline QStringList dolphinPreviewPlugins(const QString &configDir)
{
    QFile rc(configDir + QLatin1String("/dolphinrc"));
    if (rc.open(QIODevice::ReadOnly)) {
        QString group;
        for (const QByteArray &raw : rc.readAll().split('\n')) {
            const QString line = QString::fromUtf8(raw).trimmed();
            if (line.startsWith(u'[') && line.endsWith(u']'))
                group = line.mid(1, line.size() - 2);
            else if (group == QLatin1String("PreviewSettings") && line.startsWith(QLatin1String("Plugins=")))
                return line.mid(8).split(u',', Qt::SkipEmptyParts);
        }
    }
    return KIO::PreviewJob::defaultPlugins();
}

inline void bindFoldersKio(FoldersModel &folders)
{
    // Mod: FolderDropTargetOf (66893-66912): o soltar da própria pasta do Explorador, com as
    // perguntas dele para nomes que já existem, o progresso e o Ctrl+Z. Aqui o KIO, como no
    // Dolphin: o diálogo de conflito do KDE (nada é substituído sem perguntar), o progresso nas
    // notificações do Plasma e o desfazer. Movido, quem apaga o original é o KIO, depois de copiar.
    QObject::connect(&folders, &FoldersModel::dropRequested, &folders, [](const QList<QUrl> &urls, const QUrl &folder, int action) {
        KIO::CopyJob *job = action == Qt::MoveAction ? KIO::move(urls, folder) : KIO::copy(urls, folder);
        job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled, nullptr));
        KIO::FileUndoManager::self()->recordCopyJob(job);
    });
    QObject::connect(&folders, &FoldersModel::undoRequested, &folders, [] {
        if (KIO::FileUndoManager::self()->isUndoAvailable())
            KIO::FileUndoManager::self()->undo();
    });
    // Mod: ThumbnailQueue e ThumbnailThreadProc (66963-67050): as miniaturas de verdade (fotos,
    // vídeos, documentos), feitas fora da ilha, uma depois da outra; nada para um arquivo em
    // outro computador (67081). Do tamanho grande do cache (256), que também serve à prévia.
    auto jobs = std::make_shared<QList<QPointer<KIO::PreviewJob>>>();
    QObject::connect(&folders, &FoldersModel::thumbnailsWanted, &folders, [&folders, jobs](const QStringList &paths) {
        KFileItemList items;
        for (const QString &path : paths) {
            const KFileItem item(QUrl::fromLocalFile(path));
            if (!item.isSlow())
                items << item;
        }
        if (items.isEmpty())
            return;
        static const QStringList plugins =
            dolphinPreviewPlugins(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation));
        auto *job = KIO::filePreview(items, QSize(256, 256), &plugins);
        QObject::connect(job, &KIO::PreviewJob::gotPreview, &folders, [&folders](const KFileItem &item, const QPixmap &preview) {
            folders.setThumbnail(item.localPath(), preview.toImage());
        });
        jobs->removeAll(nullptr);
        *jobs << job;
    });
    QObject::connect(&folders, &FoldersModel::thumbnailsCancelled, &folders, [jobs] {
        for (const QPointer<KIO::PreviewJob> &job : std::as_const(*jobs))
            if (job)
                job->kill();
        jobs->clear();
    });
}
