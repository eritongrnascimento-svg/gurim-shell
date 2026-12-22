// Um pendrive como a fonte do sistema (UDisks2) o informa, em valores simples: o que o modelo dos
// pendrives mostra. No mod é um RemovableDrive (letra e rótulo, 59600); aqui a letra vira o
// nome do dispositivo (sdb1), que é o que o gerenciador de arquivos também mostra.
#pragma once

#include <QMetaType>
#include <QString>

struct DriveInfo {
    // O objeto do volume no UDisks2: o que identifica o pendrive entre uma lista e a próxima.
    QString key;
    QString label;
    // O nome do dispositivo, no lugar da letra do Windows ("sdb1").
    QString device;
    qulonglong size = 0;
    bool mounted = false;
    bool operator==(const DriveInfo &) const = default;
};
Q_DECLARE_METATYPE(DriveInfo)
