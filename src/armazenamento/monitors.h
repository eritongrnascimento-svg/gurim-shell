// As telas e as ilhas nelas (aba Monitores; mod: WantedMonitor, CheckMonitor e LayoutMonitors,
// 100797 a 100970 e 84651 a 84830), sobre o armazenamento e com as chaves do mod:
// islandAllMonitors, islandFollowMouse, islandMonitor, notifyMainIsland, notifyScreens e
// monitorProfiles. As telas vêm de fora (o aplicativo lê QGuiApplication::screens()): os testes
// dão telas simuladas.
#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QRect>
#include <QStringList>
#include <QTimer>
#include <QVariant>
#include <functional>

class SettingsStore;

// Uma tela: o nome do conector (QScreen::name) e onde ela fica no arranjo.
struct ScreenSpot {
    QString name;
    QRect geometry;
};

// Uma ilha que deve existir: em que tela, se é a principal, se mostra as notificações (os
// avisos) e o perfil próprio (-1: igual à principal).
struct IslandSpot {
    QString screen;
    bool main = false;
    bool notifies = true;
    int profile = -1;
    bool operator==(const IslandSpot &) const = default;
};

class Monitors : public QObject {
    Q_OBJECT
    // O mapa: [{name, number, geometry, island}], na ordem das telas; `island` é "Ilha
    // principal", "Ilha" ou vazio.
    Q_PROPERTY(QVariantList screens READ screens NOTIFY changed)
    Q_PROPERTY(int mode READ mode NOTIFY changed)
    // Por que "Segue o mouse" não vale agora; vazio quando vale.
    Q_PROPERTY(QString followMissing READ followMissing NOTIFY changed)
    // Com uma ilha em cada tela, um cartão por ilha, a principal primeiro:
    // [{title, name, main, notifies, profile}]; `name` vazio na principal.
    Q_PROPERTY(QVariantList cards READ cards NOTIFY changed)
public:
    enum Mode { One, Every, FollowMouse };
    Q_ENUM(Mode)
    // Mod: 0,4 s com o mouse na outra tela antes de a ilha ir; olhado de novo a cada 250 ms
    // (kMonitorCheckMs) enquanto ela não pode ir.
    static constexpr int kFollowWaitMs = 400;
    static constexpr int kCheckMs = 250;

    explicit Monitors(SettingsStore *store, QObject *parent = nullptr);

    // As telas, na ordem do sistema, e o nome da principal do sistema.
    void setScreens(const QList<ScreenSpot> &screens, const QString &primary);
    // A tela com o mouse (o script do KWin); vazio sem a informação.
    void setMouseScreen(const QString &name);
    // A ilha principal tem entalhes: não segue o mouse (mod: NotchCountWanted).
    void setNotches(bool notches);
    // A principal está em uso (um painel aberto, um aviso, um arraste): só muda de tela depois.
    void setBusy(std::function<bool()> busy) { m_busy = std::move(busy); }
    // Os perfis que existem: um perfil apagado volta a "igual à principal".
    void setProfileIds(const QList<int> &ids);

    QList<IslandSpot> islands() const;
    QList<ScreenSpot> screenList() const { return m_screens; }
    QVariantList screens() const;
    int mode() const;
    QString followMissing() const;
    QVariantList cards() const;

    // Os três botões de "Onde a ilha aparece"; com entalhes, "Segue o mouse" não faz nada.
    Q_INVOKABLE void setMode(int mode);
    // Um clique no mapa: a ilha principal vai para essa tela.
    Q_INVOKABLE void choose(const QString &screen);
    // A ilha da tela mostra as notificações; tela vazia: a principal.
    Q_INVOKABLE void setNotifies(const QString &screen, bool on);
    // O perfil da ilha da tela; -1: igual à principal.
    Q_INVOKABLE void setProfile(const QString &screen, int id);

signals:
    void changed();
    // A lista de islands() mudou.
    void islandsChanged();

private:
    bool option(const char *key) const;
    QString text(const char *key) const;
    bool has(const QString &screen) const;
    int number(const QString &screen) const;
    bool following() const;
    QString wanted() const;
    int profileOf(const QString &screen) const;
    void check();
    void update();

    SettingsStore *m_store;
    QList<ScreenSpot> m_screens;
    QString m_primary;
    QString m_mouse;
    bool m_notches = false;
    QList<int> m_profileIds;
    std::function<bool()> m_busy;
    // A tela da principal agora, e a que ela quer desde quando.
    QString m_main;
    QString m_pending;
    QElapsedTimer m_pendingSince;
    QTimer m_retry;
    QList<IslandSpot> m_islands;
};
