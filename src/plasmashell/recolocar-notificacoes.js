// Roda no plasmashell (org.kde.PlasmaShell.evaluateScript), na devolução das notificações (decisão
// 0007, emenda): garante org.kde.plasma.notifications em extraItems da bandeja do sistema, sem nunca
// tirar nada. Imprime "posto" (acrescentou), "ja" (já estava) ou "sem-bandeja" (nada a fazer: sem
// bandeja no painel, ou sem lista escrita, caso em que não dá para saber o padrão).
var alvo = "org.kde.plasma.notifications";
var resultado = "sem-bandeja";

function conferir(item) {
    item.currentConfigGroup = ["General"];
    var lista = String(item.readConfig("extraItems"));
    if (lista.trim() === "")
        return;
    var itens = lista.split(",").map(function (s) { return s.trim(); });
    if (itens.indexOf(alvo) >= 0) {
        if (resultado !== "posto")
            resultado = "ja";
        return;
    }
    item.writeConfig("extraItems", lista + "," + alvo);
    resultado = "posto";
}

panels().forEach(function (p) {
    p.widgetIds.forEach(function (i) {
        try {
            var w = p.widgetById(i);
            if (w.type !== "org.kde.plasma.systemtray")
                return;
            // Plasma 6.8: a lista está no próprio miniaplicativo. Antes, no contêiner da bandeja.
            conferir(w);
            w.currentConfigGroup = ["Configuration"];
            var contem = String(w.readConfig("SystrayContainmentId"));
            if (contem !== "" && desktopById(contem))
                conferir(desktopById(contem));
        } catch (e) {
        }
    });
});
print(resultado);
