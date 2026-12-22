// Gurim OS: o espaço que a Ilha ocupa em cada borda de cada tela, informado ao desktop do Plasma para os
// atalhos da área de trabalho não ficarem por trás dela. O Plasma só desconta os painéis dele
// (availableScreenRect); a Ilha (barra, ilha, entalhes e Dock) é outro cliente do layer-shell. O desktop
// do Gurim (main.qml do org.kde.desktopcontainment, desviado no Gurim OS) soma as margens gurimMargem*
// que chegam por aqui, pelo script do plasmashell (org.kde.PlasmaShell.evaluateScript).
#pragma once

#include <QDBusConnection>
#include <QHash>
#include <QMargins>
#include <QObject>
#include <QRect>
#include <QTimer>

class DesktopMargins : public QObject
{
    Q_OBJECT
public:
    explicit DesktopMargins(const QDBusConnection &bus, QObject *parent = nullptr);

    // A parte de uma peça (`ilha`, `dock`) nesta tela; as peças da mesma tela se juntam pela maior em
    // cada borda. Só manda ao plasmashell o que mudou, juntando mudanças seguidas.
    void set(const QRect &screen, const QString &piece, const QMargins &margins);
    void forget(const QRect &screen, const QString &piece);

    // O script de uma tela (público para os testes).
    static QString script(const QRect &screen, const QMargins &margins);
    QMargins total(const QRect &screen) const;

private:
    void send();
    static QString key(const QRect &screen);

    QDBusConnection m_bus;
    QHash<QString, QRect> m_screens;
    QHash<QString, QHash<QString, QMargins>> m_pieces;
    QHash<QString, QMargins> m_sent;
    QTimer m_timer;
};
