// Carrega a janela de Configurações em uma QQuickView comum, redimensionável,
// desenhada a partir do catálogo de opções (um OptionsCatalog).
// Usado pelo aplicativo e pelo teste de imagem, para que os dois desenhem o mesmo.
#pragma once

#include "app_icon_provider.h"
#include "icones/icon_image_provider.h"
#include "glass_region.h"

#include <QCoreApplication>
#include <QQmlContext>
#include <QQuickView>

// `icons`: o módulo Ícones; sem ele, só o pacote embutido. `island`: o modelo da ilha, para a
// prévia; sem ele, a prévia fica vazia. `profiles`: os perfis e o backup (Profiles).
// `monitors`: as telas e as ilhas nelas (Monitors), para a aba Monitores.
inline void loadSettingsWindow(QQuickView &view, QObject *catalog, IconResolver *icons = nullptr,
                               QObject *island = nullptr, QObject *profiles = nullptr,
                               QObject *monitors = nullptr, QObject *logs = nullptr, WindowBlur *blur = nullptr)
{
    installIcons(view.engine(), icons);
    view.engine()->addImageProvider(QStringLiteral("app"), new AppIconProvider);
    // Gurim OS: a aparência da ilha também aqui, para os cartões, as abas e os rótulos seguirem o
    // "vidro fino" (canto de 4 px, rótulos mono) quando o visual Gurim está ligado (gurim.js).
    view.rootContext()->setContextProperty(QStringLiteral("aparenciaDaIlha"),
                                           island ? island->property("look").value<QObject *>() : nullptr);
    view.setTitle(QCoreApplication::translate("Configuracoes", "Configurações da Ilha"));
    view.setColor(Qt::transparent);
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.setMinimumSize(QSize(480, 320));
    view.resize(1100, 700);
    view.setInitialProperties({{QStringLiteral("catalogo"), QVariant::fromValue(catalog)},
                               {QStringLiteral("ilha"), QVariant::fromValue(island)},
                               {QStringLiteral("perfis"), QVariant::fromValue(profiles)},
                               {QStringLiteral("monitores"), QVariant::fromValue(monitors)},
                               {QStringLiteral("registros"), QVariant::fromValue(logs)}});
    view.setSource(QUrl(QStringLiteral("qrc:/ilha/Configuracoes.qml")));
    bindGlassBlur(view, blur);
}
