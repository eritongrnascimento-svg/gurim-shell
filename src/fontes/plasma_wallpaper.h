// O papel de parede do Plasma por tela, pelo plasmashell (org.kde.PlasmaShell.evaluateScript, o
// mesmo que o plasma-apply-wallpaperimage usa): a área de trabalho da atividade atual cuja tela
// tem a geometria dada, ou todas se nenhuma tem (mod: SetMonitorWallpaper, 72683). Antes da
// troca, como o mod lê o IDesktopWallpaper (72715-72725), lê como o Plasma põe a imagem na tela
// (FillMode, os modos do Image do Qt) e a cor em volta. Sem o plasmashell no barramento, não está
// disponível (decisão 0002). Testado contra um plasmashell simulado no barramento privado.
#pragma once

#include <QColor>
#include <QDBusConnection>
#include <QObject>
#include <QRect>

#include <functional>

class PlasmaWallpaper : public QObject {
    Q_OBJECT
public:
    explicit PlasmaWallpaper(const QDBusConnection &bus, QObject *parent = nullptr);

    bool available() const { return m_available; }

    // Os padrões do org.kde.image (config/main.xml): recortada para encher, e branco.
    struct Look {
        int fillMode = 2;
        QColor color = Qt::white;
        bool brightWallpaper = false;
        // Gurim OS: o brilho (0 a 1) das faixas de cima e de baixo do papel de parede, onde ficam a ilha e a
        // dock; -1 quando não deu para medir.
        double topLuma = -1;
        double bottomLuma = -1;
    };
    // `done` sempre vem, com os padrões se o plasmashell não respondeu.
    void readLook(const QRect &screen, std::function<void(const Look &)> done);
    // `done` sempre vem, tenha a troca dado certo ou não.
    void set(const QRect &screen, const QString &path, std::function<void()> done);

signals:
    void availableChanged();

private:
    void evaluate(const QString &script, std::function<void(const QString &)> done);
    void setAvailable(bool available);

    QDBusConnection m_bus;
    bool m_available = false;
};
