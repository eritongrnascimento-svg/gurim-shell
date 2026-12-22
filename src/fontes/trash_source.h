// A lixeira do sistema (mod: SHQueryRecycleBin, SHEmptyRecycleBin e o SHChangeNotifyRegister que
// a vigia, 60518-60540 e 101964-102008), pela especificação freedesktop da lixeira: cada lixeira
// é uma pasta com `files` (o que foi apagado) e `info` (um .trashinfo de cada); a do usuário em
// $XDG_DATA_HOME/Trash e, em cada volume montado, $topdir/.Trash/$uid ou $topdir/.Trash-$uid.
// Conta e esvazia só as pastas que recebe, numa thread; avisa quando elas mudam. Os testes dão
// pastas temporárias: nunca tocam a lixeira real.
//
// shortcut: não é o KIO (trash:/), porque o esvaziar do KIO esvazia a lixeira de todos os volumes
// montados e um teste com ele esvaziaria a do usuário; o resultado é o mesmo, e o trashrc que o
// Dolphin vigia é atualizado aqui (updateStatusFile).
#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QStringList>
#include <QTimer>

class TrashSource : public QObject {
    Q_OBJECT
public:
    // Mod: kRecycleSettleMs (27889): contada de novo um instante depois de ela mudar.
    static constexpr int kSettleMs = 600;

    // `roots`: as pastas das lixeiras; `statusFile`: o trashrc do KDE, ou vazio.
    explicit TrashSource(const QStringList &roots, const QString &statusFile = {}, QObject *parent = nullptr);

    // As lixeiras do usuário (a pessoal e as dos volumes montados) e o trashrc (mod:
    // FOLDERID_RecycleBinFolder, 101987).
    static QString homeRoot();
    static QStringList systemRoots();
    static QString systemStatusFile();

    // Itens (as entradas de `files`) e tamanho em KB (arquivos, sem seguir links), as de todas as
    // pastas somadas. Quem chama pode estar numa thread.
    struct Count {
        qlonglong items = 0;
        qlonglong kilobytes = 0;
    };
    static Count count(const QStringList &roots);
    // Apaga o que está em `files`, `info` e o directorysizes; falso se algo ficou.
    static bool empty(const QStringList &roots);

    // Começa a vigiar e conta (mod: UpdateRecycleWatch, 101964).
    void start();
    void stop();
    // Conta de novo; se uma contagem corre, uma depois dela (mod: StartRecycleCount, 102040).
    void recount();
    // Esvazia numa thread (mod: RecycleEmptyProc, 60531) e diz em emptied.
    void emptyAll();

signals:
    void counted(qlonglong items, qlonglong kilobytes);
    void emptied(bool ok);

private:
    void watch();
    void updateStatusFile(bool isEmpty) const;

    QStringList m_roots;
    QString m_statusFile;
    QFileSystemWatcher m_watcher;
    QTimer m_settle;
    bool m_counting = false, m_again = false, m_emptying = false;
};
