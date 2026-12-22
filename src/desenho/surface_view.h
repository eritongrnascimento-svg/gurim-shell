// Carrega a superfície da ilha em uma QQuickView transparente, do tamanho da superfície.
// Usado pelo aplicativo e pelo teste de imagem, para que os dois desenhem o mesmo.
#pragma once

#include "desenho/glass_region.h"
#include "desenho/tray_image_provider.h"
#include "icones/icon_image_provider.h"
#include "molas/spring.h"

#include <QQuickItem>
#include <optional>
#include <QQmlContext>
#include <QQuickView>
#include <QRegion>
#include <qqml.h>

// Onde a superfície recebe cliques: a pílula aberta ou a faixa da linha e, quando à
// mostra, a engrenagem. Fora disso o clique vai para a janela de baixo.
inline QRegion islandInputRegion(const QQuickView &view)
{
    const QObject *root = view.rootObject();
    return QRegion(root->property("areaDaPilula").toRectF().toRect())
        + root->property("areaDaLinha").toRectF().toRect()
        + root->property("areaDaEngrenagem").toRectF().toRect()
        + root->property("areaDoMenuGlobal").toRectF().toRect() // Gurim OS: a faixa do estilo Painel
        + root->property("areaDoBotaoDoSistema").toRectF().toRect(); // e o logo, à parte
}

// Gurim OS: o menu global do estilo Painel (GlobalMenu), posto pelo aplicativo antes de carregar as
// ilhas; nulo nos testes.
inline QObject *&globalMenuForIslands()
{
    static QObject *menu = nullptr;
    return menu;
}
// Gurim OS: o menu do logo (SystemMenu), um widget separado do menu global; nulo nos testes.
inline QObject *&systemMenuForIslands()
{
    static QObject *menu = nullptr;
    return menu;
}

// Leva a região de entrada à janela. Sem região nenhuma (afastada, ou deixando os cliques
// passarem, islandClickThroughKey), a janela fica transparente ao mouse: no Wayland a máscara
// vazia valeria a superfície inteira. A ordem vale com ou sem o setMask mexer na região: ao
// esvaziar, a máscara antes da transparência; ao voltar, a transparência antes da máscara, que
// assim chega de novo ao compositor.
inline void applyInputRegion(QWindow &window, const QRegion &region)
{
    const bool through = window.flags().testFlag(Qt::WindowTransparentForInput);
    if (region.isEmpty()) {
        if (!through) {
            window.setMask(QRegion());
            window.setFlag(Qt::WindowTransparentForInput, true);
            window.requestUpdate(); // parada, a janela não mandaria a região nova
        }
        return;
    }
    if (through) {
        window.setFlag(Qt::WindowTransparentForInput, false);
        window.requestUpdate();
    }
    window.setMask(region);
}

// As margens layer-shell da ilha inteira solta no seu lugar (aba Posição): o canto que a
// superfície pede, contado de cada borda; só contam as das bordas em que ela se ancora. A
// Barra e os entalhes encostam nas bordas: margens nulas. `screen` é a área em que a superfície
// é medida (a `tela` dela): nos estilos Ilha e Fixo, a que os painéis do Plasma deixam livre
// (islandArea, em window_state_binding.h); no Fixo o aplicativo soma a distância dela à borda da
// tela (areaInsets), de onde o compositor conta as margens por cima das zonas.
inline QMargins islandMargins(const QQuickView &view, QSize screen)
{
    const QQuickItem *root = view.rootObject();
    if (!root->property("solta").toBool())
        return {};
    const QPoint at = root->property("origem").toPointF().toPoint();
    const QSize size(qRound(root->width()), qRound(root->height()));
    return QMargins(at.x(), at.y(), screen.width() - at.x() - size.width(), screen.height() - at.y() - size.height());
}

// Onde a superfície de um entalhe começa na tela, em relação à tela: colada à borda de cima, à esquerda
// (0), à direita (2) ou no meio (1), como o compositor a põe pelas âncoras.
inline QPointF notchSurfaceTopLeft(int place, QSize screen, qreal surfaceWidth)
{
    return QPointF(place == 0 ? 0 : place == 2 ? screen.width() - surfaceWidth : (screen.width() - surfaceWidth) / 2, 0);
}

// O meio do item do papel de parede nesta superfície, em coordenadas da tela (mod: ChangeWallpaper,
// 111399-111406, de onde o círculo da troca sai); nada se o item não está à mostra nela. `topLeft`: onde
// a superfície começa na tela.
inline std::optional<QPointF> wallpaperItemCenter(const QQuickView &view, QPointF topLeft)
{
    const QQuickItem *root = view.rootObject();
    const auto *item = root->findChild<QQuickItem *>(QStringLiteral("papelDeParede"));
    if (!item || !item->isVisible())
        return std::nullopt;
    return topLeft + item->mapToItem(root, item->boundingRect().center());
}

// A aparência da ilha para quem desenha sem receber o modelo (LuzDoCartao): em cada motor, `aparenciaDaIlha`.
inline void installLook(QQuickView &view, QObject *model)
{
    view.rootContext()->setContextProperty(QStringLiteral("aparenciaDaIlha"), model->property("look").value<QObject *>());
}

// `screen` é o tamanho da tela da ilha, que a Barra ocupa de ponta a ponta; o aplicativo o troca
// (a propriedade `tela`) pela área livre dos painéis nos estilos Ilha e Fixo e ao mudar de tela.
// `notch`: o entalhe desta superfície (IslandModel::notch); nulo para a ilha inteira.
// `icons`: o módulo Ícones; sem ele, só o pacote embutido.
// `blur`: por onde a região do vidro vai ao compositor (decisão 0006); sem ele, a ilha não pede desfoque.
inline void loadIslandSurface(QQuickView &view, QObject *model, QSize screen = QSize(1920, 1080),
                              QObject *notch = nullptr, IconResolver *icons = nullptr, WindowBlur *blur = nullptr)
{
    installIcons(view.engine(), icons);
    installTrayIcons(view.engine(), model);
    installLook(view, model);
    view.rootContext()->setContextProperty(QStringLiteral("menuGlobalDaIlha"), globalMenuForIslands());
    view.rootContext()->setContextProperty(QStringLiteral("menuDoSistemaDaIlha"), systemMenuForIslands());
    qmlRegisterType<Spring>("Ilha", 1, 0, "Mola");
    qmlRegisterType<FrameClock>("Ilha", 1, 0, "RelogioDeQuadros");
    view.setColor(Qt::transparent);
    view.setResizeMode(QQuickView::SizeViewToRootObject);
    view.setInitialProperties({{QStringLiteral("modelo"), QVariant::fromValue(model)},
                               {QStringLiteral("tela"), QSizeF(screen)},
                               {QStringLiteral("entalhe"), QVariant::fromValue(notch)}});
    view.setSource(QUrl(QStringLiteral("qrc:/ilha/Superficie.qml")));
    if (view.status() == QQuickView::Ready)
        bindGlassBlur(view, blur);
}

// A faixa que o estilo Fixa reserva, com o vidro fosco (decisão 0006): invisível e sem entrada, só tinge
// e pede o desfoque do que está atrás dela. `island` é a raiz da superfície da ilha (loadIslandSurface).
inline void loadGlassStrip(QQuickView &view, QObject *model, QObject *island, WindowBlur *blur = nullptr)
{
    view.setColor(Qt::transparent);
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.setInitialProperties({{QStringLiteral("modelo"), QVariant::fromValue(model)},
                               {QStringLiteral("ilha"), QVariant::fromValue(island)}});
    view.setSource(QUrl(QStringLiteral("qrc:/ilha/FaixaDoVidro.qml")));
    if (view.status() == QQuickView::Ready)
        bindGlassBlur(view, blur);
}
