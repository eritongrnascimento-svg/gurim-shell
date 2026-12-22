// Throwaway prototype: exclusive zone, input mask, notification watcher.
#include <QGuiApplication>
#include <QRasterWindow>
#include <QPainter>
#include <QTimer>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusAbstractAdaptor>
#include <QDBusMessage>
#include <QVariantMap>
#include <LayerShellQt/Window>
#include <cstdio>
#include <cstdlib>

class Pill : public QRasterWindow {
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setCompositionMode(QPainter::CompositionMode_Source);
        p.fillRect(QRect(QPoint(0, 0), size()), Qt::transparent);
        p.setRenderHint(QPainter::Antialiasing);
        p.setBrush(Qt::black); p.setPen(Qt::NoPen);
        p.drawRoundedRect(QRect(45, 6, 610, 30), 15, 15);
    }
    void mousePressEvent(QMouseEvent *) override { std::puts("PILL_CLICK"); std::fflush(stdout); }
};

class Watcher : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.NotificationWatcher")
public:
    explicit Watcher(QObject *p) : QDBusAbstractAdaptor(p) {}
public Q_SLOTS:
    void Notify(uint id, const QString &app, uint, const QString &, const QString &summary,
                const QString &body, const QStringList &, const QVariantMap &, int) {
        std::printf("WATCHER_NOTIFY id=%u app=%s summary=%s body=%s\n", id, qPrintable(app),
                    qPrintable(summary), qPrintable(body)); std::fflush(stdout);
    }
    void CloseNotification(uint id) { std::printf("WATCHER_CLOSE id=%u\n", id); std::fflush(stdout); }
};

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    Pill w;
    QSurfaceFormat f; f.setAlphaBufferSize(8); w.setFormat(f);
    int extra = argc > 1 ? atoi(argv[1]) : 0; w.resize(argc > 2 ? atoi(argv[2]) : 700, 60);
    auto *ls = LayerShellQt::Window::get(&w);
    ls->setLayer(LayerShellQt::Window::LayerTop);
    ls->setAnchors(LayerShellQt::Window::Anchors(LayerShellQt::Window::AnchorTop | LayerShellQt::Window::Anchor(extra)));
    ls->setExclusiveZone(36); if (argc > 3) ls->setExclusiveEdge(LayerShellQt::Window::AnchorTop);
    ls->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
    ls->setScope(QStringLiteral("ilha-proto"));
    w.setMask(QRegion(QRect(45, 6, 610, 30)));
    w.show();

    QObject host; new Watcher(&host);
    auto bus = QDBusConnection::sessionBus();
    std::printf("REGISTER_OBJECT %d\n", bus.registerObject("/NotificationWatcher", &host));
    QDBusInterface nm("org.freedesktop.Notifications", "/org/freedesktop/Notifications",
                      "org.kde.NotificationManager", bus);
    auto r = nm.call("RegisterWatcher");
    std::printf("REGISTER_WATCHER %s %s\n", r.type() == QDBusMessage::ErrorMessage ? "ERROR" : "OK",
                qPrintable(r.errorMessage()));
    std::fflush(stdout);
    QTimer::singleShot(9000, &app, [&] { nm.call("UnRegisterWatcher"); app.quit(); });
    return app.exec();
}
#include "main.moc"
