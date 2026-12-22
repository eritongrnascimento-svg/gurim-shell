// As paradas da borda de luz do vidro (mod: GlassLayer::UpdateBlurredShape, 30051-30075 e
// 30104-30125), em uma lista só para a forma redonda (Vidro.qml) e para o entalhe (Entalhe.qml).
.pragma library

// Cada parada: [posição, alfa, tom de cinza]. Sem a luz: forte no alto, fraca nos lados, um pouco de
// novo embaixo. Com a luz: a de um chanfro, e a borda macia da forma pequena (menos de 120 de lado).
function paradas(luz, pequeno) {
    if (luz && pequeno)
        return [[0, 0x70, 212], [0.1, 0x4F, 64], [0.25, 0x61, 64], [0.5, 0x70, 33], [0.75, 0x8F, 64], [0.9, 0x8F, 64], [1, 0x70, 194]]
    if (luz)
        return [[0, 0xCC, 255], [0.28, 0x33, 255], [0.55, 0x1A, 255], [0.82, 0x38, 255], [1, 0x80, 255]]
    return [[0, 0x80, 255], [0.35, 0x1F, 255], [0.7, 0x0F, 255], [1, 0x48, 255]]
}

// A cor da parada i de uma lista de sete (as que faltam repetem a última, na ponta).
function parada(luz, pequeno, i) {
    const lista = paradas(luz, pequeno)
    const p = lista[Math.min(i, lista.length - 1)]
    return {posicao: i < lista.length ? p[0] : 1, cinza: p[2] / 255, alfa: p[1] / 255}
}

// A cor da borda a `t` (0 a 1) do alto à base, entre as paradas.
function emAltura(luz, pequeno, t) {
    const lista = paradas(luz, pequeno)
    for (let i = 1; i < lista.length; ++i) {
        if (t <= lista[i][0]) {
            const k = (t - lista[i - 1][0]) / Math.max(1e-6, lista[i][0] - lista[i - 1][0])
            const cinza = (lista[i - 1][2] + (lista[i][2] - lista[i - 1][2]) * k) / 255
            return {cinza: cinza, alfa: (lista[i - 1][1] + (lista[i][1] - lista[i - 1][1]) * k) / 255}
        }
    }
    const ultima = lista[lista.length - 1]
    return {cinza: ultima[2] / 255, alfa: ultima[1] / 255}
}

// O contorno de um retângulo de cantos redondos, em SVG; com dois (um dentro do outro) e o preenchimento
// par-ímpar, o anel de uma borda.
function contorno(x, y, w, h, r) {
    r = Math.max(0, Math.min(r, w / 2, h / 2))
    return `M ${x + r} ${y} L ${x + w - r} ${y} A ${r} ${r} 0 0 1 ${x + w} ${y + r} L ${x + w} ${y + h - r} `
        + `A ${r} ${r} 0 0 1 ${x + w - r} ${y + h} L ${x + r} ${y + h} A ${r} ${r} 0 0 1 ${x} ${y + h - r} `
        + `L ${x} ${y + r} A ${r} ${r} 0 0 1 ${x + r} ${y} Z`
}
