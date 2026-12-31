// Gurim OS: o visual "vidro fino" do Gurim (opção gurimLook). Importado pelos componentes da
// ilha e da dock, que veem a aparência pela propriedade de contexto "aparenciaDaIlha".
// Sem ela (as Configurações, os testes que não a põem), tudo fica como no desenho original.

function ligado() {
    return typeof aparenciaDaIlha !== "undefined" && aparenciaDaIlha !== null && aparenciaDaIlha.gurim === true
}

// O canto de um retângulo: 4 px no Gurim. Círculos e pílulas (canto da metade do lado menor)
// continuam redondos.
function raio(n, largura, altura) {
    if (!ligado())
        return n
    const menor = Math.min(largura > 0 ? largura : 1e9, altura > 0 ? altura : 1e9)
    if (n * 2 >= menor - 1)
        return n
    return Math.min(n, aparenciaDaIlha.cardRadius)
}

// Os painéis soltos na tela com a forma de uma janela do Gurim (o menu de apps): o canto das janelas dos
// apps, 14 px, e o dos cartões dentro deles, 8. No vidro suave, o canto dos painéis dele.
function raioDaJanela() {
    const a = aparencia()
    return a ? Math.max(14, a.panelRadius) : 14
}
function raioDoCartao() {
    return 8
}

// Rótulos (títulos de seção, selos, cabeçalhos): mono maiúsculo e espaçado no Gurim.
function fonteDoRotulo(padrao) {
    return ligado() ? aparenciaDaIlha.labelFont : padrao
}

function aparencia() {
    return typeof aparenciaDaIlha !== "undefined" && aparenciaDaIlha !== null ? aparenciaDaIlha : null
}

// O texto da janela de Configurações: escuro no fundo claro, claro no escuro.
function tinta() {
    const a = aparencia()
    return a ? a.solidText : "white"
}

// Um véu na cor do texto (cartões, campos, bordas); como texto secundário, nunca abaixo de 0,75.
function veu(quanto) {
    return Qt.alpha(tinta(), quanto)
}

// A cor de destaque do sistema.
function destaque() {
    const a = aparencia()
    return a ? a.accentColor : "#0A85FF"
}

// O que se escreve sobre uma cor cheia: preto ou branco, o que se ler melhor.
function sobre(cor) {
    const a = aparencia()
    return a ? a.inkOn(cor) : "white"
}

// Uma cor (o destaque, os avisos) na versão que se lê sobre o fundo dos painéis.
function legivel(cor) {
    const a = aparencia()
    if (!a)
        return cor
    void a.accentReadable // refaz a conta quando o tema muda
    return a.legible(cor)
}
