// Os indicadores de privacidade da ilha (islandPrivacy; mod: PrivacyUse, 58792, o item, 105761 e
// 101394, a dica, PrivacyText, 110916, e OnPrivacy, 110663): um ícone para cada coisa em uso, o
// microfone, a câmera e a localização (nesta ordem), cada um com os apps que a usam. O item só
// existe com algo em uso; quando a câmera passa a ser usada, anéis saem do ícone dela por 4,8 s, um
// a cada 1,6 s (mod: kCameraBlinkSeconds e kCameraRingSeconds, 58808-58810). Quem fala com o sistema
// é o aplicativo (o sinal settingsRequested): o que está em uso vem de quem o lê (privacy_binding.h).
#pragma once

#include <QObject>
#include <QString>
#include <QStringList>

// Os apps usando cada um, juntos ("Discord, Chrome"), vazio quando nenhum (mod: PrivacyUse, 58792).
struct PrivacyUse {
    QString microphone;
    QString camera;
    QString location;
    bool any() const { return !microphone.isEmpty() || !camera.isEmpty() || !location.isEmpty(); }
    bool operator==(const PrivacyUse &) const = default;
};

class PrivacyModel : public QObject {
    Q_OBJECT
    // O que está em uso, na ordem do mod: "microphone", "camera" e "location".
    Q_PROPERTY(QStringList kinds READ kinds NOTIFY changed)
    Q_PROPERTY(bool any READ any NOTIFY changed)
    // A dica de todos (mod: 110916): "Microfone: Discord  ·  Câmera: Chrome".
    Q_PROPERTY(QString text READ text NOTIFY changed)
    // Há quanto tempo a câmera começou a ser usada, enquanto os anéis saem (0 a 4,8 s); -1 fora disso.
    Q_PROPERTY(double cameraAge READ cameraAge NOTIFY cameraAgeChanged)

public:
    using QObject::QObject;

    // Quanto duram os anéis e o intervalo entre eles (mod: 58808-58810).
    static constexpr double kBlinkSeconds = 4.8;
    static constexpr double kRingSeconds = 1.6;

    void setUse(const PrivacyUse &use);
    const PrivacyUse &use() const { return m_use; }

    QStringList kinds() const;
    bool any() const { return m_use.any(); }
    QString text() const;
    double cameraAge() const { return m_cameraAge; }
    // Os apps de um ("microphone", "camera", "location"), ou nada.
    Q_INVOKABLE QString appsOf(const QString &kind) const;
    // O nome de um ("Microfone").
    Q_INVOKABLE static QString nameOf(const QString &kind);

    // Passa o tempo dos anéis da câmera.
    void advance(double seconds);

    // O clique num ícone (mod: 118403-118415): a página dele nas Configurações; "" abre a geral.
    Q_INVOKABLE void open(const QString &kind);

signals:
    void changed();
    void cameraAgeChanged();
    void settingsRequested(const QString &kind);

private:
    PrivacyUse m_use;
    double m_cameraAge = -1;
};
