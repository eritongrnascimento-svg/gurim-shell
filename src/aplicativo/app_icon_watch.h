// Gurim OS: os ícones dos aplicativos na cor nova sem reabrir a Ilha. O KDE avisa a troca do tema
// de ícones (ou da cor de destaque dele) por org.kde.KIconLoader.iconChanged; as imagens
// "image://app/..." que já estão na tela são pedidas de novo ao provedor.
#pragma once

#include <QObject>
#include <QTimer>

class QQuickItem;

class AppIconWatch : public QObject {
    Q_OBJECT
public:
    explicit AppIconWatch(QObject *parent = nullptr);

    // Pede de novo as imagens de aplicativos de `item` e do que está dentro dele; quantas foram.
    static int reload(QQuickItem *item);

private Q_SLOTS:
    void iconChanged();

private:
    void reloadWindows();

    QTimer m_soon;
    QTimer m_later;
};
