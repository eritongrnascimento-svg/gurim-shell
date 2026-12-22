// Os seletores do Qt (cor, arquivo, pasta) no estilo do KDE: a caixa dos botões tem a largura
// do próprio conteúdo, e o estilo limita cada botão a uma parte igual dela, então o mais largo
// saía cortado ("Canc…", "Abrir…": issues 40 e 47). Cada caixa passa a caber todos os botões
// na largura do mais largo. Percorre todas: os seletores já abertos uma vez continuam lá.
// shortcut: depende do rodapé dos seletores do Qt e da regra do DialogButtonBox do KDE; rever se um deles mudar.
.pragma library

function alargaOsBotoes(item) {
    if (item.standardButton !== undefined && item.contentModel !== undefined) {
        const caixa = item
        caixa.implicitWidth = Qt.binding(function() {
            const n = caixa.contentModel.count
            let maior = 0
            for (let i = 0; i < n; i++)
                maior = Math.max(maior, caixa.contentModel.get(i).implicitWidth)
            return n * maior + Math.max(0, n - 1) * caixa.spacing + caixa.leftPadding + caixa.rightPadding
        })
        return
    }
    for (let i = 0; i < item.children.length; i++)
        alargaOsBotoes(item.children[i])
}
