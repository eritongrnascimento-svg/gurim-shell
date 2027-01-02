// Gurim OS: a foto da pessoa, no botão da conta do menu de apps: "image://perfil/<revisão>/<raio>". Quadrada, pelo meio,
// com os cantos no raio pedido. Sem foto, um pixel transparente: quem desenha põe o ícone.
#pragma once

#include <QDir>
#include <QFileInfo>
#include <QImageReader>
#include <QPainter>
#include <QPainterPath>
#include <QQuickImageProvider>

class ProfileImageProvider : public QQuickImageProvider {
public:
    ProfileImageProvider() : QQuickImageProvider(QQuickImageProvider::Image) {}

    // A do AccountsService (a das Configurações e da tela de entrada) e, sem ela, a do costume antigo.
    static QString file()
    {
        for (const QString &path : {QStringLiteral("/var/lib/AccountsService/icons/") + qEnvironmentVariable("USER"),
                                    QDir::homePath() + QStringLiteral("/.face.icon"), QDir::homePath() + QStringLiteral("/.face")})
            if (const QFileInfo info(path); info.isFile() && info.isReadable())
                return path;
        return {};
    }

    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override
    {
        const int side = std::clamp(requestedSize.width(), 16, 512);
        QImage out(1, 1, QImage::Format_ARGB32_Premultiplied);
        out.fill(Qt::transparent);
        QImageReader reader(file());
        reader.setAutoTransform(true);
        reader.setDecideFormatFromContent(true); // a do AccountsService não tem extensão
        const QImage photo = reader.fileName().isEmpty() ? QImage() : reader.read();
        if (!photo.isNull()) {
            const QImage fit = photo.scaled(side, side, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
            out = QImage(side, side, QImage::Format_ARGB32_Premultiplied);
            out.fill(Qt::transparent);
            QPainter p(&out);
            p.setRenderHint(QPainter::Antialiasing);
            QPainterPath shape;
            const double radius = id.section(QLatin1Char('/'), -1).toDouble();
            shape.addRoundedRect(QRectF(0, 0, side, side), radius, radius);
            p.setClipPath(shape);
            p.drawImage((side - fit.width()) / 2, (side - fit.height()) / 2, fit);
        }
        if (size)
            *size = out.size();
        return out;
    }
};
