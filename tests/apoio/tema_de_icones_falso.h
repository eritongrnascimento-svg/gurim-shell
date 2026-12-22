// Um tema de ícones falso para os testes dos ícones dos aplicativos (issue 119): um ícone vermelho
// de 32 px, "ilha-falso", e um .desktop "entrada" que o usa. Vale enquanto o objeto viver.
#pragma once

#include <QDir>
#include <QFile>
#include <QIcon>
#include <QImage>
#include <QTemporaryDir>

inline const QString kIcone = QStringLiteral("ilha-falso");

// Um tema com um só ícone vermelho de 32 px, e um .desktop "entrada" que o usa.
struct TemaFalso {
    QTemporaryDir pasta;
    QString antes;
    TemaFalso()
    {
        const QString raiz = pasta.path();
        QDir().mkpath(raiz + QLatin1String("/icons/ilha-teste/32x32/apps"));
        QDir().mkpath(raiz + QLatin1String("/share/applications"));
        QFile indice(raiz + QLatin1String("/icons/ilha-teste/index.theme"));
        if (indice.open(QIODevice::WriteOnly))
            indice.write("[Icon Theme]\nName=ilha-teste\nDirectories=32x32/apps\n\n"
                         "[32x32/apps]\nSize=32\nType=Fixed\n");
        QImage vermelho(32, 32, QImage::Format_ARGB32);
        vermelho.fill(Qt::red);
        vermelho.save(raiz + QLatin1String("/icons/ilha-teste/32x32/apps/") + kIcone + QLatin1String(".png"));
        QFile entrada(raiz + QLatin1String("/share/applications/entrada.desktop"));
        if (entrada.open(QIODevice::WriteOnly))
            entrada.write("[Desktop Entry]\nType=Application\nName=Entrada\nIcon=ilha-falso\nExec=true\n");
        QIcon::setThemeSearchPaths({raiz + QLatin1String("/icons")});
        QIcon::setThemeName(QStringLiteral("ilha-teste"));
        qputenv("XDG_DATA_DIRS", (raiz + QLatin1String("/share")).toUtf8());
    }
};
