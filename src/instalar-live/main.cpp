// gurim-instalar-live: na sessão live do Gurim OS, o gaturamo entrega o botão "Instalar o Gurim OS"
// (Voo.qml). Fora da live (sem boot=casper) não faz nada. Uma superfície layer-shell do tamanho da tela,
// por cima das janelas; os cliques passam por ela, menos na área do botão depois que ele pousa.
// GURIM_INSTALAR_FORCAR=1 o mostra fora da live. GURIM_INSTALAR_FOTOS=<pasta>: sem layer-shell e sem a conferência da live, fotografa o voo em
// <pasta>/voo-N.png e sai (a prévia fora da tela, com QT_QPA_PLATFORM=offscreen).
#include <LayerShellQt/Shell>
#include <LayerShellQt/Window>

#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QProcess>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickView>
#include <QRegion>
#include <QScreen>
#include <QTimer>

namespace {

bool naLive()
{
    QFile cmdline(QStringLiteral("/proc/cmdline"));
    return cmdline.open(QIODevice::ReadOnly) && cmdline.readAll().split(' ').contains("boot=casper");
}

bool instaladorAberto()
{
    QProcess p;
    p.start(QStringLiteral("pgrep"), {QStringLiteral("-x"), QStringLiteral("calamares")});
    return p.waitForFinished(2000) && p.exitCode() == 0;
}

class App : public QObject
{
    Q_OBJECT
public:
    using QObject::QObject;
    Q_INVOKABLE void instalar()
    {
        QProcess::startDetached(QStringLiteral("gurim-instalar"), {});
        // O instalador cobre a tela: o botão sai de cena e volta só num login novo.
        QTimer::singleShot(400, qApp, &QCoreApplication::quit);
    }
    Q_INVOKABLE void fechar() { qApp->quit(); }
};

} // namespace

int main(int argc, char **argv)
{
    const QString fotos = qEnvironmentVariable("GURIM_INSTALAR_FOTOS");
    // GURIM_INSTALAR_FORCAR=1: mostra fora da live também (para testar numa sessão instalada).
    const bool forcar = qEnvironmentVariableIntValue("GURIM_INSTALAR_FORCAR") == 1;
    if (fotos.isEmpty() && ((!naLive() && !forcar) || instaladorAberto()))
        return 0;
    if (fotos.isEmpty())
        LayerShellQt::Shell::useLayerShell();
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("gurim-instalar-live"));
    app.setDesktopFileName(QStringLiteral("gurim-instalar-live"));
    App ponte;

    QQuickView view;
    view.setColor(Qt::transparent);
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.setInitialProperties({{QStringLiteral("app"), QVariant::fromValue(static_cast<QObject *>(&ponte))}});
    if (fotos.isEmpty()) {
        auto *layer = LayerShellQt::Window::get(&view);
        layer->setLayer(LayerShellQt::Window::LayerTop);
        layer->setAnchors(LayerShellQt::Window::Anchors(LayerShellQt::Window::AnchorTop | LayerShellQt::Window::AnchorBottom
                                                         | LayerShellQt::Window::AnchorLeft | LayerShellQt::Window::AnchorRight));
        layer->setExclusiveZone(-1);
        layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
        layer->setScope(QStringLiteral("gurim-instalar"));
        if (QScreen *tela = QGuiApplication::primaryScreen())
            view.resize(tela->size());
        // No voo, o mouse passa direto para o que está embaixo.
        view.setFlag(Qt::WindowTransparentForInput, true);
    } else {
        view.resize(1920, 1080);
    }
    view.setSource(QUrl(QStringLiteral("qrc:/gurim-instalar/Voo.qml")));
    if (view.status() != QQuickView::Ready)
        return 1;
    QQuickItem *raiz = view.rootObject();

    auto pegarOMouse = [&view, raiz] {
        if (!raiz->property("pousou").toBool())
            return;
        // Depois do pouso, só a área do botão recebe o mouse; o resto da tela continua livre.
        view.setFlag(Qt::WindowTransparentForInput, false);
        view.setMask(QRegion(raiz->property("areaDoBotao").toRectF().toAlignedRect()));
        view.requestUpdate();
    };
    if (fotos.isEmpty()) {
        QObject::connect(raiz, &QQuickItem::widthChanged, raiz, pegarOMouse);
        QTimer *seguir = new QTimer(&view);
        seguir->setInterval(200);
        QObject::connect(seguir, &QTimer::timeout, raiz, pegarOMouse);
        seguir->start();
        // Uns segundos depois do login: o papel de parede e a Shell já estão na tela.
        QTimer::singleShot(3500, &view, [&view] { view.show(); });
    } else {
        QDir().mkpath(fotos);
        view.show();
        const QList<int> momentos = {700, 1500, 2300, 3000, 3500, 3900, 4600, 6500};
        for (int i = 0; i < momentos.size(); ++i)
            QTimer::singleShot(momentos.at(i), &view, [&view, fotos, i] {
                view.grabWindow().save(QStringLiteral("%1/voo-%2.png").arg(fotos).arg(i + 1));
            });
        QTimer::singleShot(momentos.last() + 300, &app, &QCoreApplication::quit);
    }
    return app.exec();
}

#include "main.moc"
