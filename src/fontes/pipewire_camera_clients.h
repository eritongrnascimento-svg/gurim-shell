// Os clientes do PipeWire ligados a uma câmera em uso (`CameraClients`, camera_privacy.h; issue 105): o
// nome do app que abre a câmera pelo portal (navegador, Flatpak), que o /proc não diz (o /proc só vê o
// servidor). Só OBSERVA o registro: lê os nós `Video/Source` em estado "running", os links que saem deles
// e as propriedades dos clientes do outro lado (`application.name`, `application.process.id`,
// `pipewire.access.portal.app_id`); nunca cria um fluxo, nunca abre a câmera e nunca pede um formato. Só
// liga ao servidor enquanto `setWatching(true)`. Fica fora de ilha_fontes, só no aplicativo (ilha_som):
// nenhum teste chega ao PipeWire da sessão. Decisão 0002: a libpipewire é a API pública do PipeWire.
#pragma once

#include "camera_privacy.h"

#include <QSocketNotifier>
#include <QTimer>

#include <memory>

class PipeWireCameraClients : public CameraClients {
    Q_OBJECT
public:
    explicit PipeWireCameraClients(QObject *parent = nullptr);
    ~PipeWireCameraClients() override;

    void setWatching(bool watching) override;
    QString unavailable() const override { return m_unavailable; }
    QList<CameraClient> clients() const override;

    // Usado pelos retornos da libpipewire (dentro do .cpp).
    struct Impl;

private:
    void connectToServer();
    void disconnectFromServer();

    std::unique_ptr<Impl> m_impl;
    std::unique_ptr<QSocketNotifier> m_notifier;
    QTimer m_notify;
    QString m_unavailable;
};
