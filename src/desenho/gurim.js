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

// Rótulos (títulos de seção, selos, cabeçalhos): mono maiúsculo e espaçado no Gurim.
function fonteDoRotulo(padrao) {
    return ligado() ? aparenciaDaIlha.labelFont : padrao
}
