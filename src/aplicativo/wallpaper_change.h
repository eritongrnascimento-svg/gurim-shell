// Uma troca de papel de parede com a transição (mod: WallpaperChangeThreadProc, 72710-72945): lê
// como o Plasma põe a imagem na tela, mostra a imagem chegando na superfície `overlay` (no
// aplicativo, uma superfície de camada logo acima da área de trabalho, do tamanho da tela), troca
// o papel de parede de verdade embaixo dela e a apaga. Sem animações (ou sem a imagem), só troca.
// `done` sempre vem: a próxima troca espera por ele. Usado pelo aplicativo e pelos testes.
#pragma once

#include "catalogo/options_catalog.h"
#include "fontes/plasma_wallpaper.h"

#include <QCoreApplication>

#include <QElapsedTimer>
#include <QPointer>
#include <QQuickItem>
#include <QQuickView>
#include <QTimer>

#include <memory>

inline void loadWallpaperSurface(QQuickView &view)
{
    view.setColor(Qt::transparent);
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.setFlag(Qt::WindowTransparentForInput); // no Wayland: região de entrada vazia (mod 72749)
    view.setSource(QUrl(QStringLiteral("qrc:/ilha/TransicaoDoPapelDeParede.qml")));
}

// O papel de parede de verdade aparece sob a superfície pela transição do próprio Plasma (1 s no
// org.kde.image: Kirigami.Units.veryLongDuration * 2,5), depois de lida a imagem; o mod espera
// vendo a tela até 2,5 s, ou 0,4 s sem poder ver (72476-72478).
// shortcut: no Wayland a ilha não vê a tela: espera o 1 s do Plasma mais os 0,4 s do mod. Um Plasma
// com as animações mais lentas mostra o fim da transição dele; trocar se houver como saber.
constexpr int kWallpaperHoldMs = 1400;

inline void changeWallpaper(QQuickView &overlay, PlasmaWallpaper &plasma, const QRect &screen, const QString &path,
                            int transition, QPointF origin, double seconds, std::function<void()> done,
                            int holdMs = kWallpaperHoldMs)
{
    QPointer<QQuickView> view(&overlay);
    QPointer<PlasmaWallpaper> source(&plasma);
    plasma.readLook(screen, [=](const PlasmaWallpaper::Look &look) {
        QQuickItem *root = view ? view->rootObject() : nullptr;
        if (seconds <= 0 || !root) { // mod 72737
            if (source)
                source->set(screen, path, done);
            else
                done();
            return;
        }
        // Do tamanho da tela já antes de mostrada: a imagem é lida uma vez, nesse tamanho.
        root->setSize(view->size());
        root->setProperty("imagem", QUrl::fromLocalFile(path));
        root->setProperty("tipo", transition);
        root->setProperty("origem", origin);
        root->setProperty("modo", look.fillMode);
        root->setProperty("fundo", look.color);
        root->setProperty("t", 0.0);
        root->setProperty("opacity", 1.0);
        // A troca de verdade e o fim: a superfície some em 8 passos de 25 ms (mod 72924-72932).
        auto finish = [view, root, done] {
            auto step = std::make_shared<int>(8);
            auto *fade = new QTimer(view);
            fade->setInterval(25);
            QObject::connect(fade, &QTimer::timeout, fade, [view, root, done, step, fade] {
                root->setProperty("opacity", *step / 8.0);
                if ((*step)-- > 0)
                    return;
                fade->stop();
                fade->deleteLater();
                view->hide();
                root->setProperty("imagem", QUrl()); // a imagem lida sai da memória
                done();
            });
            fade->start();
        };
        auto *timer = new QTimer(view);
        timer->setInterval(16); // shortcut: um passo de 16 ms, e não o quadro da tela; trocar se tremer
        auto clock = std::make_shared<QElapsedTimer>();
        QObject::connect(timer, &QTimer::timeout, timer, [=] {
            const QString state = root->property("estado").toString();
            if (!clock->isValid()) {
                if (state == QLatin1String("lendo"))
                    return;
                if (state == QLatin1String("falhou")) { // sem a imagem: só a troca (mod 72744)
                    timer->stop();
                    timer->deleteLater();
                    root->setProperty("imagem", QUrl());
                    if (source)
                        source->set(screen, path, done);
                    else
                        done();
                    return;
                }
                view->show();
                clock->start();
            }
            const double t = std::min(1.0, clock->elapsed() / 1000.0 / seconds);
            root->setProperty("t", t);
            if (t < 1)
                return;
            timer->stop();
            timer->deleteLater();
            if (!source) {
                finish();
                return;
            }
            source->set(screen, path, [finish, holdMs, view, done] {
                if (view)
                    QTimer::singleShot(holdMs, view, finish);
                else
                    done();
            });
        });
        timer->start();
    });
}

// Sem o plasmashell, as duas opções esmaecem com o motivo (decisão 0002).
inline void bindWallpaperOptions(PlasmaWallpaper &plasma, OptionsCatalog &catalog)
{
    auto apply = [&plasma, &catalog] {
        catalog.setSourceMissing({QStringLiteral("pref:Wallpaper"), QStringLiteral("choice:Wallpaper")},
                                 plasma.available() ? QString()
                                                    : QCoreApplication::translate("bindings", "O plasmashell não está rodando"));
    };
    QObject::connect(&plasma, &PlasmaWallpaper::availableChanged, &catalog, apply);
    apply();
}
