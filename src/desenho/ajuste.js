// Como os botões de uma escolha se repartem em linhas (mod: FitChoice, linha 78794):
// cada um com a largura do nome mais longo, no mínimo 80, em quantas linhas precisar.
.pragma library

function reparte(maisLargo, quantos, largura) {
    var espaco = Math.max(1, largura - 8)
    var precisa = Math.max(80, Math.ceil(maisLargo) + 24)
    var porLinha = Math.max(1, Math.min(quantos, Math.floor(espaco / Math.min(precisa, espaco))))
    return {
        porLinha: porLinha,
        linhas: Math.ceil(quantos / porLinha),
        largura: Math.min(precisa, Math.floor(espaco / porLinha))
    }
}
