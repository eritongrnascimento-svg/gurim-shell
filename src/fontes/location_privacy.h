// Os apps usando a localização, pelo GeoClue2 (org.freedesktop.GeoClue2, o serviço público de
// localização do Linux, no barramento do sistema), no lugar do registro de apps do Windows que o
// mod vigia (a chave CapabilityAccessManager\ConsentStore, `LastUsedTimeStop` 0, com
// RegNotifyChangeKeyValue; AppsUsing, 58833, e ConsentInUse, 58814). O Manager diz só se alguém usa
// (`InUse`); quem usa vem dos clientes dele (`/org/freedesktop/GeoClue2/Client/N`, `Active` e
// `DesktopId`). O barramento entra pelo construtor: o aplicativo passa o do sistema e os testes um
// serviço falso no privado, e a ilha nunca pede um cliente nem uma posição (isso ligaria o serviço
// de localização do usuário). Sem o GeoClue2 instalado, não está disponível (decisão 0002).
#pragma once

#include "privacy_source.h"

#include <QDBusConnection>

class LocationPrivacy : public PrivacySource {
    Q_OBJECT
public:
    explicit LocationPrivacy(const QDBusConnection &bus, QObject *parent = nullptr);

    // O nome a mostrar de um `DesktopId` ("org.mozilla.firefox" → "Firefox", se há o .desktop).
    static QString nameOf(const QString &desktopId);

protected:
    void start() override;
    void stop() override;

private slots:
    void refresh();

private:
    void finish(const QStringList &apps);
    void readClients();

    QDBusConnection m_bus;
    int m_serial = 0; // descarta a resposta de uma leitura que já foi trocada por outra
};
