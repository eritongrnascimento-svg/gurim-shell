// Carrega a superfície da dock (decisão 0008) em uma QQuickView transparente, do tamanho dela.
// Usado pelo aplicativo e pelo teste de imagem, para que os dois desenhem o mesmo.
#pragma once

#include "profile_image_provider.h"
#include "desenho/app_icon_provider.h"
#include "desenho/glass_region.h"
#include "desenho/tray_image_provider.h"
#include "icones/icon_image_provider.h"
#include "molas/dock_motion.h"
#include "molas/spring.h"

#include <QQmlContext>
#include <QQuickView>
#include <QRegion>
#include <qqml.h>

// `dock` é o DockModel; `look`, a aparência da ilha principal (LookModel: as cores do tema).
// `screen`: o tamanho da tela da dock, para a largura máxima. `blur`: por onde a região do vidro
// vai ao compositor (decisão 0006); sem ele, a dock não pede desfoque. `animations`: quem diz o nível, a
// velocidade e o limite de quadros (o IslandModel da ilha principal); sem ele, todas, a 100%. `hiding`: o
// DockHiding desta tela; sem ele, a dock fica sempre à mostra.
inline void loadDockSurface(QQuickView &view, QObject *dock, QObject *look, QSize screen = QSize(1920, 1080),
                            IconResolver *icons = nullptr, WindowBlur *blur = nullptr, QObject *animations = nullptr,
                            QObject *hiding = nullptr)
{
    qmlRegisterType<DockMotion>("Ilha", 1, 0, "MovimentoDaDock");
    qmlRegisterType<FrameClock>("Ilha", 1, 0, "RelogioDeQuadros");
    installIcons(view.engine(), icons);
    view.engine()->addImageProvider(QStringLiteral("app"), new AppIconProvider);
    // Gurim OS: os ícones da bandeja na barra do Gurim 11 (a bandeja é a da ilha principal).
    view.engine()->addImageProvider(QStringLiteral("bandeja"),
                                    new TrayImageProvider(animations ? animations->property("tray").value<TrayModel *>() : nullptr));
    // LuzDoCartao (no ícone sem imagem) lê a aparência pelo contexto.
    view.rootContext()->setContextProperty(QStringLiteral("aparenciaDaIlha"), look);
    view.setColor(Qt::transparent);
    view.setResizeMode(QQuickView::SizeViewToRootObject);
    view.setInitialProperties({{QStringLiteral("modelo"), QVariant::fromValue(dock)},
                               {QStringLiteral("aparencia"), QVariant::fromValue(look)},
                               {QStringLiteral("animacoes"), QVariant::fromValue(animations)},
                               {QStringLiteral("esconder"), QVariant::fromValue(hiding)},
                               {QStringLiteral("tela"), QSizeF(screen)}});
    view.setSource(QUrl(QStringLiteral("qrc:/ilha/Dock.qml")));
    if (view.status() == QQuickView::Ready)
        bindGlassBlur(view, blur);
}

// Onde a dock recebe cliques: a prateleira. A folga até a borda da tela deixa o clique passar.
// A superfície que fica por cima da dock enquanto um menu dela ou a grade de apps está aberta: do
// tamanho da janela (a tela toda, no aplicativo).
// `island`: o IslandModel, para a busca e a central de controle da barra do Gurim 11; sem ele, só os menus e a grade.
inline void loadDockOverlay(QQuickView &view, QObject *dock, QObject *look, IconResolver *icons = nullptr, WindowBlur *blur = nullptr, QObject *search = nullptr,
                            QObject *island = nullptr)
{
    installIcons(view.engine(), icons);
    view.engine()->addImageProvider(QStringLiteral("app"), new AppIconProvider);
    view.engine()->addImageProvider(QStringLiteral("perfil"), new ProfileImageProvider);
    view.rootContext()->setContextProperty(QStringLiteral("aparenciaDaIlha"), look);
    view.setColor(Qt::transparent);
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.setInitialProperties({{QStringLiteral("modelo"), QVariant::fromValue(dock)},
                               {QStringLiteral("aparencia"), QVariant::fromValue(look)},
                               {QStringLiteral("buscaGlobal"), QVariant::fromValue(search)},
                               {QStringLiteral("ilha"), QVariant::fromValue(island)}});
    view.setSource(QUrl(QStringLiteral("qrc:/ilha/SobreADock.qml")));
    if (view.status() == QQuickView::Ready)
        bindGlassBlur(view, blur); // a grade de apps fica sobre o vidro
}

inline QRegion dockInputRegion(const QQuickView &view)
{
    return QRegion(view.rootObject()->property("areaDaDock").toRectF().toRect());
}
