// Gurim OS — as miniaturas dos arquivos que a busca da grade acha: "image://miniatura/<url codificada>".
// Pelo KIO (os mesmos plugins do Dolphin: fotos, vídeos, PDF, documentos); o que não tem miniatura
// volta vazio e a grade fica com o ícone do tipo.
#pragma once

#include <KFileItem>
#include <KIO/PreviewJob>
#include <QCoreApplication>
#include <QImage>
#include <QImageReader>
#include <QFileInfo>
#include <QPointer>
#include <QQuickAsyncImageProvider>
#include <QQuickImageResponse>
#include <QQuickTextureFactory>
#include <QUrl>

class ThumbResponse : public QQuickImageResponse {
public:
    ThumbResponse(const QUrl &url, const QSize &wanted)
    {
        // O KIO só roda na linha principal.
        QPointer<ThumbResponse> self(this);
        QMetaObject::invokeMethod(qApp, [self, url, wanted] {
            if (self)
                self->start(url, wanted);
        }, Qt::QueuedConnection);
    }
    ~ThumbResponse() override
    {
        if (m_job)
            m_job->kill();
    }
    QQuickTextureFactory *textureFactory() const override
    {
        QImage image = m_image;
        if (image.isNull()) {
            image = QImage(1, 1, QImage::Format_ARGB32_Premultiplied);
            image.fill(Qt::transparent);
        }
        return QQuickTextureFactory::textureFactoryForImage(image);
    }

private:
    void start(const QUrl &url, const QSize &wanted)
    {
        const QSize size = wanted.isValid() && !wanted.isEmpty() ? wanted : QSize(256, 256);
        if (url.isLocalFile()) {
            QImageReader reader(url.toLocalFile());
            reader.setAutoTransform(true);
            const QSize original = reader.size();
            if (original.isValid() && !original.isEmpty())
                reader.setScaledSize(original.scaled(size, Qt::KeepAspectRatio));
            m_image = reader.read();
            if (!m_image.isNull()) {
                emit finished();
                return;
            }
        }
        KFileItemList items{KFileItem(url)};
        auto *job = KIO::filePreview(items, size, &m_plugins);
        job->setScaleType(KIO::PreviewJob::Scaled);
        m_job = job;
        QPointer<ThumbResponse> self(this);
        QObject::connect(job, &KIO::PreviewJob::gotPreview, job,
                         [self](const KFileItem &, const QPixmap &preview) {
                             if (self)
                                 self->m_image = preview.toImage();
                         });
        QObject::connect(job, &KJob::result, job, [self] {
            if (self)
                emit self->finished();
        });
    }

    QStringList m_plugins = KIO::PreviewJob::defaultPlugins();
    QPointer<KIO::PreviewJob> m_job;
    QImage m_image;
};

class ThumbProvider : public QQuickAsyncImageProvider {
public:
    QQuickImageResponse *requestImageResponse(const QString &id, const QSize &requestedSize) override
    {
        return new ThumbResponse(QUrl(QUrl::fromPercentEncoding(id.toUtf8())), requestedSize);
    }
};
