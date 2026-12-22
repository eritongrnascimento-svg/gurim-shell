// Carrega a superfície dos painéis de uma ilha em uma QQuickView transparente. Ela tem o
// tamanho que a janela lhe dá (a tela toda, no aplicativo) e só fica na tela enquanto um
// painel está aberto ou fechando. Usado pelo aplicativo e pelo teste de imagem.
#pragma once

#include "tray_image_provider.h"

#include "surface_view.h"

#include <QTimer>

// Onde a superfície dos painéis recebe cliques. Com um painel aberto por clique, a tela toda
// (o clique fora o fecha) menos a pílula e a engrenagem, que continuam com os cliques delas;
// aberto pelo mouse parado no item, só o painel; fechado, nada.
inline QRegion panelInputRegion(const QQuickView &view)
{
    const QObject *root = view.rootObject();
    return QRegion(root->property("areaDeEntrada").toRectF().toRect())
        - root->property("pilula").toRectF().toRect() - root->property("engrenagem").toRectF().toRect();
}

// `island` é a raiz da superfície da ilha (loadIslandSurface): diz onde a pílula está.
// `icons`: o módulo Ícones; sem ele, só o pacote embutido.
// `blur`: por onde a região do vidro dos painéis abertos vai ao compositor (decisão 0006).
inline void loadPanelSurface(QQuickView &view, QObject *model, QObject *island,
                             IconResolver *icons = nullptr, WindowBlur *blur = nullptr)
{
    installIcons(view.engine(), icons);
    installTrayIcons(view.engine(), model);
    installLook(view, model);
    view.setColor(Qt::transparent);
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.setInitialProperties({{QStringLiteral("modelo"), QVariant::fromValue(model)},
                               {QStringLiteral("ilha"), QVariant::fromValue(island)}});
    view.setSource(QUrl(QStringLiteral("qrc:/ilha/SuperficiePainel.qml")));
    if (view.status() != QQuickView::Ready)
        return;
    QQuickItem *root = view.rootObject();
    bindGlassBlur(view, blur);
    auto update = [&view, root] {
        view.setVisible(root->property("visivel").toBool());
        applyInputRegion(view, panelInputRegion(view));
    };
    // As áreas mudam juntas: um temporizador de disparo único junta as mudanças.
    auto *timer = new QTimer(root);
    timer->setSingleShot(true);
    timer->setInterval(0);
    QObject::connect(timer, &QTimer::timeout, &view, update);
    for (const char *changed : {SIGNAL(visivelChanged()), SIGNAL(areaDeEntradaChanged()), SIGNAL(pilulaChanged()),
                                SIGNAL(engrenagemChanged())})
        QObject::connect(root, changed, timer, SLOT(start()));
    update();
}
