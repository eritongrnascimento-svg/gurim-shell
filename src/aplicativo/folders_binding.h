// Liga as pastas e lugares de uma ilha ao que fica guardado e às fontes do sistema. Os fixados,
// os ícones deles e a última ordem ficam em `store`, as configurações da ilha principal, para
// todas as ilhas (mod: valores da conta, não do perfil: folderPins, folderLooks e folderOrder,
// 99017 e 99026), lidos dali e gravados ali. Usado pelo aplicativo e pelos testes.
#pragma once

#include "armazenamento/settings_store.h"
#include "modelo/island_model.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QStorageInfo>

#include <sys/xattr.h>

namespace dolphinview {
// Os números de uma data como o KConfig a grava ("2026,11,2,10,0,0.123"), para comparar.
inline QList<int> stamp(const QString &text)
{
    QList<int> numbers;
    for (const QString &part : text.split(QRegularExpression(QStringLiteral("[,.]"))))
        numbers << part.trimmed().toInt();
    return numbers;
}
// Um valor de um texto como o .directory: `group` e `key`; vazio sem ele.
inline QString entry(const QByteArray &text, QLatin1String group, QLatin1String key)
{
    QString in;
    for (const QByteArray &raw : text.split('\n')) {
        const QString line = QString::fromUtf8(raw).trimmed();
        if (line.startsWith(u'[') && line.endsWith(u']'))
            in = line.mid(1, line.size() - 2);
        else if (in == group && line.section(u'=', 0, 0).trimmed() == key)
            return line.section(u'=', 1).trimmed();
    }
    return {};
}
// As propriedades guardadas para a pasta `dir`: o atributo estendido que o Dolphin grava, ou o
// .directory dela.
inline QByteArray stored(const QString &dir)
{
    const QByteArray path = QFile::encodeName(dir);
    const char *name = "user.kde.fm.viewproperties#1";
    const ssize_t size = getxattr(path.constData(), name, nullptr, 0);
    if (size > 0) {
        QByteArray text(size, '\0');
        if (getxattr(path.constData(), name, text.data(), size) == size)
            return text;
    }
    QFile file(dir + QLatin1String("/.directory"));
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}
} // namespace dolphinview

// Se o Dolphin mostra os ocultos na pasta `folder` (ViewProperties do Dolphin 26.08). Com
// GlobalViewProps (ligado de saída), as propriedades globais. Sem ele, as da pasta: na própria
// pasta, ou em view_properties/local/<caminho> fora da pasta pessoal ou sem escrita; ausentes ou
// mais antigas que o último "aplicar a todas as pastas" (ViewPropsTimestamp), as globais.
inline bool dolphinShowsHidden(const QString &folder, const QString &home, const QString &dataDir, const QString &configDir)
{
    using namespace dolphinview;
    QFile rc(configDir + QLatin1String("/dolphinrc"));
    const QByteArray general = rc.open(QIODevice::ReadOnly) ? rc.readAll() : QByteArray();
    const QString views = dataDir + QLatin1String("/dolphin/view_properties/");
    QByteArray props;
    if (entry(general, QLatin1String("General"), QLatin1String("GlobalViewProps")) == QLatin1String("false")) {
        const bool inHome = folder == home || folder.startsWith(home + u'/');
        props = stored(inHome && QFileInfo(folder).isWritable() ? folder : views + QLatin1String("local") + folder);
        const QString applied = entry(general, QLatin1String("General"), QLatin1String("ViewPropsTimestamp"));
        if (!props.isEmpty() && !applied.isEmpty()
            && stamp(entry(props, QLatin1String("Dolphin"), QLatin1String("Timestamp"))) < stamp(applied))
            props.clear();
    }
    if (props.isEmpty())
        props = stored(views + QLatin1String("global"));
    return entry(props, QLatin1String("Settings"), QLatin1String("HiddenFilesShown")) == QLatin1String("true");
}

// As fontes reais: as pastas conhecidas do usuário (XDG), os lugares do Dolphin, o cache de
// miniaturas freedesktop, as unidades montadas e se o Dolphin mostra os ocultos.
inline void useSystemFolders(FoldersModel &folders)
{
    auto known = [](QStandardPaths::StandardLocation location) { return QStandardPaths::writableLocation(location); };
    folders.setKnownFolders({{QStringLiteral("desktop"), known(QStandardPaths::DesktopLocation)},
                             {QStringLiteral("documents"), known(QStandardPaths::DocumentsLocation)},
                             {QStringLiteral("downloads"), known(QStandardPaths::DownloadLocation)},
                             {QStringLiteral("pictures"), known(QStandardPaths::PicturesLocation)},
                             {QStringLiteral("music"), known(QStandardPaths::MusicLocation)},
                             {QStringLiteral("videos"), known(QStandardPaths::MoviesLocation)},
                             {QStringLiteral("home"), QDir::homePath()}});
    const QString data = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    folders.setPlacesFile(data + QLatin1String("/user-places.xbel"));
    folders.setThumbnailRoot(QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation)
                             + QLatin1String("/thumbnails"));
    // Mod: os ocultos como o Explorador os mostra (SSF_SHOWALLOBJECTS, 67374); aqui, como o
    // Dolphin os mostra em cada pasta.
    const QString config = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    folders.setShowHidden([home = QDir::homePath(), data, config](const QString &folder) {
        return dolphinShowsHidden(folder, home, data, config);
    });
    // "Este computador" (mod 67350): as unidades montadas onde o usuário guarda arquivos, com o
    // rótulo delas.
    folders.setVolumes([] {
        QList<std::pair<QString, QString>> volumes;
        for (const QStorageInfo &volume : QStorageInfo::mountedVolumes()) {
            const QString root = volume.rootPath();
            const bool userVolume = root == QLatin1String("/") || root.startsWith(QLatin1String("/run/media/"))
                || root.startsWith(QLatin1String("/media/")) || root.startsWith(QLatin1String("/mnt/"));
            if (!volume.isValid() || !volume.isReady() || !userVolume || !volume.device().startsWith("/dev/"))
                continue;
            const QString label = volume.name().isEmpty() ? QCoreApplication::translate("FoldersModel", "Unidade") : volume.name();
            volumes.append({label + QLatin1String(" (") + root + u')', root});
        }
        return volumes;
    });
}

inline void bindFolders(SettingsStore &store, IslandModel &model)
{
    FoldersModel *folders = model.folders();
    const QString pins = QStringLiteral("folderPins"), looks = QStringLiteral("folderLooks"),
                  order = QStringLiteral("folderOrder");
    auto read = [&store, folders, pins, looks, order] {
        folders->setPinsText(store.value(pins).toString());
        folders->setLooksText(store.value(looks).toString());
        folders->setOrderValue(store.value(order).toInt());
    };
    read();
    QObject::connect(&store, &SettingsStore::valueChanged, folders, [read, pins, looks, order](const QString &key) {
        if (key == pins || key == looks || key == order)
            read();
    });
    QObject::connect(folders, &FoldersModel::pinsChosen, &store, [&store, pins](const QString &text) { store.setValue(pins, text); });
    QObject::connect(folders, &FoldersModel::looksChosen, &store, [&store, looks](const QString &text) { store.setValue(looks, text); });
    QObject::connect(folders, &FoldersModel::orderChosen, &store, [&store, order](int value) { store.setValue(order, value); });
}
