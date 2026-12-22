// A região que o KWin desfoca atrás de uma superfície da ilha (decisão 0006): a forma exata da
// pílula, da Barra, do entalhe, dos painéis abertos e da faixa do estilo Fixa, como o QML as
// desenha agora, também durante as animações. O QML diz as formas em `formasDoVidro` da raiz; aqui
// elas viram um QRegion (retângulo mais elipses nas pontas) e vão ao WindowBlur da janela.
// Usado pelo aplicativo e pelos testes.
#pragma once

#include "fontes/window_blur.h"

#include <QObject>
#include <QQuickItem>
#include <QQuickView>
#include <QRegion>
#include <QVariant>
#include <algorithm>
#include <cmath>
#include <memory>

// O quanto o canto redondo de raio `radius` recua o lado de uma linha de pixels a `dist` da borda
// (o centro da linha): onde o círculo cruza o centro dos pixels. O QRegion::Ellipse sai menor que a forma
// desenhada, então os cantos vão linha a linha.
inline int cornerInset(double radius, double dist)
{
    if (dist >= radius)
        return 0;
    const double up = radius - dist;
    return std::max(0, int(std::ceil(radius - std::sqrt(std::max(0.0, radius * radius - up * up)) - 0.5)));
}

// Um retângulo de cantos redondos como região: o miolo e, nos cantos, uma linha de pixels de cada vez.
// `top` e `bottom` dizem quais cantos são redondos (o entalhe é reto no alto e, na borda da tela, de um lado).
inline QRegion roundedRegion(const QRect &r, int radius, bool roundTop = true, bool roundBottom = true)
{
    radius = std::clamp(radius, 0, std::min(r.width(), r.height()) / 2);
    if (radius == 0 || (!roundTop && !roundBottom))
        return QRegion(r);
    QRegion region(QRect(r.x(), r.y() + (roundTop ? radius : 0), r.width(), r.height() - (roundTop ? radius : 0) - (roundBottom ? radius : 0)));
    for (int row = 0; row < radius; ++row) {
        const int inset = cornerInset(radius, row + 0.5);
        if (roundTop)
            region += QRect(r.x() + inset, r.y() + row, r.width() - 2 * inset, 1);
        if (roundBottom)
            region += QRect(r.x() + inset, r.bottom() - row, r.width() - 2 * inset, 1);
    }
    return region;
}

// Um entalhe (mod: NotchGeometry, 14811; Entalhe.qml): o corpo, reto junto à borda de cima e redondo
// embaixo, mais uma curva de `shoulder` de largura entre cada lado e a borda. Na borda da tela, a curva
// desce pela lateral, sob o corpo.
inline QRegion notchRegion(const QRect &body, int radius, int shoulder, bool edgeLeft, bool edgeRight)
{
    const int r = std::clamp(radius, 0, std::min(body.width() / 2, body.height()));
    // O corpo: reto no alto; embaixo, redondo de cada lado que não é a borda da tela.
    QRegion region(QRect(body.x(), body.y(), body.width(), body.height() - r));
    for (int row = 0; row < r; ++row) {
        const int inset = cornerInset(r, row + 0.5);
        region += QRect(body.x() + (edgeLeft ? 0 : inset), body.bottom() - row, body.width() - (edgeLeft ? 0 : inset) - (edgeRight ? 0 : inset), 1);
    }
    const int s = std::max(0, shoulder);
    if (s == 0)
        return region;
    // O ombro de um lado: o que fica entre a borda de cima e a curva (um quarto de elipse de s por d,
    // de centro em (borda -/+ s, topo + d)), linha a linha.
    const int d = std::min(s, std::max(0, body.height() - r));
    for (int row = 0; row < d; ++row) {
        const double dy = (d - (row + 0.5)) / d;
        const int reach = int(std::ceil(s * std::sqrt(std::max(0.0, 1 - dy * dy)) - 0.5)); // até onde a curva cobre
        if (!edgeLeft)
            region += QRect(body.x() - s + reach, body.y() + row, s - reach, 1);
        if (!edgeRight)
            region += QRect(body.right() + 1, body.y() + row, s - reach, 1);
    }
    // Na borda da tela a curva desce pela lateral, sob o corpo: s de altura e `along` de largura.
    const int along = std::min(s, std::max(0, body.width() / 3));
    for (int row = 0; row < s && along > 0; ++row) {
        const double dy = (s - (row + 0.5)) / s;
        const int cover = int(std::ceil(along * std::sqrt(std::max(0.0, 1 - dy * dy)) - 0.5));
        const int width = along - cover;
        if (edgeLeft && width > 0)
            region += QRect(body.x(), body.bottom() + 1 + row, width, 1);
        if (edgeRight && width > 0)
            region += QRect(body.right() + 1 - width, body.bottom() + 1 + row, width, 1);
    }
    return region;
}

// A região de `formasDoVidro` da raiz da superfície: cada forma com ao menos metade da opacidade. O KWin
// desfoca tudo ou nada: o mod esmaece o desfoque com a forma (shortcut: a região vale a partir da metade;
// trocar se o protocolo ganhar opacidade).
inline QRegion islandGlassRegion(const QObject *root)
{
    QRegion region;
    for (const QVariant &item : root->property("formasDoVidro").toList()) {
        const QVariantMap shape = item.toMap();
        if (shape.value(QStringLiteral("opacidade")).toDouble() < 0.5)
            continue;
        const QRect rect = QRectF(shape.value(QStringLiteral("x")).toDouble(), shape.value(QStringLiteral("y")).toDouble(),
                                  shape.value(QStringLiteral("largura")).toDouble(), shape.value(QStringLiteral("altura")).toDouble())
                               .toRect();
        if (rect.isEmpty())
            continue;
        const int radius = qRound(shape.value(QStringLiteral("raio")).toDouble());
        const double shoulder = shape.value(QStringLiteral("ombro")).toDouble();
        region += shoulder >= 0 ? notchRegion(rect, radius, qRound(shoulder), shape.value(QStringLiteral("esquerda")).toBool(),
                                              shape.value(QStringLiteral("direita")).toBool())
                                : roundedRegion(rect, radius);
    }
    return region;
}

// Leva a região do vidro de uma superfície à janela dela, a cada mudança das formas (e de novo quando a
// janela é mostrada: uma superfície nova não herda o desfoque da anterior). `blur` fica com o dono.
// A raiz precisa ter `formasDoVidro` (Superficie, SuperficiePainel e FaixaDoVidro têm).
inline void bindGlassBlur(QQuickView &view, WindowBlur *blur)
{
    QQuickItem *root = view.rootObject();
    if (!blur || !root || root->metaObject()->indexOfProperty("formasDoVidro") < 0)
        return;
    auto last = std::make_shared<QRegion>();
    auto apply = [&view, blur, root, last](bool force) {
        const QRegion region = islandGlassRegion(root);
        if (!force && region == *last)
            return;
        *last = region;
        blur->setRegion(&view, region);
    };
    // A cada quadro, depois que as animações andaram e antes de a cena ser desenhada: a região segue a forma
    // também durante as animações; só vai ao compositor quando muda.
    QObject::connect(&view, &QQuickWindow::afterAnimating, root, [apply] { apply(false); });
    QObject::connect(&view, &QWindow::visibleChanged, root, [apply](bool visible) {
        if (visible)
            apply(true);
    });
    apply(true);
}
