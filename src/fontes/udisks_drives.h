// Os pendrives pelo UDisks2 (org.freedesktop.UDisks2, no barramento do sistema; sem Solid): os
// volumes de discos removíveis ou do barramento USB (mod: o DrivesThreadProc, 59655, que lista as
// letras removíveis ou USB), listados de novo a cada mudança, como o mod lista de novo a cada
// WM_DEVICECHANGE (110930). Montar, desmontar e ejetar são do UDisks2, e o polkit cuida da
// permissão. Quem pede o barramento é quem constrói: o aplicativo passa o do sistema; os testes,
// um barramento privado com um UDisks2 simulado, e nada de verdade é montado nem ejetado. Sem
// o UDisks2 no barramento, não está disponível (decisão 0002).
#pragma once

#include "modelo/drives_state.h"

#include <QDBusConnection>
#include <QList>
#include <QMap>
#include <QObject>
#include <QSet>

#include <functional>
#include <memory>

class UdisksDrives : public QObject {
    Q_OBJECT
public:
    explicit UdisksDrives(const QDBusConnection &bus, QObject *parent = nullptr);

    // O UDisks2 está no barramento (rodando, ou que o barramento sabe iniciar).
    bool available() const { return m_available; }
    QList<DriveInfo> drives() const { return m_drives; }

    // Lista só enquanto alguém quer (mod: UsbDrivesWatched e UpdateDrivesWatch, 111617-111641):
    // com cada ilha querendo por uma das duas opções; sem ninguém, a lista esvazia.
    void setWanted(QObject *client, bool wanted);
    bool watching() const { return !m_clients.isEmpty(); }

    // O ponto de montagem do volume, montando-o antes se preciso (mod: abrir a letra, 59984);
    // vazio se não deu. `done` sempre vem.
    void open(const QString &key, std::function<void(const QString &path)> done);
    // Desmonta tudo do dispositivo e o desliga (mod: EjectThreadProc, 59781; o "pode remover" é
    // o veto vazio do CM_Request_Device_Eject): `removable` falso é "em uso" ou outra recusa. A
    // recusa é tentada 3 vezes, `retryMs` entre elas (59847-59862). `done` sempre vem.
    void eject(const QString &key, std::function<void(bool removable)> done);
    void setRetryDelay(int ms) { m_retryMs = ms; }

signals:
    void availableChanged();
    void changed();
    // Um volume novo na lista, fora a primeira listagem (mod: DriveJob::arrived, 59616).
    void arrived(const DriveInfo &drive);

private slots:
    void refresh();

private:
    struct Job;
    void setAvailable(bool available);
    void rebuild();
    void unmountThenPowerOff(const std::shared_ptr<Job> &job);
    void powerOff(const std::shared_ptr<Job> &job);
    void retryOrFail(const std::shared_ptr<Job> &job);

    QDBusConnection m_bus;
    bool m_available = false;
    bool m_listing = false;
    bool m_again = false;
    bool m_listedOnce = false;
    int m_retryMs = 300;
    QSet<QObject *> m_clients;
    QList<DriveInfo> m_drives;
    // O que o UDisks2 disse na última listagem: objeto → interface → propriedades.
    QMap<QString, QMap<QString, QVariantMap>> m_objects;
};
